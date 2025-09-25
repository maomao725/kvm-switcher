/**
 * UART通信模块实现
 * 功能: 与KVM设备进行串口通信
 */

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/queue.h"
#include "freertos/semphr.h"
#include "driver/uart.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "esp_timer.h"
#include "cJSON.h"

#include "uart_comm.h"

// 定义MIN宏（如果未定义）
#ifndef MIN
#define MIN(a, b) ((a) < (b) ? (a) : (b))
#endif

static const char *TAG = "UART_COMM";

// UART配置
#define UART_PORT_NUM      UART_NUM_1
#define UART_BAUD_RATE     115200
#define UART_DATA_BITS     UART_DATA_8_BITS
#define UART_PARITY        UART_PARITY_DISABLE
#define UART_STOP_BITS     UART_STOP_BITS_1
#define UART_FLOW_CTRL     UART_HW_FLOWCTRL_DISABLE
#define UART_SOURCE_CLK    UART_SCLK_DEFAULT

#define UART_TXD_PIN       (GPIO_NUM_17)
#define UART_RXD_PIN       (GPIO_NUM_18)
#define UART_RTS_PIN       (UART_PIN_NO_CHANGE)
#define UART_CTS_PIN       (UART_PIN_NO_CHANGE)

#define BUF_SIZE           (1024)
#define RESPONSE_TIMEOUT   (1000)  // 1秒超时

// 通信状态
static uart_comm_status_t s_comm_status = {0};
static SemaphoreHandle_t s_comm_mutex = NULL;
static QueueHandle_t s_uart_queue = NULL;

/**
 * 构建命令包
 */
static void build_command(uart_cmd_t *cmd, uint8_t cmd_type, const uint8_t *data, uint8_t data_len)
{
    cmd->start_byte = 0xAA;
    cmd->cmd_type = cmd_type;
    cmd->data_len = data_len;
    
    if (data && data_len > 0) {
        memcpy(cmd->data, data, MIN(data_len, sizeof(cmd->data)));
    } else {
        memset(cmd->data, 0, sizeof(cmd->data));
    }
    
    // 计算校验和（不包括起始字节和结束字节）
    uint8_t checksum_data[18];
    checksum_data[0] = cmd->cmd_type;
    checksum_data[1] = cmd->data_len;
    memcpy(&checksum_data[2], cmd->data, 16);
    
    cmd->checksum = uart_comm_calculate_checksum(checksum_data, 18);
    cmd->end_byte = 0x55;
}

/**
 * 解析响应包
 */
static bool parse_response(const uint8_t *buffer, size_t len, uart_resp_t *resp)
{
    if (len < sizeof(uart_resp_t)) {
        ESP_LOGW(TAG, "响应包长度不足: %d", len);
        return false;
    }
    
    memcpy(resp, buffer, sizeof(uart_resp_t));
    
    // 验证起始和结束字节
    if (resp->start_byte != 0xAA || resp->end_byte != 0x55) {
        ESP_LOGW(TAG, "响应包格式错误: start=0x%02X, end=0x%02X", resp->start_byte, resp->end_byte);
        return false;
    }
    
    // 验证校验和
    uint8_t checksum_data[18];
    checksum_data[0] = resp->status;
    checksum_data[1] = resp->data_len;
    memcpy(&checksum_data[2], resp->data, 16);
    
    uint8_t calculated_checksum = uart_comm_calculate_checksum(checksum_data, 18);
    if (resp->checksum != calculated_checksum) {
        ESP_LOGW(TAG, "校验和错误: 期望=0x%02X, 实际=0x%02X", calculated_checksum, resp->checksum);
        return false;
    }
    
    return true;
}

/**
 * UART事件处理任务
 */
static void uart_event_task(void *pvParameters)
{
    uart_event_t event;
    uint8_t *dtmp = (uint8_t*) malloc(BUF_SIZE);
    
    while (1) {
        if (xQueueReceive(s_uart_queue, (void *)&event, (TickType_t)portMAX_DELAY)) {
            bzero(dtmp, BUF_SIZE);
            
            switch (event.type) {
                case UART_DATA:
                    ESP_LOGD(TAG, "UART数据事件，长度: %d", event.size);
                    uart_read_bytes(UART_PORT_NUM, dtmp, event.size, portMAX_DELAY);
                    
                    // 更新接收计数
                    if (s_comm_mutex && xSemaphoreTake(s_comm_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                        s_comm_status.rx_count++;
                        s_comm_status.last_response_time = esp_timer_get_time() / 1000;
                        xSemaphoreGive(s_comm_mutex);
                    }
                    break;
                    
                case UART_FIFO_OVF:
                    ESP_LOGW(TAG, "UART FIFO溢出");
                    uart_flush_input(UART_PORT_NUM);
                    xQueueReset(s_uart_queue);
                    
                    // 更新错误计数
                    if (s_comm_mutex && xSemaphoreTake(s_comm_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                        s_comm_status.error_count++;
                        xSemaphoreGive(s_comm_mutex);
                    }
                    break;
                    
                case UART_BUFFER_FULL:
                    ESP_LOGW(TAG, "UART缓冲区满");
                    uart_flush_input(UART_PORT_NUM);
                    xQueueReset(s_uart_queue);
                    
                    // 更新错误计数
                    if (s_comm_mutex && xSemaphoreTake(s_comm_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                        s_comm_status.error_count++;
                        xSemaphoreGive(s_comm_mutex);
                    }
                    break;
                    
                case UART_BREAK:
                    ESP_LOGW(TAG, "UART中断");
                    break;
                    
                case UART_PARITY_ERR:
                    ESP_LOGW(TAG, "UART奇偶校验错误");
                    
                    // 更新错误计数
                    if (s_comm_mutex && xSemaphoreTake(s_comm_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                        s_comm_status.error_count++;
                        xSemaphoreGive(s_comm_mutex);
                    }
                    break;
                    
                case UART_FRAME_ERR:
                    ESP_LOGW(TAG, "UART帧错误");
                    
                    // 更新错误计数
                    if (s_comm_mutex && xSemaphoreTake(s_comm_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
                        s_comm_status.error_count++;
                        xSemaphoreGive(s_comm_mutex);
                    }
                    break;
                    
                default:
                    ESP_LOGD(TAG, "未知UART事件类型: %d", event.type);
                    break;
            }
        }
    }
    
    free(dtmp);
    dtmp = NULL;
    vTaskDelete(NULL);
}

/**
 * 初始化UART通信
 */
esp_err_t uart_comm_init(void)
{
    ESP_LOGI(TAG, "初始化UART通信");
    
    // 创建互斥锁
    s_comm_mutex = xSemaphoreCreateMutex();
    if (s_comm_mutex == NULL) {
        ESP_LOGE(TAG, "创建互斥锁失败");
        return ESP_FAIL;
    }
    
    // 配置UART参数
    uart_config_t uart_config = {
        .baud_rate = UART_BAUD_RATE,
        .data_bits = UART_DATA_BITS,
        .parity    = UART_PARITY,
        .stop_bits = UART_STOP_BITS,
        .flow_ctrl = UART_FLOW_CTRL,
        .source_clk = UART_SOURCE_CLK,
    };
    
    esp_err_t ret = uart_driver_install(UART_PORT_NUM, BUF_SIZE * 2, BUF_SIZE * 2, 20, &s_uart_queue, 0);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "UART驱动安装失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ret = uart_param_config(UART_PORT_NUM, &uart_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "UART参数配置失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ret = uart_set_pin(UART_PORT_NUM, UART_TXD_PIN, UART_RXD_PIN, UART_RTS_PIN, UART_CTS_PIN);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "UART引脚配置失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 创建UART事件处理任务
    xTaskCreate(uart_event_task, "uart_event_task", 2048, NULL, 12, NULL);
    
    // 初始化通信状态
    uart_comm_reset_status();
    
    ESP_LOGI(TAG, "UART通信初始化完成");
    return ESP_OK;
}

/**
 * 反初始化UART通信
 */
esp_err_t uart_comm_deinit(void)
{
    ESP_LOGI(TAG, "反初始化UART通信");
    
    esp_err_t ret = uart_driver_delete(UART_PORT_NUM);
    
    if (s_comm_mutex) {
        vSemaphoreDelete(s_comm_mutex);
        s_comm_mutex = NULL;
    }
    
    return ret;
}

/**
 * 发送命令并等待响应
 */
esp_err_t uart_comm_send_command(const uart_cmd_t *cmd, uart_resp_t *resp)
{
    if (!cmd || !resp) {
        return ESP_ERR_INVALID_ARG;
    }
    
    if (!s_comm_mutex || xSemaphoreTake(s_comm_mutex, pdMS_TO_TICKS(1000)) != pdTRUE) {
        ESP_LOGE(TAG, "获取互斥锁失败");
        return ESP_ERR_TIMEOUT;
    }
    
    ESP_LOGD(TAG, "发送命令: 类型=0x%02X, 数据长度=%d", cmd->cmd_type, cmd->data_len);
    
    // 清空接收缓冲区
    uart_flush_input(UART_PORT_NUM);
    
    // 发送命令
    int sent = uart_write_bytes(UART_PORT_NUM, cmd, sizeof(uart_cmd_t));
    if (sent != sizeof(uart_cmd_t)) {
        ESP_LOGE(TAG, "发送命令失败: 期望=%d, 实际=%d", sizeof(uart_cmd_t), sent);
        s_comm_status.error_count++;
        xSemaphoreGive(s_comm_mutex);
        return ESP_FAIL;
    }
    
    // 更新发送计数
    s_comm_status.tx_count++;
    
    // 等待响应
    uint8_t response_buffer[sizeof(uart_resp_t)];
    int received = uart_read_bytes(UART_PORT_NUM, response_buffer, sizeof(uart_resp_t), pdMS_TO_TICKS(RESPONSE_TIMEOUT));
    
    if (received != sizeof(uart_resp_t)) {
        ESP_LOGW(TAG, "接收响应超时或长度错误: 期望=%d, 实际=%d", sizeof(uart_resp_t), received);
        s_comm_status.error_count++;
        xSemaphoreGive(s_comm_mutex);
        return ESP_ERR_TIMEOUT;
    }
    
    // 解析响应
    if (!parse_response(response_buffer, received, resp)) {
        ESP_LOGE(TAG, "响应解析失败");
        s_comm_status.error_count++;
        xSemaphoreGive(s_comm_mutex);
        return ESP_ERR_INVALID_RESPONSE;
    }
    
    // 更新连接状态
    s_comm_status.connected = true;
    s_comm_status.last_response_time = esp_timer_get_time() / 1000;
    
    ESP_LOGD(TAG, "命令执行成功: 状态=0x%02X, 数据长度=%d", resp->status, resp->data_len);
    
    xSemaphoreGive(s_comm_mutex);
    return ESP_OK;
}

/**
 * 发送状态查询命令
 */
esp_err_t uart_comm_query_status(int *current_channel)
{
    ESP_LOGD(TAG, "发送状态查询命令");
    
    uart_cmd_t cmd;
    uart_resp_t resp;
    
    build_command(&cmd, CMD_GET_STATUS, NULL, 0);
    
    esp_err_t ret = uart_comm_send_command(&cmd, &resp);
    
    if (ret == ESP_OK && current_channel != NULL) {
        if (resp.data_len > 0) {
            *current_channel = resp.data[0];
            ESP_LOGD(TAG, "当前通道: %d", *current_channel);
        }
    }

    return ret;
}

/**
 * 发送通道切换命令
 */
esp_err_t uart_comm_switch_channel(int channel)
{
    ESP_LOGD(TAG, "发送通道切换命令: %d", channel);

    if (channel < 1 || channel > 16) {
        ESP_LOGE(TAG, "无效的通道号: %d", channel);
        return ESP_ERR_INVALID_ARG;
    }

    uart_cmd_t cmd;
    uart_resp_t resp;

    uint8_t channel_data = (uint8_t)channel;
    build_command(&cmd, CMD_SWITCH_CHANNEL, &channel_data, 1);

    return uart_comm_send_command(&cmd, &resp);
}

/**
 * 发送心跳包
 */
esp_err_t uart_comm_send_heartbeat(void)
{
    ESP_LOGD(TAG, "发送心跳包");

    uart_cmd_t cmd;
    uart_resp_t resp;

    build_command(&cmd, CMD_HEARTBEAT, NULL, 0);

    esp_err_t ret = uart_comm_send_command(&cmd, &resp);

    if (ret == ESP_OK && s_comm_mutex && xSemaphoreTake(s_comm_mutex, pdMS_TO_TICKS(100)) == pdTRUE) {
        s_comm_status.last_heartbeat = esp_timer_get_time() / 1000;
        xSemaphoreGive(s_comm_mutex);
    }

    return ret;
}

/**
 * 获取通信状态
 */
const uart_comm_status_t* uart_comm_get_status(void)
{
    return &s_comm_status;
}

/**
 * 发送原始命令
 */
esp_err_t uart_comm_send_raw_command(const uart_cmd_t *cmd, uart_resp_t *resp)
{
    return uart_comm_send_command(cmd, resp);
}

/**
 * 计算校验和
 */
uint8_t uart_comm_calculate_checksum(const uint8_t *data, size_t len)
{
    uint8_t checksum = 0;
    for (size_t i = 0; i < len; i++) {
        checksum ^= data[i];
    }
    return checksum;
}

/**
 * 重置通信状态
 */
void uart_comm_reset_status(void)
{
    if (s_comm_mutex && xSemaphoreTake(s_comm_mutex, pdMS_TO_TICKS(1000)) == pdTRUE) {
        memset(&s_comm_status, 0, sizeof(s_comm_status));
        s_comm_status.connected = false;
        xSemaphoreGive(s_comm_mutex);
        ESP_LOGI(TAG, "通信状态已重置");
    }
}
