# Model Railroad Crossing Gate (Elegoo Uno R3)

Ultrasonic sensor detects the train, a servo lowers the gate, red LEDs flash,
and the gate rises a few seconds after the train has passed the sensor.

## Wiring

![Wiring diagram](wiring.png)

| Part | Part pin | Uno pin |
|---|---|---|
| HC-SR04 | VCC / GND | 5V / GND |
| HC-SR04 | Trig | 7 |
| HC-SR04 | Echo | 6 |
| SG90 servo | Orange (signal) | 9 |
| SG90 servo | Red (+) / Brown (-) | 5V / GND |
| Red LED A | anode (long leg) via 220 Ω | 4 |
| Red LED B | anode (long leg) via 220 Ω | 5 |
| Active buzzer (optional) | + / - | 3 / GND |

All grounds must be connected together. If the board resets when the servo
moves, power the servo from the kit's power-supply module (5V) instead of the
Uno's 5V pin, keeping the grounds connected.

## Setup

1. Mount the HC-SR04 beside the track, pointing across it, some distance before the crossing.
2. Upload `railroad_crossing.ino` with the Arduino IDE (the `Servo` library is built in).
3. After power-on the servo moves to the UP angle. Then attach the gate arm to the horn in the raised position.
4. Open Serial Monitor at 9600 baud to see detections.

## Tuning (top of the sketch)

| Setting | Default | Meaning |
|---|---|---|
| `DETECT_DISTANCE_CM` | 10 | Train must be closer than this to count. Set just beyond the far rail. |
| `CLEAR_DELAY_MS` | 3000 | How long the sensor must be clear before the gate rises. Also bridges gaps between cars. |
| `GATE_UP_ANGLE` | 90 | Servo angle with the gate raised. |
| `GATE_DOWN_ANGLE` | 0 | Servo angle with the gate lowered. Swap with UP values to reverse direction. |
| `SWEEP_MS_PER_DEG` | 15 | Gate speed. 15 ms × 90° ≈ 1.4 s. Larger = slower. |
| `USE_BUZZER` | true | Bell while the gate lowers. |
