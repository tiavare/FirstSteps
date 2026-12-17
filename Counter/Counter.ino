/*
  Counter - count 0 to 9 on a 5161AS 7-segment display, over and over

  Builds on Blink. Instead of blinking an LED, each step shows the next
  digit: 0, 1, 2 ... 9, then back to 0, forever.

  Each digit is ON for part of the period and OFF (blank) for the rest.
  Set ON_PERCENT below to change that duty cycle (90 = on 90%, off 10%).

  The 5161AS is "common cathode": its GND pins (3 and 8) go to Arduino GND,
  and a segment lights when its Arduino pin is HIGH.

  WIRING (change the pin numbers below if you wired it differently)
  Each segment goes through its own 220 ohm resistor.

    Segment   Display pin   Arduino pin
    -------   -----------   -----------
       A           7            D2
       B           6            D3
       C           4            D4
       D           2            D5
       E           1            D6
       F           9            D7
       G          10            D8
       DP          5            D9   (decimal point, not used, kept off)
      GND        3 and 8        GND

  Segment layout:
         A
        ---
     F |   | B
        -G-
     E |   | C
        ---   . DP
         D
*/

// ---- Settings you can change -----------------------------------------
const unsigned long PERIOD_MS  = 1000;  // time for one digit, in milliseconds
const int           ON_PERCENT = 90;    // how much of that time the digit is lit (0-100)
// ----------------------------------------------------------------------

// Arduino pins for segments A, B, C, D, E, F, G (in that order)
const int SEGMENT_PINS[7] = {2, 3, 4, 5, 6, 7, 8};
const int DP_PIN = 9;

// Which segments light up for each digit. 1 = on, 0 = off.
//                          A  B  C  D  E  F  G
const byte DIGITS[10][7] = {
                          { 1, 1, 1, 1, 1, 1, 0 },  // 0
                          { 0, 1, 1, 0, 0, 0, 0 },  // 1
                          { 1, 1, 0, 1, 1, 0, 1 },  // 2
                          { 1, 1, 1, 1, 0, 0, 1 },  // 3
                          { 0, 1, 1, 0, 0, 1, 1 },  // 4
                          { 1, 0, 1, 1, 0, 1, 1 },  // 5
                          { 1, 0, 1, 1, 1, 1, 1 },  // 6
                          { 1, 1, 1, 0, 0, 0, 0 },  // 7
                          { 1, 1, 1, 1, 1, 1, 1 },  // 8
                          { 1, 1, 1, 1, 0, 1, 1 },  // 9
};

int digit = 0;  // the digit to show next

// Light the segments for one digit (0-9).
void showDigit(int n) {
  for (int i = 0; i < 7; i++) {
    digitalWrite(SEGMENT_PINS[i], DIGITS[n][i] ? HIGH : LOW);
  }
}

// Turn every segment off.
void blank() {
  for (int i = 0; i < 7; i++) {
    digitalWrite(SEGMENT_PINS[i], LOW);
  }
}

void setup() {
  for (int i = 0; i < 7; i++) {
    pinMode(SEGMENT_PINS[i], OUTPUT);
  }
  pinMode(DP_PIN, OUTPUT);
  digitalWrite(DP_PIN, LOW);  // keep the decimal point off
  blank();
}

void loop() {
  unsigned long onTime  = PERIOD_MS * ON_PERCENT / 100;
  unsigned long offTime = PERIOD_MS - onTime;

  showDigit(digit);
  delay(onTime);    // digit lit

  blank();
  delay(offTime);   // display dark

  digit = digit + 1;      // next digit
  if (digit > 9) {
    digit = 0;            // after 9, start again at 0
  }
}
