#include "ch32v20x.h"
#include "config.h"

// USB控制寄存器
#define CH444G_CTRL_REG 0x00
#define CH339F_CTRL_REG 0x01

// USB状态
typedef struct {
    uint8_t connected;
    uint8_t type;
    uint8_t speed;
} usb_status_t;

static usb_status_t usb_status[4] = {0};

// 初始化USB控制器
void usb_controller_init(void) {
    // 初始化CH444G
    I2C_Write(CH444G_CTRL_REG, 0x01); // 使能USB切换
    
    // 初始化CH339F
    I2C_Write(CH339F_CTRL_REG, 0x01); // 使能USB-C
}

// 检测USB设备
void detect_usb_devices(void) {
    for(uint8_t i=0; i<4; i++) {
        uint8_t status = I2C_Read(CH444G_CTRL_REG + i);
        if(status & 0x80) {
            usb_status[i].connected = 1;
            usb_status[i].type = (status >> 4) & 0x0F;
            usb_status[i].speed = status & 0x0F;
        } else {
            usb_status[i].connected = 0;
        }
    }
}

// 切换USB设备
void switch_usb_device(uint8_t device) {
    if(usb_status[device].connected) {
        // 切换CH444G
        I2C_Write(CH444G_CTRL_REG, device);
        // 切换CH339F
        I2C_Write(CH339F_CTRL_REG, device);
    }
}

// 获取USB状态
usb_status_t* get_usb_status(uint8_t device) {
    return &usb_status[device];
}

// I2C写操作
void I2C_Write(uint8_t reg, uint8_t data) {
    // I2C写实现
}

// I2C读操作
uint8_t I2C_Read(uint8_t reg) {
    // I2C读实现
    return 0;
} 