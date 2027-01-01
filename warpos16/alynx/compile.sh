#!/usr/bin/env bash
# Called in the staged Test 1 tree with one relative source path.
set -euo pipefail
source_file=$1
unit=$(basename "$source_file" .c)
obj=$OUT/obj/$unit.o
exec 2>"$OUT/obj/$unit.log"
extra=()
case "$unit" in HTTCP|HTTP|HTFormat) extra+=(-DWOS_SOCKETS);; esac
# Let vlink group only the library bases and ConsoleDevice with the TOC.
# Moving an entire .bss hunk there would exceed the 16-bit displacement.
case "$unit" in
    _data|compat|native_appicon|native_clipboard|native_network|native_ui)
        extra+=(-fdata-sections -fno-section-anchors);;
esac
"$WARP_CC" -std=gnu89 -O1 -mcpu=604 -ffreestanding -fno-builtin \
    -fno-ident -fno-strict-aliasing -fno-jump-tables -fno-unwind-tables \
    -fno-asynchronous-unwind-tables -nostdinc -include port/wos.h -undef \
    -D__VBCC__ -D__PPC__ -D__NOINLINE__ -D__amigaos__ -DAMIGA -DHAVE_CONFIG_H \
    -DALYNX_LOCAL -DALYNX_293 -DALYNX_DOC_STYLES -DNO_AMIGA_REXX -DNOSIGHUP -DNOUSERS \
    -I"$OUT/include" -Iport -IALynxSC12/{inc,src,src/chrtrans,www,ui,md4c} \
    -Iwos/include -Indk "${extra[@]}" -c "$source_file" -o "$obj"
powerpc-linux-gnu-objcopy --redefine-syms="$OUT/bridge.syms" "$obj"
