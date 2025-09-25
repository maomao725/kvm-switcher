#include "debug.h"
#include "API.h"
#include "SwitchLogic.h"
#include "USART.h"

vu8 RxBuffer[PackSize] = {0xAA, 0x00, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x55};
vu8 TxBuffer[PackSize] = {0xBB, 0x00, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x66};
vu8 TxCnt = 0, RxCnt = 0;
// vu8 Rxfinish = 0;

void USART1_RxFinish(void)
{
    if(RxBuffer[3] == 0x01)
    {
        AllSW_ToA();
        TxBuffer[3] = 0x01, TxBuffer[19] = 0xBA;
        USART1_SendBuffer(USART1, TxBuffer, PackSize);
    }
    else
    {
        AllSW_ToB();
        TxBuffer[3] = 0x00, TxBuffer[19] = 0xB9;
        USART1_SendBuffer(USART1, TxBuffer, PackSize);
    }
}

// 注意：该芯片只有一个USART串口，此时连接MCU与ESP32，CI-33T转USB
// USART1_IRQHandler已移动到ch32v00x_it.c中统一管理，避免符号冲突

void CI33T_Init(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD, ENABLE);
    GPIO_InitTypeDef GPIO_InitStructure;
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_2;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    GPIO_WriteBit(GPIOD, GPIO_Pin_2, Bit_RESET);  // A�豸�͵�ƽ��B�豸�ߵ�ƽ
}

uint8_t CI33T_Read(void)
{
    if(GPIO_ReadInputDataBit(GPIOD, GPIO_Pin_4)) return 1;
    else return 0;
}