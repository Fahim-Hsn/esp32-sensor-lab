// ui.h - LVGL screens. No hardware access: data comes from
// sensorsGetSnapshot() and settings*(); call only from the UI task.
#pragma once

void uiInit();  // build every screen once and start the refresh timer

// True once after the user confirmed "recalibrate touch". loop() then
// runs displayRunTouchCalibration(), outside lv_timer_handler().
bool uiConsumeTouchCalRequest();
