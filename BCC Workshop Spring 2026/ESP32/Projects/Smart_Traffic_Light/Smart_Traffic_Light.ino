// Smart Traffic Light (ESP32)
// Two roads. A road gets green when a car is waiting there.
// Wiring diagram: see README.md in this folder

// Road A
const int IR_A     = 32;
const int GREEN_A  = 25;
const int YELLOW_A = 26;
const int RED_A    = 27;

// Road B
const int IR_B     = 33;
const int GREEN_B  = 16;
const int YELLOW_B = 17;
const int RED_B    = 19;

void setup() {
  Serial.begin(115200);
  pinMode(IR_A, INPUT);
  pinMode(GREEN_A, OUTPUT);
  pinMode(YELLOW_A, OUTPUT);
  pinMode(RED_A, OUTPUT);

  pinMode(IR_B, INPUT);
  pinMode(GREEN_B, OUTPUT);
  pinMode(YELLOW_B, OUTPUT);
  pinMode(RED_B, OUTPUT);

  digitalWrite(RED_A, HIGH);   // start with both roads red
  digitalWrite(RED_B, HIGH);
}

void loop() {
  // ---- Road A is green ----
  Serial.println("Road A: GREEN");
  digitalWrite(RED_A, LOW);
  digitalWrite(GREEN_A, HIGH);
  delay(3000);

  while (digitalRead(IR_B) == HIGH) {   // no car on Road B: keep waiting
    delay(20);
  }

  digitalWrite(GREEN_A, LOW);
  digitalWrite(YELLOW_A, HIGH);
  delay(1500);
  digitalWrite(YELLOW_A, LOW);
  digitalWrite(RED_A, HIGH);
  delay(500);

  // ---- Road B is green ----
  Serial.println("Road B: GREEN");
  digitalWrite(RED_B, LOW);
  digitalWrite(GREEN_B, HIGH);
  delay(3000);

  while (digitalRead(IR_A) == HIGH) {   // no car on Road A: keep waiting
    delay(20);
  }

  digitalWrite(GREEN_B, LOW);
  digitalWrite(YELLOW_B, HIGH);
  delay(1500);
  digitalWrite(YELLOW_B, LOW);
  digitalWrite(RED_B, HIGH);
  delay(500);
}
