#include <Arduino.h>
#include <Bluepad32.h>
#include "mpu.h"
#include "steppers.h"
#include "pid.h"
#include "my_servo.h"
#include "pad.h"
#include "utility.h"

void setup()
{
    Serial.begin(115200);
    delay(2000);

    setup_pad();
    setup_steppers();
    mpu_setup();
    mpu_calibrate();
    pid_init();

    xTaskCreatePinnedToCore(
        pidTask, "PID_Task", 10240, NULL, configMAX_PRIORITIES - 1, NULL, 0);

    setup_servo();
    TARGET_PITCH = get_target_pitch_for_leg(smooth_leg_angle);
}

void loop()
{
    BP32.update();
    processControllers();

    handle_dpad_legs();
    update_leg_smooth();

    update_joystick();

    pid_adjust();

    debug();

    delay(5);
}