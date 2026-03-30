#ifndef __TIMECOUNT_H
#define __TIMECOUNT_H

#include "stm32f10x.h"

// 外部变量声明，供stm32f10x_it.c的中断服务函数使用
extern volatile uint16_t TimeCount_Num;

// 函数声明
void TimeCount_Init(void);
void TimeCount_Start(void);
void TimeCount_Pause(void);
void TimeCount_Clear(void);
uint16_t TimeCount_GetValue(void);
void TimeCount_SetValue(uint16_t value);
void TimeCount_Run(void);
void TimeCount_StopMenu(void);

// 兼容旧版本的函数声明
void TimeCount_RunPause(void);
void TimeCount_Stop(void);
uint16_t TimeCount_GetNum(void);

#endif
