// Visitor Counter (ESP8266 NodeMCU)
// Counts how many people are inside a room and shows it on an OLED.
// Wiring diagram: see README.md in this folder

#include <Wire.h>
#include <U8g2lib.h>

// 1.3 inch OLED display (SH1106)
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0);

const int ENTRY_IR = D5;   // sensor at the entry gate
const int EXIT_IR  = D6;   // sensor at the exit gate

int people = 0;           // how many people are inside

void showCount() {
  Serial.print("People inside: ");
  Serial.println(people);

  oled.clearBuffer();
  oled.setFont(u8g2_font_ncenB14_tr);
  oled.drawStr(0, 20, "People:");
  oled.setCursor(0, 55);
  oled.print(people);
  oled.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  pinMode(ENTRY_IR, INPUT);
  pinMode(EXIT_IR, INPUT);
  oled.begin();
  showCount();
}

void loop() {
  // Someone comes in (LOW = the sensor sees something)
  if (digitalRead(ENTRY_IR) == LOW) {
    people = people + 1;
    showCount();

    // Wait until the person has passed, so we count only once
    while (digitalRead(ENTRY_IR) == LOW) {
      delay(10);
    }
    delay(300);
  }

  // Someone goes out
  if (digitalRead(EXIT_IR) == LOW) {
    if (people > 0) {
      people = people - 1;
    }
    showCount();

    while (digitalRead(EXIT_IR) == LOW) {
      delay(10);
    }
    delay(300);
  }
}
