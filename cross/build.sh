#!/usr/bin/env bash
# Build the StormC C compiler proper in a fresh directory, without changing gcc/.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
out=${1:-"$here/../build-cross"}
mkdir -- "$out"
cd "$out"
case "$PWD" in *[[:space:]]*) echo 'Use a build path without spaces' >&2; exit 1;; esac
cp -R "$here/../gcc" src
cp "$here/stormsupport-linux.c" src/gcc/config/stormsupport.c
patch --batch --fuzz=0 -d src/gcc -p1 < "$here/linux-real.patch"
find src -type f -exec touch -t 200101010000.00 {} +
# Use the shipped parser, including on checkouts with ambiguous timestamps.
touch src/gcc/c-parse.y
touch src/gcc/c-parse.{c,h} src/gcc/c-gperf.h src/gcc/cexp.c
export CC='gcc -std=gnu89 -fcommon -fno-pie -no-pie -w'
export CFLAGS='-O1 -g -fno-strict-aliasing'
mkdir build
cd build
trap 'echo "Failed in $PWD. Check the build logs." >&2' ERR
../src/configure --host=i686-pc-linux-gnu --target=powerpc-unknown-storm \
    --enable-languages=c --disable-nls --disable-multilib \
    --prefix="$PWD/install" >configure.log 2>&1
make -j"${JOBS:-4}" all-libiberty >ib.log 2>&1
# The historical storm.o rule lacks dependencies on both generated headers.
make -C gcc genrtl.h tree-check.h >gen.log 2>&1
make -j"${JOBS:-4}" -C gcc cc1 >make.log 2>&1
./gcc/cc1 -version -quiet -O1 -mcpu=604 "$here/probe.i" -o probe.s 2>probe.log
grep -F 'powerpc-unknown-storm' probe.log
grep -q '^_storm_probe:' probe.s
grep -q 'blr' probe.s
# High words of 6.25 and 1.0, including the cached RTL constant.
grep -Eq '^[[:space:]]*\.long[[:space:]]+1075380224$' probe.s
grep -Eq '^[[:space:]]*\.long[[:space:]]+1072693248$' probe.s
echo "$PWD/gcc/cc1"
