// Gas Monitor (ESP8266 NodeMCU)
// Shows the gas value on your phone and sounds an alarm.
// Wiring diagram: see README.md in this folder

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>

const char* WIFI_NAME = "BCC-Gas-Monitor";
const char* WIFI_PASS = "bcc12345";   // at least 8 characters

const int GAS_PIN    = A0;
const int GREEN_LED  = D5;
const int RED_LED    = D7;
const int BUZZER_PIN = D1;

ESP8266WebServer server(80);

int cleanAir = 0;   // gas value in clean air
int gas = 0;        // gas value now

// This function makes the web page
void showPage() {
  String page = "<html><head>";
  page += "<meta name='viewport' content='width=device-width'>";
  page += "<meta http-equiv='refresh' content='2'>";   // reload every 2 seconds
  page += "</head><body style='font-family:sans-serif; text-align:center'>";
  page += "<h1>Gas Monitor</h1>";
  page += "<h2>Gas: " + String(gas) + "</h2>";

  if (gas > cleanAir + 120) {
    page += "<h1 style='color:red'>GAS LEAK!</h1>";
  } else {
    page += "<h1 style='color:green'>Air is clean</h1>";
  }

  page += "</body></html>";
  server.send(200, "text/html", page);
}

void setup() {
  Serial.begin(115200);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  Serial.println("Gas sensor is heating up. Wait 20 seconds...");
  delay(20000);
  cleanAir = analogRead(GAS_PIN);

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

  gas = analogRead(GAS_PIN);
  Serial.println(gas);

  if (gas > cleanAir + 120) {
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
