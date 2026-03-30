#include "stm32f10x.h"                  // Device header
#include "DHT11.h"
#include "Delay.h"
#include "OLED.h"
#include "Key.h"

/*
 * ============================================================================
 * DHT11温湿度传感器模块 - 详细注释版
 * ============================================================================
 * 
 * 【传感器介绍】
 * DHT11是一款数字温湿度传感器，可以测量：
 * - 温度范围：0~50°C，精度±2°C
 * - 湿度范围：20%~90%RH，精度±5%RH
 * - 单总线通信，只需一根数据线
 * 
 * 【通信协议】
 * 1. 主机（STM32）发送起始信号（拉低18ms）
 * 2. DHT11响应（拉低80us，再拉高80us）
 * 3. DHT11发送40位数据（湿度整数+湿度小数+温度整数+温度小数+校验和）
 * 4. 数据格式：8bit湿度整数 + 8bit湿度小数 + 8bit温度整数 + 8bit温度小数 + 8bit校验和
 * 
 * 【硬件连接】
 * DHT11引脚：VCC(3.3V/5V) → 电源
 *            DATA          → PA8（单总线数据线，需上拉电阻）
 *            GND           → 地
 * ============================================================================
 */

/**
  * 函    数：配置DHT11数据线为输出模式
  * 参    数：无
  * 返 回 值：无
  * 说    明：主机发送数据时使用
  */
void DHT11_IO_OUT(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = DHT11_IO;                 // PA8
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;        // 推挽输出
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

/**
  * 函    数：配置DHT11数据线为输入模式
  * 参    数：无
  * 返 回 值：无
  * 说    明：主机接收数据时使用
  */
void DHT11_IO_IN(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = DHT11_IO;                 // PA8
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;   // 浮空输入
    GPIO_Init(DHT11_PORT, &GPIO_InitStructure);
}

/**
  * 函    数：发送起始信号
  * 参    数：无
  * 返 回 值：无
  * 说    明：主机拉低18ms，再拉高30us，通知DHT11开始通信
  */
void DHT11_RST(void)
{
    DHT11_IO_OUT();                             // 切换为输出模式
    GPIO_ResetBits(DHT11_PORT, DHT11_IO);       // 拉低数据线
    Delay_ms(20);                               // 保持低电平18ms以上
    GPIO_SetBits(DHT11_PORT, DHT11_IO);         // 拉高数据线
    Delay_us(30);                               // 保持高电平20-40us
}

/**
  * 函    数：检测DHT11响应
  * 参    数：无
  * 返 回 值：0-成功检测到DHT11，1-未检测到
  * 说    明：等待DHT11拉低80us再拉高80us的响应信号
  */
uint8_t DHT11_Check(void)
{
    uint8_t retry = 0;
    DHT11_IO_IN();                              // 切换为输入模式
    
    // 等待DHT11拉低（最多等待100us）
    while ((GPIO_ReadInputDataBit(DHT11_PORT, DHT11_IO) == 1) && retry < 100)
    {
        retry++;
        Delay_us(1);
    }
    if (retry >= 100) return 1;                 // 超时，未检测到
    
    retry = 0;
    // 等待DHT11拉高（最多等待100us）
    while ((GPIO_ReadInputDataBit(DHT11_PORT, DHT11_IO) == 0) && retry < 100)
    {
        retry++;
        Delay_us(1);
    }
    if (retry >= 100) return 1;                 // 超时，未检测到
    
    return 0;                                   // 检测到DHT11
}

/**
  * 函    数：DHT11初始化
  * 参    数：无
  * 返 回 值：0-初始化成功，1-未检测到DHT11
  */
uint8_t DHT11_Init(void)
{
    RCC_APB2PeriphClockCmd(DHT11_RCC, ENABLE);  // 开启GPIOA时钟
    DHT11_RST();                                // 发送起始信号
    return DHT11_Check();                       // 检测DHT11响应
}

/**
  * 函    数：读取一个数据位
  * 参    数：无
  * 返 回 值：0或1
  * 说    明：DHT11发送数据时，每个bit以50us低电平开始，高电平持续时间决定0或1
  *          高电平持续26-28us表示0，持续70us表示1
  */
uint8_t DHT11_Read_Bit(void)
{
    uint8_t retry = 0;
    
    // 等待低电平结束（数据开始）
    while ((GPIO_ReadInputDataBit(DHT11_PORT, DHT11_IO) == 1) && retry < 100)
    {
        retry++;
        Delay_us(1);
    }
    retry = 0;
    
    // 等待高电平开始
    while ((GPIO_ReadInputDataBit(DHT11_PORT, DHT11_IO) == 0) && retry < 100)
    {
        retry++;
        Delay_us(1);
    }
    
    // 延时40us后读取电平
    Delay_us(40);
    if (GPIO_ReadInputDataBit(DHT11_PORT, DHT11_IO) == 1)
        return 1;                               // 高电平持续时间长，是1
    else
        return 0;                               // 高电平持续时间短，是0
}

/**
  * 函    数：读取一个字节（8个bit）
  * 参    数：无
  * 返 回 值：读取到的字节数据
  */
uint8_t DHT11_Read_Byte(void)
{
    uint8_t i, dat = 0;
    for (i = 0; i < 8; i++)
    {
        dat <<= 1;                              // 左移一位，准备接收新bit
        dat |= DHT11_Read_Bit();                // 读取一个bit，放入最低位
    }
    return dat;
}

/**
  * 函    数：读取温湿度数据
  * 参    数：temp-温度值指针，humi-湿度值指针
  * 返 回 值：0-读取成功，1-读取失败
  * 说    明：读取40位数据，校验通过后存入指针指向的变量
  */
uint8_t DHT11_Read_Data(uint8_t *temp, uint8_t *humi)
{
    uint8_t buf[5];
    uint8_t i;
    
    DHT11_RST();                                // 发送起始信号
    if (DHT11_Check() == 0)                     // 检测DHT11响应
    {
        for (i = 0; i < 5; i++)                 // 读取5个字节
        {
            buf[i] = DHT11_Read_Byte();
        }
        // 校验：前4个字节相加等于第5个字节
        if ((buf[0] + buf[1] + buf[2] + buf[3]) == buf[4])
        {
            *humi = buf[0];                     // 湿度整数部分
            *temp = buf[2];                     // 温度整数部分
            return 0;                           // 读取成功
        }
    }
    return 1;                                   // 读取失败
}

/* ============================================================================
 * 以下是为菜单系统新增的函数
 * ============================================================================ */

/**
  * 函    数：DHT11温湿度显示运行函数
  * 参    数：无
  * 返 回 值：无
  * 说    明：进入后循环读取并显示温湿度，按Key1返回主菜单
  */
void DHT11_Run(void)
{
    uint8_t key;
    uint8_t temperature = 0;    // 温度值
    uint8_t humidity = 0;       // 湿度值
    uint8_t lastTemp = 0xFF;    // 上次温度值，用于优化刷新
    uint8_t lastHumi = 0xFF;    // 上次湿度值，用于优化刷新
    uint8_t readStatus;         // 读取状态
    uint16_t readCount = 0;     // 读取计数
    
    // 初始化DHT11
    if (DHT11_Init() != 0)
    {
        // 初始化失败，显示错误
        OLED_Clear();
        OLED_ShowString(1, 1, "DHT11 Error!");
        OLED_ShowString(3, 1, "Check connection");
        OLED_ShowString(4, 1, "Key1:Back");
        
        // 等待Key1返回
        while (1)
        {
            key = Key_GetNum();
            if (key == 1)
            {
                OLED_Clear();
                return;
            }
            Delay_ms(10);
        }
    }
    
    // 初始化成功，显示界面
    OLED_Clear();
    OLED_ShowString(1, 4, "DHT11 Sensor");
    OLED_ShowString(2, 1, "Temp:  -- C");
    OLED_ShowString(3, 1, "Humi:  -- %");
    OLED_ShowString(4, 1, "Key1:Back");
    
    // 主循环
    while (1)
    {
        // 读取按键
        key = Key_GetNum();
        
        // Key1：返回主菜单
        if (key == 1)
        {
            OLED_Clear();
            return;
        }
        
        // 每2秒读取一次温湿度（避免频繁读取导致传感器不稳定）
        readCount++;
        if (readCount >= 200)  // 200 * 10ms = 2000ms = 2s
        {
            readCount = 0;
            readStatus = DHT11_Read_Data(&temperature, &humidity);
            
            if (readStatus == 0)  // 读取成功
            {
                // 温度变化时刷新显示
                if (temperature != lastTemp)
                {
                    lastTemp = temperature;
                    OLED_ShowNum(2, 7, temperature, 2);
                }
                
                // 湿度变化时刷新显示
                if (humidity != lastHumi)
                {
                    lastHumi = humidity;
                    OLED_ShowNum(3, 7, humidity, 2);
                }
            }
            // 读取失败时不更新显示，保持上次数据
        }
        
        // 延时10ms
        Delay_ms(10);
    }
}
