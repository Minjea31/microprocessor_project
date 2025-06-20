#include <stdio.h>
#include <fcntl.h>
#include <termios.h>
#include <unistd.h>

int main() {
    int file_stream = open("/dev/ttyAMA2", O_RDWR | O_NOCTTY | O_NDELAY);
    if (file_stream == -1) {
        perror("파일 열기 실패");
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

    char rx_buffer[256];
    int count;

    while (1) {
        count = read(file_stream, rx_buffer, 255);
        if (count > 0) {
            rx_buffer[count] = '\0';
            printf("%s\n", rx_buffer);
        }
    }

    close(file_stream);
    return 0;
}
