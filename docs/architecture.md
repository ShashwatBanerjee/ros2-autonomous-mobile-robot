# Architecture

## Overview

The ESP32 is a **dumb hardware interface**, on purpose. It runs a micro-ROS client that:

1. subscribes to `/cmd_vel` (`geometry_msgs/Twist`) and mixes it into left/right wheel PWM for the L298N, and
2. publishes `/ultrasonic_range` (`sensor_msgs/Range`) from the HC-SR04.

It has no concept of "modes." All decision-making — teleop, random walk, stunt spin — lives in ordinary ROS 2 nodes on the host machine that publish `/cmd_vel`. Switching behavior means starting a different node, not sending a mode-select command.

```
                 ┌────────────────────────────┐
                 │   teleop_twist_keyboard      │
                 │   (stock ROS 2 package)      │──┐
                 └────────────────────────────┘  │
                 ┌────────────────────────────┐  │
                 │  car_behaviors/random_walk   │──┼──▶ /cmd_vel ──▶ micro-ROS agent (UDP:8888) ──▶ ESP32
                 │  (reads /ultrasonic_range)    │  │                                                  │
                 └────────────────────────────┘  │                                                  ▼
                 ┌────────────────────────────┐  │                                          differential-drive
                 │  car_behaviors/stunt_spin    │──┘                                           mixing → L298N
                 │  (scripted routine)           │
                 └────────────────────────────┘

                                                    ESP32 ──▶ /ultrasonic_range ──▶ (read by random_walk)
```

Only one of the three publisher nodes runs at a time — that's the whole arbitration mechanism. There's no firmware-side mux to reason about, no mode enum to keep in sync between ROS 2 and the ESP32, and no reflashing to change behavior.

## Nodes

| Node | Package | Publishes | Subscribes | Notes |
|---|---|---|---|---|
| `teleop_twist_keyboard` | stock ROS 2 | `/cmd_vel` | — | Manual driving |
| `random_walk` | `car_behaviors` | `/cmd_vel` | `/ultrasonic_range` | Forward until close to an obstacle, then turns away |
| `stunt_spin` | `car_behaviors` | `/cmd_vel` | — | Fixed scripted spin/stunt sequence |
| ESP32 firmware (micro-ROS) | — | `/ultrasonic_range` | `/cmd_vel` | Motor execution + ranging, no behavior logic |

## Topics

| Topic | Type | Direction |
|---|---|---|
| `/cmd_vel` | `geometry_msgs/Twist` | behavior node → ESP32 |
| `/ultrasonic_range` | `sensor_msgs/Range` | ESP32 → `random_walk` |

## Why this instead of a firmware-side mode mux

An earlier draft of this project put the mode-switching logic on the ESP32 itself (a `/mode_select` topic and an onboard behavior manager). That added a second source of truth — the ROS 2 side and the firmware both needed to agree on what "mode 1" meant — for no real benefit, since only one behavior is ever active anyway. Keeping the ESP32 as a pure `cmd_vel`-in / `range`-out executor is simpler to reason about and matches how the robot is actually operated: one terminal running one behavior node at a time.

## Stopping safely

Any behavior can be halted by publishing a single zero-velocity `Twist`:

```bash
ros2 topic pub --once /cmd_vel geometry_msgs/msg/Twist "{linear: {x: 0.0}, angular: {z: 0.0}}"
```

This is useful between switching nodes, since stopping a publisher doesn't automatically zero out the last command the ESP32 received.
