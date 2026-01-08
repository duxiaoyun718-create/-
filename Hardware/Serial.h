#ifndef __SERIAL_H
#define __SERIAL_H
#include <stdio.h>
void Serial_Init(void);
extern uint8_t Serial_RxPacket; // ??????
uint8_t Serial_GetRxFlag(void);
#endif