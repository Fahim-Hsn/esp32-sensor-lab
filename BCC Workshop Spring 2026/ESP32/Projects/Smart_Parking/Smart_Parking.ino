// Smart Parking (ESP32)
// Three parking slots. The OLED and your phone show how many are free.
// Wiring diagram: see README.md in this folder

#include <Wire.h>
#include <U8g2lib.h>
#include <WiFi.h>
#include <WebServer.h>

const char* WIFI_NAME = "BCC-Smart-Parking";
const char* WIFI_PASS = "bcc12345";   // at least 8 characters

// 1.3 inch OLED display (SH1106)
U8G2_SH1106_128X64_NONAME_F_HW_I2C oled(U8G2_R0);

const int IR_1 = 32;
const int IR_2 = 33;
const int IR_3 = 35;

// An LED is on when a car is in that slot
const int LED_1 = 25;
const int LED_2 = 26;
const int LED_3 = 27;

WebServer server(80);

int freeSlots = 3;

// This function makes the web page
void showPage() {
  String page = "<html><head>";
  page += "<meta name='viewport' content='width=device-width'>";
  page += "<meta http-equiv='refresh' content='2'>";   // reload every 2 seconds
  page += "</head><body style='font-family:sans-serif; text-align:center'>";
  page += "<h1>Smart Parking</h1>";
  page += "<h2>Free slots: " + String(freeSlots) + "</h2>";

  if (freeSlots == 0) {
    page += "<h1 style='color:red'>PARKING FULL</h1>";
  } else {
    page += "<h1 style='color:green'>WELCOME</h1>";
  }

  page += "</body></html>";
  server.send(200, "text/html", page);
}

void showOnOled() {
  oled.clearBuffer();
  oled.setFont(u8g2_font_ncenB14_tr);
  oled.drawStr(0, 20, "Free slots:");
  oled.setCursor(0, 55);
  oled.print(freeSlots);
  oled.sendBuffer();
}

void setup() {
  Serial.begin(115200);
  pinMode(IR_1, INPUT);
  pinMode(IR_2, INPUT);
  pinMode(IR_3, INPUT);
  pinMode(LED_1, OUTPUT);
  pinMode(LED_2, OUTPUT);
  pinMode(LED_3, OUTPUT);
  oled.begin();

  // The board makes its own WiFi
  WiFi.softAP(WIFI_NAME, WIFI_PASS);
  Serial.println();
  Serial.print("Open this in your phone browser: http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", showPage);   // run showPage() when a phone opens the page
  server.begin();
}

void loop() {
  server.handleClient();   // answer the phone

  freeSlots = 3;           // start with 3, then subtract every car

  if (digitalRead(IR_1) == LOW) {   // LOW = a car is here
    digitalWrite(LED_1, HIGH);
    freeSlots = freeSlots - 1;
  } else {
    digitalWrite(LED_1, LOW);
  }

  if (digitalRead(IR_2) == LOW) {
    digitalWrite(LED_2, HIGH);
    freeSlots = freeSlots - 1;
  } else {
    digitalWrite(LED_2, LOW);
  }

  if (digitalRead(IR_3) == LOW) {
    digitalWrite(LED_3, HIGH);
    freeSlots = freeSlots - 1;
  } else {
    digitalWrite(LED_3, LOW);
  }

  Serial.print("Free slots: ");
  Serial.println(freeSlots);
  showOnOled();

  delay(100);
}
