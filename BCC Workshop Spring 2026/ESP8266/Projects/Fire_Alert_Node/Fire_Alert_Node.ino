// Fire Alert Node (ESP8266 NodeMCU)
// Shows a fire alarm on your phone. The alarm stays on until you press Reset.
// Wiring diagram: see README.md in this folder

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

const char* WIFI_NAME = "BCC-Fire-Alert-Node";
const char* WIFI_PASS = "bcc12345";   // at least 8 characters

const int FLAME_PIN  = D2;
const int GREEN_LED  = D5;
const int RED_LED    = D7;
const int BUZZER_PIN = D1;

ESP8266WebServer server(80);

bool alarmOn = false;

// This function makes the web page
void showPage() {
  String page = "<html><head>";
  page += "<meta name='viewport' content='width=device-width'>";
  page += "<meta http-equiv='refresh' content='2'>";   // reload every 2 seconds
  page += "</head><body style='font-family:sans-serif; text-align:center'>";
  page += "<h1>Fire Alert</h1>";

  if (alarmOn == true) {
    page += "<h1 style='color:red'>FIRE!</h1>";
    page += "<a href='/reset'>Reset alarm</a>";
  } else {
    page += "<h1 style='color:green'>SAFE</h1>";
  }

  page += "</body></html>";
  server.send(200, "text/html", page);
}

// This function runs when someone presses "Reset alarm"
void resetAlarm() {
  alarmOn = false;
  server.sendHeader("Location", "/");   // go back to the main page
  server.send(303);
}

void setup() {
  Serial.begin(115200);
  pinMode(FLAME_PIN, INPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  // The board makes its own WiFi
  WiFi.softAP(WIFI_NAME, WIFI_PASS);
  Serial.println();
  Serial.print("Open this in your phone browser: http://");
  Serial.println(WiFi.softAPIP());

  server.on("/", showPage);   // run showPage() when a phone opens the page
  server.on("/reset", resetAlarm);
  server.begin();
}

void loop() {
  server.handleClient();   // answer the phone

  if (digitalRead(FLAME_PIN) == LOW) {   // LOW = fire
    alarmOn = true;
    Serial.println("FIRE!");
  }

  if (alarmOn == true) {
    digitalWrite(RED_LED, HIGH);
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(BUZZER_PIN, HIGH);
  } else {
    digitalWrite(RED_LED, LOW);
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(BUZZER_PIN, LOW);
  }

  delay(100);
}
