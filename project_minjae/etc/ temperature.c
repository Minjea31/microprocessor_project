#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <fcntl.h>
#include <poll.h>
#include <time.h>

#define GPIO_PIN "89"
#define MAX_TIMINGS 85

int data[5] = {0, 0, 0, 0, 0};

void gpio_export(const char *pin) {
    int fd = open("/sys/class/gpio/export", O_WRONLY);
    if (fd == -1) {
        perror("Export open");
        exit(1);
    }
    write(fd, pin, strlen(pin));
    close(fd);
}

void gpio_unexport(const char *pin) {
    int fd = open("/sys/class/gpio/unexport", O_WRONLY);
    if (fd == -1) {
        perror("Unexport open");
        exit(1);
    }
    write(fd, pin, strlen(pin));
    close(fd);
}

void gpio_set_dir(const char *pin, const char *dir) {
    char path[50];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%s/direction", pin);
    int fd = open(path, O_WRONLY);
    if (fd == -1) {
        perror("Set direction");
        exit(1);
    }
    write(fd, dir, strlen(dir));
    close(fd);
}

void gpio_write(const char *pin, const char *val) {
    char path[50];
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%s/value", pin);
    int fd = open(path, O_WRONLY);
    if (fd == -1) {
        perror("Write value");
        exit(1);
    }
    write(fd, val, strlen(val));
    close(fd);
}

int gpio_read(const char *pin) {
    char path[50], val;
    snprintf(path, sizeof(path), "/sys/class/gpio/gpio%s/value", pin);
    int fd = open(path, O_RDONLY);
    if (fd == -1) {
        perror("Read value");
        exit(1);
    }
    read(fd, &val, 1);
    close(fd);
    return (val == '0') ? 0 : 1;
}

void delay_us(int us) {
    struct timespec ts;
    ts.tv_sec = us / 1000000;
    ts.tv_nsec = (us % 1000000) * 1000;
    nanosleep(&ts, NULL);
}

int read_dht11(const char *pin) {
    int laststate = 1;
    int counter = 0;
    int j = 0;

    memset(data, 0, sizeof(data));

    gpio_set_dir(pin, "out");
    gpio_write(pin, "0");
    usleep(18000);

    gpio_write(pin, "1");
    delay_us(40);
    gpio_set_dir(pin, "in");

    for (int i = 0; i < MAX_TIMINGS; i++) {
        counter = 0;
        while (gpio_read(pin) == laststate) {
            counter++;
            delay_us(1);
            if (counter == 255) break;
        }
        laststate = gpio_read(pin);
        if (counter == 255) break;
        if ((i >= 4) && (i % 2 == 0)) {
            data[j / 8] <<= 1;
            if (counter > 50)
                data[j / 8] |= 1;
            j++;
        }
    }

    if ((j >= 40) &&
        (data[4] == ((data[0] + data[1] + data[2] + data[3]) & 0xFF))) {
        printf("🌡️ 온도: %d°C\n💧 습도: %d%%\n", data[2], data[0]);
        return 0;
    } else {
        printf("❌ 읽기 실패\n");
        return 1;
    }
}

int main() {
    gpio_export(GPIO_PIN);
    usleep(100000);  // GPIO 활성화 대기
    for (int i = 0; i < 5; i++) {
        if (read_dht11(GPIO_PIN) == 0)
            break;
        sleep(1);
    }
    gpio_unexport(GPIO_PIN);
    return 0;
}
