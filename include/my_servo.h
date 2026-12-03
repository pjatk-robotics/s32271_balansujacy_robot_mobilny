#ifndef MY_SERVO_H
#define MY_SERVO_H

#include <Wire.h>
#include <Arduino.h>
#include <ESP32Servo.h>

const float LEG_MIN_ANGLE = 10.0f;
const float LEG_MAX_ANGLE = 55.0f;

extern float target_leg_angle;
extern volatile float smooth_leg_angle;

void setup_servo();
void move_servo(int amount1);
void update_servo();
float get_current_leg_angle();

void handle_dpad_legs();
float get_target_pitch_for_leg(float leg_angle);
void update_leg_smooth();
void set_target_pitch_for_current_leg(float new_target_pitch);

#endif