// =========================
// WASHING MACHINE AUTOMATION
// User Input via Serial Monitor
// =========================

// -------------------------
// Drum Motor Pins
// -------------------------
int CW = 7;
int CCW = 8;

// -------------------------
// Detergent Pump Pins
// -------------------------
int enPin = 5;   // PWM pin
int pumpIn1 = 3;
int pumpIn2 = 2;

// Calibration values for detergent pump
float a = 0.02218;
float b = -3.570;
int motorSpeed = 128;   // 50% speed

// -------------------------
// Inlet Valve Pin
// -------------------------
int INLET = 6;

// -------------------------
// Outlet Valve Motor Pins
// -------------------------
int outletIn1 = 9;
int outletIn2 = 10;
int outletEnA = 11;

// -------------------------
// Default / User Input Values
// -------------------------
float detergentML = 20.0;     // user input in mL
float waterLiters = 1.0;      // user input in liters
float waterML = 1000.0;       // converted from liters
float soakMinutes = 5.0;      // user input in minutes
float washMinutes = 10.0;     // user input in minutes

unsigned long soakTime = 0;
unsigned long washTime = 0;
unsigned long drainTime = 1UL * 60UL * 1000UL; // 1 minute drain (can change)

// Drum rotation pattern
unsigned long rotateRunTime = 5000;   // 5 sec each direction
unsigned long rotateStopTime = 2000;  // 2 sec stop

// =========================
// SETUP
// =========================
void setup() {
  Serial.begin(9600);

  // Drum motor
  pinMode(CW, OUTPUT);
  pinMode(CCW, OUTPUT);

  // Pump
  pinMode(enPin, OUTPUT);
  pinMode(pumpIn1, OUTPUT);
  pinMode(pumpIn2, OUTPUT);

  // Inlet valve
  pinMode(INLET, OUTPUT);

  // Outlet valve motor
  pinMode(outletIn1, OUTPUT);
  pinMode(outletIn2, OUTPUT);
  pinMode(outletEnA, OUTPUT);

  // Safe initial states
  stopDrum();
  stopPump();
  closeInletValve();
  stopOutletMotor();

  delay(2000);

  Serial.println("==================================");
  Serial.println(" WASHING MACHINE AUTOMATION START ");
  Serial.println("==================================");

  // -------------------------
  // GET USER INPUTS
  // -------------------------
  detergentML = readFloatFromSerial("Enter detergent amount (mL): ");
  waterLiters = readFloatFromSerial("Enter water amount (Liters): ");
  soakMinutes = readFloatFromSerial("Enter soak time (minutes): ");
  washMinutes = readFloatFromSerial("Enter wash time (minutes): ");

  // Convert values
  waterML = waterLiters * 1000.0;
  soakTime = (unsigned long)(soakMinutes * 60.0 * 1000.0);
  washTime = (unsigned long)(washMinutes * 60.0 * 1000.0);

  // Show entered values
  Serial.println("\n========== USER SETTINGS ==========");
  Serial.print("Detergent: ");
  Serial.print(detergentML);
  Serial.println(" mL");

  Serial.print("Water: ");
  Serial.print(waterLiters);
  Serial.println(" L");

  Serial.print("Soak Time: ");
  Serial.print(soakMinutes);
  Serial.println(" min");

  Serial.print("Wash Time: ");
  Serial.print(washMinutes);
  Serial.println(" min");
  Serial.println("===================================\n");

  delay(2000);

  // -------------------------
  // STEP 1: Initial drum rotation
  // -------------------------
  Serial.println("Step 1: Initial drum rotation for 15 sec");
  rotateDrumForDuration(15000);

  // -------------------------
  // STEP 2: Dispense detergent
  // -------------------------
  Serial.println("Step 2: Dispensing detergent");
  dispense(detergentML);
  delay(2000);

  // -------------------------
  // STEP 3: Fill water
  // -------------------------
  Serial.println("Step 3: Filling water");
  fillWater(waterML);
  delay(2000);

  // -------------------------
  // STEP 4: Soak
  // -------------------------
  Serial.println("Step 4: Soaking...");
  delay(soakTime);

  // -------------------------
  // STEP 5: Wash rotation
  // -------------------------
  Serial.println("Step 5: Washing...");
  rotateDrumForDuration(washTime);

  // -------------------------
  // STEP 6: Open outlet valve
  // -------------------------
  Serial.println("Step 6: Opening outlet valve");
  openOutletValve();
  delay(1000);

  // -------------------------
  // STEP 7: Drain
  // -------------------------
  Serial.println("Step 7: Draining...");
  delay(drainTime);

  // -------------------------
  // STEP 8: Close outlet valve
  // -------------------------
  Serial.println("Step 8: Closing outlet valve");
  closeOutletValve();
  delay(1000);

  // -------------------------
  // STEP 9: End
  // -------------------------
  Serial.println("Wash cycle completed.");
}

void loop() {
  // Empty loop - runs only once
}

// =========================
// SERIAL INPUT FUNCTION
// =========================
float readFloatFromSerial(String message) {
  float value = 0;

  Serial.print(message);

  while (true) {
    while (Serial.available() == 0) {
      // Wait for input
    }

    value = Serial.parseFloat();

    // Clear remaining buffer
    while (Serial.available() > 0) {
      Serial.read();
    }

    if (value > 0) {
      Serial.println(value);
      return value;
    } else {
      Serial.println("Invalid input. Please enter a value greater than 0.");
      Serial.print(message);
    }
  }
}

// =========================
// DRUM FUNCTIONS
// =========================
void rotateCW() {
  digitalWrite(CW, LOW);      // ON
  digitalWrite(CCW, HIGH);    // OFF
}

void rotateCCW() {
  digitalWrite(CW, HIGH);     // OFF
  digitalWrite(CCW, LOW);     // ON
}

void stopDrum() {
  digitalWrite(CW, HIGH);
  digitalWrite(CCW, HIGH);
}

void rotateDrumForDuration(unsigned long totalTime) {
  unsigned long startTime = millis();

  while (millis() - startTime < totalTime) {
    // Clockwise
    rotateCW();
    delay(rotateRunTime);

    stopDrum();
    delay(rotateStopTime);

    if (millis() - startTime >= totalTime) break;

    // Anti-clockwise
    rotateCCW();
    delay(rotateRunTime);

    stopDrum();
    delay(rotateStopTime);
  }

  stopDrum();
}

// =========================
// DETERGENT PUMP FUNCTIONS
// =========================
void stopPump() {
  analogWrite(enPin, 0);
  digitalWrite(pumpIn1, LOW);
  digitalWrite(pumpIn2, LOW);
}

void dispense(float ml) {
  float cal_ml = ml * 0.41;
  float time_ms = (cal_ml - b) / a;

  if (time_ms < 0) time_ms = 0;

  analogWrite(enPin, motorSpeed);
  digitalWrite(pumpIn1, HIGH);
  digitalWrite(pumpIn2, LOW);

  delay((unsigned long)time_ms);

  stopPump();
}

// =========================
// INLET VALVE FUNCTIONS
// =========================
void openInletValve() {
  digitalWrite(INLET, LOW);   // ON
}

void closeInletValve() {
  digitalWrite(INLET, HIGH);  // OFF
}

void fillWater(float ml) {
  // Calibration:
  // 650 mL = 10 sec
  unsigned long fillTime = (unsigned long)((ml / 650.0) * 10000.0);

  Serial.print("Filling ");
  Serial.print(ml);
  Serial.println(" mL of water...");

  openInletValve();
  delay(fillTime);
  closeInletValve();
}

// =========================
// OUTLET VALVE FUNCTIONS
// =========================
void stopOutletMotor() {
  digitalWrite(outletIn1, LOW);
  digitalWrite(outletIn2, LOW);
  analogWrite(outletEnA, 0);
}

void openOutletValve() {
  digitalWrite(outletIn1, LOW);
  digitalWrite(outletIn2, HIGH);
  analogWrite(outletEnA, 255);
  delay(7000);   // tested opening time
  stopOutletMotor();
}

void closeOutletValve() {
  digitalWrite(outletIn1, HIGH);
  digitalWrite(outletIn2, LOW);
  analogWrite(outletEnA, 255);
  delay(7000);   // tested closing time
  stopOutletMotor();
}