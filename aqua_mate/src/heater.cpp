// heater.cpp - see heater.h
#include "heater.h"

namespace {

bool     s_relayOn   = false;
uint32_t s_lastOffMs = 0;

void writeRelay(bool on) {
  // ON drives the "active" level; OFF drives the opposite one.
  const bool levelHigh = (on != RELAY_ACTIVE_LOW);
  digitalWrite(PIN_RELAY, levelHigh ? HIGH : LOW);
}

}  // namespace

void heaterInit() {
  // Set the OFF level in the output latch BEFORE enabling the output
  // driver, so the pin never shows the ON level, not even for a moment.
  writeRelay(false);
  pinMode(PIN_RELAY, OUTPUT);
  writeRelay(false);
  s_relayOn = false;
  // Treat boot as a switch-off: a crash/reboot loop then cannot cycle
  // the heater faster than the minimum off time.
  s_lastOffMs = millis();
}

HeaterStatus heaterUpdate(const HeaterInput& in, const Settings& cfg, uint32_t nowMs) {
  HeaterStatus st{};
  st.mode = cfg.heaterMode;

  bool want = s_relayOn;
  HeaterReason reason;

  // Order matters: every safety condition is checked before the
  // thermostat, so nothing below can switch the relay ON past them.
  const bool stale = (nowMs - in.waterTimestampMs) > HEATER_MAX_DATA_AGE_MS;

  if (cfg.heaterMode != HeaterMode::AUTO) {
    want = false;
    reason = HeaterReason::MODE_OFF;
  } else if (!in.waterValid) {
    want = false;
    reason = HeaterReason::SENSOR_INVALID;
  } else if (stale) {
    want = false;
    reason = HeaterReason::SENSOR_STALE;
  } else if (in.waterRawC >= HEATER_HARD_LIMIT_C || in.waterFilteredC >= HEATER_HARD_LIMIT_C) {
    // The raw value is checked too: the EMA lags a fast temperature rise.
    want = false;
    reason = HeaterReason::OVER_LIMIT;
  } else if (in.waterFilteredC >= cfg.heaterOffC) {
    want = false;
    reason = HeaterReason::AT_TARGET;
  } else if (in.waterFilteredC < cfg.heaterOnC) {
    want = true;
    reason = HeaterReason::HEATING;
  } else {
    // Inside the hysteresis band: keep the current state.
    reason = s_relayOn ? HeaterReason::HEATING : HeaterReason::IDLE;
  }

  if (want && !s_relayOn) {
    const uint32_t offFor = nowMs - s_lastOffMs;
    if (offFor < HEATER_MIN_OFF_TIME_MS) {
      want = false;
      reason = HeaterReason::LOCKOUT;
      st.lockoutRemainingMs = HEATER_MIN_OFF_TIME_MS - offFor;
    }
  }

  if (s_relayOn && !want) s_lastOffMs = nowMs;
  s_relayOn = want;
  // Rewritten every cycle (cheap) so any glitch on the pin is corrected.
  writeRelay(s_relayOn);

  st.relayOn = s_relayOn;
  st.reason = reason;
  return st;
}

const char* heaterReasonText(HeaterReason r) {
  switch (r) {
    case HeaterReason::MODE_OFF:       return "mode OFF";
    case HeaterReason::SENSOR_INVALID: return "sensor fault";
    case HeaterReason::SENSOR_STALE:   return "no recent data";
    case HeaterReason::OVER_LIMIT:     return "over limit";
    case HeaterReason::AT_TARGET:      return "at target";
    case HeaterReason::IDLE:           return "idle";
    case HeaterReason::HEATING:        return "heating";
    case HeaterReason::LOCKOUT:        return "min off time";
  }
  return "?";
}
