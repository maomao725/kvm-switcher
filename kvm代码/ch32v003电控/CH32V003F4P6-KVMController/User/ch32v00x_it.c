/********************************** (C) COPYRIGHT *******************************
 * File Name          : ch32v00x_it.c
 * Author             : WCH
 * Version            : V1.0.0
 * Date               : 2023/12/25
 * Description        : Main Interrupt Service Routines.
*********************************************************************************
* Copyright (c) 2021 Nanjing Qinheng Microelectronics Co., Ltd.
* Attention: This software (modified or not) and binary are used for 
* microcontroller manufactured by Nanjing Qinheng Microelectronics.
*******************************************************************************/
#include <ch32v00x_it.h>
#include "USART.h"
#include "SwitchLogic.h"

void NMI_Handler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void HardFault_Handler(void) __attribute__((interrupt("WCH-Interrupt-fast")));
void USART1_IRQHandler(void) __attribute__((interrupt("WCH-Interrupt-fast")));

/*********************************************************************
 * @fn      NMI_Handler
 *
 * @brief   This function handles NMI exception.
 *
 * @return  none
 */
void NMI_Handler(void)
{
  while (1)
  {
  }
}

/*********************************************************************
 * @fn      HardFault_Handler
 *
 * @brief   This function handles Hard Fault exception.
 *
 * @return  none
 */
void HardFault_Handler(void)
{
  NVIC_SystemReset();
  while (1)
  {
  }
}

/*********************************************************************
 * @fn      USART1_IRQHandler
 *
 * @brief   This function handles USART1 global interrupt.
 *
 * @return  none
 */
void USART1_IRQHandler(void)
{
    extern vu8 RxBuffer[21];
    extern vu8 TxCnt, RxCnt;
    extern vu8 in_handler;
    extern vu8 rxne_set;
    extern vu8 got21bytes;
    extern vu8 Rx_Finish_Flag;
    extern volatile uint32_t usart_rx_timeout; // Use timeout counter from main.c

    // This flag is for debugging, can be removed.
    in_handler = 1;

    if(USART_GetITStatus(USART1, USART_IT_RXNE) != RESET)
    {
        usart_rx_timeout = 0; // Reset timeout on new byte received
        rxne_set = 1;

        // Directly read data, this also clears the RXNE interrupt flag
        RxBuffer[RxCnt++] = USART_ReceiveData(USART1);

        // When 21 bytes are received, handle the packet
        if(RxCnt >= 21)
        {
            got21bytes = 1;
            RxCnt = 0;  // Reset counter for the next packet
            Rx_Finish_Flag = 1; // Set flag for main loop to process
        }
    }
}


