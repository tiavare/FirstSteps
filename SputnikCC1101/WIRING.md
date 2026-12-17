# SputnikCC1101: 70 cm Morse code beacon wiring guide

Arduino Uno + CC1101 module (433 MHz version) sends Morse code as true CW on **432.100 MHz**, in the 70 cm CW / weak-signal segment. The CC1101 makes a clean sine-wave carrier, so you need no filter and no Si5351. A ham licence is required.

![Schematic](SputnikCC1101_schematic.png)

## Parts

### From your Elegoo kit
- Arduino Uno, breadboard, jumper wires
- 4 × 1 kΩ and 4 × 2 kΩ resistors (voltage dividers)
- 10 µF electrolytic capacitor
- 1 LED + 330 Ω resistor (key indicator)
- Passive buzzer (sidetone)

### To buy
| Part | Notes |
|---|---|
| CC1101 module, **433 MHz version**, SMA jack | Each module's matching network is tuned for one band. The 868/915 versions won't work well on 70 cm |
| 433 MHz SMA antenna | Usually included with the module |
| 50 Ω SMA dummy load (optional) | For first tests on the bench |
| Receiver: 70 cm rig with CW/USB, or an RTL-SDR dongle (about $30) | An AM broadcast radio can't hear it |

## ⚠ 3.3 V only

The CC1101 is a 3.3 V chip and isn't 5 V tolerant.
- Power it from the Uno's **3.3V** pin, **never 5V**.
- Every signal going **from the Uno to the CC1101** goes through a divider: **1 kΩ** in series, then **2 kΩ** to GND. 5 V × 2k/(1k+2k) = 3.3 V.
- **MISO** (CC1101 to Uno) connects directly. The Uno reads 3.3 V as HIGH.

## Module pins

Most CC1101 boards have a 2 × 4 header labelled **VCC, GND, MOSI, SCK (SCLK), MISO, GDO2, GDO0, CSN**. The pin order varies between sellers, so go by the printed labels.

## Steps

Unplug USB while wiring.

### 1. Power
1. Uno **3.3V** → a breadboard rail; label it "3.3V" with tape.
2. Uno **GND** → the GND rail.
3. **10 µF** capacitor across 3.3V and GND, with the long leg (+) to 3.3V.
4. CC1101 **VCC** → 3.3V rail; **GND** → GND rail.

### 2. Four dividers
Build each divider the same way. The Uno pin goes to one end of a 1 kΩ resistor. The other end of the 1 kΩ is the **3.3 V point**. A 2 kΩ goes from that point to GND, and a wire goes from that point to the CC1101.

| Uno pin | Through divider to CC1101 pin |
|---|---|
| 5. **D10** | **CSN** |
| 6. **D13** | **SCK** |
| 7. **D11** | **MOSI** |
| 8. **D2** | **GDO0** (the key line) |

### 3. Direct wire
9. CC1101 **MISO** → Uno **D12**, no resistors.
10. Leave **GDO2** unconnected.

### 4. Sidetone and key LED
11. Passive buzzer: one leg to **D6**, the other to GND.
12. **D7** → 330 Ω → LED long leg; LED short leg → GND.

### 5. Antenna
13. Screw the 433 MHz antenna (or a 50 Ω dummy load) onto the SMA jack. **Never transmit with nothing connected.**

### 6. Callsign and upload
14. In `SputnikCC1101.ino`, change `#define CALLSIGN "N0CALL"` to your callsign. The message sends it twice each pass, which covers station ID.
15. Select **Arduino Uno** and the port, then click **Upload**. No extra libraries are needed; SPI comes with the IDE.
16. Open Serial Monitor at 9600 baud. You should see `SputnikCC1101 on 432.1000 MHz CW ...` and the message. The buzzer and LED follow the Morse.

If Serial Monitor says **CC1101 not found** and the LED blinks fast, check 3.3V and GND, the four dividers, and the SCK/MOSI/MISO/CSN wires.

## Listening

- **RTL-SDR:** use SDR++ or SDR#. Mode **CW** (or USB), bandwidth about 500 Hz, and search **432.090 to 432.110 MHz**. The module's crystal can be off by up to about 10 kHz at 432 MHz.
- Once you find the signal, note how far it is off and set `FREQ_TRIM_HZ` in the sketch. For example, if it's heard at 432.1042 MHz, set `-4200`.
- **70 cm rig:** CW or USB mode, same search range.

## Settings in the sketch

| Setting | Default | What it does |
|---|---|---|
| `MESSAGE` | `VVV VVV DE <call> <call> SPUTNIK K` | Text sent (A–Z, 0–9, / ? . , =) |
| `WPM` | 12 | Morse speed |
| `FREQ_HZ` | 432 100 000 | Transmit frequency (70 cm: 420–450 MHz) |
| `FREQ_TRIM_HZ` | 0 | Corrects the crystal error |
| `PA_LEVEL` | `0x0E` (−20 dBm, 10 µW) | `0x12` 1 µW · `0x34` 100 µW · `0x60` 1 mW · `0x84` 3 mW · `0xC0` 10 mW |
| `SIDETONE_HZ` | 700 | Buzzer pitch, 0 = off |

Start at 10 µW with the receiver in the same room, then raise the power as needed.

## Printing this guide

Open `WIRING.pdf` and press **Ctrl+P**, or open `WIRING.html` in a browser.
