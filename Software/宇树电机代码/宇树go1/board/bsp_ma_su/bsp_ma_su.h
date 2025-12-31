#ifndef _MA_SU
#define	_MA_SU

#include "stm32f4xx.h"

int Motor_pid_count(uint8_t speed);
int Motor_Mode_Init(void);
int Motor_data_update(void);
int Motor_date_send(void);
void PID_Init(void);
void Pos_speed_control(float feedback_pos,float set_pos,float pos_speed);
extern uint8_t go_flag;
#endif /* _MA_SU */

