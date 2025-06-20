#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>
#include "pwm.h"

#define SYSFS_PWM_DIR  "/sys/class/pwm/pwmchip0/"
#define PWM_CH         "pwm0"
#define THRESHOLD_TEMP 25.0

int exportPWM() {
    char buf[64]; FILE *file;
    snprintf(buf, sizeof(buf), SYSFS_PWM_DIR "export");
    file = fopen(buf, "w"); if (!file) return -1;
    fprintf(file, "%s", PWM_CH + 3);
    fclose(file); return 0;
}

int unexportPWM() {
    char buf[64]; FILE *file;
    snprintf(buf, sizeof(buf), SYSFS_PWM_DIR "unexport");
    file = fopen(buf, "w"); if (!file) return -1;
    fprintf(file, "%s", PWM_CH + 3);
    fclose(file); return 0;
}

int setPWMProperties(unsigned int period, unsigned int duty_cycle) {
    char buf[64]; FILE *file;
    snprintf(buf, sizeof(buf), SYSFS_PWM_DIR PWM_CH "/period");
    file = fopen(buf, "w"); if (!file) return -1;
    fprintf(file, "%u", period); fclose(file);
    snprintf(buf, sizeof(buf), SYSFS_PWM_DIR PWM_CH "/duty_cycle");
    file = fopen(buf, "w"); if (!file) return -1;
    fprintf(file, "%u", duty_cycle); fclose(file);
    return 0;
}

int enablePWM() {
    char buf[64]; FILE *file;
    snprintf(buf, sizeof(buf), SYSFS_PWM_DIR PWM_CH "/enable");
    file = fopen(buf, "w"); if (!file) return -1;
    fprintf(file, "1"); fclose(file); return 0;
}

int disablePWM() {
    char buf[64]; FILE *file;
    snprintf(buf, sizeof(buf), SYSFS_PWM_DIR PWM_CH "/enable");
    file = fopen(buf, "w"); if (!file) return -1;
    fprintf(file, "0"); fclose(file); return 0;
}