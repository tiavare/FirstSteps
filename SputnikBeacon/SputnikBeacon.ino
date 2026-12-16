/*
  SputnikBeacon - Arduino Uno + Si5351 "beep-beep" beacon

  The Si5351 breakout makes the radio carrier (CLK0). The Uno sets the
  frequency over I2C, then switches the carrier on and off 1000 times a
  second to make an audible 1 kHz tone on an AM radio. The tone is sent in
  Sputnik-style pulses: 0.3 s beep, 0.3 s silence, repeat.

  Frequency:
    - Default: 1000 kHz (tune an AM radio to 1000).
    - Jumper from pin D7 to GND at power-up: 20.005 MHz, like the real
      Sputnik (needs a shortwave receiver in AM mode, and the 20 MHz
      low-pass filter, see the wiring guide).

  Wiring (see SputnikBeacon wiring guide):
    Si5351 VIN -> 5V, GND -> GND, SDA -> A4, SCL -> A5, CLK0 -> filter/antenna

  Keep it legal (FCC Part 15.219, 510-1705 kHz): final stage input power
  100 mW or less, antenna + ground lead 3 m or less total.

  No extra libraries needed: only Wire, which comes with the Arduino IDE.
*/

#include <Wire.h>

// ---- Settings you can change -----------------------------------------
const uint32_t AM_FREQ_HZ  = 1000000UL;   // 1000 kHz, AM broadcast band
const uint32_t SW_FREQ_HZ  = 20005000UL;  // 20.005 MHz, Sputnik's frequency
const uint16_t TONE_HZ     = 1000;        // audio tone heard on the radio
const uint16_t BEEP_MS     = 300;         // beep length
const uint16_t GAP_MS      = 300;         // silence between beeps
const uint8_t  BAND_PIN    = 7;           // jumper to GND = 20 MHz
const uint8_t  LED         = LED_BUILTIN; // lights during each beep
// ----------------------------------------------------------------------

const uint8_t  SI5351_ADDR = 0x60;
const uint32_t XTAL_HZ     = 25000000UL;  // crystal on the breakout

void siWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(SI5351_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

// Write the 8 parameter registers shared by PLLs and MultiSynths.
void siWriteParams(uint8_t baseReg, uint32_t p1, uint32_t p2, uint32_t p3) {
  Wire.beginTransmission(SI5351_ADDR);
  Wire.write(baseReg);
  Wire.write((p3 >> 8) & 0xFF);
  Wire.write(p3 & 0xFF);
  Wire.write((p1 >> 16) & 0x03);
  Wire.write((p1 >> 8) & 0xFF);
  Wire.write(p1 & 0xFF);
  Wire.write(((p3 >> 12) & 0xF0) | ((p2 >> 16) & 0x0F));
  Wire.write((p2 >> 8) & 0xFF);
  Wire.write(p2 & 0xFF);
  Wire.endTransmission();
}

// Set CLK0 to freqHz (about 300 kHz to 100 MHz). Returns false if out of range.
bool siSetFreq(uint32_t freqHz) {
  // Output divider: smallest even number that puts the PLL at 600 MHz or more.
  uint32_t div = (600000000UL + freqHz - 1) / freqHz;
  if (div & 1) div++;
  if (div < 6 || div > 2048) return false;
  uint32_t pll = freqHz * div;                 // 600-900 MHz

  // PLL A feedback = pll / 25 MHz = a + b/c
  const uint32_t c = 1048575UL;
  uint32_t a = pll / XTAL_HZ;
  uint32_t b = (uint64_t)(pll % XTAL_HZ) * c / XTAL_HZ;
  uint32_t t = (128UL * b) / c;
  siWriteParams(26, 128UL * a + t - 512, 128UL * b - c * t, c);  // PLL A

  // MultiSynth 0 = integer divider "div"
  siWriteParams(42, 128UL * div - 512, 0, 1);

  siWrite(16, 0x4F);   // CLK0: on, integer mode, from PLL A, MS0, 8 mA drive
  siWrite(177, 0xA0);  // reset PLLs
  return true;
}

void carrier(bool on) {
  siWrite(3, on ? 0xFE : 0xFF);  // register 3: 0 bit = output enabled
}

// Beep for ms milliseconds: chop the carrier at TONE_HZ so AM radios hear a tone.
void beep(uint16_t ms) {
  const uint32_t halfPeriod = 500000UL / TONE_HZ;  // microseconds
  uint32_t start = millis();
  uint32_t next = micros();
  bool on = false;
  digitalWrite(LED, HIGH);
  while (millis() - start < ms) {
    if ((int32_t)(micros() - next) >= 0) {
      on = !on;
      carrier(on);
      next += halfPeriod;
    }
  }
  carrier(false);
  digitalWrite(LED, LOW);
}

void setup() {
  pinMode(LED, OUTPUT);
  pinMode(BAND_PIN, INPUT_PULLUP);
  Serial.begin(9600);
  Wire.begin();
  Wire.setClock(400000);  // fast I2C so the 1 kHz chopping is clean

  // Check the Si5351 answers.
  Wire.beginTransmission(SI5351_ADDR);
  if (Wire.endTransmission() != 0) {
    Serial.println(F("Si5351 not found. Check SDA->A4, SCL->A5, VIN, GND."));
    while (true) {               // fast LED blink = wiring problem
      digitalWrite(LED, !digitalRead(LED));
      delay(100);
    }
  }

  carrier(false);
  for (uint8_t r = 16; r <= 23; r++) siWrite(r, 0x80);  // power down all outputs
  siWrite(15, 0x00);   // PLLs use the crystal
  siWrite(183, 0xD2);  // crystal load 10 pF

  uint32_t f = (digitalRead(BAND_PIN) == LOW) ? SW_FREQ_HZ : AM_FREQ_HZ;
  siSetFreq(f);

  Serial.print(F("Sputnik beacon on "));
  Serial.print(f / 1000.0, 3);
  Serial.println(F(" kHz. Beep-beep..."));
}

void loop() {
  beep(BEEP_MS);
  delay(GAP_MS);
}
