#include <Arduino.h>
#include "utility.h"
#include "pid.h"
#include "pad.h"
#include "my_servo.h"

unsigned long last_debug_time = 0;

void debug()
{
    unsigned long now = millis();
    if (now - last_debug_time >= 300)
    {
        last_debug_time = now;
        RobotState currentStateCopy = currentState;

        Serial.printf("[%-9s] Pitch: %7.2f | Tgt(baza): %7.2f | Tgt(efekt): %7.2f | Blad: %7.2f | dBlad/dt: %8.1f | Wyjscie PID: %9.1f\n",
                      stateNames[currentStateCopy], global_pitch, TARGET_PITCH, debug_target_pitch,
                      debug_angle_error, debug_pitch_rate, debug_base_output);

        Serial.printf("   PREDKOSC: cmd %5.2f | filtr %6.2f | calka %7.1f | wyj.PI(korekta kata) %5.2f || SKRET: %6.1f\n",
                      joystick_drive, filtered_speed, speed_error_integral, debug_speed_output, joystick_turn);

        Serial.printf("   NOGI: %4.1f -> %4.0f deg || NASTAWY: Kp_kat=%.1f Kd_kat=%.1f Kp_pred=%.3f Ki_pred=%.4f Kff=%.3f\n\n",
                      smooth_leg_angle, target_leg_angle, Kp_angle_safe, Kd_angle_safe, Kp_speed, Ki_speed, Kff_lean);
    }
}

// --- SEKCJA ODBIORU KOMEND Z TERMINALA ---
void pid_adjust()
{
    if (Serial.available() > 0)
    {
        char incomingChar = Serial.read();

        if (incomingChar == '\n' || incomingChar == '\r' || incomingChar == ' ')
        {
        }
        else
        {
            float val = Serial.parseFloat();

            if (incomingChar == 'p' || incomingChar == 'P')
            {
                Kp_angle_safe = val;
                Serial.printf("\n--> Zmieniono Kp_angle_safe na: %.2f\n", Kp_angle_safe);
            }
            else if (incomingChar == 'd' || incomingChar == 'D')
            {
                Kd_angle_safe = val;
                Serial.printf("\n--> Zmieniono Kd_angle_safe na: %.2f\n", Kd_angle_safe);
            }

            else if (incomingChar == 's' || incomingChar == 'S')
            {
                Kp_speed = val;
                Serial.printf("\n--> Zmieniono Kp_speed na: %.4f\n", Kp_speed);
            }
            else if (incomingChar == 'i' || incomingChar == 'I')
            {
                Ki_speed = val;
                Serial.printf("\n--> Zmieniono Ki_speed na: %.4f\n", Ki_speed);
            }
            else if (incomingChar == 'l' || incomingChar == 'L')
            {
                target_leg_angle = constrain(val, LEG_MIN_ANGLE, LEG_MAX_ANGLE);
                Serial.printf("\n--> Zadano płynny ruch serw (nóg) do: %.0f deg\n", target_leg_angle);
            }
            else if (incomingChar == 't' || incomingChar == 'T')
            {
                set_target_pitch_for_current_leg(val);
            }
            else if (incomingChar == 'f' || incomingChar == 'F')
            {
                Kff_lean = val;
                Serial.printf("\n--> Kff_lean = %.3f\n", Kff_lean);
            }
        }
    }
}