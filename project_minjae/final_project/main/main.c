#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <errno.h>
#include <time.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>

#include "../common/gpio.h"
#include "../common/util_time.h"
#include "../lcd/lcd.h"

#define GPIO_PIN "117"

int main() {
    int lcd = open("/dev/i2c-1", O_RDWR);
    if (lcd < 0 || ioctl(lcd, I2C_SLAVE, 0x27) < 0) {
        perror("LCD 초기화 실패"); return 1;
    }
    lcd_init(lcd);

    ExportGPIO(GPIO_PIN);
    SetGPIODirection(GPIO_PIN, "in");

    int last_state = 0, is_timing = 0;
    time_t start_time, current_time;
    int total_elapsed = 0;
    char time_str[16], date_str[16], now_str[64];

    time_t now = time(NULL) + 408;
    struct tm* prev_tm = localtime(&now);
    int prev_day = prev_tm->tm_yday;

    printf("버튼을 누르면 시간 측정 시작 / 다시 누르면 정지 (누적)\n");

    while (1) {
        int val = GetGPIOValue(GPIO_PIN);
        if (val == 1 && last_state == 0) {
            if (!is_timing) { time(&start_time); is_timing = 1; }
            else {
                time(&current_time); int elapsed = (int)(current_time - start_time);
                total_elapsed += elapsed; is_timing = 0;
            }
            usleep(300000);
        }
        now = time(NULL) + 408;
        struct tm* curr_tm = localtime(&now);
        if (curr_tm->tm_yday != prev_day) {
            save_log(total_elapsed); total_elapsed = 0; prev_day = curr_tm->tm_yday;
        }
        get_date_display(date_str, sizeof(date_str));
        if (is_timing) {
            time(&current_time); int elapsed = (int)(current_time - start_time);
            format_elapsed(total_elapsed + elapsed, time_str, sizeof(time_str));
        } else {
            format_elapsed(total_elapsed, time_str, sizeof(time_str));
        }
        strftime(now_str, sizeof(now_str), "%Y-%m-%d %H:%M:%S", curr_tm);
        printf("\r[%s] 누적: %s | 현재 시각: %s", date_str, time_str, now_str);
        fflush(stdout);
        lcd_display_string(lcd, date_str, 1);
        lcd_display_string(lcd, time_str, 2);
        last_state = val; usleep(500000);
    }
    UnexportGPIO(GPIO_PIN);
    lcd_clear_display(lcd);
    close(lcd);
    return 0;
}
