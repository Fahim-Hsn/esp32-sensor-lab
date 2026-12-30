// Gas Sensor (ESP32)
// Shows how much gas is in the air as a number.
// Wiring diagram: see README.md in this folder

const int GAS_PIN = 34;

void setup() {
  Serial.begin(115200);
}

void loop() {
  int gas = analogRead(GAS_PIN);   // bigger number = more gas

  Serial.print("Gas: ");
  Serial.println(gas);

  delay(500);
}
