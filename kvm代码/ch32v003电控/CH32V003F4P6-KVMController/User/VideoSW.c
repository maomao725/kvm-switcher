#include "debug.h"
#include "VideoSW.h"

// C7-EN1#   C4-SEL1(hdmiportA#)   C3-EN2#   C5-SEL2(hdmiportA#)
#define _EN1 GPIO_Pin_7
#define SEL1 GPIO_Pin_4
#define _EN2 GPIO_Pin_3
#define SEL2 GPIO_Pin_5

void VideoSW_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOC, ENABLE);
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = _EN1 | SEL1 | _EN2 | SEL2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    printf("Done: VideoSW_Init .\r\n");
    
    Delay_Ms(10);  // 短暂延时，让GPIO稳定
    VideoSW_ToA();  //设置默认上电后切换到设备A

}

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
