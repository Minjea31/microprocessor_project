#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>

#define SYSFS_GPIO_DIR "/sys/class/gpio"
#define GPIO_EXPORT     SYSFS_GPIO_DIR "/export"
#define GPIO_UNEXPORT   SYSFS_GPIO_DIR "/unexport"

void ExportGPIO(const char* pin_num) {
    int fd = open(GPIO_EXPORT, O_WRONLY);
    if(fd == -1) return;
    write(fd, pin_num, strlen(pin_num));
    close(fd);
}

void UnexportGPIO(const char* pin_num) {
    int fd = open(GPIO_UNEXPORT, O_WRONLY);
    if(fd == -1) return;
    write(fd, pin_num, strlen(pin_num));
    close(fd);
}

void SetGPIODirection(const char* pin_num, const char* direction) {
    char path[100];
    snprintf(path, sizeof(path), SYSFS_GPIO_DIR "/gpio%s/direction", pin_num);
    int fd = open(path, O_WRONLY);
    if(fd == -1) return;
    write(fd, direction, strlen(direction));
    close(fd);
}

int GetGPIOValue(const char* pin_num) {
    char path[100];
    char value_str[3];
    snprintf(path, sizeof(path), SYSFS_GPIO_DIR "/gpio%s/value", pin_num);
    int fd = open(path, O_RDONLY);
    if(fd == -1) return -1;
    read(fd, value_str, sizeof(value_str));
    close(fd);
    return atoi(value_str);
}
