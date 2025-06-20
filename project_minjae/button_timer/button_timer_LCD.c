#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>
#include <termios.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>

// ===== 시간 오프셋 (초 단위) =====
// 실제 시각(2025-06-13 06:35)과 현재 표시되는 시각(2025-03-25 22:15)의 차이 예시:
// 80일 * 86400초 + ((6*3600+35*60) - (22*3600+15*60)) = 6,855,600초
#define TIME_OFFSET_SEC   6855600

// ===== GPIO 관련 =====
#define GPIO_PIN         "117"
#define SYSFS_GPIO_DIR   "/sys/class/gpio"
#define GPIO_EXPORT      SYSFS_GPIO_DIR "/export"
#define GPIO_UNEXPORT    SYSFS_GPIO_DIR "/unexport"

// ===== LCD 관련 =====
#define I2C_ADDR     0x27
#define LCD_LINE_1   0x80
#define LCD_LINE_2   0xC0

// ===== 전역 =====
static unsigned char backlight_flag = 0x08;  // LCD 백라이트 on
static int uart_fd = -1;
static int lcd_active = 1;
static int last_bits[10] = {0};
static int bit_index = 0;

// ===== GPIO 함수 =====
void ExportGPIO(const char* pin_num) {
    int fd = open(GPIO_EXPORT, O_WRONLY);
    if (fd < 0) return;
    write(fd, pin_num, strlen(pin_num));
    close(fd);
}
void UnexportGPIO(const char* pin_num) {
    int fd = open(GPIO_UNEXPORT, O_WRONLY);
    if (fd < 0) return;
    write(fd, pin_num, strlen(pin_num));
    close(fd);
}
void SetGPIODirection(const char* pin_num, const char* direction) {
    char path[100];
    snprintf(path, sizeof(path), SYSFS_GPIO_DIR "/gpio%s/direction", pin_num);
    int fd = open(path, O_WRONLY);
    if (fd < 0) return;
    write(fd, direction, strlen(direction));
    close(fd);
}
int GetGPIOValue(const char* pin_num) {
    char path[100], buf[3];
    snprintf(path, sizeof(path), SYSFS_GPIO_DIR "/gpio%s/value", pin_num);
    int fd = open(path, O_RDONLY);
    if (fd < 0) return -1;
    read(fd, buf, sizeof(buf));
    close(fd);
    return atoi(buf);
}

// ===== LCD 함수 =====
void lcd_send_cmd(int file, char cmd) {
    char data_u = (cmd & 0xF0) | backlight_flag;
    char data_l = ((cmd << 4) & 0xF0) | backlight_flag;
    char seq[4] = { data_u | 0x04, data_u, data_l | 0x04, data_l };
    write(file, seq, sizeof(seq));
    usleep(50);
}
void lcd_send_data(int file, char data) {
    char data_u = (data & 0xF0) | backlight_flag | 0x01;
    char data_l = ((data << 4) & 0xF0) | backlight_flag | 0x01;
    char seq[4] = { data_u | 0x04, data_u, data_l | 0x04, data_l };
    write(file, seq, sizeof(seq));
    usleep(50);
}
void lcd_display_string(int file, const char *str, int line) {
    lcd_send_cmd(file, (line == 1 ? LCD_LINE_1 : LCD_LINE_2));
    while (*str) lcd_send_data(file, *str++);
}
void lcd_clear_display(int file) {
    lcd_send_cmd(file, 0x01);
    usleep(2000);
}
void lcd_init(int file) {
    lcd_send_cmd(file, 0x33);
    lcd_send_cmd(file, 0x32);
    lcd_send_cmd(file, 0x28);
    lcd_send_cmd(file, 0x0C);
    lcd_send_cmd(file, 0x06);
    lcd_send_cmd(file, 0x01);
    usleep(2000);
}

// ===== 시간 함수 =====
void format_elapsed(int total_seconds, char* buffer, size_t size) {
    int h = total_seconds / 3600;
    int m = (total_seconds % 3600) / 60;
    int s = total_seconds % 60;
    snprintf(buffer, size, "%02d:%02d:%02d", h, m, s);
}
void get_date_display(char* buffer, size_t size) {
    time_t now = time(NULL) + 32400 + TIME_OFFSET_SEC;  // UTC+9 + 오프셋
    struct tm* t = localtime(&now);
    snprintf(buffer, size, "%02d/%02d/%02d",
             t->tm_year % 100, t->tm_mon + 1, t->tm_mday);
}

// ===== UART 초기화 =====
int init_uart(const char* dev) {
    int fd = open(dev, O_RDWR | O_NOCTTY | O_NDELAY);
    if (fd < 0) return -1;
    struct termios options;
    tcgetattr(fd, &options);
    options.c_cflag = B9600 | CS8 | CLOCAL | CREAD;
    options.c_iflag = IGNPAR;
    options.c_oflag = 0;
    options.c_lflag = 0;
    tcflush(fd, TCIFLUSH);
    tcsetattr(fd, TCSANOW, &options);
    return fd;
}

int main() {
    // 1) LCD 초기화
    int lcd = open("/dev/i2c-1", O_RDWR);
    if (lcd < 0 || ioctl(lcd, I2C_SLAVE, I2C_ADDR) < 0) {
        perror("LCD 초기화 실패");
        return 1;
    }
    lcd_init(lcd);

    // 2) GPIO 초기화 (버튼)
    ExportGPIO(GPIO_PIN);
    SetGPIODirection(GPIO_PIN, "in");

    // 3) UART 초기화 (/dev/ttyAMA2)
    uart_fd = init_uart("/dev/ttyAMA2");
    if (uart_fd < 0) {
        perror("UART 초기화 실패");
    }

    printf("시스템 시작: 버튼 타이머 + 날짜/시간 LCD 표시\n");
    printf("UART로 최근 10비트 검사: 1이 8개 이상이면 끄고, 0이 8개 이상이면 켭니다\n");

    int last_state = 0, is_timing = 0;
    time_t start_time = 0, current_time = 0;
    int total_elapsed = 0;
    char time_str[16], date_str[16], now_str[64];

    while (1) {
        // ---- UART 읽기 및 버퍼 업데이트 (0.5초 간격) ----
        if (uart_fd >= 0) {
            char ubuf;
            int rn = read(uart_fd, &ubuf, 1);
            if (rn > 0 && (ubuf == '0' || ubuf == '1')) {
                int bit = ubuf - '0';
                printf("\n수신 비트: %d\n", bit);

                last_bits[bit_index % 10] = bit;
                bit_index++;

                if (bit_index >= 10) {
                    int count_ones = 0;
                    for (int i = 0; i < 10; i++)
                        if (last_bits[i] == 1) count_ones++;
                    int count_zeros = 10 - count_ones;

                    if (count_ones >= 8 && lcd_active) {
                        lcd_clear_display(lcd);
                        backlight_flag = 0x00;
                        lcd_active = 0;
                        printf("[UART 이벤트] 1이 %d개: LCD 비활성화\n", count_ones);
                    }
                    else if (count_zeros >= 8 && !lcd_active) {
                        backlight_flag = 0x08;
                        lcd_active = 1;
                        printf("[UART 이벤트] 0이 %d개: LCD 재활성화\n", count_zeros);
                    }
                }
            }
            usleep(500000);
        }

        // ---- 버튼: 시간 측정 ----
        int val = GetGPIOValue(GPIO_PIN);
        if (val == 1 && last_state == 0) {
            if (!is_timing) {
                time(&start_time);
                is_timing = 1;
            } else {
                time(&current_time);
                total_elapsed += (int)(current_time - start_time);
                is_timing = 0;
            }
            usleep(300000);
        }
        last_state = val;

        // ---- 날짜 변경 & 로그 저장 ----
        time_t now_time = time(NULL) + 32400 + TIME_OFFSET_SEC;
        struct tm curr_tm = *localtime(&now_time);
        static int prev_day = -1;
        if (prev_day == -1) prev_day = curr_tm.tm_yday;
        if (curr_tm.tm_yday != prev_day) {
            char log_buf[64];
            int h = total_elapsed / 3600;
            int m = (total_elapsed % 3600) / 60;
            int s = total_elapsed % 60;
            snprintf(log_buf, sizeof(log_buf),
                     "%02dY%02dM%02dD 누적 %02dH%02dM%02dS\n",
                     curr_tm.tm_year % 100, curr_tm.tm_mon + 1, curr_tm.tm_mday,
                     h, m, s);
            FILE* fp = fopen("time.log", "a");
            if (fp) {
                fputs(log_buf, fp);
                fclose(fp);
                printf("[로그] %s 기록됨", log_buf);
            }
            total_elapsed = 0;
            prev_day = curr_tm.tm_yday;
        }

        // ---- 문자열 생성 & 콘솔/LCD 업데이트 ----
        get_date_display(date_str, sizeof(date_str));

        if (is_timing) {
            time(&current_time);
            format_elapsed(total_elapsed + (int)(current_time - start_time),
                           time_str, sizeof(time_str));
        } else {
            format_elapsed(total_elapsed, time_str, sizeof(time_str));
        }

        time_t display_time = time(NULL) + 32400 + TIME_OFFSET_SEC;
        struct tm* disp_tm = localtime(&display_time);
        strftime(now_str, sizeof(now_str), "%Y-%m-%d %H:%M:%S", disp_tm);

        printf("\r[%s] 누적: %s | 현재: %s", date_str, time_str, now_str);
        fflush(stdout);

        if (lcd_active) {
            lcd_display_string(lcd, date_str, 1);
            lcd_display_string(lcd, time_str, 2);
        }
    }

    // 종료 처리 (실제 도달하지 않음)
    UnexportGPIO(GPIO_PIN);
    lcd_clear_display(lcd);
    if (uart_fd >= 0) close(uart_fd);
    close(lcd);
    return 0;
}
