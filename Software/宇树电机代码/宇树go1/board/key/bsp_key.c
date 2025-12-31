/**
  ******************************************************************************
  * @file    bsp_key.c
  * @author  fire
  * @version V1.0
  * @date    2015-xx-xx
  * @brief   按键应用bsp（扫描模式）
  ******************************************************************************
  * @attention
  *
  * 实验平台:野火  STM32 F407 开发板 
  * 论坛    :http://www.firebbs.cn
  * 淘宝    :https://fire-stm32.taobao.com
  *
  ******************************************************************************
  */ 
  
#include "./key/bsp_key.h" 
#include "./tim/bsp_general_tim.h"
#include "GO-M8010-6.h"
#include <stdio.h>
#include "string.h"
#include "control.h"
#include "serial1.h"
#include "bsp_ma_su.h" 
KEY_State key = {KEY_CHECK, KEY_CHECK, KEY_CHECK, KEY_CHECK};//初始化按键状态为检测状态,KeyState是变量，KEY_CHECK是数值，初始化为0
uint16_t firstangle;
/**
  * @brief  配置按键用到的I/O口
  * @param  无
  * @retval 无
  */
void Key_GPIO_Config(void)
{
	GPIO_InitTypeDef GPIO_InitStructure;
	
	/*开启按键GPIO口的时钟*/
	RCC_AHB1PeriphClockCmd(KEY1_GPIO_CLK,ENABLE);
	
  /*选择按键的引脚*/
	GPIO_InitStructure.GPIO_Pin = KEY1_PIN; 
  
  /*设置引脚为输入模式*/
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN; 
  
  /*设置引脚不上拉也不下拉*/
  GPIO_InitStructure.GPIO_PuPd = GPIO_PuPd_DOWN;
	
  /*使用上面的结构体初始化按键*/
	GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);   
}

/**
  * @brief  按键消抖
  * @param  无
  * @retval 无
  */
uint8_t Key_Scan(void)
{
    switch(key.KeyState)//按键状态KeyState为0，1，2其中一个
    {
				case KEY_CHECK://按键状态:0
				{
					if(KEY)//如果按键值为0，说明按键被按下，切换状态,if是为1才能进入，按键按下了变为0，反转为1才进入
            {
                key.KeyState = KEY_CONFIRM;//按键状态从0切换为1
            }						
            break;
				}				
        case KEY_CONFIRM://按键状态:1
				{
					if(KEY)//判断当前按键值是否为0，确认是否按下
            {								
								key.KeyState = KEY_RELEASE;//按键状态从1切换为2
                if(Key0)//KEY0被按下
                {
                    key.KeyFlag = KEY0_PRES;//KEY0_PRES=1,KeyFlag=1,,这里代表哪个按键被按下
                }
            }
            else//按键没有被按下，返回上一状态
            {
                key.KeyState = KEY_CHECK;
            }
            break;
				}
        case KEY_RELEASE://按键状态:2
				{
					 if(!KEY)//当前按键值为1，说明按键已经释放，切换到开始状态 
            {
							key.KeyState = KEY_CHECK;//按键状态从2切换为0,以便下一次使用
							return key.KeyFlag;//释放以后才把按键数值返回
            }
            break;
				}
    }
		return 0;
}


void Motor_Key (void)
{
	switch(key.Keynum)//按下松手即可开始实现功能
		{
			case KEY0_PRES://按键1
			{
				//printf("被按下");
				for(uint8_t i=0;i<12;i++)
				{
					
					motors[i].target_speed+=0.01;//所有电机都加速
					LIMIT(motors[i].target_speed,0.01,0.09);
				}			
				key.Keynum = 0;//注意按键标志清零，防止程序跑飞		
				break;
			}      
		}
}

/*********************************************END OF FILE**********************/
