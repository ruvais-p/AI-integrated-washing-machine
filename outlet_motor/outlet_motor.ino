// Motor control pins
int in1 = 8;
int in2 = 9;
int enA = 10;

void setup() {
  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(enA, OUTPUT);
}

void loop() {
  //motor up
  // Rotate Anti-Clockwise
  digitalWrite(in1, LOW);
  digitalWrite(in2, HIGH);
  analogWrite(enA, 255);
  delay(8000);

  // Stop motor
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  delay(1000);

  //motor down
  // Rotate Clockwise
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  analogWrite(enA, 255); // Speed (0–255)
  delay(8000);

  // Stop motor
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  delay(1000);

  
}