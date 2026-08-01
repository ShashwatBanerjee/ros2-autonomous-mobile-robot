# Hardware

## Bill of materials

| Component | Part | Notes |
|---|---|---|
| MCU | ESP32 DOIT DevKit V1 | WiFi + dual-core, runs micro-ROS client |
| Motor driver | L298N dual H-bridge | Onboard 5V regulator **not** used to power the ESP32 (see Power below) |
| Ranging sensor | HC-SR04 ultrasonic | Front-facing; published to ROS 2 as `/ultrasonic_range`, read by `random_walk` |
| Line/edge sensors | 3× IR reflectance sensor | Onboard, available for future line-following behaviors |
| Pan actuator | SG90 micro servo | Sensor pan / stunt gestures |
| Motors | 2× DC gear motor (differential drive) | Driven via L298N |
| Battery | 2S 18650 Li-ion pack | ~7.4V nominal |

## Pin mapping (ESP32 DOIT DevKit V1)

> Fill in exact GPIOs from your build if they differ — this reflects the DOIT DevKit V1 pinout used during development.

| Function | GPIO | Notes |
|---|---|---|
| Motor A IN1 / IN2 | 26 / 27 | L298N Motor A direction |
| Motor A EN (PWM) | 14 | LEDC channel, ~1kHz |
| Motor B IN1 / IN2 | 25 / 33 | L298N Motor B direction |
| Motor B EN (PWM) | 32 | LEDC channel |
| HC-SR04 TRIG | 5 | |
| HC-SR04 ECHO | 18 | Use a voltage divider — ECHO is 5V logic, ESP32 GPIO is 3.3V-tolerant only |
| IR sensor (L/C/R) | 34 / 35 / 36 | Input-only ADC pins, no internal pull-up — use external pull-downs if needed |
| Servo (SG90) | 13 | Avoid GPIO 12 — strapping pin, boot-mode sensitive |

**Avoid GPIO 12** for any peripheral: it's a strapping pin that sets flash voltage at boot. Pulling it high or low unexpectedly at power-on can prevent the board from booting or corrupt the flash-voltage setting — this cost real debugging time during the initial build.

## Power: the brownout fix

Symptom: ESP32 would randomly reset or drop WiFi mid-run, worse under servo load or when accelerating both motors.

Root cause: the L298N's onboard 5V linear regulator (fed from the 2S pack) could not supply enough current for the ESP32 + active WiFi radio + SG90 servo simultaneously. Under combined load it sagged below the ESP32's brownout threshold.

**Fix:** wire the ESP32 `VIN` pin directly to battery positive (bypassing the L298N regulator entirely), sharing ground with the L298N/motor supply. This gives the ESP32 its own clean path to pack voltage instead of competing with the motor driver's regulator for current.

```
2S 18650 Pack (+) ──┬──▶ L298N 12V/VMS input (motor supply)
                     └──▶ ESP32 VIN  (bypasses L298N 5V reg)

2S 18650 Pack (–) ──── common GND (ESP32, L298N, sensors)
```

If you see similar resets, check current draw under worst-case load (WiFi TX burst + both motors + servo moving) before suspecting firmware.

## Firmware toolchain notes

- Arduino-ESP32 core **3.x** changed the LEDC (PWM) API from core 2.x (`ledcSetup`/`ledcAttachPin` → `ledcAttach`). Pin your `platformio.ini` to a known-good core version and match the API calls in `firmware/src/motor_driver.cpp` to that version.
- micro-ROS transport is configured for **UDP4, port 8888** to a `micro_ros_agent` — see `firmware/platformio.ini` for the agent IP/port build flags, and the README's "Full setup" section for the exact terminal commands used to bring the agent up from `~/car_ws` and `~/micro_ros_ws`.
