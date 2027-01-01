#!/usr/bin/env bash
# Build the same mixed executable for the emulator and the Amiga shell.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
repo=$(cd "$here/.." && pwd)
: "${WOS:?Set WOS to the vbcc targets/ppc-warpos directory}"
lib=$(realpath "$WOS/lib")
test -f "$lib/warpup.o"
storm=$(realpath "${STORM_CC1:-$repo/build-cross/build/gcc/cc1}")
cc=$(realpath "${WARP_CC:-$repo/build-warpos16/install/bin/powerpc-unknown-warpos-gcc}")
test "$("$cc" -dumpmachine)" = powerpc-unknown-warpos
test "$("$cc" -dumpfullversion)" = 16.2.0
out=${1:-"$repo/build-warpabi"}
mkdir -- "$out"
cd "$out"
# Catch a driver that silently accepts a different ABI or invokes GNU ld.
for flag in -mcall-sysv -mlittle-endian -msoft-float -mminimal-toc -fpic; do
    if "$cc" "$flag" -c -x c /dev/null -o rejected.o 2>rejected.log; then
        echo "Expected the compiler to reject $flag" >&2
        exit 1
    fi
    grep -q 'unsupported ABI options for the WarpOS prototype' rejected.log
done
if "$cc" -x c /dev/null -o rejected 2>rejected.log; then
    echo "Expected the driver to require a separate vlink step" >&2
    exit 1
fi
grep -q 'link the WarpOS objects with vlink' rejected.log

# Preprocess with the 2.95.2 stdarg definitions for the reference compiler.
gcc -E -P -nostdinc -undef -D__PPC__ -I"$repo/gcc/gcc/ginclude" \
    "$here/tests/storm.c" >storm.i
"$storm" -quiet -version -O1 -mcpu=604 -fno-builtin storm.i -o storm.s 2>storm.log
grep -F 'powerpc-unknown-storm' storm.log
vasmppc_std -quiet -m604 -Fhunk -sdreg=2 -opt-branch -nowarn=62 -o storm.o storm.s

for variant in O0 O1 O2 O3 Os O2-lto; do
    echo "Testing -$variant"
    mkdir "$variant"
    (
        cd "$variant"
        opt=${variant%-lto}
        output=modern.o
        extra=()
        if [[ $variant == O2-lto ]]; then
            output=modern.ir.o
            extra=(-flto -fno-fat-lto-objects -frandom-seed=modern)
        fi
        "$cc" -std=gnu11 -mcpu=604 -mtraceback=no -ffreestanding -fno-ident \
            -Wall -Wextra -Werror -fno-pic -fno-stack-protector \
            -fno-unwind-tables -fno-asynchronous-unwind-tables "-$opt" \
            "${extra[@]}" -save-temps=obj -c "$here/tests/modern.c" -o "$output"
        if [[ $variant == O2-lto ]]; then
            "$cc" -specs="$here/rel.specs" -r -nostdlib -O2 -mcpu=604 \
                -flto -fuse-linker-plugin -flinker-output=nolto-rel \
                "$output" -o modern.o
        fi
        vlink -bamigaehf -s -Rstd -Bstatic -Cvbcc -mrel -nostdlib -MWarpABI.map \
            "$lib/warpup.o" ../storm.o modern.o -L"$lib" -lamiga -lm -lvc \
            "$lib/x.o" -o WarpABI
        python3 -B "$here/tests/run.py" WarpABI
        python3 -B "$here/tests/boot.py" WarpABI
    )
done
echo "Amiga test program: $PWD/O2/WarpABI"
