// display.cpp - see display.h
#include "display.h"

#include <Arduino.h>
#include <TFT_eSPI.h>
#include <esp_heap_caps.h>
#include <lvgl.h>

#include "config.h"
#include "settings.h"

namespace {

TFT_eSPI      s_tft;
uint16_t      s_cal[TOUCH_CAL_PARAM_COUNT];
lv_display_t* s_disp    = nullptr;
lv_indev_t*   s_indev   = nullptr;
int32_t       s_lastX   = 0;
int32_t       s_lastY   = 0;
bool          s_pressed = false;

uint32_t tickCb() { return millis(); }

void logCb(lv_log_level_t level, const char* buf) {
  (void)level;
  Serial.print(buf);  // LVGL already ends each message with '\n'
}

void flushCb(lv_display_t* disp, const lv_area_t* area, uint8_t* pxMap) {
  const uint32_t w = lv_area_get_width(area);
  const uint32_t h = lv_area_get_height(area);
  s_tft.startWrite();
  s_tft.setAddrWindow(area->x1, area->y1, w, h);
  s_tft.pushPixels(pxMap, w * h);  // byte-swapped, see setSwapBytes() below
  s_tft.endWrite();
  lv_display_flush_ready(disp);
}

// Same maths as TFT_eSPI::convertRawXY(), but in signed 32-bit with
// clamping: the library version wraps around for touches just outside
// the calibrated area (uint16_t underflow), which makes the pointer jump
// to the far edge.
void rawToScreen(uint16_t rawX, uint16_t rawY, int32_t& x, int32_t& y) {
  const bool rotate = s_cal[4] & 0x01;
  const bool invX   = s_cal[4] & 0x02;
  const bool invY   = s_cal[4] & 0x04;
  const int32_t ax  = rotate ? rawY : rawX;
  const int32_t ay  = rotate ? rawX : rawY;
  int32_t sx = (ax - static_cast<int32_t>(s_cal[0])) * SCREEN_WIDTH / s_cal[1];
  int32_t sy = (ay - static_cast<int32_t>(s_cal[2])) * SCREEN_HEIGHT / s_cal[3];
  if (invX) sx = SCREEN_WIDTH - sx;
  if (invY) sy = SCREEN_HEIGHT - sy;
  x = constrain(sx, 0, SCREEN_WIDTH - 1);
  y = constrain(sy, 0, SCREEN_HEIGHT - 1);
}

// Polled (T_IRQ is not connected). TFT_eSPI::getTouch() is not used
// because it calls delay() several times per poll; this version takes
// two raw samples back to back and never waits.
void touchReadCb(lv_indev_t* indev, lv_indev_data_t* data) {
  (void)indev;
  data->point.x = s_lastX;
  data->point.y = s_lastY;

  if (s_tft.getTouchRawZ() < TOUCH_Z_THRESHOLD) {
    s_pressed = false;
    data->state = LV_INDEV_STATE_RELEASED;
    return;
  }

  uint16_t x1, y1, x2, y2;
  s_tft.getTouchRaw(&x1, &y1);
  s_tft.getTouchRaw(&x2, &y2);
  const bool stable = abs(static_cast<int>(x1) - static_cast<int>(x2)) <= TOUCH_RAW_JITTER_MAX &&
                      abs(static_cast<int>(y1) - static_cast<int>(y2)) <= TOUCH_RAW_JITTER_MAX;
  // Pressure is checked again: a finger lifting between the samples
  // gives coordinates near the panel edge.
  if (!stable || s_tft.getTouchRawZ() < TOUCH_Z_THRESHOLD) {
    data->state = s_pressed ? LV_INDEV_STATE_PRESSED : LV_INDEV_STATE_RELEASED;
    return;
  }

  rawToScreen((x1 + x2) / 2, (y1 + y2) / 2, s_lastX, s_lastY);
  s_pressed = true;
  data->point.x = s_lastX;
  data->point.y = s_lastY;
  data->state = LV_INDEV_STATE_PRESSED;
}

void showMessage(const char* line1, const char* line2) {
  s_tft.fillScreen(TFT_BLACK);
  s_tft.setTextColor(TFT_WHITE, TFT_BLACK);
  s_tft.setTextDatum(MC_DATUM);
  s_tft.drawString(line1, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 - BOOT_TEXT_LINE_PX / 2, BOOT_TEXT_FONT);
  s_tft.drawString(line2, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2 + BOOT_TEXT_LINE_PX / 2, BOOT_TEXT_FONT);
}

// The waits below only run during calibration, before LVGL starts or
// while it is deliberately paused for calibration. The heater keeps
// running in the sensor task.
void waitForRelease() {
  uint8_t misses = 0;
  while (misses < TOUCH_RELEASE_MISSES) {
    misses = (s_tft.getTouchRawZ() < TOUCH_Z_THRESHOLD) ? misses + 1 : 0;
    vTaskDelay(pdMS_TO_TICKS(TOUCH_POLL_MS));
  }
}

bool touchHeldAtBoot() {
  if (s_tft.getTouchRawZ() < TOUCH_Z_THRESHOLD) return false;

  showMessage("Keep holding to", "recalibrate the touch screen");
  const uint32_t start = millis();
  uint8_t misses = 0;
  while (millis() - start < TOUCH_BOOT_HOLD_MS) {
    misses = (s_tft.getTouchRawZ() < TOUCH_Z_THRESHOLD) ? misses + 1 : 0;
    if (misses >= TOUCH_RELEASE_MISSES) {
      s_tft.fillScreen(TFT_BLACK);
      return false;
    }
    vTaskDelay(pdMS_TO_TICKS(TOUCH_POLL_MS));
  }
  showMessage("Release the screen", "to start calibration");
  waitForRelease();
  return true;
}

void runCalibration() {
  bool firstTry = true;
  for (;;) {
    showMessage("TOUCH CALIBRATION", firstTry ? "Tap the arrow in each corner"
                                              : "Not accurate, please try again");
    // A finger still on the glass would be taken as the first corner.
    waitForRelease();
    s_tft.calibrateTouch(s_cal, TFT_CYAN, TFT_BLACK, TOUCH_CAL_MARKER_PX);
    if (settingsTouchCalLooksValid(s_cal)) break;
    firstTry = false;
  }
  if (!settingsSaveTouchCal(s_cal)) {
    Serial.println(F("[ERROR] NVS: touch calibration not saved, it will be asked again at boot"));
  }
  Serial.printf("[INFO] Touch calibration: %u %u %u %u %u\n", s_cal[0], s_cal[1], s_cal[2], s_cal[3], s_cal[4]);
  s_tft.fillScreen(TFT_BLACK);
}

}  // namespace

void displayInit() {
  s_tft.init();
  s_tft.setRotation(DISPLAY_ROTATION);
  // LVGL renders RGB565 in CPU byte order (little-endian), but the
  // ILI9341 expects the high byte first. pushPixels() swaps when set.
  s_tft.setSwapBytes(true);
  s_tft.fillScreen(TFT_BLACK);

  // Calibration is done in the final rotation, so the stored values
  // already include the axis swap/inversion for landscape.
  if (!settingsLoadTouchCal(s_cal)) {
    Serial.println(F("[INFO] No touch calibration stored: starting calibration"));
    runCalibration();
  } else if (touchHeldAtBoot()) {
    Serial.println(F("[INFO] Screen held at boot: recalibrating touch"));
    runCalibration();
  }

  lv_init();
  lv_tick_set_cb(tickCb);
  lv_log_register_print_cb(logCb);

  // Partial rendering into one 320x40 buffer in internal RAM (no PSRAM).
  // A second buffer would not help: pushPixels() is blocking, not DMA.
  const size_t bufBytes = SCREEN_WIDTH * DRAW_BUF_LINES * BYTES_PER_PIXEL;
  void* buf = heap_caps_malloc(bufBytes, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT);
  if (buf == nullptr) {
    Serial.println(F("[FATAL] No RAM for the LVGL draw buffer"));
    abort();  // reboot; setup() forces the relay OFF first
  }

  s_disp = lv_display_create(SCREEN_WIDTH, SCREEN_HEIGHT);
  lv_display_set_color_format(s_disp, LV_COLOR_FORMAT_RGB565);
  lv_display_set_flush_cb(s_disp, flushCb);
  lv_display_set_buffers(s_disp, buf, nullptr, bufBytes, LV_DISPLAY_RENDER_MODE_PARTIAL);

  s_indev = lv_indev_create();
  lv_indev_set_type(s_indev, LV_INDEV_TYPE_POINTER);
  lv_indev_set_read_cb(s_indev, touchReadCb);
}

void displayRunTouchCalibration() {
  runCalibration();
  // Forget the press that started the calibration, then repaint
  // everything LVGL had on screen.
  s_pressed = false;
  lv_indev_reset(s_indev, nullptr);
  lv_obj_invalidate(lv_screen_active());
}
