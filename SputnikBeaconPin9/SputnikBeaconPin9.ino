/*
  SputnikBeaconPin9 - Sputnik "beep-beep" beacon using only the Arduino Uno

  No extra radio board. Timer1 toggles pin 9 at 1 MHz (16 MHz / 16), which
  an AM radio tuned to about 1000 kHz picks up. Timer2 switches that signal
  on and off 1000 times a second, so the radio hears a 1 kHz tone. The tone
  is sent in Sputnik-style pulses: 0.3 s beep, 0.3 s silence.

  Wiring (see WIRING.md): pin 9 -> 1 kOhm -> filter -> antenna wire.

  The Uno's clock can be a little off, so the signal may land a few kHz
  away from 1000 kHz. Tune slowly between about 990 and 1010 kHz.

  Keep it legal (FCC Part 15.219): final stage input power 100 mW or less,
  antenna + ground lead 3 m or less total.

  No extra libraries needed. Note: this uses Timer1 and Timer2, so
  analogWrite() on pins 3, 9, 10, 11, tone() and the Servo library won't
  work in the same sketch.
*/

// ---- Settings you can change -----------------------------------------
// Carrier = 16 MHz / (2 x (DIVIDER + 1)). Pick one that is clear on your radio:
//   7 -> 1000 kHz   6 -> 1143 kHz   5 -> 1333 kHz   8 -> 889 kHz   9 -> 800 kHz
const uint8_t  DIVIDER = 7;
const uint16_t BEEP_MS = 300;   // beep length
const uint16_t GAP_MS  = 300;   // silence between beeps
// ----------------------------------------------------------------------

const uint8_t RF_PIN = 9;       // OC1A: Timer1's output pin
const uint8_t LED    = LED_BUILTIN;

volatile bool beeping = false;

// Runs 2000 times a second. While beeping, it connects and disconnects
// pin 9 from Timer1 every time, which makes a 1 kHz tone on the radio.
ISR(TIMER2_COMPA_vect) {
  if (beeping) {
    TCCR1A ^= _BV(COM1A0);       // carrier on <-> off
  } else {
    TCCR1A &= ~_BV(COM1A0);      // carrier off; pin 9 sits LOW
  }
}

void setupCarrier() {
  pinMode(RF_PIN, OUTPUT);
  digitalWrite(RF_PIN, LOW);     // level the pin rests at while the carrier is off
  TCCR1A = 0;                    // Timer1: CTC mode, output starts disconnected
  TCCR1B = _BV(WGM12) | _BV(CS10);  // CTC (top = OCR1A), no prescaler: 16 MHz
  OCR1A  = DIVIDER;
  TCNT1  = 0;
}

void setupToneTimer() {
  TCCR2A = _BV(WGM21);           // Timer2: CTC mode
  TCCR2B = _BV(CS22);            // prescaler 64: 250 kHz
  OCR2A  = 124;                  // 250 kHz / 125 = 2000 interrupts a second
  TIMSK2 = _BV(OCIE2A);          // enable the compare interrupt
}

void setup() {
  pinMode(LED, OUTPUT);
  Serial.begin(9600);
  setupCarrier();
  setupToneTimer();

  float khz = 16000.0 / (2.0 * (DIVIDER + 1));
  Serial.print(F("Sputnik beacon on pin 9, about "));
  Serial.print(khz, 0);
  Serial.println(F(" kHz. Beep-beep..."));
}

void loop() {
  beeping = true;
  digitalWrite(LED, HIGH);
  delay(BEEP_MS);

  beeping = false;
  digitalWrite(LED, LOW);
  delay(GAP_MS);
}
