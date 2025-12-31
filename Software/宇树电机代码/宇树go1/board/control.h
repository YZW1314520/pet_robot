#ifndef __CONTROL_H
#define __CONTROL_H
#include "stm32f4xx.h"                  // Device header
#include "math.h"

typedef struct{
	uint8_t mode;//模式
	double t;//时间增长
	double speed;//步频
	uint8_t dog_flag;//任务切换标志位
	float ruturn_tarpos;//电机返回的目标角度
	float printfa;
	
}control_dog;

extern uint8_t o;
extern control_dog dog;//控制结构体
double pos_to_angle(uint8_t id,double pos_feedback);
float contorl_angle(uint8_t num,double angle2);

// 陀螺仪控制相关
extern volatile float yaw3_offset;           // 陀螺仪初始偏移量
extern volatile uint8_t yaw3_offset_set;     // 陀螺仪偏移量是否已设置
extern volatile float yaw2_offset;           // 陀螺仪初始偏移量
extern volatile uint8_t yaw2_offset_set;     // 陀螺仪偏移量是否已设置
extern volatile float yaw4_offset;           // 陀螺仪初始偏移量
extern volatile uint8_t yaw4_offset_set;     // 陀螺仪偏移量是否已设置
extern volatile float yaw5_offset;           // 陀螺仪初始偏移量
extern volatile uint8_t yaw5_offset_set;     // 陀螺仪偏移量是否已设置
extern volatile uint8_t gyro_control_enabled;// 陀螺仪控制是否启用
float control_motor_by_gyro(uint8_t motor_id, float gyro_angle, float scale_factor,int16_t xianweiangle1,int16_t xianweiangle2);
#endif
