#ifndef VIBRATION_MOTOR_H
#define VIBRATION_MOTOR_H

#include <stdbool.h>
#include "esp_err.h"

// GPIO引脚定义
#define VIBRATION_MOTOR_GPIO 4

// 震动马达状态
typedef enum {
    VIBRATION_STATE_OFF,
    VIBRATION_STATE_ON,
    VIBRATION_STATE_ERROR
} vibration_state_t;

// API函数
esp_err_t vibration_motor_init(void);
void vibration_motor_deinit(void);
esp_err_t vibration_motor_on(void);
esp_err_t vibration_motor_off(void);
vibration_state_t vibration_motor_get_state(void);

#endif // VIBRATION_MOTOR_H