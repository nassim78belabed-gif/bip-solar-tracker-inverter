# Solar tracker robot arm + 50 Hz inverter (BIP 2026)

School project from the **BIP 2026 "Optimized Renewable Energy Harvesting"** week (Blended Intensive Programme), done at IUT de Vélizy (BUT GEII) with students from **HEH (Belgium)** and **Università degli Studi di Firenze (Italy)**. Group 6, 5 students, 5 days, run with Scrum.

**Project film (2 min 29):** [watch on YouTube](https://youtu.be/KfVoLzdZzy4)

<p align="center">
  <img src="images/tracking_demo.gif" alt="Braccio arm following a light" width="280">
  &nbsp;&nbsp;
  <img src="images/inverter_sine_output.jpg" alt="Sine wave at the inverter output" width="420">
</p>

The project had two parts:

1. **Solar tracker**: a Braccio robot arm carries a small solar panel and turns it toward the light, using 4 light sensors (LDR) and a PID controller on 4 servos. The panel voltage, current and power are measured with an INA219 and shown on an LCD.
2. **Inverter**: an H-bridge inverter board (designed by HEH) driven by an Arduino. First with a 50 Hz square wave, then with a sine PWM (SPWM) to get a 50 Hz sine at 24 VAC.

---

## Hardware

| Part | Used for |
|---|---|
| Arduino Uno + Braccio shield | control of the arm |
| Tinkerkit Braccio arm (6 servos, 4 used) | moves the panel |
| 4 × LDR + 4 × 10 kΩ, 3D printed cross holder | light sensors (top / bottom / left / right) |
| RJ45 cable + 2 small RJ45 boards | brings the 4 LDR signals from the arm head to the Arduino |
| INA219 module (I2C, 0x40) | panel voltage / current |
| LCD 16x2 I2C (PCF8574, 0x27) | live display |
| Small PV panel + 1.2 kΩ load | energy source |
| HEH inverter PCB (H-bridge + transformer) | 24 VAC / 50 Hz output |
| Tektronix TBS1052C + differential probe | measurements |

## Wiring

**LDR tracker (through RJ45)**: each LDR goes from 5 V to an analog input, with 10 kΩ to GND (voltage divider, more light = higher value).
Top → A1, bottom → A0, left → A2, right → A3.

![LDR wiring](images/wiring_ldr_rj45.png)

**Panel measurement**: the INA219 sits between the panel + and the load. INA219 and LCD share the I2C bus (SDA A4, SCL A5). Common ground is required.

![INA219 wiring](images/wiring_ina219.png)

**Inverter**: Arduino D9 goes to the PWM input of the board, Arduino GND to the board signal ground. The board makes the 4 transistor commands itself.

## How the code works

All sketches are in [`code/`](code). Comments are in French.

### Solar tracker – [`suiveur_4servos_LCD`](code/suiveur_4servos_LCD/suiveur_4servos_LCD.ino)

1. **Calibration** at start-up: a white sheet is put on the sensors, the code measures the offset between each pair of LDR and removes it later.
2. **Error**: for each axis, the error is normalised: `1000 * (a - b) / (a + b)`. This way the arm still reacts when the lamp is far away.
3. **PID** on each axis: base (M1) for left/right, wrist (M4) for up/down. The step is limited to 2° per loop so the arm moves smoothly.
4. **Dead zone with hysteresis**: the arm starts moving above an error of 12 and stops below 3, so it doesn't shake when it is centred.
5. **Shoulder and elbow help**: when the wrist goes too far from 90°, the shoulder (M2) and elbow (M3) slowly lean the whole arm in the same direction.
6. **Anti-blocking**: if the base stays stuck against a limit for ~2 s, it goes back to the centre and searches again.
7. The LCD switches every 2 s between: panel U/I/P, the 4 LDR values, the base and wrist angles.

Gains can be changed live from the serial monitor (115200 baud), e.g. `p0.04`, `i0.001`, `d0.03`.

### Inverter – [`spwm_20points_LCD`](code/spwm_20points_LCD/spwm_20points_LCD.ino)

- Timer1 is set to 8-bit fast PWM with a /8 prescaler: 16 MHz / 8 / 256 ≈ **7.8 kHz** carrier on D9.
- A table of **20 values** describes one sine period (128 = middle, 255 = top, 0 = bottom).
- Every 1 ms the next value is written to `OCR1A`, so 20 × 1 ms = 20 ms → **50 Hz**.
- The board and its transformer filter the PWM, and we get a sine at the output.

[`test_carre_50Hz_LCD`](code/test_carre_50Hz_LCD/test_carre_50Hz_LCD.ino) is the first step: a 50 Hz square wave on D9 (10 ms high, 10 ms low) to replace the signal generator and check the wiring.

### Other sketches

| Sketch | What it does |
|---|---|
| [`mesure_PV_US5_LCD`](code/mesure_PV_US5_LCD) | reads U, I and computes P = U × I from the INA219 |
| [`lcd_PV_LDR`](code/lcd_PV_LDR) | shows the panel values and the 4 LDR on the LCD (test of the sensors) |
| [`braccio_serial_LCD`](code/braccio_serial_LCD) | moves any servo from the serial monitor (`1 120` = base to 120°) |
| [`braccio_boutons_LCD`](code/braccio_boutons_LCD) | moves base and wrist with 4 push buttons |

Libraries: `Braccio`, `Servo`, `Adafruit INA219`, `LiquidCrystal I2C`.

## Results

- The arm follows a lamp on 2 axes, using 4 servos ([video](media/videos/01_tracking_demo_phone.mp4)).
- The panel U / I / P are shown live on the LCD.
- Inverter: 24 VAC with the square wave, then a sine at the output with the SPWM code.
- Competition: best PWM of the competition on the inverter, and 4th in energy harvested by the arm, with 162 mJ. The anti-blocking function cost us some energy: the lamp was placed diagonally, so each time it went to the left the base hit its limit and went back to the centre.

| Square wave (first test) | Sine with SPWM |
|---|---|
| ![square](images/inverter_square_output.jpg) | ![sine](images/inverter_sine_output.jpg) |

Problems we had and fixed:
- a bad contact in the RJ45 wiring made 2 LDR read a fixed value → found by printing the 4 values, re-soldered;
- a "short circuit" on the inverter board when the Arduino was connected → it was the ground wiring, not the code;
- the arm shook around the target → dead zone with hysteresis + max step per loop.

## Scrum

- 2 sprints of 1.5 days, 13 user stories (from "assemble the arm" to "sine output with the Arduino").
- Sprint backlog, daily scrum every morning, Scrum board, sprint review with the Product Owners and a retrospective.
- I was Scrum Master and wrote most of the Arduino code.

## What I take from it

What I liked most was the freedom: we had user stories and a frame, but nobody behind us. The best moment was when the PID worked on the 4 servos. The arm followed the lamp like a dog chasing a treat, and students from other groups came to see it and ask about the code.

The stressful parts: the arm fell several times, light sensors had to be replaced and the whole wiring checked again, and on the last day we had to wait for the board to be validated before we could see the sine.

I already knew agile from previous projects. I liked Scrum, except having to do the user stories in a fixed order. Next time I'd use a mix of both. If I did it again, I'd also focus a bit more on my own work, since I spent time helping other groups. This project confirmed that embedded systems is what I want to do.

## Team (Group 6)

- **Nassim Belabed** – Scrum Master, Arduino code (tracker, PID, INA219, LCD, SPWM)
- **Alexandre Ngueugang Fofack** – inverter PCB soldering
- **Eugène Bertel** – sensors and arm
- **Andrea Fratini** – tests
- **Baye Dame Cissé** – tests

## Photos and videos

All photos are in [`media/photos`](media/photos) and all videos in [`media/videos`](media/videos).

| | | |
|---|---|---|
| ![](media/photos/tracker_lamp_closeup.jpg) | ![](media/photos/tracker_lamp_side.jpg) | ![](images/braccio_arm.jpg) |
| ![](media/photos/inverter_wiring_1.jpg) | ![](media/photos/oscilloscope_spwm.jpg) | ![](images/arduino_ina219.jpg) |

---

## 🇫🇷 En bref

Projet de la semaine BIP 2026 (IUT de Vélizy, BUT GEII), avec la HEH (Belgique) et l'université de Florence (Italie). En 5 jours et en Scrum, on a fait :

- un **bras Braccio suiveur de lumière** : 4 LDR, régulateur PID sur 4 servos, mesure du panneau solaire avec un INA219 et affichage sur un écran LCD ;
- la commande d'un **onduleur** (carte de la HEH) par Arduino : d'abord un carré 50 Hz, puis une MLI sinusoïdale (table de 20 points, porteuse 7,8 kHz sur D9) pour obtenir un sinus 50 Hz en 24 VAC.

J'étais Scrum Master et j'ai écrit la plupart du code Arduino. À la compétition : meilleure MLI de l'onduleur, et 4e en énergie récupérée par le bras avec 162 mJ. Les commentaires du code sont en français.
