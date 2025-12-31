#include "GO-M8010-6.h"
#include "crc_ccitt.h"
#include "./key/bsp_key.h" 
#include "bsp_ma_su.h" 
#include <stdio.h>
#include <stdbool.h>
#include <math.h>
#include "delay.h"
#include <string.h>  
#include "./key/bsp_key.h" 
#include "bsp_usart_dma.h"

MotorStatus motors[12];// 12个电机的状态数组

MOTOR_send motor_control_clear[12]; //电机停止
MOTOR_send motor3_control_data[12];   //电机控制
MOTOR_recv motor3_feedback_data[12];	 //多电机反馈
MOTOR_recv go_feedback_data;	 //单电机DMA反馈

uint8_t current_motor_index=0;//电机id号


 
 
 //发送结构体数据赋值，把结构体的中的值，赋给结构体的中的控制结构体
int modify_data(MOTOR_send *motor_s)
{
		//数据长度
    motor_s->hex_len = 17;
    motor_s->motor_send_data.head[0] = 0xFE;
    motor_s->motor_send_data.head[1] = 0xEE;
	
    //限制范围上下限----------------------------------//
		//LIMIT(motor_s->id,   0,    15);
  	//LIMIT(motor_s->mode, 0,    7);
		LIMIT(motor_s->K_P,  0.0f,   25.599f);
		LIMIT(motor_s->K_W,  0.0f,   25.599f);
		LIMIT(motor_s->T,   -127.99f,  127.99f);
		LIMIT(motor_s->W,   -804.00f,  804.00f);
		LIMIT(motor_s->Pos, -411774.0f,  411774.0f);
		//-----------------------------------------------//
	  //发送数据赋值
    motor_s->motor_send_data.mode.id   = motor_s->id;
    motor_s->motor_send_data.mode.status  = motor_s->mode;
    motor_s->motor_send_data.comd.k_pos  = motor_s->K_P/838860.8f;//25.6f*32768;
    motor_s->motor_send_data.comd.k_spd  = motor_s->K_W/838860.8f;//25.6f*32768;
    motor_s->motor_send_data.comd.pos_des  = motor_s->Pos/205887.89f;//6.2832f*32768;
    motor_s->motor_send_data.comd.spd_des  = motor_s->W/1608.4992f;//6.2832f*256;
    motor_s->motor_send_data.comd.tor_des  = motor_s->T*256;
    motor_s->motor_send_data.CRC16 = crc_ccitt(0, (uint8_t *)&motor_s->motor_send_data, 15);
    return 0;
}

 //接收结构体数据赋值
int extract_data(MOTOR_recv *motor_r)
{
		//CRC校验码核对-----判断是否读取数据---
		if(motor_r->motor_recv_data.CRC16 !=
        crc_ccitt(0, (uint8_t *)&motor_r->motor_recv_data, 14))
		{
        // printf("[WARNING] Receive data CRC error");
        motor_r->correct = 0;
        return motor_r->correct;
    }
    else
		{
			  //保存数据结构体  = 接收数据结构体
        motor_r->motor_id = motor_r->motor_recv_data.mode.id;
        motor_r->mode = motor_r->motor_recv_data.mode.status;
        motor_r->Temp = motor_r->motor_recv_data.fbk.temp;
        motor_r->MError = motor_r->motor_recv_data.fbk.MError;
				//-------------转速偏差
				motor_r->W = -0.14137188f+((float)motor_r->motor_recv_data.fbk.speed/256)*6.2832f ;
        motor_r->T = ((float)motor_r->motor_recv_data.fbk.torque) / 256;
        motor_r->Pos = 6.2832f*((float)motor_r->motor_recv_data.fbk.pos) / 32768;
				motor_r->footForce = motor_r->motor_recv_data.fbk.force;
				motor_r->correct = 1;
        return motor_r->correct;
    }
}

//初始化所有电机ID
void Init_Motors(void) {
    for (uint8_t i = 0; i < 12; i++) {
        motors[i].id = i;  // 电机ID从0开始
        motors[i].current_pos = 0;
        motors[i].target_speed = 0;
				motors[i].Motor1_speed_PID_OUT=0.00;
				motors[i].Motor1_rang_PID_OUT=0.00;
				motors[i].firstangle=0.00;
				motors[i].angle=0.00;
    }
}

//重置DMA的RX数据接受目标地址
void Update_DMA_Address(uint8_t index) {
    DMA_Cmd(DEBUG_USART_DMA_STREAM, DISABLE);  // 先禁用 DMA
    DEBUG_USART_DMA_STREAM->M0AR = (uint32_t)(&motor3_feedback_data[index]);   // 更新目标地址,rx接受目标地址
    DMA_SetCurrDataCounter(DEBUG_USART_DMA_STREAM, SENDBUFF_SIZE);  // 重置数据计数器
    DMA_Cmd(DEBUG_USART_DMA_STREAM, ENABLE);   // 重新使能 DMA
}


//校验所有电机位置
void Query_All_Motors(void) {
	for(uint8_t j=0;j<80;j++)
	{
		for (uint8_t i = 0; i <=9; i++) {				
       // 明确设置电机ID
				current_motor_index=i;
        motor3_control_data[current_motor_index].id = motors[current_motor_index].id;
				//写入发送结构体
        modify_data(&motor3_control_data[current_motor_index]);
        // 发送查询指令
        Motor_date_send();		
				motors[current_motor_index].firstangle=motor3_feedback_data[current_motor_index].Pos;//记录上电位置
				printf("Motorid: %d   Moved: Pos=%.8f  \r\n", motors[current_motor_index].id,motor3_feedback_data[current_motor_index].Pos);//不可缺少,相当于延时
//				delay_ms(50);
    }
		delay_ms(100);
	}
	for(uint8_t t=0;t<=13;t++)
	{
		motors[t].angle=motors[t].firstangle;//记录上电电机位置
	}
}

