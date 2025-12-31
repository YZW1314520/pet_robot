#include "bsp_ma_su.h" 
#include "pid.h"
#include "GO-M8010-6.h"
#include "./usart/bsp_debug_usart.h"
#include "./key/bsp_key.h" 
#include "GO-M8010-6.h"
// 统一的PID参数 - 速度环
const fp32 Motor_speed_PID_params[12][3] = {
    {0.007f, 0.0000f, 0.00f},  // 电机0
    {0.007f, 0.0000f, 0.00f},  // 电机1
    {0.007f, 0.0000f, 0.00f},  // 电机2
    {0.007f, 0.0000f, 0.00f},  // 电机3
    {0.007f, 0.0000f, 0.00f},  // 电机4
    {0.007f, 0.0000f, 0.00f},  // 电机5
    {0.007f, 0.0000f, 0.00f},  // 电机6
    {0.007f, 0.0000f, 0.00f},  // 电机7
    {0.007f, 0.0000f, 0.00f},  // 电机8
    {0.007f, 0.0000f, 0.00f},  // 电机9
    {0.007f, 0.0000f, 0.00f},  // 电机10
    {0.007f, 0.0000f, 0.00f}   // 电机11
};

// 统一的PID参数 - 位置环
const fp32 Motor_rang_PID_params[12][3] = {
    {60.0000f, 0.00f, 0.000f},  // 电机0
    {60.0000f, 0.00f, 0.000f},  // 电机1
    {60.0000f, 0.00f, 0.000f},  // 电机2
    {60.0000f, 0.00f, 0.000f},  // 电机3
    {60.0000f, 0.00f, 0.000f},  // 电机4
    {60.0000f, 0.00f, 0.000f},  // 电机5
    {60.0000f, 0.00f, 0.000f},  // 电机6
    {60.0000f, 0.00f, 0.000f},  // 电机7
    {60.0000f, 0.00f, 0.000f},  // 电机8
    {60.0000f, 0.00f, 0.000f},  // 电机9
    {60.0000f, 0.00f, 0.000f},  // 电机10
    {60.0000f, 0.00f, 0.000f}   // 电机11
};

uint8_t go_flag;

void PID_Init(void)
{
    for(int i = 0; i < 12; i++) {
        // 速度环PID初始化
        PID_init(&Motor_speed_PID[i], PID_POSITION, Motor_speed_PID_params[i], 17, 5);
        // 位置环PID初始化  
        PID_init(&Motor_rang_PID[i], PID_POSITION, Motor_rang_PID_params[i], 30000, 5000);
    }
}

//给电机模式等初始化
int Motor_Mode_Init(void)
{
	//----电机停止结构体----------------------------------------------------
	for(uint8_t i=0;i<13;i++)
	{
		current_motor_index=i;
		motor_control_clear[current_motor_index].id=i; 			
		motor_control_clear[current_motor_index].mode=1;
		motor_control_clear[current_motor_index].T=0;
		motor_control_clear[current_motor_index].W=0.0;
		motor_control_clear[current_motor_index].Pos=0.0;
		motor_control_clear[current_motor_index].K_P=0.0;
		motor_control_clear[current_motor_index].K_W=0.0;
		//把数据写入发送结构体数据赋值
		modify_data(&motor_control_clear[current_motor_index]);
	
		
		
		motor3_control_data[current_motor_index].id=motors[i].id; 			
		motor3_control_data[current_motor_index].mode=1;
		motor3_control_data[current_motor_index].T=0;//控制时，只对转矩更新
		motor3_control_data[current_motor_index].W=0.0;
		motor3_control_data[current_motor_index].Pos=0.0;
		motor3_control_data[current_motor_index].K_P=0.0;
		motor3_control_data[current_motor_index].K_W=0.0;
	//把数据写入发送结构体数据赋值
		modify_data(&motor3_control_data[current_motor_index]);
	}
	return 0;
}

int Motor_pid_count(uint8_t motor_id)
{
    // 位置环
    motors[motor_id].Motor1_rang_PID_OUT = PID_calc(&Motor_rang_PID[motor_id], 
                                                   motor3_feedback_data[motor_id].Pos, 
                                                   motors[motor_id].angle);
    //速度环
    motors[motor_id].Motor1_speed_PID_OUT = PID_calc(&Motor_speed_PID[motor_id], 
                                                    motor3_feedback_data[motor_id].W, 
                                                 motors[motor_id].Motor1_rang_PID_OUT);
    return 0;
}


//电机数据更新
int Motor_data_update(void)
{
	//给电机控制指令结构体赋值---------------------------------------------------------------------------
	//电机3赋值----------------------
	motor3_control_data[current_motor_index].T=motors[current_motor_index].Motor1_speed_PID_OUT;

	//把数据写入发送结构体数据赋值
	modify_data(&motor3_control_data[current_motor_index]);


	return 0;
}

//电机数据发送
int Motor_date_send(void)
{ 
	Usart_SendStr_length( USART6, ((uint8_t *)(&motor3_control_data[current_motor_index])),motor3_control_data[current_motor_index].hex_len );
	return 0;
}

