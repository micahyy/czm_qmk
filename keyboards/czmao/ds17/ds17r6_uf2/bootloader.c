/* DS17 R6 UF2 uses uf2boot_czm_apm32f103 (mmoskal/uf2-stm32f103), not
 * CherryUF2. Its reset word is _board_magic_reg at 0x20004000:
 *   0x544F4F42 MAGIC_BOOT -> enter UF2 mode
 *   0x3F82722A MAGIC_APP  -> jump to application
 *   any other value       -> enter UF2 mode
 *
 * QMK's platform uf2boot.c only sets MAGIC_BOOT in bootloader_jump() and
 * leaves mcu_reset() as a plain NVIC_SystemReset(), so a factory reset
 * (soft_reset_keyboard -> mcu_reset) inherits whatever was in the backup
 * register previously and uf2boot treats that as a bootloader request.
 *
 * This keyboard-local override makes soft resets explicitly request
 * MAGIC_APP, so EE_CLR / VIA 恢复出厂设置 stay in the application while
 * QK_BOOT / VIA 进入 Bootloader still land in the UF2 drive.
 */
#include <stdint.h>
#include <hal.h>
#include "wait.h"
#include "bootloader.h"

/* How long the device is held detached before the chip resets. The host hub
 * must see a sustained SE0 (USB debounce is 3ms, Windows wants clearly more)
 * before it removes the device node and fires the arrival event again. */
#define CZM_USB_DETACH_MS 500

// From mmoskal/uf2-stm32f103's backup.c
extern uint32_t _board_magic_reg[];
#define MAGIC_REG  _board_magic_reg[0]
#define MAGIC_BOOT 0x544F4F42UL
#define MAGIC_APP  0x3F82722AUL

/* Register map of the STM32F103/APM32F103 USB full-speed core and its RCC
 * gates (RM0008). Written as raw addresses on purpose: the ChibiOS LLD names
 * offset 0x58 of this IP BCDR and keeps its own masks private. */
#define CZM_USB_CNTR      (*(volatile uint32_t *)0x40005C40)
#define CZM_RCC_APB1RSTR  (*(volatile uint32_t *)0x4002100C)
#define CZM_RCC_APB1ENR   (*(volatile uint32_t *)0x4002101C)
#define CZM_CNTR_FRES     (1u << 0) /* hold the USB core in reset        */
#define CZM_CNTR_PDWN     (1u << 1) /* switch off all USB analog parts   */
#define CZM_RCC_USB_BIT   (1u << 23) /* USBRST / USBEN                   */

/* Measured on the board: driving PA12 (D+) low as a GPIO does nothing. Once
 * the USB IP owns the pad, the transceiver cell keeps driving D+ high, so
 * Windows reported no removal at all while the firmware slept 500ms and
 * rebooted (hid.enumerate() paths unchanged for 10s, uptime 64512 -> 256).
 * What does release the internal 1.5k D+ pull-up is the peripheral itself:
 * CNTR.PDWN "completely switches off all USB-related analog parts" and
 * CNTR.FRES holds the core in reset, which is exactly what ChibiOS's
 * usbStop() writes (hal_usb_lld.c: STM32_USB->CNTR = CNTR_PDWN | CNTR_FRES).
 * Then the block is held in reset and its 48MHz clock is taken away so
 * nothing can re-arm the pull-up while the hub debounces the removal. */
static void czm_usb_detach(void) {
    CZM_USB_CNTR = CZM_CNTR_PDWN | CZM_CNTR_FRES;
    CZM_RCC_APB1RSTR |= CZM_RCC_USB_BIT;
    CZM_RCC_APB1ENR &= ~CZM_RCC_USB_BIT;
    wait_ms(CZM_USB_DETACH_MS);
}

void bootloader_jump(void) {
    MAGIC_REG = MAGIC_BOOT;
    czm_usb_detach();
    NVIC_SystemReset();
}

void mcu_reset(void) {
    MAGIC_REG = MAGIC_APP;
    czm_usb_detach();
    NVIC_SystemReset();
}

/* no two-stage reset needed */
void enter_bootloader_mode_if_requested(void) {}
