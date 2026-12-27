// =====================================================================
//  Aqua Mate - aquarium monitor and heater controller
//
//  Tasks:
//   - "sensors" (core 0, priority 3): reads every sensor, runs the heater
//     logic and prints the serial report. Never touches LVGL or SPI.
//   - loopTask (core 1, priority 1): the UI. The only user of LVGL and of
//     the SPI bus (TFT + touch).
//  Data flows one way through a mutex-protected snapshot (sensors.h);
//  settings flow the other way through settings.h.
// =====================================================================
#include <Arduino.h>
#include <lvgl.h>

#include "config.h"
#include "display.h"
#include "heater.h"
#include "pump.h"
#include "sensors.h"
#include "settings.h"
#include "ui.h"

// LVGL rendering needs more stack than the Arduino default of 8 kB.
SET_LOOP_TASK_STACK_SIZE(UI_TASK_STACK_BYTES);

void setup() {
  // SAFETY: both relays OFF before anything else, including Serial.
  heaterInit();
  pumpInit();

  // Must be set before begin(); see SERIAL_TX_BUFFER_BYTES.
  Serial.setTxBufferSize(SERIAL_TX_BUFFER_BYTES);
  Serial.begin(SERIAL_BAUD);
  Serial.println(F("\n[INFO] Aqua Mate starting"));

  settingsInit();
  sensorsInit();
  // The heater is controlled from here on, even while the touch
  // calibration screen below waits for the user.
  sensorsStartTask();

  displayInit();
  uiInit();
  Serial.println(F("[INFO] UI ready"));
}

void loop() {
  if (uiConsumeTouchCalRequest()) {
    displayRunTouchCalibration();
  }

  const uint32_t nextMs = lv_timer_handler();

  // Not a fixed delay: sleep only until LVGL's next timer is due (capped
  // so touch stays responsive). Blocking here lets the scheduler run the
  // idle task on this core instead of spinning.
  const uint32_t sleepMs = constrain(nextMs, UI_MIN_SLEEP_MS, UI_MAX_SLEEP_MS);
  vTaskDelay(pdMS_TO_TICKS(sleepMs));
}
