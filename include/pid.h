#ifndef PID_H
#define PID_H

#include <Arduino.h>

extern float Kp_angle_safe;
extern float Kd_angle_safe;

extern float Kp_speed;
extern float Ki_speed;
extern float debug_angle_error;
extern float debug_pitch_rate;
extern float debug_base_output;
extern float debug_target_pitch;
extern float debug_speed_output;
extern float filtered_speed;
extern float speed_error_integral;
void pid_init();
extern float TARGET_PITCH;

extern float Kff_lean;
void pid_compute(float current_pitch, float gyro_rate, long stepsL, long stepsR,
                 float joystick_cmd, float &outSpeedL, float &outSpeedR);

enum RobotState
{
    DISARMED,
    ARMING,
    BALANCING,
    FALLEN
};
extern volatile RobotState currentState;
extern const char *stateNames[];
extern volatile float global_pitch;
void pidTask(void *pvParameters);

#endif