#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/time.h>
#include <errno.h>

// === 하드웨어 매핑 ===
// PWM
#define SYSFS_PWM_BASE    "/sys/class/pwm/pwmchip0/"
#define PWM_CHANNEL       "pwm0"
#define PWM_PERIOD_NS     20000000    // 20ms = 50Hz
// 초음파 센서 GPIO
#define SYSFS_GPIO_DIR    "/sys/class/gpio"
#define TRIG_PIN          "118"
#define ECHO_PIN          "120"

// 목표 거리(cm) 및 제어 상수
#define TARGET_DIST_CM    10.0
#define KP                10.0     // P 제어 상수 (실험적으로 조정)

// === PWM 제어 함수들 ===
static int exportPWM() {
    char path[64];
    int fd = open(SYSFS_PWM_BASE "export", O_WRONLY);
    if (fd < 0) { perror("PWM export open"); return -1; }
    // pwm0 → "0"
    if (write(fd, PWM_CHANNEL + 3, 1) < 0) { perror("PWM export write"); close(fd); return -1; }
    close(fd);
    return 0;
}

static int unexportPWM() {
    int fd = open(SYSFS_PWM_BASE "unexport", O_WRONLY);
    if (fd < 0) { perror("PWM unexport open"); return -1; }
    if (write(fd, PWM_CHANNEL + 3, 1) < 0) { perror("PWM unexport write"); close(fd); return -1; }
    close(fd);
    return 0;
}

static int setPWMPeriod(unsigned int period_ns) {
    char buf[64];
    int fd = open(SYSFS_PWM_BASE PWM_CHANNEL "/period", O_WRONLY);
    if (fd < 0) { perror("set period open"); return -1; }
    int len = snprintf(buf, sizeof(buf), "%u", period_ns);
    if (write(fd, buf, len) < 0) { perror("set period write"); close(fd); return -1; }
    close(fd);
    return 0;
}

static int setPWMDuty(unsigned int duty_ns) {
    char buf[64];
    int fd = open(SYSFS_PWM_BASE PWM_CHANNEL "/duty_cycle", O_WRONLY);
    if (fd < 0) { perror("set duty open"); return -1; }
    int len = snprintf(buf, sizeof(buf), "%u", duty_ns);
    if (write(fd, buf, len) < 0) { perror("set duty write"); close(fd); return -1; }
    close(fd);
    return 0;
}

static int enablePWM() {
    int fd = open(SYSFS_PWM_BASE PWM_CHANNEL "/enable", O_WRONLY);
    if (fd < 0) { perror("enable open"); return -1; }
    if (write(fd, "1", 1) < 0) { perror("enable write"); close(fd); return -1; }
    close(fd);
    return 0;
}

static int disablePWM() {
    int fd = open(SYSFS_PWM_BASE PWM_CHANNEL "/enable", O_WRONLY);
    if (fd < 0) { perror("disable open"); return -1; }
    if (write(fd, "0", 1) < 0) { perror("disable write"); close(fd); return -1; }
    close(fd);
    return 0;
}

// === GPIO 제어 (sysfs) ===
static void gpioExport(const char *pin) {
    char path[64];
    int fd = open(SYSFS_GPIO_DIR "/export", O_WRONLY);
    if (fd < 0) { perror("gpio export open"); return; }
    write(fd, pin, strlen(pin));
    close(fd);
}

static void gpioUnexport(const char *pin) {
    int fd = open(SYSFS_GPIO_DIR "/unexport", O_WRONLY);
    if (fd < 0) { perror("gpio unexport open"); return; }
    write(fd, pin, strlen(pin));
    close(fd);
}

static void gpioSetDir(const char *pin, const char *dir) {
    char path[80];
    snprintf(path, sizeof(path), SYSFS_GPIO_DIR "/gpio%s/direction", pin);
    int fd = open(path, O_WRONLY);
    if (fd < 0) { perror("gpio direction open"); return; }
    write(fd, dir, strlen(dir));
    close(fd);
}

static void gpioWrite(const char *pin, int value) {
    char path[80], v = (value? '1':'0');
    snprintf(path, sizeof(path), SYSFS_GPIO_DIR "/gpio%s/value", pin);
    int fd = open(path, O_WRONLY);
    if (fd < 0) { perror("gpio write open"); return; }
    write(fd, &v, 1);
    close(fd);
}

static int gpioRead(const char *pin) {
    char path[80], buf[4];
    snprintf(path, sizeof(path), SYSFS_GPIO_DIR "/gpio%s/value", pin);
    int fd = open(path, O_RDONLY);
    if (fd < 0) { perror("gpio read open"); return -1; }
    if (read(fd, buf, 3) < 0) { perror("gpio read"); close(fd); return -1; }
    close(fd);
    return (buf[0]=='1');
}

// microsecond 단위 busy-wait
static void delay_us(long us) {
    struct timeval start, now;
    gettimeofday(&start, NULL);
    do {
        gettimeofday(&now, NULL);
    } while ((now.tv_sec - start.tv_sec)*1000000L + (now.tv_usec - start.tv_usec) < us);
}

// 초음파 센서로 거리(cm) 측정
static float measureDistance() {
    struct timeval t_start, t_end;
    // 트리거 펄스
    gpioWrite(TRIG_PIN, 0);
    delay_us(2);
    gpioWrite(TRIG_PIN, 1);
    delay_us(10);
    gpioWrite(TRIG_PIN, 0);
    // echo 대기
    while (gpioRead(ECHO_PIN)==0);
    gettimeofday(&t_start, NULL);
    while (gpioRead(ECHO_PIN)==1);
    gettimeofday(&t_end, NULL);
    long dt = (t_end.tv_sec - t_start.tv_sec)*1000000L + (t_end.tv_usec - t_start.tv_usec);
    // 음속: 343 m/s -> 거리(cm) = (dt(us) * 0.0343) / 2
    return dt * 0.0343f / 2.0f;
}

int main(void) {
    // 1) GPIO 초기화
    gpioExport(TRIG_PIN);
    gpioExport(ECHO_PIN);
    usleep(100000);
    gpioSetDir(TRIG_PIN, "out");
    gpioSetDir(ECHO_PIN, "in");

    // 2) PWM 초기화
    if (exportPWM() ||
        setPWMPeriod(PWM_PERIOD_NS) ||
        setPWMDuty(0) ||
        enablePWM())
    {
        fprintf(stderr, "PWM 초기화 실패\n");
        return 1;
    }

    // 3) 제어 루프
    printf(">>> 거리 제어 시작: 목표 = %.1fcm\n", TARGET_DIST_CM);
    for (int iter = 0; iter < 200; iter++) {
        float dist = measureDistance();
        float err  = dist - TARGET_DIST_CM;
        // P 제어: 오차가 양수일 때만 전진 속도 조절
        float out = (err > 0) ? (err * KP) : 0.0f;
        if (out > 100.0f) out = 100.0f;
        unsigned int duty_ns = (unsigned int)(PWM_PERIOD_NS * (out/100.0f));

        setPWMDuty(duty_ns);
        printf("측정=%.2fcm, 오차=%.2f, 듀티=%.1f%%\n", dist, err, out);

        usleep(100000);  // 100ms 간격
        if (fabs(err) < 0.5f) break;  // 오차 0.5cm 이내면 종료
    }

    // 4) 종료 정리
    disablePWM();
    unexportPWM();
    gpioUnexport(TRIG_PIN);
    gpioUnexport(ECHO_PIN);
    printf(">>> 제어 종료\n");
    return 0;
}
