#include "pid.h"
#include "mpu.h"
#include "steppers.h"
#include "pad.h"

float Kp_angle_safe = 700.0f; 
float Kd_angle_safe = 10.0f; 

float Kp_speed = 0.36f; 
float Ki_speed = 0.0035f;

float angle_error_previous = 0.0f;
float speed_error_integral = 0.0f;

float debug_angle_error = 0.0f;
float debug_pitch_rate = 0.0f;
float debug_base_output = 0.0f;
float debug_target_pitch = 0.0f;
float debug_speed_output = 0.0f;

float filtered_derivative = 0.0f;
float filtered_speed = 0.0f;

float TARGET_PITCH = -54.0f; 

void pid_init()
{
    angle_error_previous = 0.0f;
    speed_error_integral = 0.0f;
    filtered_derivative = 0.0f;
    filtered_speed = 0.0f;
}

void pid_compute(float current_pitch, long stepsL, long stepsR, float joystick_cmd, float &outSpeedL, float &outSpeedR)
{
    // predkosc
    float instant_speed = (stepsL + stepsR) / 2.0f;
    
    filtered_speed = (0.85f * filtered_speed) + (0.15f * instant_speed);

    float speed_error = joystick_cmd - filtered_speed; 
    
    speed_error_integral += speed_error;

    speed_error_integral = constrain(speed_error_integral, -500.0f, 500.0f);

    float speed_pid_output = (Kp_speed * speed_error) + (Ki_speed * speed_error_integral);
    speed_pid_output = constrain(speed_pid_output, -10.0f, 10.0f);

    // kat
    float target_pitch = TARGET_PITCH - speed_pid_output; 
    float angle_error = current_pitch - target_pitch;
    
    float raw_derivative = (angle_error - angle_error_previous) / 0.005f;
    angle_error_previous = angle_error;

    filtered_derivative = (0.80f * filtered_derivative) + (0.20f * raw_derivative);

    float base_output = (Kp_angle_safe * angle_error) + (Kd_angle_safe * filtered_derivative);

    debug_angle_error = angle_error;
    debug_pitch_rate = filtered_derivative;
    debug_base_output = base_output;
    debug_target_pitch = target_pitch;
    debug_speed_output = speed_pid_output;

    outSpeedL = -base_output;
    outSpeedR = -base_output;
}

// ===== MASZYNA STANÓW =====
volatile RobotState currentState = DISARMED;

const char *stateNames[] = {"DISARMED", "ARMING", "BALANCING", "FALLEN"};

volatile float global_pitch = 0.0f;

// ===== WĄTEK FIZYKI =====
void pidTask(void *pvParameters)
{
    TickType_t xLastWakeTime = xTaskGetTickCount();
    const TickType_t xFrequency = pdMS_TO_TICKS(5);

    for (;;)
    {
        float pitch = mpu_get_pitch();
        global_pitch = pitch;

        if (currentState == DISARMED)
        {
            brakeMotors();

            if (abs(pitch) > 4.0f && abs(pitch) < 30.0f)
            {
                currentState = ARMING;
            }
        }
        else if (currentState == ARMING)
        {
            pid_init();
            long dummyL, dummyR;
            getOdometry(dummyL, dummyR);
            currentState = BALANCING;
        }
        else if (currentState == BALANCING)
        {
            if (abs(pitch) > 90.0f)
            {
                brakeMotors();
                currentState = FALLEN;
            }
            else
            {
                long stepsL, stepsR;
                float speedL, speedR;

                getOdometry(stepsL, stepsR);
                pid_compute(pitch, stepsL, stepsR, joystick_drive, speedL, speedR);
                speedL += joystick_turn;
                speedR -= joystick_turn;
                float right_trim = 0.85f;
                speedR = speedR * right_trim;

                setMotorSpeed(speedL, speedR);
            }
        }
        else if (currentState == FALLEN)
        {
            if (abs(pitch) < 2.0f)
            {
                currentState = DISARMED;
            }
        }

        vTaskDelayUntil(&xLastWakeTime, xFrequency);
    }
}