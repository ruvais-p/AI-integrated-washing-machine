// Motor control pins
int in1 = 9;
int in2 = 10;
int enA = 11;

void setup() {
  delay(5000);

  pinMode(in1, OUTPUT);
  pinMode(in2, OUTPUT);
  pinMode(enA, OUTPUT);

    //motor down
  // Rotate Anti-Clockwise
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  analogWrite(enA, 255);
  delay(6000);

  // Stop motor
  digitalWrite(in1, LOW);
  digitalWrite(in2, LOW);
  delay(1000);
}


void loop() {
  // put your main code here, to run repeatedly:

}
