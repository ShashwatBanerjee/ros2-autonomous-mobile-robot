// ROS2 Autonomous Mobile Robot — ESP32 firmware entrypoint
//
// The ESP32 is a pure hardware interface: it subscribes to /cmd_vel and
// drives the motors accordingly, and publishes /ultrasonic_range from the
// HC-SR04. All behavior logic (teleop, random_walk, stunt_spin) lives in
// ROS2 nodes on the host — see docs/architecture.md.

#include <Arduino.h>
#include <micro_ros_platformio.h>
#include <rcl/rcl.h>
#include <rclc/rclc.h>
#include <rclc/executor.h>
#include <geometry_msgs/msg/twist.h>
#include <sensor_msgs/msg/range.h>

#include "config.h"
#include "motor_driver.h"
#include "ultrasonic_sensor.h"

MotorDriver motors;
UltrasonicSensor ultrasonic;

rcl_subscription_t cmd_vel_sub;
geometry_msgs__msg__Twist cmd_vel_msg;

rcl_publisher_t range_pub;
sensor_msgs__msg__Range range_msg;
rcl_timer_t range_timer;

rclc_executor_t executor;
rclc_support_t support;
rcl_allocator_t allocator;
rcl_node_t node;

void cmdVelCallback(const void* msgin) {
  const geometry_msgs__msg__Twist* msg = (const geometry_msgs__msg__Twist*)msgin;

  // Differential-drive mixing from linear.x / angular.z
  float v = msg->linear.x;
  float w = msg->angular.z;
  float left  = v - (w * WHEEL_TRACK_M / 2.0f);
  float right = v + (w * WHEEL_TRACK_M / 2.0f);

  int16_t left_pwm  = constrain((int)(left  * MAX_WHEEL_SPEED), -MAX_WHEEL_SPEED, MAX_WHEEL_SPEED);
  int16_t right_pwm = constrain((int)(right * MAX_WHEEL_SPEED), -MAX_WHEEL_SPEED, MAX_WHEEL_SPEED);

  motors.setSpeeds(left_pwm, right_pwm);
}

void rangeTimerCallback(rcl_timer_t* timer, int64_t last_call_time) {
  (void)last_call_time;
  if (timer == NULL) return;

  float dist_cm = ultrasonic.readDistanceCm();
  if (dist_cm > 0) {
    range_msg.range = dist_cm / 100.0f; // Range msg expects meters
    rcl_publish(&range_pub, &range_msg, NULL);
  }
}

void setup() {
  Serial.begin(115200);

  motors.begin();
  ultrasonic.begin();

  set_microros_wifi_transports(
      (char*)WIFI_SSID, (char*)WIFI_PASSWORD,
      (char*)"192.168.1.100", 8888); // replace with your agent IP

  allocator = rcl_get_default_allocator();
  rclc_support_init(&support, 0, NULL, &allocator);
  rclc_node_init_default(&node, "amr_esp32_node", "", &support);

  rclc_subscription_init_default(
      &cmd_vel_sub, &node,
      ROSIDL_GET_MSG_TYPE_SUPPORT(geometry_msgs, msg, Twist),
      "cmd_vel");

  rclc_publisher_init_default(
      &range_pub, &node,
      ROSIDL_GET_MSG_TYPE_SUPPORT(sensor_msgs, msg, Range),
      "ultrasonic_range");

  range_msg.radiation_type = sensor_msgs__msg__Range__ULTRASOUND;
  range_msg.field_of_view = 0.26f; // ~15 degrees, HC-SR04 typical
  range_msg.min_range = 0.02f;
  range_msg.max_range = 4.0f;

  rclc_timer_init_default(
      &range_timer, &support,
      RCL_MS_TO_NS(RANGE_PUBLISH_INTERVAL_MS),
      rangeTimerCallback);

  rclc_executor_init(&executor, &support.context, 2, &allocator);
  rclc_executor_add_subscription(&executor, &cmd_vel_sub, &cmd_vel_msg, &cmdVelCallback, ON_NEW_DATA);
  rclc_executor_add_timer(&executor, &range_timer);
}

void loop() {
  rclc_executor_spin_some(&executor, RCL_MS_TO_NS(10));
  delay(10);
}
