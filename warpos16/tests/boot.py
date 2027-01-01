"""Simulate shell launch through warpup.o and the vbcc PPC C runtime.

The vector layout follows the ALynx 2 Test 1 startup harness. This runs the
two CPUs sequentially with explicit copies at RunPPC, without WarpOS itself.
"""
from pathlib import Path
import struct
import sys

from unicorn import (Uc, UC_ARCH_M68K, UC_ARCH_PPC, UC_MODE_PPC32,
                     UC_MODE_BIG_ENDIAN, UC_HOOK_CODE)
from unicorn import m68k_const as m68k, ppc_const as ppc

from ehf import load


def word(value):
    return struct.pack(">I", value)


def read(cpu, address):
    return struct.unpack(">I", cpu.mem_read(address, 4))[0]


def boot(exe):
    symbols, bases, images = load(exe)
    host = Uc(UC_ARCH_M68K, UC_MODE_BIG_ENDIAN)
    host.ctl_set_cpu_model(4)  # 68060 index in Unicorn 2.1.4
    cpu = Uc(UC_ARCH_PPC, UC_MODE_PPC32 | UC_MODE_BIG_ENDIAN)
    cpu.ctl_set_cpu_model(ppc.UC_CPU_PPC32_604E_V2_4)
    for machine in (host, cpu):
        machine.mem_map(0, 0x800000)
        for base, image in zip(bases, images):
            if image:
                machine.mem_write(base, image)

    end, power, exec_base, dos = 0x20000, 0x38000, 0x50000, 0x54000
    process, cli, command, args = 0x60000, 0x65000, 0x68000, 0x71000
    task, sp, heap = 0x75000, 0x7f0000, 0x400000
    output = bytearray()

    def alloc():
        nonlocal heap
        block = heap
        heap += (cpu.reg_read(ppc.UC_PPC_REG_5) + 15) & ~15
        if heap > 0x600000:
            raise RuntimeError("Test pool exhausted")
        return block

    def write():
        size = cpu.reg_read(ppc.UC_PPC_REG_5)
        output.extend(cpu.mem_read(cpu.reg_read(ppc.UC_PPC_REG_4), size))
        return size

    def service(machine, address, size, handler):
        result = handler()
        machine.reg_write(ppc.UC_PPC_REG_3, result)
        machine.reg_write(ppc.UC_PPC_REG_PC, machine.reg_read(ppc.UC_PPC_REG_LR))

    # PowerPC stack, task and pool vectors. Run the linked puts and malloc.
    cpu.mem_write(task + 0x3a, word(sp - read(cpu, symbols["___stack"])))
    services = {symbols["___write"]: write, symbols["__chkabort"]: lambda: 0,
                symbols["___WarpIsInteractive"]: lambda: 0}
    vectors = {0x22c: lambda: 0, 0x15a: lambda: task, 0x32e: lambda: 0x76000,
               0x334: lambda: 0, 0x33a: alloc, 0x340: lambda: 0}
    for i, (offset, handler) in enumerate(vectors.items()):
        address = 0x32000 + 4*i
        cpu.mem_write(power - offset, word(address))
        services[address] = handler
    for address, handler in services.items():
        cpu.hook_add(UC_HOOK_CODE, service, handler, begin=address, end=address)

    def transfer():
        block = host.reg_read(m68k.UC_M68K_REG_A0)
        entry, argc, argv, toc = (read(host, block + i) for i in (0, 20, 24, 68))
        if (entry, argc, toc) != (symbols["__ppc_startup"], 1, symbols["_LinkerDB"]):
            raise RuntimeError("Unexpected RunPPC handoff")
        cpu.mem_write(args, bytes(host.mem_read(args, 4096)))
        for key in ("_PowerPCBase", "_SysBase", "_DOSBase", "__stdin", "__stdout", "__stderr"):
            address = symbols[key]
            cpu.mem_write(address, word(read(host, address)))
        for reg, value in ((ppc.UC_PPC_REG_1, sp), (ppc.UC_PPC_REG_2, toc),
                           (ppc.UC_PPC_REG_3, argc), (ppc.UC_PPC_REG_4, argv),
                           (ppc.UC_PPC_REG_MSR, 0x2000), (ppc.UC_PPC_REG_LR, end)):
            cpu.reg_write(reg, value)
        cpu.emu_start(entry, end, count=200000)
        if cpu.reg_read(ppc.UC_PPC_REG_PC) != end:
            raise RuntimeError("PPC runtime did not return")
        host.mem_write(block + 20, word(cpu.reg_read(ppc.UC_PPC_REG_3)))
        return 0

    def open_library():
        name = bytes(host.mem_read(host.reg_read(m68k.UC_M68K_REG_A1), 32)).split(b"\0")[0]
        return {b"dos.library": dos, b"powerpc.library": power}[name]

    def vector(machine, address, size, handler):
        machine.reg_write(m68k.UC_M68K_REG_D0, handler())

    # Minimal CLI with one program name and no arguments.
    host.mem_write(4, word(exec_base))
    host.mem_write(process + 172, word(cli >> 2))
    host.mem_write(cli + 16, word(command >> 2))
    host.mem_write(command, b"\x07WarpABI")
    host.mem_write(0x70000, b"\n\0")
    host.reg_write(m68k.UC_M68K_REG_A0, 0x70000)
    host.reg_write(m68k.UC_M68K_REG_D0, 1)
    host.reg_write(m68k.UC_M68K_REG_A7, sp)
    host.mem_write(sp, word(end))
    libraries = {exec_base-294: lambda: process, exec_base-552: open_library,
                 exec_base-414: lambda: 0, dos-54: lambda: 1, dos-60: lambda: 2,
                 power-54: lambda: args, power-30: transfer, power-60: lambda: 0}
    for address, handler in libraries.items():
        host.mem_write(address, b"\x4e\x75")  # RTS
        host.hook_add(UC_HOOK_CODE, vector, handler, begin=address, end=address)
    host.emu_start(bases[0], end, count=100000)
    if (host.reg_read(m68k.UC_M68K_REG_PC) != end or host.reg_read(m68k.UC_M68K_REG_D0)
            or output.count(b"PASS ") != 5 or b"FAIL" in output
            or not output.rstrip().endswith(b"PASS WarpOS mixed ABI")):
        raise RuntimeError(f"Shell launch failed: {output!r}")
    print("PASS 68k startup -> RunPPC -> PPC runtime -> shell (RC 0)")


if __name__ == "__main__":
    boot(Path(sys.argv[1]))
