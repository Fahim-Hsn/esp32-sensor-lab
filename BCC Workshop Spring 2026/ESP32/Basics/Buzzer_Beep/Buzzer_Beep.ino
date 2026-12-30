// Buzzer Beep (ESP32)
// Beeps a buzzer once every second.
// Wiring diagram: see README.md in this folder

const int BUZZER_PIN = 23;

void setup() {
  pinMode(BUZZER_PIN, OUTPUT);
}

void loop() {
  tone(BUZZER_PIN, 2000);   // sound on (2000 = how high the sound is)
  delay(200);
  noTone(BUZZER_PIN);       // sound off
  delay(800);
}
