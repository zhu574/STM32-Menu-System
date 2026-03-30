/*
 * ============================================================================
 * 实时时间和倒计时功能模块 - 完整版
 * ============================================================================
 * 
 * 【整体逻辑说明】
 * 这个文件实现了两个功能：
 * 1. 实时时钟：显示当前时间，每秒自动更新
 * 2. 倒计时：设置时间后开始倒计时，到0时停止
 * 
 * 【程序执行流程】
 * main.c检测到Key3按下 → 根据ScreenLine调用对应功能：
 *     ScreenLine=2 → NowTime_Run() 实时时间
 *     ScreenLine=3 → TimeCount_Run() 正计时（在TimeCount.c中）
 *     ScreenLine=2（子菜单）→ Countdown_Run() 倒计时
 * ============================================================================
 */

#include "stm32f10x.h"
#include "OLED.h"
#include "Delay.h"
#include "Key.h"

// 时间结构体
typedef struct {
    uint16_t year;
    uint8_t month;
    uint8_t day;
    uint8_t hour;
    uint8_t minute;
    uint8_t second;
} DateTime;

// 当前时间变量
volatile DateTime NowTime = {2026, 3, 26, 12, 0, 0};

// 倒计时变量
volatile DateTime CountdownTime = {0, 0, 0, 0, 0, 0};
volatile uint8_t Countdown_Running = 0;  // 0=停止，1=运行

// 月份天数表
const uint8_t DaysInMonth[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};

/**
  * 函    数：判断是否为闰年
  */
static uint8_t IsLeapYear(uint16_t year)
{
    return ((year % 4 == 0 && year % 100 != 0) || (year % 400 == 0));
}

/**
  * 函    数：获取某月的天数
  */
static uint8_t GetDaysInMonth(uint16_t year, uint8_t month)
{
    if (month == 2 && IsLeapYear(year)) {
        return 29;
    }
    return DaysInMonth[month - 1];
}

/**
  * 函    数：时间更新（每秒调用一次）
  */
void NowTime_Update(void)
{
    NowTime.second++;
    
    if (NowTime.second >= 60) {
        NowTime.second = 0;
        NowTime.minute++;
        
        if (NowTime.minute >= 60) {
            NowTime.minute = 0;
            NowTime.hour++;
            
            if (NowTime.hour >= 24) {
                NowTime.hour = 0;
                NowTime.day++;
                
                uint8_t daysInMonth = GetDaysInMonth(NowTime.year, NowTime.month);
                if (NowTime.day > daysInMonth) {
                    NowTime.day = 1;
                    NowTime.month++;
                    
                    if (NowTime.month > 12) {
                        NowTime.month = 1;
                        NowTime.year++;
                    }
                }
            }
        }
    }
}

/**
  * 函    数：倒计时更新（每秒调用一次）
  * 返 回 值：1-倒计时结束，0-倒计时继续
  */
uint8_t Countdown_Update(void)
{
    if (CountdownTime.hour == 0 && CountdownTime.minute == 0 && CountdownTime.second == 0)
    {
        Countdown_Running = 0;
        return 1;  // 倒计时结束
    }
    
    // 减1秒
    if (CountdownTime.second > 0)
    {
        CountdownTime.second--;
    }
    else
    {
        CountdownTime.second = 59;
        if (CountdownTime.minute > 0)
        {
            CountdownTime.minute--;
        }
        else
        {
            CountdownTime.minute = 59;
            if (CountdownTime.hour > 0)
            {
                CountdownTime.hour--;
            }
        }
    }
    
    return 0;  // 倒计时继续
}

/**
  * 函    数：显示实时时间界面
  */
void NowTime_Show(void)
{
    char timeStr[20];
    char dateStr[20];
    
    OLED_Clear();
    OLED_ShowString(1, 5, "Real Time");
    sprintf(dateStr, "%04d-%02d-%02d", NowTime.year, NowTime.month, NowTime.day);
    OLED_ShowString(2, 3, dateStr);
    sprintf(timeStr, "%02d:%02d:%02d", NowTime.hour, NowTime.minute, NowTime.second);
    OLED_ShowString(3, 5, timeStr);
    OLED_ShowString(4, 1, "Key1:Back");
}

/**
  * 函    数：显示倒计时界面
  */
void Countdown_Show(void)
{
    char timeStr[20];
    
    OLED_Clear();
    OLED_ShowString(1, 4, "Countdown");
    sprintf(timeStr, "%02d:%02d:%02d", CountdownTime.hour, CountdownTime.minute, CountdownTime.second);
    OLED_ShowString(2, 5, timeStr);
    
    if (Countdown_Running)
    {
        OLED_ShowString(4, 1, "Key2:Pause Key1:Back");
    }
    else
    {
        OLED_ShowString(4, 1, "Key2:Run   Key1:Back");
    }
}

/**
  * 函    数：实时时间功能主循环
  */
void NowTime_Run(void)
{
    uint8_t lastSecond = 0xFF;
    uint32_t tickCount = 0;
    uint8_t KeyNum;
    
    NowTime_Show();
    
    while (1)
    {
        KeyNum = Key_GetNum();
        
        if (KeyNum == 1)
        {
            KeyNum = 0;
            OLED_Clear();
            OLED_StarMenu();
            break;
        }
        
        Delay_ms(100);
        tickCount++;
        
        if (tickCount >= 10)
        {
            tickCount = 0;
            NowTime_Update();
            
            if (NowTime.second != lastSecond)
            {
                lastSecond = NowTime.second;
                NowTime_Show();
            }
        }
    }
}

/**
  * 函    数：设置倒计时时间
  * 参    数：hour, minute, second
  */
void Countdown_Set(uint8_t hour, uint8_t minute, uint8_t second)
{
    CountdownTime.hour = hour;
    CountdownTime.minute = minute;
    CountdownTime.second = second;
    Countdown_Running = 0;
}

/**
  * 函    数：倒计时设置界面
  * 说    明：设置倒计时的时间
  */
void Countdown_SetTime(void)
{
    uint8_t key;
    uint8_t select = 0;  // 0=时，1=分，2=秒
    
    // 默认设置1分钟倒计时
    CountdownTime.hour = 0;
    CountdownTime.minute = 1;
    CountdownTime.second = 0;
    
    OLED_Clear();
    OLED_ShowString(1, 3, "Set Countdown");
    OLED_ShowString(4, 1, "Key2:+ Key3:Next");
    
    while (1)
    {
        // 显示当前设置值
        char timeStr[20];
        sprintf(timeStr, "%02d:%02d:%02d", CountdownTime.hour, CountdownTime.minute, CountdownTime.second);
        OLED_ShowString(2, 5, timeStr);
        
        // 显示选中项的下划线
        OLED_ShowString(3, 5, "    :    :    ");
        switch(select)
        {
            case 0: OLED_ShowString(3, 5, "^^"); break;
            case 1: OLED_ShowString(3, 8, "^^"); break;
            case 2: OLED_ShowString(3, 11, "^^"); break;
        }
        
        key = Key_GetNum();
        
        if (key == 1)  // 返回
        {
            return;
        }
        else if (key == 2)  // 增加数值
        {
            switch(select)
            {
                case 0:  // 时
                    CountdownTime.hour++;
                    if (CountdownTime.hour > 99) CountdownTime.hour = 0;
                    break;
                case 1:  // 分
                    CountdownTime.minute++;
                    if (CountdownTime.minute > 59) CountdownTime.minute = 0;
                    break;
                case 2:  // 秒
                    CountdownTime.second++;
                    if (CountdownTime.second > 59) CountdownTime.second = 0;
                    break;
            }
        }
        else if (key == 3)  // 切换到下一项
        {
            select++;
            if (select > 2)
            {
                select = 0;
                // 设置完成，开始倒计时
                Countdown_Run();
                return;
            }
        }
        
        Delay_ms(10);
    }
}

/**
  * 函    数：倒计时运行主循环
  */
void Countdown_Run(void)
{
    uint8_t key;
    uint32_t tickCount = 0;
    uint8_t finished = 0;
    
    Countdown_Show();
    
    while (1)
    {
        key = Key_GetNum();
        
        if (key == 1)  // 返回
        {
            Countdown_Running = 0;
            OLED_Clear();
            return;
        }
        else if (key == 2)  // 暂停/继续
        {
            Countdown_Running = !Countdown_Running;
            Countdown_Show();
        }
        else if (key == 3)  // 重置
        {
            Countdown_Running = 0;
            Countdown_Set(0, 1, 0);  // 重置为1分钟
            Countdown_Show();
        }
        
        // 倒计时更新
        if (Countdown_Running)
        {
            Delay_ms(100);
            tickCount++;
            
            if (tickCount >= 10)  // 1秒
            {
                tickCount = 0;
                finished = Countdown_Update();
                Countdown_Show();
                
                if (finished)
                {
                    // 倒计时结束提示
                    OLED_ShowString(3, 4, "Time's Up!");
                    Delay_ms(2000);
                    Countdown_Running = 0;
                }
            }
        }
        else
        {
            Delay_ms(10);
        }
    }
}

/**
  * 函    数：设置实时时间
  */
void NowTime_Set(uint16_t year, uint8_t month, uint8_t day, 
                 uint8_t hour, uint8_t minute, uint8_t second)
{
    NowTime.year = year;
    NowTime.month = month;
    NowTime.day = day;
    NowTime.hour = hour;
    NowTime.minute = minute;
    NowTime.second = second;
}
