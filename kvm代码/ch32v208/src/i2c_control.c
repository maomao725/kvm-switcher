#include "i2c_control.h"

// I2C初始化
void I2C_Init(void) {
    GPIO_InitTypeDef GPIO_InitStructure = {0};
    I2C_InitTypeDef I2C_InitStructure = {0};
    
    // 使能I2C和GPIO时钟
    RCC_APB1PeriphClockCmd(CH339F_I2C_RCC, ENABLE);
    RCC_APB2PeriphClockCmd(CH339F_GPIO_RCC, ENABLE);
    
    // 配置I2C引脚
    GPIO_InitStructure.GPIO_Pin = CH339F_SCL_PIN | CH339F_SDA_PIN;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_InitStructure.GPIO_Mode = GPIO_Mode_AF_OD;
    GPIO_Init(CH339F_GPIO, &GPIO_InitStructure);
    
    // 配置I2C
    I2C_InitStructure.I2C_Mode = I2C_Mode_I2C;
    I2C_InitStructure.I2C_DutyCycle = I2C_DutyCycle_2;
    I2C_InitStructure.I2C_OwnAddress1 = 0x00;
    I2C_InitStructure.I2C_Ack = I2C_Ack_Enable;
    I2C_InitStructure.I2C_AcknowledgedAddress = I2C_AcknowledgedAddress_7bit;
    I2C_InitStructure.I2C_ClockSpeed = I2C_SPEED;
    
    I2C_Init(CH339F_I2C, &I2C_InitStructure);
    I2C_Cmd(CH339F_I2C, ENABLE);
}

// I2C写寄存器
uint8_t I2C_WriteReg(uint8_t reg, uint8_t data) {
    while(I2C_GetFlagStatus(CH339F_I2C, I2C_FLAG_BUSY));
    
    // 发送起始信号
    I2C_GenerateSTART(CH339F_I2C, ENABLE);
    while(!I2C_CheckEvent(CH339F_I2C, I2C_EVENT_MASTER_MODE_SELECT));
    
    // 发送设备地址
    I2C_Send7bitAddress(CH339F_I2C, CH339F_ADDR, I2C_Direction_Transmitter);
    while(!I2C_CheckEvent(CH339F_I2C, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED));
    
    // 发送寄存器地址
    I2C_SendData(CH339F_I2C, reg);
    while(!I2C_CheckEvent(CH339F_I2C, I2C_EVENT_MASTER_BYTE_TRANSMITTED));
    
    // 发送数据
    I2C_SendData(CH339F_I2C, data);
    while(!I2C_CheckEvent(CH339F_I2C, I2C_EVENT_MASTER_BYTE_TRANSMITTED));
    
    // 发送停止信号
    I2C_GenerateSTOP(CH339F_I2C, ENABLE);
    
    return 0;
}

// I2C读寄存器
uint8_t I2C_ReadReg(uint8_t reg) {
    uint8_t data;
    
    while(I2C_GetFlagStatus(CH339F_I2C, I2C_FLAG_BUSY));
    
    // 发送起始信号
    I2C_GenerateSTART(CH339F_I2C, ENABLE);
    while(!I2C_CheckEvent(CH339F_I2C, I2C_EVENT_MASTER_MODE_SELECT));
    
    // 发送设备地址(写)
    I2C_Send7bitAddress(CH339F_I2C, CH339F_ADDR, I2C_Direction_Transmitter);
    while(!I2C_CheckEvent(CH339F_I2C, I2C_EVENT_MASTER_TRANSMITTER_MODE_SELECTED));
    
    // 发送寄存器地址
    I2C_SendData(CH339F_I2C, reg);
    while(!I2C_CheckEvent(CH339F_I2C, I2C_EVENT_MASTER_BYTE_TRANSMITTED));
    
    // 重新发送起始信号
    I2C_GenerateSTART(CH339F_I2C, ENABLE);
    while(!I2C_CheckEvent(CH339F_I2C, I2C_EVENT_MASTER_MODE_SELECT));
    
    // 发送设备地址(读)
    I2C_Send7bitAddress(CH339F_I2C, CH339F_ADDR, I2C_Direction_Receiver);
    while(!I2C_CheckEvent(CH339F_I2C, I2C_EVENT_MASTER_RECEIVER_MODE_SELECTED));
    
    // 禁用应答
    I2C_AcknowledgeConfig(CH339F_I2C, DISABLE);
    
    // 等待数据接收完成
    while(!I2C_CheckEvent(CH339F_I2C, I2C_EVENT_MASTER_BYTE_RECEIVED));
    data = I2C_ReceiveData(CH339F_I2C);
    
    // 发送停止信号
    I2C_GenerateSTOP(CH339F_I2C, ENABLE);
    
    // 重新使能应答
    I2C_AcknowledgeConfig(CH339F_I2C, ENABLE);
    
    return data;
} 