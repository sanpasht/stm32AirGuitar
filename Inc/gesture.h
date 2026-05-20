#ifndef GESTURE_H
#define GESTURE_H

#include "mpu6050.h"
#include <stdint.h>

#define STRUM_THRESHOLD     6000
#define STRUM_COOLDOWN_MS   250
#define NUM_NOTES           8

typedef struct {
    uint8_t  strum_fired;
    uint8_t  velocity;
    uint8_t  note_index;
} GestureResult_t;

void Gesture_Init(void);
void Gesture_Process(const MPU6050_Data_t *imu, GestureResult_t *result);

extern const uint32_t note_freq_hz[NUM_NOTES];

#endif
