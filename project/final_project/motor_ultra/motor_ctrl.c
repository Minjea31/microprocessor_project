#include "motor_ctrl.h"
#include "gpio_utils.h"
#include <sys/time.h>
#include <unistd.h>

#define PWM_PERIOD_US 20000
#define DUTY_US       (PWM_PERIOD_US * 20 / 100)

static void _pwm_run(double duration, int dir) {
    struct timeval t0, t1; gettimeofday(&t0, NULL);
    double elapsed = 0;
    while (elapsed < duration) {
        if (dir > 0) {
            gpio_write(M1_IN1_PIN, 1); gpio_write(M1_IN2_PIN, 0);
            gpio_write(M2_IN1_PIN, 1); gpio_write(M2_IN2_PIN, 0);
        } else {
            gpio_write(M1_IN1_PIN, 0); gpio_write(M1_IN2_PIN, 1);
            gpio_write(M2_IN1_PIN, 0); gpio_write(M2_IN2_PIN, 1);
        }
        usleep(DUTY_US);
        gpio_write(M1_IN1_PIN, 0); gpio_write(M1_IN2_PIN, 0);
        gpio_write(M2_IN1_PIN, 0); gpio_write(M2_IN2_PIN, 0);
        usleep(PWM_PERIOD_US - DUTY_US);
        gettimeofday(&t1, NULL);
        elapsed = (t1.tv_sec - t0.tv_sec) + (t1.tv_usec - t0.tv_usec) / 1e6;
    }
}

void pwm_forward(double duration) { _pwm_run(duration, +1); }
void pwm_reverse(double duration) { _pwm_run(duration, -1); }
