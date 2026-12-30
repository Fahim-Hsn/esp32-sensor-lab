// Flame Sensor (ESP8266 NodeMCU)
// The red LED turns on when the sensor sees fire.
// Wiring diagram: see README.md in this folder

const int FLAME_PIN = D2;
const int LED_PIN   = D7;

void setup() {
  Serial.begin(115200);
  pinMode(FLAME_PIN, INPUT);
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  int value = digitalRead(FLAME_PIN);

  // This sensor gives LOW when it sees fire
  if (value == LOW) {
    digitalWrite(LED_PIN, HIGH);
    Serial.println("FIRE!");
  } else {
    digitalWrite(LED_PIN, LOW);
    Serial.println("Safe");
  }

  delay(200);
}
