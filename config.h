#pragma once

// ===== WiFi 配置 =====
#define WIFI_SSID "CMCC-EE0A"
#define WIFI_PASSWORD "242533UL"

// ===== Klipper 配置 =====
#define KLIPPER_HOST "192.168.1.6"
#define KLIPPER_PORT 7125

// ===== 屏幕引脚 (对应 ESP32-S3) =====
#define PIN_SCLK   12
#define PIN_MOSI   11
#define PIN_CS     10
#define PIN_DC     9
#define PIN_RST    8
#define PIN_BL     7

// ===== OTA 无线更新 =====
#define OTA_HOSTNAME "klipper-display"
// #define OTA_PASSWORD "your-ota-password"  // 如果需要密码保护，取消注释并修改

// ===== 刷新间隔 (毫秒) =====
#define REFRESH_INTERVAL 1000
