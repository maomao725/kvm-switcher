#include "ch32v20x.h"
#include "config.h"

// 全局变量
uint8_t current_mode = MODE_AUTO;
uint8_t current_device = 0;
uint8_t device_connected[4] = {0};

// 初始化系统
void SystemInit(void) {
    RCC_DeInit();
    RCC_HSEConfig(RCC_HSE_ON);
    while(RCC_GetFlagStatus(RCC_FLAG_HSERDY) == RESET);
    RCC_PLLConfig(RCC_PLLSource_HSE_Div1, RCC_PLLMul_9);
    RCC_PLLCmd(ENABLE);
    while(RCC_GetFlagStatus(RCC_FLAG_PLLRDY) == RESET);
    RCC_SYSCLKConfig(RCC_SYSCLKSource_PLLCLK);
    while(RCC_GetSYSCLKSource() != 0x08);
}

// 初始化外设
void PeripheralInit(void) {
    GPIO_InitTypeDef GPIO_InitStructure;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB, ENABLE);
    
    GPIO_InitStructure.GPIO_Pin = (1<<USB_SWITCH_PIN) | (1<<VIDEO_SWITCH_PIN);
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);
}

// 设备检测
uint8_t DetectDevice(uint8_t port) {
    // 检测设备类型
    return DEV_TYPE_PC; // 示例返回值
}

// 切换设备
void SwitchDevice(uint8_t device) {
    if(device_connected[device]) {
        // 切换USB
        GPIO_WriteBit(GPIOA, 1<<USB_SWITCH_PIN, device);
        // 切换视频
        GPIO_WriteBit(GPIOA, 1<<VIDEO_SWITCH_PIN, device);
        current_device = device;
    }
}

// 主循环
int main(void) {
    SystemInit();
    PeripheralInit();
    
    while(1) {
        // 检测设备连接状态
        for(uint8_t i=0; i<4; i++) {
            device_connected[i] = DetectDevice(i);
        }
        
        // 根据模式处理
        switch(current_mode) {
            case MODE_AUTO:
                // 自动切换逻辑
                break;
            case MODE_MANUAL:
                // 手动切换逻辑
                break;
            case MODE_AI:
                // AI切换逻辑
                break;
        }
    }
} 