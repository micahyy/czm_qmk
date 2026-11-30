/* DS22 R6 uses uf2boot_czm_apm32f103 (mmoskal/uf2-stm32f103), not
 * CherryUF2. Its reset word is _board_magic_reg at 0x20004000:
 *   0x544F4F42 MAGIC_BOOT -> enter UF2 mode
 *   0x3F82722A MAGIC_APP -> jump to application
 *   any other value       -> enter UF2 mode
 *
 * Factory reset and other soft resets must explicitly request MAGIC_APP;
 * otherwise uf2boot treats the reset as a bootloader request.
 */
#include <stdint.h>
#include <hal.h>
#include "bootloader.h"

// From mmoskal/uf2-stm32f103's backup.c
extern uint32_t _board_magic_reg[];
#define MAGIC_REG  _board_magic_reg[0]
#define MAGIC_BOOT 0x544F4F42UL
#define MAGIC_APP  0x3F82722AUL

void bootloader_jump(void) {
    MAGIC_REG = MAGIC_BOOT;
    NVIC_SystemReset();
}

void mcu_reset(void) {
    MAGIC_REG = MAGIC_APP;
    NVIC_SystemReset();
}

/* no two-stage reset needed */
void enter_bootloader_mode_if_requested(void) {}
