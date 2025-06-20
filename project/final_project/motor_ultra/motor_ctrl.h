#ifndef MOTOR_CTRL_H
#define MOTOR_CTRL_H

// Motor A 핀
#define M1_IN1_PIN  "84"
#define M1_IN2_PIN  "85"
// Motor B 핀
#define M2_IN1_PIN  "112"
#define M2_IN2_PIN  "113"

void pwm_forward(double duration);
void pwm_reverse(double duration);

#endif // MOTOR_CTRL_H