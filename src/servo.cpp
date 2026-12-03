#include "pad.h"
#include "pid.h"
#include <Arduino.h>
#include <ESP32Servo.h>
#include "my_servo.h"

#define MAX_ANGLE_CHANGE 180
#define MAX_JOYSTICK 512

Servo servo1;
Servo servo2;

int targetAngle1 = 180;
int targetAngle2 = 0;
int currentAngle1 = 180;
int currentAngle2 = 0;

const int SERVO1_PIN = 33;
const int SERVO2_PIN = 19;
float currentLegAmount = 0.0f;
void setup_servo()
{
    ESP32PWM::allocateTimer(0);
    ESP32PWM::allocateTimer(1);
    
    servo1.setPeriodHertz(50);
    servo2.setPeriodHertz(50);

    servo1.attach(SERVO1_PIN, 500, 2400);
    servo2.attach(SERVO2_PIN, 500, 2400);

    servo1.write(currentAngle1);
    servo2.write(currentAngle2);
}

void move_servo(int amount)
{
    if (amount < 0) amount = 0;
    if (amount > MAX_ANGLE_CHANGE) amount = MAX_ANGLE_CHANGE;
currentLegAmount = (float)amount;

    targetAngle1 = 180 - (amount+5);
    
  
    targetAngle2 = amount;

    servo1.write(targetAngle1);
    servo2.write(targetAngle2);
    
    currentAngle1 = targetAngle1;
    currentAngle2 = targetAngle2;
}
float get_current_leg_angle()
{
    return currentLegAmount;
}

// ===== PŁYNNE STEROWANIE WYSOKOŚCIĄ NÓG (D-PAD) =====
const float LEG_STEP_PER_CLICK = 10.0f;     
const float LEG_SPEED_DEG_PER_SEC = 6.0f;  

float target_leg_angle = 0.0f;
int last_sent_servo_deg = 0;
unsigned long last_servo_step_time = 0;

bool prev_dpad_up = false;
bool prev_dpad_down = false;


volatile float smooth_leg_angle = 0.0f;

void handle_dpad_legs()
{
    uint8_t dpad = getDPad();
    bool up_pressed = (dpad & DPAD_UP) != 0;
    bool down_pressed = (dpad & DPAD_DOWN) != 0;

    if (up_pressed && !prev_dpad_up)
    {
        target_leg_angle = constrain(target_leg_angle + LEG_STEP_PER_CLICK, LEG_MIN_ANGLE, LEG_MAX_ANGLE);
        Serial.printf("\n--> D-PAD GÓRA | Nowy cel nóg: %.0f deg\n", target_leg_angle);
    }
    if (down_pressed && !prev_dpad_down)
    {
        target_leg_angle = constrain(target_leg_angle - LEG_STEP_PER_CLICK, LEG_MIN_ANGLE, LEG_MAX_ANGLE);
        Serial.printf("\n--> D-PAD DÓŁ  | Nowy cel nóg: %.0f deg\n", target_leg_angle);
    }

    prev_dpad_up = up_pressed;
    prev_dpad_down = down_pressed;
}

// ===== TABELA PUNKTU RÓWNOWAGI (GEOMETRIA NÓG) =====
const int NUM_PITCH_POINTS = 7;
const float leg_angles[NUM_PITCH_POINTS] = {  0.0f,  10.0f,  20.0f,  30.0f,  40.0f,  50.0f,  60.0f };

float pitch_targets[NUM_PITCH_POINTS]    = { -54.0f, -43.0f, -36.0f, -34.0f, -33.0f, -32.5f, -31.0f };
float get_target_pitch_for_leg(float leg_angle)
{
    if (leg_angle <= leg_angles[0]) return pitch_targets[0];
    if (leg_angle >= leg_angles[NUM_PITCH_POINTS - 1]) return pitch_targets[NUM_PITCH_POINTS - 1];

    for (int i = 0; i < NUM_PITCH_POINTS - 1; i++)
    {
        if (leg_angle >= leg_angles[i] && leg_angle <= leg_angles[i + 1])
        {
            float t = (leg_angle - leg_angles[i]) / (leg_angles[i + 1] - leg_angles[i]);
            return pitch_targets[i] + t * (pitch_targets[i + 1] - pitch_targets[i]);
        }
    }
    return pitch_targets[0];
}
void update_leg_smooth()
{
    unsigned long now = millis();
    if (now - last_servo_step_time < 10) return; 
    last_servo_step_time = now;

    float diff = target_leg_angle - smooth_leg_angle;
    if (fabs(diff) > 0.05f)
    {
        float max_step = LEG_SPEED_DEG_PER_SEC * 0.01f; 
        smooth_leg_angle += constrain(diff, -max_step, max_step);

TARGET_PITCH = get_target_pitch_for_leg(smooth_leg_angle);

        int next_deg = (int)roundf(smooth_leg_angle);
        if (next_deg != last_sent_servo_deg)
        {
            move_servo(next_deg);
            last_sent_servo_deg = next_deg;
        }
    }
}

void set_target_pitch_for_current_leg(float new_target_pitch)
{
    float current_leg = get_current_leg_angle();
    int closest_idx = 0;
    float min_diff = fabs(current_leg - leg_angles[0]);

    for (int i = 1; i < NUM_PITCH_POINTS; i++)
    {
        float diff = fabs(current_leg - leg_angles[i]);
        if (diff < min_diff)
        {
            min_diff = diff;
            closest_idx = i;
        }
    }

    pitch_targets[closest_idx] = new_target_pitch;
    TARGET_PITCH = get_target_pitch_for_leg(current_leg);
    Serial.printf("\n--> Leg: %.1f (punkt %.0f deg [idx %d]) -> nowy TARGET_PITCH: %.2f\n",
                  current_leg, leg_angles[closest_idx], closest_idx, TARGET_PITCH);
}