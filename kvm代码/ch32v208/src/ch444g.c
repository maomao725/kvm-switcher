#include "ch444g.h"

// CH444G初始化
void CH444G_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    
    // 使能GPIO时钟
    RCC_APB2PeriphClockCmd(CH444G_RCC, ENABLE);
    
    // 配置CH444G控制引脚
    GPIO_InitStructure.GPIO_Pin = CH444G_SEL0_PIN | CH444G_SEL1_PIN | CH444G_EN_PIN;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(CH444G_PORT, &GPIO_InitStructure);
    
    // 默认禁用
    CH444G_Enable(0);
}

// 设置CH444G通道
void CH444G_SetChannel(uint8_t channel) {
    if(channel > 3) return;
    
    // 设置选择引脚
    if(channel & 0x01)
        GPIO_SetBits(CH444G_PORT, CH444G_SEL0_PIN);
    else
        GPIO_ResetBits(CH444G_PORT, CH444G_SEL0_PIN);
        
    if(channel & 0x02)
        GPIO_SetBits(CH444G_PORT, CH444G_SEL1_PIN);
    else
        GPIO_ResetBits(CH444G_PORT, CH444G_SEL1_PIN);
}

// 使能/禁用CH444G
void CH444G_Enable(uint8_t enable) {
    if(enable)
        GPIO_SetBits(CH444G_PORT, CH444G_EN_PIN);
    else
        GPIO_ResetBits(CH444G_PORT, CH444G_EN_PIN);
} 