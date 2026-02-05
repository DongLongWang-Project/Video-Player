#ifndef __FT6336U_H
#define __FT6336U_H
#include "stm32f10x.h"                  // Device header
#include "Delay.h"

typedef struct 
{
    uint16_t x;
    uint16_t y;
    uint8_t  id;
}TouchPoint_t;

#define FT_Touch_NumMAX 2

extern uint8_t FT_Touch_Num;
extern TouchPoint_t Tp_Array[FT_Touch_NumMAX];

void FT6336U_Init(void);

void ShowTouchPoints(void);
uint8_t FT_ReadTouchPoints(TouchPoint_t *tp_array);

#endif
