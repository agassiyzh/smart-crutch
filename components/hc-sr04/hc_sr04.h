#ifndef HC_SR04_H
#define HC_SR04_H

#include <stdint.h>
#include <stdbool.h>
#include "esp_err.h"

// GPIO引脚定义
#define HC_SR04_TRIG_GPIO 20
#define HC_SR04_ECHO_GPIO 21

// 超声波常量
#define SOUND_SPEED_CM_PER_US 0.0343f
#define TRIG_PULSE_WIDTH_US 10
#define ECHO_TIMEOUT_MS 25

// 距离测量结果
typedef struct {
    float distance_cm;
    bool valid;
    uint64_t timestamp_us;
} hc_sr04_measurement_t;

// 传感器状态
typedef struct {
    uint64_t echo_start_time;
    uint64_t echo_end_time;
    bool echo_received;
    bool initialized;
} hc_sr04_state_t;

// API函数
esp_err_t hc_sr04_init(void);
void hc_sr04_deinit(void);
hc_sr04_measurement_t hc_sr04_measure_distance(void);
bool hc_sr04_is_obstacle_detected(float threshold_cm);

#endif // HC_SR04_H