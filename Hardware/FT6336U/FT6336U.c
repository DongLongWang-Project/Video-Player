#include "FT6336U.h"
#include "TFTLCD.h"

#define  Slave_Adress 0X38

#define  FT_CMD_Write 	  0X70
#define  FT_CMD_Read  	  0X71

#define FT_Data_Port			GPIOB
#define FT_GPIO_SDA 			GPIO_Pin_7
#define FT_GPIO_SCL				GPIO_Pin_6

#define FT_Control_Port			GPIOA
#define FT_GPIO_INT				GPIO_Pin_4
#define FT_GPIO_RES				GPIO_Pin_3


uint8_t FT_Touch_Num=0;


TouchPoint_t Tp_Array[FT_Touch_NumMAX];

uint8_t FT_ID;

void FT6336U_I2C_Init(void)
{
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_I2C1,ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO,ENABLE);
	
	
	I2C_InitTypeDef  FT6336U_I2CStructure;
	GPIO_InitTypeDef FT_GPIO_InitStructure;
	NVIC_InitTypeDef FT_NVIC_InitStructure;
	EXTI_InitTypeDef FT_EXTI_InitStructure;
	
	
	FT_GPIO_InitStructure.GPIO_Mode=GPIO_Mode_AF_OD;
	FT_GPIO_InitStructure.GPIO_Pin=FT_GPIO_SDA|FT_GPIO_SCL;
	FT_GPIO_InitStructure.GPIO_Speed=GPIO_Speed_50MHz;
	GPIO_Init(FT_Data_Port,&FT_GPIO_InitStructure);

	FT_GPIO_InitStructure.GPIO_Pin=FT_GPIO_RES;
	FT_GPIO_InitStructure.GPIO_Mode=GPIO_Mode_Out_PP;
	GPIO_Init(FT_Control_Port,&FT_GPIO_InitStructure);
	
	FT_GPIO_InitStructure.GPIO_Pin=FT_GPIO_INT;
	FT_GPIO_InitStructure.GPIO_Mode=GPIO_Mode_IPU;
	GPIO_Init(FT_Control_Port,&FT_GPIO_InitStructure);

	FT6336U_I2CStructure.I2C_Ack=I2C_Ack_Enable;
	FT6336U_I2CStructure.I2C_AcknowledgedAddress=I2C_AcknowledgedAddress_7bit;
	FT6336U_I2CStructure.I2C_ClockSpeed=400000;
	FT6336U_I2CStructure.I2C_DutyCycle=I2C_DutyCycle_2;
	FT6336U_I2CStructure.I2C_Mode=I2C_Mode_I2C;
	FT6336U_I2CStructure.I2C_OwnAddress1=0X00;
	I2C_Init(I2C1,&FT6336U_I2CStructure);

	NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
	
	FT_EXTI_InitStructure.EXTI_Line=EXTI_Line4;
	FT_EXTI_InitStructure.EXTI_LineCmd=ENABLE;
	FT_EXTI_InitStructure.EXTI_Mode=EXTI_Mode_Interrupt;
	FT_EXTI_InitStructure.EXTI_Trigger=EXTI_Trigger_Falling;
	EXTI_Init(&FT_EXTI_InitStructure);
	
	FT_NVIC_InitStructure.NVIC_IRQChannel=EXTI4_IRQn;
	FT_NVIC_InitStructure.NVIC_IRQChannelCmd=ENABLE;
	FT_NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority=1;
	FT_NVIC_InitStructure.NVIC_IRQChannelSubPriority=1;
	
	NVIC_Init(&FT_NVIC_InitStructure);
	
	I2C_AcknowledgeConfig(I2C1,ENABLE);
	I2C_Cmd(I2C1, ENABLE);	
}

void FT_WriteReg(uint8_t Reg,uint8_t Data)
{
	I2C_GenerateSTART(I2C1,ENABLE);
	while(!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_MODE_SELECT));
	
	I2C_Send7bitAddress(I2C1,Slave_Adress<<1,I2C_Direction_Transmitter);
	while(!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED));
	
	I2C_SendData(I2C1,Reg);
	while(!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_BYTE_TRANSMITTED));

	I2C_SendData(I2C1,Data);
	while(!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_BYTE_TRANSMITTED));

	I2C_GenerateSTOP(I2C1,ENABLE);
}

void FT_ReadData(uint8_t Reg,uint8_t *Receive , uint8_t Length)
{
	while(I2C_GetFlagStatus(I2C1,I2C_FLAG_BUSY));
	
	I2C_GenerateSTART(I2C1,ENABLE);
	while(!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_MODE_SELECT));

	I2C_Send7bitAddress(I2C1,Slave_Adress<<1,I2C_Direction_Transmitter);
	while(!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED));

	I2C_SendData(I2C1,Reg);
	while(!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_BYTE_TRANSMITTED));

	I2C_GenerateSTART(I2C1,ENABLE);
	while(!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_MODE_SELECT));

	I2C_Send7bitAddress(I2C1,Slave_Adress<<1,I2C_Direction_Receiver);
	while(!I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED));
	
	while(Length)
	{
		if(Length == 1)
		{
			I2C_AcknowledgeConfig(I2C1,DISABLE);
			I2C_GenerateSTOP(I2C1,ENABLE);			
		}
		if(I2C_CheckEvent(I2C1,I2C_EVENT_MASTER_BYTE_RECEIVED))
		{
			*Receive++ = I2C_ReceiveData(I2C1);
			Length--;
		}
	}
			I2C_AcknowledgeConfig(I2C1,ENABLE);
}

void FT6336U_Reset(void)
{
    GPIO_ResetBits(FT_Control_Port, FT_GPIO_RES);
    Delay_ms(5);
    GPIO_SetBits(FT_Control_Port, FT_GPIO_RES);
    Delay_ms(50);
}

void FT6336U_Init(void)
{	
  FT6336U_Reset();
	FT6336U_I2C_Init();
	
	FT_ReadData(0XA8,&FT_ID,1);
	TFTLCD_Printf(0,0,&Font_Size_8x16,WHITE,"%02X",FT_ID);
		
	FT_WriteReg(0X80,0X16);
	FT_WriteReg(0X81,0X0A);
	FT_WriteReg(0X82,0X01);
	FT_WriteReg(0X88,0X05);
//	FT_WriteReg(0XA4,0X00);	
	
//	FT_WriteReg(0X92,0X50);
	FT_ReadData(0X92,&FT_ID,1);
	TFTLCD_Printf(20,0,&Font_Size_8x16,WHITE,"%02X",FT_ID);
	
//	FT_WriteReg(0X93,0X50);
	FT_ReadData(0X93,&FT_ID,1);
	TFTLCD_Printf(40,0,&Font_Size_8x16,WHITE,"%02X",FT_ID);

//	FT_WriteReg(0X94,0X50);	
	FT_ReadData(0X94,&FT_ID,1);
	TFTLCD_Printf(60,0,&Font_Size_8x16,WHITE,"%02X",FT_ID);

//	FT_WriteReg(0X95,0X50);
	FT_ReadData(0X95,&FT_ID,1);
	TFTLCD_Printf(80,0,&Font_Size_8x16,WHITE,"%02X",FT_ID);

	FT_WriteReg(0XA4,0X01);
	FT_ReadData(0XA4,&FT_ID,1);
	TFTLCD_Printf(100,0,&Font_Size_8x16,WHITE,"%02X",FT_ID);
	
	FT_ReadData(0XBC,&FT_ID,1);
	TFTLCD_Printf(120,0,&Font_Size_8x16,WHITE,"%02X",FT_ID);
	

}



uint8_t FT_ReadTouchPoints(TouchPoint_t *tp_array)
{
    uint8_t buf[6 * 2];  // 假设最多5点
    uint8_t num;

    FT_ReadData(0x02, &num, 1);
    num &= 0x0F;

    if (num == 0) return 0;

    if (num > 2) num = 2;

    FT_ReadData(0x03, buf, 6 * num);

    for (uint8_t i = 0; i < num; i++)
    {
        tp_array[i].id = buf[i * 6] >> 4;
        tp_array[i].x = ((buf[i * 6] & 0x0F) << 8) | buf[i * 6 + 1];
        tp_array[i].y = ((buf[i * 6 + 2] & 0x0F) << 8) | buf[i * 6 + 3];
    }

    return num;
}

void ShowTouchPoints(void)
{
	if(FT_Touch_Num==1)
	{
		TFTLCD_Printf(0, 20, &Font_Size_6x8, WHITE,
                      "ID:%02d X:%03d Y:%03d", Tp_Array[0].id, Tp_Array[0].x, Tp_Array[0].y);	
//		TFTLCD_ShowPoint(Tp_Array[0].x, Tp_Array[0].y,WHITE);
		TFTLCD_ShowCircle(Tp_Array[0].x, Tp_Array[0].y,3,Solid,WHITE);

	}
	else if(FT_Touch_Num==2)
	{
		TFTLCD_Printf(0, 20, &Font_Size_6x8, WHITE,
                      "ID:%02d X:%03d Y:%03d", Tp_Array[0].id, Tp_Array[0].x, Tp_Array[0].y);	
//		TFTLCD_ShowPoint(Tp_Array[0].x, Tp_Array[0].y,WHITE);
				TFTLCD_ShowCircle(Tp_Array[0].x, Tp_Array[0].y,3,Solid,WHITE);

		
		TFTLCD_Printf(0, 40, &Font_Size_6x8, WHITE,
                      "ID:%d X:%03d Y:%03d", Tp_Array[1].id, Tp_Array[1].x, Tp_Array[1].y);	
//		TFTLCD_ShowPoint(Tp_Array[1].x, Tp_Array[1].y,WHITE);
				TFTLCD_ShowCircle(Tp_Array[1].x, Tp_Array[1].y,3,Solid,WHITE);

	}
}



