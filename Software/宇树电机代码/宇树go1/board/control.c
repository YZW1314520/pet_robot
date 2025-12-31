#include "control.h"
#include "math.h"
#include "pid.h"
#include "GO-M8010-6.h"
#include "bsp_ma_su.h" 
#include "string.h"
#include "./key/bsp_key.h" 
#include "led.h"
#include "bsp_usart_dma.h"

control_dog dog = {0, 0.00, 0.01,0,0.0,0.0};//控制结构体
uint8_t o;

volatile float yaw3_offset;           // 陀螺仪初始偏移量
volatile uint8_t yaw3_offset_set;     // 陀螺仪偏移量是否已设置
volatile float yaw2_offset;           // 陀螺仪初始偏移量
volatile uint8_t yaw2_offset_set;     // 陀螺仪偏移量是否已设置
volatile float yaw4_offset;           // 陀螺仪初始偏移量
volatile uint8_t yaw4_offset_set;     // 陀螺仪偏移量是否已设置
volatile float yaw5_offset;           // 陀螺仪初始偏移量
volatile uint8_t yaw5_offset_set;     // 陀螺仪偏移量是否已设置
/*
函数作用:计算当前电机角度值
参数:电机id,电机当前转子位置
*/
double pos_to_angle(uint8_t id,double pos_feedback) {
		pos_feedback-=motors[id].firstangle;
		double ang=(pos_feedback / 20.00) * 180.00;
    return ang;
}

/*
目的:控制电机正反转运动并实现移动距离
参数:电机id号,角度(正数往逆时针转，负数往顺时针转)
返回值:目标角度
*/
float contorl_angle(uint8_t num,double angle2)
{
		float target_pos;//目标pos
		double errangle = angle2 - motors[num].lastangle; // 误差角度
	 // 将角度转换为位置值，例如 20.00对应180度
	 if(angle2>=0) {// 正角度处理分支
	 target_pos = (angle2 / 180.0f) * 20.00f;
		if(errangle>0)
		{
			o=motors[num].firstangle + target_pos;
			/* if(当前角度 < 基准角度+目标偏移量):角度 += 步进速度
      else:保持当前角度（已达目标）*/
			motors[num].angle = motors[num].angle < motors[num].firstangle + target_pos ? motors[num].angle + motors[num].target_speed :motors[num].angle;
			if(motors[num].angle >= motors[num].firstangle + target_pos)  motors[num].lastangle=angle2;//仅当到达目标时更新上一次角度值
		}
		else if(errangle<0)
		{			
			/* if(当前角度 < 基准角度+目标偏移量):角度 -= 步进速度
      else:保持当前角度（已达目标）*/
			motors[num].angle = motors[num].angle > motors[num].firstangle + target_pos ? motors[num].angle - motors[num].target_speed :motors[num].angle;
			if(motors[num].angle <= motors[num].firstangle + target_pos)  motors[num].lastangle=angle2;//仅当到达目标时更新上一次角度值
		}
		 return motors[num].firstangle+target_pos;// 返回目标绝对位置（基准+正向偏移）
	 }
	 else if (angle2<0) {// 负角度处理分支
	 target_pos = (angle2 / 180.0f) * -20.00f;
		if(errangle>0)
		{
			/* if(当前角度 > 基准角度-目标偏移量): 角度 += 步进速度
        else:保持当前角度（已达目标）*/
				motors[num].angle = motors[num].angle < motors[num].firstangle - target_pos ? motors[num].angle + motors[num].target_speed :motors[num].angle;
				if(motors[num].angle >= motors[num].firstangle - target_pos) motors[num].lastangle=angle2;//仅当到达目标时更新上一次角度值
		}
		else if(errangle<0)
		{
			/* if(当前角度 > 基准角度-目标偏移量): 角度 -= 步进速度
        else:保持当前角度（已达目标）*/
				motors[num].angle = motors[num].angle > motors[num].firstangle - target_pos ? motors[num].angle - motors[num].target_speed :motors[num].angle;
				if(motors[num].angle <= motors[num].firstangle - target_pos) motors[num].lastangle=angle2;//仅当到达目标时更新上一次角度值
		}
		return motors[num].firstangle-target_pos;// 返回目标绝对位置（基准-反向偏移） 
	 }
}

// control.c 中添加新函数
/**
 * @brief 使用陀螺仪角度控制电机
 * @param motor_id 电机ID
 * @param gyro_angle 陀螺仪角度（相对角度）
 * @param scale_factor 缩放因子（默认1:1）
 */
float control_motor_by_gyro(uint8_t motor_id, float gyro_angle, float scale_factor,int16_t xianweiangle1,int16_t xianweiangle2)
{
    
    // 计算相对角度（相对于初始偏移量）
    float relative_angle = gyro_angle * scale_factor;
    // 控制电机转到对应角度
		if(relative_angle>xianweiangle1) relative_angle=xianweiangle1;
		else if(relative_angle<=xianweiangle2) relative_angle=xianweiangle1;
    float target_pos = contorl_angle(motor_id, relative_angle);
    
    return target_pos;
}

/**
 * @brief 重置陀螺仪偏移量
 */
void reset_gyro_offset(void)
{
    yaw3_offset_set = 0;
    printf("陀螺仪偏移量已重置\r\n");
}

