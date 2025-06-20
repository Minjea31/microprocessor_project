#ifndef LCD_H
#define LCD_H

void lcd_init(int file);
void lcd_clear_display(int file);
void lcd_display_string(int file, char *str, int line);

#endif // LCD_H