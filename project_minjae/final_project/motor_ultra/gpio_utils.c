#include "gpio_utils.h"
#include <fcntl.h>
#include <unistd.h>
#include <string.h>
#include <stdio.h>

#define SYSFS_GPIO_DIR "/sys/class/gpio"
#define GPIO_EXPORT     SYSFS_GPIO_DIR "/export"
#define GPIO_UNEXPORT   SYSFS_GPIO_DIR "/unexport"

void gpio_export(const char *pin) {
    int fd = open(GPIO_EXPORT, O_WRONLY);
    if (fd < 0) { perror("export"); return; }
    write(fd, pin, strlen(pin)); close(fd);
}

void gpio_unexport(const char *pin) {
    int fd = open(GPIO_UNEXPORT, O_WRONLY);
    if (fd < 0) { perror("unexport"); return; }
    write(fd, pin, strlen(pin)); close(fd);
}

void gpio_set_dir(const char *pin, const char *dir) {
    char path[64]; snprintf(path, sizeof(path), SYSFS_GPIO_DIR "/gpio%s/direction", pin);
    int fd = open(path, O_WRONLY);
    if (fd < 0) { perror("direction"); return; }
    write(fd, dir, strlen(dir)); close(fd);
}

void gpio_write(const char *pin, int value) {
    char path[64], v = value ? '1' : '0';
    snprintf(path, sizeof(path), SYSFS_GPIO_DIR "/gpio%s/value", pin);
    int fd = open(path, O_WRONLY);
    if (fd < 0) { perror("value"); return; }
    write(fd, &v, 1); close(fd);
}

int gpio_read(const char *pin) {
    char path[64], buf[4]; snprintf(path, sizeof(path), SYSFS_GPIO_DIR "/gpio%s/value", pin);
    int fd = open(path, O_RDONLY);
    if (fd < 0) { perror("read"); return -1; }
    if (read(fd, buf, sizeof(buf)) < 0) { perror("read"); close(fd); return -1; }
    close(fd); return (buf[0] == '1') ? 1 : 0;
}
