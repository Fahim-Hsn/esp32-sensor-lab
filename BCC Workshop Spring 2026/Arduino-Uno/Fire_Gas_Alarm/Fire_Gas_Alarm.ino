// Fire and Gas Alarm (Arduino Uno)
// A kitchen alarm. Fire gives one long sound, gas gives short beeps.
// Wiring diagram: see README.md in this folder

const int FLAME_PIN  = 2;
const int GAS_PIN    = A0;
const int GREEN_LED  = 5;
const int RED_LED    = 7;
const int BUZZER_PIN = 8;

int cleanAir = 0;   // gas value in clean air

void setup() {
  Serial.begin(9600);
  pinMode(FLAME_PIN, INPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  Serial.println("Gas sensor is heating up. Wait 20 seconds...");
  delay(20000);
  cleanAir = analogRead(GAS_PIN);
}

void loop() {
  int flame = digitalRead(FLAME_PIN);
  int gas = analogRead(GAS_PIN);

  Serial.print("Gas: ");
  Serial.println(gas);

  if (flame == LOW) {                  // LOW = fire
    Serial.println("FIRE!");
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);    // one long sound
  } else if (gas > cleanAir + 120) {   // much more gas than clean air
    Serial.println("GAS LEAK!");
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);
    digitalWrite(BUZZER_PIN, HIGH);    // short beeps
    delay(200);
    digitalWrite(BUZZER_PIN, LOW);
  } else {
    digitalWrite(GREEN_LED, HIGH);     // all safe
    digitalWrite(RED_LED, LOW);
    digitalWrite(BUZZER_PIN, LOW);
  }

  delay(200);
}
