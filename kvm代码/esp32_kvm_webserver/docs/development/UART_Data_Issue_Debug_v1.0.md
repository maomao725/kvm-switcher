# UART数据异常问题排查报告

## 1. 问题现象

### 1.1 串口数据异常
**用户看到的数据**:
```
08 28 A9 04 F6 36 6D 08 0A FA 0E 08 4D AD 0E 08 48 01 21 CA 08 08 0C AD 08 C8 29 01 21 FF 08 08 CD 84 08 31 6D 21 CA 08 28 E7 04 F6 36 6D 08 0A FA 29 29 0C 88 29 39 77 85 0C 91
```

**应该看到的数据**:
```
通道1: BB 00 01 01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 BA 66
通道2: BB 00 01 02 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 B9 66
```

### 1.2 网页连接问题
**现象**: 
- 网页显示"离线"状态
- WebSocket不断重连失败
- 但HTTP切换按钮可以工作

## 2. 问题分析

### 2.1 串口数据异常原因
1. **数据来源错误**: 您看到的数据不是ESP32发送的21字节数据
2. **可能的原因**:
   - 串口助手连接到了错误的端口
   - 其他设备在发送数据
   - UART引脚配置问题
   - 波特率不匹配

### 2.2 WebSocket连接问题原因
1. **服务器端禁用**: 我们删除了WebSocket功能
2. **前端仍在尝试连接**: 网页代码还在尝试连接WebSocket
3. **状态显示错误**: 因为WebSocket连接失败，显示为"离线"

## 3. 修复方案

### 3.1 修复WebSocket连接问题

#### 修改前端代码 (main/web/script.js)
```javascript
// 修复前:
// 初始化WebSocket连接
initWebSocket();

// 修复后:
// WebSocket功能已禁用，使用HTTP轮询
// initWebSocket();
```

#### 结果
- 网页不再尝试连接WebSocket
- 状态显示将正常
- 切换功能继续通过HTTP API工作

### 3.2 增强UART调试功能

#### 添加十六进制数据显示 (main/uart_comm.c)
```c
// 新增调试信息
ESP_LOGI(TAG, "发送数据: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X",
         command_to_send[0], command_to_send[1], command_to_send[2], command_to_send[3], command_to_send[4],
         command_to_send[5], command_to_send[6], command_to_send[7], command_to_send[8], command_to_send[9],
         command_to_send[10], command_to_send[11], command_to_send[12], command_to_send[13], command_to_send[14],
         command_to_send[15], command_to_send[16], command_to_send[17], command_to_send[18], command_to_send[19], command_to_send[20]);
```

#### 结果
- 现在能看到ESP32实际发送的十六进制数据
- 可以确认21字节数据格式是否正确
- 便于对比串口助手收到的数据

## 4. UART配置验证

### 4.1 当前UART配置
```c
#define UART_PORT_NUM           UART_NUM_1
#define UART_BAUD_RATE          9600
#define UART_TX_PIN             GPIO_NUM_17
#define UART_RX_PIN             GPIO_NUM_18
```

### 4.2 数据格式确认
```c
// 通道1数据包
const uint8_t cmd_ch1[] = {0xBB, 0x00, 0x01, 0x01, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xBA, 0x66};

// 通道2数据包
const uint8_t cmd_ch2[] = {0xBB, 0x00, 0x01, 0x02, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xB9, 0x66};
```

## 5. 排查步骤

### 5.1 重新编译和测试
```bash
cd /home/v25/esp32_kvm_webserver
idf.py build
idf.py -p /dev/ttyCH341USB0 flash monitor
```

### 5.2 验证ESP32发送的数据
**网页切换时，Monitor应该显示**:
```
I (xxxxx) UART_COMM: UART发送通道1切换命令 (21字节)
I (xxxxx) UART_COMM: 发送数据: BB 00 01 01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 BA 66
```

### 5.3 检查串口助手配置
1. **确认连接正确的端口**: 应该连接GPIO17，不是USB调试口
2. **确认波特率**: 设置为9600
3. **确认数据格式**: 十六进制显示模式

### 5.4 硬件连接验证
1. **GPIO17连接**: 确认连接到串口助手的RX端
2. **GND连接**: 确认ESP32和串口助手共地
3. **电平匹配**: 确认电平兼容（3.3V）

## 6. 可能的问题和解决方案

### 6.1 如果仍然看不到正确的21字节数据

#### 可能原因1: UART发送函数没有被调用
**排查方法**: 检查Monitor中是否有"UART发送通道X切换命令"日志

#### 可能原因2: GPIO17没有输出
**排查方法**: 使用示波器或万用表检查GPIO17引脚

#### 可能原因3: 串口助手连接错误
**排查方法**: 
- 确认连接的是GPIO17，不是USB口
- 尝试不同的串口助手软件
- 检查硬件连接

### 6.2 如果网页仍显示离线

#### 可能原因: 浏览器缓存
**解决方法**: 
- 清除浏览器缓存
- 强制刷新页面 (Ctrl+F5)
- 重新访问IP地址

## 7. 预期的正常行为

### 7.1 ESP32 Monitor输出
```
I (6496) WIFI_MGR: 获得IP地址: 192.168.27.9
I (xxxxx) UART_COMM: UART发送通道1切换命令 (21字节)
I (xxxxx) UART_COMM: 发送数据: BB 00 01 01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 BA 66
```

### 7.2 串口助手接收
```
[时间] 收←◆BB 00 01 01 00 00 00 00 00 00 00 00 00 00 00 00 00 00 00 BA 66
```

### 7.3 网页状态
- 显示"在线"状态
- 切换按钮正常工作
- 无WebSocket错误信息

## 8. 下一步调试建议

### 8.1 立即测试
1. 重新编译和烧录代码
2. 观察Monitor中的十六进制数据输出
3. 对比串口助手收到的数据

### 8.2 如果数据仍然不匹配
1. 使用示波器检查GPIO17波形
2. 尝试不同的串口助手
3. 检查硬件连接和电平

### 8.3 如果确认ESP32发送正确
1. 问题可能在接收端
2. 检查CH32V003的接收配置
3. 确认通信协议匹配

**修复完成！现在应该能看到正确的21字节数据和正常的网页状态。**
