#!/usr/bin/env bash
# Build the auxiliary tools in fresh checkouts. Keep installed tools intact.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
out=${1:-"$here/../build-warp-tools"}
mkdir -- "$out"
cd "$out"
git clone --no-checkout "${VASM_REPO:-https://github.com/AmigaPorts/vasm.git}" vasm
git -C vasm checkout --detach de93f7dd067001532cff663730133601edb274cb
git clone --no-checkout "${VLINK_REPO:-https://github.com/AmigaPorts/vlink.git}" vlink
git -C vlink checkout --detach ce46ccfda0e30eda5b12b9a5d0259d8eaefdefe9
# EHF skips the m68k-only flag decoder. Set a default for global EXT_DEF
# symbols before that branch so the flag survives mixed ELF and EHF input.
echo 'b3322d41364c27ec074e68a13c5e039438e393a5faa14357c5cf3c7243042bd6  vlink/t_amigahunk.c' | sha256sum -c -
sed -i 's/^          uint8_t bind;$/          uint8_t bind = SYMB_GLOBAL;/' vlink/t_amigahunk.c
grep -q '^          uint8_t bind = SYMB_GLOBAL;$' vlink/t_amigahunk.c
make -C vasm CPU=ppc SYNTAX=std >vasm.log 2>&1
make -C vlink >vlink.log 2>&1
test -x vasm/vasmppc_std
test -x vlink/vlink
echo "export PATH=\"$PWD/vasm:$PWD/vlink:\$PATH\""
