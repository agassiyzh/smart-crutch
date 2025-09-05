# 智能拐杖 (Smart Crutch)

这是一个基于ESP32-S3开发的智能拐杖项目，通过HC-SR04超声波传感器实时检测前方障碍物距离，当检测到障碍物距离小于0.2米时发出警报，帮助使用者安全行走。

## 硬件组件

- **主控板**: ESP32-S3 (带8MB PSRAM)
- **传感器**: HC-SR04超声波距离传感器
- **震动马达**: 用于提供触觉反馈
- **音频放大器**: MAX98357 I2S音频放大器
- **扬声器**: 用于发出声音警报

## 功能特性

- 实时距离检测
- 障碍物预警（距离 < 20cm时触发）
- 声音+触觉双警报提示
- 距离超过20cm时自动停止警报
- 支持8MB PSRAM用于音频处理

## 硬件连接

#### 超声波传感器 (HC-SR04)
- **VCC** -> 3.3V
- **GND** -> GND
- **Trig** -> GPIO20
- **Echo** -> GPIO21

#### 音频组件 (MAX98357)
- **VDD** -> 3.3V
- **GND** -> GND
- **DIN** -> GPIO16
- **BCLK** -> GPIO18
- **LRCLK** -> GPIO17
- **SD** -> GPIO15
- **扬声器** -> MAX98357音频输出

#### 震动马达
- **IN** -> GPIO4
- **GND** -> GND
- **VCC** -> 3.3V

## 开发环境

基于 ESP-IDF v5.4.1 进行开发

### 快速开始

1. 设置ESP-IDF环境:
   ```bash
   source /Users/yuzhuohui/esp/v5.4.1/esp-idf/export.sh
   ```

2. 配置目标芯片:
   ```bash
   idf.py set-target esp32s3
   ```

3. 编译项目:
   ```bash
   idf.py build
   ```

4. 烧录固件:
   ```bash
   idf.py flash
   ```

5. 监控输出:
   ```bash
   idf.py monitor
   ```

或者使用提供的脚本:
```bash
./build_test.sh
```

## 项目结构

- `main/` - 主应用程序代码
- `components/hc-sr04/` - 超声波传感器驱动
- `CMakeLists.txt` - 项目构建配置
- `sdkconfig.defaults` - ESP-IDF默认配置（启用PSRAM）

## 技术支持

项目已配置8MB PSRAM支持，确保音频处理和传感器数据缓存有足够的内存空间。
