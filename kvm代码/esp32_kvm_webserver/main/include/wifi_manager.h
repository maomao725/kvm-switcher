/**
 * WiFi管理器头文件
 * 功能: 管理WiFi连接，支持STA和AP模式
 */

#ifndef WIFI_MANAGER_H
#define WIFI_MANAGER_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"
#include "esp_wifi.h"

#ifdef __cplusplus
extern "C" {
#endif

// WiFi状态结构
typedef struct {
    wifi_mode_t mode;           // WiFi模式
    char sta_ssid[33];          // STA模式SSID
    char sta_ip[16];            // STA模式IP地址
    int8_t sta_rssi;            // STA模式信号强度
    char ap_ssid[33];           // AP模式SSID
    char ap_ip[16];             // AP模式IP地址
    int ap_client_count;        // AP模式客户端数量
} wifi_status_t;

// WiFi扫描结果
typedef struct {
    char ssid[33];              // SSID
    int8_t rssi;                // 信号强度
    wifi_auth_mode_t authmode;  // 认证模式
} wifi_scan_result_t;

/**
 * 初始化WiFi管理器
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t wifi_manager_init(void);

/**
 * 启动STA模式
 * @param ssid WiFi网络名称
 * @param password WiFi密码
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t wifi_manager_start_sta(const char* ssid, const char* password);

/**
 * 启动AP模式
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t wifi_manager_start_ap(void);

/**
 * 停止WiFi
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t wifi_manager_stop(void);

/**
 * 获取WiFi状态
 * @return WiFi状态结构体指针
 */
const wifi_status_t* wifi_get_status(void);

/**
 * 扫描WiFi网络
 * @param results 扫描结果数组
 * @param count 输入：数组大小，输出：实际结果数量
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t wifi_manager_scan(wifi_scan_result_t* results, uint16_t* count);

#ifdef __cplusplus
}
#endif

#endif // WIFI_MANAGER_H
