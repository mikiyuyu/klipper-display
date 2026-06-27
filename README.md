# Klipper Display - ESP32-S3 打印监控器

Snapmaker U1 + multi-ACE Pro 的 ESP32-S3 网页仪表盘，支持 OTA 无线更新。

## 功能

- **Web 仪表盘** — 手机/PC 浏览器访问，无需安装 App
- **4喷头 + 热床** 实时温控显示
- **ACE 2 Pro 耗材管理** — 进料/退料/烘干控制，槽位状态指示灯
- **打印进度** — 进度条、层数、切片剩余时间、完成预估
- **摄像头 + GUI屏幕快照** — Case 摄像头和屏幕截图实时查看
- **三面板滑动切换** — 打印信息 / 摄像头 / GUI屏幕
- **自动省电** — 切标签页/锁屏自动停止数据刷新
- **OTA 无线更新** — 浏览器上传固件，无需 USB

## 硬件

- ESP32-S3 (4MB Flash)
- 1.3" TFT ST7789V 240x240 (可选 — 网页端无需屏幕)

## 编译 & 烧录

```bash
arduino-cli compile --fqbn esp32:esp32:esp32s3:PartitionScheme=min_spiffs
arduino-cli upload -p COM5 --fqbn esp32:esp32:esp32s3:PartitionScheme=min_spiffs
```

或使用 PlatformIO:
```bash
pio run
pio run --target upload
```

## 配置

编辑 `config.h`：

```cpp
#define WIFI_SSID "你的WiFi名"
#define WIFI_PASSWORD "你的WiFi密码"
#define KLIPPER_HOST "192.168.x.x"  // 打印机 IP
#define KLIPPER_PORT 7125
```

## 使用

- 仪表盘: `http://<ESP32_IP>`
- OTA 更新: `http://<ESP32_IP>/update`

## 依赖

- ArduinoJson 7.x
- TFT_eSPI 2.5.x
- ESP32 Arduino Core 2.0.17+

## 许可

MIT License
