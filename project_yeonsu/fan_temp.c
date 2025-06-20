#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

#define SYSFS_PWM_DIR "/sys/class/pwm/pwmchip0/"
#define PWM_CH "pwm0"
#define THRESHOLD_TEMP 25.0

int exportPWM() {
    char buffer[64];
    FILE *file;
    snprintf(buffer, sizeof(buffer), SYSFS_PWM_DIR "export");
    file = fopen(buffer, "w");
    if (!file) return -1;
    fprintf(file, "%s", PWM_CH + 3);
    fclose(file);
    return 0;
}

int unexportPWM() {
    char buffer[64];
    FILE *file;
    snprintf(buffer, sizeof(buffer), SYSFS_PWM_DIR "unexport");
    file = fopen(buffer, "w");
    if (!file) return -1;
    fprintf(file, "%s", PWM_CH + 3);
    fclose(file);
    return 0;
}

int setPWMProperties(unsigned int period, unsigned int duty_cycle) {
    char buffer[64];
    FILE *file;

    snprintf(buffer, sizeof(buffer), SYSFS_PWM_DIR PWM_CH "/period");
    file = fopen(buffer, "w");
    if (!file) return -1;
    fprintf(file, "%u", period);
    fclose(file);

    snprintf(buffer, sizeof(buffer), SYSFS_PWM_DIR PWM_CH "/duty_cycle");
    file = fopen(buffer, "w");
    if (!file) return -1;
    fprintf(file, "%u", duty_cycle);
    fclose(file);

    return 0;
}

int enablePWM() {
    char buffer[64];
    FILE *file;
    snprintf(buffer, sizeof(buffer), SYSFS_PWM_DIR PWM_CH "/enable");
    file = fopen(buffer, "w");
    if (!file) return -1;
    fprintf(file, "1");
    fclose(file);
    return 0;
}

int disablePWM() {
    char buffer[64];
    FILE *file;
    snprintf(buffer, sizeof(buffer), SYSFS_PWM_DIR PWM_CH "/enable");
    file = fopen(buffer, "w");
    if (!file) return -1;
    fprintf(file, "0");
    fclose(file);
    return 0;
}

int main() {
    int file_stream = open("/dev/ttyAMA2", O_RDWR | O_NOCTTY | O_NDELAY);
    if (file_stream == -1) {
        perror("UART 열기 실패");
        return -1;
    }

    struct termios options;
    tcgetattr(file_stream, &options);
    options.c_cflag = B9600 | CS8 | CLOCAL | CREAD;
    options.c_iflag = IGNPAR;
    options.c_oflag = 0;
    options.c_lflag = 0;
    tcflush(file_stream, TCIFLUSH);
    tcsetattr(file_stream, TCSANOW, &options);

    FILE* stream = fdopen(file_stream, "r");
    if (!stream) {
        perror("fdopen 실패");
        close(file_stream);
        return -1;
    }

    char line[64];
    float temp = 0.0, humi = 0.0;
    int motor_on = 0;

    unsigned int period = 1000000;
    unsigned int duty_cycle = (period * 95) / 100;

    exportPWM();

    printf("💡 프로그램 시작 - UART 수신 대기 중...\n");

    while (1) {
        if (fgets(line, sizeof(line), stream) != NULL) {
            // "T: 22.7, H: 48.0" 형식 파싱
            if (sscanf(line, "T: %f, H: %f", &temp, &humi) == 2) {
                printf("현재 온도: %.1f°C, 습도: %.1f%%\n", temp, humi);
            
                if (temp >= THRESHOLD_TEMP || humi >= 80.0 && !motor_on) {
                    printf("🔥 조건 충족! (%.1f°C ≥ %.1f°C, %.1f%% ≥ 80%%) → 모터 ON\n", temp, THRESHOLD_TEMP, humi);
                    setPWMProperties(period, duty_cycle);
                    enablePWM();
                    motor_on = 1;
                } else if ((temp < THRESHOLD_TEMP && humi < 80.0) && motor_on) {
                    printf("❄️ 조건 미달! (%.1f°C < %.1f°C 또는 %.1f%% < 80%%) → 모터 OFF\n", temp, THRESHOLD_TEMP, humi);
                    disablePWM();
                    motor_on = 0;
                }
            } else {
                printf("⚠️ 포맷 오류 또는 잘못된 입력: %s", line);
            }
        }

        usleep(500000);  // 0.5초 대기
    }

    fclose(stream);
    unexportPWM();
    return 0;
}
