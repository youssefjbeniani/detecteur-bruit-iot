# Connected Noise Detector

An ESP32 prototype that monitors a relative sound level, signals sustained threshold crossings with an LED, and prepares readings for MQTT publishing.

**[Open the interactive Wokwi demo](https://wokwi.com/projects/483427224655915009)**

> The demo uses simulated levels and a potentiometer. It does not capture real audio or measure calibrated acoustic dBA.

## How it works

At startup, the program calculates a reference from ten simulated RMS readings. It then compares each level against that reference. Hysteresis prevents the LED from flickering around the alert threshold:

- The red LED turns on after **5 consecutive seconds at +12 dB or above**.
- It turns off after **3 consecutive seconds at +8 dB or below**.
- A reading between those thresholds resets the current timer.

The automatic demo repeats every 14 seconds. The alert turns on at second 8 and off at second 13. Move the switch to **MANUAL** to adjust the level with the potentiometer.

The displayed level uses **ΔdB = 20 log₁₀(RMS / R₀)**. It is relative to the simulated reference, not a calibrated dBA measurement.

## Simulated hardware and pins

| Component | ESP32 connection |
| --- | --- |
| Red LED | GPIO 27, with a 330 Ω series resistor |
| Potentiometer signal | GPIO 34 |
| Mode switch | GPIO 32, internal pull-up enabled |
| SSD1306 OLED SDA | GPIO 21 |
| SSD1306 OLED SCL | GPIO 22 |
| SSD1306 OLED | I²C address 0x3C, 3.3 V supply |

The planned physical setup uses an SPH0645 I²S microphone. The Wokwi sketch substitutes simulated data for microphone input, so the demo does not test the microphone.

## Run the simulation

Open the Wokwi link above and click **▶**. The serial monitor runs at **115200 baud**. The first ten seconds show calibration, followed by the demo readings and MQTT message previews.

To build locally:

1. Install [PlatformIO for VS Code](https://platformio.org/install/ide?install=vscode).
2. Clone this repository and open its folder in VS Code.
3. Run `pio run` from the PlatformIO terminal.
4. Open `diagram.json` in the Wokwi extension and start the simulator.

Required libraries are listed in `platformio.ini` and `libraries.txt`.

## MQTT messages

MQTT is **disabled by default**. The demo prints example messages to the serial monitor without connecting to a broker.

- `salle01/bruit`: periodic readings, QoS 0.
- `salle01/alerte`: alert state changes, QoS 1.

For a private setup, enable MQTT in the sketch and provide broker settings in a local `config_privee.h` file. Keep that file, private certificates, and credentials out of the repository. The `.gitignore` already excludes common secret files and build artifacts.

## Files

- `sketch.ino`: ESP32 firmware and alert logic.
- `diagram.json`: Wokwi parts and wiring.
- `platformio.ini`: PlatformIO target and dependencies.
- `libraries.txt`: Wokwi library list.
