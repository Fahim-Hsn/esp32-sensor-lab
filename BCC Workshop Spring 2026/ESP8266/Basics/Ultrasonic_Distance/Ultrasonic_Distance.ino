// Ultrasonic Distance (ESP8266 NodeMCU)
// Measures the distance to an object in cm.
// Wiring diagram: see README.md in this folder

const int TRIG_PIN = D0;
const int ECHO_PIN = D2;

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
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

void loop() {
  float distance = readDistance();

  Serial.print("Distance: ");
  Serial.print(distance);
  Serial.println(" cm");

  delay(500);
}
