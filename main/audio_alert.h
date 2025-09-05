#ifndef AUDIO_ALERT_H
#define AUDIO_ALERT_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

// 音频配置
#define SAMPLE_RATE 16000
#define AUDIO_BUFFER_SIZE 1024
#define WARNING_FREQUENCY_HZ 1000
#define WARNING_AMPLITUDE 20000  // 增加音量
#define I2S_NUM I2S_NUM_0

// MAX98357引脚定义
#define MAX98357_SD_GPIO 15  // 关断控制引脚

// 音频状态
typedef enum {
    AUDIO_STATE_IDLE,
    AUDIO_STATE_PLAYING,
    AUDIO_STATE_ERROR
} audio_state_t;

// API函数
esp_err_t audio_alert_init(void);
void audio_alert_deinit(void);
esp_err_t audio_alert_play_warning(void);
esp_err_t audio_alert_stop(void);
audio_state_t audio_alert_get_state(void);

#endif // AUDIO_ALERT_H