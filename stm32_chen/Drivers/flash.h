#ifndef __FLASH_H
#define __FLASH_H

#include "stm32f1xx_hal.h"
#include "main.h"
extern SPI_HandleTypeDef hspi2;
//  SPI Flash 基础定义
#define W25Q_CS_PIN GPIO_PIN_12
#define W25Q_CS_PORT GPIOB

// W25Q指令集
#define W25Q_WRITE_ENABLE     0x06
#define W25Q_WRITE_DISABLE    0x04
#define W25Q_READ_STATUS_REG1 0x05
#define W25Q_SECTOR_ERASE     0x20  // 扇区擦除（4KB）
#define W25Q_CHIP_ERASE       0xC7  // 整片擦除
#define W25Q_PAGE_PROGRAM     0x02  // 页写入（最大256字节）
#define W25Q_READ_DATA        0x03  // 读数据

//测距数据存储地址
#define DIST_STORE_ADDR 0x001000



void W25Q_CS_Enable(void);
void W25Q_CS_Disable(void);
void W25Q_WriteEnable(void);
void W25Q_WaitBusy(void);
void W25Q_SectorErase(uint32_t addr);
void W25Q_ChipErase(void);
void W25Q_WriteByte(uint32_t addr, uint8_t data);
void W25Q_WriteData(uint32_t addr, uint8_t *data, uint16_t len);
void W25Q_ReadData(uint32_t addr, uint8_t *buf, uint16_t len);

#endif
