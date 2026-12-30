// Fire and Gas Alarm (ESP32)
// A kitchen alarm with a different sound for fire and for gas.
// Wiring diagram: see README.md in this folder

const int FLAME_PIN  = 32;
const int GAS_PIN    = 34;
const int GREEN_LED  = 25;
const int RED_LED    = 27;
const int BUZZER_PIN = 23;

int cleanAir = 0;   // gas value in clean air

void setup() {
  Serial.begin(115200);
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
    tone(BUZZER_PIN, 2500);            // high sound
  } else if (gas > cleanAir + 400) {   // much more gas than clean air
    Serial.println("GAS LEAK!");
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(RED_LED, HIGH);
    tone(BUZZER_PIN, 800);             // low sound
  } else {
    digitalWrite(GREEN_LED, HIGH);     // all safe
    digitalWrite(RED_LED, LOW);
    noTone(BUZZER_PIN);
  }

  delay(200);
}
