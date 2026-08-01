#include "motor_driver.h"
#include "config.h"

// LEDC channels: 0 = Motor A, 1 = Motor B
static const int CH_A = 0;
static const int CH_B = 1;

void MotorDriver::begin() {
  pinMode(MOTOR_A_IN1, OUTPUT);
  pinMode(MOTOR_A_IN2, OUTPUT);
  pinMode(MOTOR_B_IN1, OUTPUT);
  pinMode(MOTOR_B_IN2, OUTPUT);

  // Arduino-ESP32 core 2.x LEDC API.
  // If you're on core 3.x, replace with:
  //   ledcAttach(MOTOR_A_EN, PWM_FREQ_HZ, PWM_RESOLUTION);
  //   ledcAttach(MOTOR_B_EN, PWM_FREQ_HZ, PWM_RESOLUTION);
  // and call ledcWrite(pin, duty) instead of ledcWrite(channel, duty).
  ledcSetup(CH_A, PWM_FREQ_HZ, PWM_RESOLUTION);
  ledcAttachPin(MOTOR_A_EN, CH_A);
  ledcSetup(CH_B, PWM_FREQ_HZ, PWM_RESOLUTION);
  ledcAttachPin(MOTOR_B_EN, CH_B);

  stop();
}

void MotorDriver::writeMotor(int in1, int in2, int en_channel, int16_t speed) {
  speed = constrain(speed, -255, 255);
  if (speed >= 0) {
    digitalWrite(in1, HIGH);
    digitalWrite(in2, LOW);
  } else {
    digitalWrite(in1, LOW);
    digitalWrite(in2, HIGH);
    speed = -speed;
  }
  ledcWrite(en_channel, speed);
}

void MotorDriver::setSpeeds(int16_t speed_left, int16_t speed_right) {
  writeMotor(MOTOR_A_IN1, MOTOR_A_IN2, CH_A, speed_left);
  writeMotor(MOTOR_B_IN1, MOTOR_B_IN2, CH_B, speed_right);
}

void MotorDriver::stop() {
  digitalWrite(MOTOR_A_IN1, LOW);
  digitalWrite(MOTOR_A_IN2, LOW);
  digitalWrite(MOTOR_B_IN1, LOW);
  digitalWrite(MOTOR_B_IN2, LOW);
  ledcWrite(CH_A, 0);
  ledcWrite(CH_B, 0);
}
