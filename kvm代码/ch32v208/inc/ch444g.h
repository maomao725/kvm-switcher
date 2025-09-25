#ifndef __CH444G_H
#define __CH444G_H

#include "ch32v20x.h"
#include "config.h"

// CH444G初始化
void CH444G_Init(void);

// 设置CH444G通道
void CH444G_SetChannel(uint8_t channel);

// 使能/禁用CH444G
void CH444G_Enable(uint8_t enable);

#endif 