// Buzzer Beep (ESP8266 NodeMCU)
// Beeps a buzzer once every second.
// Wiring diagram: see README.md in this folder

const int BUZZER_PIN = D1;

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
  digitalWrite(BUZZER_PIN, HIGH);   // sound on
  delay(500);
  digitalWrite(BUZZER_PIN, LOW);    // sound off
  delay(500);
}
