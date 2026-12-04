/* The board ships uf2boot_czm_apm32f103 (mmoskal/uf2-stm32f103), not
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
#include "wait.h"
#include "bootloader.h"

// From mmoskal/uf2-stm32f103's backup.c
extern uint32_t _board_magic_reg[];
#define MAGIC_REG  _board_magic_reg[0]
#define MAGIC_BOOT 0x544F4F42UL
#define MAGIC_APP  0x3F82722AUL

/* How long the device is held detached before the chip resets. The host hub
 * must see a sustained SE0 (USB debounce is 3ms, Windows wants clearly more)
 * before it removes the device node and fires the arrival event again. */
#define CZM_USB_DETACH_MS 500

/* Register map of the STM32F103/APM32F103 USB full-speed core and its RCC
 * gates (RM0008). Written as raw addresses on purpose: the ChibiOS LLD names
 * offset 0x58 of this IP BCDR and keeps its own masks private. */
#define CZM_USB_CNTR     (*(volatile uint32_t *)0x40005C40)
#define CZM_RCC_APB1RSTR (*(volatile uint32_t *)0x4002100C)
#define CZM_RCC_APB1ENR  (*(volatile uint32_t *)0x4002101C)
#define CZM_CNTR_FRES    (1u << 0) /* hold the USB core in reset         */
#define CZM_CNTR_PDWN    (1u << 1) /* switch off all USB analog parts    */
#define CZM_RCC_USB_BIT  (1u << 23) /* USBRST / USBEN                    */

/* Without this a VIA factory reset looks dead in the browser: the chip
 * reboots so fast that the host never sees a removal, so WebHID fires no
 * disconnect/connect and the page keeps its stale state until it is
 * reloaded. Driving PA12 (D+) low as a GPIO was measured to do nothing --
 * the USB IP owns the pad -- so the peripheral has to let go of the bus
 * itself: CNTR.PDWN switches off all USB analog parts (including the
 * internal 1.5k D+ pull-up) and CNTR.FRES holds the core in reset, exactly
 * what ChibiOS's usbStop() writes (hal_usb_lld.c: STM32_USB->CNTR =
 * CNTR_PDWN | CNTR_FRES). Holding the block in reset with its 48MHz clock
 * removed keeps the pull-up down while the hub debounces the removal.
 * Verified on a DS17 R6 (same APM32F103CBT6 / uf2boot chain). */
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
