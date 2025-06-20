// motor_ultra/motor_ultrasonic_buttons.c
#include <stdio.h>
#include <unistd.h>
#include "gpio_utils.h"
#include "ultrasonic.h"
#include "motor_ctrl.h"

// Motor A 핀
#define M1_IN1_PIN  "84"
#define M1_IN2_PIN  "85"
// Motor B 핀
#define M2_IN1_PIN  "112"
#define M2_IN2_PIN  "113"

// 초음파 센서 핀
#define TRIG_PIN    "118"
#define ECHO_PIN    "120"

#define BUTTON_FWD_PIN "65"
#define BUTTON_REV_PIN "66"
#define CONTROL_INTERVAL_SEC 0.5

int main(void) {
    const char* pins[] = { M1_IN1_PIN, M1_IN2_PIN, M2_IN1_PIN, M2_IN2_PIN, TRIG_PIN, ECHO_PIN, BUTTON_FWD_PIN, BUTTON_REV_PIN };
    for (int i = 0; i < 8; i++) gpio_export(pins[i]);
    usleep(100000);

    gpio_set_dir(BUTTON_FWD_PIN, "in");
    gpio_set_dir(BUTTON_REV_PIN, "in");
    gpio_set_dir(TRIG_PIN, "out");
    gpio_set_dir(ECHO_PIN, "in");
    gpio_set_dir(M1_IN1_PIN, "out");
    gpio_set_dir(M1_IN2_PIN, "out");
    gpio_set_dir(M2_IN1_PIN, "out");
    gpio_set_dir(M2_IN2_PIN, "out");

    printf("Starting control (ultrasonic + buttons)...\n");
    while (1) {
        if (gpio_read(BUTTON_FWD_PIN)) { printf("Button FWD pressed → Forward\n"); pwm_forward(CONTROL_INTERVAL_SEC); continue; }
        if (gpio_read(BUTTON_REV_PIN)) { printf("Button REV pressed → Reverse\n"); pwm_reverse(CONTROL_INTERVAL_SEC); continue; }
        float dist = measureDistance(); printf("Distance = %.2f cm\n", dist);
        if (dist <= 10.0f) pwm_forward(CONTROL_INTERVAL_SEC);
        else if (dist >= 15.0f) pwm_reverse(CONTROL_INTERVAL_SEC);
        else {
            gpio_write(M1_IN1_PIN, 0); gpio_write(M1_IN2_PIN, 0);
            gpio_write(M2_IN1_PIN, 0); gpio_write(M2_IN2_PIN, 0);
            usleep((int)(CONTROL_INTERVAL_SEC * 1e6));
        }
    }
    return 0;
}
