# CZMAO DS22 R6

A 22-key hotswap numpad with per-key WS2812 RGB. This directory contains the
R6 STM32/UF2 and AT32/UF2 firmware sources.

* Keyboard Maintainer: [micahyy](https://github.com/micahyy)
* Hardware Supported: CZMAO DS22 R6 PCB
* Hardware Availability: [CZMAO on Taobao](https://caizimao.taobao.com)

## Variants

| Directory | MCU | Bootloader |
|-----------|-----|------------|
| `ds22_r6_uf2` | STM32F103 / APM32F103 compatible | CherryUF2, 16KB |
| `ds22_r6_at32` | AT32F403A | CherryUF2 AT32 port, 16KB |

Both variants use a 16KB UF2 bootloader at `0x08000000` and place the
application at `0x08004000`. After the bootloader is installed, firmware can
be updated over USB by copying a `.uf2` file to the exposed USB drive.

## Building

STM32/UF2 variant:

    qmk compile -kb czmao/ds22_r6_uf2 -km default
    qmk compile -kb czmao/ds22_r6_uf2 -km via

AT32 variant:

    qmk compile -kb czmao/ds22_r6_at32 -km default
    qmk compile -kb czmao/ds22_r6_at32 -km via

The AT32 build produces a `.bin`; convert it to UF2 with the script in
`ds22_r6_at32/scripts/bin2uf2.py` as described in that variant's README.

## VIA

The `via` keymaps enable VIA. The STM32/UF2 VIA definition is
`ds22_r6_uf2/via/czmao_ds22_r6_uf2_via.json`.

## Hardware Specs

| Spec | Details |
|------|---------|
| Matrix | Direct (5 rows, non-rectangular, 22 keys) |
| Switches | Hotswap, 3-pin & 5-pin MX compatible |
| RGB | WS2812 per-key, QMK RGB Matrix |
| Connector | USB-C |
| PCB Color | White |
