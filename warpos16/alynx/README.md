# ALynx 2 integration check

The input is [ALynx 2 WarpOS Test 1](https://github.com/leifo/alynx2/tree/cdfc3ec29d387fd09ec4bb2682e54ce1a05a4e56/ports/lynx-2.9.3/warpos).
This experiment rebuilds its HTTP profile with the installed GCC 16.2
cross compiler. It uses the original staging, compatibility and test
sources. The ALynx checkout stays clean. All 171 C objects come from the
new compiler. The separate assembly object comes from Test 1's abi.py.
The startup, C runtime, math library and Amiga stubs come from the
vbcc target package.

## Reproduce

Start in the StormGCC checkout after the [mixed test](../README.md).
Keep the same PATH, virtual environment and WOS setting. The NDK headers
used for verification came from [AmigaPorts 16.2-rc29 for Linux](https://github.com/AmigaPorts/m68k-amigaos-gcc/releases/download/v16.2-rc29/m68k-amigaos-gcc-16.2-rc29-x86_64-linux.tar.xz).
The ALynx staging script requires tar with bzip2 and gzip support.

```sh
git clone --branch lynx-2.9.3-warpos-ppc https://github.com/leifo/alynx2.git ../alynx2-test1
git -C ../alynx2-test1 checkout --detach cdfc3ec29d387fd09ec4bb2682e54ce1a05a4e56
export NDK="/absolute/path/to/m68k-amigaos-gcc-16.2/m68k-amigaos/ndk-include"
python3 -m pip install capstone==5.0.7
JOBS=4 bash warpos16/alynx/check.sh ../alynx2-test1
```

[check.sh](check.sh) creates `build-alynx16`. Its second argument can
name a different fresh directory. It uses ALynx's stage.py to download
and verify Lynx 2.9.3 and MD4C 0.6.0. For an offline build set
`DOWNLOADS` to an absolute directory containing `lynx2.9.3.tar.bz2`
and `v0.6.0`. The output contains `ALynxPPC`, `local.map`, `stage.log`,
`link.log`, the generated sources and one log per C unit under `obj/`.

## Optimization and LTO

`WARP_OPT` accepts `-O1` (default), `-O2`, `-O3` and `-Os`.
`WARP_LTO=1` enables LTO for the 171 C files. The default is 0.
The following example uses a fresh output directory. Run it from the
StormGCC root with the prerequisites above.

```sh
WARP_OPT=-Os WARP_LTO=1 JOBS=5 bash warpos16/alynx/check.sh \
    ../alynx2-test1 ../alynx-os-lto
```

In LTO mode the compiler writes slim objects under `ir/`. GNU ld and
the GCC plugin produce a single native `merged.o`. The script checks
the whole-program analysis and local transformation phases in `lto.log`
and rejects leftover LTO sections. [warpos-rel.ld](warpos-rel.ld) keeps
the stack setting and SDK library bases separate from large data sections
so vlink can place them within range of r2. Only after code generation
does objcopy redirect calls to the assembly wrappers. vlink combines
`obj/browser.o`, `obj/abi.o`, startup and the prebuilt SDK libraries.

The [A4000 results](../results/2027-01-01-a4000/) identify the exact
executables used on hardware and compare their output with emulation.

## Decisions specific to this profile

- [compile.sh](compile.sh) uses the Test 1 header compatibility defines
  and GNU89 mode. The compiler's own stdarg.h has priority. The WarpOS
  SDK header assumes contiguous arguments at the address after the last
  named argument. GCC needs its builtins to save the remaining registers.
  Using the old preprocessed HTString input caused a bad string pointer
  in HTSprintf0 during startup.
- A call to a variadic **vbcc** function still needs the SDK parameter
  home area. GNU objcopy redirects the specific symbols exported by the
  existing Test 1 wrappers. These store r3 through r10 and tail-branch
  to the SDK function. Ordinary GCC-to-GCC calls use their native ABI.
- Six files defining library bases or ConsoleDevice use separate data
  sections. vlink can then place those small items within reach of r2
  while leaving large BSS allocations outside that range. The measured
  .tocd size was 0x7204. Jump tables are disabled to avoid vlink combining
  code and read-only sections for relative references.
- The [loader adapter](load.py) shares the probe's EHF reader. It matches
  names and rounded sizes from the vlink map, including load hunks without
  a symbol listing. Test 1's emu.py, startup.py, dump.py and nettest.py
  run unchanged. The emulated OS and socket services are local fakes.

## Original -O1 emulation check

Two builds produced the same 1,558,060-byte executable with SHA-256
`d8dd024f1336ede7a09855a68a13b8784c70b796d2dda9e5c88390cb00bcb2da`.
It has 103 load hunks. The link log was empty. Compiler diagnostics
included six discarded-const warnings involving fwrite, two file-scope
offset checks and one out-of-range case label in wgetstr. No hardware
or interactive GUI result is implied by these checks.

| Simulated shell run | Expected result | Observed |
| --- | --- | --- |
| Version, HTML with charset and script filtering, AmigaGuide, AutoDoc, form, Markdown, link target | Seven expected text fragments and RC 0 | All passed |
| HTTP fixture | One HTTP/1.1 GET with the expected host and user agent, response text and RC 0 | Passed |
| HTTPS with this HTTP-only profile | Diagnostic and RC 20 before network access | Passed |
| Missing bsdsocket.library | Diagnostic and RC 20 before network access | Passed |

The separate function checks also exercised URL handling, formatting via
both C runtimes, the Markdown callback and OpenWindowTags parameters.
The integration is experimental. Real network I/O, Intuition interaction,
hardware timing and other ALynx revisions are outside this result.
