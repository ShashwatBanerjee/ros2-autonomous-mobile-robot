# ROS2 Autonomous Mobile Robot

A differential-drive robot car built on an ESP32, bridged to **ROS 2 Humble** over **micro-ROS**. The ESP32 is a thin hardware interface — it drives the motors from `/cmd_vel` and publishes sensor data; all behavior logic (teleop, random-walk obstacle avoidance, stunt routine) lives in ROS 2 nodes on the host, so switching behaviors is just running a different node.

Built as part of the **AIR 2026 (AI/ML with Robotics International Training Programme)** at IIIT Allahabad, under Prof. G.C. Nandi's AIR Lab.

![Platform](https://img.shields.io/badge/platform-ESP32-blue)
![ROS](https://img.shields.io/badge/ROS2-Humble-22314E?logo=ros&logoColor=white)
![micro--ROS](https://img.shields.io/badge/micro--ROS-UDP%3A8888-orange)
![License](https://img.shields.io/badge/license-MIT-green)

---

## Demo

| | |
|---|---|
| ![photo](photos/robot_front.jpg) | ![photo](photos/robot_top.jpg) |

📹 Clips of teleop, random-walk, and stunt-spin runs are in [`videos/`](videos/).

> Drop your images into `photos/` and clips into `videos/` — see the placeholder notes in each folder, or rename freely and update the table above.

---

## Why this project

Most hobby ESP32 rovers hardcode one behavior into firmware. Here the ESP32 only knows how to turn `/cmd_vel` into motor PWM — it has no idea whether that command came from a keyboard, an obstacle-avoidance loop, or a scripted spin. All three behaviors are ordinary ROS 2 nodes on the host that publish `/cmd_vel`; only one runs at a time. That keeps the firmware dead simple and lets new behaviors be added as pure ROS 2 packages with zero reflashing.

## What it does

| Mode | How it runs | Behavior |
|---|---|---|
| **Teleop** | `teleop_twist_keyboard` (stock ROS 2 package) | Manual keyboard driving over `/cmd_vel` |
| **Random Walk** | `ros2 run car_behaviors random_walk` | Reactive obstacle avoidance using the onboard HC-SR04 — drives forward, turns away when something's close |
| **Stunt Spin** | `ros2 run car_behaviors stunt_spin` | Scripted spin/stunt routine published to `/cmd_vel` |

Only one behavior publishes `/cmd_vel` at a time — stop the current node (`Ctrl+C`) before starting the next.

## Hardware

| Component | Part |
|---|---|
| MCU | ESP32 DOIT DevKit V1 |
| Motor driver | L298N |
| Ranging | HC-SR04 ultrasonic |
| Line/edge sensing | 3× IR sensor |
| Pan actuation | SG90 micro servo |
| Power | 2S 18650 Li-ion pack |

Full pinout, wiring notes, and the power-brownout fix are in [`docs/hardware.md`](docs/hardware.md).

## Software architecture

```
 teleop_twist_keyboard ─┐
 car_behaviors/random_walk ─┼──▶ /cmd_vel ──▶ [micro-ROS agent, UDP:8888] ──▶ ESP32 ──▶ L298N ──▶ motors
 car_behaviors/stunt_spin ──┘                                                   │
                                                                                 └──▶ /ultrasonic_range (HC-SR04, published back to ROS2)
```

One behavior source runs at a time; the ESP32 has no notion of "modes" — it just executes whatever `Twist` arrives on `/cmd_vel`. See [`docs/architecture.md`](docs/architecture.md) for the full topic list and node breakdown.

## Repository layout

```
ros2-autonomous-mobile-robot/
├── README.md
├── LICENSE
├── docs/
│   ├── architecture.md      # node graph, topics, how behaviors compose
│   └── hardware.md          # wiring, pinout, BOM, power/brownout notes
├── firmware/                 # ESP32 / PlatformIO / micro-ROS source
│   ├── platformio.ini
│   ├── include/
│   └── src/
├── ros2_ws/                  # ROS 2 Humble workspace
│   └── src/car_behaviors/    # random_walk + stunt_spin nodes
├── photos/
└── videos/
```

## Full setup

**Terminal 1 — micro-ROS agent**
```bash
cd ~/car_ws
source /opt/ros/humble/setup.bash
source install/setup.bash
source ~/micro_ros_ws/install/setup.bash
ros2 run micro_ros_agent micro_ros_agent udp4 --port 8888
```

**Terminal 2 — drive it**

Teleop:
```bash
ros2 run teleop_twist_keyboard teleop_twist_keyboard
```

Stop teleop with `Ctrl+C`, then switch to random-walk:
```bash
source /opt/ros/humble/setup.bash
source ~/car_ws/install/setup.bash
ros2 run car_behaviors random_walk
```

Emergency stop (zero the last velocity command):
```bash
ros2 topic pub --once /cmd_vel geometry_msgs/msg/Twist "{linear: {x: 0.0}, angular: {z: 0.0}}"
```

Switch to the stunt routine — if your shell has a Python virtualenv active, clear it first so `ros2` resolves against the system interpreter:
```bash
unset VIRTUAL_ENV
export PATH=/usr/bin:$PATH
export PYTHONPATH=/usr/lib/python3/dist-packages:$PYTHONPATH
hash -r
source /opt/ros/humble/setup.bash
source ~/car_ws/install/setup.bash
ros2 run car_behaviors stunt_spin
```

### Flashing the firmware

```bash
cd firmware
pio run -t upload
pio device monitor   # optional: serial debug output
```

Requires [PlatformIO](https://platformio.org/) and the `micro_ros_platformio` library (pinned in `platformio.ini`).

## Roadmap

- [ ] Move obstacle-avoidance thresholds into a ROS 2 param file instead of hardcoding in `random_walk`
- [ ] Add odometry from wheel encoders
- [ ] Record and link full demo videos per mode
- [ ] On-device sensor fault detection (stuck/false HC-SR04 + IR readings) — active research direction with IIIT Allahabad's AIR Lab

## Acknowledgements

Built during the AIR 2026 programme at IIIT Allahabad's AIR Lab, under Prof. G.C. Nandi.

## License

MIT — see [`LICENSE`](LICENSE).
