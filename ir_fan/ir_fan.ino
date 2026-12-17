/*
  IR Remote Fan
  Board: Elegoo Uno R3 (Super Starter Kit)

  Parts used from the kit:
    - IR receiver module + IR remote
    - L293D motor driver chip
    - 3-6V DC motor with fan blade
    - Power supply module (powers the motor; recommended)

  Behavior:
    Remote button 1 -> fan on
    Remote button 2 -> fan off
    Every button press is printed to Serial Monitor (9600 baud), so you can
    see the code of any button and change START/STOP below.

  Library: "IRremote" (by shirriff, z3t0, ArminJo), version 4.x.
           Install from Arduino IDE: Tools > Manage Libraries > search "IRremote".
*/

#include <IRremote.hpp>

// ---------------- Pins ----------------
const int IR_PIN     = 11;  // IR receiver signal (Y / S / OUT)
const int ENABLE_PIN = 5;   // L293D pin 1  (Enable 1,2) - PWM speed
const int DIRA_PIN   = 3;   // L293D pin 2  (Input 1)
const int DIRB_PIN   = 4;   // L293D pin 7  (Input 2)

// ---------------- Remote buttons (Elegoo remote, NEC command codes) ----------------
const uint8_t START_BUTTON = 0x0C;  // "1"
const uint8_t STOP_BUTTON  = 0x18;  // "2"

// ---------------- Settings ----------------
const int FAN_SPEED = 255;  // 0-255. Below ~120 the motor may not start.

bool fanOn = false;

void setFan(bool on) {
  fanOn = on;
  if (on) {
    digitalWrite(DIRA_PIN, HIGH);   // swap HIGH/LOW to reverse blade direction
    digitalWrite(DIRB_PIN, LOW);
    analogWrite(ENABLE_PIN, FAN_SPEED);
  } else {
    analogWrite(ENABLE_PIN, 0);
    digitalWrite(DIRA_PIN, LOW);
    digitalWrite(DIRB_PIN, LOW);
  }
  Serial.println(on ? F("Fan ON") : F("Fan OFF"));
}

void setup() {
  Serial.begin(9600);
  pinMode(ENABLE_PIN, OUTPUT);
  pinMode(DIRA_PIN, OUTPUT);
  pinMode(DIRB_PIN, OUTPUT);
  setFan(false);

  IrReceiver.begin(IR_PIN, ENABLE_LED_FEEDBACK);  // built-in LED blinks on IR signal
  Serial.println(F("Ready. Press 1 for fan on, 2 for fan off."));
}

void loop() {
  if (IrReceiver.decode()) {
    IRData &d = IrReceiver.decodedIRData;

    // Ignore "button held down" repeat frames and unknown noise
    if (!(d.flags & IRDATA_FLAGS_IS_REPEAT) && d.protocol != UNKNOWN) {
      Serial.print(F("Button code: 0x"));
      Serial.println(d.command, HEX);

      if (d.command == START_BUTTON && !fanOn) {
        setFan(true);
      } else if (d.command == STOP_BUTTON && fanOn) {
        setFan(false);
      }
    }
    IrReceiver.resume();
  }
}
