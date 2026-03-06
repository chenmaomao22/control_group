#include "servo.h"

void Servo_Init(void)
{
	HAL_TIM_PWM_Start(&htim2,TIM_CHANNEL_1);
	Servo_Set_Angle(SERVO_INIT_ANGLE);
}


void Servo_Set_Angle(int16_t task_angle)
{
	if (task_angle < SERVO_MIN_ANGLE) task_angle = SERVO_MIN_ANGLE;
	if (task_angle > SERVO_MAX_ANGLE) task_angle = SERVO_MAX_ANGLE;
	
	uint16_t Pulse = 150+ (10* task_angle)/9;//-45度对应 100对应1ms  +45度对应200对应2ms
	
	__HAL_TIM_SET_COMPARE(&htim2, TIM_CHANNEL_1,Pulse);
}
