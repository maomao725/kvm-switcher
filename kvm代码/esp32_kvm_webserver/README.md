# ESP32-S3 KVM Web控制器

基于ESP32-S3的智能KVM控制系统，通过网页界面实现远程HDMI通道切换控制。

## 🚀 项目特性

- **网页控制界面**: 精美的响应式Web界面，支持PC和移动端
- **实时状态显示**: WebSocket实时更新系统状态和通道信息
- **UART通信**: 与CH32V003微控制器可靠通信
- **双通道支持**: 支持2路HDMI通道切换
- **WiFi连接**: 支持STA和AP模式，灵活的网络配置
- **系统监控**: 完整的系统状态监控和日志记录
- **错误处理**: 完善的错误处理和重试机制

## 📋 系统要求

### 硬件要求
- ESP32-S3开发板
- CH32V003微控制器
- HDMI切换器硬件
- WiFi网络环境

### 软件要求
- ESP-IDF v5.0+
- Python 3.7+
- 现代Web浏览器

## 🔧 硬件连接

### ESP32-S3引脚配置
```
GPIO2  - 状态LED
GPIO17 - UART TX (连接CH32V003 RX)
GPIO18 - UART RX (连接CH32V003 TX)
```

### CH32V003引脚配置
```
PA0 - HDMI通道1控制
PA1 - HDMI通道2控制
PA2 - 切换使能信号
PA3 - 状态指示LED
```

## 🛠️ 编译和烧录

### 1. 环境准备
```bash
# 安装ESP-IDF
git clone --recursive https://github.com/espressif/esp-idf.git
cd esp-idf
./install.sh
. ./export.sh
```

### 2. 编译项目
```bash
cd esp32_kvm_webserver
idf.py set-target esp32s3
idf.py build
```

### 3. 烧录固件
```bash
idf.py -p /dev/ttyUSB0 flash monitor
```

## 🌐 网络配置

### AP模式（默认）
- SSID: `ESP32-KVM`
- 密码: `12345678`
- IP地址: `192.168.4.1`

### STA模式
通过Web界面配置WiFi连接到现有网络。

## 📱 使用说明

### 1. 连接设备
1. 给ESP32-S3上电
2. 连接到WiFi网络 `ESP32-KVM`
3. 打开浏览器访问 `http://192.168.4.1`

### 2. 控制界面
- **通道切换**: 点击对应通道的"切换"按钮
- **状态监控**: 实时查看系统状态和统计信息
- **操作日志**: 查看详细的操作记录

### 3. 键盘快捷键
- `1-2`: 快速切换到对应通道
- `F5`: 刷新系统状态
- `Esc`: 关闭对话框

## 🔌 API接口

### 获取系统状态
```http
GET /api/status
```

### 切换通道
```http
POST /api/switch/{channel}
```

### 获取通道列表
```http
GET /api/channels
```

### 获取WiFi信息
```http
GET /api/wifi
```

## 📊 通信协议

### UART协议格式
```
命令格式: [0xAA][CMD][LEN][DATA...][CHECKSUM][0x55]
响应格式: [0xBB][STATUS][LEN][DATA...][CHECKSUM][0x66]
```

### 命令类型
- `0x01`: 切换通道
- `0x02`: 获取状态
- `0x03`: 心跳包
- `0x04`: 设置配置
- `0x05`: 系统重置

## 🐛 故障排除

### 常见问题

1. **无法连接WiFi**
   - 检查SSID和密码是否正确
   - 确认信号强度足够
   - 重启设备重试

2. **通道切换失败**
   - 检查UART连接是否正常
   - 确认CH32V003固件正常运行
   - 查看串口日志获取详细错误信息

3. **网页无法访问**
   - 确认设备已连接到正确的WiFi网络
   - 检查IP地址是否正确
   - 尝试清除浏览器缓存

### 调试方法

1. **串口监控**
```bash
idf.py monitor
```

2. **日志级别调整**
在 `sdkconfig` 中设置日志级别为 `DEBUG`

3. **网络诊断**
```bash
ping 192.168.4.1
```

## 📈 性能指标

- **响应时间**: < 500ms
- **切换时间**: < 100ms
- **并发连接**: 10+
- **内存使用**: < 80%
- **稳定运行**: > 24小时

## 🔄 更新日志

### v1.0 (2025-06-28)
- 初始版本发布
- 基础Web控制界面
- UART通信协议
- 2通道HDMI切换支持
- WiFi配置功能

## 📄 许可证

本项目采用 MIT 许可证 - 查看 [LICENSE](LICENSE) 文件了解详情。

## 🤝 贡献

欢迎提交Issue和Pull Request来改进这个项目！

## 📞 支持

如有问题，请通过以下方式联系：
- 提交GitHub Issue
- 发送邮件到项目维护者

---

**注意**: 这是一个基于AI智能识别的便捷式KVM控制系统的ESP32-S3部分实现。CH32V003的固件需要单独开发。
