int CW = 7;
int CCW = 8;

void setup() {
  pinMode(CW, OUTPUT);
  pinMode(CCW, OUTPUT);

  digitalWrite(CW, HIGH);
  digitalWrite(CCW, HIGH);
}

void loop() {

  // Clockwise
  digitalWrite(CW, LOW);     // ON
  digitalWrite(CCW, HIGH);   // OFF
  delay(5000);

  // Stop
  digitalWrite(CW, HIGH);
  digitalWrite(CCW, HIGH);
  delay(2000);

  // Anti Clockwise
  digitalWrite(CW, HIGH);
  digitalWrite(CCW, LOW);
  delay(5000);

  // Stop
  digitalWrite(CW, HIGH);
  digitalWrite(CCW, HIGH);
  delay(2000);
}