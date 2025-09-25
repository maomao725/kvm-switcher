#ifndef __CONFIG_H
#define __CONFIG_H

// 系统配置
#define SYS_CLK 144000000
#define BT_ENABLED 1
#define AI_ENABLED 1

// 引脚定义
#define USB_SWITCH_PIN 0
#define VIDEO_SWITCH_PIN 1
#define BT_RESET_PIN 2
#define AI_RESET_PIN 3

// 通信配置
#define UART_BAUD 115200
#define I2C_SPEED 400000
#define SPI_SPEED 10000000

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