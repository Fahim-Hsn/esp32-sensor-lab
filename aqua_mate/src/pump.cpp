// pump.cpp - see pump.h
#include "pump.h"

#include <Arduino.h>

#include <atomic>

#include "config.h"

namespace {

std::atomic<bool> s_on{false};

void writeRelay(bool on) {
  const bool levelHigh = (on != PUMP_RELAY_ACTIVE_LOW);
  digitalWrite(PIN_PUMP_RELAY, levelHigh ? HIGH : LOW);
}

}  // namespace

void pumpInit() {
  // OFF level in the latch BEFORE enabling the output (see heaterInit()).
  writeRelay(false);
  pinMode(PIN_PUMP_RELAY, OUTPUT);
  writeRelay(false);
  s_on = false;
}

void pumpSet(bool on) {
  writeRelay(on);
  s_on = on;
  Serial.printf("[INFO] Pump %s\n", on ? "ON" : "OFF");
}

bool pumpIsOn() { return s_on; }
