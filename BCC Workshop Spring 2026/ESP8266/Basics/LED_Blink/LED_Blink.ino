// LED Blink (ESP8266 NodeMCU)
// Turns an LED on and off, again and again.
// Wiring diagram: see README.md in this folder

const int LED_PIN = D5;

void setup() {
  pinMode(LED_PIN, OUTPUT);     // this pin sends power out
}

void loop() {
  digitalWrite(LED_PIN, HIGH);  // LED on
  delay(1000);                  // wait 1 second
  digitalWrite(LED_PIN, LOW);   // LED off
  delay(1000);
}
