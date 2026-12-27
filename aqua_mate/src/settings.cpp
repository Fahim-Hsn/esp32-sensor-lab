// settings.cpp - see settings.h
#include "settings.h"

#include <Preferences.h>
#include <math.h>

namespace {

// NVS keys (max 15 characters each)
constexpr const char* KEY_VERSION   = "ver";
constexpr const char* KEY_HEAT_ON   = "hOn";
constexpr const char* KEY_HEAT_OFF  = "hOff";
constexpr const char* KEY_HEAT_MODE = "hMode";
constexpr const char* KEY_CLEAR_V   = "clrV";
constexpr const char* KEY_PH7_V     = "ph7V";
constexpr const char* KEY_PH4_V     = "ph4V";
constexpr const char* KEY_PH7_OK    = "ph7Ok";
constexpr const char* KEY_PH4_OK    = "ph4Ok";
constexpr const char* KEY_TOUCH_CAL = "tcal";

SemaphoreHandle_t s_mutex = nullptr;
Settings          s_live;

bool inRange(float v, float lo, float hi) { return !isnan(v) && v >= lo && v <= hi; }

// Repairs anything that cannot be trusted (corrupt flash, older schema,
// out-of-range values) so the rest of the firmware never sees bad data.
void sanitize(Settings& s) {
  const Settings d = settingsDefaults();

  if (isnan(s.heaterOnC))  s.heaterOnC  = d.heaterOnC;
  if (isnan(s.heaterOffC)) s.heaterOffC = d.heaterOffC;
  settingsConstrainHeater(s, true);

  // An unknown mode value is treated as OFF: never heat on doubtful data.
  if (s.heaterMode != HeaterMode::AUTO && s.heaterMode != HeaterMode::OFF) {
    s.heaterMode = HeaterMode::OFF;
  }

  if (!inRange(s.clearWaterV, CLEAR_WATER_V_MIN, CLEAR_WATER_V_MAX)) {
    s.clearWaterV = d.clearWaterV;
  }

  const bool phPlausible = inRange(s.ph7V, PH_CAL_V_MIN, PH_CAL_V_MAX) &&
                           inRange(s.ph4V, PH_CAL_V_MIN, PH_CAL_V_MAX) &&
                           (s.ph4V - s.ph7V) >= PH_CAL_MIN_SPAN_V;
  if (!phPlausible) {
    s.ph7V = d.ph7V;
    s.ph4V = d.ph4V;
    s.ph7Calibrated = false;
    s.ph4Calibrated = false;
  }
}

bool writeAll(const Settings& s) {
  Preferences p;
  if (!p.begin(NVS_NAMESPACE, false)) return false;
  bool ok = true;
  ok &= p.putUChar(KEY_VERSION, SETTINGS_SCHEMA_VERSION) > 0;
  ok &= p.putFloat(KEY_HEAT_ON, s.heaterOnC) > 0;
  ok &= p.putFloat(KEY_HEAT_OFF, s.heaterOffC) > 0;
  ok &= p.putUChar(KEY_HEAT_MODE, static_cast<uint8_t>(s.heaterMode)) > 0;
  ok &= p.putFloat(KEY_CLEAR_V, s.clearWaterV) > 0;
  ok &= p.putFloat(KEY_PH7_V, s.ph7V) > 0;
  ok &= p.putFloat(KEY_PH4_V, s.ph4V) > 0;
  ok &= p.putBool(KEY_PH7_OK, s.ph7Calibrated) > 0;
  ok &= p.putBool(KEY_PH4_OK, s.ph4Calibrated) > 0;
  p.end();
  return ok;
}

void setLive(const Settings& s) {
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  s_live = s;
  xSemaphoreGive(s_mutex);
}

}  // namespace

Settings settingsDefaults() {
  Settings d;
  d.heaterOnC     = HEATER_ON_DEFAULT_C;
  d.heaterOffC    = HEATER_OFF_DEFAULT_C;
  d.heaterMode    = HeaterMode::AUTO;
  d.clearWaterV   = CLEAR_WATER_V_DEFAULT;
  d.ph7V          = PH7_V_DEFAULT;
  d.ph4V          = PH4_V_DEFAULT;
  d.ph7Calibrated = false;
  d.ph4Calibrated = false;
  return d;
}

void settingsInit() {
  s_mutex = xSemaphoreCreateMutex();
  Settings s = settingsDefaults();

  // Opened read-write: a read-only open fails on the very first boot
  // because the namespace does not exist yet.
  Preferences p;
  if (p.begin(NVS_NAMESPACE, false)) {
    if (p.getUChar(KEY_VERSION, 0) == SETTINGS_SCHEMA_VERSION) {
      s.heaterOnC     = p.getFloat(KEY_HEAT_ON, s.heaterOnC);
      s.heaterOffC    = p.getFloat(KEY_HEAT_OFF, s.heaterOffC);
      s.heaterMode    = static_cast<HeaterMode>(p.getUChar(KEY_HEAT_MODE, static_cast<uint8_t>(s.heaterMode)));
      s.clearWaterV   = p.getFloat(KEY_CLEAR_V, s.clearWaterV);
      s.ph7V          = p.getFloat(KEY_PH7_V, s.ph7V);
      s.ph4V          = p.getFloat(KEY_PH4_V, s.ph4V);
      s.ph7Calibrated = p.getBool(KEY_PH7_OK, false);
      s.ph4Calibrated = p.getBool(KEY_PH4_OK, false);
    }
    p.end();
  } else {
    Serial.println(F("[ERROR] NVS: cannot open settings, using defaults"));
  }

  sanitize(s);
  s_live = s;  // no other task exists yet
}

Settings settingsGet() {
  xSemaphoreTake(s_mutex, portMAX_DELAY);
  const Settings copy = s_live;
  xSemaphoreGive(s_mutex);
  return copy;
}

void settingsConstrainHeater(Settings& s, bool keepOnTemp) {
  const float onMax = HEATER_OFF_MAX_C - HEATER_MIN_HYSTERESIS_C;
  s.heaterOnC  = constrain(s.heaterOnC, HEATER_ON_MIN_C, onMax);
  s.heaterOffC = constrain(s.heaterOffC, HEATER_ON_MIN_C + HEATER_MIN_HYSTERESIS_C, HEATER_OFF_MAX_C);

  if (s.heaterOffC < s.heaterOnC + HEATER_MIN_HYSTERESIS_C) {
    if (keepOnTemp) {
      s.heaterOffC = s.heaterOnC + HEATER_MIN_HYSTERESIS_C;
    } else {
      s.heaterOnC = s.heaterOffC - HEATER_MIN_HYSTERESIS_C;
    }
  }
}

bool settingsSave(const Settings& in) {
  Settings s = in;
  sanitize(s);
  // Apply first, so the heater uses the new limits even if flash fails.
  // NVS is written outside the mutex: a flash erase can take tens of ms
  // and the sensor task must not wait on it.
  setLive(s);
  const bool ok = writeAll(s);
  if (!ok) Serial.println(F("[ERROR] NVS: failed to save settings"));
  return ok;
}

bool settingsRestoreDefaults() {
  return settingsSave(settingsDefaults());
}

const char* settingsCheckPhPoint(const Settings& current, bool isPh7, float probeV) {
  if (!inRange(probeV, PH_CAL_V_MIN, PH_CAL_V_MAX)) {
    return "Probe voltage is outside the plausible range. Check the probe and module wiring.";
  }
  const float v7 = isPh7 ? probeV : current.ph7V;
  const float v4 = isPh7 ? current.ph4V : probeV;
  if ((v4 - v7) < PH_CAL_MIN_SPAN_V) {
    return isPh7 ? "This voltage is too close to (or above) the pH 4 point. Is the probe in pH 7 buffer?"
                 : "This voltage is too close to (or below) the pH 7 point. Is the probe in pH 4 buffer?";
  }
  return nullptr;
}

const char* settingsCheckClearWater(float sensorV) {
  if (!inRange(sensorV, CLEAR_WATER_V_MIN, CLEAR_WATER_V_MAX)) {
    return "Sensor voltage is too low or too high for clear water. Check the sensor and that the water is clean.";
  }
  return nullptr;
}

bool settingsTouchCalLooksValid(const uint16_t cal[TOUCH_CAL_PARAM_COUNT]) {
  // cal[1] and cal[3] are the raw spans of the X and Y axes.
  return cal[1] >= TOUCH_CAL_MIN_SPAN && cal[3] >= TOUCH_CAL_MIN_SPAN && cal[4] <= TOUCH_CAL_FLAGS_MAX;
}

bool settingsLoadTouchCal(uint16_t cal[TOUCH_CAL_PARAM_COUNT]) {
  Preferences p;
  if (!p.begin(NVS_NAMESPACE, false)) return false;
  const size_t expected = TOUCH_CAL_PARAM_COUNT * sizeof(uint16_t);
  bool ok = p.getBytesLength(KEY_TOUCH_CAL) == expected &&
            p.getBytes(KEY_TOUCH_CAL, cal, expected) == expected;
  p.end();
  return ok && settingsTouchCalLooksValid(cal);
}

bool settingsSaveTouchCal(const uint16_t cal[TOUCH_CAL_PARAM_COUNT]) {
  Preferences p;
  if (!p.begin(NVS_NAMESPACE, false)) return false;
  const size_t bytes = TOUCH_CAL_PARAM_COUNT * sizeof(uint16_t);
  const bool ok = p.putBytes(KEY_TOUCH_CAL, cal, bytes) == bytes;
  p.end();
  return ok;
}
