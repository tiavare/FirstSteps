/*
  SputnikCC1101 - 70 cm Morse code (CW) beacon: Arduino Uno + CC1101 module

  The CC1101 (433 MHz version) makes a clean carrier near 432.100 MHz, the
  70 cm CW / weak-signal area. It runs in on-off keying (OOK) mode, and the
  Uno keys the carrier with the GDO0 pin: HIGH = key down. That is true CW.

  Ham licence needed. Listen with a 70 cm receiver in CW or USB mode, or an
  RTL-SDR dongle.

  !! The CC1101 is a 3.3 V chip. Power it from the Uno's 3.3V pin and put a
  !! 1k/2k voltage divider on every Uno output going to it (SCK, MOSI, CSN,
  !! GDO0). See WIRING.md.

  Wiring:  CSN <- D10   MOSI <- D11   MISO -> D12   SCK <- D13   GDO0 <- D2
  Extras:  passive buzzer on D6 (sidetone), LED + 330 ohm on D7 follows the key.

  No extra libraries needed: only SPI, which comes with the Arduino IDE.
*/

#include <SPI.h>

// ---- Settings you can change -----------------------------------------
#define CALLSIGN  "N0CALL"                 // <-- put your callsign here
const char     MESSAGE[]  = "VVV VVV DE " CALLSIGN " " CALLSIGN " SPUTNIK K";
const uint8_t  WPM        = 12;            // Morse speed, words per minute
const uint16_t REPEAT_GAP_MS = 5000;       // pause between repeats

const uint32_t FREQ_HZ    = 432100000UL;   // 432.100 MHz, 70 cm CW
const int32_t  FREQ_TRIM_HZ = 0;           // correct crystal error after you measure it

// Output power (CC1101 433 MHz table, approximate):
//   0x12 = -30 dBm (1 uW)   0x0E = -20 dBm (10 uW)   0x34 = -10 dBm (100 uW)
//   0x60 =   0 dBm (1 mW)   0x84 =  +5 dBm (3 mW)    0xC0 = +10 dBm (10 mW)
const uint8_t  PA_LEVEL   = 0x0E;          // start low: 10 uW

const uint16_t SIDETONE_HZ = 700;          // local buzzer pitch, 0 = off
const uint8_t  PIN_CSN  = 10;
const uint8_t  PIN_GDO0 = 2;               // key line
const uint8_t  PIN_BUZZ = 6;
const uint8_t  KEY_LED  = 7;               // LED + 330 ohm to GND (D13 is busy as SCK)
// ----------------------------------------------------------------------

uint16_t dotMs;
const uint32_t XTAL_HZ = 26000000UL;       // CC1101 module crystal

// ---------------- CC1101 ----------------
const SPISettings ccSpi(1000000, MSBFIRST, SPI_MODE0);  // slow: through dividers

void ccSelect() {
  digitalWrite(PIN_CSN, LOW);
  uint32_t t = millis();
  while (digitalRead(MISO) && millis() - t < 10) {}     // wait for chip ready
}
void ccDeselect() { digitalWrite(PIN_CSN, HIGH); }

void ccWrite(uint8_t addr, uint8_t val) {
  SPI.beginTransaction(ccSpi); ccSelect();
  SPI.transfer(addr); SPI.transfer(val);
  ccDeselect(); SPI.endTransaction();
}

uint8_t ccReadStatus(uint8_t addr) {                    // status registers 0x30-0x3D
  SPI.beginTransaction(ccSpi); ccSelect();
  SPI.transfer(addr | 0xC0);
  uint8_t v = SPI.transfer(0);
  ccDeselect(); SPI.endTransaction();
  return v;
}

void ccStrobe(uint8_t cmd) {
  SPI.beginTransaction(ccSpi); ccSelect();
  SPI.transfer(cmd);
  ccDeselect(); SPI.endTransaction();
}

void ccReset() {
  digitalWrite(PIN_CSN, HIGH); delayMicroseconds(10);
  digitalWrite(PIN_CSN, LOW);  delayMicroseconds(10);
  digitalWrite(PIN_CSN, HIGH); delayMicroseconds(50);
  ccStrobe(0x30);                                       // SRES
  delay(5);
}

void ccSetup(uint32_t freqHz) {
  ccWrite(0x02, 0x2E);   // IOCFG0: high-Z; in async TX, GDO0 is the data INPUT
  ccWrite(0x00, 0x2E);   // IOCFG2: high-Z (GDO2 not used)
  ccWrite(0x08, 0x32);   // PKTCTRL0: asynchronous serial mode, no CRC
  ccWrite(0x0B, 0x06);   // FSCTRL1

  uint32_t f = ((uint64_t)freqHz * 65536ULL + XTAL_HZ / 2) / XTAL_HZ;  // f * 2^16 / 26 MHz
  ccWrite(0x0D, (f >> 16) & 0xFF);
  ccWrite(0x0E, (f >> 8) & 0xFF);
  ccWrite(0x0F, f & 0xFF);

  ccWrite(0x10, 0xF7);   // MDMCFG4
  ccWrite(0x11, 0x93);   // MDMCFG3
  ccWrite(0x12, 0x30);   // MDMCFG2: ASK/OOK, no sync word
  ccWrite(0x18, 0x18);   // MCSM0: calibrate when going IDLE -> TX
  ccWrite(0x22, 0x11);   // FREND0: OOK uses PATABLE[0] (off) and PATABLE[1] (on)
  ccWrite(0x23, 0xE9);   // FSCAL3..0 (TI SmartRF values)
  ccWrite(0x24, 0x2A);
  ccWrite(0x25, 0x00);
  ccWrite(0x26, 0x1F);
  ccWrite(0x2C, 0x81);   // TEST2..0
  ccWrite(0x2D, 0x35);
  ccWrite(0x2E, 0x09);

  // PATABLE: entry 0 = key up (off), entry 1 = key down (PA_LEVEL)
  SPI.beginTransaction(ccSpi); ccSelect();
  SPI.transfer(0x7E);                                   // PATABLE burst write
  SPI.transfer(0x00);
  SPI.transfer(PA_LEVEL);
  ccDeselect(); SPI.endTransaction();

  ccStrobe(0x36);        // SIDLE
  ccStrobe(0x35);        // STX: transmitter on; GDO0 now keys the carrier
}

// ---------------- Keying ----------------
void keyDown(uint16_t ms) {
  digitalWrite(PIN_GDO0, HIGH);                         // carrier on
  digitalWrite(KEY_LED, HIGH);
  if (SIDETONE_HZ) tone(PIN_BUZZ, SIDETONE_HZ);
  delay(ms);
  noTone(PIN_BUZZ);
  digitalWrite(KEY_LED, LOW);
  digitalWrite(PIN_GDO0, LOW);                          // carrier off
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
  pinMode(PIN_GDO0, OUTPUT);
  digitalWrite(PIN_GDO0, LOW);
  pinMode(KEY_LED, OUTPUT);
  pinMode(PIN_CSN, OUTPUT);
  digitalWrite(PIN_CSN, HIGH);
  Serial.begin(9600);
  SPI.begin();
  dotMs = 1200 / WPM;

  ccReset();
  uint8_t partnum = ccReadStatus(0x30);
  uint8_t version = ccReadStatus(0x31);
  if (partnum != 0x00 || version == 0x00 || version == 0xFF) {
    Serial.print(F("CC1101 not found (VERSION=0x"));
    Serial.print(version, HEX);
    Serial.println(F("). Check 3.3V, GND, dividers, SPI wires."));
    while (true) { digitalWrite(KEY_LED, !digitalRead(KEY_LED)); delay(100); }
  }

  uint32_t f = FREQ_HZ + FREQ_TRIM_HZ;
  ccSetup(f);

  Serial.print(F("SputnikCC1101 on "));
  Serial.print(f / 1000000.0, 4);
  Serial.print(F(" MHz CW, PA 0x"));
  Serial.print(PA_LEVEL, HEX);
  Serial.print(F(", "));
  Serial.print(WPM);
  Serial.println(F(" WPM"));
  Serial.println(MESSAGE);
}

void loop() {
  for (const char* p = MESSAGE; *p; p++) sendChar(*p);
  delay(REPEAT_GAP_MS);
}
