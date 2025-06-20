#include "lcd.h"
#include <unistd.h>
#include <linux/i2c-dev.h>
#include <sys/ioctl.h>
#include <fcntl.h>

#define I2C_ADDR   0x27
#define LCD_LINE_1 0x80
#define LCD_LINE_2 0xC0

static void lcd_send_cmd(int file, char cmd) {
    char data_u = (cmd & 0xF0) | 0x08;
    char data_l = ((cmd << 4) & 0xF0) | 0x08;
    char seq[4] = { data_u | 0x04, data_u, data_l | 0x04, data_l };
    write(file, seq, sizeof(seq));
    usleep(50);
}

static void lcd_send_data(int file, char data) {
    char data_u = (data & 0xF0) | 0x09;
    char data_l = ((data << 4) & 0xF0) | 0x09;
    char seq[4] = { data_u | 0x04, data_u, data_l | 0x04, data_l };
    write(file, seq, sizeof(seq));
    usleep(50);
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

void lcd_clear_display(int file) {
    lcd_send_cmd(file, 0x01);
    usleep(2000);
}

void lcd_display_string(int file, char *str, int line) {
    lcd_send_cmd(file, line == 1 ? LCD_LINE_1 : LCD_LINE_2);
    while (*str) lcd_send_data(file, *str++);
}