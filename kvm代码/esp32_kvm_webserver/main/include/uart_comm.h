/**
 * UART通信模块头文件
 * 功能: 与KVM设备进行串口通信
 */

#ifndef UART_COMM_H
#define UART_COMM_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

// 命令类型定义
#define CMD_SWITCH_CHANNEL  0x01    // 切换通道
#define CMD_GET_STATUS      0x02    // 获取状态
#define CMD_HEARTBEAT       0x03    // 心跳包
#define CMD_SET_CONFIG      0x04    // 设置配置
#define CMD_GET_CONFIG      0x05    // 获取配置
#define CMD_RESET           0x06    // 重置设备

// 响应状态码
#define RESP_OK             0x00    // 成功
#define RESP_ERROR          0x01    // 错误
#define RESP_INVALID_CMD    0x02    // 无效命令
#define RESP_INVALID_PARAM  0x03    // 无效参数
#define RESP_TIMEOUT        0x04    // 超时
#define RESP_BUSY           0x05    // 设备忙

// 错误码定义
#define ESP_ERR_INVALID_RESPONSE    (ESP_ERR_INVALID_STATE + 1)

// 通信状态结构
typedef struct {
    bool connected;             // 连接状态
    uint32_t tx_count;          // 发送计数
    uint32_t rx_count;          // 接收计数
    uint32_t error_count;       // 错误计数
    uint32_t last_heartbeat;    // 最后心跳时间
    uint32_t last_response_time; // 最后响应时间
} uart_comm_status_t;

// 命令结构
typedef struct {
    uint8_t start_byte;     // 起始字节 0xAA
    uint8_t cmd_type;       // 命令类型
    uint8_t data_len;       // 数据长度
    uint8_t data[16];       // 数据内容
    uint8_t checksum;       // 校验和
    uint8_t end_byte;       // 结束字节 0x55
} __attribute__((packed)) uart_cmd_t;

// 响应结构
typedef struct {
    uint8_t start_byte;     // 起始字节 0xAA
    uint8_t status;         // 状态码
    uint8_t data_len;       // 数据长度
    uint8_t data[16];       // 数据内容
    uint8_t checksum;       // 校验和
    uint8_t end_byte;       // 结束字节 0x55
} __attribute__((packed)) uart_resp_t;

/**
 * 初始化UART通信
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t uart_comm_init(void);

/**
 * 反初始化UART通信
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t uart_comm_deinit(void);

/**
 * 发送命令并等待响应
 * @param cmd 命令结构体
 * @param resp 响应结构体
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t uart_comm_send_command(const uart_cmd_t *cmd, uart_resp_t *resp);

/**
 * 发送通道切换命令
 * @param channel 通道号 (1-16)
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t uart_comm_switch_channel(int channel);

/**
 * 发送状态查询命令
 * @param current_channel 输出当前通道
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t uart_comm_query_status(int *current_channel);

/**
 * 发送心跳包
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t uart_comm_send_heartbeat(void);

/**
 * 获取通信状态
 * @return 通信状态结构体指针
 */
const uart_comm_status_t* uart_comm_get_status(void);

/**
 * 发送原始命令
 * @param cmd 命令结构体
 * @param resp 响应结构体
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t uart_comm_send_raw_command(const uart_cmd_t *cmd, uart_resp_t *resp);

/**
 * 计算校验和
 * @param data 数据指针
 * @param len 数据长度
 * @return 校验和
 */
uint8_t uart_comm_calculate_checksum(const uint8_t *data, size_t len);

/**
 * 重置通信状态
 */
void uart_comm_reset_status(void);

#ifdef __cplusplus
}
#endif

#endif // UART_COMM_H
