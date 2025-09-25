#ifndef __CH339F_H
#define __CH339F_H

#include "ch32v20x.h"
#include "config.h"

// CH339F寄存器定义
#define CH339F_CTRL_REG    0x00
#define CH339F_STATUS_REG  0x01
#define CH339F_PD_REG      0x02

// CH339F初始化
void CH339F_Init(void);

// 读取CH339F状态
uint8_t CH339F_ReadStatus(void);

// 读取PD状态
uint8_t CH339F_ReadPDStatus(void);

// 配置CH339F
void CH339F_Config(uint8_t config);

#endif 