#include "audio_alert.h"
#include "driver/i2s.h"
#include "driver/gpio.h"
#include "esp_log.h"
#include "math.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

static const char *TAG = "AudioAlert";

// 静态状态
static audio_state_t s_audio_state = AUDIO_STATE_IDLE;
static int16_t s_warning_audio_buffer[AUDIO_BUFFER_SIZE];
static bool s_audio_initialized = false;
static bool s_play_task_running = false;

// 预计算警告音频数据 - 单声道格式
static void precompute_warning_audio(void) {
    for (int i = 0; i < AUDIO_BUFFER_SIZE; i++) {
        float time = (float)i / SAMPLE_RATE;
        // 生成1000Hz正弦波
        s_warning_audio_buffer[i] = (int16_t)(
            sin(2.0f * M_PI * WARNING_FREQUENCY_HZ * time) * WARNING_AMPLITUDE
        );
    }
    ESP_LOGI(TAG, "Warning audio precomputed (mono, %d samples, amplitude: %d)", AUDIO_BUFFER_SIZE, WARNING_AMPLITUDE);
}

// 音频播放任务 - 持续播放直到停止
static void audio_play_task(void *pvParameters) {
    uint32_t loop_count = 0;
    
    ESP_LOGI(TAG, "Starting continuous audio playback");
    
    while (s_play_task_running) {
        size_t bytes_written;
        esp_err_t ret = i2s_write(I2S_NUM, s_warning_audio_buffer, 
                                 sizeof(s_warning_audio_buffer), &bytes_written, portMAX_DELAY);
        
        if (ret != ESP_OK) {
            ESP_LOGE(TAG, "Failed to write audio data: %s", esp_err_to_name(ret));
            break;
        }
        
        loop_count++;
        if (loop_count % 10 == 0) {  // 每10次循环输出一次日志
            ESP_LOGI(TAG, "Loop %lu: Wrote %d bytes of audio data", loop_count, bytes_written);
        }
    }
    
    ESP_LOGI(TAG, "Audio playback stopped after %lu loops", loop_count);
    s_play_task_running = false;
    s_audio_state = AUDIO_STATE_IDLE;
    vTaskDelete(NULL);
}

esp_err_t audio_alert_init(void) {
    if (s_audio_initialized) {
        ESP_LOGW(TAG, "Audio system already initialized");
        return ESP_OK;
    }
    
    // 预计算音频数据
    precompute_warning_audio();
    
    // 配置MAX98357 SD引脚（关断控制）
    gpio_config_t sd_conf = {
        .pin_bit_mask = (1ULL << MAX98357_SD_GPIO),
        .mode = GPIO_MODE_OUTPUT,
        .pull_up_en = GPIO_PULLUP_DISABLE,
        .pull_down_en = GPIO_PULLDOWN_DISABLE,
        .intr_type = GPIO_INTR_DISABLE
    };
    
    esp_err_t ret = gpio_config(&sd_conf);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to configure MAX98357 SD pin: %s", esp_err_to_name(ret));
        return ret;
    }
    
    // 启用MAX98357放大器（SD引脚设为高电平）
    gpio_set_level(MAX98357_SD_GPIO, 1);
    ESP_LOGI(TAG, "MAX98357 amplifier enabled (SD pin set HIGH)");
    
    // I2S配置 - 单声道
    i2s_config_t i2s_config = {
        .mode = I2S_MODE_MASTER | I2S_MODE_TX,
        .sample_rate = SAMPLE_RATE,
        .bits_per_sample = I2S_BITS_PER_SAMPLE_16BIT,
        .channel_format = I2S_CHANNEL_FMT_ONLY_LEFT,  // 单声道
        .communication_format = I2S_COMM_FORMAT_STAND_I2S,
        .dma_buf_count = 8,
        .dma_buf_len = AUDIO_BUFFER_SIZE,
        .use_apll = false,
        .tx_desc_auto_clear = true,
        .fixed_mclk = 0
    };

    i2s_pin_config_t pin_config = {
        .bck_io_num = GPIO_NUM_18,
        .ws_io_num = GPIO_NUM_17,
        .data_out_num = GPIO_NUM_16,
        .data_in_num = I2S_PIN_NO_CHANGE
    };

    ret = i2s_driver_install(I2S_NUM, &i2s_config, 0, NULL);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to install I2S driver: %s", esp_err_to_name(ret));
        s_audio_state = AUDIO_STATE_ERROR;
        return ret;
    }
    
    ret = i2s_set_pin(I2S_NUM, &pin_config);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set I2S pins: %s", esp_err_to_name(ret));
        s_audio_state = AUDIO_STATE_ERROR;
        return ret;
    }
    
    // 设置时钟 - 单声道
    ret = i2s_set_clk(I2S_NUM, SAMPLE_RATE, I2S_BITS_PER_SAMPLE_16BIT, I2S_CHANNEL_MONO);
    if (ret != ESP_OK) {
        ESP_LOGE(TAG, "Failed to set I2S clock: %s", esp_err_to_name(ret));
        s_audio_state = AUDIO_STATE_ERROR;
        return ret;
    }
    
    s_audio_initialized = true;
    s_audio_state = AUDIO_STATE_IDLE;
    s_play_task_running = false;
    ESP_LOGI(TAG, "MAX98357 audio system initialized successfully (mono, %d Hz)", SAMPLE_RATE);
    return ESP_OK;
}

void audio_alert_deinit(void) {
    if (!s_audio_initialized) {
        return;
    }
    
    audio_alert_stop();
    i2s_driver_uninstall(I2S_NUM);
    
    s_audio_initialized = false;
    s_audio_state = AUDIO_STATE_ERROR;
    s_play_task_running = false;
    ESP_LOGI(TAG, "Audio system deinitialized");
}

esp_err_t audio_alert_play_warning(void) {
    if (!s_audio_initialized) {
        ESP_LOGE(TAG, "Audio system not initialized");
        return ESP_ERR_INVALID_STATE;
    }
    
    if (s_audio_state == AUDIO_STATE_PLAYING) {
        ESP_LOGW(TAG, "Audio already playing");
        return ESP_OK;
    }
    
    // 启动播放任务
    s_play_task_running = true;
    s_audio_state = AUDIO_STATE_PLAYING;
    
    BaseType_t ret = xTaskCreate(audio_play_task, "audio_play", 4096, NULL, 5, NULL);
    if (ret != pdPASS) {
        ESP_LOGE(TAG, "Failed to create audio play task");
        s_play_task_running = false;
        s_audio_state = AUDIO_STATE_ERROR;
        return ESP_FAIL;
    }
    
    ESP_LOGI(TAG, "Continuous warning audio started");
    return ESP_OK;
}

esp_err_t audio_alert_stop(void) {
    if (!s_audio_initialized) {
        return ESP_ERR_INVALID_STATE;
    }
    
    s_play_task_running = false;
    
    esp_err_t ret = i2s_zero_dma_buffer(I2S_NUM);
    if (ret == ESP_OK) {
        s_audio_state = AUDIO_STATE_IDLE;
        ESP_LOGI(TAG, "Audio stopped");
    } else {
        ESP_LOGE(TAG, "Failed to stop audio: %s", esp_err_to_name(ret));
    }
    
    return ret;
}

audio_state_t audio_alert_get_state(void) {
    return s_audio_state;
}