# SputnikCW: Morse code transmitter wiring guide

Arduino Uno + Si5351 sends International Morse code. A 5-pole low-pass filter turns the Si5351's square wave into a clean sine wave. Three bands:

| Band | Jumper | Mode | Listen on |
|---|---|---|---|
| 1000 kHz AM | none | MCW (carrier chopped at 700 Hz) | Any AM radio (FCC Part 15) |
| 40 m, 7.030 MHz | D7 → GND | CW | Ham receiver, CW/SSB mode (licence needed) |
| 20 m, 14.060 MHz | D8 → GND | CW | Ham receiver, CW/SSB mode (licence needed) |

Why MCW on the AM band: a plain AM radio has no BFO, so pure CW sounds like silence or a faint thump. Chopping the carrier at 700 Hz makes each dot and dash a tone.

FRS isn't an option: Part 95 allows only certified FRS radios, and 462 MHz is beyond the Si5351's range anyway.

![Schematic](SputnikCW_schematic.png)

## Parts

### From your Elegoo kit
- Arduino Uno, breadboard, jumper wires
- Passive buzzer (sidetone)
- 100 Ω resistors × 6 (pad and dummy load), 220 Ω × 1

### To buy
| Part | Qty | Notes |
|---|---|---|
| Si5351A breakout | 1 | Adafruit 2045 or a generic one, about $8–15 |
| T37-2 toroid cores (red) | 4 | For the 40 m and 20 m coils |
| 26 AWG enamelled (magnet) wire | 1 small spool | For winding the coils |
| 6.8 µH molded axial inductor | 2 | For the AM-band filter |
| NP0/C0G ceramic capacitors | see the table | Must be NP0/C0G, not the kit's general ceramic discs |
| BNC jack + 50 Ω dummy load | optional | For the ham bands; you can also use two 100 Ω resistors in parallel |

Optional shortcut for the ham bands: ready-made 40 m and 20 m low-pass filter kits (QRP Labs sells them) do the same job as the filters below.

### Filter values (C1 = C3, L1 = L2)

| Band | C1, C3 | C2 | L1, L2 | How to make L1, L2 |
|---|---|---|---|---|
| AM 1000 kHz | 2200 pF | 3900 pF | 6.8 µH | Molded inductor (or 41 turns on T37-2) |
| 40 m | 470 pF | 820 pF | 1.44 µH | 19 turns on T37-2 |
| 20 m | 220 pF | 390 pF | 0.73 µH | 14 turns on T37-2 |

Winding: each pass through the centre hole counts as one turn. Spread the turns evenly around about 80% of the ring. Scrape or burn off the enamel at the ends before soldering or pushing into the breadboard.

## Steps

Unplug USB while wiring.

### 1. Uno to Si5351
1. Uno **5V** → +5V rail; Uno **GND** → GND rail.
2. Si5351 **VIN** → +5V rail; **GND** → GND rail.
3. Si5351 **SDA** → Uno **A4**; **SCL** → Uno **A5**.

### 2. Sidetone and band jumpers
4. Passive buzzer: one leg to Uno **D6**, the other to GND.
5. For 40 m, jumper **D7** to GND. For 20 m, jumper **D8** to GND. For the AM band, leave both open.

### 3. Low-pass filter (for the band you chose)
Use three breadboard rows: **A** (filter input), **B** (middle), **C** (output).
6. Si5351 **CLK0** → row **A**.
7. **C1** from row A to GND.
8. **L1** from row A to row B.
9. **C2** from row B to GND.
10. **L2** from row B to row C.
11. **C3** from row C to GND.

Keep all leads short. Each capacitor's ground leg goes straight into the GND rail.

### 4. 20 dB pad (optional, for microwatts)
12. **R1:** two 100 Ω resistors from row C to GND (side by side = 50 Ω).
13. **R2:** 220 Ω from row C to row **D**.
14. **R3:** two 100 Ω resistors from row D to GND.
15. Take the output from row D. Without the pad, take it from row C.

### 5. Output
- **AM band:** wire antenna of 3 m or less (including any ground lead) on the output row.
- **Ham bands:** 50 Ω dummy load (two 100 Ω resistors in parallel to GND) for first tests, then a resonant antenna through the BNC jack.

### 6. Set your callsign and upload
16. Open `SputnikCW.ino` and change `#define CALLSIGN "N0CALL"` to your callsign. The message sends it twice each pass, which covers station ID.
17. Select **Arduino Uno** and the port, then click **Upload**. No extra libraries are needed.
18. Open Serial Monitor at 9600 baud. It shows the frequency, mode and message. The buzzer and L LED follow the Morse.

## Settings in the sketch

| Setting | Default | What it does |
|---|---|---|
| `MESSAGE` | `VVV VVV DE <call> <call> SPUTNIK K` | Text sent (A–Z, 0–9, / ? . , =) |
| `WPM` | 12 | Morse speed |
| `MAX_DRIVE` | 3 (8 mA) | 0 = 2 mA, about 2 mW; 3 = 8 mA, about 10 mW |
| `B40_FREQ_HZ`, `B20_FREQ_HZ` | 7.030, 14.060 MHz | QRP CW calling frequencies |
| `SIDETONE_HZ` | 700 | Buzzer pitch, 0 = off |

## Power levels

| Drive | Without pad | With 20 dB pad |
|---|---|---|
| 8 mA | about 10 mW | about 100 µW |
| 2 mA | about 2 mW | about 20 µW |

These are approximate, into 50 Ω.

## Testing

- **AM band:** put an AM radio 1 m away, tune to 1000 kHz, and listen for 700 Hz Morse.
- **40/20 m:** start with the dummy load and the pad. Set your receiver to CW or USB a little below 7.030 or 14.060 MHz until you hear a clean tone. The Si5351 crystal may be off by a few hundred hertz; adjust `B40_FREQ_HZ` if needed.
- Before you connect an antenna, check the 2nd and 3rd harmonics (14/21 MHz for 40 m) on your receiver. They should be very weak or inaudible.

## Printing this guide

Open `WIRING.pdf` and press **Ctrl+P**, or open `WIRING.html` in a browser.
