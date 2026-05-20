#include "gesture.h"

const uint32_t note_freq_hz[NUM_NOTES] = {
    82, 110, 147, 196, 247, 330, 440, 587
};

#define GRAV_SHIFT  6

static int32_t grav_x = 0;
static int32_t grav_y = 0;
static int32_t grav_z = 16384;

typedef enum { STRUM_IDLE, STRUM_ACTIVE, STRUM_COOLDOWN } StrumState_t;

static StrumState_t strum_state  = STRUM_IDLE;
static uint32_t     cooldown_cnt = 0;
static int32_t      strum_peak   = 0;

#define NOTE_CONFIRM_SAMPLES  3
static uint8_t current_note    = 0;
static uint8_t candidate_note  = 0;
static uint8_t confirm_count   = 0;

static uint32_t isqrt32(uint32_t n)
{
    if (n == 0) return 0;
    uint32_t x = n >> 1;
    if (x == 0) return 1;
    uint32_t prev;
    do {
        prev = x;
        x = (x + n / x) >> 1;
    } while (x < prev);
    return prev;
}

void Gesture_Init(void)
{
    grav_x        = 0;
    grav_y        = 0;
    grav_z        = 16384;
    strum_state   = STRUM_IDLE;
    cooldown_cnt  = 0;
    strum_peak    = 0;
    current_note  = 0;
    candidate_note = 0;
    confirm_count = 0;
}

void Gesture_Process(const MPU6050_Data_t *imu, GestureResult_t *result)
{
    result->strum_fired = 0;
    result->velocity    = 0;
    result->note_index  = current_note;

    /* Update gravity IIR filter */
    grav_x += ((int32_t)imu->ax - grav_x) >> GRAV_SHIFT;
    grav_y += ((int32_t)imu->ay - grav_y) >> GRAV_SHIFT;
    grav_z += ((int32_t)imu->az - grav_z) >> GRAV_SHIFT;

    /* Extract dynamic acceleration */
    int32_t dyn_x = (int32_t)imu->ax - grav_x;
    int32_t dyn_y = (int32_t)imu->ay - grav_y;
    int32_t dyn_z = (int32_t)imu->az - grav_z;

    /* Compute magnitude safely */
    int32_t sx = dyn_x >> 2;
    int32_t sy = dyn_y >> 2;
    int32_t sz = dyn_z >> 2;
    uint32_t mag_sq = (uint32_t)(sx*sx) + (uint32_t)(sy*sy) + (uint32_t)(sz*sz);
    uint32_t mag = isqrt32(mag_sq) << 2;

    /* Strum state machine */
    switch (strum_state) {

        case STRUM_IDLE:
            if ((int32_t)mag >= STRUM_THRESHOLD) {
                strum_state = STRUM_ACTIVE;
                strum_peak  = (int32_t)mag;
            }
            break;

        case STRUM_ACTIVE:
            if ((int32_t)mag > strum_peak) {
                strum_peak = (int32_t)mag;
            }
            if ((int32_t)mag < STRUM_THRESHOLD) {
                result->strum_fired = 1;

                int32_t vel = ((strum_peak - STRUM_THRESHOLD) * 127)
                              / (3 * STRUM_THRESHOLD);
                if (vel < 1)   vel = 1;
                if (vel > 127) vel = 127;
                result->velocity = (uint8_t)vel;

                strum_peak   = 0;
                cooldown_cnt = STRUM_COOLDOWN_MS;
                strum_state  = STRUM_COOLDOWN;
            }
            break;

        case STRUM_COOLDOWN:
            if (cooldown_cnt > 0) {
                cooldown_cnt--;
            } else {
                strum_state = STRUM_IDLE;
            }
            break;
    }

    /* Note selection from tilt */
    int32_t tilt_shifted = grav_y + 16384;
    if (tilt_shifted < 0)     tilt_shifted = 0;
    if (tilt_shifted > 32767) tilt_shifted = 32767;

    int32_t raw_note = (tilt_shifted * NUM_NOTES) >> 15;
    if (raw_note < 0)          raw_note = 0;
    if (raw_note >= NUM_NOTES) raw_note = NUM_NOTES - 1;

    uint8_t new_note = (uint8_t)raw_note;

    if (new_note == candidate_note) {
        if (++confirm_count >= NOTE_CONFIRM_SAMPLES) {
            current_note  = candidate_note;
            confirm_count = NOTE_CONFIRM_SAMPLES;
        }
    } else {
        candidate_note = new_note;
        confirm_count  = 0;
    }

    result->note_index = current_note;
}
