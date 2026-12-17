# IR Remote Fan (Elegoo Uno R3)

Press **1** on the kit's IR remote to start the fan. Press **2** to stop it.

## Wiring

![Wiring diagram](wiring.png)

### IR receiver module

| Module pin | Uno pin |
|---|---|
| G (or -) | GND |
| R (or +, VCC) | 5V |
| Y (or S, OUT) | 11 |

### L293D motor driver

Put the chip across the breadboard's center gap, notch facing left.
Pin 1 is left of the notch on the bottom row; numbering goes counter-clockwise.

| L293D pin | Name | Connect to |
|---|---|---|
| 1 | Enable 1,2 | Uno 5 |
| 2 | Input 1 | Uno 3 |
| 3 | Output 1 | Motor wire A |
| 4, 5 | GND | GND |
| 6 | Output 2 | Motor wire B |
| 7 | Input 2 | Uno 4 |
| 8 | VCC2 (motor power) | Power supply module 5V |
| 16 | VCC1 (logic power) | Uno 5V |
| 9–15 | (second channel) | not used |

### Power

Power the motor from the kit's power supply module (set its jumper to 5V),
not from the Uno's 5V pin. The motor's start-up current can reset the Uno or
disturb the IR receiver.

**Connect the power supply module's GND to the Uno's GND.** Without a shared
ground the L293D will not respond.

**Expect the fan to run a bit slower than on a direct 5V connection.** The
L293D loses about 1.5–2.5 V across its outputs, so from a 5V supply the motor
gets roughly 3 V. That is within the motor's 3–6 V rating, so it runs, just
slower. This is normal and not a wiring fault.

## Setup

1. Install the **IRremote** library (version 4.x): Arduino IDE > Tools > Manage Libraries > search "IRremote".
2. Upload `ir_fan.ino`.
3. Open Serial Monitor at 9600 baud.
4. Pull the plastic battery tab out of the remote. Point it at the receiver and press 1, then 2.

## Using other buttons

Serial Monitor prints the code of every button you press, for example
`Button code: 0xC`. Put the code you want into `START_BUTTON` or
`STOP_BUTTON` at the top of the sketch.

Elegoo remote codes for reference:

| Button | Code | Button | Code |
|---|---|---|---|
| 0 | 0x16 | POWER | 0x45 |
| 1 | 0x0C | FUNC/STOP | 0x47 |
| 2 | 0x18 | VOL+ | 0x46 |
| 3 | 0x5E | VOL- | 0x15 |

## Settings (top of the sketch)

| Setting | Default | Meaning |
|---|---|---|
| `FAN_SPEED` | 255 | 0–255. Lower is slower; below about 120 the motor may stall. |
| `START_BUTTON` | 0x0C | Button "1" |
| `STOP_BUTTON` | 0x18 | Button "2" |

To reverse the blade direction, swap the two motor wires (or swap HIGH/LOW in `setFan`).

## Troubleshooting

| Problem | Check |
|---|---|
| Nothing in Serial Monitor | Receiver wiring; remote battery tab removed; the Uno's "L" LED should flicker when you press a button. |
| Codes print but fan doesn't run | Shared GND between power module and Uno; L293D pin 8 has 5V; power module switched on. |
| Fan runs but seems weak | Normal: the L293D drops about 2 V, so the motor gets about 3 V. Check `FAN_SPEED` is 255. |
| Uno resets when fan starts | Motor is powered from the Uno 5V. Move L293D pin 8 to the power supply module. |

## Alternative: PN2222 transistor instead of the L293D

For on/off (and speed) control without reverse, one transistor and one diode
can replace the L293D. This is a reference for that technique; the sketch
above is written for the L293D.

![PN2222 wiring diagram](wiring_pn2222.png)

| Part | Connection |
|---|---|
| 1 kΩ resistor (brown-black-red) | Uno D5 → PN2222 base (B) |
| PN2222 emitter (E) | GND |
| PN2222 collector (C) | Motor − wire |
| Motor + wire | Power supply module 5V |
| 1N4007 diode | Across the motor: stripe end to motor + (5V), other end to motor − (collector) |
| Power supply module GND | Uno GND |

PN2222 pins, flat side facing you, legs down: **E B C** (left to right).

Code change: only one pin is needed. Replace `setFan` with:

```cpp
const int FAN_PIN = 5;   // to the 1 kΩ resistor; pinMode(FAN_PIN, OUTPUT) in setup()

void setFan(bool on) {
  fanOn = on;
  analogWrite(FAN_PIN, on ? FAN_SPEED : 0);
  Serial.println(on ? F("Fan ON") : F("Fan OFF"));
}
```
