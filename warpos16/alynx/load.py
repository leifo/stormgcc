"""Supply the Test 1 emu.py interface for a mixed ELF/Hunk link map."""
import os
from pathlib import Path
from struct import pack, unpack_from

from ehf import load

local = False
sym, base, segs = load(Path("ALynxPPC"), Path("local.map"))


def u(data, offset=0):
    return unpack_from(">I", data, offset)[0]


def p(value):
    return pack(">I", value & 0xffffffff)


def dis(addr, count):
    from capstone import Cs, CS_ARCH_PPC, CS_MODE_32, CS_MODE_BIG_ENDIAN
    cs = Cs(CS_ARCH_PPC, CS_MODE_32 | CS_MODE_BIG_ENDIAN)
    at = addr - base[1]
    for insn in cs.disasm(segs[1][at:at+4*count], addr):
        print(hex(insn.address), insn.mnemonic, insn.op_str)
