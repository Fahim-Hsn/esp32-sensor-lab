// settings.h - persistent user settings (NVS via Preferences).
//
// Thread safety: the live copy is guarded by a mutex, so the sensor task
// may call settingsGet() while the UI task saves. Only the UI task (and
// setup) may call the functions that write to NVS.
#pragma once

#include <Arduino.h>
#include "config.h"

// Only two modes on purpose: a manual "always on" mode would bypass the
// thermostat and is not offered.
enum class HeaterMode : uint8_t { AUTO = 0, OFF = 1 };

struct Settings {
  float      heaterOnC;      // switch ON below this
  float      heaterOffC;     // switch OFF at or above this
  HeaterMode heaterMode;
  float      clearWaterV;    // turbidity sensor voltage in clear water
  float      ph7V;           // probe voltage in pH 7 buffer
  float      ph4V;           // probe voltage in pH 4 buffer
  bool       ph7Calibrated;
  bool       ph4Calibrated;
};

void     settingsInit();                 // load from NVS (call once in setup)
Settings settingsGet();                  // thread-safe copy of the live settings
Settings settingsDefaults();

// Enforce: ON in range, OFF >= ON + min hysteresis, OFF below the hard
// limit. keepOnTemp chooses which value moves when they conflict.
void     settingsConstrainHeater(Settings& s, bool keepOnTemp);

// Validate, apply immediately, then persist. Returns false if NVS failed
// (the values still apply until the next reboot).
bool     settingsSave(const Settings& s);
bool     settingsRestoreDefaults();      // keeps the touch calibration

// nullptr when acceptable, otherwise a message for the user.
const char* settingsCheckPhPoint(const Settings& current, bool isPh7, float probeV);
const char* settingsCheckClearWater(float sensorV);

bool settingsLoadTouchCal(uint16_t cal[TOUCH_CAL_PARAM_COUNT]);
bool settingsSaveTouchCal(const uint16_t cal[TOUCH_CAL_PARAM_COUNT]);
bool settingsTouchCalLooksValid(const uint16_t cal[TOUCH_CAL_PARAM_COUNT]);
