#include "ultrasonic.h"
#include "gpio_utils.h"
#include <sys/time.h>
#include <unistd.h>

void triggerSensor(void) {
    gpio_write(TRIG_PIN, 0); usleep(2);
    gpio_write(TRIG_PIN, 1); usleep(10);
    gpio_write(TRIG_PIN, 0);
}

float measureDistance(void) {
    struct timeval start, end;
    gpio_write(TRIG_PIN, 0); usleep(200000);
    triggerSensor();
    while (gpio_read(ECHO_PIN) == 0) gettimeofday(&start, NULL);
    while (gpio_read(ECHO_PIN) == 1) gettimeofday(&end, NULL);
    double dt = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1e6;
    return (float)(dt * 17150.0);
}
