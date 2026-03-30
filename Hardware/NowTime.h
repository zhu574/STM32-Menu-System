#ifndef __NOWTIME_H
#define __NOWTIME_H

#include "stm32f10x.h"

// 函数声明
void NowTime_Update(void);
void NowTime_Show(void);
void NowTime_Run(void);
void NowTime_Set(uint16_t year, uint8_t month, uint8_t day, 
                 uint8_t hour, uint8_t minute, uint8_t second);

// 倒计时功能
void Countdown_Update(void);
void Countdown_Show(void);
void Countdown_Set(uint8_t hour, uint8_t minute, uint8_t second);
void Countdown_SetTime(void);
void Countdown_Run(void);

#endif
