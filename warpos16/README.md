# GCC 16.2.0 for WarpOS on classic Amiga PowerPC

This Linux cross compiler builds C objects for `powerpc-unknown-warpos`.
The first milestone is **WarpABI**, a single Amiga executable combining
GCC 16.2.0 and StormGCC 2.95.2 code. Both compilers call functions built
by the other. The [ALynx 2 integration check](alynx/README.md) goes further
and compiles all 171 C files in the Test 1 HTTP profile with GCC 16.

**Status on 1 January 2027** — The mixed probe and the browser passed
on an A4000 with CyberStormPPC. All 23 recorded browser outputs and
return codes matched the emulator. [Test results and limits](results/2027-01-01-a4000/).
The compiler runs on Linux. Only the linked programs run on the Amiga.

## Build the compiler

Run from the root of this repository, with fresh output directories
on a case-sensitive filesystem. Use absolute paths without spaces.
Tested on x86-64 Debian 13 with GCC/G++ 14.2, GNU Make, binutils for
powerpc-linux-gnu 2.44, GMP, MPFR, MPC, Bison, Flex, GNU patch, tar,
xz, curl, Git, Bash, Python 3 and standard Unix build tools.

```sh
# Debian package names
sudo apt install build-essential binutils-powerpc-linux-gnu libgmp-dev \
    libmpfr-dev libmpc-dev bison flex patch xz-utils curl git python3-venv

JOBS=4 bash warpos16/build.sh
export WARP_CC="$PWD/build-warpos16/install/bin/powerpc-unknown-warpos-gcc"
"$WARP_CC" -dumpmachine
"$WARP_CC" -dumpfullversion
"$WARP_CC" -std=gnu11 -ffreestanding -O2 -c warpos16/tests/modern.c -o /tmp/modern.o
powerpc-linux-gnu-readelf -r /tmp/modern.o
```

[build.sh](build.sh) downloads the [GNU GCC 16.2.0 release](https://ftp.gnu.org/gnu/gcc/gcc-16.2.0/),
checks the pinned SHA-512, applies [the patch](gcc-16.2.0.patch), installs
[warpos.h](warpos.h) into the extracted source tree and runs
`all-gcc` and `install-gcc`. Set `GCC_TARBALL` to an existing
`gcc-16.2.0.tar.xz` to work offline. The first argument replaces
`build-warpos16`. Later arguments go to configure for host library paths.
The verified build used `CFLAGS='-O0 -g0' CXXFLAGS='-O0 -g0'` to reduce
host build time. Target optimization is selected separately.

The compiler handles preprocessing, assembly output and ELF32 big-endian
objects with GNU as. Use `-S` or `-c`. Keep the configured assembler and
linker at their original paths. Final linking uses vlink with the WarpOS
SDK. The driver rejects an implicit GNU ld link and several incompatible
ABI flags. See [test.sh](test.sh) for explicit link commands.

## Link-time optimization

The compiler build now enables LTO and linker plugins. Rebuild in a fresh
directory if the compiler was configured with `--disable-lto`. LTO is
opt-in for each program. Compile the participating C files with
`-flto -fno-fat-lto-objects` and the chosen optimization level.
Use the same compiler and optimization level for the intermediate link.

```sh
# Example for two C objects compiled with -O2 and the flags above
"$WARP_CC" -specs="$PWD/warpos16/rel.specs" -r -nostdlib -O2 -mcpu=604 \
    -flto -fuse-linker-plugin -flinker-output=nolto-rel a.o b.o -o merged.o
```

[rel.specs](rel.specs) permits only a relocatable PPC ELF link.
GNU ld loads the GCC plugin, which generates native code before vlink
combines it with Hunk objects and the WarpOS runtime. Pass `merged.o` to
vlink in place of the input objects. For large programs the r2 data range
and SDK calls require extra care. [ALynx](alynx/README.md) shows the
section layout and when to apply the varargs symbol redirects.

## Reproduce the mixed test

The additional dependencies are a fresh [StormGCC reference build](../cross/README.md),
vasm, vlink, Unicorn 2.1.4 and the [vbcc WarpOS target archive](https://aminet.net/dev/c/vbcc_target_ppc-warpos.lha).
Check the archive against SHA-256
`3c51b7b85fffcd81726dfeb3aa928a3f87aea4e09346143c32acac8879664183`
and point `WOS` at its extracted target directory containing `lib/warpup.o`.
The probe needs no NDK.

```sh
bash cross/build.sh
bash warpos16/build-tools.sh
export PATH="$PWD/build-warp-tools/vasm:$PWD/build-warp-tools/vlink:$PATH"
export WOS="/absolute/path/to/vbcc_target_ppc-warpos/targets/ppc-warpos"
python3 -m venv build-warp-tools/venv
. build-warp-tools/venv/bin/activate
python3 -m pip install unicorn==2.1.4
bash warpos16/test.sh
```

[build-tools.sh](build-tools.sh) checks out pinned AmigaPorts revisions.
`VASM_REPO` and `VLINK_REPO` may point to local Git mirrors. In the
fresh vlink 0.18 checkout the script initializes the binding of EHF
external definitions to global. The m68k flag decoder normally sets this
variable and PPC skips it. With an unmodified build the ALynx link lost
library symbols for some input orders. The change is confined to the
tool build directory. No external SDK, compiler or linker binaries are
committed here. Consult each project's distribution terms.

If both compilers already exist, set `STORM_CC1` and `WARP_CC` to their
absolute paths. Use the fixed 2.95.2 build on this branch. Older Linux
builds could emit zero for the function literal 6.25. A fresh output
path may be passed as the first argument to test.sh.

## What WarpABI checks

| Call site and destination | What must survive the boundary |
| --- | --- |
| GCC 16 → Storm callback | Raw code address, arguments in r3…r10 and 101 at 56(r1). The callback returns 130. |
| Storm → GCC 16 callback | A returned function pointer, a packet pointer, 3.125 in f1 and the factor 7 in r6. The result is 34.875 in f1. |
| GCC 16 → Storm variadic | The callee reads -19.625 and an integer marker with its own va_arg. |
| Storm → GCC 16 variadic | A hidden struct result pointer, 6.25, then -9.3 split across r10 and 56(r1), followed by an integer marker. The returned struct contains 604. |
| Shared layout and data | Ten-byte pointer/short/pointer packet, second pointer at offset 6, double member at offset 8 and exactly one hit per callback. |

StormGCC compiles [storm.c](tests/storm.c) at `-O1`. GCC 16 compiles
[modern.c](tests/modern.c) at `-O0`, `-O1`, `-O2`, `-O3` and `-Os`.
The additional `O2-lto` check sends the modern object through the LTO
plugin. The StormGCC object stays outside LTO in every case.
vasm produces the Storm object and GNU as produces the modern object.
vlink combines them with the 68k launcher, PPC startup and vbcc runtime.
No assembly adapter sits between the two compilers in the probe.

Each variant runs twice at C main in [run.py](tests/run.py).
The first run intercepts puts and checks the actual indirect branches,
r2, stack alignment, callback counts and result. The negative control
clears the low word of -9.3 on the stack. It must trigger the matching
failure message and RC 20. A third run in [boot.py](tests/boot.py)
executes the 68k shell entry, the RunPPC handoff, the PPC startup, main,
linked stdio and return to the shell. Library vectors, memory pools and
low-level I/O are simulated. The CPU models run sequentially.

## Test on a real Amiga

Copy `build-warpabi/O2/WarpABI` to a separate directory and run
`WarpABI` there from the AmigaShell. If necessary use
`Protect WarpABI +e`. Expect five PASS lines ending with
`PASS WarpOS mixed ABI` and RC 0. RC 20 identifies the first failed
case in the preceding line. The injected failure only runs on Linux.
Record the CPU, WarpOS version and output. A complete run should return
to the shell cleanly on repeated launches.

## Port boundaries

The target reuses PowerOpen argument and return rules in the rs6000
backend. It removes AIX descriptor indirection and dot-prefixed entry
points, uses a shared r2, prefixes external C symbols with an underscore
and emits `R_PPC_SDAREL16` offsets into `.tocd`. vlink places
`_LinkerDB` at offset 0x7ffe. The target uses eight-byte stack alignment
and clamps SImode field alignment to two bytes as StormGCC does.
Register saves stay inline even when optimizing for size.

The tested subset is 32-bit, big-endian, hard-float C for a 604 with
one shared data base. The signed 16-bit offsets limit the small-data
area. Check the link map on larger programs. Calls to variadic vbcc
library functions require separate treatment, illustrated by ALynx.
There is no packaged sysroot, target libgcc, C++ runtime, TLS support
contract, PIC support or native Amiga compiler. Operations requiring
compiler helper functions may be unresolved. Additional work includes
helper coverage, wider structure and varargs tests, a linker driver and
hardware checks for alignment, caches and callbacks from the OS.
