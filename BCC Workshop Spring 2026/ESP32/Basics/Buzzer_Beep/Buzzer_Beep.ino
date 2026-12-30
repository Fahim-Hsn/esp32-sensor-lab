// Buzzer Beep (ESP32)
// Beeps a buzzer once every second.
// Wiring diagram: see README.md in this folder

const int BUZZER_PIN = 23;

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
  digitalWrite(BUZZER_PIN, HIGH);   // sound on
  delay(500);
  digitalWrite(BUZZER_PIN, LOW);    // sound off
  delay(500);
}
