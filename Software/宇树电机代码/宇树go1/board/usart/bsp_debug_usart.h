#ifndef __DEBUG_USART_H
#define	__DEBUG_USART_H

#include "stm32f4xx.h"
#include <stdio.h>



//引脚定义
/*******************************************************/
#define DEBUG_USART                             USART6 
#define DEBUG_USART_CLK                         RCC_APB2Periph_USART6 

#define DEBUG_USART_RX_GPIO_PORT                GPIOC
#define DEBUG_USART_RX_GPIO_CLK                 RCC_AHB1Periph_GPIOC  
#define DEBUG_USART_RX_PIN                      GPIO_Pin_7
#define DEBUG_USART_RX_AF                       GPIO_AF_USART6
#define DEBUG_USART_RX_SOURCE                   GPIO_PinSource7

#define DEBUG_USART_TX_GPIO_PORT                GPIOC
#define DEBUG_USART_TX_GPIO_CLK                 RCC_AHB1Periph_GPIOC
#define DEBUG_USART_TX_PIN                      GPIO_Pin_6
#define DEBUG_USART_TX_AF                       GPIO_AF_USART6
#define DEBUG_USART_TX_SOURCE                   GPIO_PinSource6
/************************************************************/
//电机控制USART转485 end-----------------------------------------//
#define MOTOR_CONTROL_USART                             USART1
#define MOTOR_CONTROL_USART_CLK                         RCC_APB2Periph_USART1

#define MOTOR_CONTROL_USART_RX_GPIO_PORT                GPIOA
#define MOTOR_CONTROL_USART_RX_GPIO_CLK                 RCC_AHB1Periph_GPIOA
#define MOTOR_CONTROL_USART_RX_PIN                      GPIO_Pin_10
#define MOTOR_CONTROL_USART_RX_AF                       GPIO_AF_USART1
#define MOTOR_CONTROL_USART_RX_SOURCE                   GPIO_PinSource10

#define MOTOR_CONTROL_USART_TX_GPIO_PORT                GPIOA
#define MOTOR_CONTROL_USART_TX_GPIO_CLK                 RCC_AHB1Periph_GPIOA
#define MOTOR_CONTROL_USART_TX_PIN                      GPIO_Pin_9
#define MOTOR_CONTROL_USART_TX_AF                       GPIO_AF_USART1
#define MOTOR_CONTROL_USART_TX_SOURCE                   GPIO_PinSource9

//-------------------------------------------------------------//
//中断函数名
#define RS485_USART_IRQHandler                   USART6_IRQHandler
#define RS485_USART_IRQ                 					USART6_IRQn
/************************************************************/


//串口波特率
#define DEBUG_USART_BAUDRATE                    4000000
void NVIC_Configuration(void);
void MOTOR_CONTROL_USART_Config(void);
void Debug_USART_Config(void);

static void Usart_SendByte( USART_TypeDef * pUSARTx, uint8_t ch );
void Usart_SendStr_length( USART_TypeDef * pUSARTx, uint8_t *str,uint32_t strlen );
void Usart_SendString( USART_TypeDef * pUSARTx, uint8_t *str);
//int fputc(int ch, FILE *f);

#endif /* __USART1_H */
