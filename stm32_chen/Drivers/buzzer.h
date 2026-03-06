#ifndef __BUZZER_H
#define __BUZZER_H

#include "main.h"
#include "tim.h"

extern uint8_t beep_finish_flag;

void Buzzer_Init(void);
void Buzzer_TIM3_IRQHandler(void);

#endif
