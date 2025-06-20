#ifndef ULTRASONIC_H
#define ULTRASONIC_H

// 초음파 센서 핀
#define TRIG_PIN    "118"
#define ECHO_PIN    "120"

void triggerSensor(void);
float measureDistance(void);

#endif // ULTRASONIC_H