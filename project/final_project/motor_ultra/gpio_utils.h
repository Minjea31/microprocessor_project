#ifndef GPIO_UTILS_H
#define GPIO_UTILS_H

void gpio_export(const char *pin);
void gpio_unexport(const char *pin);
void gpio_set_dir(const char *pin, const char *dir);
void gpio_write(const char *pin, int value);
int  gpio_read(const char *pin);

#endif // GPIO_UTILS_H