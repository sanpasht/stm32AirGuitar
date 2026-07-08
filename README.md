# Air Guitar: STM32F446RE + MPU-6050

A real-time embedded air guitar instrument. Strumming gestures trigger synthesized guitar notes; wrist tilt selects the pitch. Runs entirely on a Nucleo-F446RE with no OS, no Arduino abstractions, and no blocking delays.

---

## Hardware

| Component | Part | Notes |
|-----------|------|-------|
| MCU | STM32F446RE (Nucleo-F446RE) | 180 MHz Cortex-M4 |
| IMU | GY-521 (MPU-6050) | I2C, 3-axis accel + gyro |
| Amplifier | PAM8403 | Super Mini class-D |
| Speaker | 4Ω 3W | bare terminals |

### Wiring

| Signal | STM32 Pin | Nucleo Header |
|--------|-----------|---------------|
| I2C SDA | PB9 | CN9 D14 |
| I2C SCL | PB8 | CN9 D15 |
| PWM audio out | PA8 | CN9 D7 |
| IMU VCC | n/a | 3V3 |
| IMU GND | n/a | GND |
| PAM8403 VCC | n/a | 5V (USB/VIN) |
| PAM8403 GND | n/a | GND |

PA8 connects directly to the PAM8403 `L IN` pin, with no filtering in between. The PAM8403's input coupling and the speaker's own frequency response attenuate the ~703 kHz PWM carrier enough that it doesn't need an external RC stage.

A full wiring diagram is included: **[`air_guitar_schematic.svg`](air_guitar_schematic.svg)**.

> **Warning:** Always verify VCC is connected to 3V3, not GND, before powering up. Reverse power will damage the MPU-6050.
> **Warning:** PAM8403 typically needs ~5V, not 3V3. Confirm your specific board's rated supply before wiring VCC.

---

## Architecture

### Execution model

```
Main loop (1 kHz)          TIM2 ISR (20 kHz)
─────────────────          ─────────────────
MPU6050_ReadAll()          Audio_ISR()
Gesture_Process()            └─ DDS phase accumulate
  └─ strum detected?           └─ sine LUT lookup
       └─ Audio_TriggerNote()  └─ Q15 envelope decay
                               └─ write TIM1 CCR1
```

All cross-domain state is `volatile`. No blocking calls anywhere.

### Audio engine

- **Carrier:** TIM1 PWM on PA8, ~703 kHz, 8-bit resolution
- **Sample rate:** TIM2 interrupt at 20 kHz
- **Synthesis:** 32-bit DDS phase accumulator + 256-entry sine LUT
- **Envelope:** Q15 exponential decay, velocity-scaled amplitude

### Gesture engine

- **Gravity filter:** IIR low-pass on raw accelerometer data
- **Dynamic acceleration:** magnitude of (raw − gravity) vector
- **Strum detection:** falling-edge threshold with cooldown timer
- **Note selection:** tilt angle mapped to 8 notes with hysteresis

---

## Source Files

```
Core/
├── Inc/
│   ├── mpu6050.h        # I2C driver interface
│   ├── gesture.h        # Gesture processing interface
│   └── audio_engine.h   # Audio synthesis interface
└── Src/
    ├── mpu6050.c        # MPU-6050 burst read, I2C HAL
    ├── gesture.c        # IIR filter, strum detect, note select
    ├── audio_engine.c   # DDS, sine LUT, envelope
    ├── main.c           # 1 kHz main loop, init
    └── stm32f4xx_it.c   # TIM2 ISR → Audio_ISR()
```

---

## Building

1. Open the project in **STM32CubeIDE v2.1.1+**
2. Peripheral configuration is in the `.ioc` file (open with standalone **STM32CubeMX**)
3. Build: `Ctrl+B`, should produce 0 errors, 0 warnings
4. Flash: `Run → Debug` or use ST-Link

> **Note:** STM32CubeIDE v2.0+ removed the integrated CubeMX plugin. The `.ioc` file must be opened and code regenerated using CubeMX as a separate application.

---

## CubeMX Configuration

| Peripheral | Setting |
|------------|---------|
| I2C1 | PB8/PB9, Fast Mode 400 kHz, GPIO pull = `GPIO_PULLUP` |
| TIM1 CH1 | PWM on PA8, prescaler for ~703 kHz carrier |
| TIM2 | Base timer interrupt, 20 kHz, NVIC enabled |
| USART2 | 115200 baud (ST-Link virtual COM, debug use) |

> **Critical:** I2C GPIO pull **must** be set to `GPIO_PULLUP` in `stm32f4xx_hal_msp.c`. `GPIO_NOPULL` silently breaks I2C communication.

---

## Debugging Notes

Hard-won lessons from bring-up:

- **Bus scan returns 0x00 on all addresses**: check RCC clock enables for I2C1 and GPIOB, init ordering, and physical wiring continuity before assuming a bad sensor.
- **Intermittent I2C reads**: press the GY-521 module firmly into the breadboard. A loose VCC pin is indistinguishable from a firmware bug.
- **CubeMX defaults I2C1 to PB6/PB7**: verify it is reassigned to PB8/PB9 (D15/D14 on CN9) before generating code.
- **Source files in wrong folder**: `.c` files belong in `Core/Src`, not `Core/Inc`. Misplacement can cause silent build or link issues.
- **Silent audio output**: check `TIM1->BDTR.MOE` is set (advanced timer main output enable) and confirm `TIM1->CCR1` is moving in the debugger during a triggered note. A GPIO toggle inside `Audio_ISR()` is a good sanity check that the ISR is even firing.

---

## Status

| Subsystem | Status |
|-----------|--------|
| MPU-6050 I2C read | Verified |
| Strum detection (LED) | Verified |
| Audio synthesis (PWM) | Compiles, 0 errors / 0 warnings |
| Audio path wiring (PA8 → PAM8403 → speaker) | Bring-up in progress |
| End-to-end gesture → note | Pending final audio confirmation |
