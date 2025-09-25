#include "ch32v20x.h"
#include "config.h"
#include "i2c_control.h"

// ASW3642寄存器定义
#define ASW_CTRL_REG 0x00
#define ASW_STATUS_REG 0x01
#define ASW_EDID_REG 0x02
#define ASW_SEL_REG 0x03

// 视频状态
typedef struct {
    uint8_t connected;
    uint8_t resolution;
    uint8_t format;
} video_status_t;

static video_status_t video_status[4] = {0};

// 初始化视频切换器
void video_switch_init(void) {
    // 初始化I2C
    I2C_Init();
    
    // 初始化ASW3642
    I2C_WriteReg(ASW_CTRL_REG, 0x01); // 使能视频切换
    I2C_WriteReg(ASW_EDID_REG, 0x01); // 加载EDID
}

// 检测视频设备
void detect_video_devices(void) {
    for(uint8_t i=0; i<4; i++) {
        uint8_t status = I2C_ReadReg(ASW_STATUS_REG + i);
        if(status & 0x80) {
            video_status[i].connected = 1;
            video_status[i].resolution = (status >> 4) & 0x0F;
            video_status[i].format = status & 0x0F;
        } else {
            video_status[i].connected = 0;
        }
    }
}

// 切换视频设备
void switch_video_device(uint8_t device) {
    if(video_status[device].connected) {
        // 切换视频源
        I2C_WriteReg(ASW_SEL_REG, device);
        // 更新EDID
        I2C_WriteReg(ASW_EDID_REG, device);
    }
}

// 获取视频状态
video_status_t* get_video_status(uint8_t device) {
    return &video_status[device];
}

// 设置视频分辨率
void set_video_resolution(uint8_t device, uint8_t resolution) {
    if(video_status[device].connected) {
        uint8_t ctrl = I2C_ReadReg(ASW_CTRL_REG);
        ctrl &= 0xF0;
        ctrl |= resolution;
        I2C_WriteReg(ASW_CTRL_REG, ctrl);
        video_status[device].resolution = resolution;
    }
} 