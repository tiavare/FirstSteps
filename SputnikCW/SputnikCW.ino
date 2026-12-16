/*
  SputnikCW - Morse code (CW) transmitter: Arduino Uno + Si5351

  The Si5351 makes the carrier; a band low-pass filter turns its square
  wave into a clean sine wave (see WIRING.md). The Uno keys it on and off
  in International Morse code.

  Bands (jumper to GND, then press reset):
    no jumper   1000 kHz AM band, MCW: carrier chopped at 700 Hz so a plain
                AM radio hears the dots and dashes as a tone (FCC Part 15).
    D7 -> GND   7.030 MHz, 40 m CW (ham licence needed)
    D8 -> GND   14.060 MHz, 20 m CW (ham licence needed)
  Fit the low-pass filter that matches the band before transmitting.

  Output: about 10 mW at 8 mA drive into 50 ohms, about 2 mW at 2 mA. Add the
  20 dB resistor pad from the wiring guide to get microwatts.

  Extras: a passive buzzer on D6 gives a local sidetone; the Uno's L LED
  follows the key.

  No extra libraries needed: only Wire.
*/

#include <Wire.h>

// ---- Settings you can change -----------------------------------------
#define CALLSIGN  "N0CALL"                 // <-- put your callsign here
const char     MESSAGE[]  = "VVV VVV DE " CALLSIGN " " CALLSIGN " SPUTNIK K";
const uint8_t  WPM        = 12;            // Morse speed, words per minute
const uint16_t REPEAT_GAP_MS = 5000;       // pause between repeats

const uint32_t AM_FREQ_HZ  = 1000000UL;    // AM band test (MCW)
const uint32_t B40_FREQ_HZ = 7030000UL;    // 40 m CW (QRP calling area)
const uint32_t B20_FREQ_HZ = 14060000UL;   // 20 m CW (QRP calling area)

const uint8_t  MAX_DRIVE   = 3;            // 0=2 mA, 1=4 mA, 2=6 mA, 3=8 mA
const uint16_t MCW_TONE_HZ = 700;          // tone heard on an AM radio
const uint16_t SIDETONE_HZ = 700;          // local buzzer pitch, 0 = off

const uint8_t  PIN_40M  = 7;
const uint8_t  PIN_20M  = 8;
const uint8_t  PIN_BUZZ = 6;
const uint8_t  LED      = LED_BUILTIN;
// ----------------------------------------------------------------------

const uint8_t  SI5351_ADDR = 0x60;
const uint32_t XTAL_HZ     = 25000000UL;
const uint8_t  CLK0_BASE   = 0x4C;   // CLK0 on, integer mode, PLL A, MS0; low 2 bits = drive

bool mcw = false;                    // true on the AM band
uint16_t dotMs;

// ---------------- Si5351 ----------------
void siWrite(uint8_t reg, uint8_t val) {
  Wire.beginTransmission(SI5351_ADDR);
  Wire.write(reg);
  Wire.write(val);
  Wire.endTransmission();
}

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

// Set CLK0 to freqHz (about 300 kHz to 100 MHz).
bool siSetFreq(uint32_t freqHz) {
  uint32_t div = (600000000UL + freqHz - 1) / freqHz;  // PLL >= 600 MHz
  if (div & 1) div++;                                   // even divider
  if (div < 6 || div > 2048) return false;
  uint32_t pll = freqHz * div;

  const uint32_t c = 1048575UL;                         // PLL A = 25 MHz x (a + b/c)
  uint32_t a = pll / XTAL_HZ;
  uint32_t b = (uint64_t)(pll % XTAL_HZ) * c / XTAL_HZ;
  uint32_t t = (128UL * b) / c;
  siWriteParams(26, 128UL * a + t - 512, 128UL * b - c * t, c);
  siWriteParams(42, 128UL * div - 512, 0, 1);          // MultiSynth 0 = div
  siWrite(16, CLK0_BASE | MAX_DRIVE);
  siWrite(177, 0xA0);                                   // reset PLLs
  return true;
}

void outputOn(bool on) { siWrite(3, on ? 0xFE : 0xFF); }
void setDrive(uint8_t d) { siWrite(16, CLK0_BASE | d); }

// ---------------- Keying ----------------
// CW: step the drive 2 -> 8 mA over a few ms to soften key clicks.
void cwKey(uint16_t ms) {
  setDrive(0);
  outputOn(true);
  for (uint8_t d = 1; d <= MAX_DRIVE; d++) { delay(1); setDrive(d); }
  delay(ms > 2 * MAX_DRIVE ? ms - 2 * MAX_DRIVE : 0);
  for (int8_t d = MAX_DRIVE - 1; d >= 0; d--) { setDrive(d); delay(1); }
  outputOn(false);
  setDrive(MAX_DRIVE);
}

// MCW: chop the carrier at MCW_TONE_HZ so an AM radio hears a tone.
void mcwKey(uint16_t ms) {
  const uint32_t half = 500000UL / MCW_TONE_HZ;
  uint32_t start = millis(), next = micros();
  bool on = false;
  while (millis() - start < ms) {
    if ((int32_t)(micros() - next) >= 0) {
      on = !on;
      outputOn(on);
      next += half;
    }
  }
  outputOn(false);
}

void keyDown(uint16_t ms) {
  digitalWrite(LED, HIGH);
  if (SIDETONE_HZ) tone(PIN_BUZZ, SIDETONE_HZ);
  if (mcw) mcwKey(ms); else cwKey(ms);
  noTone(PIN_BUZZ);
  digitalWrite(LED, LOW);
}

// ---------------- Morse ----------------
const char* morseFor(char c) {
  static const char* const letters[] = {
    ".-", "-...", "-.-.", "-..", ".", "..-.", "--.", "....", "..", ".---",
    "-.-", ".-..", "--", "-.", "---", ".--.", "--.-", ".-.", "...", "-",
    "..-", "...-", ".--", "-..-", "-.--", "--.."};
  static const char* const digits[] = {
    "-----", ".----", "..---", "...--", "....-",
    ".....", "-....", "--...", "---..", "----."};
  if (c >= 'a' && c <= 'z') c -= 32;
  if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
  if (c >= '0' && c <= '9') return digits[c - '0'];
  switch (c) {
    case '/': return "-..-.";
    case '?': return "..--..";
    case '.': return ".-.-.-";
    case ',': return "--..--";
    case '=': return "-...-";
  }
  return nullptr;
}

void sendChar(char c) {
  if (c == ' ') { delay(dotMs * 4); return; }  // word gap = 7 dots (3 already sent)
  const char* code = morseFor(c);
  if (!code) return;
  for (const char* p = code; *p; p++) {
    keyDown(*p == '.' ? dotMs : dotMs * 3);
    delay(dotMs);                               // gap inside a letter
  }
  delay(dotMs * 2);                             // letter gap = 3 dots
}

// ---------------- Main ----------------
void setup() {
  pinMode(LED, OUTPUT);
  pinMode(PIN_40M, INPUT_PULLUP);
  pinMode(PIN_20M, INPUT_PULLUP);
  Serial.begin(9600);
  Wire.begin();
  Wire.setClock(400000);
  dotMs = 1200 / WPM;

  Wire.beginTransmission(SI5351_ADDR);
  if (Wire.endTransmission() != 0) {
    Serial.println(F("Si5351 not found. Check SDA->A4, SCL->A5, VIN, GND."));
    while (true) { digitalWrite(LED, !digitalRead(LED)); delay(100); }
  }

  outputOn(false);
  for (uint8_t r = 16; r <= 23; r++) siWrite(r, 0x80);  // power down outputs
  siWrite(15, 0x00);                                    // PLLs from crystal
  siWrite(183, 0xD2);                                   // 10 pF crystal load

  uint32_t f;
  if (digitalRead(PIN_40M) == LOW)      f = B40_FREQ_HZ;
  else if (digitalRead(PIN_20M) == LOW) f = B20_FREQ_HZ;
  else { f = AM_FREQ_HZ; mcw = true; }
  siSetFreq(f);

  Serial.print(F("SputnikCW on "));
  Serial.print(f / 1000.0, 3);
  Serial.print(mcw ? F(" kHz, MCW (AM radio). ") : F(" kHz, CW. "));
  Serial.print(WPM);
  Serial.println(F(" WPM"));
  Serial.println(MESSAGE);
}

void loop() {
  for (const char* p = MESSAGE; *p; p++) sendChar(*p);
  delay(REPEAT_GAP_MS);
}
