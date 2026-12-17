# Sputnik Beacon, pin 9 version: wiring guide

Uses only the Arduino Uno and parts from the Elegoo UNO R3 Super Starter Kit. An AM radio tuned near **1000 kHz** hears a 1 kHz "beep-beep" (0.3 s on, 0.3 s off).

![Schematic](SputnikBeaconPin9_schematic.png)

## Parts (all from the kit)

| Ref | Part | How to spot it |
|---|---|---|
| R1 | 1 kΩ resistor | Bands brown-black-black-brown-brown |
| C2 | 5 × 22 pF ceramic capacitors | Small discs marked **22** |
| C1 | 1 × 100 nF ceramic capacitor | Small disc marked **104** |
| ANT | About 2 m of wire | Chain several male-to-male jumper wires, or any insulated wire |
| | Breadboard, jumper wires | |

No inductor is needed. If your kit has no 22 pF capacitors, leave C2 out: it still works, with a bit more harmonic hiss higher up the dial.

## Steps

Unplug USB while wiring. Breadboard rows are the numbered lines of 5 connected holes.

1. Uno **GND** → breadboard **GND rail** (the blue "−" rail), black jumper.
2. Uno **pin 9** → a free row, call it **row 10**.
3. **R1 (1 kΩ)** from **row 10** to **row 15**.
4. A short jumper from **row 15** to **row 16**, so the two rows act as one.
5. **C1 (104)** from **row 15** to **row 20**.
6. **C2:** the five 22 pF capacitors each go from that joined row to the **GND rail**: two from row 15, three from row 16.
7. Antenna wire into **row 20**. Run it out straight, about 2 m. Antenna plus any ground lead must total **3 m or less** (Part 15).
8. Optional: a short wire (under 1 m) from the GND rail laid on the floor as a ground lead. It can help a little.

## Upload and listen

9. Plug in USB. In the Arduino IDE open `SputnikBeaconPin9.ino`, select **Arduino Uno** and its port, click **Upload**. No extra libraries are needed.
10. The Uno's onboard **L** LED flashes with each beep.
11. Put an AM radio about 0.5 m from the antenna wire. Tune slowly between **990 and 1010 kHz**: the Uno's clock can be a little off, so the signal may not sit exactly on 1000.
12. Once you hear it, move the radio farther away to find the range. Expect a few metres.

## Changing the frequency

If a station is already on 1000 kHz, change `DIVIDER` near the top of the sketch:

| DIVIDER | Frequency |
|---|---|
| 9 | 800 kHz |
| 8 | 889 kHz |
| **7** | **1000 kHz** (default) |
| 6 | 1143 kHz |
| 5 | 1333 kHz |

## Staying legal

R1 limits the pin to 5 V ÷ 1 kΩ = 5 mA, about 25 mW at most. That's well under the 100 mW FCC Part 15 limit. Don't make R1 smaller than 330 Ω, and keep the antenna plus ground lead at 3 m or less.

## Troubleshooting

| Symptom | Fix |
|---|---|
| Nothing on the radio | Check the LED flashes. Bring the radio right up to the wire and tune slowly. Try at night away from LED lights and chargers, which make AM noise |
| Signal heard in two or three places on the dial | Normal for a square wave. C2 reduces it; check all five 22 pF capacitors are in |
| Need more range | Lengthen the antenna toward the 3 m limit, or use a radio with a better antenna. For real range, build the Si5351 version later |

## Printing this guide

Open `WIRING.html` (in the same folder) in your web browser and press **Ctrl+P**, or print `WIRING.pdf`. Both include the schematic.
