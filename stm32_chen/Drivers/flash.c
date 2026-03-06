#include "flash.h"
#include "common.h"


//  SPI FLASH 底层驱动

/**
 * @brief  使能片选（选中W25Q）
 */

void W25Q_CS_Enable(void)
{
	HAL_GPIO_WritePin(W25Q_CS_PORT, W25Q_CS_PIN,GPIO_PIN_RESET);
}
/**
 * @brief  禁用片选（取消选中W25Q）
 */
void W25Q_CS_Disable(void)
{
    HAL_GPIO_WritePin(W25Q_CS_PORT, W25Q_CS_PIN, GPIO_PIN_SET);
}
/**
 * @brief  写使能（W25Q擦除/写入前必须执行）
 */
void W25Q_WriteEnable(void)
{
    W25Q_CS_Enable();
    uint8_t cmd = W25Q_WRITE_ENABLE;
    HAL_SPI_Transmit(&hspi2, &cmd, 1, HAL_MAX_DELAY);
    W25Q_CS_Disable();
}
/**
 * @brief  等待W25Q忙完成（擦除/写入耗时，必须等待）
 */
void W25Q_WaitBusy(void)
{
    uint8_t status = 0x01;
    W25Q_CS_Enable();
    uint8_t cmd = W25Q_READ_STATUS_REG1;
    HAL_SPI_Transmit(&hspi2, &cmd, 1, HAL_MAX_DELAY);
    while (status & 0x01)
    {
        HAL_SPI_Receive(&hspi2, &status, 1, HAL_MAX_DELAY);
    }
    W25Q_CS_Disable();
}

/**
 * @brief  扇区擦除（4KB，地址必须是4096的整数倍）
 * @param  addr: 擦除起始地址（如0x000000）
 */
void W25Q_SectorErase(uint32_t addr)
{
    W25Q_WriteEnable();
    W25Q_WaitBusy();

    W25Q_CS_Enable();
    uint8_t buf[4] = {W25Q_SECTOR_ERASE, (addr>>16)&0xFF, (addr>>8)&0xFF, addr&0xFF};
    HAL_SPI_Transmit(&hspi2, buf, 4, HAL_MAX_DELAY);
    W25Q_CS_Disable();

    W25Q_WaitBusy(); // 等待扇区擦除完成（约几十ms）
}

/**
 * @brief  整片擦除（耗时久，约几秒）
 */
void W25Q_ChipErase(void)
{
    W25Q_WriteEnable();
    W25Q_WaitBusy();

    W25Q_CS_Enable();
    uint8_t cmd = W25Q_CHIP_ERASE;
    HAL_SPI_Transmit(&hspi2, &cmd, 1, HAL_MAX_DELAY);
    W25Q_CS_Disable();

    W25Q_WaitBusy(); // 等待整片擦除完成（约数秒）
}

/**
 * @brief  按地址写单个字节
 * @param  addr: 写入地址
 * @param  data: 写入字节
 */
void W25Q_WriteByte(uint32_t addr, uint8_t data)
{
    W25Q_WriteEnable();
    W25Q_WaitBusy();

    W25Q_CS_Enable();
    uint8_t buf[4] = {W25Q_PAGE_PROGRAM, (addr>>16)&0xFF, (addr>>8)&0xFF, addr&0xFF};
    HAL_SPI_Transmit(&hspi2, buf, 4, HAL_MAX_DELAY);
    HAL_SPI_Transmit(&hspi2, &data, 1, HAL_MAX_DELAY);
    W25Q_CS_Disable();

    W25Q_WaitBusy();
}

/**
 * @brief  按地址写数据（支持连续存储，自动处理分页）
 * @param  addr: 起始地址
 * @param  data: 数据缓冲区
 * @param  len: 数据长度
 */
void W25Q_WriteData(uint32_t addr, uint8_t *data, uint16_t len)
{
    uint16_t page_remain = 256 - (addr % 256); // 剩余页空间
    uint16_t write_len = 0;

    while (len > 0)
    {
        write_len = (len < page_remain) ? len : page_remain;
        W25Q_WriteEnable();
        W25Q_WaitBusy();

        W25Q_CS_Enable();
        uint8_t buf[4] = {W25Q_PAGE_PROGRAM, (addr>>16)&0xFF, (addr>>8)&0xFF, addr&0xFF};
        HAL_SPI_Transmit(&hspi2, buf, 4, HAL_MAX_DELAY);
        HAL_SPI_Transmit(&hspi2, data, write_len, HAL_MAX_DELAY);
        W25Q_CS_Disable();

        W25Q_WaitBusy();
        addr += write_len;
        data += write_len;
        len -= write_len;
        page_remain = 256; // 后续页满256字节
    }
}

/**
 * @brief  按地址读数据（支持连续读取）
 * @param  addr: 起始地址
 * @param  buf: 接收缓冲区
 * @param  len: 读取长度
 */
void W25Q_ReadData(uint32_t addr, uint8_t *buf, uint16_t len)
{
    W25Q_CS_Enable();
    uint8_t cmd[4] = {W25Q_READ_DATA, (addr>>16)&0xFF, (addr>>8)&0xFF, addr&0xFF};
    HAL_SPI_Transmit(&hspi2, cmd, 4, HAL_MAX_DELAY);
    HAL_SPI_Receive(&hspi2, buf, len, HAL_MAX_DELAY);
    W25Q_CS_Disable();
}
