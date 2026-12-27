// display.h - ILI9341 + XPT2046 through TFT_eSPI, and the LVGL 9 port.
//
// Everything here runs in the UI task (Arduino loopTask). It is the only
// code that uses the SPI bus.
#pragma once

// Initialise the TFT, run touch calibration when needed (first boot, or
// the screen is held during boot), then start LVGL with the display and
// touch drivers.
void displayInit();

// Blocking 4-corner calibration, saved to NVS. Call it from loop(),
// outside lv_timer_handler(). The sensor task keeps running meanwhile.
void displayRunTouchCalibration();
