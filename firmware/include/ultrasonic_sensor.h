#pragma once
#include <Arduino.h>

// Reads the HC-SR04 ultrasonic sensor.
class UltrasonicSensor {
public:
  void begin();
  float readDistanceCm();   // -1.0f on timeout / no echo
};
