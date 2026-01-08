#ifndef __GRAY_H
#define __GRAY_H

#include "stm32f10x.h"
void Gray_Init(void);
uint8_t Gray_Read(void); 
int Get_Line_Error(void); 
uint16_t ADC_Get_PB0_Raw(void); 

#endif

