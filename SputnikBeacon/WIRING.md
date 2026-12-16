# Sputnik Beacon: breadboard wiring guide

Arduino Uno + Si5351 breakout. An AM radio tuned to **1000 kHz** hears a 1 kHz "beep-beep" (0.3 s on, 0.3 s off).
![Schematic](SputnikBeacon_schematic.png)

## Parts

| Ref | Part | Notes |
|---|---|---|
| U1 | Si5351A breakout (Adafruit 2045 or clone) | Has its own 3.3 V regulator, so VIN can take 5 V |
| Q1 | 2N2222 (or PN2222) NPN transistor | Optional driver |
| R1 | 470 Ω | Base resistor |
| R2 | 270 Ω | Collector load; sets the power limit |
| R3 | 100 Ω | Only if you skip the driver |
| C1 | 100 nF ceramic (marked 104) | DC block |
| C2, C3 | 2.2 nF ceramic (marked 222) | Low-pass filter |
| L1 | 10 µH axial inductor | Low-pass filter |
| ANT | Insulated wire, 1–3 m | Part 15: antenna + ground lead 3 m max |
| J1 | Jumper wire | Optional, selects 20 MHz |

## Before you start

- Unplug the Uno's USB while wiring.
- Use the breadboard's top rail as **+5V** and the bottom rail as **GND**.
- Check the pin labels printed on *your* breakout. Clones order pins differently; go by the label, not the position.

## Step 1: Power and ground

1. Uno **5V** → breadboard **+5V rail** (red wire).
2. Uno **GND** → breadboard **GND rail** (black wire).

## Step 2: Si5351 breakout

3. Push the breakout into the breadboard so its pins straddle different rows.
4. Breakout **VIN** → +5V rail.
5. Breakout **GND** → GND rail.
6. Breakout **SDA** → Uno **A4** (blue wire).
7. Breakout **SCL** → Uno **A5** (yellow wire).

**Test now:** upload the sketch (Step 6), then open Serial Monitor at 9600 baud. You should see `Sputnik beacon on 1000.000 kHz`. A fast-blinking LED on the Uno means the Uno can't find the Si5351: recheck steps 4 to 7.

You can already hear it: put a short wire (about 30 cm) on **CLK0** and hold an AM radio tuned to 1000 kHz right next to it.

## Step 3: Driver stage (Q1)

Hold the 2N2222 flat side toward you, legs down. Left to right the legs are **E, B, C** (emitter, base, collector). Check your part's datasheet; PN2222 and 2N2222A in TO-92 may differ.

8. Put Q1 in three free rows.
9. **R1 (470 Ω)** from breakout **CLK0** to Q1 **base** row.
10. Q1 **emitter** → GND rail.
11. **R2 (270 Ω)** from Q1 **collector** row to the +5V rail.

Power check: when Q1 is on, it draws 5 V / 270 Ω ≈ 18.5 mA, which is 93 mW. That's under the 100 mW Part 15 limit. Don't use a smaller R2.

## Step 4: Low-pass filter

12. **C1 (100 nF)** from the Q1 collector row to a new row; call it **row A**.
13. **C2 (2.2 nF)** from row A to the GND rail.
14. **L1 (10 µH)** from row A to a new row; call it **row B**.
15. **C3 (2.2 nF)** from row B to the GND rail.

Keep these leads short. Long leads make extra unwanted coupling.

## Step 5: Antenna

16. Connect the antenna wire to **row B**. Run it straight out, up to 3 m long (counting any ground lead).
17. Place the AM radio a few metres away and tune to **1000 kHz**.

**No driver version:** skip steps 8 to 11. Put **R3 (100 Ω)** from CLK0 to C1 instead. This is about 5 mW, which is fine across a room.

## Step 6: Upload

18. Plug in USB. In the Arduino IDE open `SputnikBeacon.ino`, select **Arduino Uno** and its port, then click Upload. No extra libraries are needed.
19. The Uno's onboard LED flashes with each beep.

## Optional: 20.005 MHz "real Sputnik" mode

- Fit **J1**: a jumper from Uno **D7** to GND, then press the Uno's reset button.
- Skip Q1 and use the R3 (100 Ω) feed. The 2N2222 is too slow to switch cleanly at 20 MHz.
- Change the filter to **C2 = C3 = 150 pF** and **L1 = 0.82 µH**.
- Listen on a shortwave receiver in AM mode at 20.005 MHz.
- This frequency isn't covered by the Part 15 AM-band rule. Keep the antenna very short (or use a 50 Ω resistor as a dummy load) and stay at very low power.

## Troubleshooting

| Symptom | Fix |
|---|---|
| LED blinks fast, nothing on the radio | Si5351 not found: check SDA → A4, SCL → A5, VIN, GND |
| Beeps are weak | Move the radio closer, lengthen the antenna (3 m max), or turn the radio's antenna so it's broadside to the wire |
| Hear the beep at 3000 kHz too | Check that C2, C3 and L1 are fitted with short leads |
| Another station is on 1000 kHz | Change `AM_FREQ_HZ` in the sketch (e.g. `1610000UL` for 1610 kHz) |

## Printing this guide

Open `WIRING.html` (in the same folder) in your web browser and press **Ctrl+P**, or print `WIRING.pdf`.
