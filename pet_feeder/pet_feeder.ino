// Pet feeder prototype: Arduino Uno + 28BYJ-48/ULN2003 + 1602A LCD + joystick
// Libraries: LiquidCrystal (built in), AccelStepper (install via Library Manager)

#include <LiquidCrystal.h>
#include <AccelStepper.h>

// ---------- Pins ----------
LiquidCrystal lcd(12, 11, 5, 4, 3, 2);                 // RS, E, D4, D5, D6, D7
AccelStepper motor(AccelStepper::HALF4WIRE, 6, 8, 7, 9); // IN1, IN3, IN2, IN4
const int JOY_X  = A0;
const int JOY_Y  = A1;
const int JOY_SW = 10;

// ---------- Settings to tune ----------
// Steps to lower the bowl. Half-steps: 4096 per spool revolution.
// DROP_STEPS = drop_cm / (3.14159 * spool_diameter_cm) * 4096
const long DROP_STEPS  = 32000;   // example: 50 cm drop, 2 cm spool
const long SLACK_STEPS = 800;     // extra unwinding so the cable goes slack
const int  DIR = 1;               // set to -1 if the bowl goes UP when lowering

// Seconds per half-hour unit. Set to 2 for quick bench testing, 1800 for real use.
const unsigned long SECS_PER_UNIT = 1800;
const int MAX_UNITS = 24;         // 24 x 30 min = 12 hours

// ---------- State ----------
enum State { SET, COUNTDOWN, LOWERING, DONE };
State state = SET;

int units = 8;                    // default 4 hours
unsigned long lastAdjust = 0;
unsigned long startMs = 0;
long totalSecs = 0;
bool jogging = false;

char cache0[17] = "", cache1[17] = "";

// Update the LCD only when the text actually changes (avoids flicker).
void show(const char* a, const char* b) {
  char l0[17], l1[17];
  snprintf(l0, 17, "%-16s", a);
  snprintf(l1, 17, "%-16s", b);
  if (strcmp(l0, cache0)) { lcd.setCursor(0, 0); lcd.print(l0); strcpy(cache0, l0); }
  if (strcmp(l1, cache1)) { lcd.setCursor(0, 1); lcd.print(l1); strcpy(cache1, l1); }
}

bool pressed() {
  static bool last = HIGH;
  bool now = digitalRead(JOY_SW);
  bool p = (last == HIGH && now == LOW);
  last = now;
  if (p) delay(30);               // crude debounce
  return p;
}

void setup() {
  lcd.begin(16, 2);
  pinMode(JOY_SW, INPUT_PULLUP);
  motor.setMaxSpeed(700);
  motor.setAcceleration(300);
  motor.disableOutputs();
}

void loop() {
  int xv = analogRead(JOY_X);
  int yv = analogRead(JOY_Y);
  char buf[17];

  switch (state) {

    case SET: {
      // Left/right changes the delay in 30-minute steps
      if (millis() - lastAdjust > 250) {
        if (xv > 700 && units < MAX_UNITS) { units++; lastAdjust = millis(); }
        else if (xv < 300 && units > 1)    { units--; lastAdjust = millis(); }
      }
      // Up/down jogs the motor so you can position the bowl
      if (yv < 300)      { motor.setSpeed(-DIR * 500); motor.runSpeed(); jogging = true; }
      else if (yv > 700) { motor.setSpeed( DIR * 500); motor.runSpeed(); jogging = true; }
      else if (jogging)  { motor.disableOutputs(); jogging = false; }

      int mins = units * 30;
      snprintf(buf, 17, "%d:%02d h", mins / 60, mins % 60);
      show("Feed in:", buf);

      if (pressed()) {
        motor.setCurrentPosition(0);      // current bowl position = "up"
        totalSecs = (long)units * SECS_PER_UNIT;
        startMs = millis();
        state = COUNTDOWN;
      }
      break;
    }

    case COUNTDOWN: {
      long rem = totalSecs - (long)((millis() - startMs) / 1000);
      if (rem < 0) rem = 0;
      snprintf(buf, 17, "%02ld:%02ld:%02ld", rem / 3600, (rem / 60) % 60, rem % 60);
      show("Counting down", buf);

      if (pressed()) { state = SET; break; }   // cancel
      if (rem == 0) state = LOWERING;
      break;
    }

    case LOWERING: {
      show("Feeding!", "Lowering bowl");
      motor.moveTo(DIR * (DROP_STEPS + SLACK_STEPS));
      while (motor.distanceToGo() != 0) motor.run();
      motor.disableOutputs();                  // release coils, stay down
      state = DONE;
      break;
    }

    case DONE: {
      show("Bowl is down", "Press to reset");
      if (pressed()) state = SET;
      break;
    }
  }
}
