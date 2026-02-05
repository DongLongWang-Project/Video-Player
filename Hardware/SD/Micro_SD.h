#ifndef __MICRO_SD_H
#define __MICRO_SD_H
#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "string.h"

#define SD_GPIO_Port		GPIOB
#define SD_SPI					SPI2
#define SD_MySPI_CS			GPIO_Pin_12
#define SD_MySPI_SCL		GPIO_Pin_13
#define SD_MySPI_MOSI		GPIO_Pin_15
#define SD_MySPI_MISO		GPIO_Pin_14


#define SD_CS_H				SD_GPIO_Port->BSRR = (1<<12)
#define SD_CS_L				SD_GPIO_Port->BSRR = (1<<(12+16))



#define SDCard_CMD0    0       //卡复位
#define SDCard_CMD8    8       //命令8 ，SEND_IF_COND
#define SDCard_CMD9    9       //命令9 ，读CSD数据
#define SDCard_CMD12   12      //命令12，停止数据传输
#define SDCard_CMD13   16      //命令16，设置扇区大小 应返回0x00
#define SDCard_CMD17   17      //命令17，读扇区
#define SDCard_CMD18   18      //命令18，读多个扇区
#define SDCard_CMD23   23      //命令23，设置多扇区写入前预先擦除block
#define SDCard_CMD24   24      //命令24，写扇区
#define SDCard_CMD25   25      //命令25，写多个扇区
#define SDCard_CMD41   41      //命令41，应返回0x00
#define SDCard_CMD55   55      //命令55，应返回0x01
#define SDCard_CMD58   58      //命令58，读OCR信息

uint8_t SD_SPI_SwapByte(uint8_t Byte);
uint8_t SDCard_Init(void);
uint32_t SD_GetSectorCount(void);
uint8_t SD_WriteData( const uint8_t *buf,uint32_t Sector,uint32_t Count);
uint8_t SD_ReadData(uint8_t *buf,uint32_t Sector,uint32_t Count);

void SD_SPI_Start(void);
void SD_SPI_Stop(void);
#endif
