#include "ch32v00x.h"
#include "ch32v00x_gpio.h"
#include "ch32v00x_exti.h"
#include "ch32v00x_rcc.h"
#include "debug.h"

#include "USART.h"
#include "SwitchLogic.h"
#include "Detect.h"
#include "OLED.h"
#include "InnerFlash.h"

// #define SYSTEM_CORE_CLOCK 24000000 // ϵͳʱ�Ӷ��壨����ʵ��24MHz���ã�

// vu32 sys_tick_count = 0;  // ʹ��ci33t(pa0) -> mcu(pd2) �ⲿ�ж�handler ��ȫ�ּ�����
// vu8 exti_enabled = 0;  // �ϵ�=0�� ����ʱ=1��   ->����ci33t(pa0) -> mcu(pd2) �ⲿ�ж�
// extern vu8 TxBuffer[21];

extern vu8 in_handler;
extern vu8 rxne_set;
extern vu8 got21bytes;
extern vu8 Rx_Finish_Flag;
extern vu8 RxCnt;

volatile uint32_t usart_rx_timeout = 0; // Timeout counter for USART RX

int main(void)
{
    // �� main() ��ͷ���ÿ��Ź�
    // IWDG->CTLR = 0x5555;  // �������ʿ��Ź��Ĵ���
    // IWDG->CTLR = 0xAAAA;  // ι������ֹ������λ��
    // IWDG->CTLR = 0xCCCC;  // ���ÿ��Ź�
    // �ֶ�����SysTick
    // SysTick->CMP = (SYSTEM_CORE_CLOCK / 1000) - 1;
    // Sy1sTick->CNT = 0;
    // SysTick->CTLR = 0x0B; // ʹ��HCLK, �Զ�����, ʹ���ж�
    // NVIC_EnableIRQ(SysTicK_IRQn);

    __enable_irq();

    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_1);
    SystemCoreClockUpdate();

    Delay_Init();
    USART1_Init();

    #if (SDI_PRINT == SDI_PR_OPEN)
    SDI_Printf_Enable();
    #else
    USART_Printf_Init(115200);
    #endif
    printf("SystemClk:%d\r\n",SystemCoreClock);
    printf("MCU Running!\r\n");

    AllSW_Init();
    Key_SW_Init();
    CI33T_Init_Step1();
    
    OLED_Init();
    OLED_Clear();

    OLED_ShowString(0, 0, "~~~SKVM~~~", OLED_8X16);
    
    AllSW_ToA();
    Delay_Ms(1000); // ��ʱ1�룬��ֹ�յ�ci33tģ���ϵ�ı��أ���ֹ�󴥷��ⲿ�жϣ�
    CI33T_Init_Step2();

    while(1)
    {
        // (!exti_enabled && (sys_tick_count >= 1000)) {
        //     NVIC_EnableIRQ(EXTI7_0_IRQn);  // ʹ���ⲿ�ж�
        //     exti_enabled = 1;              // ���ñ�־λ
        //     CI33T_Init_Step2();
        //     //SysTick->CTLR = 0;  // ϵͳ�δ�ʹ����ɣ����Ӳ���֮�� ���� ����SysTick�Խ�ʡ����
        // }

        Key_Scan_n_Action();
        CI33T_Scan_n_Action();

        // Check for USART RX Timeout
        if(RxCnt > 0)
        {
            // This timeout value is arbitrary and depends on the main loop execution speed.
            // It should be long enough to not trigger during a valid reception.
            // Adjust this value if needed. A value around 50ms would be robust.
            // Since there is no SysTick, this is a rough estimation.
            if(usart_rx_timeout++ > 100000)
            {
                RxCnt = 0; // Timeout, reset receiver
                usart_rx_timeout = 0;
                printf("USART RX Timeout!\r\n");
            }
        }
        if(Rx_Finish_Flag)
        {
            usart_rx_timeout = 0; // Reset timeout counter after successful reception
            USART1_RxFinish();
            Rx_Finish_Flag = 0; // IMPORTANT: Clear the flag after processing
        }
        if (in_handler)
        {
            in_handler = 0;
            printf("in_handler");
        }
        if (rxne_set)
        {
            rxne_set = 0;
            printf("rxne_set");
        }
        if (got21bytes)
        {
            got21bytes = 0;
            printf("got21bytes");
        }
    }
}

// SysTick �жϴ�������
// void SysTick_Handler(void) {
//     sys_tick_count++; // ÿ1ms����һ�μ���
//     SysTick->SR = 0;  // ��������жϱ�־
// }
