# Fruit Firmness Penetrometer

Non-destructive fruit ripeness estimation with a micro load cell, an actuator and force-displacement analysis on an ESP32. Built and tested as a simulation in [Wokwi](https://wokwi.com).

## Description

Firmness is normally measured by pushing a probe into the fruit, which destroys it. This project presses the fruit lightly (2 mm) and measures how it resists and how fast it recovers.

**Research question:** does the deformation recovery rate under small loads correlate with the destructive firmness of the fruit?

## How it works

1. **Loading:** the actuator moves 0-2 mm in 0.05 mm steps; the force is recorded at each step.
2. **Recovery:** the actuator releases; the force decay is recorded for 1 s.
3. **Features:**
   - *Stiffness* (N/mm): slope of the force-displacement line (least squares).
   - *Recovery rate* (1/s): from `ln F = ln F0 - t/tau`, rate = 1/tau.
4. **Correlation:** Pearson r between each feature and the reference firmness.

## Hardware

| Part | Role |
|---|---|
| ESP32 | control and analysis |
| HX711 + load cell | force measurement |
| Servo (real device: micro linear actuator) | presses the fruit |
| Potentiometer | simulation only: sets virtual fruit firmness (10-60 N) |
| Push button | starts a measurement |

![Wiring diagram](docs/images/wiring_diagram.png)

| Component | Connection |
|---|---|
| HX711 | VCC 3V3, GND, DT GPIO4, SCK GPIO5 |
| Servo | V+ 5V, GND, PWM GPIO18 |
| Potentiometer | VCC 3V3, GND, SIG GPIO34 |
| Button | GPIO15 and GND |

## Setup and usage (Wokwi)

1. Create a new **ESP32** project at wokwi.com.
2. Copy `wokwi/diagram.json`, `wokwi/libraries.txt` and `wokwi/sketch.ino` into the project (or paste the parts manually using the table above).
3. Press **Start** and open the Serial Monitor.
4. Turn the potentiometer to choose the firmness of the virtual fruit, then press the button.
5. Repeat for at least 3 different firmness values. After the 3rd measurement the program prints the correlations.

Example output (illustrative):

```
firmness: 35 N
#1 ref=18 N  stiffness=1.80 N/mm  recovery=1.55 1/s
#2 ref=35 N  stiffness=3.50 N/mm  recovery=2.85 1/s
#3 ref=52 N  stiffness=5.20 N/mm  recovery=4.40 1/s
r(stiffness, ref) = 0.999
r(recovery, ref) = 0.998
```

## Replicating on real hardware

1. Set `USE_SIM` to `0` in `src/sketch.ino`.
2. Calibrate: record the zero reading as `HX_OFFSET`, then use a known weight to find `HX_SCALE`.
3. Replace the servo with a micro linear actuator and limit the force to a few newtons.
4. Measure fruits with a standard destructive penetrometer and with this device; compute r.

## Results and limitations

In the simulation r is close to 1 because the relationship is built into the virtual fruit model (`k = ref/10`, `tau = 0.8 - 0.01*ref`). This validates the measurement and analysis pipeline but does **not** prove the method on real fruit. That requires the real-device test above.

## Repository structure

```
src/        Arduino/ESP32 source code
wokwi/      files to reproduce the simulation (diagram, sketch, libraries)
docs/       explanation PDF and images (wiring diagram, screenshots)
cad/        3D models (planned for the real device)
```

## License

MIT
