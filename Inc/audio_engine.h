#ifndef AUDIO_ENGINE_H
#define AUDIO_ENGINE_H

#include <stdint.h>

#define AUDIO_SAMPLE_RATE   20000U
#define AUDIO_PWM_MID       128U
#define DDS_COEFF           214748UL
#define ENV_DECAY_FAST      32717U
#define ENV_DECAY_MED       32745U
#define ENV_DECAY_SLOW      32762U

void Audio_Init(void);
void Audio_TriggerNote(uint32_t freq_hz, uint8_t velocity_0_127);
void Audio_ISR(void);

#endif
