#include "secrets.h"
#include <Firebase.h>
#include <WiFiS3.h>

// ================= Firebase =================
Firebase fb(REFERENCE_URL);

// ================= Control =================
bool isRunning = false;

// ================= Parameters =================
int detergent_amount = 0;
int soack_time = 0;
int spin_time = 0;
int wash_cycle = 0;
int water_level = 0;

// ================= Drum =================
int CW = 7;
int CCW = 8;

// ================= Pump =================
int enPin = 5;
int pumpIn1 = 3;
int pumpIn2 = 2;

// Calibration
float a = 0.02218;
float b = -3.570;
int motorSpeed = 128;

// ================= Valves =================
int INLET = 6;
int outletIn1 = 9;
int outletIn2 = 10;
int outletEnA = 11;

// ================= Timing =================
unsigned long rotateRunTime  = 5000;   // 5s each direction
unsigned long rotateStopTime = 2000;   // 2s pause between directions

// drainTime is NO LONGER a fixed constant.
// It is computed as 1.5x the actual fill time returned by fillWater().

// =====================================================
// LOGGER
// =====================================================
void pushLog(String event, String message) {
  unsigned long ts = millis();
  String path = "logs/" + String(ts);

  fb.setString(path + "/event", event);
  fb.setString(path + "/message", message);
  fb.setInt(path + "/time_ms", ts);

  Serial.print("[LOG] ");
  Serial.print(event);
  Serial.print(" → ");
  Serial.println(message);
}

void setStatus(String status) {
  fb.setString("current_status", status);
  Serial.print("[STATUS] ");
  Serial.println(status);
}

// =====================================================
// Firebase Helpers
// =====================================================
void clearLogs() {
  fb.remove("logs");
}

bool getStatus() {
  bool status = false;

  if (!fb.getBool("status", status)) {
    Serial.println("❌ Firebase read failed");
  }

  return status;
}

// =====================================================
// SETUP
// =====================================================
void setup() {
  Serial.begin(115200);
  while (!Serial);

  Serial.println("==== SYSTEM BOOTING ====");

  pinMode(CW, OUTPUT);
  pinMode(CCW, OUTPUT);
  pinMode(enPin, OUTPUT);
  pinMode(pumpIn1, OUTPUT);
  pinMode(pumpIn2, OUTPUT);
  pinMode(INLET, OUTPUT);
  pinMode(outletIn1, OUTPUT);
  pinMode(outletIn2, OUTPUT);
  pinMode(outletEnA, OUTPUT);

  stopDrum();
  stopPump();
  closeInletValve();
  stopOutletMotor();

  // ================= WiFi Safe Connect =================
  Serial.println("Connecting to WiFi...");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);

  unsigned long startTime = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - startTime < 10000) {
    Serial.print(".");
    delay(500);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("\n✅ WiFi Connected!");
    Serial.print("IP: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("\n❌ WiFi Failed! Continuing...");
  }
}

// =====================================================
// LOOP
// =====================================================
void loop() {

  Serial.println("Loop running...");

  bool status = getStatus();

  if (status && !isRunning) {

    isRunning = true;
    clearLogs();

    pushLog("WASH_STARTED", "Washing cycle started");
    setStatus("WASH_STARTED");

    fb.getInt("detergent_amount", detergent_amount);
    fb.getInt("soack_time", soack_time);
    fb.getInt("spin_time", spin_time);
    fb.getInt("wash_cycle", wash_cycle);
    fb.getInt("water_level", water_level);

    unsigned long soakTimeMs = soack_time * 60000UL;
    unsigned long spinTimeMs = spin_time * 60000UL;
    float waterML = water_level * 1000.0;

    // ── 1. Initial drum agitation (15 seconds) ──────────────
    rotateDrumForDuration(15000);

    // ── 2. Detergent dispense ────────────────────────────────
    dispense(detergent_amount);

    // ── 3. Fill water — capture actual fill duration ─────────
    unsigned long fillTimeMs = fillWater(waterML);

    // Drain time = 1.5x fill time (as required)
    unsigned long drainTimeMs = (unsigned long)(fillTimeMs * 1.5);

    // ── 4. Soak phase (FIXED) ─────────────────────────────
    {
      unsigned long soakStart = millis();
    
      // Rotate only up to 2 min OR remaining soak time
      unsigned long maxDrumTime = min(120000UL, soakTimeMs);
    
      Serial.print("[SOAK] Drum rotation ms: ");
      Serial.println(maxDrumTime);
    
      rotateDrumForDuration(maxDrumTime);
    
      unsigned long elapsed = millis() - soakStart;
    
      Serial.print("[SOAK] Elapsed after drum: ");
      Serial.println(elapsed);
    
      // Wait remaining soak time
      if (soakTimeMs > elapsed) {
        unsigned long remaining = soakTimeMs - elapsed;
    
        Serial.print("[SOAK] Remaining soak ms: ");
        Serial.println(remaining);
    
        delay(remaining);
      } else {
        Serial.println("[SOAK] No remaining soak time");
      }
    }
    
    // ── 5. Main spin ─────────────────────────────────────────
    rotateDrumForDuration(spinTimeMs);

    // ── 6. Rinse cycles ──────────────────────────────────────
    for (int i = 0; i < wash_cycle; i++) {

      Serial.print("[RINSE] Cycle ");
      Serial.println(i + 1);

      // Drain — 1.5x fill time
      pushLog("DRAIN_START", "Draining before rinse");
      openOutletValve();
      delay(drainTimeMs);
      closeOutletValve();
      pushLog("DRAIN_STOP", "Drain complete");

      // Refill — also update drainTimeMs in case waterML changes
      // (it won't here, but good practice)
      fillTimeMs = fillWater(waterML);
      drainTimeMs = (unsigned long)(fillTimeMs * 1.5);

      // Spin rinse
      rotateDrumForDuration(spinTimeMs);
    }

    // ── 7. Final drain ───────────────────────────────────────
    pushLog("FINAL_DRAIN_START", "Final drain");
    openOutletValve();
    delay(drainTimeMs);
    closeOutletValve();
    pushLog("FINAL_DRAIN_STOP", "Final drain complete");

    pushLog("WASH_COMPLETE", "Done");
    setStatus("IDLE");

    fb.setBool("status", false);
    isRunning = false;
  }

  delay(2000);
}

// =====================================================
// DRUM
// =====================================================
void rotateCW() {
  digitalWrite(CW, LOW);
  digitalWrite(CCW, HIGH);
}

void rotateCCW() {
  digitalWrite(CW, HIGH);
  digitalWrite(CCW, LOW);
}

void stopDrum() {
  digitalWrite(CW, HIGH);
  digitalWrite(CCW, HIGH);
}

// FIX: Each sub-step (run / pause) checks remaining time
// before executing, so the function never overshoots its
// totalTime budget by a full cycle.
void rotateDrumForDuration(unsigned long totalTime) {
  unsigned long startTime = millis();

  Serial.print("[DRUM] Rotating for ms: ");
  Serial.println(totalTime);

  while (true) {
    unsigned long elapsed = millis() - startTime;
    if (elapsed >= totalTime) break;
    unsigned long remaining = totalTime - elapsed;

    // ── CW run ──
    rotateCW();
    if (remaining <= rotateRunTime) {
      delay(remaining);
      stopDrum();
      return;
    }
    delay(rotateRunTime);
    stopDrum();

    // ── Pause after CW ──
    elapsed = millis() - startTime;
    if (elapsed >= totalTime) break;
    remaining = totalTime - elapsed;

    if (remaining <= rotateStopTime) {
      delay(remaining);
      return;
    }
    delay(rotateStopTime);

    // ── CCW run ──
    elapsed = millis() - startTime;
    if (elapsed >= totalTime) break;
    remaining = totalTime - elapsed;

    rotateCCW();
    if (remaining <= rotateRunTime) {
      delay(remaining);
      stopDrum();
      return;
    }
    delay(rotateRunTime);
    stopDrum();

    // ── Pause after CCW ──
    elapsed = millis() - startTime;
    if (elapsed >= totalTime) break;
    remaining = totalTime - elapsed;

    if (remaining <= rotateStopTime) {
      delay(remaining);
      return;
    }
    delay(rotateStopTime);
  }

  stopDrum();
  Serial.println("[DRUM] Rotation complete");
}

// =====================================================
// PUMP
// =====================================================
void stopPump() {
  analogWrite(enPin, 0);
  digitalWrite(pumpIn1, LOW);
  digitalWrite(pumpIn2, LOW);
}

void dispense(float ml) {
  float cal_ml = ml * 0.41;
  float time_ms = (cal_ml - b) / a;

  if (time_ms < 0) time_ms = 0;

  Serial.print("[PUMP] Dispensing ml: ");
  Serial.println(ml);

  analogWrite(enPin, motorSpeed);
  digitalWrite(pumpIn1, HIGH);
  digitalWrite(pumpIn2, LOW);

  delay((unsigned long)time_ms);
  stopPump();
}

// =====================================================
// WATER INLET
// =====================================================
void openInletValve() {
  digitalWrite(INLET, LOW);
}

void closeInletValve() {
  digitalWrite(INLET, HIGH);
}

// FIX: Returns actual fill duration in ms so the caller
// can compute drain time as 1.5x this value.
unsigned long fillWater(float ml) {
  unsigned long fillTime = (unsigned long)((ml / 650.0) * 10000.0);

  Serial.print("[INLET] Fill time ms: ");
  Serial.println(fillTime);

  pushLog("WATER_FILL_START", "Filling " + String(ml) + " ml");

  openInletValve();
  delay(fillTime);
  closeInletValve();

  pushLog("WATER_FILL_STOP", "Fill done");

  return fillTime;
}

// =====================================================
// OUTLET
// =====================================================
void stopOutletMotor() {
  digitalWrite(outletIn1, LOW);
  digitalWrite(outletIn2, LOW);
  analogWrite(outletEnA, 0);
}

void openOutletValve() {
  digitalWrite(outletIn1, LOW);
  digitalWrite(outletIn2, HIGH);
  analogWrite(outletEnA, 255);
  delay(7000);      // 7s to physically open the valve
  stopOutletMotor();
}

void closeOutletValve() {
  digitalWrite(outletIn1, HIGH);
  digitalWrite(outletIn2, LOW);
  analogWrite(outletEnA, 255);
  delay(7000);      // 7s to physically close the valve
  stopOutletMotor();
}