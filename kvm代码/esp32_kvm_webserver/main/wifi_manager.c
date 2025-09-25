/**
 * WiFi管理器实现（修复版）
 * 功能: 管理WiFi连接，支持STA和AP模式
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "esp_netif.h"
#include "esp_mac.h"
#include "lwip/err.h"
#include "lwip/sys.h"

#include "wifi_manager.h"

static const char *TAG = "WIFI_MGR";

// WiFi配置
#define DEFAULT_SSID      "ESP32_KVM"
#define DEFAULT_PASSWORD  "12345678"
#define MAX_RETRY_COUNT   5

// WiFi状态
static wifi_status_t s_wifi_status = {0};
static int s_retry_count = 0;

// 网络接口
static esp_netif_t *s_sta_netif = NULL;
static esp_netif_t *s_ap_netif = NULL;

/**
 * WiFi事件处理器
 */
static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                              int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT) {
        switch (event_id) {
            case WIFI_EVENT_STA_START:
                ESP_LOGI(TAG, "WiFi STA启动");
                esp_wifi_connect();
                break;
                
            case WIFI_EVENT_STA_CONNECTED:
                ESP_LOGI(TAG, "WiFi连接成功");
                s_retry_count = 0;
                s_wifi_status.mode = WIFI_MODE_STA;
                break;
                
            case WIFI_EVENT_STA_DISCONNECTED:
                if (s_retry_count < MAX_RETRY_COUNT) {
                    esp_wifi_connect();
                    s_retry_count++;
                    ESP_LOGI(TAG, "WiFi重连尝试 %d/%d", s_retry_count, MAX_RETRY_COUNT);
                } else {
                    ESP_LOGW(TAG, "WiFi连接失败，达到最大重试次数");
                }
                
                // 清空连接信息
                memset(s_wifi_status.sta_ip, 0, sizeof(s_wifi_status.sta_ip));
                s_wifi_status.sta_rssi = 0;
                break;
                
            case WIFI_EVENT_AP_START:
                ESP_LOGI(TAG, "WiFi AP启动");
                s_wifi_status.mode = WIFI_MODE_AP;
                break;
                
            case WIFI_EVENT_AP_STOP:
                ESP_LOGI(TAG, "WiFi AP停止");
                break;
                
            case WIFI_EVENT_AP_STACONNECTED:
                {
                    wifi_event_ap_staconnected_t* event = (wifi_event_ap_staconnected_t*) event_data;
                    ESP_LOGI(TAG, "客户端连接到AP: " MACSTR " AID=%d",
                             MAC2STR(event->mac), event->aid);
                }
                break;
                
            case WIFI_EVENT_AP_STADISCONNECTED:
                {
                    wifi_event_ap_stadisconnected_t* event = (wifi_event_ap_stadisconnected_t*) event_data;
                    ESP_LOGI(TAG, "客户端断开AP连接: " MACSTR " AID=%d",
                             MAC2STR(event->mac), event->aid);
                }
                break;
                
            default:
                ESP_LOGD(TAG, "未处理的WiFi事件: %" PRId32, event_id);
                break;
        }
    }
}

/**
 * IP事件处理器
 */
static void ip_event_handler(void* arg, esp_event_base_t event_base,
                            int32_t event_id, void* event_data)
{
    if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        
        // 更新IP地址
        snprintf(s_wifi_status.sta_ip, sizeof(s_wifi_status.sta_ip),
                 IPSTR, IP2STR(&event->ip_info.ip));
        
        ESP_LOGI(TAG, "获得IP地址: %s", s_wifi_status.sta_ip);
        
        // 获取RSSI
        wifi_ap_record_t ap_info;
        if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK) {
            s_wifi_status.sta_rssi = ap_info.rssi;
            ESP_LOGI(TAG, "信号强度: %d dBm", s_wifi_status.sta_rssi);
        }
    }
}

/**
 * 初始化WiFi管理器
 */
esp_err_t wifi_manager_init(void)
{
    ESP_LOGI(TAG, "初始化WiFi管理器");
    
    // 创建默认的STA和AP网络接口
    s_sta_netif = esp_netif_create_default_wifi_sta();
    s_ap_netif = esp_netif_create_default_wifi_ap();
    
    if (!s_sta_netif || !s_ap_netif) {
        ESP_LOGE(TAG, "创建网络接口失败");
        return ESP_FAIL;
    }
    
    // 初始化WiFi
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    esp_err_t ret = esp_wifi_init(&cfg);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "WiFi初始化失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 注册事件处理器
    ret = esp_event_handler_instance_register(WIFI_EVENT,
                                             ESP_EVENT_ANY_ID,
                                             &wifi_event_handler,
                                             NULL,
                                             NULL);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "注册WiFi事件处理器失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ret = esp_event_handler_instance_register(IP_EVENT,
                                             IP_EVENT_STA_GOT_IP,
                                             &ip_event_handler,
                                             NULL,
                                             NULL);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "注册IP事件处理器失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 设置WiFi存储模式
    ret = esp_wifi_set_storage(WIFI_STORAGE_RAM);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "设置WiFi存储模式失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 初始化WiFi状态
    memset(&s_wifi_status, 0, sizeof(s_wifi_status));
    strcpy(s_wifi_status.ap_ssid, DEFAULT_SSID);
    
    ESP_LOGI(TAG, "WiFi管理器初始化完成");
    return ESP_OK;
}

/**
 * 启动STA模式
 */
esp_err_t wifi_manager_start_sta(const char* ssid, const char* password)
{
    if (!ssid || strlen(ssid) == 0) {
        ESP_LOGE(TAG, "SSID不能为空");
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "启动STA模式，连接到: %s", ssid);
    
    // 停止WiFi（如果正在运行）
    esp_wifi_stop();
    
    // 设置WiFi模式
    esp_err_t ret = esp_wifi_set_mode(WIFI_MODE_STA);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "设置WiFi模式失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 配置STA
    wifi_config_t wifi_config = {0};
    strncpy((char*)wifi_config.sta.ssid, ssid, sizeof(wifi_config.sta.ssid) - 1);
    if (password && strlen(password) > 0) {
        strncpy((char*)wifi_config.sta.password, password, sizeof(wifi_config.sta.password) - 1);
    }
    wifi_config.sta.threshold.authmode = WIFI_AUTH_WPA2_PSK;
    wifi_config.sta.pmf_cfg.capable = true;
    wifi_config.sta.pmf_cfg.required = false;
    
    ret = esp_wifi_set_config(WIFI_IF_STA, &wifi_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "设置STA配置失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 启动WiFi
    ret = esp_wifi_start();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "启动WiFi失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 更新状态
    strncpy(s_wifi_status.sta_ssid, ssid, sizeof(s_wifi_status.sta_ssid) - 1);
    s_retry_count = 0;
    
    ESP_LOGI(TAG, "STA模式启动成功");
    return ESP_OK;
}

/**
 * 启动AP模式
 */
esp_err_t wifi_manager_start_ap(void)
{
    ESP_LOGI(TAG, "启动AP模式");
    
    // 停止WiFi（如果正在运行）
    esp_wifi_stop();
    
    // 设置WiFi模式
    esp_err_t ret = esp_wifi_set_mode(WIFI_MODE_AP);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "设置WiFi模式失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 配置AP
    wifi_config_t wifi_config = {
        .ap = {
            .ssid_len = strlen(DEFAULT_SSID),
            .channel = 1,
            .password = DEFAULT_PASSWORD,
            .max_connection = 4,
            .authmode = WIFI_AUTH_WPA_WPA2_PSK
        },
    };
    strcpy((char*)wifi_config.ap.ssid, DEFAULT_SSID);
    
    if (strlen(DEFAULT_PASSWORD) == 0) {
        wifi_config.ap.authmode = WIFI_AUTH_OPEN;
    }
    
    ret = esp_wifi_set_config(WIFI_IF_AP, &wifi_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "设置AP配置失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 启动WiFi
    ret = esp_wifi_start();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "启动WiFi失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ESP_LOGI(TAG, "AP模式启动成功，SSID: %s", DEFAULT_SSID);
    return ESP_OK;
}

/**
 * 停止WiFi
 */
esp_err_t wifi_manager_stop(void)
{
    ESP_LOGI(TAG, "停止WiFi");
    
    esp_err_t ret = esp_wifi_stop();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "停止WiFi失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 清空状态
    memset(&s_wifi_status, 0, sizeof(s_wifi_status));
    strcpy(s_wifi_status.ap_ssid, DEFAULT_SSID);
    
    return ESP_OK;
}

/**
 * 获取WiFi状态
 */
const wifi_status_t* wifi_get_status(void)
{
    return &s_wifi_status;
}

/**
 * 扫描WiFi网络
 */
esp_err_t wifi_manager_scan(wifi_scan_result_t* results, uint16_t* count)
{
    if (!results || !count) {
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "开始WiFi扫描");
    
    // 启动扫描
    wifi_scan_config_t scan_config = {
        .ssid = NULL,
        .bssid = NULL,
        .channel = 0,
        .show_hidden = false,
        .scan_type = WIFI_SCAN_TYPE_ACTIVE,
        .scan_time.active.min = 100,
        .scan_time.active.max = 300,
    };
    
    esp_err_t ret = esp_wifi_scan_start(&scan_config, true);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "WiFi扫描失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 获取扫描结果
    uint16_t ap_count = 0;
    ret = esp_wifi_scan_get_ap_num(&ap_count);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "获取AP数量失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    if (ap_count == 0) {
        ESP_LOGW(TAG, "未发现WiFi网络");
        *count = 0;
        return ESP_OK;
    }
    
    // 限制结果数量
    uint16_t max_count = *count;
    if (ap_count > max_count) {
        ap_count = max_count;
    }
    
    wifi_ap_record_t *ap_records = malloc(sizeof(wifi_ap_record_t) * ap_count);
    if (!ap_records) {
        ESP_LOGE(TAG, "内存分配失败");
        return ESP_ERR_NO_MEM;
    }
    
    ret = esp_wifi_scan_get_ap_records(&ap_count, ap_records);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "获取扫描记录失败: %s", esp_err_to_name(ret));
        free(ap_records);
        return ret;
    }
    
    // 转换结果格式
    for (int i = 0; i < ap_count; i++) {
        strncpy(results[i].ssid, (char*)ap_records[i].ssid, sizeof(results[i].ssid) - 1);
        results[i].rssi = ap_records[i].rssi;
        results[i].authmode = ap_records[i].authmode;
    }
    
    *count = ap_count;
    free(ap_records);
    
    ESP_LOGI(TAG, "WiFi扫描完成，发现 %d 个网络", ap_count);
    return ESP_OK;
}
