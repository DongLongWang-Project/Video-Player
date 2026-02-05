#ifndef __TFTLCD_H 
#define __TFTLCD_H
#include "stm32f10x.h"  // STM32F10x系列设备头文件，包含寄存器定义等
#include "Delay.h"                     
#include "string.h"
#include <stdarg.h>
#include <stdio.h>
#include <math.h>
#include <stdlib.h>

extern const unsigned char gImage_qq[1152];
extern const uint8_t gImage[800];

//#define TFTLCD_CHARSET_UTF8
#define TFTLCD_CHARSET_GB2312
#define Font_of_TFTLCD_Data
//#define Font_of_W25Q64

typedef struct {
    uint8_t  Font_Width;   // 字宽
    uint8_t  Font_Height;  // 字高
    uint8_t  Font_Num_ASCII;     // 点阵数据总字节数
		uint8_t	 Font_Num_CN;
		uint32_t Font_Offset_CN;			 //字库偏移值
} Font_Size;


typedef struct
{
	char Index[3];
	uint8_t Data_16x16[32];
}CN_Font_16x16;

typedef struct
{
	char Index[3];
	uint8_t Data_24x24[72];
}CN_Font_24x24;


typedef struct
{
	char Index[3];
	uint8_t Data_32x32[128];
}CN_Font_32x32;

typedef enum
{
	 Solid=0,//实心
	 Hollow=1//空心
}Shape;

extern Font_Size Font_Size_6x8; 
extern Font_Size Font_Size_8x16;
extern Font_Size Font_Size_12x24;

extern Font_Size Font_Size_16x16;
extern Font_Size Font_Size_24x24;
extern Font_Size Font_Size_32x32;

extern 	const uint8_t Font_6x8[95][6];
extern 	const uint8_t Font_8x16[95][16];


extern	const CN_Font_16x16 Font_CN_16x16[];
extern	const CN_Font_24x24 Font_CN_24x24[];
extern	const CN_Font_32x32 Font_CN_32x32[];

//显示方向
#define Direction 0X00			//0X00 正常竖屏	//0XC0	竖屏翻转
														//0X60 横屏			//0XA0	横屏翻转			0X08 BGR顺序	

#if (Direction == 0x00) || (Direction == 0xC0)
// 竖屏或竖屏翻转
#define LCD_Width   320
#define LCD_Length  240

#elif (Direction == 0x60) || (Direction == 0xA0)
// 横屏或横屏翻转
#define LCD_Width   240
#define LCD_Length  320

#endif

// 常用颜色的RGB565编码宏定义
#define WHITE         	0xFFFF  // 白色
#define BLACK         	0x0000  // 黑色
#define BLUE         	 	0x001F  // 蓝色
#define BRED            0XF81F  // 粉红色调（红+蓝）
#define GRED 			 			0XFFE0  // 淡黄色调（绿+红）
#define GBLUE			 			0X07FF  // 淡青色调（绿+蓝）
#define RED           	0xF800  // 红色
#define MAGENTA       	0xF81F  // 品红色（红+蓝）
#define GREEN         	0x07E0  // 绿色
#define CYAN          	0x7FFF  // 青色（绿+蓝+白）
#define YELLOW        	0xFFE0  // 黄色（红+绿）
#define BROWN 			 		0XBC40  // 棕色
#define BRRED 			 		0XFC07  // 浅红色
#define GRAY  			 		0X8430  // 灰色



void TFTLCD_Init(uint16_t Color);
void TFTLCD_ClearAreas(uint16_t X0, uint16_t Y0, uint16_t X1, uint16_t Y1, uint16_t Color);

void TFTLCD_ShowChar(uint16_t X,uint16_t Y,char Char,Font_Size *FontSize,uint16_t Color_Penceil );
void TFTLCD_ShowString(uint16_t X,uint16_t Y,Font_Size *FontSize,char *String,uint16_t Color_Pencil);
void TFTLCD_Printf(uint16_t X, uint16_t Y, Font_Size *FontSize,uint16_t Color_Penceil,char *format, ...);
void TFTLCD_ShowImages(uint16_t X, uint16_t Y, uint16_t width, uint16_t height, const uint8_t *Images);

void TFTLCD_ShowPoint(uint16_t X, uint16_t Y, uint16_t Color_Penceil);
void TFTLCD_ShowLine(uint16_t X,uint16_t Y,uint16_t X1,uint16_t Y1,uint16_t Color_Penceil );
void TFTLCD_ShowRectangle(uint16_t x0, uint16_t y0, uint16_t Width, uint16_t Height, Shape Form,uint16_t Color_Pencil);
void TFTLCD_ShowCircle(int16_t x0, int16_t y0, int16_t Radius,Shape Form, uint16_t Color_Pencil);

#endif
