#include "TFTLCD.h"
#include "TFTLCD_Data.h"
#include "W25Q64.h"

uint16_t Buffer_Array[1152];//一行数据的缓冲数组 存入的是16位颜色数据
uint16_t Background = BLUE;

#define LCD_Port_Data 			GPIOA   // 数据线端口定义
#define LCD_Port_Control 		GPIOB   // 控制线端口定义
#define Hardware_SPIx  			SPI1
#define DMAx					DMA1
#define DMA_Channel  	DMA1_Channel3
#define DMA_TCIF_FLAG DMA1_FLAG_TC3
#define LCD_RES							GPIO_Pin_0   // 复位引脚
#define LCD_DC							GPIO_Pin_1   // 数据/命令选择引脚
#define LCD_CS							GPIO_Pin_10   // 片选引脚
#define LCD_BLK							GPIO_Pin_11    // 背光控制引脚


#define PIN_NUM(PIN)   (__builtin_ctz(PIN))

#define LCD_L_RES						GPIOB->BSRR =(1<<(PIN_NUM(LCD_RES)+16))
#define LCD_L_DC						GPIOB->BSRR =(1<<(PIN_NUM(LCD_DC)+16))
#define LCD_L_CS						GPIOB->BSRR =(1<<(PIN_NUM(LCD_CS)+16))
#define LCD_L_BLK						GPIOB->BSRR =(1<<(PIN_NUM(LCD_BLK)+16))

#define LCD_H_RES						GPIOB->BSRR =(1<<PIN_NUM(LCD_RES))
#define LCD_H_DC						GPIOB->BSRR =(1<<PIN_NUM(LCD_DC))
#define LCD_H_CS						GPIOB->BSRR =(1<<PIN_NUM(LCD_CS))
#define LCD_H_BLK						GPIOB->BSRR =(1<<PIN_NUM(LCD_BLK))


Font_Size Font_Size_6x8  = {6, 8, 6}; // ASCII
Font_Size Font_Size_8x16 = {8, 16, 16}; // ASCII
Font_Size Font_Size_12x24 = {12, 24, 36}; // ASCII

Font_Size Font_Size_16x16 = {16, 16, 0,32,0x00000000+0X4680}; // 中文
Font_Size Font_Size_24x24 = {24, 24, 0,72,0x00045080+0X9EA0}; // 中文
Font_Size Font_Size_32x32 = {32, 32, 0,128,0x000E05A0+0X11A00}; // 中文

void TFTLCD_SPI_Init(void)
{
	RCC->APB2ENR |=1<<2;//开启GPIOA时钟
	RCC->APB2ENR |=1<<3;//开启GPIOB时钟
	RCC->APB2ENR |=1<<12;//开始SPI1时钟
	RCC->AHBENR  |=1<<0;//开启DMA1时钟
	
	//设置模式与速度
	LCD_Port_Data->CRL &=0X0F0FFFFF;//PA5和PA7清0
	LCD_Port_Data->CRL |=0XB0B00000;//PA5和PA7设置为复用推挽输出 速度为50MHZ;
	
	LCD_Port_Control->CRL &=0XFFFFFF00;//PB0和PB1清0
	LCD_Port_Control->CRL |=0X00000033;//PB0和PB1设置为推挽输出 速度为50MHZ;
	
	LCD_Port_Control->CRH &=0XFFFF00FF;//PB10和PB11清0
	LCD_Port_Control->CRH |=0X00003300;//PB10和PB11设置为推挽输出 速度为50MHZ;
	
	Hardware_SPIx->CR1=0XC344;//配置SPI,并使能
	
	Hardware_SPIx->CR2=0X02;//开始SPI的发送缓冲区DMA
	
	DMA_Channel->CPAR=(uint32_t)&SPI1->DR;
	DMA_Channel->CMAR=(uint32_t)Buffer_Array;	
	DMA_Channel->CCR=0X3591; //配置DMA1_3,使能
	
	LCD_H_CS;
}

void TFTLCD_SPI_SendByte(uint16_t Byte)
{
	while((Hardware_SPIx->SR &(1<<1)) == 0);
	Hardware_SPIx->DR=Byte;
	while (Hardware_SPIx->SR & (1 << 7));    	
}

void SPI_Set_8Bits(void)
{
    Hardware_SPIx->CR1 &= ~(1 << 6);  // 清除 SPE (bit6)
    Hardware_SPIx->CR1 &= ~(1 << 11);
    Hardware_SPIx->CR1 |= (1 << 6);   // 置位 SPE
}

void SPI_Set_16Bits(void)
{
    Hardware_SPIx->CR1 &= ~(1 << 6);
    Hardware_SPIx->CR1 |= (1 << 11);
    Hardware_SPIx->CR1 |= (1 << 6);
}

void TFTLCD_W_Command(uint8_t Command)
{
	SPI_Set_8Bits();
	LCD_L_CS;
	LCD_L_DC;
	TFTLCD_SPI_SendByte(Command);
	LCD_H_CS;
}

void TFTLCD_W_8Bits_Data(uint8_t Data)
{
	LCD_L_CS;
	LCD_H_DC;
	TFTLCD_SPI_SendByte(Data);
	LCD_H_CS;	
}

void TFTLCD_Reset(void)
{
	LCD_L_RES;
	Delay_us(50);
	LCD_H_RES;
	Delay_us(50);	
	
	TFTLCD_W_Command(0X01);//复位
	Delay_ms(120);          // 等待复位完成，120ms以上	
}

void TFTLCD_SetBLK(BitAction State)
{
    if (State == Bit_SET) 
	{
        LCD_H_BLK;  // 背光引脚拉高，背光开启
    } 
	else 
	{
        LCD_L_BLK;  // 背光引脚拉低，背光关闭
    }
}

void TFTLCD_Set_Coordinate(uint16_t X0, uint16_t Y0, uint16_t X1, uint16_t Y1)
{
    // 设置列起止地址，高8位先发，低8位后发
    TFTLCD_W_Command(0x2A); // 列地址设置命令
    TFTLCD_W_8Bits_Data(X0 >> 8);
    TFTLCD_W_8Bits_Data(X0 & 0xFF);
    TFTLCD_W_8Bits_Data(X1 >> 8);
    TFTLCD_W_8Bits_Data(X1 & 0xFF);

    // 设置行起止地址，高8位先发，低8位后发
    TFTLCD_W_Command(0x2B); // 行地址设置命令
    TFTLCD_W_8Bits_Data(Y0 >> 8);
    TFTLCD_W_8Bits_Data(Y0 & 0xFF);
    TFTLCD_W_8Bits_Data(Y1 >> 8);
    TFTLCD_W_8Bits_Data(Y1 & 0xFF);

    // 写内存命令，后续发送的像素数据将写入该区域
    TFTLCD_W_Command(0x2C);
}

void DMA_Transfer(uint16_t Count)
{
    // 已经在外层设置 16 位模式
    DMA_Channel->CCR &= ~1;        // 关闭 DMA 通道
    DMA_Channel->CNDTR = Count;    // 要发送的 16 位数据个数
    DMA_Channel->CCR |= 1;         // 启动 DMA

    // 等待 DMA 完成
    while ((DMAx->ISR & 0X0200) == 0);
    DMAx->IFCR |= 0X0200;           // 清除 DMA 完成标志

    // ★ 等 SPI 完全空闲，确保最后一个像素发出
    while (SPI1->SR & SPI_SR_BSY);
}

void TFTLCD_ClearAreas(uint16_t X0, uint16_t Y0, uint16_t X1, uint16_t Y1, uint16_t Color)
{
    TFTLCD_Set_Coordinate(X0, Y0, X1, Y1);
		SPI_Set_16Bits();
		LCD_L_CS;
		LCD_H_DC;

    for(uint16_t j = 0; j < Y1 - Y0+1; j++)
    {
        for(uint16_t i = 0; i < X1 - X0+1; i++)
        {
            Buffer_Array[i] = Color;
        }
        DMA_Transfer(X1-X0+1); 
    }
		LCD_H_CS;
}

void TFTLCD_Init(uint16_t Color)
{
	//1. SPI初始化
	TFTLCD_SPI_Init();           // 初始化GPIO，配置软件SPI引脚
	TFTLCD_Reset();         		// 硬件复位LCD

	// 2. 门廊设置（Porch Control），调整时序参数，推荐值
	TFTLCD_W_Command(0xB2);
	TFTLCD_W_8Bits_Data(0x0C);  // 后门廊设置正常模式，最小0x01
	TFTLCD_W_8Bits_Data(0x0C);  // 前门廊设置正常模式，最小0x01
	TFTLCD_W_8Bits_Data(0x00);  // 使能单独门廊控制								//**
	TFTLCD_W_8Bits_Data(0x33);  // 后门廊空闲模式，最小0x01
	TFTLCD_W_8Bits_Data(0x33);  // 前门廊空闲模式，最小0x01

	// 3. 门控制，控制电压驱动
	TFTLCD_W_Command(0xB7);
	TFTLCD_W_8Bits_Data(0x35);  // 平均功耗设置，0x11为低功耗

	// 4. VCOM 电压设置，影响屏幕亮度和对比度
	TFTLCD_W_Command(0xBB);
	TFTLCD_W_8Bits_Data(0x28);  // 合理范围一般为0x20左右

	// 5. 电源控制
	TFTLCD_W_Command(0xC0);
	TFTLCD_W_8Bits_Data(0x2C);  // 默认设置即可

	// 6. VDV、VRH控制，电压相关配置
	TFTLCD_W_Command(0xC2);
	TFTLCD_W_8Bits_Data(0x01);
	TFTLCD_W_Command(0xC3);
	TFTLCD_W_8Bits_Data(0x0B);
	TFTLCD_W_Command(0xC4);
	TFTLCD_W_8Bits_Data(0x20);

	// 7. 帧率控制，数值越大刷新越快，但功耗也增加
	TFTLCD_W_Command(0xC6);
	TFTLCD_W_8Bits_Data(0x0F);  // 可调大至0x3F，画面更流畅

	// 8. 电压控制补充设置	
	TFTLCD_W_Command(0xD0);
	TFTLCD_W_8Bits_Data(0xA4);  // 电压源与 Gamma 电压的控制
	TFTLCD_W_8Bits_Data(0xA1);     // VCOM 电压放大器控制

	// 9. 显存扫描方向设置，0x00为默认竖屏RGB顺序
	TFTLCD_W_Command(0x36);					//0X00 正常竖屏	//0XC0	竖屏翻转
	TFTLCD_W_8Bits_Data(Direction);			//0X60 横屏		//0XA0	横屏翻转	0X08 BGR顺序

	// 10. 像素格式设置，0x05表示16位RGB565颜色模式
	TFTLCD_W_Command(0x3A);
	TFTLCD_W_8Bits_Data(0x05);
	
	// 11. 正反色设置
	TFTLCD_W_Command(0X21);

// 13. 正伽马曲线设置
	TFTLCD_W_Command(0xE0);
	TFTLCD_W_8Bits_Data(0xD0);
	TFTLCD_W_8Bits_Data(0x01);
	TFTLCD_W_8Bits_Data(0x08);
	TFTLCD_W_8Bits_Data(0x0F);
	TFTLCD_W_8Bits_Data(0x11);
	TFTLCD_W_8Bits_Data(0x2A);
	TFTLCD_W_8Bits_Data(0x36);
	TFTLCD_W_8Bits_Data(0x55);
	TFTLCD_W_8Bits_Data(0x44);
	TFTLCD_W_8Bits_Data(0x3A);
	TFTLCD_W_8Bits_Data(0x0B);
	TFTLCD_W_8Bits_Data(0x06);
	TFTLCD_W_8Bits_Data(0x11);
	TFTLCD_W_8Bits_Data(0x20);


// 14. 负伽马曲线设置
	TFTLCD_W_Command(0xE1);
	TFTLCD_W_8Bits_Data(0xD0);
	TFTLCD_W_8Bits_Data(0x02);
	TFTLCD_W_8Bits_Data(0x07);
	TFTLCD_W_8Bits_Data(0x0A);
	TFTLCD_W_8Bits_Data(0x0B);
	TFTLCD_W_8Bits_Data(0x18);
	TFTLCD_W_8Bits_Data(0x34);
	TFTLCD_W_8Bits_Data(0x43);
	TFTLCD_W_8Bits_Data(0x4A);
	TFTLCD_W_8Bits_Data(0x2B);
	TFTLCD_W_8Bits_Data(0x1B);
	TFTLCD_W_8Bits_Data(0x1C);
	TFTLCD_W_8Bits_Data(0x22);
	TFTLCD_W_8Bits_Data(0x1F);
	TFTLCD_W_8Bits_Data(0x29);
	
	// 1. 退出睡眠模式
	TFTLCD_W_Command(0x11);
	Delay_ms(120);          // 退出睡眠需延时，等待内部稳定

	// 15. 打开显示（显示开命令）
	TFTLCD_W_Command(0x29);//0X28为关闭显示器
	Delay_ms(20);
	
	TFTLCD_SetBLK(Bit_SET); // 打开背光
	Delay_ms(50);           // 等待背光稳定
	
	TFTLCD_ClearAreas(0,0,LCD_Length,LCD_Width,Color);
}

void TFTLCD_ShowChar(uint16_t X,uint16_t Y,char Char,Font_Size *FontSize,uint16_t Color_Penceil )
{	
	TFTLCD_ClearAreas(X,Y,X+FontSize->Font_Width-1,Y+FontSize->Font_Height-1,Background);
	uint16_t *Buf = Buffer_Array;
	uint8_t Font_Index= Char - ' ';
	
    SPI_Set_16Bits(); 
    LCD_L_CS;         
    LCD_H_DC;         
	
	if(FontSize==&Font_Size_6x8)
	{
		const uint8_t *Font_Ptr = Font_6x8[Font_Index];
		for(uint8_t i=0;i<8;i++)
		{
			for(uint8_t j=0;j<6;j++)
			{
				*Buf++ = (Font_Ptr[j] & (1<<i)) ? Color_Penceil :Background;
			}
		}
		DMA_Transfer(48);
	}
	
	if(FontSize==&Font_Size_8x16)
	{
		const uint8_t *Font_Ptr = Font_8x16[Font_Index];
		for(uint8_t i=0;i<16;i++)
		{
			uint8_t Bites = Font_Ptr[i];
			for(uint8_t j=0;j<8;j++)
			{
				*Buf++ = (Bites & (1<<j)) ? Color_Penceil :Background;
			}
		}
		DMA_Transfer(128);
	}
	
	if(FontSize==&Font_Size_12x24)
	{
		const uint8_t *Font_Ptr = Font_12x24[Font_Index];
		for (uint8_t block = 0; block < 3; block++)          
		{
				for (uint8_t i = 0; i < 8; i++)           
				{
						for (uint8_t j = 0; j < 12; j++)       
						{
								uint8_t data = Font_Ptr[block * 12 + j];
								*Buf++ = (data & (1 << i)) ? Color_Penceil : Background;
						}
				}
		}
		DMA_Transfer(288);
	}
	LCD_H_CS;
}
#ifdef Font_of_W25Q64
void TFTLCD_ShowChinese_GB2312(uint16_t X,uint16_t Y,Font_Size *FontSize,char *buff,uint16_t Color_Pencil, uint16_t Background)
{
	uint8_t Buff[128]={0};
	uint32_t BaseAdd=0+FontSize->Font_Offset_CN;
	uint32_t Address=0;
	uint8_t MSB=(uint8_t)buff[0];
	uint8_t LSB=(uint8_t)buff[1];

	TFTLCD_Set_Coordinate(X,Y,X+FontSize->Font_Width-1,Y+FontSize->Font_Height-1);
	
	if (MSB >= 0xA1 && MSB <= 0xA9 && LSB >= 0xA1)
			Address = ((MSB - 0xA1) * 94 + (LSB - 0xA1)) * FontSize->Font_Num_CN + BaseAdd;
	else if (MSB >= 0xB0 && MSB <= 0xF7 && LSB >= 0xA1)
			Address = ((MSB - 0xB0) * 94 + (LSB - 0xA1) + 846) * FontSize->Font_Num_CN + BaseAdd;

	W25Q64_ReadData(Address,Buff,FontSize->Font_Num_CN);	
	
    SPI_Set_16Bits(); 
    LCD_L_CS;         
    LCD_H_DC;         
	
	for(uint8_t i=0;i<FontSize->Font_Num_CN;i++)
	{
		for(uint8_t j=0;j<8;j++)
		{
			if(Buff[i]&(0X80>>j))
			{	
//				ST7789_W_8Bits_Data(Color_Pencil>>8);
//				ST7789_W_8Bits_Data(Color_Pencil);
					Buffer_Array[8*i+j]	=Color_Pencil;
			}			
			else
			{
//				ST7789_W_8Bits_Data(Background>>8);
//				ST7789_W_8Bits_Data(Background);
					Buffer_Array[8*i+j]	=Background;				
			}	
		}
	}
		DMA_Transfer(FontSize->Font_Num_CN*8);

    LCD_H_CS;         
}
#endif
void TFTLCD_ShowString(uint16_t X, uint16_t Y, Font_Size *FontSize, char *String, uint16_t Color_Pencil)
{
    uint16_t i = 0;
    char SingleChar[5];
    uint8_t CharLength = 0;
    Font_Size *CurFontSize;
//		static uint16_t PreX=0;
    while (String[i] != '\0') // 遍历字符串
    {
        CurFontSize = FontSize; // 重置为传入字体大小

#if defined TFTLCD_CHARSET_UTF8
        // UTF-8编码提取单字符
        if ((String[i] & 0x80) == 0x00)           // 1字节字符
        {
            CharLength = 1;
            SingleChar[0] = String[i++];
            SingleChar[1] = '\0';
        }
        else if ((String[i] & 0xE0) == 0xC0)      // 2字节字符
        {
            CharLength = 2;
            SingleChar[0] = String[i++];
            if (String[i] == '\0') break;
            SingleChar[1] = String[i++];
            SingleChar[2] = '\0';
        }
        else if ((String[i] & 0xF0) == 0xE0)      // 3字节字符
        {
            CharLength = 3;
            SingleChar[0] = String[i++];
            if (String[i] == '\0') break;
            SingleChar[1] = String[i++];
            if (String[i] == '\0') break;
            SingleChar[2] = String[i++];
            SingleChar[3] = '\0';
        }
        else if ((String[i] & 0xF8) == 0xF0)      // 4字节字符
        {
            CharLength = 4;
            SingleChar[0] = String[i++];
            if (String[i] == '\0') break;
            SingleChar[1] = String[i++];
            if (String[i] == '\0') break;
            SingleChar[2] = String[i++];
            if (String[i] == '\0') break;
            SingleChar[3] = String[i++];
            SingleChar[4] = '\0';
        }
        else
        {
            i++; // 非法字节跳过
            continue;
        }


#elif defined TFTLCD_CHARSET_GB2312
        // GB2312编码提取单字符
        if ((String[i] & 0x80) == 0x00)           // 1字节字符
        {
            CharLength = 1;
            SingleChar[0] = String[i++];
            SingleChar[1] = '\0';
        }
        else                                      // 2字节字符
        {
            CharLength = 2;
            SingleChar[0] = String[i++];
            if (String[i] == '\0') break;
            SingleChar[1] = String[i++];
            SingleChar[2] = '\0';
        }
#endif

        // 根据字符长度和字体切换处理
        if (CharLength == 1) // 单字节字符（ASCII）
        {
            // 单字节字符用小字号显示
            if (CurFontSize == &Font_Size_16x16) CurFontSize = &Font_Size_8x16;
            else if (CurFontSize == &Font_Size_24x24) CurFontSize = &Font_Size_12x24;
            else if (CurFontSize == &Font_Size_32x32) continue; // 32x32不显示半角字符
					
            TFTLCD_ShowChar(X, Y, SingleChar[0], CurFontSize, Color_Pencil);
            X += CurFontSize->Font_Width;
        }
        else // 多字节字符（汉字）
        {
            // 汉字用大字号显示
            if (CurFontSize == &Font_Size_8x16) CurFontSize = &Font_Size_16x16;
            else if (CurFontSize == &Font_Size_12x24) CurFontSize = &Font_Size_24x24;
					
#if defined Font_of_W25Q64				
						if(W25Q64_Init_Ready==1)
						{
							TFTLCD_ShowChinese_GB2312(X, Y, CurFontSize, SingleChar, Color_Pencil, Background);
							X += CurFontSize->Font_Width;						
						}					
#elif defined Font_of_TFTLCD_Data	
						uint16_t *Buf;
						uint16_t pIndex;						
					
            if (CurFontSize == &Font_Size_16x16)
            {
                for (pIndex = 0; strcmp(Font_CN_16x16[pIndex].Index, "") != 0; pIndex++)
                {
                    if (strcmp(Font_CN_16x16[pIndex].Index, SingleChar) == 0) break;
                }
                TFTLCD_ClearAreas(X, Y, X + 16 - 1, Y + 16 - 1, Background);

                Buf = Buffer_Array; // 重置缓冲指针
								
						    SPI_Set_16Bits(); 
								LCD_L_CS;         
								LCD_H_DC;         
		
                for (uint8_t j = 0; j < 32; j++)
                {
                    uint8_t Bites = Font_CN_16x16[pIndex].Data_16x16[j];
                    for (uint8_t i_bit = 0; i_bit < 8; i_bit++)
                    {
                        *Buf++ = (Bites & (1 << i_bit)) ? Color_Pencil : Background;
                    }
                }
                DMA_Transfer(256); // 16*16=256个像素
                X += 16;
            }
            else if (CurFontSize == &Font_Size_24x24)
            {
                for (pIndex = 0; strcmp(Font_CN_24x24[pIndex].Index, "") != 0; pIndex++)
                {
                    if (strcmp(Font_CN_24x24[pIndex].Index, SingleChar) == 0) break;
                }
                TFTLCD_ClearAreas(X, Y, X + 24 - 1, Y + 24 - 1, Background);

								SPI_Set_16Bits(); 
								LCD_L_CS;         
								LCD_H_DC;         

                Buf = Buffer_Array;
                for (uint8_t j = 0; j < 72; j++)
                {
                    uint8_t Bites = Font_CN_24x24[pIndex].Data_24x24[j];
                    for (uint8_t i_bit = 0; i_bit < 8; i_bit++)
                    {
                        *Buf++ = (Bites & (1 << i_bit)) ? Color_Pencil : Background;
                    }
                }
                DMA_Transfer(576); // 24*24=576像素
                X += 24;
            }
            else if (CurFontSize == &Font_Size_32x32)
            {
                for (pIndex = 0; strcmp(Font_CN_32x32[pIndex].Index, "") != 0; pIndex++)
                {
                    if (strcmp(Font_CN_32x32[pIndex].Index, SingleChar) == 0) break;
                }
                TFTLCD_ClearAreas(X, Y, X + 32 - 1, Y + 32 - 1, Background);

								SPI_Set_16Bits(); 
								LCD_L_CS;         
								LCD_H_DC;         

                Buf = Buffer_Array;
                for (uint8_t j = 0; j < 128; j++)
                {
                    uint8_t Bites = Font_CN_32x32[pIndex].Data_32x32[j];
                    for (uint8_t i_bit = 0; i_bit < 8; i_bit++)
                    {
                        *Buf++ = (Bites & (1 << i_bit)) ? Color_Pencil : Background;
                    }
                }
                DMA_Transfer(1024); // 32*32=1024像素
                X += 32;
            }
            else
            {
                // 字体大小不匹配，显示问号
                TFTLCD_ShowChar(X, Y, '?', CurFontSize, Color_Pencil);
                X += 6;
            }
						LCD_H_CS;              
#endif				
					}
//				if(X<PreX)
//				{
//					TFTLCD_ClearAreas(X,Y,PreX-1,Y+CurFontSize->Font_Height-1,Background);
//				}
//				PreX=X;
	}
}

void TFTLCD_Printf(uint16_t X, uint16_t Y, Font_Size *FontSize,uint16_t Color_Penceil,char *format, ...)
{
	char String[256];						//定义字符数组
	va_list arg;							//定义可变参数列表数据类型的变量arg
	va_start(arg, format);					//从format开始，接收参数列表到arg变量
	vsnprintf(String,sizeof(String),format, arg);			//使用vsprintf打印格式化字符串和参数列表到字符数组中
	va_end(arg);							//结束变量arg
	TFTLCD_ShowString(X, Y, FontSize,String, Color_Penceil);//OLED显示字符数组（字符串）
}

void TFTLCD_ShowImages(uint16_t X, uint16_t Y, uint16_t width, uint16_t height, const uint8_t *Images)
{
    TFTLCD_Set_Coordinate(X, Y, X + width - 1, Y + height - 1);

    SPI_Set_16Bits(); 

    LCD_L_CS;         
    LCD_H_DC;         

    for (uint16_t i = 0; i < height; i++)
    {
        
        for (uint16_t j = 0; j < width; j++)
        {
            uint32_t index = (i * width + j) * 2;
            Buffer_Array[j] = (Images[index] << 8) | Images[index + 1];
        }

        
        DMA_Transfer(width);
    }

    LCD_H_CS; 
}

void TFTLCD_ShowPoint(uint16_t X, uint16_t Y, uint16_t Color_Penceil)
{
		TFTLCD_Set_Coordinate(X,Y,X,Y);  
		TFTLCD_W_8Bits_Data(Color_Penceil>>8);
		TFTLCD_W_8Bits_Data(Color_Penceil);
}

void TFTLCD_ShowLine(uint16_t x0, uint16_t y0, uint16_t x1, uint16_t y1, uint16_t Color_Pencil)
{
	int dx = x1 - x0;
	int dy = y1 - y0;

	if (abs(dx) > abs(dy)) // 横向为主
	{
		if (x0 > x1) { uint16_t t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; } // 交换起点终点

		float k = (float)(y1 - y0) / (x1 - x0);
		for (uint16_t x = x0; x <= x1; x++) {
			uint16_t y = y0 + (uint16_t)((x - x0) * k);
			TFTLCD_ShowPoint(x, y, Color_Pencil);
		}
	}
	else // 纵向为主
	{
		if (y0 > y1) { uint16_t t = x0; x0 = x1; x1 = t; t = y0; y0 = y1; y1 = t; }

		float k = (float)(x1 - x0) / (y1 - y0);
		for (uint16_t y = y0; y <= y1; y++) {
			uint16_t x = x0 + (uint16_t)((y - y0) * k);
			TFTLCD_ShowPoint(x, y, Color_Pencil);
		}
	}
}

void TFTLCD_ShowRectangle(uint16_t x0, uint16_t y0, uint16_t Width, uint16_t Height, Shape Form,uint16_t Color_Pencil)
{
	if(Form==Solid)
	{
		for (uint16_t y = y0; y < y0 + Height; y++)
	{
		TFTLCD_ShowLine(x0, y, x0 + Width - 1, y, Color_Pencil);
	}	
	}
	else
	{		
		TFTLCD_ShowLine(x0,y0,x0+Width-1,y0,Color_Pencil);
		TFTLCD_ShowLine(x0,y0+Height-1,x0+Width-1,y0+Height-1,Color_Pencil);
		
		TFTLCD_ShowLine(x0,y0,x0,y0+Height-1,Color_Pencil);
		TFTLCD_ShowLine(x0+Width-1,y0,x0+Width-1,y0+Height-1,Color_Pencil);
	}
}

void TFTLCD_ShowCircle(int16_t x0, int16_t y0, int16_t Radius,Shape Form, uint16_t Color_Pencil)
{	
	if(Form==Solid)
	{
	for(int16_t x=x0-Radius;x<x0+Radius;x++)
	{
		for(int16_t y=y0-Radius;y<y0+Radius;y++)
		{
			if(((x-x0)*(x-x0)+(y-y0)*(y-y0))<=(Radius*Radius))
			{
				TFTLCD_ShowPoint(x,y,Color_Pencil);
			}
		}
	}		
	}
else
{
	for (int16_t y = y0 - Radius; y <= y0 + Radius; y++)
	{
		for (int16_t x = x0 - Radius; x <= x0 + Radius; x++)
		{
			int32_t d = (x - x0)*(x - x0) + (y - y0)*(y - y0);
			if (abs(d - Radius * Radius) <= Radius)  // 宽度为1的环
			{
				TFTLCD_ShowPoint(x, y, Color_Pencil);
			}
		}
	}	
}
}
