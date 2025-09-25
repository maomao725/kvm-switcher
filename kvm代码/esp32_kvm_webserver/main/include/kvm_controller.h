/**
 * KVM控制器头文件
 * 功能: 管理HDMI通道切换和自动切换逻辑
 */

#ifndef KVM_CONTROLLER_H
#define KVM_CONTROLLER_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

// KVM状态结构
typedef struct {
    int current_channel;            // 当前通道 (1-16)
    bool auto_switch_enabled;       // 自动切换启用状态
    int auto_switch_interval;       // 自动切换间隔（秒）
    bool device_connected;          // 设备连接状态
    uint32_t last_switch_time;      // 最后切换时间
    uint32_t switch_count;          // 切换次数
} kvm_status_t;

/**
 * 初始化KVM控制器
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t kvm_controller_init(void);

/**
 * 反初始化KVM控制器
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t kvm_controller_deinit(void);

/**
 * 切换HDMI通道
 * @param channel 通道号 (1-16)
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t kvm_switch_channel(int channel);

/**
 * 设置自动切换
 * @param enabled 是否启用自动切换
 * @param interval_seconds 切换间隔（秒）
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t kvm_set_auto_switch(bool enabled, int interval_seconds);

/**
 * 获取KVM状态
 * @return KVM状态结构体指针
 */
const kvm_status_t* kvm_get_status(void);

/**
 * 获取当前通道
 * @return 当前通道号
 */
int kvm_get_current_channel(void);

/**
 * 检查设备连接状态
 * @return true 已连接，false 未连接
 */
bool kvm_is_device_connected(void);

/**
 * 重置KVM状态
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t kvm_reset_status(void);

#ifdef __cplusplus
}
#endif

#endif // KVM_CONTROLLER_H
