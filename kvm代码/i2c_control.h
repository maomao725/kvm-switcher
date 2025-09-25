#ifndef __I2C_CONTROL_H
#define __I2C_CONTROL_H

#include "ch32v20x.h"

// I2C初始化
void I2C_Init(void);

// I2C写寄存器
uint8_t I2C_WriteReg(uint8_t reg, uint8_t data);

// I2C读寄存器
uint8_t I2C_ReadReg(uint8_t reg);

#endif 