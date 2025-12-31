#ifndef LED_H
#define LED_H
#include "stm32f4xx.h"                  // Device header
#include "sys.h"
void LED_Init(void);
#define LED1 PFout(9)
#define LED2 PFout(10)

#endif
