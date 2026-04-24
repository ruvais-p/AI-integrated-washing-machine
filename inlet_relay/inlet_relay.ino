int INLET = 6;

void setup() {
  pinMode(INLET, OUTPUT);

  digitalWrite(INLET, HIGH);

  digitalWrite(INLET, HIGH);
  delay(1000);

    // Clockwise
  digitalWrite(INLET, LOW);     // ON
  delay(10000);

  digitalWrite(INLET, HIGH);
  delay(2000);
}

void loop() {
}