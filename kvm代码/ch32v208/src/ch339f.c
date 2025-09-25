#include "ch339f.h"
#include "i2c_control.h"

// CH339F初始化
void CH339F_Init(void) {
    // 初始化I2C
    I2C_Init();
    
    // 配置CH339F
    CH339F_Config(0x01); // 使能USB-C
}

// 读取CH339F状态
uint8_t CH339F_ReadStatus(void) {
    return I2C_ReadReg(CH339F_STATUS_REG);
}

// 读取PD状态
uint8_t CH339F_ReadPDStatus(void) {
    return I2C_ReadReg(CH339F_PD_REG);
}

// 配置CH339F
void CH339F_Config(uint8_t config) {
    I2C_WriteReg(CH339F_CTRL_REG, config);
} 