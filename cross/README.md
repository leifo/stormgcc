# StormGCC on Linux for WarpOS

This branch builds the StormC 4 C compiler proper, `cc1`, for
`powerpc-unknown-storm`. It uses the original GCC 2.95.2 PowerOpen
backend at 3197e5b50047b30d5c9cbf00fabb5b448244d919. The first
application is the [ALynx 2 WarpOS port](https://github.com/leifo/alynx2/tree/lynx-2.9.3-warpos-ppc/ports/lynx-2.9.3/warpos).

## Build and check

Tested on x86-64 Debian 13 with GCC 14.2, GNU Make, Bash, patch and standard
Unix build tools. Use a fresh output directory with no spaces. The
script creates it and refuses to reuse it. It needs no Amiga SDK.

```sh
JOBS=4 bash cross/build.sh
export STORM_CC1="$PWD/build-cross/build/gcc/cc1"
"$STORM_CC1" -quiet -O1 -mcpu=604 cross/probe.i -o build-cross/probe.s
```

An optional first argument to build.sh replaces `build-cross`.
The build checks the reported target and compiles a small checksum loop.
The declarations in probe.i require 32-bit integers and pointers and
a ten-byte structure containing a pointer, a short and another pointer.
The script checks the emitted entry label and return instruction, plus
the high words of the double literals 6.25 and 1.0.
Inspect `build-cross/build/{configure,ib,gen,make,probe}.log` for problems.

## What changed on the host

- The script copies gcc/ into the output directory. In that copy it
  replaces gcc/config/stormsupport.c with stormsupport-linux.c. The
  adapter uses Linux paths and provides empty StormShell/ARexx reporting
  hooks. Diagnostics from the compiler remain on stderr.
- On the GCC 16.2 branch, `linux-real.patch` also fixes the host's
  handling of floating-point constants. Each RTL slot can hold a
  64-bit pointer. The two 32-bit words of a floating constant occupy
  separate slots. Copying eight contiguous bytes lost the high word
  of 6.25 in a function returning that value. Access the slots
  individually when reading the constant, comparing constant-pool
  entries and initializing cached values. Keep the historical integer
  widths. The archived sources stay untouched.
- A clean checkout can otherwise trigger Autoconf or Bison when file
  timestamps differ. Normalize timestamps on the copy, then use the
  parser shipped with StormGCC. Generate genrtl.h and tree-check.h before
  compiling storm.o to avoid a parallel Make race.
- The old configure scripts recognize an i686 Linux host. The actual
  executable is a 64-bit Linux binary compiled in GNU89 mode with common
  symbols, non-PIE addresses and strict aliasing disabled. This workaround
  does not establish that all assumptions about host type widths hold.
  Compiler warnings from the old host sources are suppressed during bootstrap.

## Application boundary and evidence

The ALynx build passes preprocessed C to cc1 using `-O1 -mcpu=604
-fno-builtin`. Linux GCC performs preprocessing with explicit target
headers and `-nostdinc`. vasmppc_std assembles the generated assembly and
vlink produces an Amiga executable with the vbcc WarpOS runtime.
The original Binutils sources are retained for further investigation.
This experiment does not build the historical driver, cccp, C++,
libgcc or a complete native StormC installation.

The ALynx port supplies its own bridges for variadic vbcc library calls
and floating-point register helpers. Those bridges belong with the
specific runtime and application. The WarpOS entry uses 68k startup
code followed by PPC browser code. Both ALynx Test 1 builds linked.
The application tests use simulated OS services. Hardware execution,
cache behavior, a wider compiler test suite and mixed-toolchain ABI
coverage remain open. No performance conclusions follow from these tests.

The host fix changes some generated code. For byte comparisons with the
original ALynx Test 1 use [the historical cross-build](https://github.com/leifo/stormgcc/tree/6a3795d209271546cb487ef1d1e87fc2cffb737c/cross).
The [mixed WarpOS probe](../warpos16/) exercises the fixed compiler
against GCC 16.2.
