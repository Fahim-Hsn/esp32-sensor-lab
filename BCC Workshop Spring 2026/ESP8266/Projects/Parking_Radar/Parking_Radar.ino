// Parking Radar (ESP8266 NodeMCU)
// Like the sensor behind a car: the closer the object, the faster the beep.
// Wiring diagram: see README.md in this folder

const int TRIG_PIN   = D0;
const int ECHO_PIN   = D2;
const int GREEN_LED  = D5;
const int YELLOW_LED = D6;
const int RED_LED    = D7;
const int BUZZER_PIN = D1;

void setup() {
  Serial.begin(115200);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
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

// Beep once, then wait
void beep(int waitTime) {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(50);
  digitalWrite(BUZZER_PIN, LOW);
  delay(waitTime);
}

void loop() {
  float distance = readDistance();
  Serial.println(distance);

  // First turn all LEDs off
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);

  if (distance == 0 || distance > 50) {
    digitalWrite(GREEN_LED, HIGH);    // far away: safe
    delay(100);
  } else if (distance > 20) {
    digitalWrite(YELLOW_LED, HIGH);   // getting closer: slow beep
    beep(400);
  } else {
    digitalWrite(RED_LED, HIGH);      // very close: fast beep
    beep(80);
  }
}
