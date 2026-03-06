#ifndef __SHELL_H
#define __SHELL_H

#include "main.h"
#include "usart.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#define RX_BUFFER_SIZE 128

// 全局标志，供 main.c 判断是否有新指令
extern uint8_t uart_rx_done;

void Shell_Init(void);
void UART_SendStr(UART_HandleTypeDef *huart, const char *str);
void UART_ParseFrame(void);
void Shell_UART_IRQHandler(void); // 处理 UART 接收中断


#endif
