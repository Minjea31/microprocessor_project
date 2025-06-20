#ifndef COMMON_GPIO_H
#define COMMON_GPIO_H

void ExportGPIO(const char* pin_num);
void UnexportGPIO(const char* pin_num);
void SetGPIODirection(const char* pin_num, const char* direction);
int  GetGPIOValue(const char* pin_num);

#endif // COMMON_GPIO_H