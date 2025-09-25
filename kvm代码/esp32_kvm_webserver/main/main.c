/**
 * ESP32-S3 KVM Web服务器主程序（修复版）
 * 功能: 提供网页控制界面，管理HDMI通道切换
 * 作者: 叶家乐
 * 日期: 2025-06-28
 */

#include <stdio.h>
#include <string.h>
#include <inttypes.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/event_groups.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "esp_netif.h"
#include "driver/gpio.h"

#include "wifi_manager.h"
#include "web_server.h"
#include "kvm_controller.h"

static const char *TAG = "MAIN";

// 状态LED引脚
#define STATUS_LED_PIN GPIO_NUM_2

// WiFi连接事件组
static EventGroupHandle_t s_wifi_event_group;
#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1

/**
 * 状态LED控制任务
 */
static void status_led_task(void *pvParameters)
{
    ESP_LOGI(TAG, "状态LED任务启动");
    
    // 配置LED引脚
    gpio_config_t io_conf = {
        .intr_type = GPIO_INTR_DISABLE,
        .mode = GPIO_MODE_OUTPUT,
        .pin_bit_mask = (1ULL << STATUS_LED_PIN),
        .pull_down_en = 0,
        .pull_up_en = 0,
    };
    gpio_config(&io_conf);
    
    bool led_state = false;
    
    while (1) {
        // 检查WiFi连接状态
        wifi_status_t *wifi_status = (wifi_status_t*)wifi_get_status();
        bool wifi_connected = (wifi_status->mode == WIFI_MODE_STA && strlen(wifi_status->sta_ip) > 0);
        
        // 检查KVM设备连接状态
        bool kvm_connected = kvm_is_device_connected();
        
        if (wifi_connected && kvm_connected) {
            // 全部连接正常 - 常亮
            gpio_set_level(STATUS_LED_PIN, 1);
            vTaskDelay(pdMS_TO_TICKS(1000));
        } else if (wifi_connected) {
            // 仅WiFi连接 - 慢闪
            led_state = !led_state;
            gpio_set_level(STATUS_LED_PIN, led_state);
            vTaskDelay(pdMS_TO_TICKS(1000));
        } else {
            // WiFi未连接 - 快闪
            led_state = !led_state;
            gpio_set_level(STATUS_LED_PIN, led_state);
            vTaskDelay(pdMS_TO_TICKS(200));
        }
    }
}

/**
 * WiFi事件处理器
 */
static void wifi_event_handler(void* arg, esp_event_base_t event_base,
                              int32_t event_id, void* event_data)
{
    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START) {
        esp_wifi_connect();
    } else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED) {
        ESP_LOGI(TAG, "WiFi连接断开，尝试重连");
        esp_wifi_connect();
        xEventGroupClearBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    } else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "获得IP地址:" IPSTR, IP2STR(&event->ip_info.ip));
        xEventGroupSetBits(s_wifi_event_group, WIFI_CONNECTED_BIT);
    }
}

/**
 * 初始化NVS
 */
static esp_err_t init_nvs(void)
{
    ESP_LOGI(TAG, "初始化NVS");
    
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        ESP_LOGW(TAG, "NVS分区需要擦除，正在擦除...");
        ESP_ERROR_CHECK(nvs_flash_erase());
        ret = nvs_flash_init();
    }
    
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "NVS初始化失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ESP_LOGI(TAG, "NVS初始化完成");
    return ESP_OK;
}

/**
 * 初始化网络
 */
static esp_err_t init_network(void)
{
    ESP_LOGI(TAG, "初始化网络");
    
    // 创建WiFi事件组
    s_wifi_event_group = xEventGroupCreate();
    if (s_wifi_event_group == NULL) {
        ESP_LOGE(TAG, "创建WiFi事件组失败");
        return ESP_FAIL;
    }
    
    // 初始化网络接口
    ESP_ERROR_CHECK(esp_netif_init());
    
    // 创建默认事件循环
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    
    // 注册WiFi事件处理器
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT,
                                                        ESP_EVENT_ANY_ID,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        NULL));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT,
                                                        IP_EVENT_STA_GOT_IP,
                                                        &wifi_event_handler,
                                                        NULL,
                                                        NULL));
    
    // 初始化WiFi管理器
    esp_err_t ret = wifi_manager_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "WiFi管理器初始化失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ESP_LOGI(TAG, "网络初始化完成");
    return ESP_OK;
}

/**
 * 系统初始化
 */
static esp_err_t system_init(void)
{
    ESP_LOGI(TAG, "开始系统初始化");
    
    // 初始化NVS
    esp_err_t ret = init_nvs();
    if (ret != ESP_OK) {
        return ret;
    }
    
    // 初始化网络
    ret = init_network();
    if (ret != ESP_OK) {
        return ret;
    }
    
    // 初始化KVM控制器
    ret = kvm_controller_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "KVM控制器初始化失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 等待WiFi连接
    ESP_LOGI(TAG, "等待WiFi连接...");
    EventBits_t bits = xEventGroupWaitBits(s_wifi_event_group,
                                           WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
                                           pdFALSE,
                                           pdFALSE,
                                           pdMS_TO_TICKS(10000));  // 10秒超时
    
    if (bits & WIFI_CONNECTED_BIT) {
        ESP_LOGI(TAG, "WiFi连接成功");
        
        // 启动Web服务器
        ret = web_server_start();
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Web服务器启动失败: %s", esp_err_to_name(ret));
            return ret;
        }
    } else {
        ESP_LOGW(TAG, "WiFi连接超时，将以AP模式运行");
        
        // 启动AP模式
        ret = wifi_manager_start_ap();
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "AP模式启动失败: %s", esp_err_to_name(ret));
            return ret;
        }
        
        // 启动Web服务器
        ret = web_server_start();
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Web服务器启动失败: %s", esp_err_to_name(ret));
            return ret;
        }
    }
    
    // 创建状态LED任务
    BaseType_t task_ret = xTaskCreate(
        status_led_task,
        "status_led_task",
        2048,
        NULL,
        3,
        NULL
    );
    
    if (task_ret != pdPASS) {
        ESP_LOGW(TAG, "创建状态LED任务失败");
    }
    
    ESP_LOGI(TAG, "系统初始化完成");
    return ESP_OK;
}

/**
 * 主函数
 */
void app_main(void)
{
    ESP_LOGI(TAG, "ESP32-S3 KVM Web服务器启动");
    ESP_LOGI(TAG, "版本: 1.0.0");
    ESP_LOGI(TAG, "编译时间: %s %s", __DATE__, __TIME__);
    
    // 打印系统信息
    esp_chip_info_t chip_info;
    esp_chip_info(&chip_info);
    ESP_LOGI(TAG, "芯片: %s, 版本: %d, %d核心", 
             CONFIG_IDF_TARGET, chip_info.revision, chip_info.cores);
    ESP_LOGI(TAG, "可用内存: %" PRIu32 " bytes", esp_get_free_heap_size());
    
    // 系统初始化
    esp_err_t ret = system_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "系统初始化失败: %s", esp_err_to_name(ret));
        ESP_LOGE(TAG, "系统将重启...");
        vTaskDelay(pdMS_TO_TICKS(3000));
        esp_restart();
    }
    
    ESP_LOGI(TAG, "系统运行正常");
    
    // 主循环
    while (1) {
        // 打印系统状态
        ESP_LOGI(TAG, "系统运行时间: %" PRIu32 " 秒", esp_timer_get_time() / 1000000);
        ESP_LOGI(TAG, "可用内存: %" PRIu32 " bytes", esp_get_free_heap_size());
        ESP_LOGI(TAG, "最小可用内存: %" PRIu32 " bytes", esp_get_minimum_free_heap_size());
        
        // 检查KVM状态
        const kvm_status_t *kvm_status = kvm_get_status();
        ESP_LOGI(TAG, "KVM状态: 通道=%d, 自动切换=%s, 设备连接=%s",
                 kvm_status->current_channel,
                 kvm_status->auto_switch_enabled ? "启用" : "禁用",
                 kvm_status->device_connected ? "是" : "否");
        
        // 检查WiFi状态
        const wifi_status_t *wifi_status = wifi_get_status();
        ESP_LOGI(TAG, "WiFi状态: 模式=%s, SSID=%s, IP=%s",
                 wifi_status->mode == WIFI_MODE_STA ? "STA" : "AP",
                 wifi_status->sta_ssid,
                 wifi_status->sta_ip);
        
        // 每30秒打印一次状态
        vTaskDelay(pdMS_TO_TICKS(30000));
    }
}
