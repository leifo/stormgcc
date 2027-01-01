# A4000 hardware results · 1 January 2027

Amiga 4000 with CyberStormPPC and WarpOS. These are functional checks.
The logs do not measure speed, peak memory or instruction counts on the
machine. The installed WarpOS version and CPU clock were not captured.

| Hardware run | Observed result |
|---|---|
| [WarpOSProbe](warposprobe-result.txt) | Two synchronous RunPPC calls. Both buffer contents and both integer results matched. |
| [WarpABI](warpabi-out.txt) | All five expected PASS lines, identical to the mixed executable's emulated output. |
| [ALynx 2](ALynx-PPC-Log.txt) | 23 of 23 commands returned RC 0. Every output matched its corresponding emulator run byte for byte. |

## What ran

- **WarpOSProbe** used 68k assembly and a vbcc PPC routine. The 68k
  side reused one aligned 32-byte buffer with two input patterns. The PPC
  transformed each byte with XOR 0x5a and returned the sum. This is a
  separate WarpOS and cache-handling check.
- **WarpABI** used [StormGCC 2.95.2 at -O1](../../tests/storm.c) and
  [GCC 16.2.0 at -O2](../../tests/modern.c) without LTO. Both call
  directions, the extra stack argument, floating-point return, variadic
  doubles, struct return and shared counters passed. The second double
  in one call spans r10 and the caller's stack. The fault injection and
  the mixed LTO variant were exercised only in emulation.
- **ALynx 2 Test 1 HTTP** used [the 171-file source profile](https://github.com/leifo/alynx2/tree/cdfc3ec29d387fd09ec4bb2682e54ce1a05a4e56/ports/lynx-2.9.3/warpos)
  and the [WarpOS compiler port](../../alynx/README.md). The reference
  was the original Test 1 StormGCC binary. Each GCC 16.2 optimization
  level (-O1, -O2, -O3, -Os) ran both with and without LTO. The SDK
  runtime and assembly bridges were outside LTO.

| ALynx steps | Builds | Inputs |
|---|---|---|
| 01–09 | All nine | TestDisplay.html |
| 10–16 | GCC 16.2 -O2 | Version, HTML, AmigaGuide, AutoDoc, form, Markdown, link target |
| 17–23 | GCC 16.2 -Os with LTO | Same seven inputs |

This gives 21 distinct executable/input pairs and two repeat runs.
The tests used local files and shell output. They do not cover the
interactive display, real network traffic or the Bench 0.2 timing runs.

## Rechecking the comparison

The [AmigaShell script](CheckPPCLog.txt) is the original driver. Run
`Execute CheckPPCLog.txt` from the ALynx-Opt directory with the matching
executables, configuration and fixtures. It appends to ALynx-PPC-Log.txt.
Use a fresh directory for a single session. [Program hashes](programs.sha256)
identify the test package binaries. They were calculated on the host.

[emulation.csv](emulation.csv) records the expected return code, output
length and SHA-256 from the Unicorn 2.1.4 runs with simulated system
services. For each step take the bytes immediately after the heading's
line feed up to, but excluding, the single line feed added before the
RC marker. Preserve all other whitespace, including leading and trailing
line feeds. The program output totals 13,775 bytes. Reconstructing the
full log with the script's headings and markers gives the same 15,009
bytes as the A4000 capture.

The ALynx capture uses Latin-1. Keep the original bytes for comparisons.
Run `sha256sum -c SHA256SUMS` here to check the logs, driver and manifests.
