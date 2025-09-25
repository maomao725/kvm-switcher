#ifndef __CONFIG_H
#define __CONFIG_H

#include "ch32v20x.h"
#include "ch32v20x_gpio.h"
#include "ch32v20x_rcc.h"
#include "ch32v20x_i2c.h"

// 系统配置
#define SYS_CLK 144000000
#define BT_ENABLED 1

// 引脚定义
// CH444G控制引脚
#define CH444G_SEL0_PIN GPIO_Pin_0
#define CH444G_SEL1_PIN GPIO_Pin_1
#define CH444G_EN_PIN   GPIO_Pin_2
#define CH444G_PORT     GPIOA
#define CH444G_RCC      RCC_APB2Periph_GPIOA

// CH339F I2C配置
#define CH339F_ADDR     0x50
#define CH339F_I2C       I2C1
#define CH339F_I2C_RCC   RCC_APB1Periph_I2C1
#define CH339F_GPIO      GPIOB
#define CH339F_GPIO_RCC  RCC_APB2Periph_GPIOB
#define CH339F_SCL_PIN   GPIO_Pin_6
#define CH339F_SDA_PIN   GPIO_Pin_7

// ASW3642 I2C配置
#define ASW3642_ADDR    0x70
#define ASW3642_I2C      I2C1
#define ASW3642_I2C_RCC  RCC_APB1Periph_I2C1
#define ASW3642_GPIO     GPIOB
#define ASW3642_GPIO_RCC RCC_APB2Periph_GPIOB
#define ASW3642_SCL_PIN  GPIO_Pin_6
#define ASW3642_SDA_PIN  GPIO_Pin_7

// 通信配置
#define UART_BAUD 115200
#define I2C_SPEED 400000

// 设备类型
#define DEV_TYPE_PC 0x01
#define DEV_TYPE_LAPTOP 0x02
#define DEV_TYPE_PHONE 0x03
#define DEV_TYPE_TABLET 0x04

// 切换模式
#define MODE_AUTO 0
#define MODE_MANUAL 1
#define MODE_AI 2

#endif 