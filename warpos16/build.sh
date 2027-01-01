#!/usr/bin/env bash
# Build the C cross compiler and its private headers. No target libc needed.
set -euo pipefail
export LC_ALL=C
here=$(cd "$(dirname "$0")" && pwd)
out=${1:-"$here/../build-warpos16"}
if (( $# )); then shift; fi
version=16.2.0
target=powerpc-unknown-warpos
tarball=gcc-$version.tar.xz
digest=c51c30ca7422d0cbecf504b2e0f33c3aca31e0f90a76b65217f465163fa6fa17b3f5de39e145c47e5bab90ac0ce7fff3b03c8d553ae36e01faaea5a50f8648d1
for tool in gcc g++ make sha512sum tar xz patch powerpc-linux-gnu-as powerpc-linux-gnu-ld; do
    command -v "$tool" >/dev/null || { echo "Missing $tool" >&2; exit 1; }
done
mkdir -- "$out"
out=$(cd "$out" && pwd)
case "$out" in *[[:space:]]*) echo 'Use a build path without spaces' >&2; exit 1;; esac
if [[ -n ${GCC_TARBALL:-} ]]; then
    archive=$(realpath "$GCC_TARBALL")
else
    archive=$out/$tarball
    curl -fL --retry 3 "https://ftp.gnu.org/gnu/gcc/gcc-$version/$tarball" -o "$archive"
fi
printf '%s  %s\n' "$digest" "$archive" | sha512sum -c -
tar -xJf "$archive" -C "$out"
src=$out/gcc-$version
patch --batch --fuzz=0 -p1 -d "$src" < "$here/gcc-$version.patch"
cp "$here/warpos.h" "$src/gcc/config/rs6000/"
mkdir "$out/build"
cd "$out/build"
trap 'echo "Failed in $PWD. Check configure.log, make.log and install.log." >&2' ERR
"$src/configure" "$@" --target="$target" --prefix="$out/install" \
    --enable-languages=c --disable-bootstrap --enable-lto --enable-plugin --without-zstd --without-headers \
    --disable-libssp --disable-multilib --disable-analyzer --disable-nls \
    --disable-werror --enable-checking=release --disable-libquadmath \
    --disable-libgomp --with-cpu=604 --with-gnu-as --with-gnu-ld \
    --with-as="$(command -v powerpc-linux-gnu-as)" \
    --with-ld="$(command -v powerpc-linux-gnu-ld)" >configure.log 2>&1
echo "Building $target in $PWD"
make -j"${JOBS:-4}" all-gcc >make.log 2>&1
make install-gcc >install.log 2>&1
cc=$out/install/bin/$target-gcc
test "$("$cc" -dumpmachine)" = "$target"
test "$("$cc" -dumpfullversion)" = "$version"
"$cc" -std=gnu11 -ffreestanding -O1 -c "$here/tests/modern.c" -o probe.o
echo "$cc"
