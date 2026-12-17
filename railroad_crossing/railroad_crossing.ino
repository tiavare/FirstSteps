/*
  Model Railroad Crossing Gate
  Board: Elegoo Uno R3 (Super Starter Kit)

  Parts used from the kit:
    - HC-SR04 ultrasonic sensor         (detects the train)
    - SG90 servo                        (moves the gate arm)
    - 2 red LEDs + 2x 220 ohm resistors (alternating crossing lights)
    - Active buzzer (optional bell)

  Behavior:
    1. Train comes within DETECT_DISTANCE_CM of the sensor -> gate lowers,
       lights flash, bell rings while the gate is moving down.
    2. Gate stays down as long as the train is seen.
    3. After the sensor has seen nothing for CLEAR_DELAY_MS, the gate rises.
    4. If a train shows up again while the gate is rising, it goes back down.
*/

#include <Servo.h>

// ---------------- Pins ----------------
const int TRIG_PIN   = 7;
const int ECHO_PIN   = 6;
const int LED_A_PIN  = 4;
const int LED_B_PIN  = 5;
const int BUZZER_PIN = 3;
const int SERVO_PIN  = 9;

// ---------------- Settings (tune these) ----------------
const int  DETECT_DISTANCE_CM   = 10;   // train closer than this = detected
const int  DETECT_CONFIRM_READS = 2;    // consecutive hits required (filters noise)
const unsigned long CLEAR_DELAY_MS = 3000;  // wait after train leaves before raising
const int  GATE_UP_ANGLE        = 90;   // servo angle with gate raised
const int  GATE_DOWN_ANGLE      = 0;    // servo angle with gate lowered
const unsigned long SWEEP_MS_PER_DEG = 15;  // gate speed: larger = slower
const unsigned long FLASH_MS    = 500;  // crossing light flash rate
const bool USE_BUZZER           = true;

// ---------------- State ----------------
Servo gate;
int  currentAngle = GATE_UP_ANGLE;
int  targetAngle  = GATE_UP_ANGLE;
unsigned long lastSweepMs  = 0;
unsigned long lastPingMs   = 0;
unsigned long lastSeenMs   = 0;
unsigned long lastFlashMs  = 0;
bool flashState   = false;
bool trainPresent = false;
int  hitCount     = 0;

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_A_PIN, OUTPUT);
  pinMode(LED_B_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  gate.write(GATE_UP_ANGLE);   // set position before attach to reduce power-on jump
  gate.attach(SERVO_PIN);
  Serial.println(F("Crossing ready. Gate UP."));
}

void loop() {
  unsigned long nowMs = millis();

  // ---- 1. Read sensor every 60 ms (HC-SR04 needs ~60 ms between pings) ----
  if (nowMs - lastPingMs >= 60) {
    lastPingMs = nowMs;
    int cm = readDistanceCm();
    if (cm > 0 && cm < DETECT_DISTANCE_CM) {
      if (hitCount < DETECT_CONFIRM_READS) hitCount++;
    } else {
      hitCount = 0;
    }
    bool nowPresent = (hitCount >= DETECT_CONFIRM_READS);
    if (nowPresent != trainPresent) {
      trainPresent = nowPresent;
      Serial.print(trainPresent ? F("Train detected at ") : F("Sensor clear at "));
      Serial.print(cm);
      Serial.println(F(" cm"));
    }
  }

  // ---- 2. Decide where the gate should be ----
  if (trainPresent) {
    lastSeenMs = nowMs;
    targetAngle = GATE_DOWN_ANGLE;
  } else if (targetAngle != GATE_UP_ANGLE && nowMs - lastSeenMs >= CLEAR_DELAY_MS) {
    targetAngle = GATE_UP_ANGLE;
    Serial.println(F("Clear delay done - raising gate"));
  }

  // ---- 3. Sweep the servo one degree at a time ----
  if (currentAngle != targetAngle && nowMs - lastSweepMs >= SWEEP_MS_PER_DEG) {
    lastSweepMs = nowMs;
    currentAngle += (targetAngle > currentAngle) ? 1 : -1;
    gate.write(currentAngle);
  }

  // ---- 4. Lights and bell ----
  bool active = (currentAngle != GATE_UP_ANGLE || targetAngle != GATE_UP_ANGLE);
  updateLights(active, nowMs);
  if (USE_BUZZER) {
    bool lowering = (targetAngle == GATE_DOWN_ANGLE && currentAngle != GATE_DOWN_ANGLE);
    digitalWrite(BUZZER_PIN, lowering && flashState ? HIGH : LOW);
  }
}

// Returns distance in cm, or 0 if nothing within ~1 m.
int readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  unsigned long us = pulseIn(ECHO_PIN, HIGH, 6000UL);  // ~1 m timeout
  return us / 58;
}

void updateLights(bool active, unsigned long nowMs) {
  if (!active) {
    digitalWrite(LED_A_PIN, LOW);
    digitalWrite(LED_B_PIN, LOW);
    flashState = false;
    return;
  }
  if (nowMs - lastFlashMs >= FLASH_MS) {
    lastFlashMs = nowMs;
    flashState = !flashState;
  }
  digitalWrite(LED_A_PIN, flashState ? HIGH : LOW);
  digitalWrite(LED_B_PIN, flashState ? LOW : HIGH);
}
