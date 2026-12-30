// Water Tank Monitor (ESP8266 NodeMCU)
// Shows the water level on your phone and warns before the tank overflows.
// Wiring diagram: see README.md in this folder

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

const char* WIFI_NAME = "IoT Workshop";
const char* WIFI_PASS = "12345678";   // at least 8 characters

const int TRIG_PIN   = D0;
const int ECHO_PIN   = D2;
const int GREEN_LED  = D5;
const int YELLOW_LED = D6;
const int RED_LED    = D7;
const int BUZZER_PIN = D1;

// Measure these two with your own tank
const float EMPTY_CM = 20;   // distance when the tank is empty
const float FULL_CM  = 4;    // distance when the tank is full

ESP8266WebServer server(80);

int percent = 0;   // how full the tank is

// This function makes the web page
void showPage() {
  String page = "<html><head>";
  page += "<meta name='viewport' content='width=device-width'>";
  page += "<meta http-equiv='refresh' content='2'>";   // reload every 2 seconds
  page += "</head><body style='font-family:sans-serif; text-align:center'>";
  page += "<h1>Water Tank</h1>";
  page += "<h1>" + String(percent) + "%</h1>";

  if (percent >= 90) {
    page += "<h2 style='color:orange'>FULL! Stop the pump</h2>";
  } else if (percent <= 20) {
    page += "<h2 style='color:red'>LOW! Start the pump</h2>";
  } else {
    page += "<h2 style='color:green'>Water level is good</h2>";
  }

  page += "</body></html>";
  server.send(200, "text/html", page);
}

// This function returns the distance in cm.
float readDistance() {
  // Send a short sound pulse
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // Measure how long the echo takes to come back
  long duration = pulseIn(ECHO_PIN, HIGH, 30000);

  // Sound goes to the object AND comes back, so we divide by 2
  float distance = duration * 0.0343 / 2;
  return distance;   // 0 means: no echo came back
}

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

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

  float distance = readDistance();

  if (distance > 0) {      // 0 means no echo, so keep the old value
    percent = (EMPTY_CM - distance) * 100 / (EMPTY_CM - FULL_CM);
    percent = constrain(percent, 0, 100);   // keep it between 0 and 100
  }

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.print(" cm   Full: ");
  Serial.print(percent);
  Serial.println("%");

  // First turn all LEDs off
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);

  if (percent >= 90) {
    digitalWrite(YELLOW_LED, HIGH);   // almost overflowing
    digitalWrite(BUZZER_PIN, HIGH);
  } else if (percent <= 20) {
    digitalWrite(RED_LED, HIGH);      // almost empty
    digitalWrite(BUZZER_PIN, LOW);
  } else {
    digitalWrite(GREEN_LED, HIGH);    // good level
    digitalWrite(BUZZER_PIN, LOW);
  }

  delay(100);
}
