// Smart Traffic Light (ESP8266 NodeMCU)
// The light is red until a car arrives, then it turns green.
// Wiring diagram: see README.md in this folder

const int IR_PIN     = D2;
const int GREEN_LED  = D5;
const int YELLOW_LED = D6;
const int RED_LED    = D7;

void setup() {
  Serial.begin(115200);
  pinMode(IR_PIN, INPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
}

void loop() {
  Serial.println("RED");
  digitalWrite(RED_LED, HIGH);
  delay(3000);

  while (digitalRead(IR_PIN) == HIGH) {   // no car: keep waiting
    delay(20);
  }
  digitalWrite(RED_LED, LOW);

  Serial.println("GREEN");
  digitalWrite(GREEN_LED, HIGH);
  delay(5000);
  digitalWrite(GREEN_LED, LOW);

  Serial.println("YELLOW");
  digitalWrite(YELLOW_LED, HIGH);
  delay(1500);
  digitalWrite(YELLOW_LED, LOW);
}
