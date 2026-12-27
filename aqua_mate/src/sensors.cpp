// sensors.cpp - see sensors.h
#include "sensors.h"

#include <DHT.h>
#include <DallasTemperature.h>
#include <OneWire.h>
#include <esp_task_wdt.h>
#include <math.h>
#include <stdarg.h>

#include "pump.h"
#include "settings.h"

static_assert(PH_SAMPLES >= 20, "pH needs at least 20 samples");
static_assert(PH_SAMPLES > 2 * PH_TRIM_EACH_SIDE, "trim leaves no samples");
static_assert(WATER_READ_INTERVAL_MS >= 750, "12-bit DS18B20 conversion takes 750 ms");

namespace {

OneWire           s_oneWire(PIN_DS18B20);
DallasTemperature s_ds(&s_oneWire);
DHT               s_dht(PIN_DHT, DHT11);
DeviceAddress     s_dsAddr;
bool              s_dsFound     = false;
uint8_t           s_dsFailCount = 0;

// ---- Shared with other tasks: guarded by s_mutex ----
SemaphoreHandle_t s_mutex = nullptr;
SensorSnapshot    s_shared;
float             s_trend[TREND_POINTS];
uint16_t          s_trendHead = 0;  // next slot to write = oldest value
uint32_t          s_trendSeq  = 0;

// ---- Owned by the sensor task only ----
SensorSnapshot s_local;
bool     s_waterFilterReset = true;
bool     s_phFilterReset    = true;
float    s_minuteSum        = 0.0f;
uint32_t s_minuteCount      = 0;
uint32_t s_minuteStartMs    = 0;
bool     s_waterErr = false, s_dhtErr = false, s_turbErr = false, s_phErr = false;

float ema(float alpha, float sample, float previous) {
  return alpha * sample + (1.0f - alpha) * previous;
}

bool findWaterSensor() {
  s_ds.begin();
  s_dsFound = s_ds.getAddress(s_dsAddr, 0);
  if (s_dsFound) {
    s_ds.setResolution(s_dsAddr, DS18B20_RESOLUTION_BITS);
    s_ds.requestTemperatures();  // result is collected on the next interval
  }
  return s_dsFound;
}

void reportTransition(bool& faulty, bool nowFaulty, const char* sensor, const char* detail) {
  if (nowFaulty == faulty) return;
  faulty = nowFaulty;
  if (nowFaulty) {
    Serial.printf("[ERROR] %s: %s\n", sensor, detail);
  } else {
    Serial.printf("[OK] %s: recovered\n", sensor);
  }
}

void readWater(uint32_t now) {
  WaterFault fault = WaterFault::NONE;
  float raw = NAN;

  if (!s_dsFound) {
    fault = findWaterSensor() ? WaterFault::PENDING : WaterFault::NOT_FOUND;
  } else {
    // Non-blocking: read the conversion started one interval ago, then
    // start the next one.
    raw = s_ds.getTempC(s_dsAddr);
    if (raw == DEVICE_DISCONNECTED_C) {
      fault = WaterFault::DISCONNECTED;
    } else if (raw == DS18B20_POWER_ON_C) {
      fault = WaterFault::POWER_ON_VALUE;
      // The sensor was power-cycled: make sure it is back at 12 bits.
      s_ds.setResolution(s_dsAddr, DS18B20_RESOLUTION_BITS);
    } else if (raw < WATER_TEMP_MIN_C || raw > WATER_TEMP_MAX_C) {
      fault = WaterFault::OUT_OF_RANGE;
    }

    if (fault == WaterFault::DISCONNECTED) {
      if (++s_dsFailCount >= WATER_RESCAN_AFTER_FAILS) {
        s_dsFailCount = 0;
        s_dsFound = false;  // search again: a replacement has a new address
      }
    } else {
      s_dsFailCount = 0;
    }
    if (s_dsFound) s_ds.requestTemperatures();
  }

  s_local.waterFault = fault;
  if (fault == WaterFault::NONE) {
    const float filtered = s_waterFilterReset ? raw : ema(WATER_EMA_ALPHA, raw, s_local.waterC.value);
    s_waterFilterReset = false;
    s_local.waterC    = Reading{filtered, true, now};
    s_local.waterRawC = Reading{raw, true, now};
    s_minuteSum += filtered;
    ++s_minuteCount;
  } else {
    // Restart the filter so stale history never blends into new data.
    // Timestamps keep the last good time, which the heater uses for its
    // staleness check.
    s_waterFilterReset = true;
    s_local.waterC.valid = false;
    s_local.waterRawC.valid = false;
  }

  static char detail[96];
  snprintf(detail, sizeof detail, "%s (check wiring on GPIO%u and the 4.7k pull-up)",
           waterFaultText(fault), PIN_DS18B20);
  reportTransition(s_waterErr, fault != WaterFault::NONE && fault != WaterFault::PENDING,
                   "Water temperature DS18B20", detail);
}

void readDht(uint32_t now) {
  // readHumidity() reuses the frame read by readTemperature() (the
  // library caches it for 2 s), so this is one bus transaction.
  const float t = s_dht.readTemperature();
  const float h = s_dht.readHumidity();
  s_local.dhtRead = true;

  if (!isnan(t)) s_local.airC = Reading{t, true, now};
  else           s_local.airC.valid = false;
  if (!isnan(h)) s_local.humidityPct = Reading{h, true, now};
  else           s_local.humidityPct.valid = false;

  static char detail[64];
  snprintf(detail, sizeof detail, "no valid data (check wiring on GPIO%u)", PIN_DHT);
  reportTransition(s_dhtErr, isnan(t) || isnan(h), "Air sensor DHT11", detail);
}

void readTurbidity(uint32_t now, const Settings& cfg) {
  uint32_t sumMv = 0;
  for (uint8_t i = 0; i < TURBIDITY_SAMPLES; ++i) {
    sumMv += analogReadMilliVolts(PIN_TURBIDITY);
    delayMicroseconds(TURBIDITY_SAMPLE_SPACING_US);
  }
  const float pinV = (static_cast<float>(sumMv) / TURBIDITY_SAMPLES) / MILLIVOLTS_PER_VOLT;
  const float sensorV = pinV * TURBIDITY_DIVIDER_RATIO;
  s_local.turbidityV = Reading{sensorV, true, now};

  const bool noSignal = sensorV < TURBIDITY_NO_SIGNAL_V;
  if (noSignal) {
    s_local.clarityPct.valid = false;
  } else {
    const float pct = constrain(sensorV / cfg.clearWaterV * CLARITY_MAX_PCT, 0.0f, CLARITY_MAX_PCT);
    s_local.clarityPct = Reading{pct, true, now};
  }

  static char detail[80];
  snprintf(detail, sizeof detail, "no signal, below %.2f V (check wiring on GPIO%u)",
           TURBIDITY_NO_SIGNAL_V, PIN_TURBIDITY);
  reportTransition(s_turbErr, noSignal, "Turbidity sensor", detail);
}

// A dry strip and a missing sensor both read about 0 V, so there is no
// fault detection here.
void readLevel(uint32_t now) {
  uint32_t sumMv = 0;
  for (uint8_t i = 0; i < LEVEL_SAMPLES; ++i) {
    sumMv += analogReadMilliVolts(PIN_WATER_LEVEL);
    delayMicroseconds(LEVEL_SAMPLE_SPACING_US);
  }
  const float v = (static_cast<float>(sumMv) / LEVEL_SAMPLES) / MILLIVOLTS_PER_VOLT;
  const float pct = (v - LEVEL_EMPTY_V) / (LEVEL_FULL_V - LEVEL_EMPTY_V) * 100.0f;
  s_local.levelV = Reading{v, true, now};
  s_local.levelPct = Reading{constrain(pct, 0.0f, 100.0f), true, now};
}

void readPh(uint32_t now, const Settings& cfg) {
  uint16_t mv[PH_SAMPLES];
  for (uint8_t i = 0; i < PH_SAMPLES; ++i) {
    mv[i] = analogReadMilliVolts(PIN_PH);
    delayMicroseconds(PH_SAMPLE_SPACING_US);
  }
  // Insertion sort: tiny array, no heap, no recursion.
  for (uint8_t i = 1; i < PH_SAMPLES; ++i) {
    const uint16_t key = mv[i];
    uint8_t j = i;
    while (j > 0 && mv[j - 1] > key) {
      mv[j] = mv[j - 1];
      --j;
    }
    mv[j] = key;
  }
  // Trimmed mean rejects the ESP32 ADC's occasional spikes.
  uint32_t sum = 0;
  for (uint8_t i = PH_TRIM_EACH_SIDE; i < PH_SAMPLES - PH_TRIM_EACH_SIDE; ++i) sum += mv[i];
  const float pinV = static_cast<float>(sum) / (PH_SAMPLES - 2 * PH_TRIM_EACH_SIDE) / MILLIVOLTS_PER_VOLT;
  const float probeV = pinV * PH_DIVIDER_RATIO;

  const float v = s_phFilterReset ? probeV : ema(PH_EMA_ALPHA, probeV, s_local.phV.value);
  s_phFilterReset = false;
  s_local.phV = Reading{v, true, now};

  // Two-point line through (ph7V, 7) and (ph4V, 4). Settings guarantee
  // ph4V - ph7V >= PH_CAL_MIN_SPAN_V, so there is no division by zero.
  const float ph = PH_BUFFER_NEUTRAL +
                   (cfg.ph7V - v) * (PH_BUFFER_NEUTRAL - PH_BUFFER_ACID) / (cfg.ph4V - cfg.ph7V);
  const bool bad = isnan(ph) || ph < PH_MIN || ph > PH_MAX;
  if (bad) {
    s_local.ph.valid = false;
    s_phFilterReset = true;
  } else {
    s_local.ph = Reading{ph, true, now};
  }
  s_local.phCalibrated = cfg.ph7Calibrated && cfg.ph4Calibrated;

  static char detail[96];
  snprintf(detail, sizeof detail, "result outside 0-14 at %.3f V (check probe, GPIO%u, calibration)", v, PIN_PH);
  reportTransition(s_phErr, bad, "pH sensor", detail);
}

void updateTrend(uint32_t now) {
  if (now - s_minuteStartMs < TREND_INTERVAL_MS) return;
  // Advance by exactly one interval so the minute grid does not drift.
  s_minuteStartMs += TREND_INTERVAL_MS;
  const float avg = s_minuteCount ? s_minuteSum / s_minuteCount : NAN;
  s_minuteSum = 0.0f;
  s_minuteCount = 0;

  xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_trend[s_trendHead] = avg;
  s_trendHead = (s_trendHead + 1) % TREND_POINTS;
  ++s_trendSeq;
  xSemaphoreGive(s_mutex);
}

void publish() {
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  ++s_local.sequence;
  s_shared = s_local;
  xSemaphoreGive(s_mutex);
}

void appendf(char* buf, size_t cap, size_t& len, const char* fmt, ...) {
  if (len + 1 >= cap) return;
  va_list ap;
  va_start(ap, fmt);
  const int n = vsnprintf(buf + len, cap - len, fmt, ap);
  va_end(ap);
  if (n > 0) {
    len += static_cast<size_t>(n);
    if (len >= cap) len = cap - 1;
  }
}

void reportSerial(uint32_t now) {
  static char line[SERIAL_LINE_BYTES];
  const SensorSnapshot& d = s_local;
  size_t n = 0;

  appendf(line, sizeof line, n, "[%6lus] ", static_cast<unsigned long>(now / 1000));

  if (d.waterC.valid) {
    appendf(line, sizeof line, n, "WATER %.2fC/%.2fF (raw %.2f)", d.waterC.value,
            celsiusToFahrenheit(d.waterC.value), d.waterRawC.value);
  } else {
    appendf(line, sizeof line, n, "WATER ERR(%s)", waterFaultText(d.waterFault));
  }

  if (!d.dhtRead) {
    appendf(line, sizeof line, n, " | AIR -- | HUM --");
  } else {
    if (d.airC.valid) appendf(line, sizeof line, n, " | AIR %.1fC", d.airC.value);
    else              appendf(line, sizeof line, n, " | AIR ERR");
    if (d.humidityPct.valid) appendf(line, sizeof line, n, " | HUM %.0f%%", d.humidityPct.value);
    else                     appendf(line, sizeof line, n, " | HUM ERR");
  }

  appendf(line, sizeof line, n, " | TURB %.2fV", d.turbidityV.value);
  if (d.clarityPct.valid) {
    appendf(line, sizeof line, n, " CLARITY %.0f%% %s", d.clarityPct.value,
            clarityClassText(sensorsClassifyClarity(d.clarityPct.value)));
  } else {
    appendf(line, sizeof line, n, " CLARITY ERR(no signal)");
  }

  appendf(line, sizeof line, n, " | LEVEL %.0f%% (%.2fV)", d.levelPct.value, d.levelV.value);

  appendf(line, sizeof line, n, " | PH_V %.3fV", d.phV.value);
  if (d.ph.valid) {
    appendf(line, sizeof line, n, " PH %.2f%s", d.ph.value, d.phCalibrated ? "" : " (not calibrated)");
  } else {
    appendf(line, sizeof line, n, " PH ERR(out of range)");
  }

  appendf(line, sizeof line, n, " | HEATER %s %s (%s)", d.heater.relayOn ? "ON" : "OFF",
          d.heater.mode == HeaterMode::AUTO ? "AUTO" : "MODE-OFF", heaterReasonText(d.heater.reason));
  appendf(line, sizeof line, n, " | PUMP %s", pumpIsOn() ? "ON" : "OFF");
  appendf(line, sizeof line, n, " | HEAP %u (min %u)", static_cast<unsigned>(ESP.getFreeHeap()),
          static_cast<unsigned>(ESP.getMinFreeHeap()));

  Serial.println(line);
}

void sensorTask(void*) {
  // Re-initialise the task watchdog with panic enabled so a hung sensor
  // task resets the chip (and setup() forces the relay OFF again).
  if (esp_task_wdt_init(SENSOR_WDT_TIMEOUT_S, true) != ESP_OK ||
      esp_task_wdt_add(nullptr) != ESP_OK) {
    Serial.println(F("[ERROR] Task watchdog: could not register the sensor task"));
  }

  const uint32_t start = millis();
  uint32_t lastWater  = start;  // first conversion was started in sensorsInit()
  uint32_t lastDht    = start;  // DHT11 needs ~1 s after power-up
  uint32_t lastTurb   = start - TURBIDITY_READ_INTERVAL_MS;
  uint32_t lastLevel  = start - LEVEL_READ_INTERVAL_MS;
  uint32_t lastPh     = start - PH_READ_INTERVAL_MS;
  uint32_t lastReport = start;
  s_minuteStartMs = start;

  for (;;) {
    const uint32_t now = millis();
    const Settings cfg = settingsGet();

    if (now - lastWater >= WATER_READ_INTERVAL_MS) { lastWater = now; readWater(now); }
    if (now - lastDht >= DHT_READ_INTERVAL_MS)     { lastDht = now;   readDht(now); }
    if (now - lastTurb >= TURBIDITY_READ_INTERVAL_MS) { lastTurb = now; readTurbidity(now, cfg); }
    if (now - lastLevel >= LEVEL_READ_INTERVAL_MS) { lastLevel = now; readLevel(now); }
    if (now - lastPh >= PH_READ_INTERVAL_MS)       { lastPh = now;    readPh(now, cfg); }
    updateTrend(now);

    // The heater is evaluated every cycle, not only after a water read,
    // so the staleness timeout is enforced even if reads stop.
    const HeaterInput hin{s_local.waterC.valid, s_local.waterC.value, s_local.waterRawC.value,
                          s_local.waterC.timestampMs};
    s_local.heater = heaterUpdate(hin, cfg, millis());

    publish();

    if (now - lastReport >= SERIAL_REPORT_INTERVAL_MS) {
      lastReport = now;
      reportSerial(now);
    }

    esp_task_wdt_reset();
    vTaskDelay(pdMS_TO_TICKS(SENSOR_TASK_PERIOD_MS));
  }
}

}  // namespace

void sensorsInit() {
  s_mutex = xSemaphoreCreateMutex();
  for (uint16_t i = 0; i < TREND_POINTS; ++i) s_trend[i] = NAN;

  s_local = SensorSnapshot{};
  s_local.waterFault = WaterFault::PENDING;
  s_local.heater.relayOn = false;
  s_local.heater.mode = settingsGet().heaterMode;
  s_local.heater.reason = HeaterReason::SENSOR_INVALID;
  s_shared = s_local;

  analogReadResolution(ADC_RESOLUTION_BITS);
  // 11 dB: full range ~0.15..3.1 V at the pin, enough for both dividers.
  analogSetPinAttenuation(PIN_TURBIDITY, ADC_11db);
  analogSetPinAttenuation(PIN_PH, ADC_11db);
  analogSetPinAttenuation(PIN_WATER_LEVEL, ADC_11db);

  s_ds.setWaitForConversion(false);
  if (findWaterSensor()) {
    Serial.printf("[INFO] DS18B20 found on GPIO%u\n", PIN_DS18B20);
  } else {
    Serial.printf("[ERROR] Water temperature DS18B20: not found on GPIO%u (check wiring and 4.7k pull-up)\n",
                  PIN_DS18B20);
  }
  s_dht.begin();
}

void sensorsStartTask() {
  const BaseType_t ok = xTaskCreatePinnedToCore(sensorTask, "sensors", SENSOR_TASK_STACK_BYTES, nullptr,
                                                SENSOR_TASK_PRIORITY, nullptr, SENSOR_TASK_CORE);
  if (ok != pdPASS) {
    // The relay was set OFF in setup() and nothing else can turn it on.
    Serial.println(F("[FATAL] Could not start the sensor task: heater stays OFF"));
  }
}

void sensorsGetSnapshot(SensorSnapshot& out) {
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  out = s_shared;
  xSemaphoreGive(s_mutex);
}

uint32_t sensorsTrendSequence() {
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  const uint32_t seq = s_trendSeq;
  xSemaphoreGive(s_mutex);
  return seq;
}

void sensorsGetTrend(float out[TREND_POINTS]) {
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  for (uint16_t i = 0; i < TREND_POINTS; ++i) out[i] = s_trend[(s_trendHead + i) % TREND_POINTS];
  xSemaphoreGive(s_mutex);
}

ClarityClass sensorsClassifyClarity(float pct) {
  if (pct >= CLARITY_CLEAR_MIN_PCT)  return ClarityClass::CLEAR;
  if (pct >= CLARITY_CLOUDY_MIN_PCT) return ClarityClass::CLOUDY;
  return ClarityClass::DIRTY;
}

const char* clarityClassText(ClarityClass c) {
  switch (c) {
    case ClarityClass::CLEAR:  return "CLEAR";
    case ClarityClass::CLOUDY: return "CLOUDY";
    case ClarityClass::DIRTY:  return "DIRTY";
  }
  return "?";
}

const char* waterFaultText(WaterFault f) {
  switch (f) {
    case WaterFault::NONE:           return "OK";
    case WaterFault::PENDING:        return "waiting for first reading";
    case WaterFault::NOT_FOUND:      return "sensor not found";
    case WaterFault::DISCONNECTED:   return "sensor disconnected";
    case WaterFault::POWER_ON_VALUE: return "sensor reset (85 C)";
    case WaterFault::OUT_OF_RANGE:   return "reading out of range";
  }
  return "?";
}

float celsiusToFahrenheit(float c) { return c * FAHRENHEIT_SCALE + FAHRENHEIT_OFFSET; }
