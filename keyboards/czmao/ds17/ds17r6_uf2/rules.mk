# APM32F103CBT6 = 128KB flash; uf2boot ld gives 128k + offset 0x4000 + _board_magic_reg
MCU_LDSCRIPT = STM32F103xB_uf2boot

# BOOTLOADER=custom injects platforms/chibios/bootloaders/custom.c, which only
# provides weak stubs, so the keyboard-level bootloader.c override below wins
# (BOOTLOADER=uf2boot would inject a strong uf2boot.c and clash with it).
# The override is required so that soft_reset_keyboard()/mcu_reset() writes
# uf2boot's MAGIC_APP, otherwise 恢复出厂设置 / EE_CLR land in the UF2 drive.
# BOARD is pinned to the platform board used by the known-good r6 / ds22_r6_uf2
# builds (stm32duino / uf2boot both force BOARD=STM32_F103_STM32DUINO in
# bootloader.mk), keeping the same proven board chain.
BOOTLOADER = custom
BOARD = STM32_F103_STM32DUINO
FIRMWARE_FORMAT = uf2

SRC += bootloader.c

# WS2812 on B13 = TIM1_CH1N: PWM+DMA instead of bitbang (same as ds22_r6_uf2).
# Bitbang output degrades into strobing garbage on marginal USB supplies;
# the DS22 PWM driver on the same cable stays clean.
WS2812_DRIVER = pwm
