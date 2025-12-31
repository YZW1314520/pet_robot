#ifndef __SERIAL1_H
#define __SERIAL1_H
#include "stm32f4xx.h"                  // Device header

void uart1_Init(uint32_t __baud);
extern float Roll1,Pitch1,Yaw1;
#define BSP_USART		USART1

#endif
