#include "hc_sr04.h"
#include "driver/gpio.h"
#include "esp_timer.h"
#include "esp_log.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string.h>

static const char *TAG = "HC-SR04";

// 静态状态实例 - 单例模式
static hc_sr04_state_t s_sensor_state = {0};

// ISR处理函数 - 现在访问结构体成员
static void IRAM_ATTR echo_isr_handler(void *arg) {
    uint32_t gpio_num = (uint32_t)arg;
    int level = gpio_get_level(gpio_num);
    uint64_t current_time = esp_timer_get_time();
    
    if (level == 1) {
        s_sensor_state.echo_start_time = current_time;
        s_sensor_state.echo_received = false;
    } else {
        s_sensor_state.echo_end_time = current_time;
        s_sensor_state.echo_received = true;
    }
}

esp_err_t hc_sr04_init(void) {
    if (s_sensor_state.initialized) {
        ESP_LOGW(TAG, "HC-SR04 already initialized");
        return ESP_OK;
    }
    
    // 初始化状态
    memset(&s_sensor_state, 0, sizeof(s_sensor_state));
    
    // 配置TRIG引脚
    gpio_config_t trig_conf = {
        .pin_bit_mask = (1ULL << HC_SR04_TRIG_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    esp_err_t ret = gpio_config(&trig_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure TRIG pin: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 配置ECHO引脚
    gpio_config_t echo_conf = {
        .pin_bit_mask = (1ULL << HC_SR04_ECHO_GPIO),
        .mode = GPIO_MODE_INPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_ANYEDGE
    };
    ret = gpio_config(&echo_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure ECHO pin: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 安装GPIO ISR服务
    ret = gpio_install_isr_service(0);
    if (ret != ESP_OK && ret != ESP_ERR_INVALID_STATE) {
        ESP_LOGE(TAG, "Failed to install ISR service: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 添加ISR处理函数
    ret = gpio_isr_handler_add(HC_SR04_ECHO_GPIO, echo_isr_handler, (void *)HC_SR04_ECHO_GPIO);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to add ISR handler: %s", esp_err_to_name(ret));
        return ret;
    }
    
    s_sensor_state.initialized = true;
    ESP_LOGI(TAG, "HC-SR04 initialized successfully");
    return ESP_OK;
}

void hc_sr04_deinit(void) {
    if (!s_sensor_state.initialized) {
        return;
    }
    
    gpio_isr_handler_remove(HC_SR04_ECHO_GPIO);
    gpio_uninstall_isr_service();
    
    s_sensor_state.initialized = false;
    ESP_LOGI(TAG, "HC-SR04 deinitialized");
}

hc_sr04_measurement_t hc_sr04_measure_distance(void) {
    hc_sr04_measurement_t result = {0};
    
    if (!s_sensor_state.initialized) {
        ESP_LOGE(TAG, "HC-SR04 not initialized");
        return result;
    }
    
    // 重置状态
    s_sensor_state.echo_received = false;
    s_sensor_state.echo_start_time = 0;
    s_sensor_state.echo_end_time = 0;
    
    // 发送触发脉冲
    gpio_set_level(HC_SR04_TRIG_GPIO, 0);
    esp_rom_delay_us(2);
    gpio_set_level(HC_SR04_TRIG_GPIO, 1);
    esp_rom_delay_us(TRIG_PULSE_WIDTH_US);
    gpio_set_level(HC_SR04_TRIG_GPIO, 0);
    
    // 等待回波或超时
    uint32_t timeout_ticks = pdMS_TO_TICKS(ECHO_TIMEOUT_MS);
    uint32_t start_ticks = xTaskGetTickCount();
    
    while (!s_sensor_state.echo_received && 
           (xTaskGetTickCount() - start_ticks) < timeout_ticks) {
        vTaskDelay(pdMS_TO_TICKS(1));
    }
    
    // 计算距离
    if (s_sensor_state.echo_received && 
        s_sensor_state.echo_end_time > s_sensor_state.echo_start_time) {
        
        uint64_t pulse_duration = s_sensor_state.echo_end_time - s_sensor_state.echo_start_time;
        result.distance_cm = (pulse_duration * SOUND_SPEED_CM_PER_US) / 2.0f;
        result.valid = true;
        result.timestamp_us = esp_timer_get_time();
        
        ESP_LOGD(TAG, "Distance: %.1f cm", result.distance_cm);
    } else {
        ESP_LOGW(TAG, "Distance measurement failed - no echo received");
    }
    
    return result;
}

bool hc_sr04_is_obstacle_detected(float threshold_cm) {
    hc_sr04_measurement_t measurement = hc_sr04_measure_distance();
    return measurement.valid && measurement.distance_cm < threshold_cm;
}