/**
 * Web服务器头文件
 * 功能: HTTP服务器和API接口
 */

#ifndef WEB_SERVER_H
#define WEB_SERVER_H

#include <stdbool.h>
#include "esp_err.h"

#ifdef __cplusplus
extern "C" {
#endif

/**
 * 启动Web服务器
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t web_server_start(void);

/**
 * 停止Web服务器
 * @return ESP_OK 成功，其他值失败
 */
esp_err_t web_server_stop(void);

/**
 * 检查Web服务器是否运行
 * @return true 运行中，false 未运行
 */
bool web_server_is_running(void);

#ifdef __cplusplus
}
#endif

#endif // WEB_SERVER_H
