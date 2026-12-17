# SMART MATERIAL DETECTOR 2027

**Metal or non-metal?** An ESP32-based material detection demonstrator with a laser light barrier, an inductive sensor, a moving SG90 servo indicator, LED signals, audible feedback and a live smartphone dashboard.

Created by **Lifehackstogo** using the reusable **SMART LAB 2027** electronics trainer.

## How it works

The laser beam illuminates an LDR. When an object interrupts the beam, the ESP32 checks the normally closed PNP inductive sensor (IFM IF5333). The output switches LOW when detectable metal is close enough. The servo and LEDs display the classification; the buzzer sounds once for metal and twice for non-metal. Removing the object automatically returns the system to READY.

| State | Laser beam | Inductive sensor | Servo | LED | Buzzer |
|---|---|---|---:|---|---|
| READY | Clear | Ignored | 90° | Yellow | Off |
| METAL | Blocked | LOW | 0° | Red | 1 beep |
| NON-METAL | Blocked | HIGH | 180° | Green | 2 beeps |

The detection state must remain stable for 150 ms before it changes. The system differentiates materials based on proximity to the inductive sensor, **not chemical composition**. A metal object outside its sensing range may be classified as non-metal; transparent objects may not interrupt the laser sufficiently.

## Components

- ESP32 DevKit (classic ESP32 / WROOM-32)
- IFM IF5333 inductive proximity sensor, PNP normally closed, supplied with regulated 12 V DC
- Laser module with its rated existing power supply
- LDR (photoresistor) and 10 kΩ resistor
- SG90 micro servo and separate regulated 5 V DC supply
- 1 × 15 kΩ and 1 × 4.7 kΩ resistor (sensor voltage divider)
- Red, yellow and green LEDs; 3 × 330 Ω resistors
- Low-current active buzzer compatible with 3.3 V GPIO through a 330 Ω resistor (or a suitable transistor driver for higher-current buzzers)
- ESP32 USB power, breadboard and jumper wires

## Wiring diagram

![Complete wiring diagram](WIRING_DIAGRAM.png)

| ESP32 pin | Connection |
|---|---|
| GPIO34 | LDR / 10 kΩ divider midpoint (ADC1) |
| GPIO35 | IF5333 output via 15 kΩ / 4.7 kΩ voltage divider |
| GPIO18 | SG90 orange signal wire |
| GPIO25 | Red LED through 330 Ω |
| GPIO26 | Yellow LED through 330 Ω |
| GPIO27 | Green LED through 330 Ω |
| GPIO23 | Suitable active buzzer through 330 Ω |
| 3V3 | LDR upper terminal |
| GND | Common ground for ESP32, sensor, servo, LEDs and buzzer |

### Sensor connections

- IF5333 brown (BN): regulated +12 V DC.
- IF5333 blue (BU): common GND.
- IF5333 black (BK): 15 kΩ upper divider resistor. Its other end connects to GPIO35 and to the 4.7 kΩ resistor to GND.
- At a 12 V output, the ideal divider voltage is 12 × 4.7 / (15 + 4.7) ≈ 2.86 V.
- LDR: connect from ESP32 3V3 to GPIO34; connect 10 kΩ from GPIO34 to GND.
- SG90: orange to GPIO18, red to external regulated +5 V and brown to common GND.

**Electrical and laser precautions:** Never connect a 12 V or 5 V signal directly to an ESP32 GPIO. The shown divider is for a regulated 12 V sensor supply only; do not use it with a 24 V supply. Measure and confirm the divider's HIGH and LOW voltages before connecting GPIO35. Confirm the HIGH level is reliably recognized and the LOW level is close to ground. Do not directly drive a buzzer that exceeds GPIO current capability; use a suitable transistor driver instead. Do not power the servo from the ESP32 3.3 V pin. Check servo supply current and endpoint travel before use. Keep the laser at its rated supply voltage, aim it at the LDR with a beam stop, and avoid eye exposure and reflective surfaces. Disconnect power before changing wiring.

## Arduino IDE setup

1. Install the ESP32 boards package by Espressif Systems through the Boards Manager.
2. Install **ESP32Servo** using the Arduino IDE Library Manager.
3. Save the sketch inside a folder named `SMART_MATERIAL_DETECTOR_2027` (the same name as the sketch without its extension).
4. Open the sketch, select the appropriate classic ESP32 DevKit board (e.g. ESP32 Dev Module) and serial port, and upload.
5. Open the Serial Monitor at 115200 baud.

The sketch uses the ESP32 Arduino core's built-in WiFi and WebServer libraries. No external router or internet connection is required.

## Smartphone live dashboard

1. Join the ESP32 Wi-Fi network: **Lifehackstogo-Material**
2. Enter the demo password: **12345678** (change it in the source code for public use).
3. Open **http://192.168.4.1** in a browser. If your phone reports no internet connection, choose to stay connected.
4. The dashboard refreshes its status, material gauge, beam condition, raw LDR reading and servo position every 200 ms.

## Calibration

The demonstrated setup used a 12-bit ADC threshold of **1200**. Recorded clear-beam readings were about 4010; blocked-beam readings were approximately 123–557. Readings depend on the LDR, laser alignment and ambient light. Measure both conditions in your own setup and set `LASER_THRESHOLD` between them. Test with metal and non-metal samples, ensuring every sample passes close enough to the inductive sensor.

Adjust the servo endpoint constants if the linkage binds. The sketch uses nominal 0°, 90° and 180°.

## Repository contents

- `README.md` — description, assembly and calibration
- `SMART_MATERIAL_DETECTOR_2027.ino` — complete ESP32 sketch with integrated Wi-Fi dashboard
- `WIRING_DIAGRAM.png` — high-resolution wiring diagram

## Project status

The original hardware demonstration was built and tested by Lifehackstogo on 17 December 2026. The published sketch is a reconstructed standalone version of the documented Wi-Fi logic and pin configuration; the exact original source file was not available. Verify compilation with your installed Arduino/ESP32Servo versions and bench-test this reconstruction before use.

Component references: [IFM IF5333 datasheet](https://docs.rs-online.com/3d00/A700000012038680.pdf) · [ESP32 datasheet](https://documentation.espressif.com/ESP32_datasheet_en.pdf)

**Lifehackstogo — SMART LAB 2027**
