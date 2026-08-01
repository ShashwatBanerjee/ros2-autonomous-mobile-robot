#pragma once

// ---- Motor A (left) ----
#define MOTOR_A_IN1   26
#define MOTOR_A_IN2   27
#define MOTOR_A_EN    14   // LEDC PWM channel 0

// ---- Motor B (right) ----
#define MOTOR_B_IN1   25
#define MOTOR_B_IN2   33
#define MOTOR_B_EN    32   // LEDC PWM channel 1

// ---- Ultrasonic (HC-SR04) ----
#define TRIG_PIN      5
#define ECHO_PIN      18   // via voltage divider (5V -> 3.3V logic)

// ---- IR line/edge sensors (unused by current behaviors, wired for future use) ----
#define IR_LEFT_PIN   34
#define IR_CENTER_PIN 35
#define IR_RIGHT_PIN  36

// ---- Servo ----
#define SERVO_PIN     13   // NOTE: never use GPIO 12 (boot strapping pin)

// ---- PWM ----
#define PWM_FREQ_HZ    1000
#define PWM_RESOLUTION 8    // 0-255 duty

// ---- Differential-drive mixing ----
#define WHEEL_TRACK_M   0.16f   // adjust to your chassis
#define MAX_WHEEL_SPEED 255

// ---- Ultrasonic publish rate ----
#define RANGE_PUBLISH_INTERVAL_MS 100
