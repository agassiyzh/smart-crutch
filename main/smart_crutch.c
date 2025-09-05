#include "hc_sr04.h"
#include "vibration_motor.h"
#include "audio_alert.h"
#include "esp_log.h"
#include "esp_err.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "SmartCrutch";

// 系统配置
#define OBSTACLE_THRESHOLD_CM 50.0f
#define MEASUREMENT_INTERVAL_MS 100
#define MAX_INIT_RETRIES 3

// 系统状态
typedef enum {
    SYSTEM_STATE_INIT,
    SYSTEM_STATE_RUNNING,
    SYSTEM_STATE_ERROR,
    SYSTEM_STATE_SHUTDOWN
} system_state_t;

// 警报状态
typedef enum {
    ALERT_STATE_CLEAR,
    ALERT_STATE_ACTIVE,
    ALERT_STATE_ERROR
} alert_state_t;

// 系统上下文
typedef struct {
    system_state_t system_state;
    alert_state_t alert_state;
    float last_distance_cm;
    uint32_t error_count;
    uint32_t measurement_count;
} smart_crutch_context_t;

static smart_crutch_context_t s_context = {0};

// 初始化所有组件
static esp_err_t initialize_components(void) {
    ESP_LOGI(TAG, "Initializing smart crutch components...");
    
    esp_err_t ret;
    
    // 初始化超声波传感器
    ret = hc_sr04_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize HC-SR04: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 初始化震动马达
    ret = vibration_motor_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize vibration motor: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 初始化音频系统
    ret = audio_alert_init();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize audio alert: %s", esp_err_to_name(ret));
        return ret;
    }
    
    ESP_LOGI(TAG, "All components initialized successfully");
    return ESP_OK;
}

// 清理所有组件
static void cleanup_components(void) {
    ESP_LOGI(TAG, "Cleaning up components...");
    
    audio_alert_deinit();
    vibration_motor_deinit();
    hc_sr04_deinit();
    
    ESP_LOGI(TAG, "All components cleaned up");
}

// 激活警报
static esp_err_t activate_alert(void) {
    if (s_context.alert_state == ALERT_STATE_ACTIVE) {
        return ESP_OK; // 已经激活
    }
    
    ESP_LOGW(TAG, "Obstacle detected at %.1f cm! Activating alert", s_context.last_distance_cm);
    
    esp_err_t ret = vibration_motor_on();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to activate vibration motor: %s", esp_err_to_name(ret));
        s_context.alert_state = ALERT_STATE_ERROR;
        return ret;
    }
    
    ret = audio_alert_play_warning();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to play audio alert: %s", esp_err_to_name(ret));
        vibration_motor_off(); // 回滚震动
        s_context.alert_state = ALERT_STATE_ERROR;
        return ret;
    }
    
    s_context.alert_state = ALERT_STATE_ACTIVE;
    return ESP_OK;
}

// 清除警报
static esp_err_t clear_alert(void) {
    if (s_context.alert_state == ALERT_STATE_CLEAR) {
        return ESP_OK; // 已经清除
    }
    
    ESP_LOGI(TAG, "Obstacle cleared, deactivating alert");
    
    esp_err_t ret = vibration_motor_off();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to deactivate vibration motor: %s", esp_err_to_name(ret));
    }
    
    ret = audio_alert_stop();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to stop audio alert: %s", esp_err_to_name(ret));
    }
    
    s_context.alert_state = ALERT_STATE_CLEAR;
    return ESP_OK;
}

// 处理距离测量
static esp_err_t process_distance_measurement(void) {
    hc_sr04_measurement_t measurement = hc_sr04_measure_distance();
    s_context.measurement_count++;
    
    if (!measurement.valid) {
        s_context.error_count++;
        
        // 容错模式：即使测量失败也继续运行
        if (s_context.error_count % 10 == 0) {  // 每10次失败输出一次警告
            ESP_LOGW(TAG, "Distance measurement failed (error count: %lu, continuing operation)", s_context.error_count);
        }
        
        // 如果错误过多，尝试重新初始化传感器
        if (s_context.error_count > 50) {
            ESP_LOGW(TAG, "Too many measurement errors, attempting sensor reinitialization");
            hc_sr04_deinit();
            vTaskDelay(pdMS_TO_TICKS(1000));  // 等待1秒
            esp_err_t ret = hc_sr04_init();
            if (ret == ESP_OK) {
                ESP_LOGI(TAG, "Sensor reinitialization successful");
                s_context.error_count = 0;
            } else {
                ESP_LOGW(TAG, "Sensor reinitialization failed, continuing with degraded performance");
            }
        }
        
        // 继续运行，不返回错误
        return ESP_OK;
    }
    
    // 重置错误计数
    s_context.error_count = 0;
    s_context.last_distance_cm = measurement.distance_cm;
    
    ESP_LOGD(TAG, "Distance: %.1f cm", measurement.distance_cm);
    
    // 检查是否需要警报
    bool obstacle_detected = measurement.distance_cm < OBSTACLE_THRESHOLD_CM;
    
    if (obstacle_detected) {
        return activate_alert();
    } else {
        return clear_alert();
    }
}

// 主循环
static void main_loop(void) {
    while (s_context.system_state == SYSTEM_STATE_RUNNING) {
        esp_err_t ret = process_distance_measurement();
        
        // 容错模式：即使处理失败也继续运行
        if (ret != ESP_OK) {
            ESP_LOGW(TAG, "Error in distance processing, continuing operation");
            // 不停止系统，继续运行
        }
        
        vTaskDelay(pdMS_TO_TICKS(MEASUREMENT_INTERVAL_MS));
    }
}

void app_main(void) {
    ESP_LOGI(TAG, "Smart Crutch System Starting...");
    ESP_LOGI(TAG, "Obstacle detection threshold: %.1f cm", OBSTACLE_THRESHOLD_CM);
    
    // 初始化系统状态
    s_context.system_state = SYSTEM_STATE_INIT;
    s_context.alert_state = ALERT_STATE_CLEAR;
    s_context.error_count = 0;
    s_context.measurement_count = 0;
    
    // 初始化组件
    esp_err_t ret = initialize_components();
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to initialize components, system cannot start");
        s_context.system_state = SYSTEM_STATE_ERROR;
        return;
    }
    
    // 进入运行状态
    s_context.system_state = SYSTEM_STATE_RUNNING;
    ESP_LOGI(TAG, "System entering main loop");
    
    // 主循环
    main_loop();
    
    // 清理
    s_context.system_state = SYSTEM_STATE_SHUTDOWN;
    cleanup_components();
    
    ESP_LOGI(TAG, "System shutdown complete");
}