// Copyright 2024 QMK
// SPDX-License-Identifier: GPL-2.0-or-later

#pragma once

// WS2812 PWM+DMA on B13 = TIM1_CH1N, identical to ds22_r6_uf2 (same pinout).
#define WS2812_PWM_DRIVER               PWMD1
#define WS2812_PWM_CHANNEL              1
#define WS2812_PWM_COMPLEMENTARY_OUTPUT
#define WS2812_PWM_DMA_STREAM           STM32_DMA1_STREAM5
#define WS2812_PWM_DMA_CHANNEL          5
