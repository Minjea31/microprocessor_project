#include <stdio.h>
#include <stdlib.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

int main() {
    int fd = open("/dev/ttyAMA2", O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd == -1) {
        perror("UART open failed");
        return -1;
    }

    struct termios options;
    tcgetattr(fd, &options);
    options.c_cflag = B9600 | CS8 | CLOCAL | CREAD;
    options.c_iflag = IGNPAR;
    options.c_oflag = 0;
    options.c_lflag = 0;
    tcflush(fd, TCIFLUSH);
    tcsetattr(fd, TCSANOW, &options);

    printf("Waiting for 0 or 1 on RX pin...\n");

    while (1) {
        char buf;
        int n = read(fd, &buf, 1);
        if (n > 0) {
            if (buf == '0' || buf == '1') {
                int value = buf - '0';
                printf("Received number: %d\n", value);
            } else {
                printf("Unknown data: %c\n", buf);
            }
        }
        usleep(100000);  // 0.1초 대기
    }

    close(fd);
    return 0;
}
