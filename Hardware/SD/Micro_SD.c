#include "Micro_SD.h"
/*
函数功能:		SPI初始化,SD卡的SPI初始化,使用的是SPI模式3
参数:				无	
返回值:			无
*/
void SD_MySPI_Init(void)
{
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB,ENABLE);
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_SPI2,ENABLE);	
	
	GPIO_InitTypeDef GPIO_InitStruct;
	
	GPIO_InitStruct.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_Out_PP;//片选,推挽输出
	GPIO_InitStruct.GPIO_Pin=SD_MySPI_CS;
	GPIO_Init(SD_GPIO_Port,&GPIO_InitStruct);
	
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_AF_PP;//时钟和MOSI 复用推挽
	GPIO_InitStruct.GPIO_Pin=SD_MySPI_SCL|SD_MySPI_MOSI;	
	GPIO_Init(SD_GPIO_Port,&GPIO_InitStruct);
	
	GPIO_InitStruct.GPIO_Pin=SD_MySPI_MISO;//MISO 浮空输入
	GPIO_InitStruct.GPIO_Mode=GPIO_Mode_IN_FLOATING;	
	GPIO_Init(SD_GPIO_Port,&GPIO_InitStruct);
	
	SPI_InitTypeDef SPI_InitStruct;
	
	SPI_InitStruct.SPI_BaudRatePrescaler=SPI_BaudRatePrescaler_256; 			
	SPI_InitStruct.SPI_CPHA=SPI_CPHA_2Edge;//下降沿写数据、
	SPI_InitStruct.SPI_CPOL=SPI_CPOL_High;//时钟的上升沿读数据
	SPI_InitStruct.SPI_CRCPolynomial=7;
	SPI_InitStruct.SPI_DataSize=SPI_DataSize_8b;
	SPI_InitStruct.SPI_Direction=SPI_Direction_2Lines_FullDuplex;//2线全双工
	SPI_InitStruct.SPI_FirstBit=SPI_FirstBit_MSB;//高位在前
	SPI_InitStruct.SPI_Mode=SPI_Mode_Master;//主机
	SPI_InitStruct.SPI_NSS=SPI_NSS_Soft;//cs软件控制
	
	SPI_Init(SD_SPI,&SPI_InitStruct);
	
	SPI_Cmd(SD_SPI,ENABLE);

	SD_CS_H;
	
}

void SD_SPI_SetSpeed(uint16_t Division)
{
    SPI_Cmd(SD_SPI, DISABLE);                  // 先关闭 SPI
    SD_SPI->CR1 &= ~(0x7 << 3);                // 清除 BR[2:0] 位
    SD_SPI->CR1 |= (Division & 0x07) << 3;     // 设置新的分频
    SPI_Cmd(SD_SPI, ENABLE);                   // 重新使能 SPI
}

void DMA_SPI_Tx_Init(const uint8_t *buff,uint16_t Length)
{
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1,ENABLE);
	DMA_InitTypeDef DMA_InitStruct;
	
	DMA_InitStruct.DMA_BufferSize=Length;
	DMA_InitStruct.DMA_DIR=DMA_DIR_PeripheralDST;//向外设送数据 buff--->spi_DR
	DMA_InitStruct.DMA_M2M=DMA_M2M_Disable;
	
	DMA_InitStruct.DMA_MemoryBaseAddr=(uint32_t)buff;
	DMA_InitStruct.DMA_MemoryDataSize=DMA_MemoryDataSize_Byte;
	DMA_InitStruct.DMA_MemoryInc=DMA_MemoryInc_Enable;
	
	DMA_InitStruct.DMA_Mode=DMA_Mode_Normal;
	
	DMA_InitStruct.DMA_PeripheralBaseAddr=(uint32_t)&SD_SPI->DR;
	DMA_InitStruct.DMA_PeripheralDataSize=DMA_PeripheralDataSize_Byte;
	DMA_InitStruct.DMA_PeripheralInc=DMA_PeripheralInc_Disable;
	
	DMA_InitStruct.DMA_Priority=DMA_Priority_High;
	DMA_Init(DMA1_Channel5,&DMA_InitStruct);
}

void DMA_SPI_Rx_Init(uint8_t *buff,uint16_t Length)
{
	RCC_AHBPeriphClockCmd(RCC_AHBPeriph_DMA1,ENABLE);
	DMA_InitTypeDef DMA_InitStruct;
	
	DMA_InitStruct.DMA_BufferSize=Length;
	DMA_InitStruct.DMA_DIR=DMA_DIR_PeripheralSRC;//从外设拿数据 SPI->DR---->Buff
	DMA_InitStruct.DMA_M2M=DMA_M2M_Disable;
	
	DMA_InitStruct.DMA_MemoryBaseAddr=(uint32_t)buff;
	DMA_InitStruct.DMA_MemoryDataSize=DMA_MemoryDataSize_Byte;
	DMA_InitStruct.DMA_MemoryInc=DMA_MemoryInc_Enable;
	
	DMA_InitStruct.DMA_Mode=DMA_Mode_Normal;
	
	DMA_InitStruct.DMA_PeripheralBaseAddr=(uint32_t)&SD_SPI->DR;
	DMA_InitStruct.DMA_PeripheralDataSize=DMA_PeripheralDataSize_Byte;
	DMA_InitStruct.DMA_PeripheralInc=DMA_PeripheralInc_Disable;
	
	DMA_InitStruct.DMA_Priority=DMA_Priority_High;
	DMA_Init(DMA1_Channel4,&DMA_InitStruct);
}

/*
函数功能:		SD_SPI开始,片选选中
参数:				无
返回值:			无
*/
void SD_SPI_Start(void)
{
	SD_CS_L;
}
/*
函数功能:		SD_SPI结束,取消片选,SD卡需要在发送一次无效数据0XFF
参数:				无
返回值:			无

*/
void SD_SPI_Stop(void)
{
	SD_CS_H;
	SD_SPI_SwapByte(0XFF);	
}

/*
函数功能:	SPI的交换数据
参数:			发送的字节
返回值:		接收到的字节
*/
uint8_t SD_SPI_SwapByte(uint8_t Byte)
{	
	while(SPI_I2S_GetFlagStatus(SD_SPI,SPI_I2S_FLAG_TXE)==RESET);
	SPI_I2S_SendData(SD_SPI,Byte);
	
	while(SPI_I2S_GetFlagStatus(SD_SPI,SPI_I2S_FLAG_RXNE)==RESET);
	return SPI_I2S_ReceiveData(SD_SPI);
}

void DMA_SPI_TxData(const uint8_t *TxBuff,uint16_t Length)
{
	uint16_t TimeOut=1000;
	DMA_SPI_Tx_Init(TxBuff,Length);
	DMA_ClearFlag(DMA1_FLAG_TC5);
	SPI_I2S_DMACmd(SD_SPI,SPI_I2S_DMAReq_Tx,ENABLE);//spi开启DMA使能
	DMA_Cmd(DMA1_Channel5,ENABLE);
	while(DMA_GetFlagStatus(DMA1_FLAG_TC5)==RESET)
	{
		if(--TimeOut==0)
		{
			break;
		}		
	}	
	DMA_Cmd(DMA1_Channel5,DISABLE);
	SPI_I2S_DMACmd(SD_SPI,SPI_I2S_DMAReq_Tx,DISABLE);
	DMA_ClearFlag(DMA1_FLAG_TC5);	
}

void DMA_SPI_RxData(uint8_t *RxBuff,uint16_t Length)
{
	uint16_t TimeOut=1000;
	DMA_SPI_Rx_Init(RxBuff,Length);
	DMA_ClearFlag(DMA1_FLAG_TC4);
	SPI_I2S_DMACmd(SD_SPI,SPI_I2S_DMAReq_Rx,ENABLE);//spi开启DMA使能
	DMA_Cmd(DMA1_Channel4,ENABLE);
	while(DMA_GetFlagStatus(DMA1_FLAG_TC4)==RESET)
	{
		if(--TimeOut==0)
		{
			break;
		}
	}
	DMA_Cmd(DMA1_Channel4,DISABLE);
	SPI_I2S_DMACmd(SD_SPI,SPI_I2S_DMAReq_Rx,DISABLE);
	DMA_ClearFlag(DMA1_FLAG_TC4);
}

void DMA_SPI_SwapData(uint8_t *TxBuff, uint8_t *RxBuff, uint16_t Length)
{
		DMA_SPI_Tx_Init(TxBuff,Length);
		DMA_SPI_Rx_Init(RxBuff,Length);

    DMA_Cmd(DMA1_Channel4, ENABLE); // RX channel
    DMA_Cmd(DMA1_Channel5, ENABLE); // TX channel

    DMA_ClearFlag(DMA1_FLAG_TC4);
    DMA_ClearFlag(DMA1_FLAG_TC5);
	
    SPI_I2S_DMACmd(SD_SPI, SPI_I2S_DMAReq_Tx, ENABLE);
    SPI_I2S_DMACmd(SD_SPI, SPI_I2S_DMAReq_Rx, ENABLE);

    // 等待传输完成（建议设置超时）
    while (!DMA_GetFlagStatus(DMA1_FLAG_TC4));
    while (!DMA_GetFlagStatus(DMA1_FLAG_TC5));

    DMA_Cmd(DMA1_Channel4, DISABLE);
    DMA_Cmd(DMA1_Channel5, DISABLE);
    SPI_I2S_DMACmd(SD_SPI, SPI_I2S_DMAReq_Tx, DISABLE);
    SPI_I2S_DMACmd(SD_SPI, SPI_I2S_DMAReq_Rx, DISABLE);

    DMA_ClearFlag(DMA1_FLAG_TC4);
    DMA_ClearFlag(DMA1_FLAG_TC5);
}

void DMA_SPI_ReadOnly(uint8_t *RxBuff, uint16_t Length)
{
    static uint8_t DummyTxBuf[512]; // 最长一次读 512 byte
    memset(DummyTxBuf, 0xFF, Length);
    DMA_SPI_SwapData(DummyTxBuf, RxBuff, Length);
}

/*
函数功能:向SD卡发送命令
参数1:	 CMD命令		 将要发送的命令 |0x40 发给SD卡。 示例: cmd | 0x40 命令是8位数据。
参数2:	 命令参数		 命令参数是32位数据，SPI每次发送8位，需要发送4次，先发送最高8位，依次再发送低位。
参数3:	 CRC冗余校验 CRC是8位数据
返回值:	 SD的回复
*/
uint8_t SD_SendCommand(uint8_t Cmd,uint32_t Arg,uint8_t crc)
{
	uint8_t Response;
	uint16_t WaitTime=200;
	
	SD_SPI_Stop();
	Delay_ms(1);
	SD_SPI_Start();
	
	SD_SPI_SwapByte(Cmd |0X40);	
	SD_SPI_SwapByte(Arg>>24);
	SD_SPI_SwapByte(Arg>>16);
	SD_SPI_SwapByte(Arg>>8);
	SD_SPI_SwapByte(Arg>>0);
	SD_SPI_SwapByte(crc);
	
	//如果发送的是CMD12命令(停止数据传输)，在发送CRC校验之后，需要再发送一个0xFF数据。	
	if(Cmd==SDCard_CMD12)
	{
		SD_SPI_SwapByte(0XFF);
	}
	//向SD卡发送0xFF数据，如果SD卡返回的数据最高位为0，就是表示SD卡响应完成，
	//否则就继续发送0xFF，再判断，直到SD卡响应成功。 
	//SD卡响应之后，完成一次命令发送，并将返回的数据当做返回值返回去。
	do
	{
		Response=SD_SPI_SwapByte(0XFF);
	}while((Response&0X80) && WaitTime--);

	return Response;
}

/*
函数功能:	SD卡的初始化
参数:			无
返回值:		State为0为高速卡,初始化成功
*/
uint8_t SDCard_Init(void)
{
	uint8_t Buf[4]={0};
	uint8_t State;
	
	SD_MySPI_Init();
	
	for(uint8_t i=0;i<10;i++)		SD_SPI_SwapByte(0XFF);//上电之后,先发80个电平跳变,
	do
	{
		State=SD_SendCommand(SDCard_CMD0,0,0X95);//卡复位命令		
	}while(State!=0X01);
//	发送只有V2.0版的SD卡才具有的命令CMD8，然后检测返回值: 
//	返回值若是0x01，则表示此卡为V2.0卡，	
		State=SD_SendCommand(SDCard_CMD8,0X1AA,0X87);//检测是否是2.0版本的SD卡
	for(uint8_t i=0;i<4;i++)
	{
		Buf[i]=SD_SPI_SwapByte(0XFF);
	}

//	然后再发送循环命令CMD55+CMD41，直到返回0x00，确定SD2.0卡初始化成功；	
		do
		{
			State=SD_SendCommand(SDCard_CMD55,0,0X01);
			State=SD_SendCommand(SDCard_CMD41,0X40000000,0X01);			
		}while(State);
//然后再发送CMD58命令，接收返回的OCR寄存器的数据，其中第31位用于判断V2.0的卡是否为SDHC类型
//若返回值不为0x01，则进一步判断是V1.0卡还是MMC卡：
//先发送循环命令CMD55+CMD41进行复位，如果复位不成功则考虑是MMC卡，如果复位成功，则为V1.0卡。
//在复位不成功的情况下，再使用CMD1进行复位，如果复位成功，则表明是MMC卡，如果复位不成功，则表示是无法识别的卡		
		
			if(SD_SendCommand(SDCard_CMD58,0,0X01)==0)
			{			
				for(uint8_t i=0;i<4;i++)
				{
					Buf[i]=SD_SPI_SwapByte(0XFF);
				}				
				if(Buf[0]&0X40)
				{
//OCR寄存器的第30位（CCS）指示了卡的类型是否为SDHC,此位为1则为SDHC,为0则为SDSC。
//OCR 寄存器，储存了卡的 VDD 电压轮廓图。					
					State=0;
				}
			}
	SD_SPI_Stop();
	SD_SPI_SetSpeed(2);
	return State;
}
/*
函数功能:向SD写一个数据包
参数1:	 CMD命令
参数2:	 要写的buf数组
返回值:	 无
*/
uint8_t SD_W_DataPack( uint8_t CMD, const uint8_t *buf)
{
//	uint32_t i=0;
	uint16_t TimeOut=500;
	uint8_t State=0;
//（1）等待SD卡忙状态 向SD卡发送一个0xFF数据，如果SD卡也原路返回0xFF就表示SD卡处于闲置状态。
	while(SD_SPI_SwapByte(0XFF)!=0XFF)
	{
		if(--TimeOut==0)
		{
			return 3;
		}		
	}
//（2）发送(开始传输)/(结束传输)的标志
//写一个扇区的情况下发送0xFE开始传输数据。 
//写多个扇区的情况下发送0xFC开始传输数据。 
//写多个扇区的情况下，连续发送数据完成之后，发送0xFD结束数据发送。	
	SD_SPI_SwapByte(CMD);
//（3）如果不是结束标志(0xFD)，就是表示发送的是正常的数据包，就进行循环发送512字节的数据。 
//注意: 每次发送数据包的单位是按扇区为单位的，也就是512字节，一包数据长度固定为512字节。	
	if(CMD!=0XFD)
	{
//		for(i=0;i<512;i++)
//		{
//			SD_SPI_SwapByte(buf[i]);		
//		}
		DMA_SPI_TxData(buf,512);
//(4）数据发送完之后，再接着发送0xFF忽略CRC校验（连续发送3个0xFF）		
		SD_SPI_SwapByte(0XFF);
		SD_SPI_SwapByte(0XFF);
		uint8_t Result=SD_SPI_SwapByte(0XFF);	
		
		if((Result& 0x1F) != 0x05)
		{
			State=1;//失败
		}	
		else
		{
			while(SD_SPI_SwapByte(0xFF) != 0xFF)
			{
				if (--TimeOut == 0)
				{
        State = 2; // 写完成超时
        break;
				}
			}
		}
	}
	return State;
}

/*
函数功能:	读SD的一个数据包
参数1:		长度
参数2:		存入buf数组里
返回值:		无
*/
uint8_t SD_ReadDataPack(uint32_t Length,uint8_t *buf)
{
//	uint32_t i=0;
	uint16_t TimeOut=200;
//（1）等待SD卡发回数据起始令牌0xFE 向SD卡发送0xFF，如果SD卡返回0xFE就表示等待成功。	
	while(SD_SPI_SwapByte(0XFF)!=0XFE)
	{
		if(--TimeOut==0)
		{
			return 1;
		}
	}
//（2）收到返回的数据起始令牌之后就可以连续读取数据了(接收的数量以传入的cnt为准)，读完数据发送两个伪CRC
//		for(i=0;i<Length;i++)
//		{
//			buf[i]=SD_SPI_SwapByte(0XFF);		
//		}
		DMA_SPI_ReadOnly(buf,Length);
		SD_SPI_SwapByte(0XFF);
		SD_SPI_SwapByte(0XFF);	
		
		return 0;
}

/*
函数功能:	获取SD的扇区大小
参数:			无
返回值:		扇区数
*/
uint32_t SD_GetSectorCount(void)
{
	uint8_t csd[16];
	uint32_t csize=0;
	uint32_t Capacity=0;
//（1）发送CMD9命令，读取CSD信息
//（2）连续接收16个字节数据包。(参考5.4小节)
//（3）取消片选,完成读取
//（4）判断是否是v2.0 SDHC高速卡。 使用读取的第一个字节数据csd[0]&0xC0判断是否等于0x40，如果等于0x40就是v2.0高速卡。
//（5）如果是v2.0 SDHC高速卡就按照以下公式计算得到扇区数量
	SD_SendCommand(SDCard_CMD9,0,0X01);
	SD_ReadDataPack(16,csd);
	if((csd[0] &0XC0)==0X40)
	{
		csize=csd[9]+(csd[8]<<8)+1;
		Capacity=csize<<10;
	}
	return Capacity;
}

/*
函数功能:	写入单个或多个数据
参数1:		要写的数据包buf
参数2:		要写的扇区位置
参数3:		要写的扇区数量
返回值:		无
*/
uint8_t SD_WriteData( const uint8_t *buf,uint32_t Sector,uint32_t Count)
{
	uint32_t i=0;
	uint8_t State=1;
//（1）发送CMD24命令，设置要写的扇区。（写单个扇区使用CMD24命令）
//（2）接着向SD卡写数据包	
	if(Count==1)
	{
		SD_SendCommand(SDCard_CMD24,Sector,0X01);
		if(SD_W_DataPack(0XFE,buf)==0)
		{
			State=0;
		}
	}
	else
	{
//（1）发送CMD55命令(正常应返回0x01)

//（2）发送CMD23命令(设置多扇区写入前预先擦除N个block)---写入的数量

//（3）发送CMD25命令，设置写入的扇区位置。(设置写多个扇区)

//（4）接着向SD卡写数据包		
		SD_SendCommand(SDCard_CMD55,0,0X01);
		
		SD_SendCommand(SDCard_CMD23,0,0X01);
		
		SD_SendCommand(SDCard_CMD25,Sector,0X01);
		
		for(i=0;i<Count;i++)
		{
			if(SD_W_DataPack(0XFC, buf)!=0)
			{
				break;
			}
			buf+=512;
		}
		
		if(SD_W_DataPack(0XFD,buf)==0)
		{
			State=0;
		}
	}
	SD_SPI_Stop();
	
	return State;
}
/*
函数功能:	读取多个数据
参数1:		读的数组存入buf
参数2:		要读的扇区起始位置
参数3:		要读的扇区数量
返回值:		无
*/
uint8_t SD_ReadData(uint8_t *buf,uint32_t Sector,uint32_t Count)
{
	uint32_t i=0;
	uint8_t State=1;
	if(Count==1)
	{
//（1）发送CM17命令，设置读取的扇区
//（2）接着进行接收SD卡返回的数据包。 每次固定接收512字节,以扇区为单位。
//（3）取消片选，完成数据读取 说明: 取消片选之后，需要再额外发送8个时钟信号，结束本次操作		
		SD_SendCommand(SDCard_CMD17,Sector,0X01);
		if(SD_ReadDataPack(512,buf)==0)
		{
			State=0;
		}			
	}	
	else
	{		
//（1）发送CMD18命令，设置读取的扇区(连续读多个扇区使用)
//（2）接着循环接收SD卡返回的数据包
//每次固定接收512字节,以扇区为单位。
//（3）发送CMD12指令，停止数据传输
//（4）取消片选，完成数据读取 说明: 取消片选之后，需要再额外发送8个时钟信号，结束本次操作。	
		SD_SendCommand(SDCard_CMD18,Sector,0X01);	
		for(i=0;i<Count;i++)
		{
			if(SD_ReadDataPack(512,buf)!=0)
			{
				State=1;
				break;
			}
			buf+=512;
		}
		SD_SendCommand(SDCard_CMD12,0,0X01);
		State=0;
	}	
	SD_SPI_Stop();
	
	return State;
}
