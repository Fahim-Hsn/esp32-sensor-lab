// Reaction Game (Arduino Uno)
// Two players. When the yellow LED turns on, the fastest hand wins.
// Wiring diagram: see README.md in this folder

const int PLAYER1_IR  = 2;
const int PLAYER2_IR  = 3;
const int PLAYER1_LED = 5;
const int GO_LED      = 6;
const int PLAYER2_LED = 7;
const int BUZZER_PIN  = 8;

void setup() {
  Serial.begin(9600);
  pinMode(PLAYER1_IR, INPUT);
  pinMode(PLAYER2_IR, INPUT);
  pinMode(PLAYER1_LED, OUTPUT);
  pinMode(GO_LED, OUTPUT);
  pinMode(PLAYER2_LED, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  randomSeed(analogRead(A0));   // makes the waiting time different every time
}

void loop() {
  Serial.println("Hands off! Get ready...");
  delay(random(2000, 5000));    // wait 2 to 5 seconds, nobody knows how long

  digitalWrite(GO_LED, HIGH);
  Serial.println("GO!");

  // Wait until one player covers a sensor (LOW = hand detected)
  while (digitalRead(PLAYER1_IR) == HIGH && digitalRead(PLAYER2_IR) == HIGH) {
    delay(1);
  }

  if (digitalRead(PLAYER1_IR) == LOW) {
    Serial.println("Player 1 wins!");
    digitalWrite(PLAYER1_LED, HIGH);
  } else {
    Serial.println("Player 2 wins!");
    digitalWrite(PLAYER2_LED, HIGH);
  }

  digitalWrite(BUZZER_PIN, HIGH);
  delay(300);
  digitalWrite(BUZZER_PIN, LOW);
  delay(3000);

  // Turn everything off for the next round
  digitalWrite(GO_LED, LOW);
  digitalWrite(PLAYER1_LED, LOW);
  digitalWrite(PLAYER2_LED, LOW);
}
