#include "board.h"
#include <stdio.h>
#include "string.h"
#include "delay.h"
#include "bsp_clkconfig.h"
#include "./usart/bsp_debug_usart.h"
#include "GO-M8010-6.h"
#include "bsp_usart_dma.h"
#include "pid.h"
#include "./tim/bsp_general_tim.h"
#include "./key/bsp_key.h" 
#include "bsp_ma_su.h" 
#include "led.h"
#include "control.h"
#include "serial1.h"


void Timer_Init(uint16_t arr,uint16_t psc)//内部时钟168MHZ，挂载在APB2
{
	TIM_TimeBaseInitTypeDef TIM_InitStructure;
	NVIC_InitTypeDef NVIC_InitStructure;
	
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM10,ENABLE);
	
	TIM_InitStructure.TIM_Period = arr;
	TIM_InitStructure.TIM_Prescaler = psc;
	TIM_InitStructure.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_InitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
	TIM_InitStructure.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM10,&TIM_InitStructure);
	
	TIM_ITConfig(TIM10,TIM_IT_Update,ENABLE);
	TIM_ClearFlag(TIM10,TIM_FLAG_Update);//防止一上电就进入中断
	
	NVIC_InitStructure.NVIC_IRQChannel = TIM1_UP_TIM10_IRQn;
	NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
	NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
	NVIC_Init(&NVIC_InitStructure);

	
	TIM_Cmd(TIM10, ENABLE);
}


int main(void)
{	
	//初始化延时函数
	delay_init(168);
	while(1)//等待电机先开机在主控初始化
	{
		for(uint8_t i=0;i<15;i++)
		{
			delay_ms(200);
		}
		break;
	}
	/*初始化USART6*/
  Debug_USART_Config();
	uart1_Init(115200);	
	/*USART6中断*/
	NVIC_Configuration();
	/*初始化USART6的DMA*/
	USART6_DMA_Config();
		/* USART6 向 DMA发出RX请求 */
	USART_DMACmd(DEBUG_USART, USART_DMAReq_Rx, ENABLE);
//	 /* 初始化通用定时器定时，1ms产生一次中断 */
	Timer_Init(167,999);															
	  /*初始化按键*/
  Key_GPIO_Config();	
	//PID初始化--与--限幅-----------------------------------
	PID_Init();
	//LED初始化
	LED_Init();
	//初始化所有电机ID
	Init_Motors();
	//给电机模式等初始化
	Motor_Mode_Init();

	while(1)
		{			
			Query_All_Motors();//校验所有电机位置	
			break;
		}		
	while(1)
	{

		LED1=1;
		LED2=0;
		go_flag=1;
		printf("%.2f,%.2f,\r\n",360.00,pos_to_angle(1,motor3_feedback_data[1].Pos));

	}

}

uint8_t id=0;//电机id号
uint8_t Key_flag;//按键消抖

void TIM1_UP_TIM10_IRQHandler(void)//1ms进来一次，计数值global_times+1，global_times=1就代表为1ms
{
	if(TIM_GetITStatus(TIM10,TIM_IT_Update) == SET)
	{
		
		/* 轮询按键 */    
		Motor_Key();
		//按键消抖
		Key_flag++;
		if(Key_flag>=20) { key.Keynum=Key_Scan();Key_flag=0;}	
		if(go_flag==1)//电机使能才转动
		{
			id = (id + 1) % 7;//id切换
			switch(id)
			{
					case 1:{current_motor_index=2;break;}
					case 2:{current_motor_index=1;break;}
					case 3:{current_motor_index=6;break;}
					case 4:{current_motor_index=11;break;}
					case 5:{current_motor_index=3;break;}
					case 6:{current_motor_index=8;break;}
					default:{current_motor_index=0;break;} // 处理id=0的情况
			}
			contorl_angle(1,360.0);//1号电机转动360度
				
			motor3_control_data[current_motor_index].id = current_motor_index;
			Motor_pid_count(current_motor_index);//电机力矩更新
			//电机数据更新
			Motor_data_update();
			//电机数据发送
			Motor_date_send();
	}
}
	TIM_ClearITPendingBit(TIM10,TIM_IT_Update);
}

void RS485_USART_IRQHandler(void) {//串口6中断
		if(DMA_GetITStatus(DMA2_Stream1, DMA_IT_TCIF1))//DMA中断完成
    {
			extract_data(&go_feedback_data);// 提取数据并校验ID
			motor3_feedback_data[go_feedback_data.motor_id]=go_feedback_data;//代表某个电机反馈回的数据，单独存储数据		
//			printf("DMA Transfer Complete for index: %d\r\n", 0);			
//			switch(go_feedback_data.motor_id)//打印调试
//			{
//				case 0:{ printf("DMA Transfer Complete for index: %d\r\n", 0);break;}
//				case 1:{ printf("DMA Transfer Complete for index: %d\r\n", 1);break;}
//				case 2:{printf("DMA Transfer Complete for index: %d\r\n", 2);break;}
//				case 3:{ printf("DMA Transfer Complete for index: %d\r\n", 3);break;}
//				case 4:{printf("DMA Transfer Complete for index: %d\r\n", 4);break;}
//				case 5:{printf("DMA Transfer Complete for index: %d\r\n", 5);break;}
//				case 6:{ printf("DMA Transfer Complete for index: %d\r\n", 6);break;}
//				case 7:{ printf("DMA Transfer Complete for index: %d\r\n", 7);break;}
//				case 8:{ printf("DMA Transfer Complete for index: %d\r\n", 8);break;}
//				case 9:{ printf("DMA Transfer Complete for index: %d\r\n", 9);break;}
//				case 10:{ printf("DMA Transfer Complete for index: %d\r\n", 10);break;}
//				case 11:{ printf("DMA Transfer Complete for index: %d\r\n", 11);break;}
//			}
			 DMA_ClearITPendingBit(DMA2_Stream1, DMA_IT_TCIF1);//清除DMA中断标志位
		}
}
