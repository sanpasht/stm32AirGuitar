#include "audio_engine.h"
#include "stm32f4xx.h"

static const int8_t sine_lut[256] = {
      0,   3,   6,   9,  12,  15,  18,  21,
     24,  27,  30,  33,  36,  39,  42,  45,
     47,  50,  53,  55,  58,  60,  63,  65,
     67,  70,  72,  74,  76,  78,  80,  82,
     84,  86,  87,  89,  90,  92,  93,  94,
     96,  97,  98,  99, 100, 101, 102, 102,
    103, 104, 104, 105, 105, 106, 106, 106,
    106, 106, 107, 107, 107, 107, 107, 107,
    127, 107, 107, 107, 107, 107, 107, 106,
    106, 106, 106, 105, 105, 104, 104, 103,
    102, 102, 101, 100,  99,  98,  97,  96,
     94,  93,  92,  90,  89,  87,  86,  84,
     82,  80,  78,  76,  74,  72,  70,  67,
     65,  63,  60,  58,  55,  53,  50,  47,
     45,  42,  39,  36,  33,  30,  27,  24,
     21,  18,  15,  12,   9,   6,   3,   0,
      0,  -3,  -6,  -9, -12, -15, -18, -21,
    -24, -27, -30, -33, -36, -39, -42, -45,
    -47, -50, -53, -55, -58, -60, -63, -65,
    -67, -70, -72, -74, -76, -78, -80, -82,
    -84, -86, -87, -89, -90, -92, -93, -94,
    -96, -97, -98, -99,-100,-101,-102,-102,
   -103,-104,-104,-105,-105,-106,-106,-106,
   -106,-106,-107,-107,-107,-107,-107,-107,
   -127,-107,-107,-107,-107,-107,-107,-106,
   -106,-106,-106,-105,-105,-104,-104,-103,
   -102,-102,-101,-100, -99, -98, -97, -96,
    -94, -93, -92, -90, -89, -87, -86, -84,
    -82, -80, -78, -76, -74, -72, -70, -67,
    -65, -63, -60, -58, -55, -53, -50, -47,
    -45, -42, -39, -36, -33, -30, -27, -24,
    -21, -18, -15, -12,  -9,  -6,  -3,   0
};

static volatile uint32_t g_phase_acc = 0;
static volatile uint32_t g_phase_inc = 0;
static volatile uint16_t g_envelope  = 0;
static volatile uint16_t g_decay     = ENV_DECAY_MED;
static volatile uint8_t  g_max_amp   = 0;

void Audio_Init(void)
{
    g_phase_acc = 0;
    g_phase_inc = 0;
    g_envelope  = 0;
    g_decay     = ENV_DECAY_MED;
    g_max_amp   = 0;
}

void Audio_TriggerNote(uint32_t freq_hz, uint8_t velocity_0_127)
{
    uint8_t new_amp = velocity_0_127;
    if (new_amp < 4)   new_amp = 4;
    if (new_amp > 127) new_amp = 127;

    g_phase_inc = freq_hz * DDS_COEFF;
    g_max_amp   = new_amp;
    g_phase_acc = 0;
    __DSB();
    g_envelope  = 32767U;
}

void Audio_ISR(void)
{
    uint16_t env = g_envelope;

    if (env == 0) {
        TIM1->CCR1 = AUDIO_PWM_MID;
        return;
    }

    uint32_t acc = g_phase_acc + g_phase_inc;
    g_phase_acc = acc;

    int32_t sample = (int32_t)sine_lut[acc >> 24];

    int32_t out = (sample * (int32_t)g_max_amp * (int32_t)env) >> 22;

    uint32_t new_env = ((uint32_t)env * (uint32_t)g_decay) >> 15;
    g_envelope = (new_env < 16) ? 0 : (uint16_t)new_env;

    int32_t pwm = (int32_t)AUDIO_PWM_MID + out;
    if (pwm < 0)   pwm = 0;
    if (pwm > 255) pwm = 255;

    TIM1->CCR1 = (uint32_t)pwm;
}
