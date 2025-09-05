#include "vibration_motor.h"
#include "driver/gpio.h"
#include "esp_log.h"

static const char *TAG = "VibrationMotor";

// 静态状态
static vibration_state_t s_vibration_state = VIBRATION_STATE_ERROR;
static bool s_vibration_initialized = false;

esp_err_t vibration_motor_init(void) {
    if (s_vibration_initialized) {
        ESP_LOGW(TAG, "Vibration motor already initialized");
        return ESP_OK;
    }
    
    gpio_config_t io_conf = {
        .pin_bit_mask = (1ULL << VIBRATION_MOTOR_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    
    esp_err_t ret = gpio_config(&io_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure vibration motor GPIO: %s", esp_err_to_name(ret));
        s_vibration_state = VIBRATION_STATE_ERROR;
        return ret;
    }
    
    // 初始状态为关闭
    gpio_set_level(VIBRATION_MOTOR_GPIO, 0);
    
    s_vibration_initialized = true;
    s_vibration_state = VIBRATION_STATE_OFF;
    ESP_LOGI(TAG, "Vibration motor initialized successfully");
    return ESP_OK;
}

void vibration_motor_deinit(void) {
    if (!s_vibration_initialized) {
        return;
    }
    
    vibration_motor_off();
    s_vibration_initialized = false;
    s_vibration_state = VIBRATION_STATE_ERROR;
    ESP_LOGI(TAG, "Vibration motor deinitialized");
}

esp_err_t vibration_motor_on(void) {
    if (!s_vibration_initialized) {
        ESP_LOGE(TAG, "Vibration motor not initialized");
        return ESP_ERR_INVALID_STATE;
    }
    
    if (s_vibration_state == VIBRATION_STATE_ON) {
        ESP_LOGW(TAG, "Vibration motor already on");
        return ESP_OK;
    }
    
    gpio_set_level(VIBRATION_MOTOR_GPIO, 1);
    s_vibration_state = VIBRATION_STATE_ON;
    ESP_LOGD(TAG, "Vibration motor turned on");
    return ESP_OK;
}

esp_err_t vibration_motor_off(void) {
    if (!s_vibration_initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    
    if (s_vibration_state == VIBRATION_STATE_OFF) {
        ESP_LOGW(TAG, "Vibration motor already off");
        return ESP_OK;
    }
    
    gpio_set_level(VIBRATION_MOTOR_GPIO, 0);
    s_vibration_state = VIBRATION_STATE_OFF;
    ESP_LOGD(TAG, "Vibration motor turned off");
    return ESP_OK;
}

vibration_state_t vibration_motor_get_state(void) {
    return s_vibration_state;
}