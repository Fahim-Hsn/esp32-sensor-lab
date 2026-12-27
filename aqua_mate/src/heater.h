// heater.h - heater relay control and safety interlocks.
//
// heaterInit() must be the first call in setup(). heaterUpdate() is
// called only from the sensor task, which owns the relay.
#pragma once

#include <Arduino.h>
#include "settings.h"

// Why the relay is in its current state (shown on the UI and serial).
enum class HeaterReason : uint8_t {
  MODE_OFF,        // user selected OFF
  SENSOR_INVALID,  // water reading failed
  SENSOR_STALE,    // no valid water reading for HEATER_MAX_DATA_AGE_MS
  OVER_LIMIT,      // at/above HEATER_HARD_LIMIT_C
  AT_TARGET,       // at/above the OFF temperature
  IDLE,            // inside the hysteresis band, relay off
  HEATING,         // relay on
  LOCKOUT,         // wants to heat but the minimum off time has not passed
};

struct HeaterInput {
  bool     waterValid;
  float    waterFilteredC;
  float    waterRawC;
  uint32_t waterTimestampMs;  // time of the last VALID water reading
};

struct HeaterStatus {
  bool         relayOn;
  HeaterMode   mode;
  HeaterReason reason;
  uint32_t     lockoutRemainingMs;
};

void         heaterInit();
HeaterStatus heaterUpdate(const HeaterInput& in, const Settings& cfg, uint32_t nowMs);
const char*  heaterReasonText(HeaterReason r);
