#ifndef __USART_H
#define __USART_H

#include "ch32v00x.h"

// 函数声明
void USART1_Init(void);
void USART1_SendBuffer(USART_TypeDef* USARTx, volatile uint8_t *buf, uint16_t len);
void USART1_RxFinish(void);  // 处理外部调试，内部调试，语音没有问题

// 外部变量声明（供中断处理函数使用）
extern volatile uint8_t RxBuffer[21];
extern volatile uint8_t TxBuffer[21];
extern volatile uint8_t TxCnt, RxCnt;
extern volatile uint8_t in_handler;
extern volatile uint8_t rxne_set;
extern volatile uint8_t got21bytes;
extern volatile uint8_t Rx_Finish_Flag;

#endif /* __USART_H */
