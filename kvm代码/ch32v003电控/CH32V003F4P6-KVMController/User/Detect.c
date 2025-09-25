#include "ch32v00x.h"
#include "ch32v00x_gpio.h"
#include "ch32v00x_exti.h"
#include "ch32v00x_rcc.h"
#include "debug.h"

#include "OLED.h"
#include "SwitchLogic.h"

vu8 KeySWPressed = 0, KeySWState = 1;

void Key_SW_Init()  // 按下为低电平，所以要设置上拉模式（IPU）
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_4;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    GPIO_WriteBit(GPIOD, GPIO_Pin_4, Bit_RESET);  // 初始化为低电平
    KeySWPressed = 0, KeySWState = 1;
}

uint8_t Key_SW_Read()
{
    return GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_4);
}

void Key_Scan_n_Action()
{
    if (Key_SW_Read())  // 检测按键按下
    {
        Delay_Ms(25);
        if (!Key_SW_Read())  // 如果按键之前未被按下
        {
            KeySWPressed = 1;  // 标记按键已按下
            if (KeySWState == 0)
            {
                printf("BTN: \r\n");
                AllSW_ToA();
                KeySWState = 1;  // 这里需要重置状态
            }
            else
            {
                printf("BTN: \r\n");
                AllSW_ToB();
                KeySWState = 0;
            }
        }
    }
    else
    {
        KeySWPressed = 0;  // 如果按键释放，重置按键状态
    }
}

void CI33T_Init_Step1()
{
    // 1. 使能时钟
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_AFIO, ENABLE);
    
    // 2. 配置PD0/2为上拉输入
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_0 | GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    GPIO_WriteBit(GPIOD, GPIO_Pin_0, Bit_RESET);
    GPIO_WriteBit(GPIOD, GPIO_Pin_2, Bit_RESET);
    
    // 3. 配置外部中断
    /*
    EXTI_InitTypeDef EXTI_InitStructure;
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOD, GPIO_PinSource2);  // 映射PD2到EXTI2
    EXTI_InitStructure.EXTI_Line = EXTI_Line2;
    EXTI_InitStructure.EXTI_Mode = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling;  // 双边沿触发
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);
    */
    
    // 4. 此处不能使能中断！！
    // NVIC_EnableIRQ(EXTI7_0_IRQn);
}

void CI33T_Init_Step2()
{
    // 4. 使能中断
    // NVIC_EnableIRQ(EXTI7_0_IRQn);
    EXTI_ClearITPendingBit(EXTI_Line2);  // 清除一次中断标志，防止初始化后立马就进一次中断
}

// ci33t(pa0) -> mcu(pd2) 外部中断handler
/*
void EXTI7_0_IRQHandler(void)
{
    if(EXTI_GetITStatus(EXTI_Line2) != RESET)
    {
        
        // 根据当前电平判断边沿类型
        if(GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_2))  // 上升沿，切到设备2（B）
        {
            printf("ASR: \r\n");
            AllSW_ToB();
        }
        else  // 下降沿，切到设备1（A）
        {
            printf("ASR: \r\n");
            AllSW_ToA();
        }
        EXTI_ClearITPendingBit(EXTI_Line2);  // 清除中断标志
    }
}
*/

/*
vu8 CI33T_SW_LOCK = 0;

void CI33T_Scan_n_Action()
{
    if(GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_0) && CI33T_SW_LOCK == 0)
    {
        Delay_Ms(50);
        if(GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_0))
        {
            printf("ASR: \r\n");
            AllSW_ToA();
            CI33T_SW_LOCK = 1;
        }
    }
    if(!GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_0) && CI33T_SW_LOCK == 1)
    {
        CI33T_SW_LOCK = 0;
    }
    if(GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_2) && CI33T_SW_LOCK == 0)
    {
        Delay_Ms(50);
        if(!GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_2))
        {
            printf("ASR: \r\n");
            AllSW_ToB();
            CI33T_SW_LOCK = 1;
        }
    }
    if(!GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_2) && CI33T_SW_LOCK == 1)
    {
        CI33T_SW_LOCK = 0;
    }
}
*/

// 定义全局状态变量
static uint8_t lockA = 0;
static uint8_t lockB = 0;
void CI33T_Scan_n_Action()
{
    // 监控PD0引脚
    if(GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_0) && !lockA)
    {
        Delay_Ms(50);
        if(GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_0))
        {
            AllSW_ToA();          // 执行A函数
            lockA = 1;    // 锁定A
            lockB = 0;    // 确保B处于未锁定状态
        }
    }
    
    // 监控PD2引脚
    if(GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_2) && !lockB)
    {
        Delay_Ms(50);
        if(GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_2))
        {
            AllSW_ToB();          // 执行B函数
            lockB = 1;    // 锁定B
            lockA = 0;    // 确保A处于未锁定状态
        }
    }
    
    // 解锁机制
    if(lockA && GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_2)) 
    {
        lockA = 0;  // PD2高电平解锁A
    }
    if(lockB && GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_0)) 
    {
        lockB = 0;  // PD0高电平解锁B
    }
}