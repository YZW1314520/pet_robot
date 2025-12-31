#ifndef __KEY_H
#define	__KEY_H

#include "stm32f4xx.h"
#include "stdbool.h"
#include "sys.h"
//引脚定义
/*******************************************************/
#define KEY1_PIN                  GPIO_Pin_4                 
#define KEY1_GPIO_PORT            GPIOE                      
#define KEY1_GPIO_CLK             RCC_AHB1Periph_GPIOE


#define Key0 PEin(4)
//#define Key1 PBin(3)/* 无用*/
//#define Key2 PBin(4)/* 无用*/
//#define Key3 PBin(5)/* 无用*/

//#define KEY    ((Key0) || (Key1) || (Key2) || (Key3))
#define KEY    Key0
#define KEY0_PRES 1//短按
//#define KEY1_PRES 2//短按
//#define KEY2_PRES 3//短按
//#define KEY3_PRES 4//短按
//#define KEY4_PRES 5//长按
//#define KEY5_PRES 6//长按
//#define KEY6_PRES 7//长按
//#define KEY7_PRES 8//长按

extern uint16_t firstangle;
typedef enum//按键状态
{
    KEY_CHECK,//检测 0 
    KEY_CONFIRM,//确认 1
    KEY_RELEASE,//释放 2
}KEY_STATE;

typedef struct//按键判断
{
	KEY_STATE KeyState; // 当前按键状态
	uint8_t KeyFlag;    //按键标志(按键几)
	uint8_t KeydelayFlag; //长按计时标志位
	uint8_t KeytwoFlag; //单击和双击计时标志位
	uint8_t Keynum;    //按键赋值
}KEY_State;
extern KEY_State key;

// 定义限制宏：将变量限制在 [min, max] 范围内
#define LIMIT(var, min, max)\
    do {\
       (var)=(var)>(max)?(max):((var)<(min)?(min):(var));\
    } while(0)

void Key_GPIO_Config(void);
uint8_t Key_Scan(void);
void Motor_Key (void);
#endif 

