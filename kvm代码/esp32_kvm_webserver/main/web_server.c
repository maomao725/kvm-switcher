/**
 * Web服务器实现
 * 功能: HTTP服务器和API接口
 */

#include <string.h>
#include <sys/param.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_log.h"
#include "esp_http_server.h"
#include "esp_timer.h"
#include "cJSON.h"

#include "web_server.h"
#include "kvm_controller.h"
#include "wifi_manager.h"
#include "uart_comm.h"

static const char *TAG = "WEB_SERVER";

// 嵌入的网页文件
extern const uint8_t index_html_start[] asm("_binary_index_html_start");
extern const uint8_t index_html_end[] asm("_binary_index_html_end");
extern const uint8_t style_css_start[] asm("_binary_style_css_start");
extern const uint8_t style_css_end[] asm("_binary_style_css_end");
extern const uint8_t script_js_start[] asm("_binary_script_js_start");
extern const uint8_t script_js_end[] asm("_binary_script_js_end");
extern const uint8_t favicon_ico_start[] asm("_binary_favicon_ico_start");
extern const uint8_t favicon_ico_end[] asm("_binary_favicon_ico_end");

static httpd_handle_t server = NULL;

/**
 * 根路径处理器 - 返回主页面
 */
static esp_err_t root_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "处理根路径请求");
    
    httpd_resp_set_type(req, "text/html");
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache, no-store, must-revalidate");
    httpd_resp_set_hdr(req, "Pragma", "no-cache");
    httpd_resp_set_hdr(req, "Expires", "0");
    
    const size_t index_html_size = (index_html_end - index_html_start);
    httpd_resp_send(req, (const char *)index_html_start, index_html_size);
    
    return ESP_OK;
}

/**
 * CSS文件处理器
 */
static esp_err_t css_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "处理CSS文件请求");
    
    httpd_resp_set_type(req, "text/css");
    httpd_resp_set_hdr(req, "Cache-Control", "public, max-age=31536000");
    
    const size_t style_css_size = (style_css_end - style_css_start);
    httpd_resp_send(req, (const char *)style_css_start, style_css_size);
    
    return ESP_OK;
}

/**
 * JavaScript文件处理器
 */
static esp_err_t js_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "处理JavaScript文件请求");
    
    httpd_resp_set_type(req, "application/javascript");
    httpd_resp_set_hdr(req, "Cache-Control", "public, max-age=31536000");
    
    const size_t script_js_size = (script_js_end - script_js_start);
    httpd_resp_send(req, (const char *)script_js_start, script_js_size);
    
    return ESP_OK;
}

/**
 * 图标文件处理器
 */
static esp_err_t favicon_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "处理favicon请求");
    
    httpd_resp_set_type(req, "image/x-icon");
    httpd_resp_set_hdr(req, "Cache-Control", "public, max-age=31536000");
    
    const size_t favicon_ico_size = (favicon_ico_end - favicon_ico_start);
    httpd_resp_send(req, (const char *)favicon_ico_start, favicon_ico_size);
    
    return ESP_OK;
}

/**
 * API状态处理器 - 返回系统状态JSON
 */
static esp_err_t api_status_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "处理API状态请求");
    
    cJSON *data = cJSON_CreateObject();
    
    // 获取KVM状态
    const kvm_status_t *kvm_status = kvm_get_status();
    cJSON *kvm_obj = cJSON_CreateObject();
    cJSON_AddNumberToObject(kvm_obj, "current_channel", kvm_status->current_channel);
    cJSON_AddBoolToObject(kvm_obj, "auto_switch", kvm_status->auto_switch_enabled);
    cJSON_AddNumberToObject(kvm_obj, "switch_interval", kvm_status->auto_switch_interval);
    cJSON_AddBoolToObject(kvm_obj, "connected", kvm_status->device_connected);
    cJSON_AddItemToObject(data, "kvm_status", kvm_obj);
    
    // 获取WiFi状态
    const wifi_status_t *wifi_status = wifi_get_status();
    cJSON *wifi_obj = cJSON_CreateObject();
    cJSON_AddStringToObject(wifi_obj, "mode", wifi_status->mode == WIFI_MODE_STA ? "STA" : "AP");
    cJSON_AddStringToObject(wifi_obj, "ssid", wifi_status->sta_ssid);
    cJSON_AddStringToObject(wifi_obj, "ip", wifi_status->sta_ip);
    cJSON_AddNumberToObject(wifi_obj, "rssi", wifi_status->sta_rssi);
    cJSON_AddItemToObject(data, "wifi_status", wifi_obj);
    
    // 获取通信状态
    const uart_comm_status_t *comm_status = uart_comm_get_status();
    cJSON *comm_obj = cJSON_CreateObject();
    cJSON_AddBoolToObject(comm_obj, "connected", comm_status->connected);
    cJSON_AddNumberToObject(comm_obj, "tx_count", comm_status->tx_count);
    cJSON_AddNumberToObject(comm_obj, "rx_count", comm_status->rx_count);
    cJSON_AddNumberToObject(comm_obj, "error_count", comm_status->error_count);
    cJSON_AddItemToObject(data, "comm_status", comm_obj);
    
    // 系统信息
    cJSON *system_obj = cJSON_CreateObject();
    uint32_t uptime = esp_timer_get_time() / 1000000; // 转换为秒
    cJSON_AddNumberToObject(system_obj, "uptime", uptime);
    cJSON_AddNumberToObject(system_obj, "free_heap", esp_get_free_heap_size());
    cJSON_AddNumberToObject(system_obj, "min_free_heap", esp_get_minimum_free_heap_size());
    cJSON_AddItemToObject(data, "system", system_obj);
    
    char *json_string = cJSON_Print(data);
    cJSON_Delete(data);
    
    if (json_string == NULL) {
        ESP_LOGE(TAG, "JSON序列化失败");
        httpd_resp_send_500(req);
        return ESP_FAIL;
    }
    
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_send(req, json_string, HTTPD_RESP_USE_STRLEN);
    
    free(json_string);
    return ESP_OK;
}

/**
 * API通道切换处理器
 */
static esp_err_t api_switch_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "处理API通道切换请求");
    
    char content[100];
    size_t recv_size = MIN(req->content_len, sizeof(content) - 1);
    
    int ret = httpd_req_recv(req, content, recv_size);
    if (ret <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);
        }
        return ESP_FAIL;
    }
    
    content[ret] = '\0';
    ESP_LOGI(TAG, "接收到数据: %s", content);
    
    cJSON *json = cJSON_Parse(content);
    if (json == NULL) {
        ESP_LOGE(TAG, "JSON解析失败");
        httpd_resp_send_400(req);
        return ESP_FAIL;
    }
    
    cJSON *channel_json = cJSON_GetObjectItem(json, "channel");
    if (!cJSON_IsNumber(channel_json)) {
        ESP_LOGE(TAG, "无效的通道参数");
        cJSON_Delete(json);
        httpd_resp_send_400(req);
        return ESP_FAIL;
    }
    
    int channel = channel_json->valueint;
    ESP_LOGI(TAG, "切换到通道: %d", channel);
    
    esp_err_t result = kvm_switch_channel(channel);
    cJSON_Delete(json);
    
    cJSON *response = cJSON_CreateObject();
    cJSON_AddBoolToObject(response, "success", result == ESP_OK);
    cJSON_AddStringToObject(response, "message", result == ESP_OK ? "切换成功" : "切换失败");
    
    char *response_string = cJSON_Print(response);
    cJSON_Delete(response);
    
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_send(req, response_string, HTTPD_RESP_USE_STRLEN);
    
    free(response_string);
    return ESP_OK;
}

/**
 * API自动切换配置处理器
 */
static esp_err_t api_auto_switch_handler(httpd_req_t *req)
{
    ESP_LOGI(TAG, "处理API自动切换配置请求");
    
    char content[200];
    size_t recv_size = MIN(req->content_len, sizeof(content) - 1);
    
    int ret = httpd_req_recv(req, content, recv_size);
    if (ret <= 0) {
        if (ret == HTTPD_SOCK_ERR_TIMEOUT) {
            httpd_resp_send_408(req);
        }
        return ESP_FAIL;
    }
    
    content[ret] = '\0';
    ESP_LOGI(TAG, "接收到自动切换配置: %s", content);
    
    cJSON *json = cJSON_Parse(content);
    if (json == NULL) {
        ESP_LOGE(TAG, "JSON解析失败");
        httpd_resp_send_400(req);
        return ESP_FAIL;
    }
    
    cJSON *enabled_json = cJSON_GetObjectItem(json, "enabled");
    cJSON *interval_json = cJSON_GetObjectItem(json, "interval");
    
    if (!cJSON_IsBool(enabled_json) || !cJSON_IsNumber(interval_json)) {
        ESP_LOGE(TAG, "无效的自动切换参数");
        cJSON_Delete(json);
        httpd_resp_send_400(req);
        return ESP_FAIL;
    }
    
    bool enabled = cJSON_IsTrue(enabled_json);
    int interval = interval_json->valueint;
    
    ESP_LOGI(TAG, "设置自动切换: %s, 间隔: %d秒", enabled ? "启用" : "禁用", interval);
    
    esp_err_t result = kvm_set_auto_switch(enabled, interval);
    cJSON_Delete(json);
    
    cJSON *response = cJSON_CreateObject();
    cJSON_AddBoolToObject(response, "success", result == ESP_OK);
    cJSON_AddStringToObject(response, "message", result == ESP_OK ? "配置成功" : "配置失败");
    
    char *response_string = cJSON_Print(response);
    cJSON_Delete(response);
    
    httpd_resp_set_type(req, "application/json");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_send(req, response_string, HTTPD_RESP_USE_STRLEN);
    
    free(response_string);
    return ESP_OK;
}

/**
 * OPTIONS请求处理器（CORS预检）
 */
static esp_err_t options_handler(httpd_req_t *req)
{
    httpd_resp_set_hdr(req, "Access-Control-Allow-Origin", "*");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Methods", "GET, POST, OPTIONS");
    httpd_resp_set_hdr(req, "Access-Control-Allow-Headers", "Content-Type");
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}

/**
 * 启动Web服务器
 */
esp_err_t web_server_start(void)
{
    ESP_LOGI(TAG, "启动Web服务器");
    
    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.lru_purge_enable = true;
    config.max_uri_handlers = 16;
    config.stack_size = 8192;
    
    esp_err_t ret = httpd_start(&server, &config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "启动HTTP服务器失败: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 注册URI处理器
    httpd_uri_t root_uri = {
        .uri = "/",
        .method = HTTP_GET,
        .handler = root_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &root_uri);
    
    httpd_uri_t css_uri = {
        .uri = "/style.css",
        .method = HTTP_GET,
        .handler = css_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &css_uri);
    
    httpd_uri_t js_uri = {
        .uri = "/script.js",
        .method = HTTP_GET,
        .handler = js_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &js_uri);
    
    httpd_uri_t favicon_uri = {
        .uri = "/favicon.ico",
        .method = HTTP_GET,
        .handler = favicon_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &favicon_uri);
    
    httpd_uri_t api_status_uri = {
        .uri = "/api/status",
        .method = HTTP_GET,
        .handler = api_status_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &api_status_uri);
    
    httpd_uri_t api_switch_uri = {
        .uri = "/api/switch",
        .method = HTTP_POST,
        .handler = api_switch_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &api_switch_uri);
    
    httpd_uri_t api_auto_switch_uri = {
        .uri = "/api/auto-switch",
        .method = HTTP_POST,
        .handler = api_auto_switch_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &api_auto_switch_uri);
    
    // CORS预检请求处理
    httpd_uri_t options_uri = {
        .uri = "*",
        .method = HTTP_OPTIONS,
        .handler = options_handler,
        .user_ctx = NULL
    };
    httpd_register_uri_handler(server, &options_uri);
    
    ESP_LOGI(TAG, "Web服务器启动成功，端口: %d", config.server_port);
    return ESP_OK;
}

/**
 * 停止Web服务器
 */
esp_err_t web_server_stop(void)
{
    if (server) {
        ESP_LOGI(TAG, "停止Web服务器");
        esp_err_t ret = httpd_stop(server);
        server = NULL;
        return ret;
    }
    return ESP_OK;
}

/**
 * 检查Web服务器是否运行
 */
bool web_server_is_running(void)
{
    return server != NULL;
}
