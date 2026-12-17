# Model Railroad Crossing Gate (Elegoo Uno R3)

Ultrasonic sensor detects the train, a stepper lowers the gate, red LEDs flash,
and the gate rises a few seconds after the train has passed the sensor.

## Wiring

| Part | Part pin | Uno pin |
|---|---|---|
| HC-SR04 | VCC / GND | 5V / GND |
| HC-SR04 | Trig | 7 |
| HC-SR04 | Echo | 6 |
| ULN2003 board | IN1, IN2, IN3, IN4 | 8, 9, 10, 11 |
| ULN2003 board | + / - | 5V of the kit's power-supply module (or Uno 5V for testing) / GND |
| 28BYJ-48 | 5-pin plug | ULN2003 socket |
| Red LED A | anode (long leg) via 220 Ω | 4 |
| Red LED B | anode (long leg) via 220 Ω | 5 |
| Active buzzer (optional) | + / - | 3 / GND |

All grounds must be connected together.

## Setup

1. Mount the HC-SR04 beside the track, pointing across it, some distance before the crossing.
2. Attach the gate arm to the stepper shaft. **Put the gate in the UP position before powering on.**
3. Upload `railroad_crossing.ino` with the Arduino IDE (no extra libraries needed).
4. Open Serial Monitor at 9600 baud to see detections.

## Tuning (top of the sketch)

| Setting | Default | Meaning |
|---|---|---|
| `DETECT_DISTANCE_CM` | 10 | Train must be closer than this to count. Set just beyond the far rail. |
| `CLEAR_DELAY_MS` | 3000 | How long the sensor must be clear before the gate rises. Also bridges gaps between cars. |
| `GATE_DOWN_STEPS` | 512 | 90°. Adjust if your gate travels too far or not far enough. |
| `GATE_DIRECTION` | 1 | Change to -1 if the gate turns the wrong way. |
| `STEP_INTERVAL_US` | 3000 | Gate speed. Larger = slower. |
| `USE_BUZZER` | true | Bell while the gate lowers. |
