# StormGCC

Historical sources from the GNU_Sources drawer on the December 2000 StormC 4 Professional CD, uploaded to Aminet by Dirk Stoecker.

- `gcc/` is the unmodified `gcc/src/` tree from StormGCC, based on GCC 2.95.2.
- `binutils/` is the unmodified `binutils/src/` tree, based on GNU Binutils 2.9.1.

## Experimental Linux cross-build

Build the PowerOpen C backend for WarpOS with `bash cross/build.sh`.
See [Cross-compiling for WarpOS](cross/README.md) for the host changes,
smoke test, ALynx 2 integration and known limits. The script works on
a copy of the archived sources.

## Original Aminet archives

Aminet hosts the original archives, including the historical build directories and accompanying files. The SHA-256 values below are for the unmodified downloads.

| File | Download | SHA-256 |
| --- | --- | --- |
| `stormgcc_gcc.lha` | [GCC](https://se.aminet.net/dev/src/stormgcc_gcc.lha) | `3cc14bf2dcbeb6d18db27b86d6145defb98eb679dc509d7b6f4af62c707221cf` |
| `stormgcc_binut.lha` | [Binutils](https://se.aminet.net/dev/src/stormgcc_binut.lha) | `5f36851bd8e519595418ba9d5fb9c85c5e458694e0c077a1302576a1f8fb7ff8` |

See the `COPYING` and `COPYING.LIB` files in each source tree and the notices in individual files.
