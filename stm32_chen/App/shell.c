#include "shell.h"
#include "servo.h"
#include "flash.h"
#include "pid.h"

// ========== 任务类型定义 ==========
typedef enum {
    TASK_NONE,        // 无任务
    TASK_DISTANCE,    // 功能1：单目测距（只存数据，不控舵机）
    TASK_ALIGN        // 功能2：标靶对正（控舵机）
} Task_TypeDef;
Task_TypeDef current_task = TASK_NONE; // 当前任务类型
// =======================================

//uart 接收缓冲区
uint8_t  uart_rx_buf[RX_BUFFER_SIZE];  // 接收缓冲区
uint8_t  uart_rx_idx = 0;              // 接收索引
uint8_t  uart_rx_done = 0;             // 一帧数据接收完成标志
uint16_t dist_store_idx = 0; // 存储索引，及累计存储条数

void Shell_Init()
{
	//启动接收中断
	HAL_UART_Receive_IT(&huart2, &uart_rx_buf[uart_rx_idx], 1);
}

void UART_SendStr(UART_HandleTypeDef *huart, const char *str)
{
	HAL_UART_Transmit(huart,(uint8_t *)str, strlen(str),HAL_MAX_DELAY);
}

void Shell_UART_IRQHandler(void)
{
	uint8_t ch = uart_rx_buf[uart_rx_idx];
		
	if (ch== '\n' || ch == '\r')
	{
		uart_rx_buf[uart_rx_idx] = '\0';
		uart_rx_done = 1;//接收完成标志
		uart_rx_idx = 0;
	}
	else
	{
		uart_rx_idx++;
		if(uart_rx_idx >= RX_BUFFER_SIZE)
		{
			uart_rx_idx = 0;
		}
	}
	HAL_UART_Receive_IT(&huart2,&uart_rx_buf[uart_rx_idx],1);
}

void UART_ParseFrame(void)
{
	if(!uart_rx_done) return;
	uart_rx_done = 0;
	char *frame = (char *)uart_rx_buf;//将原来的uint8_t 类型强制转为char *类型的，后续strstr strtok函数要用

	// ========== 解析任务启动指令 ==========
	// 1. 功能1启动指令（Python上位机功能1发送）
	if (strcmp(frame, "START_DIST") == 0)
	{
		current_task = TASK_DISTANCE; // 标记为功能1
		UART_SendStr(&huart2, "[talos] 功能1启动：单目测距（仅存储数据）\r\n");
		return;
	}
	// 2. 功能2启动指令（Python上位机功能2发送）
	else if (strcmp(frame, "START_ALIGN") == 0)
	{
		current_task = TASK_ALIGN; // 标记为功能2
		UART_SendStr(&huart2, "[talos] 功能2启动：标靶对正（PID控制舵机）\r\n");
		return;
	}
	// ===========================================
	
	if(strstr(frame,"DIST:")!=NULL)//接收测距，并保存
	{
		char *p = strtok(frame,":");
		p = strtok(NULL,",");
		if(p!=NULL)
		{
			char *ts_str = p;
			p = strtok(NULL,"\0");
			if(p!=NULL)
			{
				float dist = atof(p);
				
				char dist_buf[32] = {0};
				snprintf(dist_buf,sizeof(dist_buf),"%s,%.1f\n",ts_str,dist);
				uint16_t buf_len = strlen(dist_buf);
				//存储到spi flash
				uint32_t store_addr = DIST_STORE_ADDR + dist_store_idx*32;
				W25Q_WriteData(store_addr,(uint8_t*)dist_buf, buf_len);
				dist_store_idx++;
				UART_SendStr(&huart2,"[talos] DIST stored: ");
				UART_SendStr(&huart2,dist_buf);
			}
		}
	}
	
	else if(strstr(frame,"ERR")!= NULL)
	{
		char *p = strtok(frame , ":");
		p = strtok(NULL, "\0");
		if (p!= NULL)
		{
			float offset =atof(p);
			
			// ========== 区分任务类型 ==========
			if (current_task == TASK_ALIGN) // 仅功能2时执行PID+舵机
			{
				// PID计算舵机目标角度
				pid_output = PID_Compute(pid_set, offset); // set=0（偏移量目标为0）
				// 舵机角度限幅（MG90有效范围-45°+45°）
				int16_t servo_angle = (int16_t)pid_output;
				if (servo_angle > 45) servo_angle = 45;
				if (servo_angle < -45) servo_angle = -45;
				// 控制舵机转动
				Servo_Set_Angle(servo_angle);
				char buf[64];
				snprintf(buf, sizeof(buf), "[talos] PID: offset=%.1f, output=%d°\n", offset, servo_angle);
				UART_SendStr(&huart2,buf);
			}
			else if (current_task == TASK_DISTANCE) // 功能1时仅打印，不控舵机
			{
				char buf[64];
				snprintf(buf, sizeof(buf), "[talos] 功能1：偏移量=%.1f（不控舵机）\n", offset);
				UART_SendStr(&huart2,buf);
			}
			else // 无任务时提示
			{
				UART_SendStr(&huart2, "[talos] 无任务运行，忽略偏移量\n");
			}
			// ===========================================
		}
	}
	// ================== SPI Flash =================
   
    else if (strcmp(frame, "FLASH_EC") == 0)
    {
        // 整片擦除
        W25Q_ChipErase();
        UART_SendStr(&huart2, "Clear Done\n");
		dist_store_idx = 0;
        current_task = TASK_NONE; // 擦除后重置任务类型
    }
	
	else if (strcmp(frame, "FLASH_R_DIST") == 0)
	{
	    UART_SendStr(&huart2, "[Module4] Read stored distance data:\n");
	    UART_SendStr(&huart2, "-----------------------------\n");

	    uint32_t read_addr = DIST_STORE_ADDR;
	    uint8_t read_buf[32] = {0};
	    uint8_t data_count = 0;

	    for (int i = 0; i < 10; i++)
	    {
	        W25Q_ReadData(read_addr, read_buf, sizeof(read_buf) - 1);
	        read_buf[sizeof(read_buf) - 1] = '\0';

	        int valid_end = 0;
	        for (valid_end = 0; valid_end < sizeof(read_buf) - 1; valid_end++)
	        {
	            if (read_buf[valid_end] == 0xFF)
	            {
	                read_buf[valid_end] = '\0';
	                break;
	            }
	        }

	        // 判断是否为有效数据（不是全 0xFF）
	        int is_valid = 0;
	        for (int j = 0; j < valid_end; j++)
	        {
	            if (read_buf[j] != 0xFF && read_buf[j] != '\0')
	            {
	                is_valid = 1;
	                break;
	            }
	        }

	        if (is_valid)
	        {
	            data_count++;
	            char log_buf[64] = {0};
	            sprintf(log_buf, "[%d] %s\n", data_count, read_buf);
	            UART_SendStr(&huart2, log_buf);
	        }
	        else
	        {
	            break;
	        }

	        read_addr += 32;
	        memset(read_buf, 0, sizeof(read_buf));
	    }

	    if (data_count == 0)
	    {
	        UART_SendStr(&huart2, "[Module4] No distance data stored!\n");
	    }
	    else
	    {
	        char count_buf[32] = {0};
	        sprintf(count_buf, "[Module4] Total %d valid data\n", data_count);
	        UART_SendStr(&huart2, count_buf);
	    }
	    UART_SendStr(&huart2, "-----------------------------\n");
	}
	
    // 未知指令
    else
    {
        UART_SendStr(&huart2, "[Shell] Unknown frame: ");
        UART_SendStr(&huart2, frame);
        UART_SendStr(&huart2, "\n");
    }
}
