/*
  Model Railroad Crossing Gate
  Board: Elegoo Uno R3 (Super Starter Kit)

  Parts used from the kit:
    - HC-SR04 ultrasonic sensor        (detects the train)
    - 28BYJ-48 stepper + ULN2003 board (moves the gate arm)
    - 2 red LEDs + 2x 220 ohm resistors (alternating crossing lights)
    - Active buzzer (optional bell)

  Behavior:
    1. Train comes within DETECT_DISTANCE_CM of the sensor -> gate lowers,
       lights flash, bell rings while the gate is moving down.
    2. Gate stays down as long as the train is seen.
    3. After the sensor has seen nothing for CLEAR_DELAY_MS, the gate rises.
    4. If a train shows up again while the gate is rising, it goes back down.

  The gate must be in the UP position when the board powers on
  (the stepper has no position sensor; power-on position = "up").
*/

// ---------------- Pins ----------------
const int TRIG_PIN   = 7;
const int ECHO_PIN   = 6;
const int LED_A_PIN  = 4;
const int LED_B_PIN  = 5;
const int BUZZER_PIN = 3;
const int STEPPER_PINS[4] = {8, 9, 10, 11};   // ULN2003 IN1..IN4

// ---------------- Settings (tune these) ----------------
const int  DETECT_DISTANCE_CM  = 10;    // train closer than this = detected
const int  DETECT_CONFIRM_READS = 2;    // consecutive hits required (filters noise)
const unsigned long CLEAR_DELAY_MS = 3000;  // wait after train leaves before raising
const long GATE_DOWN_STEPS     = 512;   // 2048 steps = 1 rev, so 512 = 90 degrees
const int  GATE_DIRECTION      = 1;     // set to -1 if the gate moves the wrong way
const unsigned int STEP_INTERVAL_US = 3000; // lower = faster (min ~2000)
const unsigned long FLASH_MS   = 500;   // crossing light flash rate
const bool USE_BUZZER          = true;

// ---------------- State ----------------
long currentPos = 0;          // 0 = up, GATE_DOWN_STEPS = down
long targetPos  = 0;
int  phase      = 0;          // stepper coil phase 0..3
unsigned long lastStepUs   = 0;
unsigned long lastPingMs   = 0;
unsigned long lastSeenMs   = 0;
unsigned long lastFlashMs  = 0;
bool flashState   = false;
bool trainPresent = false;
int  hitCount     = 0;

// Full-step sequence for 28BYJ-48 via ULN2003 (2048 steps/rev)
const byte STEP_SEQ[4][4] = {
  {1, 1, 0, 0},
  {0, 1, 1, 0},
  {0, 0, 1, 1},
  {1, 0, 0, 1}
};

void setup() {
  Serial.begin(9600);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(LED_A_PIN, OUTPUT);
  pinMode(LED_B_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  for (int i = 0; i < 4; i++) pinMode(STEPPER_PINS[i], OUTPUT);
  releaseMotor();
  Serial.println(F("Crossing ready. Gate assumed UP."));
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
    targetPos = GATE_DOWN_STEPS;
  } else if (targetPos != 0 && nowMs - lastSeenMs >= CLEAR_DELAY_MS) {
    targetPos = 0;
    Serial.println(F("Clear delay done - raising gate"));
  }

  // ---- 3. Move the stepper one step if it's time ----
  updateStepper();

  // ---- 4. Lights and bell ----
  bool active = (currentPos != 0 || targetPos != 0);
  updateLights(active, nowMs);
  if (USE_BUZZER) {
    bool lowering = (targetPos > currentPos);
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
  // 6000 us timeout ~ 1 m; keeps the stepper from stalling long
  unsigned long us = pulseIn(ECHO_PIN, HIGH, 6000UL);
  return us / 58;
}

void updateStepper() {
  if (currentPos == targetPos) {
    releaseMotor();          // cut coil current when idle (keeps motor cool)
    return;
  }
  unsigned long nowUs = micros();
  if (nowUs - lastStepUs < STEP_INTERVAL_US) return;
  lastStepUs = nowUs;

  int dir = (targetPos > currentPos) ? 1 : -1;
  currentPos += dir;
  phase = (phase + dir * GATE_DIRECTION + 4) % 4;
  for (int i = 0; i < 4; i++) digitalWrite(STEPPER_PINS[i], STEP_SEQ[phase][i]);
}

void releaseMotor() {
  for (int i = 0; i < 4; i++) digitalWrite(STEPPER_PINS[i], LOW);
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
