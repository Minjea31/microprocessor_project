// motor_ultrasonic_control_buttons.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/time.h>

#define SYSFS_GPIO_DIR      "/sys/class/gpio"
#define GPIO_EXPORT         SYSFS_GPIO_DIR "/export"
#define GPIO_UNEXPORT       SYSFS_GPIO_DIR "/unexport"

// Motor A 핀
#define M1_IN1_PIN  "84"
#define M1_IN2_PIN  "85"
// Motor B 핀
#define M2_IN1_PIN  "112"
#define M2_IN2_PIN  "113"

// 초음파 센서 핀
#define TRIG_PIN    "118"
#define ECHO_PIN    "120"

// 버튼 핀 (FWD/REV)
#define BUTTON_FWD_PIN  "65"
#define BUTTON_REV_PIN  "66"

// PWM 세팅: 50Hz → 주기 20ms
#define PWM_PERIOD_US        20000
// 듀티 사이클(%) → 느린 속도
#define DUTY_CYCLE_PERCENT   100
#define DUTY_US  (PWM_PERIOD_US * DUTY_CYCLE_PERCENT / 100)

// 제어 주기 (초)
#define CONTROL_INTERVAL_SEC 0.1

// ─────────── 공통 GPIO 함수 ───────────
void gpio_export(const char *pin) {
    int fd = open(GPIO_EXPORT, O_WRONLY);
    if (fd < 0) { perror("export"); return; }
    write(fd, pin, strlen(pin));
    close(fd);
}
void gpio_unexport(const char *pin) {
    int fd = open(GPIO_UNEXPORT, O_WRONLY);
    if (fd < 0) { perror("unexport"); return; }
    write(fd, pin, strlen(pin));
    close(fd);
}
void gpio_set_dir(const char *pin, const char *dir) {
    char path[64];
    snprintf(path, sizeof(path), SYSFS_GPIO_DIR "/gpio%s/direction", pin);
    int fd = open(path, O_WRONLY);
    if (fd < 0) { perror("direction"); return; }
    write(fd, dir, strlen(dir));
    close(fd);
}
void gpio_write(const char *pin, int value) {
    char path[64], v = value ? '1' : '0';
    snprintf(path, sizeof(path), SYSFS_GPIO_DIR "/gpio%s/value", pin);
    int fd = open(path, O_WRONLY);
    if (fd < 0) { perror("value"); return; }
    write(fd, &v, 1);
    close(fd);
}
int gpio_read(const char *pin) {
    char path[64], buf[4];
    snprintf(path, sizeof(path), SYSFS_GPIO_DIR "/gpio%s/value", pin);
    int fd = open(path, O_RDONLY);
    if (fd < 0) { perror("read value"); return -1; }
    if (read(fd, buf, sizeof(buf)) < 0) { perror("read"); close(fd); return -1; }
    close(fd);
    return (buf[0] == '1') ? 1 : 0;
}

// ─────────── 초음파 센서 함수 ───────────
void triggerSensor() {
    gpio_write(TRIG_PIN, 0);
    usleep(2);
    gpio_write(TRIG_PIN, 1);
    usleep(10);
    gpio_write(TRIG_PIN, 0);
}
float measureDistance() {
    struct timeval start, end;
    // 안정화 대기
    gpio_write(TRIG_PIN, 0);
    usleep(200000);
    // 트리거
    triggerSensor();
    // Echo 핀 대기
    while (gpio_read(ECHO_PIN) == 0)
        gettimeofday(&start, NULL);
    while (gpio_read(ECHO_PIN) == 1)
        gettimeofday(&end, NULL);
    // 시간 차 계산 (초)
    double dt = (end.tv_sec - start.tv_sec) + (end.tv_usec - start.tv_usec) / 1e6;
    return (float)(dt * 17150.0);
}

// ─────────── 소프트웨어 PWM 제어 함수 ───────────
void pwm_forward(double duration) {
    struct timeval t0, t1;
    gettimeofday(&t0, NULL);
    double elapsed = 0;
    while (elapsed < duration) {
        // ON
        gpio_write(M1_IN1_PIN, 1); gpio_write(M1_IN2_PIN, 0);
        gpio_write(M2_IN1_PIN, 1); gpio_write(M2_IN2_PIN, 0);
        usleep(DUTY_US);
        // OFF
        gpio_write(M1_IN1_PIN, 0); gpio_write(M1_IN2_PIN, 0);
        gpio_write(M2_IN1_PIN, 0); gpio_write(M2_IN2_PIN, 0);
        usleep(PWM_PERIOD_US - DUTY_US);
        gettimeofday(&t1, NULL);
        elapsed = (t1.tv_sec - t0.tv_sec) + (t1.tv_usec - t0.tv_usec) / 1e6;
    }
}
void pwm_reverse(double duration) {
    struct timeval t0, t1;
    gettimeofday(&t0, NULL);
    double elapsed = 0;
    while (elapsed < duration) {
        // ON
        gpio_write(M1_IN1_PIN, 0); gpio_write(M1_IN2_PIN, 1);
        gpio_write(M2_IN1_PIN, 0); gpio_write(M2_IN2_PIN, 1);
        usleep(DUTY_US);
        // OFF
        gpio_write(M1_IN1_PIN, 0); gpio_write(M1_IN2_PIN, 0);
        gpio_write(M2_IN1_PIN, 0); gpio_write(M2_IN2_PIN, 0);
        usleep(PWM_PERIOD_US - DUTY_US);
        gettimeofday(&t1, NULL);
        elapsed = (t1.tv_sec - t0.tv_sec) + (t1.tv_usec - t0.tv_usec) / 1e6;
    }
}

int main(void) {
    // 1) GPIO Export
    const char *all_pins[] = {
        M1_IN1_PIN, M1_IN2_PIN, M2_IN1_PIN, M2_IN2_PIN,
        TRIG_PIN, ECHO_PIN,
        BUTTON_FWD_PIN, BUTTON_REV_PIN
    };
    for (int i = 0; i < 8; i++)
        gpio_export(all_pins[i]);
    usleep(100000);

    // 2) GPIO 방향 설정
    gpio_set_dir(M1_IN1_PIN, "out");
    gpio_set_dir(M1_IN2_PIN, "out");
    gpio_set_dir(M2_IN1_PIN, "out");
    gpio_set_dir(M2_IN2_PIN, "out");
    gpio_set_dir(TRIG_PIN,    "out");
    gpio_set_dir(ECHO_PIN,    "in");
    gpio_set_dir(BUTTON_FWD_PIN, "in");
    gpio_set_dir(BUTTON_REV_PIN, "in");

    printf("Starting control (ultrasonic + buttons)...\n");
    while (1) {
        // 버튼 우선 확인
        int btnFwd = gpio_read(BUTTON_FWD_PIN);
        int btnRev = gpio_read(BUTTON_REV_PIN);
        if (btnFwd == 1) {
            printf("Button FWD pressed → Forward\n");
            pwm_forward(CONTROL_INTERVAL_SEC);
            continue;
        }
        if (btnRev == 1) {
            printf("Button REV pressed → Reverse\n");
            pwm_reverse(CONTROL_INTERVAL_SEC);
            continue;
        }

        // 버튼이 안 눌렸으면 초음파 제어
        float dist = measureDistance();
        printf("Distance = %.2f cm\n", dist);
    }

    // 정리 (실제론 여기 진입 못 함)
    for (int i = 0; i < 8; i++)
        gpio_unexport(all_pins[i]);
    return 0;
}
