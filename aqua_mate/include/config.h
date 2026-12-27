// =====================================================================
//  config.h - every pin, default, limit and tuning value of Aqua Mate.
//
//  The display/touch pins are NOT here: TFT_eSPI is compiled as a
//  separate library and only sees the build flags in platformio.ini.
// =====================================================================
#pragma once

#include <stddef.h>
#include <stdint.h>

#if !defined(USER_SETUP_LOADED) || !defined(TOUCH_CS)
#error "TFT_eSPI setup flags are missing: build with the provided platformio.ini"
#endif

// ---------------------------------------------------------------------
//  Pins (fixed wiring, do not change)
// ---------------------------------------------------------------------
constexpr uint8_t PIN_DS18B20   = 27;   // 4.7k pull-up to 3V3
constexpr uint8_t PIN_DHT       = 4;
constexpr uint8_t PIN_RELAY     = 26;   // heater
constexpr uint8_t PIN_PUMP_RELAY = 25;
constexpr uint8_t PIN_WATER_LEVEL = 32;  // ADC1; power the sensor from 3V3, NOT 5V
constexpr uint8_t PIN_TURBIDITY = 35;   // ADC1, input-only
constexpr uint8_t PIN_PH        = 34;   // ADC1, input-only

// ---------------------------------------------------------------------
//  Relay
// ---------------------------------------------------------------------
// Most opto-isolated relay boards switch ON when IN is pulled LOW.
// Set to false for boards that switch ON with a HIGH input.
constexpr bool RELAY_ACTIVE_LOW = true;
constexpr bool PUMP_RELAY_ACTIVE_LOW = true;
// Pump taps closer together than this are ignored (touch bounce).
constexpr uint32_t PUMP_MIN_TOGGLE_MS = 500;

// ---------------------------------------------------------------------
//  Serial
// ---------------------------------------------------------------------
constexpr uint32_t SERIAL_BAUD               = 115200;
// Large TX buffer so a status line never blocks the sensor task waiting
// for the UART (one line is ~200 bytes; 115200 baud drains ~11 kB/s).
constexpr size_t   SERIAL_TX_BUFFER_BYTES    = 1024;
constexpr uint32_t SERIAL_REPORT_INTERVAL_MS = 1000;
constexpr size_t   SERIAL_LINE_BYTES         = 384;

// ---------------------------------------------------------------------
//  Tasks and watchdog
// ---------------------------------------------------------------------
constexpr uint32_t SENSOR_TASK_STACK_BYTES = 8192;
// Above the Arduino loop task (priority 1) so UI rendering can never
// delay heater decisions.
constexpr uint32_t SENSOR_TASK_PRIORITY    = 3;
// Core 0 is idle without WiFi/BT; LVGL runs in loopTask on core 1.
constexpr int      SENSOR_TASK_CORE        = 0;
constexpr uint32_t SENSOR_TASK_PERIOD_MS   = 100;
// A hung sensor task triggers a panic reset; setup() then forces the
// relay OFF before anything else runs.
constexpr uint32_t SENSOR_WDT_TIMEOUT_S    = 5;

constexpr size_t   UI_TASK_STACK_BYTES     = 12 * 1024;  // Arduino loopTask
constexpr uint32_t UI_MIN_SLEEP_MS         = 1;
constexpr uint32_t UI_MAX_SLEEP_MS         = 10;
constexpr uint32_t UI_REFRESH_INTERVAL_MS  = 250;

// ---------------------------------------------------------------------
//  Display (landscape)
// ---------------------------------------------------------------------
constexpr int32_t  SCREEN_WIDTH      = 320;
constexpr int32_t  SCREEN_HEIGHT     = 240;
constexpr uint8_t  DISPLAY_ROTATION  = 1;
constexpr int32_t  DRAW_BUF_LINES    = 40;    // 320 x 40 x 2 B = 25.6 kB
constexpr size_t   BYTES_PER_PIXEL   = 2;     // RGB565

// ---------------------------------------------------------------------
//  Touch (XPT2046 through TFT_eSPI, polled: T_IRQ not connected)
// ---------------------------------------------------------------------
constexpr uint16_t TOUCH_Z_THRESHOLD      = 400;   // raw pressure units
// Two samples taken back to back must agree within this many raw units,
// otherwise the finger is still landing/lifting and the sample is noise.
constexpr uint16_t TOUCH_RAW_JITTER_MAX   = 40;
constexpr uint32_t TOUCH_BOOT_HOLD_MS     = 1000;  // hold at boot = recalibrate
constexpr uint32_t TOUCH_POLL_MS          = 20;
constexpr uint8_t  TOUCH_RELEASE_MISSES   = 3;     // consecutive misses = released
// A good calibration spans most of the 12-bit ADC range on both axes.
constexpr uint16_t TOUCH_CAL_MIN_SPAN     = 1000;
constexpr uint8_t  TOUCH_CAL_FLAGS_MAX    = 7;     // rotate | invX<<1 | invY<<2
constexpr uint8_t  TOUCH_CAL_MARKER_PX    = 15;
constexpr size_t   TOUCH_CAL_PARAM_COUNT  = 5;     // TFT_eSPI format
constexpr uint8_t  BOOT_TEXT_FONT         = 2;     // TFT_eSPI built-in font (16 px)
constexpr int32_t  BOOT_TEXT_LINE_PX      = 24;

// ---------------------------------------------------------------------
//  DS18B20 water temperature
// ---------------------------------------------------------------------
constexpr uint8_t  DS18B20_RESOLUTION_BITS = 12;    // needs 750 ms per conversion
constexpr uint32_t WATER_READ_INTERVAL_MS  = 1200;
constexpr float    WATER_TEMP_MIN_C        = -55.0f;
constexpr float    WATER_TEMP_MAX_C        = 125.0f;
// Power-on reset value of the scratchpad: seen after a brown-out or
// when a sensor is plugged in, never a real reading here.
constexpr float    DS18B20_POWER_ON_C      = 85.0f;
constexpr float    WATER_EMA_ALPHA         = 0.3f;
// After this many failed reads, search the bus again in case a
// different sensor (new ROM address) was plugged in.
constexpr uint8_t  WATER_RESCAN_AFTER_FAILS = 3;

// ---------------------------------------------------------------------
//  DHT11 air temperature / humidity
// ---------------------------------------------------------------------
constexpr uint32_t DHT_READ_INTERVAL_MS = 2500;   // DHT11 needs >= 2 s

// ---------------------------------------------------------------------
//  ADC
// ---------------------------------------------------------------------
constexpr uint8_t  ADC_RESOLUTION_BITS = 12;
constexpr float    MILLIVOLTS_PER_VOLT = 1000.0f;

// ---------------------------------------------------------------------
//  Turbidity / clarity
// ---------------------------------------------------------------------
constexpr uint32_t TURBIDITY_READ_INTERVAL_MS  = 2000;
constexpr uint8_t  TURBIDITY_SAMPLES           = 20;
constexpr uint32_t TURBIDITY_SAMPLE_SPACING_US = 200;
constexpr float    TURBIDITY_DIVIDER_RATIO     = 2.0f;   // 10k/10k
constexpr float    TURBIDITY_NO_SIGNAL_V       = 0.10f;
constexpr float    CLEAR_WATER_V_DEFAULT       = 4.20f;
constexpr float    CLEAR_WATER_V_MIN           = 2.00f;  // accepted when calibrating
constexpr float    CLEAR_WATER_V_MAX           = 5.00f;
constexpr float    CLARITY_MAX_PCT             = 100.0f;
constexpr float    CLARITY_CLEAR_MIN_PCT       = 95.0f;  // >= 95 CLEAR
constexpr float    CLARITY_CLOUDY_MIN_PCT      = 80.0f;  // 80..95 CLOUDY, < 80 DIRTY

// ---------------------------------------------------------------------
//  Water level (3-pin analog sensor: S / + / -)
// ---------------------------------------------------------------------
constexpr uint32_t LEVEL_READ_INTERVAL_MS  = 1000;
constexpr uint8_t  LEVEL_SAMPLES           = 20;
constexpr uint32_t LEVEL_SAMPLE_SPACING_US = 200;
// Tune these two for your sensor and water: tap the LEVEL card to see the
// live voltage with the strip dry (0 %) and at your full mark (100 %).
constexpr float    LEVEL_EMPTY_V           = 0.15f;
constexpr float    LEVEL_FULL_V            = 1.80f;
constexpr float    LEVEL_LOW_BELOW_PCT     = 30.0f;
static_assert(LEVEL_FULL_V > LEVEL_EMPTY_V, "LEVEL_FULL_V must exceed LEVEL_EMPTY_V");

// ---------------------------------------------------------------------
//  pH (PH-4502C)
// ---------------------------------------------------------------------
constexpr uint32_t PH_READ_INTERVAL_MS  = 2000;
constexpr uint8_t  PH_SAMPLES           = 31;
constexpr uint8_t  PH_TRIM_EACH_SIDE    = 5;     // trimmed mean of the middle 21
constexpr uint32_t PH_SAMPLE_SPACING_US = 500;   // spreads samples over ~15 ms of mains ripple
constexpr float    PH_DIVIDER_RATIO     = 1.5f;  // 10k/20k
constexpr float    PH_EMA_ALPHA         = 0.3f;
constexpr float    PH_BUFFER_NEUTRAL    = 7.0f;
constexpr float    PH_BUFFER_ACID       = 4.0f;
constexpr float    PH7_V_DEFAULT        = 2.50f;
constexpr float    PH4_V_DEFAULT        = 3.04f; // voltage rises as pH falls
constexpr float    PH_CAL_V_MIN         = 0.50f; // plausible probe voltages
constexpr float    PH_CAL_V_MAX         = 4.50f;
// The pH 4 voltage must exceed the pH 7 voltage by at least this much;
// less means the wrong buffer, a dead probe, or reversed calibration.
constexpr float    PH_CAL_MIN_SPAN_V    = 0.10f;
constexpr float    PH_MIN               = 0.0f;
constexpr float    PH_MAX               = 14.0f;

// ---------------------------------------------------------------------
//  Heater (SAFETY CRITICAL)
// ---------------------------------------------------------------------
constexpr float    HEATER_ON_DEFAULT_C      = 20.0f;
constexpr float    HEATER_OFF_DEFAULT_C     = 22.0f;
constexpr float    HEATER_HARD_LIMIT_C      = 34.0f;  // OFF at/above, whatever the settings
constexpr float    HEATER_MIN_HYSTERESIS_C  = 0.5f;   // OFF >= ON + this
constexpr float    HEATER_SETPOINT_STEP_C   = 0.5f;
constexpr float    HEATER_ON_MIN_C          = 10.0f;
// OFF must stay below the hard limit, so the thermostat always acts first.
constexpr float    HEATER_OFF_MAX_C         = HEATER_HARD_LIMIT_C - HEATER_SETPOINT_STEP_C;
constexpr uint32_t HEATER_MAX_DATA_AGE_MS   = 5000;
constexpr uint32_t HEATER_MIN_OFF_TIME_MS   = 10000;

// ---------------------------------------------------------------------
//  Temperature colour bands (dashboard)
// ---------------------------------------------------------------------
constexpr float TEMP_COLD_BELOW_C = 20.0f;   // < 20 COLD
constexpr float TEMP_HIGH_ABOVE_C = 32.0f;   // > 32 HIGH, otherwise IDEAL
constexpr float FAHRENHEIT_SCALE  = 1.8f;
constexpr float FAHRENHEIT_OFFSET = 32.0f;

// ---------------------------------------------------------------------
//  Trend (RAM only, lost on reboot)
// ---------------------------------------------------------------------
constexpr uint16_t TREND_POINTS         = 60;      // one per minute
constexpr uint32_t TREND_INTERVAL_MS    = 60000;
constexpr int32_t  TREND_VALUE_SCALE    = 10;      // chart stores 0.1 C integers
constexpr float    TREND_MIN_SPAN_C     = 2.0f;    // y-axis never tighter than this
constexpr float    TREND_MARGIN_C       = 0.5f;
constexpr uint8_t  TREND_H_DIVISIONS    = 3;
constexpr uint8_t  TREND_V_DIVISIONS    = 5;       // a line every 10 min
constexpr int32_t  TREND_POINT_PX       = 3;

// ---------------------------------------------------------------------
//  Calibration screen
// ---------------------------------------------------------------------
constexpr uint8_t  CAL_STABLE_SAMPLES   = 5;       // 5 readings x 2 s = 10 s window
constexpr float    CAL_STABLE_SPAN_V    = 0.010f;

// ---------------------------------------------------------------------
//  Settings storage (NVS)
// ---------------------------------------------------------------------
#define NVS_NAMESPACE "aquamate"
constexpr uint8_t SETTINGS_SCHEMA_VERSION = 1;

// ---------------------------------------------------------------------
//  UI theme (0xRRGGBB)
// ---------------------------------------------------------------------
constexpr uint32_t UI_COLOR_BG          = 0x07111F;
constexpr uint32_t UI_COLOR_HEADER      = 0x0B1F3A;
constexpr uint32_t UI_COLOR_CARD        = 0x10284A;
constexpr uint32_t UI_COLOR_CARD_BORDER = 0x1E4272;
constexpr uint32_t UI_COLOR_BUTTON      = 0x145A7A;
constexpr uint32_t UI_COLOR_ACCENT      = 0x00D4FF;  // cyan
constexpr uint32_t UI_COLOR_TEXT        = 0xFFFFFF;
constexpr uint32_t UI_COLOR_MUTED       = 0x8FA6C4;
constexpr uint32_t UI_COLOR_COLD        = 0x00E5FF;
constexpr uint32_t UI_COLOR_IDEAL       = 0x2EE66B;
constexpr uint32_t UI_COLOR_HIGH        = 0xFF4040;
constexpr uint32_t UI_COLOR_WARN        = 0xFFB020;
constexpr uint32_t UI_COLOR_HEAT        = 0xFF8A1F;
constexpr uint32_t UI_COLOR_DANGER_BG   = 0x5A1020;

// ---------------------------------------------------------------------
//  UI layout (pixels)
// ---------------------------------------------------------------------
constexpr int32_t UI_HEADER_H        = 44;
constexpr int32_t UI_TOUCH_MIN       = 40;   // minimum touch target
constexpr int32_t UI_ICON_BTN_W      = 44;
constexpr int32_t UI_TEXT_BTN_W      = 64;
constexpr int32_t UI_PAD             = 4;
constexpr int32_t UI_GAP             = 4;
constexpr int32_t UI_RADIUS          = 8;
constexpr int32_t UI_BORDER          = 1;
constexpr int32_t UI_WATER_CARD_W    = 148;
constexpr int32_t UI_STATUS_DOT      = 12;
constexpr int32_t UI_SWATCH          = 16;
constexpr int32_t UI_CHART_AXIS_W    = 40;
constexpr int32_t UI_STEP_VALUE_W    = 76;
constexpr int32_t UI_MODE_SWITCH_W   = 150;
constexpr int32_t UI_CAL_BTN_W       = 140;
constexpr int32_t UI_MSGBOX_W        = 292;
constexpr int32_t UI_CAL_BUTTON_H    = 44;
constexpr int32_t UI_SMALL_CARD_PAD_V = 2;
constexpr int32_t UI_CHIP_PAD_H      = 8;
constexpr int32_t UI_CHIP_PAD_V      = 2;
constexpr int32_t UI_CHART_LINE_W    = 2;
constexpr int32_t UI_SCROLLBAR_W     = 4;
