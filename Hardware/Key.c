#include "stm32f10x.h"                  // Device header
#include "Delay.h"

/*
 * ============================================================================
 * 按键驱动模块 - 修正版
 * ============================================================================
 * 
 * 【按键定义】
 * Key1 (PA1)  - 主菜单键/返回键
 * Key2 (PB1)  - 选择键/上键
 * Key3 (PB11) - 确认键/进入键
 * 
 * 【键码返回值】
 * 0 - 无按键
 * 1 - Key1按下
 * 2 - Key2按下
 * 3 - Key3按下
 * ============================================================================
 */

// 全局按键值，用于在按键中断或轮询中使用
uint8_t KeyNum = 0;

/**
  * 函    数：按键初始化
  * 参    数：无
  * 返 回 值：无
  * 说    明：配置GPIO为上拉输入模式
  */
void Key_Init(void)
{
	/* 开启GPIO时钟 */
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA, ENABLE);  // 开启GPIOA时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);  // 开启GPIOB时钟
	
	/* GPIO初始化结构体 */
	GPIO_InitTypeDef GPIO_InitStructure;
	
	/* Key1 - PA1 上拉输入 */
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;           // 上拉输入
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;               // PA1
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOA, &GPIO_InitStructure);
	
	/* Key2 - PB1 上拉输入 */
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;           // 上拉输入
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_1;               // PB1
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
	
	/* Key3 - PB11 上拉输入 */
	GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPU;           // 上拉输入
	GPIO_InitStructure.GPIO_Pin = GPIO_Pin_11;              // PB11
	GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
	GPIO_Init(GPIOB, &GPIO_InitStructure);
}

/**
  * 函    数：按键获取键码
  * 参    数：无
  * 返 回 值：按下按键的键码值（0=无按键，1=Key1，2=Key2，3=Key3）
  * 说    明：阻塞式操作，按键松手后才返回
  */
uint8_t Key_GetNum(void)
{
	KeyNum = 0;  // 清零按键值
	
	/* 检测Key2 (PB1) */
	if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0)
	{
		Delay_ms(20);                                           // 延时消抖
		while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_1) == 0);  // 等待按键松手
		Delay_ms(20);                                           // 延时消抖
		KeyNum = 2;                                             // 键码为2
	}
	
	/* 检测Key3 (PB11) */
	if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == 0)
	{
		Delay_ms(20);                                           // 延时消抖
		while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_11) == 0); // 等待按键松手
		Delay_ms(20);                                           // 延时消抖
		KeyNum = 3;                                             // 键码为3
	}
	
	/* 检测Key1 (PA1) */
	if (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_1) == 0)			//读PA1输入寄存器的状态，如果为0，则代表按键1按下
	{
		Delay_ms(20);										// 延时消抖
		while (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_1) == 0);	// 等待按键松手
		Delay_ms(20);										// 延时消抖
		KeyNum = 1;		//置键码为1     key1主菜单键按下
	}
	
	return KeyNum;  // 返回键码值
}
