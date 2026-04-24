int enPin = 5;   // Must be a PWM pin
int in1Pin = 3;  
int in2Pin = 2;  

float a = 0.02218;
float b = -3.570;

// Speed value: 0 to 255
int motorSpeed = 128;   // Half speed (~50%)

void dispense(float ml)
{
  float cal_ml = ml * 0.41;   // Fixed semicolon
  float time_ms = (cal_ml - b) / a;

  // Safety check
  if (time_ms < 0) time_ms = 0;

  // Run pump at selected speed
  analogWrite(enPin, motorSpeed);
  digitalWrite(in1Pin, HIGH);
  digitalWrite(in2Pin, LOW);

  delay((unsigned long)time_ms);

  // Stop pump
  analogWrite(enPin, 0);
  digitalWrite(in1Pin, LOW);
  digitalWrite(in2Pin, LOW);
}

void setup()
{
  pinMode(enPin, OUTPUT);
  pinMode(in1Pin, OUTPUT);
  pinMode(in2Pin, OUTPUT);

  // Ensure pump is OFF initially
  analogWrite(enPin, 0);
  digitalWrite(in1Pin, LOW);
  digitalWrite(in2Pin, LOW);

  delay(1000);

  dispense(20); // Dispense 20 mL
}

void loop()
{
}