#!/usr/bin/env bash
# Independently rebuild the 171 Test 1 HTTP units in a fresh directory.
set -euo pipefail
export LC_ALL=C TZ=UTC SOURCE_DATE_EPOCH=1798708759
unset PYTHONOPTIMIZE NO_TCP
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/../.." && pwd)
port=$(realpath "${1:?Pass the ALynx 2 Test 1 checkout}/ports/lynx-2.9.3/warpos")
ndk=$(realpath "${NDK:?Set NDK to ndk-include}")
wos=$(realpath "${WOS:?Set WOS to the vbcc targets/ppc-warpos directory}")
out=${2:-"$repo/build-alynx16"}
cc=$(realpath "${WARP_CC:-$repo/build-warpos16/install/bin/powerpc-unknown-warpos-gcc}")
export WARP_CC="$cc"
test "$("$cc" -dumpmachine)" = powerpc-unknown-warpos
test "$("$cc" -dumpfullversion)" = 16.2.0
test "$(wc -l < "$port/files")" -eq 171
test -f "$ndk/exec/types.h"
test -f "$wos/lib/warpup.o"
mkdir -- "$out"
cd "$out"
export OUT="$PWD"
mkdir obj include
ln -s "$ndk" ndk
ln -s "$wos" wos
cp -R "$port/port" .
python3 -B "$port/stage.py" >stage.log 2>&1
cp -R base ALynxSC12
python3 -B "$port/patch.py"
python3 -B "$port/http.py"
# The WarpOS SDK supplies the runtime declarations. Use the compiler's
# va_start, va_arg and va_end for the C functions compiled by GCC.
cp "$("$cc" -print-file-name=include)/stdarg.h" include/
cp "$port"/tests/{emu,startup,dump,nettest}.py "$here/load.py" "$here/../tests/ehf.py" .
python3 -B "$port/abi.py" >obj/abi.s
awk '$1 == ".globl" && $2 ~ /^wos_/ {print "_" substr($2,5), $2}' obj/abi.s >bridge.syms
grep -qx '_sprintf wos_sprintf' bridge.syms
vasmppc_std -quiet -m604 -Fhunk -o obj/abi.o obj/abi.s
xargs -P"${JOBS:-4}" -n1 bash "$here/compile.sh" <"$port/files"
objects=(obj/*.o)
test "${#objects[@]}" -eq 172
vlink -bamigaehf -s -Rstd -Bstatic -Cvbcc -mrel -nostdlib -Mlocal.map \
    wos/lib/warpup.o "${objects[@]}" -Lwos/lib -lamiga -lm -lvc wos/lib/x.o \
    -o ALynxPPC >link.log 2>&1 || { head -20 link.log >&2; exit 1; }

# The Test 1 harness uses Python assertions and simulated library vectors.
export PROFILE=http CHECK_DUMP=1
python3 -B emu.py
for input in -version TestDisplay.html TestGuide Test.doc TestForm.html \
             TestMarkdown.md example.html http://example.test/ https://example.test/; do
    python3 -B dump.py "$input" | tail -1
done
NO_TCP=1 python3 -B dump.py http://example.test/ | tail -1
