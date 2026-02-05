#include "stm32f10x.h"                  // Device header
#include "TFTLCD.h"
#include "Delay.h"
#include "FATFS.h"
#include "W25Q64.h"
#include "FT6336U.h"

extern Font_Size Font_Size_6x8; 
extern Font_Size Font_Size_8x16;
extern Font_Size Font_Size_12x24;

extern Font_Size Font_Size_16x16;
extern Font_Size Font_Size_24x24;
extern Font_Size Font_Size_32x32;

extern FATFS Fatfs_Device;
extern FIL Micro_SD;
extern DIR SD;
extern FILINFO Dir_File_Attribute;

FRESULT Result;
extern TouchPoint_t Tp_Array[FT_Touch_NumMAX];
extern uint8_t FT_Touch_Num;
uint8_t Flag;
int main(void)
{
	TFTLCD_Init(BLUE);
	FT6336U_Init();
	while(1)
	{
//		if(Flag==1)
//		{
//			Flag=0;
//					FT_Touch_Num=FT_ReadTouchPoints(Tp_Array);			
//		}
		ShowTouchPoints();
		Delay_ms(10);
	}	                               
}                               

void EXTI4_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line4) != RESET)
    {
				FT_Touch_Num=FT_ReadTouchPoints(Tp_Array);
				Flag=1;
        EXTI_ClearITPendingBit(EXTI_Line4);
    }
}



