"""Execute the trusted WarpABI EHF at C main. Only puts is intercepted."""
from pathlib import Path
import struct
import sys

from ehf import load
from unicorn import Uc, UC_ARCH_PPC, UC_MODE_PPC32, UC_MODE_BIG_ENDIAN, UC_HOOK_CODE
from unicorn import ppc_const as ppc


def run(exe, corrupt=False):
    cpu = Uc(UC_ARCH_PPC, UC_MODE_PPC32 | UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(ppc.UC_CPU_PPC32_604E_V2_4)
    cpu.mem_map(0x10000, 0x2000000)
    symbols, bases, images = load(exe)
    for base, image in zip(bases, images):
        if image:
            cpu.mem_write(base, image)
    stack, end, toc = 0x1f00000, 0x20000, symbols["_LinkerDB"]
    output, visits = [], []

    def boundary(machine, address, size, name):
        read = machine.reg_read
        sp = read(ppc.UC_PPC_REG_1)
        if read(ppc.UC_PPC_REG_2) != toc or sp % 8:
            raise RuntimeError(f"Bad r2 or stack alignment at {name}")
        lr = read(ppc.UC_PPC_REG_LR)
        if name == "_puts":
            text = bytes(machine.mem_read(read(ppc.UC_PPC_REG_3), 128))
            output.append(text.split(b"\0", 1)[0].decode("ascii"))
            machine.reg_write(ppc.UC_PPC_REG_3, 0)
            machine.reg_write(ppc.UC_PPC_REG_PC, lr)
            return
        visits.append(name)
        if name.endswith("_callback"):
            # Require a linking indirect branch (bctrl or blrl).
            insn = struct.unpack(">I", machine.mem_read(lr - 4, 4))[0]
            if insn not in (0x4e800421, 0x4e800021):
                raise RuntimeError(f"Expected indirect call to {name}, saw {insn:08x}")
        if name == "_modern_read":
            high = read(ppc.UC_PPC_REG_10)
            low = bytes(machine.mem_read(sp + 56, 4))
            if struct.pack(">I", high) + low != struct.pack(">d", -9.3):
                raise RuntimeError("Bad split double on entry")
            if corrupt:
                machine.mem_write(sp + 56, bytes(4))

    expected = ["_storm_callback", "_modern_callback", "_storm_read", "_modern_read"]
    for name in [*expected, "_puts"]:
        addr = symbols[name]
        cpu.hook_add(UC_HOOK_CODE, boundary, name, begin=addr, end=addr)

    cpu.reg_write(ppc.UC_PPC_REG_1, stack)
    cpu.reg_write(ppc.UC_PPC_REG_2, toc)
    cpu.reg_write(ppc.UC_PPC_REG_MSR, 0x2000)  # enable FPU
    cpu.reg_write(ppc.UC_PPC_REG_LR, end)
    cpu.emu_start(symbols["_main"], end, count=100000)
    if cpu.reg_read(ppc.UC_PPC_REG_PC) != end:
        raise RuntimeError("PPC instruction limit reached")
    if cpu.reg_read(ppc.UC_PPC_REG_1) != stack or cpu.reg_read(ppc.UC_PPC_REG_2) != toc:
        raise RuntimeError("main did not restore r1/r2")
    rc = cpu.reg_read(ppc.UC_PPC_REG_3)
    if visits != expected:
        raise RuntimeError(f"Wrong call order {visits}, RC {rc}, output {output}")
    if corrupt:
        if rc != 20 or output[-1:] != ["FAIL Storm -> GCC 16 varargs"]:
            raise RuntimeError(f"Bad double escaped detection: RC {rc}, output {output}")
        print("PASS negative control (lost stack half detected, RC 20)")
    else:
        if (rc or len(output) != 5 or output[-1] != "PASS WarpOS mixed ABI"
                or any(not line.startswith("PASS ") for line in output)):
            raise RuntimeError(f"Mixed test failed: RC {rc}, output {output}")
        print(*output, sep="\n")


if __name__ == "__main__":
    image = Path(sys.argv[1])
    run(image)
    run(image, corrupt=True)
