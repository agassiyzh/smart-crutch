#!/bin/bash

echo "Setting up ESP-IDF environment..."
source /Users/yuzhuohui/esp/v5.4.1/esp-idf/export.sh

echo "Setting target to ESP32-S3..."
idf.py set-target esp32s3

echo "Building project..."
idf.py build

echo "Build complete!"
echo "To flash: idf.py flash"
echo "To monitor: idf.py monitor"