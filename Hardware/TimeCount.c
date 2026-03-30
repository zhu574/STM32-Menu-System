#include "stm32f10x.h"                  // Device header
#include "OLED.h"
#include "Key.h"
#include "Delay.h"

/*
 * ============================================================================
 * 正计时功能模块 - 详细注释版
 * ============================================================================
 * 
 * 【整体逻辑说明】
 * 这个模块实现了一个"秒表"功能，就像体育老师用的那种：
 * - 按开始 → 数字开始跳动（每秒+1）
 * - 按暂停 → 数字停住
 * - 按继续 → 数字继续跳动
 * - 按退出 → 清零并返回
 * 
 * 【程序执行流程】
 * main.c调用 TimeCount_Init() → 配置定时器（但不启动）
 * main.c调用 TimeCount_Run()  → 显示界面，启动定时器，进入循环
 *     ↓
 * while(1)循环：
 *     ├─ 读取按键
 *     ├─ Key1 → 暂停→清零→返回
 *     ├─ Key2 → 暂停/继续切换（根据TimeCount_Running状态）
 *     ├─ Key3 → 暂停→显示停止菜单
 *     └─ 刷新显示（如果数值变化）
 * 
 * 【中断流程】（每秒自动执行，与主循环并行）
 * TIM2_IRQHandler → TimeCount_Num++（秒数加1）
 * 
 * ============================================================================
 */

/*
 * ============================================================================
 * 【知识点：TimeCount_Running 状态标志】
 * ============================================================================
 * 
 * 【作用】
 * TimeCount_Running 是一个"状态标志变量"，用来记录定时器当前是否在运行。
 * 就像红绿灯：
 *   TimeCount_Running = 1（绿灯）→ 定时器在运行，时间在走
 *   TimeCount_Running = 0（红灯）→ 定时器已暂停，时间停住
 * 
 * 【为什么需要它？】
 * 当用户按Key2时，程序需要知道当前是"暂停"还是"继续"状态：
 *   - 如果在运行 → 执行暂停
 *   - 如果已暂停 → 执行继续
 * 
 * 【代码示例】
 * if (TimeCount_Running)     // 如果正在运行
 * {
 *     TimeCount_Pause();      // 暂停
 *     OLED_ShowString(...);   // 显示"Key2:Run"（提示按Key2继续）
 * }
 * else                        // 如果已暂停
 * {
 *     TimeCount_Start();      // 继续
 *     OLED_ShowString(...);   // 显示"Key2:Pause"（提示按Key2暂停）
 * }
 * 
 * 【static关键字】
 * static表示这个变量只在TimeCount.c文件内可见，其他文件无法访问。
 * 这样可以防止命名冲突，也符合"封装"的思想。
 * ============================================================================
 */

// 计时变量，volatile防止编译器优化
// 注意：不是static，因为要在stm32f10x_it.c的中断服务函数中访问
volatile uint16_t TimeCount_Num = 0;

// 定时器运行状态标志
// 0 = 暂停/停止，1 = 正在运行
static uint8_t TimeCount_Running = 0;

/**
  * 函    数：正计时初始化
  * 参    数：无
  * 返 回 值：无
  * 说    明：配置TIM2定时器，1秒中断一次，但不启动
  */
void TimeCount_Init(void)
{
    // 如果已经初始化过，不要重复初始化NVIC（避免中断优先级被覆盖）
    static uint8_t isInitialized = 0;
    
    /* 开启TIM2时钟 */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2, ENABLE);
    
    /* 选择内部时钟源 */
    TIM_InternalClockConfig(TIM2);
    
    /* 时基单元初始化 */
    TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStructure;
    TIM_TimeBaseInitStructure.TIM_ClockDivision = TIM_CKD_DIV1;
    TIM_TimeBaseInitStructure.TIM_CounterMode = TIM_CounterMode_Up;  // 向上计数
    TIM_TimeBaseInitStructure.TIM_Period = 10000 - 1;      // ARR = 9999
    TIM_TimeBaseInitStructure.TIM_Prescaler = 7200 - 1;    // PSC = 7199
    TIM_TimeBaseInitStructure.TIM_RepetitionCounter = 0;
    TIM_TimeBaseInit(TIM2, &TIM_TimeBaseInitStructure);
    
    /* 清除更新标志位（避免初始化后立即进入中断） */
    TIM_ClearFlag(TIM2, TIM_FLAG_Update);
    
    /* 开启更新中断 */
    TIM_ITConfig(TIM2, TIM_IT_Update, ENABLE);
    
    /* NVIC配置（只执行一次） */
    if (!isInitialized)
    {
        NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
        
        NVIC_InitTypeDef NVIC_InitStructure;
        NVIC_InitStructure.NVIC_IRQChannel = TIM2_IRQn;
        NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
        NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
        NVIC_InitStructure.NVIC_IRQChannelSubPriority = 1;
        NVIC_Init(&NVIC_InitStructure);
        
        isInitialized = 1;
    }
    
    /* 初始化状态：定时器关闭，运行标志清零 */
    TIM_Cmd(TIM2, DISABLE);     // 关闭定时器
    TimeCount_Running = 0;      // 状态：未运行
}

/**
  * 函    数：启动正计时
  * 参    数：无
  * 返 回 值：无
  * 说    明：启动定时器，设置运行标志为1
  */
void TimeCount_Start(void)
{
    TIM_Cmd(TIM2, ENABLE);      // 启动定时器
    TimeCount_Running = 1;      // 设置状态：正在运行
}

/**
  * 函    数：暂停正计时
  * 参    数：无
  * 返 回 值：无
  * 说    明：停止定时器，设置运行标志为0
  */
void TimeCount_Pause(void)
{
    TIM_Cmd(TIM2, DISABLE);     // 停止定时器
    TimeCount_Running = 0;      // 设置状态：已暂停
}

/**
  * 函    数：获取当前计数值
  * 参    数：无
  * 返 回 值：当前秒数
  */
uint16_t TimeCount_GetValue(void)
{
    return TimeCount_Num;
}

/**
  * 函    数：设置计数值
  * 参    数：value 要设置的值
  * 返 回 值：无
  */
void TimeCount_SetValue(uint16_t value)
{
    TimeCount_Num = value;
}

/**
  * 函    数：清零计数值
  * 参    数：无
  * 返 回 值：无
  */
void TimeCount_Clear(void)
{
    TimeCount_Num = 0;
}

/**
  * 函    数：正计时主运行函数
  * 参    数：无
  * 返 回 值：无
  * 说    明：进入后循环显示时间，处理按键，直到Key1退出
  * 
  * 【执行流程】
  * 1. 显示界面（标题、时间、按键提示）
  * 2. 启动定时器
  * 3. 进入while(1)循环：
  *    - 读取按键
  *    - Key1：暂停→清零→退出函数
  *    - Key2：根据TimeCount_Running状态，暂停或继续
  *    - Key3：暂停→进入停止菜单
  *    - 刷新显示（如果时间变化）
  *    - 延时10ms
  */
void TimeCount_Run(void)
{
    uint8_t key;
    uint16_t lastNum = 0xFFFF;  // 上次显示的值，用于优化刷新
    
    /* 步骤1：清屏并显示初始界面 */
    OLED_Clear();
    OLED_ShowString(1, 1, "TimeCount");     // 标题
    OLED_ShowString(2, 1, "Time:");          // "时间："标签
    OLED_ShowString(4, 1, "Key2:Pause");     // 提示：Key2暂停
    OLED_ShowString(4, 11, "Key3:Stop");     // 提示：Key3停止
    
    /* 步骤2：启动定时器 */
    TimeCount_Start();  // 启动定时器，TimeCount_Running = 1
    
    /* 步骤3：主循环 */
    while (1)
    {
        /* 3.1 读取按键 */
        key = Key_GetNum();
        
        /* 3.2 处理Key1：退出 */
        if (key == 1)
        {
            TimeCount_Pause();      // 暂停定时器
            TimeCount_Clear();      // 清零
            OLED_Clear();
            return;                 // 退出函数，返回main.c
        }
        /* 3.3 处理Key2：暂停/继续切换 */
        else if (key == 2)
        {
            /*
             * 【TimeCount_Running的作用体现】
             * 根据当前状态决定是暂停还是继续
             */
            if (TimeCount_Running)  // 如果正在运行
            {
                TimeCount_Pause();              // 暂停
                OLED_ShowString(4, 1, "Key2:Run ");  // 提示变成"继续"
            }
            else  // 如果已暂停
            {
                TimeCount_Start();              // 继续
                OLED_ShowString(4, 1, "Key2:Pause"); // 提示变成"暂停"
            }
        }
        /* 3.4 处理Key3：停止菜单 */
        else if (key == 3)
        {
            TimeCount_Pause();          // 先暂停
            TimeCount_StopMenu();       // 进入停止菜单
            
            /* 从停止菜单返回后，恢复显示 */
            OLED_Clear();
            OLED_ShowString(1, 1, "TimeCount");
            OLED_ShowString(2, 1, "Time:");
            OLED_ShowString(4, 1, "Key2:Pause");
            OLED_ShowString(4, 11, "Key3:Stop");
        }
        
        /* 3.5 刷新显示（只有数值变化时才刷新，避免闪烁） */
        if (TimeCount_Num != lastNum)
        {
            lastNum = TimeCount_Num;
            OLED_ShowNum(2, 7, TimeCount_Num, 5);  // 显示当前秒数
        }
        
        /* 3.6 延时10ms，降低CPU占用 */
        Delay_ms(10);
    }
}

/**
  * 函    数：停止菜单
  * 参    数：无
  * 返 回 值：无
  * 说    明：暂停状态下的选项菜单
  * 
  * 【执行流程】
  * 显示当前时间和选项 → 等待按键：
  *   - Key1：清零并退出（返回TimeCount_Run，然后返回main）
  *   - Key2：继续计时（返回TimeCount_Run的主循环）
  */
void TimeCount_StopMenu(void)
{
    uint8_t key;
    
    /* 显示停止菜单界面 */
    OLED_Clear();
    OLED_ShowString(1, 1, "TimeCount");
    OLED_ShowString(2, 1, "Time:");
    OLED_ShowNum(2, 7, TimeCount_Num, 5);    // 显示暂停时的时间
    OLED_ShowString(4, 1, "Key1:Exit");      // 退出并清零
    OLED_ShowString(4, 11, "Key2:Run");      // 继续计时
    
    /* 等待按键 */
    while (1)
    {
        key = Key_GetNum();
        
        if (key == 1)  // 退出并清零
        {
            TimeCount_Clear();      // 清零
            return;                 // 返回TimeCount_Run
        }
        else if (key == 2)  // 继续计时
        {
            TimeCount_Start();      // 启动（TimeCount_Running = 1）
            return;                 // 返回TimeCount_Run的主循环
        }
        
        Delay_ms(10);
    }
}

/* ============================================================================
 * 以下函数为了兼容旧代码，实际不再使用
 * ============================================================================ */

void TimeCount_RunPause(void)
{
    // 旧函数，不再使用
}

void TimeCount_Stop(void)
{
    // 旧函数，不再使用
}

uint16_t TimeCount_GetNum(void)
{
    return TimeCount_GetValue();
}

void TIM2_IRQHandler(void)
{
    if (TIM_GetITStatus(TIM2, TIM_IT_Update) == SET)
    {
        TimeCount_Num++;  // 秒数加1
        TIM_ClearITPendingBit(TIM2, TIM_IT_Update);  // 清除中断标志
    }
}

