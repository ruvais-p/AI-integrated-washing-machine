int motorPin = 11;

void setup() {
  pinMode(motorPin, OUTPUT);

  digitalWrite(motorPin, HIGH);  // Motor ON
  delay(2400);                   // Run motor for 2 seconds (change this value)

  digitalWrite(motorPin, LOW);   // Motor OFF
}

void loop() {
  // Empty so it runs only once
}