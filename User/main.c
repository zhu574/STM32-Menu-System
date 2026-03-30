#include "stm32f10x.h"                  // Device header
#include "Delay.h"
#include "OLED.h"
#include "Key.h"
#include "NowTime.h"
#include "TimeCount.h"
#include "DHT11.h"

/*
 * ============================================================================
 * 主程序 - 多功能菜单系统（完整版）
 * ============================================================================
 * 
 * 【系统功能】
 * 1. 实时时间显示（第2行）- NowTime_Run()
 * 2. 计时功能（第3行）- 包含正计时和倒计时
 * 3. 温湿度显示（第4行）- DHT11_Run()
 * 
 * 【按键定义】
 * Key1 (PA1)  - 返回主菜单
 * Key2 (PB1)  - 选择功能（切换选中行）
 * Key3 (PB11) - 进入功能
 * 
 * 【菜单结构】
 * 第1行: 功能
 * 第2行: 显示时间  ← 选中时显示"<-"
 * 第3行: 计时
 * 第4行: 温度
 * 
 * 【子菜单-计时】
 * 第1行: 正计时
 * 第2行: 倒计时
 * ============================================================================
 */

// static: 只在当前文件可见，防止与其他文件变量重名冲突
static uint8_t MenuKey = 0;      // 存储按键值
static uint8_t ScreenLine = 2;   // 当前选中的菜单行（2-4）

int main(void)
{
    /* 模块初始化 */
    OLED_Init();        // OLED初始化
    Key_Init();         // 按键初始化
    
    // 显示主菜单
    OLED_StarMenu();
    OLED_LineSelect();  // 显示初始选中标记
    
    while(1)
    {
        MenuKey = Key_GetNum();
        
        // Key1: 返回主菜单
        if(MenuKey == 1)
        {
            OLED_Clear();
            OLED_StarMenu();
            OLED_LineSelect();  // 恢复选中标记
            MenuKey = 0;
        }
        // Key2: 选择功能（切换选中行）
        else if(MenuKey == 2)
        {
            ScreenLine = OLED_LineSelect();
            MenuKey = 0;
        }
        // Key3: 进入功能
        else if(MenuKey == 3)
        {	
            if(ScreenLine == 2)
            {
                // 进入实时时间功能
                NowTime_Run();
            }
            else if(ScreenLine == 3)
            {
                // 进入计时模块子菜单
                OLED_FunctionPage(3);  // 显示计时子菜单
                ScreenLine = 1;        // 子菜单从第1行开始
                OLED_ShowString(1, 10, "<-");  // 显示选中标记
                
                // 子菜单循环
                while(1)
                {
                    MenuKey = Key_GetNum();
                    
                    if(MenuKey == 1)  // Key1返回主菜单
                    {
                        break;
                    }
                    else if(MenuKey == 2)  // Key2选择子功能
                    {
                        // 切换选中行（1-2行）
                        OLED_ShowString(1, 10, "  ");
                        OLED_ShowString(2, 10, "  ");
                        
                        ScreenLine++;
                        if(ScreenLine > 2) ScreenLine = 1;
                        
                        OLED_ShowString(ScreenLine, 10, "<-");
                        MenuKey = 0;
                    }
                    else if(MenuKey == 3)  // Key3进入子功能
                    {	
                        if(ScreenLine == 1)
                        {
                            // 进入正计时功能
                            TimeCount_Init();
                            TimeCount_Run();
                        }
                        else if(ScreenLine == 2)
                        {
                            // 进入倒计时功能
                            Countdown_SetTime();
                        }
                        // 从功能返回后，恢复子菜单显示
                        OLED_FunctionPage(3);
                        OLED_ShowString(1, 10, "  ");
                        OLED_ShowString(2, 10, "  ");
                        OLED_ShowString(ScreenLine, 10, "<-");
                        MenuKey = 0;
                    }
                }
                
                // 返回主菜单
                ScreenLine = 3;  // 恢复计时菜单行
                OLED_Clear();
                OLED_StarMenu();
                OLED_LineSelect();
                OLED_LineSelect();  // 选中第3行
            }
            else if(ScreenLine == 4)
            {
                // 进入温湿度功能
                DHT11_Run();
            }
            
            MenuKey = 0;
        }
    }
}
