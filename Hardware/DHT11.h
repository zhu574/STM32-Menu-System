#ifndef __DHT11_H
#define __DHT11_H

#include "stm32f10x.h"

// DHT11引脚定义（PA8）
#define DHT11_RCC       RCC_APB2Periph_GPIOA
#define DHT11_PORT      GPIOA
#define DHT11_IO        GPIO_Pin_8

// 函数声明
void DHT11_IO_OUT(void);
void DHT11_IO_IN(void);
void DHT11_RST(void);
uint8_t DHT11_Check(void);
uint8_t DHT11_Init(void);
uint8_t DHT11_Read_Bit(void);
uint8_t DHT11_Read_Byte(void);
uint8_t DHT11_Read_Data(uint8_t *temp, uint8_t *humi);

// 菜单系统接口函数
void DHT11_Run(void);

#endif
