// Copyright 2024 QMK
// SPDX-License-Identifier: GPL-2.0-or-later

#include QMK_KEYBOARD_H
#include "gpio.h"
#include "wait.h"
#include "eeconfig.h"
#include "raw_hid.h"

/* VIA "功能" tab custom commands (value ids must match the JSON menus).
 * data = [ command_id, channel_id, value_id, value_data ] */
enum via_czm_value {
    id_czm_reset_kb      = 1, /* 恢复出厂设置 (action) */
    id_czm_bootloader_kb = 2, /* 进入 Bootloader (action) */
    id_czm_nkro_kb       = 3, /* 全键无冲 NKRO on/off (0=6KRO, 1=NKRO) */
};

/* via.c only calls raw_hid_send() after the whole command dispatch returns
 * (quantum/via.c:504). Resetting the MCU inside the handler kills the ack,
 * so the VIA client times out with a yellow "!". Set a pending flag instead
 * and perform the reset later from matrix_scan_user(). The delay must be
 * NON-BLOCKING: the client fires follow-up reads right after the ack, and a
 * wait_ms() here stalls the main loop so those reads never get answered and
 * time out anyway. Keep answering commands for a full second, then reset in
 * an idle window: the client sees a clean disconnect and prompts reconnect. */
enum czm_pending_action {
    CZM_ACTION_NONE = 0,
    CZM_ACTION_FACTORY_RESET,
    CZM_ACTION_BOOTLOADER,
};
static volatile uint8_t czm_pending_action = CZM_ACTION_NONE;
static uint32_t czm_pending_timer = 0;
#define CZM_RESET_DELAY_MS 400

void via_custom_value_command_kb(uint8_t *data, uint8_t length) {
    uint8_t *command_id = &data[0];
    uint8_t *channel_id = &data[1];
    uint8_t *value_id   = &data[2];
    uint8_t *value_data = &data[3];

    if (*channel_id != id_custom_channel) {
        *command_id = id_unhandled;
        return;
    }

    switch (*command_id) {
        case id_custom_get_value:
            switch (*value_id) {
                case id_czm_reset_kb:
                case id_czm_bootloader_kb:
                    /* Action-only buttons are read on menu load; answer 0. */
                    *value_data = 0;
                    break;
                case id_czm_nkro_kb:
                    *value_data = keymap_config.nkro ? 1 : 0;
                    break;
                default:
                    *command_id = id_unhandled;
                    break;
            }
            break;
        case id_custom_set_value:
            switch (*value_id) {
                case id_czm_reset_kb:
                    /* Factory reset = system QK_CLEAR_EEPROM behaviour: disable
                     * eeconfig and soft-reset. Reboots into the firmware and
                     * reloads defaults. Deferred so the ack is sent first. */
                    czm_pending_timer = timer_read32();
                    czm_pending_action = CZM_ACTION_FACTORY_RESET;
                    break;
                case id_czm_bootloader_kb:
                    /* Enter bootloader = system QK_BOOT behaviour.
                     * bootloader.c's bootloader_jump() override writes the
                     * uf2boot MAGIC_BOOT, so this lands in the UF2 drive.
                     * Deferred so the ack is sent first. */
                    czm_pending_timer = timer_read32();
                    czm_pending_action = CZM_ACTION_BOOTLOADER;
                    break;
                case id_czm_nkro_kb:
                    clear_keyboard();
                    keymap_config.nkro = (*value_data != 0);
                    eeconfig_update_keymap(&keymap_config);
                    clear_keyboard();
                    break;
                default:
                    *command_id = id_unhandled;
                    break;
            }
            break;
        case id_custom_save:
            break;
        default:
            *command_id = id_unhandled;
            break;
    }
}

/* QMK's standard handler only supports setting device indication. Newer
 * VIA clients may read it while connecting, so answer the get direction with
 * zero. Keycodes version (0x06) must fall through to via.c: VIA protocol 13
 * clients require its four-byte BCD response before they can finish loading. */
#define VIA_ID_DEVICE_INDICATION 0x05

bool via_command_kb(uint8_t *data, uint8_t length) {
    if (data[0] == id_get_keyboard_value) {
        if (data[1] == VIA_ID_DEVICE_INDICATION) {
            memset(data, 0, length);
            data[0] = id_get_keyboard_value;
            data[1] = VIA_ID_DEVICE_INDICATION;
            raw_hid_send(data, length);
            return true;
        }
    }
    return false;
}

void keyboard_pre_init_user(void) {
    gpio_set_pin_output(B13);
    gpio_write_pin_low(B13);
    wait_us(300);
}

void matrix_init_user(void) {
    rgb_matrix_set_color_all(0, 0, 0);
}

void matrix_scan_user(void) {
    if (czm_pending_action == CZM_ACTION_NONE) {
        return;
    }
    if (timer_elapsed32(czm_pending_timer) < CZM_RESET_DELAY_MS) {
        return; /* keep serving VIA queries until the window closes */
    }
    uint8_t action = czm_pending_action;
    czm_pending_action = CZM_ACTION_NONE;
    clear_keyboard();
    if (action == CZM_ACTION_FACTORY_RESET) {
        eeconfig_disable();
        soft_reset_keyboard();
    } else {
        reset_keyboard();
    }
}

const uint16_t PROGMEM keymaps[][MATRIX_ROWS][MATRIX_COLS] = {
    [0] = LAYOUT_numpad_5x4(
        LT(1, KC_NUM), KC_PSLS, KC_PAST, KC_PMNS,
        KC_P7,         KC_P8,   KC_P9,   KC_PPLS,
        KC_P4,         KC_P5,   KC_P6,
        KC_P1,         KC_P2,   KC_P3,   KC_PENT,
        KC_P0,                  KC_PDOT
    ),
    [1] = LAYOUT_numpad_5x4(
        KC_TRNS,  KC_TRNS,  MO(2),    RM_VALU,
        RM_TOGG,   RM_SATU,  KC_TRNS,  RM_VALD,
        RM_HUED,   KC_TRNS,  RM_HUEU,
        KC_TRNS,   RM_SATD,  KC_TRNS,  KC_TRNS,
        RM_NEXT,             KC_TRNS
    ),
    [2] = LAYOUT_numpad_5x4(
        QK_BOOT,  KC_TRNS,  KC_TRNS,  NK_TOGG,
        KC_TRNS,   KC_TRNS,  KC_TRNS,  KC_TRNS,
        KC_TRNS,   EE_CLR,  KC_TRNS,
        KC_TRNS,   KC_TRNS,  KC_TRNS,  KC_TRNS,
        KC_TRNS,             KC_TRNS
    )
};

bool rgb_matrix_indicators_advanced_user(uint8_t led_min, uint8_t led_max) {
    if (host_keyboard_led_state().num_lock) {
        RGB_MATRIX_INDICATOR_SET_COLOR(0, 255, 255, 255);
    }
    uint8_t layer = get_highest_layer(layer_state | default_layer_state);
    for (uint8_t i = led_min; i < led_max; i++) {
        switch (layer) {
            case 7: rgb_matrix_set_color(i, RGB_PURPLE); break;
            case 6: rgb_matrix_set_color(i, RGB_WHITE); break;
            case 5: rgb_matrix_set_color(i, RGB_YELLOW); break;
            case 4: rgb_matrix_set_color(i, RGB_PINK); break;
            case 3: rgb_matrix_set_color(i, RGB_BLUE); break;
            case 2: rgb_matrix_set_color(i, RGB_GREEN); break;
            case 1: rgb_matrix_set_color(i, RGB_RED); break;
            default: break;
        }
    }
    return false;
}
