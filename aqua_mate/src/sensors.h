// sensors.h - sensor reading, filtering and the sensor/heater task.
//
// The sensor task is the only code that touches the sensors and the
// heater relay. Other tasks read results through sensorsGetSnapshot(), which
// copies a mutex-protected struct. Nothing here uses LVGL or SPI.
#pragma once

#include <Arduino.h>
#include "config.h"
#include "heater.h"

struct Reading {
  float    value;
  bool     valid;
  uint32_t timestampMs;  // millis() of the last valid value (0 = never)
};

enum class WaterFault : uint8_t {
  NONE,
  PENDING,         // no conversion finished yet since boot
  NOT_FOUND,       // no DS18B20 answered the bus search
  DISCONNECTED,    // -127 C: no reply or CRC error
  POWER_ON_VALUE,  // exactly 85.0 C: sensor reset / just plugged in
  OUT_OF_RANGE,    // outside -55..125 C
};

enum class ClarityClass : uint8_t { CLEAR, CLOUDY, DIRTY };

struct SensorSnapshot {
  uint32_t     sequence;      // changes on every publish
  Reading      waterC;        // EMA-filtered
  Reading      waterRawC;
  WaterFault   waterFault;
  Reading      airC;
  Reading      humidityPct;
  bool         dhtRead;       // at least one DHT11 read attempted
  Reading      turbidityV;    // sensor-side voltage (divider corrected)
  Reading      clarityPct;    // invalid = no signal
  Reading      levelV;        // water level sensor output
  Reading      levelPct;      // 0 % also when the sensor is unplugged
  Reading      phV;           // sensor-side voltage, smoothed
  Reading      ph;            // invalid = outside 0..14
  bool         phCalibrated;  // both points calibrated by the user
  HeaterStatus heater;
};

void         sensorsInit();       // GPIO/ADC/bus setup; call in setup()
void         sensorsStartTask();  // starts the sensor + heater task
void         sensorsGetSnapshot(SensorSnapshot& out);

// Water temperature history, oldest first, NAN where no data.
uint32_t     sensorsTrendSequence();
void         sensorsGetTrend(float out[TREND_POINTS]);

ClarityClass sensorsClassifyClarity(float pct);
const char*  clarityClassText(ClarityClass c);
const char*  waterFaultText(WaterFault f);
float        celsiusToFahrenheit(float c);
