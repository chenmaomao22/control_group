#ifndef __SERVO_H
#define __SERVO_H

#include "main.h"

#define SERVO_MIN_ANGLE -45
#define SERVO_INIT_ANGLE 0
#define SERVO_MAX_ANGLE 45

extern TIM_HandleTypeDef htim2;

void Servo_Init(void);
void Servo_Set_Angle(int16_t task_angle);

#endif
