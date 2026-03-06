#ifndef __PID_H
#define __PID_H

#include "stm32f1xx_hal.h"
#include "main.h"

extern float pid_set;      
extern float pid_output; 

#define PID_KP 0.1f
#define PID_KI 0.001f
#define PID_KD 0.00f


float PID_Compute (float set, float now);

#endif
