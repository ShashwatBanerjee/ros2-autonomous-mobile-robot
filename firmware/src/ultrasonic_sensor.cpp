#include "ultrasonic_sensor.h"
#include "config.h"

static const unsigned long ECHO_TIMEOUT_US = 25000; // ~4m max range

void UltrasonicSensor::begin() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  digitalWrite(TRIG_PIN, LOW);
}

float UltrasonicSensor::readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  unsigned long duration = pulseIn(ECHO_PIN, HIGH, ECHO_TIMEOUT_US);
  if (duration == 0) {
    return -1.0f; // no echo / out of range
  }
  // speed of sound ~343 m/s -> 0.0343 cm/us, round trip -> /2
  return (duration * 0.0343f) / 2.0f;
}
