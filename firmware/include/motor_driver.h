#pragma once
#include <Arduino.h>

// Simple differential-drive motor driver wrapping an L298N.
// speed_left/right in range [-255, 255]; sign selects direction.
class MotorDriver {
public:
  void begin();
  void setSpeeds(int16_t speed_left, int16_t speed_right);
  void stop();

private:
  void writeMotor(int in1, int in2, int en_channel, int16_t speed);
};
