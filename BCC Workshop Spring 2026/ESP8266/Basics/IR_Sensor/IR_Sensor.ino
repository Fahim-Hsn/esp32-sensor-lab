// IR Sensor (ESP8266 NodeMCU)
// The LED turns on when something is close to the sensor.
// Wiring diagram: see README.md in this folder

const int IR_PIN  = D2;
const int LED_PIN = D5;

void setup() {
  Serial.begin(115200);
  pinMode(IR_PIN, INPUT);       // the sensor sends a signal IN
  pinMode(LED_PIN, OUTPUT);
}

void loop() {
  int value = digitalRead(IR_PIN);

  // This sensor gives LOW when it sees something
  if (value == LOW) {
    digitalWrite(LED_PIN, HIGH);
    Serial.println("Object detected");
  } else {
    digitalWrite(LED_PIN, LOW);
    Serial.println("Nothing here");
  }

  delay(200);
}
