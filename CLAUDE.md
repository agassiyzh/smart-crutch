# CLAUDE.md

This file provides guidance to Claude Code (claude.ai/code) when working with code in this repository.

## Project Overview

This is an ESP32-S3 based smart crutch project that uses:
- **MCU**: ESP32-S3
- **Framework**: ESP-IDF v5.4.1
- **Sensor**: HC-SR04 ultrasonic distance sensor
- **Outputs**: Vibration motor and MAX98357 audio amplifier with speaker
- **Purpose**: Obstacle detection and alert system for assistive mobility

## Development Environment

### ESP-IDF Setup
```bash
# Source the ESP-IDF environment
source /Users/yuzhuohui/esp/v5.4.1/esp-idf/export.sh

# Set target to ESP32-S3
idf.py set-target esp32s3

# Build the project
idf.py build

# Flash to device
idf.py flash

# Monitor serial output
idf.py monitor
```

### PlatformIO (Alternative)
```bash
# Build project
pio run

# Upload to device
pio run --target upload

# Monitor serial
pio device monitor
```

## Hardware Configuration

### GPIO Pin Mapping:
- **HC-SR04 Trig**: GPIO20
- **HC-SR04 Echo**: GPIO21  
- **MAX98357 DIN**: GPIO16
- **MAX98357 BCLK**: GPIO18
- **MAX98357 LRCLK**: GPIO17
- **MAX98357 SD**: GPIO15
- **Vibration Motor**: GPIO4

### Key Components:
- Ultrasonic distance sensing with obstacle detection threshold at 0.2m
- Audio alerts through MAX98357 I2S amplifier
- Haptic feedback via vibration motor
- Real-time distance monitoring

## Project Structure

This is a new ESP-IDF project. Typical structure will include:
- `main/` directory with application code
- `CMakeLists.txt` for build configuration
- `sdkconfig` for project configuration
- Component-based architecture following ESP-IDF conventions

## Common Development Tasks

1. **Building and Flashing**: Use `idf.py build` followed by `idf.py flash`
2. **Serial Monitoring**: Use `idf.py monitor` to view debug output
3. **Configuration**: Edit `sdkconfig` or use `idf.py menuconfig`
4. **Component Development**: Follow ESP-IDF component model

## Key Features to Implement

Based on README requirements:
- Real-time distance measurement using HC-SR04
- Obstacle detection with 0.2m threshold
- Dual alert system (audio + vibration)
- Clean alert termination when distance > 0.2m

## Debugging

- Use ESP_LOG* macros for logging
- Monitor serial output at 115200 baud
- Check hardware connections if sensors not responding
- Verify GPIO configurations match physical wiring