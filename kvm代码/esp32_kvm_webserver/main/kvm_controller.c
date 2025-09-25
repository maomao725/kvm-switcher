/**
 * KVM控制器实现
 * 功能: 管理HDMI通道切换和自动切换逻辑
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "cJSON.h"

#include "kvm_controller.h"
#include "uart_comm.h"

static const char *TAG = "KVM_CTRL";

// KVM系统状态
static kvm_status_t s_kvm_status = {
    .current_channel = 1,
    .auto_switch_enabled = false,
    .auto_switch_interval = 10,
    .device_connected = false,
    .last_switch_time = 0,
    .switch_count = 0
};

static SemaphoreHandle_t s_kvm_mutex = NULL;
static TaskHandle_t s_auto_switch_task_handle = NULL;

/**
 * 自动切换任务
 */
static void auto_switch_task(void *pvParameters)
{
    ESP_LOGI(TAG, "自动切换任务启动");
    
    while (1) {
        if (s_kvm_mutex && xSemaphoreTake(s_kvm_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            if (s_kvm_status.auto_switch_enabled) {
                uint32_t interval_ms = s_kvm_status.auto_switch_interval * 1000;
                xSemaphoreGive(s_kvm_mutex);
                
                // 等待指定间隔
                vTaskDelay(pdMS_TO_TICKS(interval_ms));
                
                // 切换到下一个通道
                if (xSemaphoreTake(s_kvm_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                    if (s_kvm_status.auto_switch_enabled) {  // 再次检查，防止在等待期间被禁用
                        int next_channel = (s_kvm_status.current_channel % 16) + 1;
                        xSemaphoreGive(s_kvm_mutex);
                        
                        ESP_LOGI(TAG, "自动切换到通道: %d", next_channel);
                        kvm_switch_channel(next_channel);
                    } else {
                        xSemaphoreGive(s_kvm_mutex);
                    }
                } else {
                    ESP_LOGW(TAG, "自动切换任务获取互斥锁失败");
                }
            } else {
                xSemaphoreGive(s_kvm_mutex);
                // 如果自动切换被禁用，等待较长时间再检查
                vTaskDelay(pdMS_TO_TICKS(1000));
            }
        } else {
            ESP_LOGW(TAG, "自动切换任务获取互斥锁失败");
            vTaskDelay(pdMS_TO_TICKS(1000));
        }
    }
}

/**
 * 心跳任务
 */
static void heartbeat_task(void *pvParameters)
{
    ESP_LOGI(TAG, "心跳任务启动");
    
    while (1) {
        esp_err_t ret = uart_comm_send_heartbeat();
        
        if (s_kvm_mutex && xSemaphoreTake(s_kvm_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            s_kvm_status.device_connected = (ret == ESP_OK);
            xSemaphoreGive(s_kvm_mutex);
        }
        
        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "心跳发送失败: %s", esp_err_to_name(ret));
        }
        
        // 每5秒发送一次心跳
        vTaskDelay(pdMS_TO_TICKS(5000));
    }
}

/**
 * 初始化KVM控制器
 */
esp_err_t kvm_controller_init(void)
{
    ESP_LOGI(TAG, "初始化KVM控制器");
    
    // 创建互斥锁
    s_kvm_mutex = xSemaphoreCreateMutex();
    if (s_kvm_mutex == NULL) {
        ESP_LOGE(TAG, "创建互斥锁失败");
        return ESP_FAIL;
    }
    
    // 初始化UART通信
    esp_err_t ret = uart_comm_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "UART通信初始化失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 创建自动切换任务
    BaseType_t task_ret = xTaskCreate(
        auto_switch_task,
        "auto_switch_task",
        4096,
        NULL,
        5,
        &s_auto_switch_task_handle
    );
    
    if (task_ret != pdPASS) {
        ESP_LOGE(TAG, "创建自动切换任务失败");
        return ESP_FAIL;
    }
    
    // 创建心跳任务
    task_ret = xTaskCreate(
        heartbeat_task,
        "heartbeat_task",
        2048,
        NULL,
        4,
        NULL
    );
    
    if (task_ret != pdPASS) {
        ESP_LOGE(TAG, "创建心跳任务失败");
        return ESP_FAIL;
    }
    
    // 查询当前通道状态
    int current_channel;
    ret = uart_comm_query_status(&current_channel);
    if (ret == ESP_OK) {
        if (s_kvm_mutex && xSemaphoreTake(s_kvm_mutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
            s_kvm_status.current_channel = current_channel;
            s_kvm_status.device_connected = true;
            xSemaphoreGive(s_kvm_mutex);
        }
        ESP_LOGI(TAG, "当前通道: %d", current_channel);
    } else {
        ESP_LOGW(TAG, "查询当前通道失败: %s", esp_err_to_name(ret));
    }
    
    ESP_LOGI(TAG, "KVM控制器初始化完成");
    return ESP_OK;
}

/**
 * 反初始化KVM控制器
 */
esp_err_t kvm_controller_deinit(void)
{
    ESP_LOGI(TAG, "反初始化KVM控制器");
    
    // 停止自动切换任务
    if (s_auto_switch_task_handle) {
        vTaskDelete(s_auto_switch_task_handle);
        s_auto_switch_task_handle = NULL;
    }
    
    // 反初始化UART通信
    uart_comm_deinit();
    
    // 删除互斥锁
    if (s_kvm_mutex) {
        vSemaphoreDelete(s_kvm_mutex);
        s_kvm_mutex = NULL;
    }
    
    return ESP_OK;
}

/**
 * 切换HDMI通道
 */
esp_err_t kvm_switch_channel(int channel)
{
    if (channel < 1 || channel > 16) {
        ESP_LOGE(TAG, "无效的通道号: %d", channel);
        return ESP_ERR_INVALID_ARG;
    }
    
    ESP_LOGI(TAG, "切换到通道: %d", channel);
    
    esp_err_t ret = uart_comm_switch_channel(channel);
    
    if (ret == ESP_OK) {
        if (s_kvm_mutex && xSemaphoreTake(s_kvm_mutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
            s_kvm_status.current_channel = channel;
            s_kvm_status.last_switch_time = esp_timer_get_time() / 1000;
            s_kvm_status.switch_count++;
            s_kvm_status.device_connected = true;
            xSemaphoreGive(s_kvm_mutex);
        }
        ESP_LOGI(TAG, "通道切换成功: %d", channel);
    } else {
        ESP_LOGE(TAG, "通道切换失败: %s", esp_err_to_name(ret));
        
        if (s_kvm_mutex && xSemaphoreTake(s_kvm_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
            s_kvm_status.device_connected = false;
            xSemaphoreGive(s_kvm_mutex);
        }
    }
    
    return ret;
}

/**
 * 设置自动切换
 */
esp_err_t kvm_set_auto_switch(bool enabled, int interval_seconds)
{
    if (interval_seconds < 1 || interval_seconds > 3600) {
        ESP_LOGE(TAG, "无效的自动切换间隔: %d秒", interval_seconds);
        return ESP_ERR_INVALID_ARG;
    }
    
    if (!s_kvm_mutex || xSemaphoreTake(s_kvm_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) {
        ESP_LOGE(TAG, "获取互斥锁失败");
        return ESP_ERR_TIMEOUT;
    }
    
    s_kvm_status.auto_switch_enabled = enabled;
    s_kvm_status.auto_switch_interval = interval_seconds;
    
    xSemaphoreGive(s_kvm_mutex);
    
    ESP_LOGI(TAG, "自动切换设置: %s, 间隔: %d秒", 
             enabled ? "启用" : "禁用", interval_seconds);
    
    return ESP_OK;
}

/**
 * 获取KVM状态
 */
const kvm_status_t* kvm_get_status(void)
{
    return &s_kvm_status;
}

/**
 * 获取当前通道
 */
int kvm_get_current_channel(void)
{
    int channel = 1;
    
    if (s_kvm_mutex && xSemaphoreTake(s_kvm_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        channel = s_kvm_status.current_channel;
        xSemaphoreGive(s_kvm_mutex);
    }
    
    return channel;
}

/**
 * 检查设备连接状态
 */
bool kvm_is_device_connected(void)
{
    bool connected = false;
    
    if (s_kvm_mutex && xSemaphoreTake(s_kvm_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        connected = s_kvm_status.device_connected;
        xSemaphoreGive(s_kvm_mutex);
    }
    
    return connected;
}

/**
 * 重置KVM状态
 */
esp_err_t kvm_reset_status(void)
{
    if (!s_kvm_mutex || xSemaphoreTake(s_kvm_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) {
        ESP_LOGE(TAG, "获取互斥锁失败");
        return ESP_ERR_TIMEOUT;
    }
    
    s_kvm_status.current_channel = 1;
    s_kvm_status.auto_switch_enabled = false;
    s_kvm_status.auto_switch_interval = 10;
    s_kvm_status.device_connected = false;
    s_kvm_status.last_switch_time = 0;
    s_kvm_status.switch_count = 0;
    
    xSemaphoreGive(s_kvm_mutex);
    
    // 重置UART通信状态
    uart_comm_reset_status();
    
    ESP_LOGI(TAG, "KVM状态已重置");
    return ESP_OK;
}
