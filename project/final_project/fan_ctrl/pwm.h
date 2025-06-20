#ifndef PWM_H
#define PWM_H

int exportPWM(void);
int unexportPWM(void);
int setPWMProperties(unsigned int period, unsigned int duty_cycle);
int enablePWM(void);
int disablePWM(void);

#endif // PWM_H