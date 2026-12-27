// ui.cpp - see ui.h
//
// Every screen is built once in uiInit(). A 250 ms LVGL timer copies the
// sensor snapshot and updates only the labels whose text or colour has
// changed; screens are never rebuilt to show new data.
#include "ui.h"

#include <ctype.h>
#include <lvgl.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "pump.h"
#include "sensors.h"
#include "settings.h"

// UTF-8 degree sign (included in the built-in Montserrat fonts). Always
// follow it with a separate string literal: "\xB0C" would be read as one
// hex escape.
#define DEG "\xC2\xB0"

namespace {

// ---------------------------------------------------------------------
//  Types and state
// ---------------------------------------------------------------------
enum class Action : uint8_t { NONE, SAVE_HEATER, DISCARD_AND_EXIT, RESTORE_DEFAULTS, RECAL_TOUCH, SAVE_CAL };
enum class CalMode : uint8_t { CLEAR_WATER, PH7, PH4 };
enum class StepId : uint8_t { ON_DOWN, ON_UP, OFF_DOWN, OFF_UP };
enum class CardId : uint8_t { PH, CLARITY, AIR, LEVEL, HEATER, PUMP };

struct Band {
  uint32_t    color;
  const char* name;
};

struct SmallCard {
  lv_obj_t* card;
  lv_obj_t* value;
  lv_obj_t* sub;
};

struct DashboardUi {
  lv_obj_t* scr;
  lv_obj_t* statusDot;
  lv_obj_t* statusText;
  lv_obj_t* waterValue;
  lv_obj_t* waterUnit;
  lv_obj_t* waterF;
  lv_obj_t* waterBand;
  lv_obj_t* waterMsg;
  SmallCard ph, clarity, air, level, heater, pump;
} s_dash;

struct TrendUi {
  lv_obj_t*          scr;
  lv_obj_t*          chart;
  lv_chart_series_t* series;
  lv_obj_t*          yTop;
  lv_obj_t*          yBottom;
  lv_obj_t*          now;
  lv_obj_t*          range;
  lv_obj_t*          empty;
  uint32_t           seq;
} s_trend;

struct SettingsUi {
  lv_obj_t* scr;
  lv_obj_t* onValue;
  lv_obj_t* offValue;
  lv_obj_t* mode;
  lv_obj_t* saveBtn;
  lv_obj_t* body;          // scrolling list
  lv_obj_t* calStatus[3];  // indexed by CalMode
  Settings  pending;       // heater edits not saved yet
  bool      dirty;
} s_set;

struct CalUi {
  lv_obj_t* scr;
  lv_obj_t* title;
  lv_obj_t* instructions;
  lv_obj_t* value;
  lv_obj_t* detail;
  lv_obj_t* stable;
  lv_obj_t* stored;
  CalMode   mode;
  float     capturedV;
  float     history[CAL_STABLE_SAMPLES];
  uint8_t   historyCount;
  uint8_t   historyHead;
  uint32_t  lastTimestamp;
} s_cal;

SensorSnapshot s_last{};
uint32_t       s_lastSeq = UINT32_MAX;
bool           s_touchCalRequested = false;

lv_style_t s_styleScreen, s_styleHeader, s_styleCard, s_styleButton;

// Text buffers handed to LVGL are copied by lv_label_set_text(), so one
// scratch buffer is enough.
char s_text[256];

// ---------------------------------------------------------------------
//  Small helpers
// ---------------------------------------------------------------------
lv_color_t hex(uint32_t c) { return lv_color_hex(c); }

void* toUser(uint8_t v) { return reinterpret_cast<void*>(static_cast<uintptr_t>(v)); }
uint8_t fromUser(lv_event_t* e) {
  return static_cast<uint8_t>(reinterpret_cast<uintptr_t>(lv_event_get_user_data(e)));
}

void setText(lv_obj_t* label, const char* text) {
  if (strcmp(lv_label_get_text(label), text) != 0) lv_label_set_text(label, text);
}

void setTextColor(lv_obj_t* obj, uint32_t color) {
  const lv_color_t c = hex(color);
  if (!lv_color_eq(lv_obj_get_style_text_color(obj, LV_PART_MAIN), c)) {
    lv_obj_set_style_text_color(obj, c, LV_PART_MAIN);
  }
}

void setBgColor(lv_obj_t* obj, uint32_t color) {
  const lv_color_t c = hex(color);
  if (!lv_color_eq(lv_obj_get_style_bg_color(obj, LV_PART_MAIN), c)) {
    lv_obj_set_style_bg_color(obj, c, LV_PART_MAIN);
  }
}

void setBorderColor(lv_obj_t* obj, uint32_t color) {
  const lv_color_t c = hex(color);
  if (!lv_color_eq(lv_obj_get_style_border_color(obj, LV_PART_MAIN), c)) {
    lv_obj_set_style_border_color(obj, c, LV_PART_MAIN);
  }
}

void setHidden(lv_obj_t* obj, bool hidden) {
  if (lv_obj_has_flag(obj, LV_OBJ_FLAG_HIDDEN) == hidden) return;
  if (hidden) lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
  else        lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
}

Band tempBand(float c) {
  if (c < TEMP_COLD_BELOW_C) return Band{UI_COLOR_COLD, "COLD"};
  if (c > TEMP_HIGH_ABOVE_C) return Band{UI_COLOR_HIGH, "HIGH"};
  return Band{UI_COLOR_IDEAL, "IDEAL"};
}

uint32_t clarityColor(ClarityClass c) {
  switch (c) {
    case ClarityClass::CLEAR:  return UI_COLOR_IDEAL;
    case ClarityClass::CLOUDY: return UI_COLOR_WARN;
    case ClarityClass::DIRTY:  return UI_COLOR_HIGH;
  }
  return UI_COLOR_TEXT;
}

// ---------------------------------------------------------------------
//  Widget factories
// ---------------------------------------------------------------------
void initStyles() {
  lv_style_init(&s_styleScreen);
  lv_style_set_bg_color(&s_styleScreen, hex(UI_COLOR_BG));
  lv_style_set_bg_opa(&s_styleScreen, LV_OPA_COVER);
  lv_style_set_text_color(&s_styleScreen, hex(UI_COLOR_TEXT));
  lv_style_set_pad_all(&s_styleScreen, 0);
  lv_style_set_pad_gap(&s_styleScreen, 0);

  lv_style_init(&s_styleHeader);
  lv_style_set_bg_color(&s_styleHeader, hex(UI_COLOR_HEADER));
  lv_style_set_bg_opa(&s_styleHeader, LV_OPA_COVER);
  lv_style_set_radius(&s_styleHeader, 0);
  lv_style_set_border_width(&s_styleHeader, UI_BORDER);
  lv_style_set_border_side(&s_styleHeader, LV_BORDER_SIDE_BOTTOM);
  lv_style_set_border_color(&s_styleHeader, hex(UI_COLOR_ACCENT));
  lv_style_set_pad_hor(&s_styleHeader, UI_PAD);
  lv_style_set_pad_ver(&s_styleHeader, 0);
  lv_style_set_pad_gap(&s_styleHeader, UI_GAP);

  lv_style_init(&s_styleCard);
  lv_style_set_bg_color(&s_styleCard, hex(UI_COLOR_CARD));
  lv_style_set_bg_opa(&s_styleCard, LV_OPA_COVER);
  lv_style_set_border_color(&s_styleCard, hex(UI_COLOR_CARD_BORDER));
  lv_style_set_border_width(&s_styleCard, UI_BORDER);
  lv_style_set_radius(&s_styleCard, UI_RADIUS);
  lv_style_set_pad_all(&s_styleCard, UI_PAD);
  lv_style_set_pad_gap(&s_styleCard, 0);

  lv_style_init(&s_styleButton);
  lv_style_set_bg_color(&s_styleButton, hex(UI_COLOR_BUTTON));
  lv_style_set_bg_opa(&s_styleButton, LV_OPA_COVER);
  lv_style_set_border_color(&s_styleButton, hex(UI_COLOR_ACCENT));
  lv_style_set_border_width(&s_styleButton, UI_BORDER);
  lv_style_set_radius(&s_styleButton, UI_RADIUS);
  lv_style_set_text_color(&s_styleButton, hex(UI_COLOR_TEXT));
  lv_style_set_shadow_width(&s_styleButton, 0);
  lv_style_set_pad_all(&s_styleButton, 0);
}

// Transparent layout box that passes clicks through to its parent.
lv_obj_t* makeBox(lv_obj_t* parent, lv_flex_flow_t flow) {
  lv_obj_t* o = lv_obj_create(parent);
  lv_obj_remove_style_all(o);
  lv_obj_set_flex_flow(o, flow);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(o, LV_OBJ_FLAG_CLICKABLE);
  return o;
}

lv_obj_t* makeLabel(lv_obj_t* parent, const lv_font_t* font, uint32_t color, const char* text) {
  lv_obj_t* l = lv_label_create(parent);
  lv_obj_set_style_text_font(l, font, LV_PART_MAIN);
  lv_obj_set_style_text_color(l, hex(color), LV_PART_MAIN);
  lv_label_set_text(l, text);
  return l;
}

lv_obj_t* makeButton(lv_obj_t* parent, const char* text, int32_t w, int32_t h, lv_event_cb_t cb, void* user) {
  lv_obj_t* b = lv_button_create(parent);
  lv_obj_add_style(b, &s_styleButton, LV_PART_MAIN);
  lv_obj_set_size(b, w, h);
  lv_obj_t* l = lv_label_create(b);
  lv_label_set_text(l, text);
  lv_obj_center(l);
  if (cb != nullptr) lv_obj_add_event_cb(b, cb, LV_EVENT_CLICKED, user);
  return b;
}

lv_obj_t* makeCard(lv_obj_t* parent) {
  lv_obj_t* c = lv_obj_create(parent);
  lv_obj_add_style(c, &s_styleCard, LV_PART_MAIN);
  lv_obj_set_style_border_color(c, hex(UI_COLOR_ACCENT), LV_STATE_PRESSED);
  lv_obj_remove_flag(c, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_flex_flow(c, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(c, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  return c;
}

lv_obj_t* makeScreen() {
  lv_obj_t* s = lv_obj_create(nullptr);
  lv_obj_add_style(s, &s_styleScreen, LV_PART_MAIN);
  lv_obj_set_flex_flow(s, LV_FLEX_FLOW_COLUMN);
  lv_obj_remove_flag(s, LV_OBJ_FLAG_SCROLLABLE);
  return s;
}

lv_obj_t* makeHeader(lv_obj_t* scr) {
  lv_obj_t* h = lv_obj_create(scr);
  lv_obj_add_style(h, &s_styleHeader, LV_PART_MAIN);
  lv_obj_set_size(h, lv_pct(100), UI_HEADER_H);
  lv_obj_set_flex_flow(h, LV_FLEX_FLOW_ROW);
  lv_obj_set_flex_align(h, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_remove_flag(h, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_remove_flag(h, LV_OBJ_FLAG_CLICKABLE);
  return h;
}

lv_obj_t* makeBody(lv_obj_t* scr, lv_flex_flow_t flow) {
  lv_obj_t* b = makeBox(scr, flow);
  lv_obj_set_width(b, lv_pct(100));
  lv_obj_set_flex_grow(b, 1);
  lv_obj_set_style_pad_all(b, UI_PAD, LV_PART_MAIN);
  lv_obj_set_style_pad_gap(b, UI_GAP, LV_PART_MAIN);
  return b;
}

lv_obj_t* makeTitle(lv_obj_t* header, const char* text) {
  lv_obj_t* t = makeLabel(header, &lv_font_montserrat_14, UI_COLOR_ACCENT, text);
  lv_obj_set_flex_grow(t, 1);
  return t;
}

// ---------------------------------------------------------------------
//  Message boxes
// ---------------------------------------------------------------------
void goToDashboard();
void runAction(Action a);

void msgboxButtonCb(lv_event_t* e) {
  const Action a = static_cast<Action>(fromUser(e));
  lv_obj_t* btn = static_cast<lv_obj_t*>(lv_event_get_target(e));
  lv_obj_t* mbox = lv_obj_get_parent(lv_obj_get_parent(btn));  // button -> footer -> msgbox
  // Async: the box must not be deleted while its own event is running.
  lv_msgbox_close_async(mbox);
  runAction(a);
}

lv_obj_t* openMsgbox(const char* title) {
  lv_obj_t* m = lv_msgbox_create(nullptr);  // nullptr parent = modal
  lv_obj_set_width(m, UI_MSGBOX_W);
  lv_obj_set_style_max_height(m, SCREEN_HEIGHT - 2 * UI_PAD, LV_PART_MAIN);
  lv_msgbox_add_title(m, title);
  return m;
}

void addMsgboxButton(lv_obj_t* m, const char* text, Action a) {
  lv_obj_t* b = lv_msgbox_add_footer_button(m, text);
  lv_obj_set_height(b, UI_TOUCH_MIN);
  lv_obj_set_flex_grow(b, 1);
  lv_obj_add_event_cb(b, msgboxButtonCb, LV_EVENT_CLICKED, toUser(static_cast<uint8_t>(a)));
  // The footer defaults to a fixed height smaller than our buttons.
  lv_obj_set_height(lv_msgbox_get_footer(m), LV_SIZE_CONTENT);
}

void showInfo(const char* title, const char* text) {
  lv_obj_t* m = openMsgbox(title);
  lv_msgbox_add_text(m, text);
  addMsgboxButton(m, "OK", Action::NONE);
}

void showConfirm(const char* title, const char* text, const char* okText, Action a) {
  lv_obj_t* m = openMsgbox(title);
  lv_msgbox_add_text(m, text);
  addMsgboxButton(m, "CANCEL", Action::NONE);
  addMsgboxButton(m, okText, a);
}

void addKeyRow(lv_obj_t* parent, uint32_t color, const char* name, const char* range) {
  lv_obj_t* row = makeBox(parent, LV_FLEX_FLOW_ROW);
  lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(row, UI_GAP * 2, LV_PART_MAIN);

  lv_obj_t* swatch = lv_obj_create(row);
  lv_obj_remove_style_all(swatch);
  lv_obj_set_size(swatch, UI_SWATCH, UI_SWATCH);
  lv_obj_set_style_radius(swatch, UI_RADIUS / 2, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(swatch, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(swatch, hex(color), LV_PART_MAIN);

  lv_obj_t* n = makeLabel(row, &lv_font_montserrat_14, color, name);
  lv_obj_set_width(n, UI_TEXT_BTN_W);
  makeLabel(row, &lv_font_montserrat_14, UI_COLOR_TEXT, range);
}

void showColorKey() {
  lv_obj_t* m = openMsgbox("TEMPERATURE COLOR KEY");
  lv_obj_t* content = lv_msgbox_get_content(m);

  snprintf(s_text, sizeof s_text, "below %.0f " DEG "C / %.0f " DEG "F", TEMP_COLD_BELOW_C,
           celsiusToFahrenheit(TEMP_COLD_BELOW_C));
  addKeyRow(content, UI_COLOR_COLD, "COLD", s_text);
  snprintf(s_text, sizeof s_text, "%.0f-%.0f " DEG "C / %.0f-%.0f " DEG "F", TEMP_COLD_BELOW_C, TEMP_HIGH_ABOVE_C,
           celsiusToFahrenheit(TEMP_COLD_BELOW_C), celsiusToFahrenheit(TEMP_HIGH_ABOVE_C));
  addKeyRow(content, UI_COLOR_IDEAL, "IDEAL", s_text);
  snprintf(s_text, sizeof s_text, "above %.0f " DEG "C / %.0f " DEG "F", TEMP_HIGH_ABOVE_C,
           celsiusToFahrenheit(TEMP_HIGH_ABOVE_C));
  addKeyRow(content, UI_COLOR_HIGH, "HIGH", s_text);

  snprintf(s_text, sizeof s_text, "Clarity: CLEAR >= %.0f%%, CLOUDY %.0f-%.0f%%, DIRTY < %.0f%%",
           CLARITY_CLEAR_MIN_PCT, CLARITY_CLOUDY_MIN_PCT, CLARITY_CLEAR_MIN_PCT, CLARITY_CLOUDY_MIN_PCT);
  lv_obj_t* note = makeLabel(content, &lv_font_montserrat_12, UI_COLOR_MUTED, s_text);
  lv_obj_set_width(note, lv_pct(100));
  lv_label_set_long_mode(note, LV_LABEL_LONG_WRAP);

  addMsgboxButton(m, "CLOSE", Action::NONE);
}

// ---------------------------------------------------------------------
//  Dashboard
// ---------------------------------------------------------------------
void openTrend();
void openSettings();

void onWaterCardClicked(lv_event_t*) { showColorKey(); }
void onTrendClicked(lv_event_t*) { openTrend(); }
void onSettingsClicked(lv_event_t*) { openSettings(); }

void refreshPump() {
  SmallCard& c = s_dash.pump;
  const bool on = pumpIsOn();
  setText(c.value, on ? "ON" : "OFF");
  setTextColor(c.value, on ? UI_COLOR_IDEAL : UI_COLOR_TEXT);
  setText(c.sub, on ? "tap: OFF" : "tap: ON");
  setBorderColor(c.card, on ? UI_COLOR_IDEAL : UI_COLOR_ACCENT);
}

void togglePump() {
  static uint32_t lastMs = 0;
  const uint32_t now = lv_tick_get();
  if (now - lastMs < PUMP_MIN_TOGGLE_MS) return;
  lastMs = now;
  pumpSet(!pumpIsOn());
  refreshPump();
}

// Tapping a small card explains its current state in full, except PUMP,
// which is a button.
void onSmallCardClicked(lv_event_t* e) {
  const CardId id = static_cast<CardId>(fromUser(e));
  const SensorSnapshot& d = s_last;
  const Settings cfg = settingsGet();

  switch (id) {
    case CardId::PH:
      if (d.ph.valid) {
        snprintf(s_text, sizeof s_text, "pH %.2f\nProbe %.3f V (pin %.3f V)\n%s", d.ph.value, d.phV.value,
                 d.phV.value / PH_DIVIDER_RATIO,
                 d.phCalibrated ? "Calibrated at pH 7 and pH 4."
                                : "NOT CALIBRATED: using default voltages. Calibrate pH 7 and pH 4 in Settings.");
      } else {
        snprintf(s_text, sizeof s_text,
                 "No valid pH: the result is outside 0-14.\nProbe %.3f V (pin %.3f V)\n"
                 "Check the probe, BNC cable and module power (GPIO%u), then recalibrate.",
                 d.phV.value, d.phV.value / PH_DIVIDER_RATIO, PIN_PH);
      }
      showInfo("pH", s_text);
      break;

    case CardId::CLARITY:
      if (d.clarityPct.valid) {
        snprintf(s_text, sizeof s_text,
                 "Clarity %.0f%% (%s)\nSensor %.2f V, clear water = %.2f V\n"
                 "CLEAR >= %.0f%%, CLOUDY %.0f-%.0f%%, DIRTY < %.0f%%",
                 d.clarityPct.value, clarityClassText(sensorsClassifyClarity(d.clarityPct.value)), d.turbidityV.value,
                 cfg.clearWaterV, CLARITY_CLEAR_MIN_PCT, CLARITY_CLOUDY_MIN_PCT, CLARITY_CLEAR_MIN_PCT,
                 CLARITY_CLOUDY_MIN_PCT);
      } else {
        snprintf(s_text, sizeof s_text,
                 "No signal from the turbidity sensor (%.2f V, needs at least %.2f V).\n"
                 "Check its 5 V supply and the wire to GPIO%u.",
                 d.turbidityV.value, TURBIDITY_NO_SIGNAL_V, PIN_TURBIDITY);
      }
      showInfo("WATER CLARITY", s_text);
      break;

    case CardId::AIR:
      if (d.airC.valid && d.humidityPct.valid) {
        snprintf(s_text, sizeof s_text, "Air %.1f " DEG "C / %.1f " DEG "F\nHumidity %.0f%%", d.airC.value,
                 celsiusToFahrenheit(d.airC.value), d.humidityPct.value);
      } else {
        snprintf(s_text, sizeof s_text,
                 "The DHT11 is not responding.\nCheck its power and the data wire to GPIO%u.", PIN_DHT);
      }
      showInfo("AIR SENSOR", s_text);
      break;

    case CardId::LEVEL:
      snprintf(s_text, sizeof s_text,
               "Level %.0f%%\nSensor %.2f V (empty %.2f V, full %.2f V)\nLOW below %.0f%%.\n"
               "If it stays at 0%%, check the sensor wire to GPIO%u.",
               d.levelPct.value, d.levelV.value, LEVEL_EMPTY_V, LEVEL_FULL_V, LEVEL_LOW_BELOW_PCT, PIN_WATER_LEVEL);
      showInfo("WATER LEVEL", s_text);
      break;

    case CardId::PUMP:
      togglePump();
      break;

    case CardId::HEATER:
      snprintf(s_text, sizeof s_text,
               "Relay %s, mode %s\nReason: %s\nON below %.1f " DEG "C, OFF at %.1f " DEG "C\n"
               "Always OFF at %.0f " DEG "C or on a water sensor fault.",
               d.heater.relayOn ? "ON" : "OFF", cfg.heaterMode == HeaterMode::AUTO ? "AUTO" : "OFF",
               heaterReasonText(d.heater.reason), cfg.heaterOnC, cfg.heaterOffC, HEATER_HARD_LIMIT_C);
      showInfo("HEATER", s_text);
      break;
  }
}

SmallCard makeSmallCard(lv_obj_t* grid, const char* title, CardId id, uint8_t col, uint8_t row, uint8_t colSpan) {
  SmallCard c;
  c.card = makeCard(grid);
  lv_obj_set_style_pad_ver(c.card, UI_SMALL_CARD_PAD_V, LV_PART_MAIN);
  lv_obj_set_grid_cell(c.card, LV_GRID_ALIGN_STRETCH, col, colSpan, LV_GRID_ALIGN_STRETCH, row, 1);
  lv_obj_add_event_cb(c.card, onSmallCardClicked, LV_EVENT_CLICKED, toUser(static_cast<uint8_t>(id)));
  makeLabel(c.card, &lv_font_montserrat_12, UI_COLOR_MUTED, title);
  c.value = makeLabel(c.card, &lv_font_montserrat_20, UI_COLOR_TEXT, "--");
  c.sub = makeLabel(c.card, &lv_font_montserrat_12, UI_COLOR_MUTED, "waiting");
  return c;
}

void buildDashboard() {
  DashboardUi& u = s_dash;
  u.scr = makeScreen();

  lv_obj_t* header = makeHeader(u.scr);
  makeLabel(header, &lv_font_montserrat_20, UI_COLOR_ACCENT, "AQUA MATE");

  lv_obj_t* status = makeBox(header, LV_FLEX_FLOW_ROW);
  lv_obj_set_height(status, LV_SIZE_CONTENT);
  lv_obj_set_flex_grow(status, 1);
  lv_obj_set_flex_align(status, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(status, UI_GAP, LV_PART_MAIN);
  u.statusDot = lv_obj_create(status);
  lv_obj_remove_style_all(u.statusDot);
  lv_obj_set_size(u.statusDot, UI_STATUS_DOT, UI_STATUS_DOT);
  lv_obj_set_style_radius(u.statusDot, LV_RADIUS_CIRCLE, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(u.statusDot, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(u.statusDot, hex(UI_COLOR_WARN), LV_PART_MAIN);
  u.statusText = makeLabel(status, &lv_font_montserrat_12, UI_COLOR_MUTED, "STARTING");

  makeButton(header, "TREND", UI_TEXT_BTN_W, UI_TOUCH_MIN, onTrendClicked, nullptr);
  makeButton(header, LV_SYMBOL_SETTINGS, UI_ICON_BTN_W, UI_TOUCH_MIN, onSettingsClicked, nullptr);

  lv_obj_t* body = makeBody(u.scr, LV_FLEX_FLOW_ROW);

  // Water card (tap = colour key)
  lv_obj_t* water = makeCard(body);
  lv_obj_set_size(water, UI_WATER_CARD_W, lv_pct(100));
  lv_obj_add_event_cb(water, onWaterCardClicked, LV_EVENT_CLICKED, nullptr);
  makeLabel(water, &lv_font_montserrat_12, UI_COLOR_MUTED, "WATER");

  lv_obj_t* tempRow = makeBox(water, LV_FLEX_FLOW_ROW);
  lv_obj_set_size(tempRow, LV_SIZE_CONTENT, LV_SIZE_CONTENT);
  lv_obj_set_flex_align(tempRow, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_START);
  u.waterValue = makeLabel(tempRow, &lv_font_montserrat_48, UI_COLOR_MUTED, "--");
  u.waterUnit = makeLabel(tempRow, &lv_font_montserrat_20, UI_COLOR_MUTED, DEG "C");

  u.waterF = makeLabel(water, &lv_font_montserrat_20, UI_COLOR_MUTED, "-- " DEG "F");

  u.waterBand = makeLabel(water, &lv_font_montserrat_14, UI_COLOR_BG, "");
  lv_obj_set_style_bg_opa(u.waterBand, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_bg_color(u.waterBand, hex(UI_COLOR_MUTED), LV_PART_MAIN);
  lv_obj_set_style_radius(u.waterBand, UI_RADIUS, LV_PART_MAIN);
  lv_obj_set_style_pad_hor(u.waterBand, UI_CHIP_PAD_H, LV_PART_MAIN);
  lv_obj_set_style_pad_ver(u.waterBand, UI_CHIP_PAD_V, LV_PART_MAIN);
  lv_obj_set_style_margin_top(u.waterBand, UI_GAP, LV_PART_MAIN);
  lv_obj_add_flag(u.waterBand, LV_OBJ_FLAG_HIDDEN);

  u.waterMsg = makeLabel(water, &lv_font_montserrat_12, UI_COLOR_MUTED, "Waiting for first reading");
  lv_obj_set_width(u.waterMsg, lv_pct(100));
  lv_label_set_long_mode(u.waterMsg, LV_LABEL_LONG_WRAP);
  lv_obj_set_style_text_align(u.waterMsg, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
  lv_obj_set_style_margin_top(u.waterMsg, UI_GAP, LV_PART_MAIN);

  // 2 x 3 grid of small cards
  static const int32_t cols[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  static const int32_t rows[] = {LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_FR(1), LV_GRID_TEMPLATE_LAST};
  lv_obj_t* grid = makeBox(body, LV_FLEX_FLOW_ROW);
  lv_obj_set_height(grid, lv_pct(100));
  lv_obj_set_flex_grow(grid, 1);
  lv_obj_set_grid_dsc_array(grid, cols, rows);
  lv_obj_set_style_pad_gap(grid, UI_GAP, LV_PART_MAIN);

  u.ph       = makeSmallCard(grid, "pH", CardId::PH, 0, 0, 1);
  u.clarity  = makeSmallCard(grid, "CLARITY", CardId::CLARITY, 1, 0, 1);
  u.air      = makeSmallCard(grid, "AIR", CardId::AIR, 0, 1, 1);
  u.level    = makeSmallCard(grid, "LEVEL", CardId::LEVEL, 1, 1, 1);
  u.heater   = makeSmallCard(grid, "HEATER", CardId::HEATER, 0, 2, 1);
  u.pump     = makeSmallCard(grid, "PUMP", CardId::PUMP, 1, 2, 1);
  setBgColor(u.pump.card, UI_COLOR_BUTTON);  // looks like a button: it is one
  setTextColor(u.pump.sub, UI_COLOR_TEXT);
  refreshPump();
}

void refreshStatus(const SensorSnapshot& d) {
  uint8_t faults = 0;
  if (!d.waterC.valid && d.waterFault != WaterFault::PENDING) ++faults;
  if (d.dhtRead && (!d.airC.valid || !d.humidityPct.valid)) ++faults;
  if (d.turbidityV.timestampMs != 0 && !d.clarityPct.valid) ++faults;
  if (d.phV.timestampMs != 0 && !d.ph.valid) ++faults;
  const bool starting = d.waterFault == WaterFault::PENDING || !d.dhtRead;

  uint32_t color;
  if (faults > 0) {
    snprintf(s_text, sizeof s_text, "%u FAULT%s", faults, faults == 1 ? "" : "S");
    color = UI_COLOR_HIGH;
  } else if (starting) {
    snprintf(s_text, sizeof s_text, "STARTING");
    color = UI_COLOR_WARN;
  } else {
    snprintf(s_text, sizeof s_text, "ALL OK");
    color = UI_COLOR_IDEAL;
  }
  setText(s_dash.statusText, s_text);
  setTextColor(s_dash.statusText, color);
  setBgColor(s_dash.statusDot, color);
}

void refreshWater(const SensorSnapshot& d) {
  DashboardUi& u = s_dash;
  if (d.waterC.valid) {
    const Band b = tempBand(d.waterC.value);
    snprintf(s_text, sizeof s_text, "%.1f", d.waterC.value);
    setText(u.waterValue, s_text);
    setTextColor(u.waterValue, b.color);
    setTextColor(u.waterUnit, b.color);
    snprintf(s_text, sizeof s_text, "%.1f " DEG "F", celsiusToFahrenheit(d.waterC.value));
    setText(u.waterF, s_text);
    setText(u.waterBand, b.name);
    setBgColor(u.waterBand, b.color);
    setHidden(u.waterBand, false);
    setText(u.waterMsg, "Tap for color key");
    setTextColor(u.waterMsg, UI_COLOR_MUTED);
    return;
  }

  setText(u.waterValue, "--");
  setTextColor(u.waterValue, UI_COLOR_MUTED);
  setTextColor(u.waterUnit, UI_COLOR_MUTED);
  setText(u.waterF, "-- " DEG "F");

  const bool pending = d.waterFault == WaterFault::PENDING;
  setHidden(u.waterBand, pending);
  setText(u.waterBand, "ERROR");
  setBgColor(u.waterBand, UI_COLOR_HIGH);

  snprintf(s_text, sizeof s_text, "%s", waterFaultText(d.waterFault));
  s_text[0] = static_cast<char>(toupper(static_cast<unsigned char>(s_text[0])));
  if (!pending) {
    const size_t len = strlen(s_text);
    snprintf(s_text + len, sizeof s_text - len, " (GPIO%u). Heater OFF.", PIN_DS18B20);
  }
  setText(u.waterMsg, s_text);
  setTextColor(u.waterMsg, pending ? UI_COLOR_MUTED : UI_COLOR_HIGH);
}

void refreshSmallCards(const SensorSnapshot& d) {
  DashboardUi& u = s_dash;

  // pH
  if (d.ph.valid) {
    snprintf(s_text, sizeof s_text, "%.2f", d.ph.value);
    setText(u.ph.value, s_text);
    setTextColor(u.ph.value, UI_COLOR_TEXT);
    setText(u.ph.sub, d.phCalibrated ? "calibrated" : "NOT CAL");
    setTextColor(u.ph.sub, d.phCalibrated ? UI_COLOR_MUTED : UI_COLOR_WARN);
  } else {
    setText(u.ph.value, "--");
    setTextColor(u.ph.value, UI_COLOR_MUTED);
    const bool waiting = d.phV.timestampMs == 0;
    setText(u.ph.sub, waiting ? "waiting" : "PROBE ERR");
    setTextColor(u.ph.sub, waiting ? UI_COLOR_MUTED : UI_COLOR_HIGH);
  }

  // Clarity
  if (d.clarityPct.valid) {
    const ClarityClass cls = sensorsClassifyClarity(d.clarityPct.value);
    snprintf(s_text, sizeof s_text, "%.0f%%", d.clarityPct.value);
    setText(u.clarity.value, s_text);
    setTextColor(u.clarity.value, UI_COLOR_TEXT);
    setText(u.clarity.sub, clarityClassText(cls));
    setTextColor(u.clarity.sub, clarityColor(cls));
  } else {
    setText(u.clarity.value, "--");
    setTextColor(u.clarity.value, UI_COLOR_MUTED);
    const bool waiting = d.turbidityV.timestampMs == 0;
    setText(u.clarity.sub, waiting ? "waiting" : "NO SIGNAL");
    setTextColor(u.clarity.sub, waiting ? UI_COLOR_MUTED : UI_COLOR_HIGH);
  }

  // Air temperature, with humidity underneath
  if (d.airC.valid) {
    snprintf(s_text, sizeof s_text, "%.1f" DEG "C", d.airC.value);
    setText(u.air.value, s_text);
    setTextColor(u.air.value, UI_COLOR_TEXT);
    if (d.humidityPct.valid) snprintf(s_text, sizeof s_text, "Hum %.0f%%", d.humidityPct.value);
    else                     snprintf(s_text, sizeof s_text, "Hum ERR");
    setText(u.air.sub, s_text);
    setTextColor(u.air.sub, d.humidityPct.valid ? UI_COLOR_MUTED : UI_COLOR_HIGH);
  } else {
    setText(u.air.value, "--");
    setTextColor(u.air.value, UI_COLOR_MUTED);
    setText(u.air.sub, d.dhtRead ? "DHT ERROR" : "waiting");
    setTextColor(u.air.sub, d.dhtRead ? UI_COLOR_HIGH : UI_COLOR_MUTED);
  }

  // Water level
  if (d.levelPct.valid) {
    const bool low = d.levelPct.value < LEVEL_LOW_BELOW_PCT;
    snprintf(s_text, sizeof s_text, "%.0f%%", d.levelPct.value);
    setText(u.level.value, s_text);
    setTextColor(u.level.value, low ? UI_COLOR_HIGH : UI_COLOR_TEXT);
    setText(u.level.sub, low ? "LOW" : "OK");
    setTextColor(u.level.sub, low ? UI_COLOR_HIGH : UI_COLOR_IDEAL);
  }

  // Heater
  const HeaterStatus& h = d.heater;
  setText(u.heater.value, h.relayOn ? "ON" : "OFF");
  setTextColor(u.heater.value, h.relayOn ? UI_COLOR_HEAT : UI_COLOR_TEXT);
  setBorderColor(u.heater.card, h.relayOn ? UI_COLOR_HEAT : UI_COLOR_CARD_BORDER);

  const bool safetyStop = h.reason == HeaterReason::SENSOR_INVALID || h.reason == HeaterReason::SENSOR_STALE ||
                          h.reason == HeaterReason::OVER_LIMIT;
  // Short texts: the card is only ~68 px wide inside. Tap for the details.
  if (h.mode != HeaterMode::AUTO) {
    snprintf(s_text, sizeof s_text, "Mode OFF");
  } else if (h.reason == HeaterReason::LOCKOUT) {
    snprintf(s_text, sizeof s_text, "wait %lu s",
             static_cast<unsigned long>((h.lockoutRemainingMs + 999) / 1000));
  } else if (h.reason == HeaterReason::OVER_LIMIT) {
    snprintf(s_text, sizeof s_text, "Over limit");
  } else if (safetyStop) {
    snprintf(s_text, sizeof s_text, "TEMP ERR");
  } else {
    snprintf(s_text, sizeof s_text, "%s", heaterReasonText(h.reason));
  }
  setText(u.heater.sub, s_text);
  setTextColor(u.heater.sub, safetyStop ? UI_COLOR_HIGH : UI_COLOR_MUTED);
}

void refreshDashboard(const SensorSnapshot& d) {
  refreshStatus(d);
  refreshWater(d);
  refreshSmallCards(d);
}

// ---------------------------------------------------------------------
//  Trend screen
// ---------------------------------------------------------------------
void onBackToDashboard(lv_event_t*) { goToDashboard(); }

void buildTrend() {
  TrendUi& u = s_trend;
  u.scr = makeScreen();
  u.seq = UINT32_MAX;

  lv_obj_t* header = makeHeader(u.scr);
  makeButton(header, LV_SYMBOL_LEFT, UI_ICON_BTN_W, UI_TOUCH_MIN, onBackToDashboard, nullptr);
  makeTitle(header, "WATER TEMP - LAST 60 MIN");

  lv_obj_t* body = makeBody(u.scr, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_style_pad_gap(body, UI_GAP / 2, LV_PART_MAIN);

  lv_obj_t* stats = makeBox(body, LV_FLEX_FLOW_ROW);
  lv_obj_set_size(stats, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_align(stats, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  u.now = makeLabel(stats, &lv_font_montserrat_14, UI_COLOR_TEXT, "Now --");
  u.range = makeLabel(stats, &lv_font_montserrat_14, UI_COLOR_MUTED, "Min -- / Max --");

  lv_obj_t* chartRow = makeBox(body, LV_FLEX_FLOW_ROW);
  lv_obj_set_width(chartRow, lv_pct(100));
  lv_obj_set_flex_grow(chartRow, 1);
  lv_obj_set_style_pad_gap(chartRow, UI_GAP, LV_PART_MAIN);

  lv_obj_t* axis = makeBox(chartRow, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_size(axis, UI_CHART_AXIS_W, lv_pct(100));
  lv_obj_set_flex_align(axis, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_END, LV_FLEX_ALIGN_END);
  u.yTop = makeLabel(axis, &lv_font_montserrat_12, UI_COLOR_MUTED, "--");
  u.yBottom = makeLabel(axis, &lv_font_montserrat_12, UI_COLOR_MUTED, "--");

  u.chart = lv_chart_create(chartRow);
  lv_obj_set_height(u.chart, lv_pct(100));
  lv_obj_set_flex_grow(u.chart, 1);
  lv_obj_add_style(u.chart, &s_styleCard, LV_PART_MAIN);
  lv_chart_set_type(u.chart, LV_CHART_TYPE_LINE);
  lv_chart_set_point_count(u.chart, TREND_POINTS);
  lv_chart_set_div_line_count(u.chart, TREND_H_DIVISIONS, TREND_V_DIVISIONS);
  lv_chart_set_update_mode(u.chart, LV_CHART_UPDATE_MODE_SHIFT);
  lv_obj_set_style_line_color(u.chart, hex(UI_COLOR_CARD_BORDER), LV_PART_MAIN);
  lv_obj_set_style_line_width(u.chart, UI_CHART_LINE_W, LV_PART_ITEMS);
  lv_obj_set_style_width(u.chart, TREND_POINT_PX, LV_PART_INDICATOR);
  lv_obj_set_style_height(u.chart, TREND_POINT_PX, LV_PART_INDICATOR);
  u.series = lv_chart_add_series(u.chart, hex(UI_COLOR_ACCENT), LV_CHART_AXIS_PRIMARY_Y);
  lv_chart_set_all_value(u.chart, u.series, LV_CHART_POINT_NONE);

  u.empty = makeLabel(u.chart, &lv_font_montserrat_12, UI_COLOR_MUTED,
                      "Collecting data...\nOne point per minute, first after 1 min.");
  lv_obj_set_style_text_align(u.empty, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);
  lv_obj_center(u.empty);

  lv_obj_t* xAxis = makeBox(body, LV_FLEX_FLOW_ROW);
  lv_obj_set_size(xAxis, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_style_pad_left(xAxis, UI_CHART_AXIS_W + UI_GAP, LV_PART_MAIN);
  lv_obj_set_flex_align(xAxis, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  makeLabel(xAxis, &lv_font_montserrat_12, UI_COLOR_MUTED, "-60 min");
  makeLabel(xAxis, &lv_font_montserrat_12, UI_COLOR_MUTED, "-30 min");
  makeLabel(xAxis, &lv_font_montserrat_12, UI_COLOR_MUTED, "now");
}

void refreshTrendNow(const SensorSnapshot& d) {
  if (d.waterC.valid) {
    snprintf(s_text, sizeof s_text, "Now %.1f " DEG "C", d.waterC.value);
  } else {
    snprintf(s_text, sizeof s_text, "Now --");
  }
  setText(s_trend.now, s_text);
}

// Chart data changes once per minute; only then is it reloaded.
void refreshTrendChart(bool force) {
  TrendUi& u = s_trend;
  const uint32_t seq = sensorsTrendSequence();
  if (!force && seq == u.seq) return;
  u.seq = seq;

  float v[TREND_POINTS];
  sensorsGetTrend(v);

  float lo = INFINITY;
  float hi = -INFINITY;
  for (uint16_t i = 0; i < TREND_POINTS; ++i) {
    if (isnan(v[i])) continue;
    lo = fminf(lo, v[i]);
    hi = fmaxf(hi, v[i]);
  }

  if (lo > hi) {  // no data yet
    lv_chart_set_all_value(u.chart, u.series, LV_CHART_POINT_NONE);
    setHidden(u.empty, false);
    setText(u.yTop, "--");
    setText(u.yBottom, "--");
    setText(u.range, "Min -- / Max --");
    lv_chart_refresh(u.chart);
    return;
  }
  setHidden(u.empty, true);

  // Whole-degree axis with a margin, never tighter than TREND_MIN_SPAN_C
  // so sensor noise does not look like a big swing.
  float minC = floorf(lo - TREND_MARGIN_C);
  float maxC = ceilf(hi + TREND_MARGIN_C);
  if (maxC - minC < TREND_MIN_SPAN_C) {
    minC = floorf((lo + hi) / 2.0f - TREND_MIN_SPAN_C / 2.0f);
    maxC = minC + TREND_MIN_SPAN_C;
  }
  lv_chart_set_range(u.chart, LV_CHART_AXIS_PRIMARY_Y, static_cast<int32_t>(minC * TREND_VALUE_SCALE),
                     static_cast<int32_t>(maxC * TREND_VALUE_SCALE));
  for (uint16_t i = 0; i < TREND_POINTS; ++i) {
    const int32_t pt = isnan(v[i]) ? LV_CHART_POINT_NONE : static_cast<int32_t>(lroundf(v[i] * TREND_VALUE_SCALE));
    lv_chart_set_value_by_id(u.chart, u.series, i, pt);
  }
  lv_chart_refresh(u.chart);

  snprintf(s_text, sizeof s_text, "%.0f" DEG "C", maxC);
  setText(u.yTop, s_text);
  snprintf(s_text, sizeof s_text, "%.0f" DEG "C", minC);
  setText(u.yBottom, s_text);
  snprintf(s_text, sizeof s_text, "Min %.1f / Max %.1f " DEG "C", lo, hi);
  setText(u.range, s_text);
}

void openTrend() {
  refreshTrendNow(s_last);
  refreshTrendChart(true);
  lv_screen_load(s_trend.scr);
}

// ---------------------------------------------------------------------
//  Calibration screen (clear water, pH 7, pH 4)
// ---------------------------------------------------------------------
void openSettingsKeepEdits();

const Reading& calReading(const SensorSnapshot& d) {
  return s_cal.mode == CalMode::CLEAR_WATER ? d.turbidityV : d.phV;
}

float calDividerRatio() {
  return s_cal.mode == CalMode::CLEAR_WATER ? TURBIDITY_DIVIDER_RATIO : PH_DIVIDER_RATIO;
}

void formatCalStatus(CalMode mode, const Settings& s, char* buf, size_t len) {
  switch (mode) {
    case CalMode::CLEAR_WATER:
      snprintf(buf, len, "%.2f V", s.clearWaterV);
      break;
    case CalMode::PH7:
      snprintf(buf, len, "%.3f V %s", s.ph7V, s.ph7Calibrated ? LV_SYMBOL_OK : "(default)");
      break;
    case CalMode::PH4:
      snprintf(buf, len, "%.3f V %s", s.ph4V, s.ph4Calibrated ? LV_SYMBOL_OK : "(default)");
      break;
  }
}

void refreshCalStored() {
  char status[48];
  formatCalStatus(s_cal.mode, settingsGet(), status, sizeof status);
  snprintf(s_text, sizeof s_text, "Saved: %s", status);
  setText(s_cal.stored, s_text);
}

void onCalBack(lv_event_t*) { openSettingsKeepEdits(); }

void onCalCapture(lv_event_t*) {
  const Reading& r = calReading(s_last);
  if (r.timestampMs == 0) {
    showInfo("NO READING", "Wait for the first sensor reading.");
    return;
  }
  const float v = r.value;
  const char* err = (s_cal.mode == CalMode::CLEAR_WATER)
                        ? settingsCheckClearWater(v)
                        : settingsCheckPhPoint(settingsGet(), s_cal.mode == CalMode::PH7, v);
  if (err != nullptr) {
    showInfo("CANNOT SAVE", err);
    return;
  }
  s_cal.capturedV = v;  // frozen now, so the value confirmed is the value saved
  const char* target = s_cal.mode == CalMode::CLEAR_WATER ? "the clear-water value"
                       : s_cal.mode == CalMode::PH7       ? "pH 7.00"
                                                          : "pH 4.00";
  snprintf(s_text, sizeof s_text, "Save %.3f V as %s?", v, target);
  showConfirm("CONFIRM CALIBRATION", s_text, "SAVE", Action::SAVE_CAL);
}

void buildCal() {
  CalUi& u = s_cal;
  u.scr = makeScreen();

  lv_obj_t* header = makeHeader(u.scr);
  makeButton(header, LV_SYMBOL_LEFT, UI_ICON_BTN_W, UI_TOUCH_MIN, onCalBack, nullptr);
  u.title = makeTitle(header, "");

  lv_obj_t* body = makeBody(u.scr, LV_FLEX_FLOW_COLUMN);
  lv_obj_set_flex_align(body, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(body, UI_GAP / 2, LV_PART_MAIN);

  u.instructions = makeLabel(body, &lv_font_montserrat_12, UI_COLOR_TEXT, "");
  lv_obj_set_width(u.instructions, lv_pct(100));
  lv_label_set_long_mode(u.instructions, LV_LABEL_LONG_WRAP);

  u.value = makeLabel(body, &lv_font_montserrat_28, UI_COLOR_ACCENT, "--");
  u.detail = makeLabel(body, &lv_font_montserrat_14, UI_COLOR_MUTED, "");

  lv_obj_t* row = makeBox(body, LV_FLEX_FLOW_ROW);
  lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_SPACE_BETWEEN, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  u.stable = makeLabel(row, &lv_font_montserrat_14, UI_COLOR_WARN, "SETTLING");
  u.stored = makeLabel(row, &lv_font_montserrat_12, UI_COLOR_MUTED, "");

  lv_obj_t* spacer = makeBox(body, LV_FLEX_FLOW_ROW);
  lv_obj_set_width(spacer, lv_pct(100));
  lv_obj_set_flex_grow(spacer, 1);

  makeButton(body, LV_SYMBOL_SAVE "  SAVE THIS READING", lv_pct(100), UI_CAL_BUTTON_H, onCalCapture, nullptr);
}

void openCal(CalMode mode) {
  CalUi& u = s_cal;
  u.mode = mode;
  u.historyCount = 0;
  u.historyHead = 0;
  u.lastTimestamp = 0;

  switch (mode) {
    case CalMode::CLEAR_WATER:
      setText(u.title, "SET CLEAR-WATER VALUE");
      setText(u.instructions,
              "Put the turbidity sensor in clean, clear water (no bubbles, out of direct light). "
              "Wait until the reading is STEADY, then save.");
      break;
    case CalMode::PH7:
      setText(u.title, "CALIBRATE pH 7");
      setText(u.instructions,
              "Rinse the probe with clean water, put it in pH 7.00 buffer and stir gently. "
              "Wait until the reading is STEADY (about 1 min), then save.");
      break;
    case CalMode::PH4:
      setText(u.title, "CALIBRATE pH 4");
      setText(u.instructions,
              "Rinse the probe with clean water, put it in pH 4.00 buffer and stir gently. "
              "Wait until the reading is STEADY (about 1 min), then save.");
      break;
  }
  setText(u.value, "--");
  setText(u.detail, "");
  setText(u.stable, "SETTLING");
  setTextColor(u.stable, UI_COLOR_WARN);
  refreshCalStored();
  lv_screen_load(u.scr);
}

void refreshCal(const SensorSnapshot& d) {
  CalUi& u = s_cal;
  const Reading& r = calReading(d);
  if (r.timestampMs == 0) return;

  snprintf(s_text, sizeof s_text, "%.3f V", r.value);
  setText(u.value, s_text);

  char extra[24];
  if (u.mode == CalMode::CLEAR_WATER) {
    if (d.clarityPct.valid) snprintf(extra, sizeof extra, "clarity %.0f%%", d.clarityPct.value);
    else                    snprintf(extra, sizeof extra, "no signal");
  } else {
    if (d.ph.valid) snprintf(extra, sizeof extra, "pH %.2f", d.ph.value);
    else            snprintf(extra, sizeof extra, "pH --");
  }
  snprintf(s_text, sizeof s_text, "pin %.3f V  -  %s", r.value / calDividerRatio(), extra);
  setText(u.detail, s_text);

  // Steady = the last CAL_STABLE_SAMPLES readings stay within a few mV.
  if (r.timestampMs != u.lastTimestamp) {
    u.lastTimestamp = r.timestampMs;
    u.history[u.historyHead] = r.value;
    u.historyHead = (u.historyHead + 1) % CAL_STABLE_SAMPLES;
    if (u.historyCount < CAL_STABLE_SAMPLES) ++u.historyCount;
  }
  bool steady = false;
  if (u.historyCount == CAL_STABLE_SAMPLES) {
    float lo = u.history[0];
    float hi = u.history[0];
    for (uint8_t i = 1; i < CAL_STABLE_SAMPLES; ++i) {
      lo = fminf(lo, u.history[i]);
      hi = fmaxf(hi, u.history[i]);
    }
    steady = (hi - lo) <= CAL_STABLE_SPAN_V;
  }
  setText(u.stable, steady ? "STEADY" : "SETTLING");
  setTextColor(u.stable, steady ? UI_COLOR_IDEAL : UI_COLOR_WARN);
}

// ---------------------------------------------------------------------
//  Settings screen
// ---------------------------------------------------------------------
const char* const MODE_MAP[] = {"AUTO", "OFF", ""};

void setSaveHighlighted(bool on) {
  lv_obj_set_style_bg_color(s_set.saveBtn, hex(on ? UI_COLOR_ACCENT : UI_COLOR_BUTTON), LV_PART_MAIN);
  lv_obj_set_style_text_color(s_set.saveBtn, hex(on ? UI_COLOR_BG : UI_COLOR_TEXT), LV_PART_MAIN);
}

void refreshSettingsValues() {
  SettingsUi& u = s_set;
  snprintf(s_text, sizeof s_text, "%.1f " DEG "C", u.pending.heaterOnC);
  setText(u.onValue, s_text);
  snprintf(s_text, sizeof s_text, "%.1f " DEG "C", u.pending.heaterOffC);
  setText(u.offValue, s_text);

  const uint32_t sel = u.pending.heaterMode == HeaterMode::AUTO ? 0 : 1;
  lv_buttonmatrix_clear_button_ctrl_all(u.mode, LV_BUTTONMATRIX_CTRL_CHECKED);
  lv_buttonmatrix_set_button_ctrl(u.mode, sel, LV_BUTTONMATRIX_CTRL_CHECKED);
  setSaveHighlighted(u.dirty);
}

void refreshCalStatus() {
  const Settings s = settingsGet();
  for (uint8_t i = 0; i < 3; ++i) {
    formatCalStatus(static_cast<CalMode>(i), s, s_text, sizeof s_text);
    setText(s_set.calStatus[i], s_text);
  }
}

void loadPending() {
  s_set.pending = settingsGet();
  s_set.dirty = false;
}

// "Unsaved" means the edit copy really differs from what is stored, so
// pressing + at a limit, or re-selecting the current mode, changes nothing.
void markDirty() {
  const Settings live = settingsGet();
  const Settings& p = s_set.pending;
  s_set.dirty = p.heaterOnC != live.heaterOnC || p.heaterOffC != live.heaterOffC || p.heaterMode != live.heaterMode;
  refreshSettingsValues();
}

void onStep(lv_event_t* e) {
  Settings& p = s_set.pending;
  switch (static_cast<StepId>(fromUser(e))) {
    case StepId::ON_DOWN:  p.heaterOnC -= HEATER_SETPOINT_STEP_C;  settingsConstrainHeater(p, true);  break;
    case StepId::ON_UP:    p.heaterOnC += HEATER_SETPOINT_STEP_C;  settingsConstrainHeater(p, true);  break;
    case StepId::OFF_DOWN: p.heaterOffC -= HEATER_SETPOINT_STEP_C; settingsConstrainHeater(p, false); break;
    case StepId::OFF_UP:   p.heaterOffC += HEATER_SETPOINT_STEP_C; settingsConstrainHeater(p, false); break;
  }
  markDirty();
}

void onModeChanged(lv_event_t* e) {
  lv_obj_t* bm = static_cast<lv_obj_t*>(lv_event_get_target(e));
  const uint32_t sel = lv_buttonmatrix_get_selected_button(bm);
  if (sel == LV_BUTTONMATRIX_BUTTON_NONE) return;
  s_set.pending.heaterMode = sel == 0 ? HeaterMode::AUTO : HeaterMode::OFF;
  markDirty();
}

void onSettingsBack(lv_event_t*) {
  if (s_set.dirty) {
    showConfirm("DISCARD CHANGES?", "The heater settings were changed but not saved.", "DISCARD",
                Action::DISCARD_AND_EXIT);
  } else {
    goToDashboard();
  }
}

void onSettingsSave(lv_event_t*) {
  if (!s_set.dirty) {
    showInfo("SETTINGS", "Nothing changed.");
    return;
  }
  const Settings& p = s_set.pending;
  snprintf(s_text, sizeof s_text,
           "Heater ON below %.1f " DEG "C\nHeater OFF at %.1f " DEG "C\nMode: %s",
           p.heaterOnC, p.heaterOffC, p.heaterMode == HeaterMode::AUTO ? "AUTO" : "OFF");
  showConfirm("SAVE SETTINGS?", s_text, "SAVE", Action::SAVE_HEATER);
}

void onCalButton(lv_event_t* e) { openCal(static_cast<CalMode>(fromUser(e))); }

void onTouchCal(lv_event_t*) {
  showConfirm("RECALIBRATE TOUCH?", "Tap the arrow in each of the 4 corners. The heater keeps running.",
              "START", Action::RECAL_TOUCH);
}

void onDefaults(lv_event_t*) {
  snprintf(s_text, sizeof s_text,
           "Heater %.1f / %.1f " DEG "C AUTO, clear water %.2f V, pH calibration cleared. "
           "Touch calibration is kept.",
           HEATER_ON_DEFAULT_C, HEATER_OFF_DEFAULT_C, CLEAR_WATER_V_DEFAULT);
  showConfirm("RESTORE DEFAULTS?", s_text, "RESTORE", Action::RESTORE_DEFAULTS);
}

lv_obj_t* makeRow(lv_obj_t* parent) {
  lv_obj_t* row = makeBox(parent, LV_FLEX_FLOW_ROW);
  lv_obj_set_size(row, lv_pct(100), LV_SIZE_CONTENT);
  lv_obj_set_flex_align(row, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER);
  lv_obj_set_style_pad_gap(row, UI_GAP, LV_PART_MAIN);
  return row;
}

void makeSection(lv_obj_t* parent, const char* text) {
  lv_obj_t* l = makeLabel(parent, &lv_font_montserrat_12, UI_COLOR_ACCENT, text);
  lv_obj_set_style_margin_top(l, UI_GAP, LV_PART_MAIN);
}

lv_obj_t* makeStepRow(lv_obj_t* parent, const char* name, StepId down, StepId up) {
  lv_obj_t* row = makeRow(parent);
  lv_obj_t* l = makeLabel(row, &lv_font_montserrat_14, UI_COLOR_TEXT, name);
  lv_obj_set_flex_grow(l, 1);

  lv_obj_t* minus = makeButton(row, LV_SYMBOL_MINUS, UI_ICON_BTN_W, UI_TOUCH_MIN, nullptr, nullptr);
  // SHORT_CLICKED (not CLICKED) so releasing after auto-repeat does not
  // add one extra step.
  lv_obj_add_event_cb(minus, onStep, LV_EVENT_SHORT_CLICKED, toUser(static_cast<uint8_t>(down)));
  lv_obj_add_event_cb(minus, onStep, LV_EVENT_LONG_PRESSED_REPEAT, toUser(static_cast<uint8_t>(down)));

  lv_obj_t* value = makeLabel(row, &lv_font_montserrat_20, UI_COLOR_TEXT, "--");
  lv_obj_set_width(value, UI_STEP_VALUE_W);
  lv_obj_set_style_text_align(value, LV_TEXT_ALIGN_CENTER, LV_PART_MAIN);

  lv_obj_t* plus = makeButton(row, LV_SYMBOL_PLUS, UI_ICON_BTN_W, UI_TOUCH_MIN, nullptr, nullptr);
  lv_obj_add_event_cb(plus, onStep, LV_EVENT_SHORT_CLICKED, toUser(static_cast<uint8_t>(up)));
  lv_obj_add_event_cb(plus, onStep, LV_EVENT_LONG_PRESSED_REPEAT, toUser(static_cast<uint8_t>(up)));
  return value;
}

lv_obj_t* makeCalRow(lv_obj_t* parent, const char* text, CalMode mode) {
  lv_obj_t* row = makeRow(parent);
  makeButton(row, text, UI_CAL_BTN_W, UI_TOUCH_MIN, onCalButton, toUser(static_cast<uint8_t>(mode)));
  lv_obj_t* status = makeLabel(row, &lv_font_montserrat_14, UI_COLOR_MUTED, "");
  lv_obj_set_flex_grow(status, 1);
  return status;
}

void buildSettings() {
  SettingsUi& u = s_set;
  u.scr = makeScreen();

  lv_obj_t* header = makeHeader(u.scr);
  makeButton(header, LV_SYMBOL_LEFT, UI_ICON_BTN_W, UI_TOUCH_MIN, onSettingsBack, nullptr);
  makeTitle(header, "SETTINGS");
  u.saveBtn = makeButton(header, "SAVE", UI_TEXT_BTN_W, UI_TOUCH_MIN, onSettingsSave, nullptr);

  lv_obj_t* body = makeBody(u.scr, LV_FLEX_FLOW_COLUMN);
  u.body = body;
  // The list is taller than the screen: make it a vertical scroller.
  // It must be clickable, or a drag that starts on a row cannot scroll it.
  lv_obj_add_flag(body, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_add_flag(body, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_scroll_dir(body, LV_DIR_VER);
  lv_obj_set_scrollbar_mode(body, LV_SCROLLBAR_MODE_AUTO);
  // makeBox() removed all theme styles, including the scrollbar's.
  lv_obj_set_style_width(body, UI_SCROLLBAR_W, LV_PART_SCROLLBAR);
  lv_obj_set_style_radius(body, UI_SCROLLBAR_W / 2, LV_PART_SCROLLBAR);
  lv_obj_set_style_bg_opa(body, LV_OPA_COVER, LV_PART_SCROLLBAR);
  lv_obj_set_style_bg_color(body, hex(UI_COLOR_CARD_BORDER), LV_PART_SCROLLBAR);

  makeSection(body, "HEATER");
  u.onValue = makeStepRow(body, "ON below", StepId::ON_DOWN, StepId::ON_UP);
  u.offValue = makeStepRow(body, "OFF at", StepId::OFF_DOWN, StepId::OFF_UP);

  lv_obj_t* modeRow = makeRow(body);
  lv_obj_t* modeLabel = makeLabel(modeRow, &lv_font_montserrat_14, UI_COLOR_TEXT, "Mode");
  lv_obj_set_flex_grow(modeLabel, 1);
  u.mode = lv_buttonmatrix_create(modeRow);
  lv_buttonmatrix_set_map(u.mode, MODE_MAP);
  lv_buttonmatrix_set_button_ctrl_all(u.mode, LV_BUTTONMATRIX_CTRL_CHECKABLE);
  lv_buttonmatrix_set_one_checked(u.mode, true);
  lv_obj_set_size(u.mode, UI_MODE_SWITCH_W, UI_TOUCH_MIN);
  lv_obj_set_style_pad_all(u.mode, 0, LV_PART_MAIN);
  lv_obj_set_style_pad_gap(u.mode, UI_GAP, LV_PART_MAIN);
  lv_obj_set_style_border_width(u.mode, 0, LV_PART_MAIN);
  lv_obj_set_style_bg_opa(u.mode, LV_OPA_TRANSP, LV_PART_MAIN);
  lv_obj_set_style_bg_color(u.mode, hex(UI_COLOR_BUTTON), LV_PART_ITEMS);
  lv_obj_set_style_text_color(u.mode, hex(UI_COLOR_TEXT), LV_PART_ITEMS);
  lv_obj_set_style_bg_color(u.mode, hex(UI_COLOR_ACCENT), LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_set_style_text_color(u.mode, hex(UI_COLOR_BG), LV_PART_ITEMS | LV_STATE_CHECKED);
  lv_obj_add_event_cb(u.mode, onModeChanged, LV_EVENT_VALUE_CHANGED, nullptr);

  snprintf(s_text, sizeof s_text,
           "Safety: always OFF at %.0f " DEG "C, on a water sensor fault, or with no reading for %lu s. "
           "At least %lu s off between cycles.",
           HEATER_HARD_LIMIT_C, static_cast<unsigned long>(HEATER_MAX_DATA_AGE_MS / 1000),
           static_cast<unsigned long>(HEATER_MIN_OFF_TIME_MS / 1000));
  lv_obj_t* note = makeLabel(body, &lv_font_montserrat_12, UI_COLOR_MUTED, s_text);
  lv_obj_set_width(note, lv_pct(100));
  lv_label_set_long_mode(note, LV_LABEL_LONG_WRAP);

  makeSection(body, "CALIBRATION");
  u.calStatus[static_cast<uint8_t>(CalMode::CLEAR_WATER)] = makeCalRow(body, "CLEAR WATER", CalMode::CLEAR_WATER);
  u.calStatus[static_cast<uint8_t>(CalMode::PH7)] = makeCalRow(body, "pH 7", CalMode::PH7);
  u.calStatus[static_cast<uint8_t>(CalMode::PH4)] = makeCalRow(body, "pH 4", CalMode::PH4);

  makeSection(body, "SYSTEM");
  lv_obj_t* sys = makeRow(body);
  lv_obj_t* touchBtn = makeButton(sys, "TOUCH CAL", UI_CAL_BTN_W, UI_TOUCH_MIN, onTouchCal, nullptr);
  lv_obj_set_flex_grow(touchBtn, 1);
  lv_obj_t* defBtn = makeButton(sys, "DEFAULTS", UI_CAL_BTN_W, UI_TOUCH_MIN, onDefaults, nullptr);
  lv_obj_set_flex_grow(defBtn, 1);
}

void openSettings() {
  loadPending();
  refreshSettingsValues();
  refreshCalStatus();
  lv_obj_scroll_to_y(s_set.body, 0, LV_ANIM_OFF);
  lv_screen_load(s_set.scr);
}

void openSettingsKeepEdits() {
  refreshSettingsValues();
  refreshCalStatus();
  lv_screen_load(s_set.scr);
}

// ---------------------------------------------------------------------
//  Navigation and confirmed actions
// ---------------------------------------------------------------------
void goToDashboard() {
  refreshDashboard(s_last);
  lv_screen_load(s_dash.scr);
}

void runAction(Action a) {
  switch (a) {
    case Action::NONE:
      break;

    case Action::SAVE_HEATER: {
      // Only the heater fields come from the edit copy; calibration values
      // are taken fresh so a calibration saved meanwhile is not undone.
      Settings s = settingsGet();
      s.heaterOnC = s_set.pending.heaterOnC;
      s.heaterOffC = s_set.pending.heaterOffC;
      s.heaterMode = s_set.pending.heaterMode;
      const bool ok = settingsSave(s);
      loadPending();
      refreshSettingsValues();
      if (!ok) showInfo("STORAGE ERROR", "Settings are active now but could not be written to flash.");
      break;
    }

    case Action::DISCARD_AND_EXIT:
      loadPending();
      goToDashboard();
      break;

    case Action::RESTORE_DEFAULTS: {
      const bool ok = settingsRestoreDefaults();
      loadPending();
      refreshSettingsValues();
      refreshCalStatus();
      if (!ok) showInfo("STORAGE ERROR", "Defaults are active now but could not be written to flash.");
      break;
    }

    case Action::RECAL_TOUCH:
      s_touchCalRequested = true;
      break;

    case Action::SAVE_CAL: {
      Settings s = settingsGet();
      switch (s_cal.mode) {
        case CalMode::CLEAR_WATER: s.clearWaterV = s_cal.capturedV; break;
        case CalMode::PH7:         s.ph7V = s_cal.capturedV; s.ph7Calibrated = true; break;
        case CalMode::PH4:         s.ph4V = s_cal.capturedV; s.ph4Calibrated = true; break;
      }
      const bool ok = settingsSave(s);
      refreshCalStored();
      refreshCalStatus();
      showInfo(ok ? "SAVED" : "STORAGE ERROR",
               ok ? "Calibration saved." : "Calibration is active now but could not be written to flash.");
      break;
    }
  }
}

// ---------------------------------------------------------------------
//  Periodic refresh
// ---------------------------------------------------------------------
void refreshTimerCb(lv_timer_t*) {
  SensorSnapshot d;
  sensorsGetSnapshot(d);
  lv_obj_t* active = lv_screen_active();

  if (d.sequence != s_lastSeq) {
    s_lastSeq = d.sequence;
    s_last = d;
    refreshDashboard(d);
    if (active == s_trend.scr) refreshTrendNow(d);
    if (active == s_cal.scr) refreshCal(d);
  }
  if (active == s_trend.scr) refreshTrendChart(false);
}

}  // namespace

void uiInit() {
  lv_display_t* disp = lv_display_get_default();
  lv_theme_t* theme = lv_theme_default_init(disp, hex(UI_COLOR_ACCENT), hex(UI_COLOR_WARN), true,
                                            &lv_font_montserrat_14);
  lv_display_set_theme(disp, theme);

  initStyles();
  buildDashboard();
  buildTrend();
  buildSettings();
  buildCal();

  lv_screen_load(s_dash.scr);
  lv_timer_create(refreshTimerCb, UI_REFRESH_INTERVAL_MS, nullptr);
}

bool uiConsumeTouchCalRequest() {
  const bool requested = s_touchCalRequested;
  s_touchCalRequested = false;
  return requested;
}
