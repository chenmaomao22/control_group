#include "buzzer.h"
#include "shell.h"

// 蜂鸣器相关
uint16_t tim3_total_cnt = 0;    // TIM3总中断计数（2.5ms/次）
uint8_t  freq_update_cnt = 0;   // 频率更新计数（每10ms更新1次）
uint16_t now_arr = 2499;        // 初始ARR=2499（400Hz）
uint8_t  beep_finish_flag = 0;  // 蜂鸣器1秒完成标志

void Buzzer_Init(void)
{
	HAL_TIM_Base_Start_IT(&htim3);
	HAL_TIM_PWM_Start(&htim3,TIM_CHANNEL_2);
}
void Buzzer_TIM3_IRQHandler(void)
{
	if(!beep_finish_flag)
  {
    tim3_total_cnt++;

    // 1秒 = 2.5ms * 400次
    if(tim3_total_cnt >= 400)
    {
      // 把 PA7 从复用PWM模式 → 强制改为普通推挽输出
      GPIO_InitTypeDef gpio_conf = {0};
      gpio_conf.Pin = GPIO_PIN_7;
      gpio_conf.Mode = GPIO_MODE_OUTPUT_PP;
      gpio_conf.Pull = GPIO_PULLUP;    // 上拉，保证高电平
      gpio_conf.Speed = GPIO_SPEED_FREQ_LOW;
      HAL_GPIO_Init(GPIOA, &gpio_conf);

      HAL_GPIO_WritePin(GPIOA, GPIO_PIN_7, GPIO_PIN_SET);
	  //标记蜂鸣器任务完成
	  beep_finish_flag = 1;
	  UART_SendStr(&huart2, "=== Talos Shell Ready ===\n");
      tim3_total_cnt = 0;
      freq_update_cnt = 0;
      return;
    }

    if(tim3_total_cnt % 4 == 0)
    {
      freq_update_cnt++;
      float t = freq_update_cnt * 0.01f;
      float f = 400.0f + 400.0f * t;
      uint16_t new_arr = (uint16_t)(1000000.0f / f) - 1;
      __HAL_TIM_SET_AUTORELOAD(&htim3, new_arr);
    }
  }
}	
