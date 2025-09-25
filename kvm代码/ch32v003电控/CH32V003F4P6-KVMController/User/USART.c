#include "debug.h"
#include "SwitchLogic.h"

#define PackSize 21

vu8 RxBuffer[PackSize] = {0xAA, 0x00, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x55};
vu8 TxBuffer[PackSize] = {0xBB, 0x00, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x66};
vu8 TxCnt = 0, RxCnt = 0;

// 中断方法在ch32v00x_it.c中定义

void USART1_Init(void)
{
    GPIO_InitTypeDef  GPIO_InitStructure = {0};
    USART_InitTypeDef USART_InitStructure = {0};
    NVIC_InitTypeDef NVIC_InitStructure = {0};

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOD | RCC_APB2Periph_USART1, ENABLE);
   // printf("USART1 clock enabled: %d\n", RCC->APB2PCENR & RCC_APB2Periph_USART1);  // ������ Ӧ��ʾUSART1����ʱ��

    /* USART1 TX-->D.5   RX-->D.6 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_5;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_10MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_PP;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_6;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_IN_FLOATING;
    GPIO_Init(GPIOD, &GPIO_InitStructure);
 //   printf("PD5 mode: %d\n", GPIOD->CFGLR & 0xF);  // ������ Ӧ��ʾ 8 (AF_PP)
  //  printf("PD6 mode: %d\n", GPIOD->CFGLR >> 24 & 0xF);  // ������ Ӧ��ʾ 4 (IN_FLOATING)

    USART_InitStructure.USART_BaudRate = 115200;
    USART_InitStructure.USART_WordLength = USART_WordLength_8b;
    USART_InitStructure.USART_StopBits = USART_StopBits_1;
    USART_InitStructure.USART_Parity = USART_Parity_No;
    USART_InitStructure.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
    USART_InitStructure.USART_Mode = USART_Mode_Tx | USART_Mode_Rx;
    USART_Init(USART1, &USART_InitStructure);
 //   printf("USART1 RXNE IT enabled: %d\n", USART1->CTLR1 & USART_CTLR1_RXNEIE);  // ������ ��� USART �ж�ʹ��

    NVIC_InitStructure.NVIC_IRQChannel = USART1_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority = 0;
    NVIC_InitStructure.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    // ���� NVIC �Ĵ�����ַ�������� Cortex-M0/M3/M4��
 //   #define NVIC_ISER    (*((volatile uint32_t*)0xE000E100))
    // ��� USART1 �ж��Ƿ�ʹ��
 //   uint8_t usart1_enabled = (NVIC_ISER & (1 << USART1_IRQn)) ? 1 : 0;
 //   printf("USART1 IRQ enabled: %d\n", usart1_enabled);
    // ������ ȷ�� NVIC ����

    // ʹ�ܽ����жϺʹ����ж�
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);  // �����ж�
    // USART_ITConfig(USART1, USART_IT_ORE | USART_IT_FE | USART_IT_NE, ENABLE); // �����ж�
    NVIC_EnableIRQ(USART1_IRQn);                    // NVICʹ��

    USART_Cmd(USART1, ENABLE);

    // ������ ȷ�ϲ�����
    uint32_t baud = SystemCoreClock / (16 * 115200);
    printf("USART1 BRR: 0x%X\n", USART1->BRR);
    printf("Expected BRR: 0x%X\n", baud);
}

void USART1_SendBuffer(USART_TypeDef* USARTx, volatile uint8_t *buf, uint16_t len) 
{
    for (uint16_t i = 0; i < len; i++) 
    {
        USARTx->DATAR = buf[i];
        while ((USARTx->STATR & USART_FLAG_TXE) == 0); // �ȴ��������
    }
}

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

vu8 in_handler = 0;
vu8 rxne_set = 0;
vu8 got21bytes = 0;
vu8 Rx_Finish_Flag = 0;

// 注意：该芯片只有一个USART串口，此时连接MCU与ESP32，CI-33T转USB
// USART1_IRQHandler已移动到ch32v00x_it.c中定义