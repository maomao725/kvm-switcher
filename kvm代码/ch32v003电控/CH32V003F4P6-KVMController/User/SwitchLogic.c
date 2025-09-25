#include "debug.h"
#include "SwitchLogic.h"

// D3-442EN#   C0-442SEL(usbportA#)   C6-334RST#
#define _442EN  GPIO_Pin_3
#define SEL442  GPIO_Pin_0
#define _334RST GPIO_Pin_6

void USBSW_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = _442EN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = SEL442 | _334RST;
    GPIO_Init(GPIOC, &GPIO_InitStructure);
    printf("Done: USBSW_Init .\r\n");
}

void USBSW_ToA(void)
{
    GPIO_WriteBit(GPIOD, _442EN, Bit_SET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOC, SEL442, Bit_RESET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOD, _442EN, Bit_RESET);
    Delay_Ms(1);
    printf("Done: USBSW_ToA .\r\n");
}

void USBSW_ToB(void)
{
    GPIO_WriteBit(GPIOC, SEL442, Bit_SET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOC, _442EN, Bit_RESET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOC, SEL442, Bit_SET);
    Delay_Ms(1);
    printf("Done: USBSW_ToB .\r\n");
}

void USBHUB_Reset(void)
{
    GPIO_WriteBit(GPIOD, _334RST, Bit_SET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOC, _334RST, Bit_SET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOD, _334RST, Bit_RESET);
    Delay_Ms(1);
    printf("Done: USBHUB_Rst .\r\n");
}

// C7-EN1#   C4-SEL1(hdmiportA#)   C3-EN2#   C5-SEL2(hdmiportA#)
#define _EN1 GPIO_Pin_7
#define SEL1 GPIO_Pin_4
#define _EN2 GPIO_Pin_3
#define SEL2 GPIO_Pin_5

void VideoSW_ToA(void)
{
    GPIO_WriteBit(GPIOC, _EN2, Bit_SET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOC, _EN1, Bit_SET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOC, SEL2, Bit_RESET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOC, SEL1, Bit_RESET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOC, _EN2, Bit_RESET);  // 切换后，先启用 DDC，再启用视频
    Delay_Ms(10);  // 短暂延时，让DDC稳定
    GPIO_WriteBit(GPIOC, _EN1, Bit_RESET);
    Delay_Ms(1);
    printf("Done: VideoSW_ToA .\r\n");
}

void VideoSW_ToB(void)
{
    GPIO_WriteBit(GPIOC, _EN2, Bit_SET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOC, _EN1, Bit_SET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOC, SEL2, Bit_SET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOC, SEL1, Bit_SET);
    Delay_Ms(1);
    GPIO_WriteBit(GPIOC, _EN2, Bit_RESET);
    Delay_Ms(10);
    GPIO_WriteBit(GPIOC, _EN1, Bit_RESET);
    Delay_Ms(1);
    printf("Done: VideoSW_ToB .\r\n");
}

void VideoSW_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = _EN1 | SEL1 | _EN2 | SEL2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    printf("Done: VideoSW_Init .\r\n");
}

void AllSW_Init(void)
{
    USBSW_Init();
    VideoSW_Init();
    USBHUB_Reset();
}

void AllSW_ToA(void)
{
    USBSW_ToA();
    VideoSW_ToA();
}

void AllSW_ToB(void)
{
    USBSW_ToB();
    VideoSW_ToB();
}
