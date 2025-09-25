# ESP32-S3 KVM Web服务器项目
cmake_minimum_required(VERSION 3.16)

# 设置项目信息
set(PROJECT_NAME "esp32_kvm_webserver")
set(PROJECT_VER "1.0.0")

# 包含ESP-IDF构建系统
include($ENV{IDF_PATH}/tools/cmake/project.cmake)

# 定义项目
project(${PROJECT_NAME})
