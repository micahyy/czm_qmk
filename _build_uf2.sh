#!/bin/bash
set -euo pipefail

export MSYSTEM=MINGW64
export SHELL=/bin/bash
export PATH=/d/QMK_MSYS/usr/bin:/d/QMK_MSYS/mingw64/bin:$PATH

QMK_ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
OUTPUT_DIR='/e/sync/github/all firmwares'
TARGET='czmao_ds22_ds22_r6_uf2_via'

cd "$QMK_ROOT"
make czmao/ds22/ds22_r6_uf2:via -j2
cp "$QMK_ROOT/$TARGET.uf2" "$OUTPUT_DIR/czmao_ds22_r6_uf2_via.uf2"
sha256sum "$QMK_ROOT/$TARGET.uf2" "$OUTPUT_DIR/czmao_ds22_r6_uf2_via.uf2"
