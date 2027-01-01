"""Read the stripped vlink EHF subset used by the trusted test builds.

Adapted from the ALynx 2 WarpOS test kit. ELF input can introduce sections
without named symbols, odd byte counts, or an exact-size map record.
"""
import re
import struct


def load(exe, mapfile=None):
    data = exe.read_bytes()
    offset = 0

    def take():
        nonlocal offset
        value = struct.unpack_from(">I", data, offset)[0]
        offset += 4
        return value

    if (take(), take()) != (1011, 0):
        raise ValueError("Expected an Amiga HUNK_HEADER")
    count = take()
    if not 3 <= count <= 128 or (take(), take()) != (0, count - 1):
        raise ValueError("Unexpected hunk range")
    sizes = [4 * (take() & 0x3fffffff) for _ in range(count)]
    address = 0x100000
    bases = []
    for size in sizes:
        bases.append(address)
        address += (size + 4095) & ~4095
    if address >= 0x1800000:
        raise ValueError("Test image exceeds the emulator memory budget")
    images = []
    for capacity in sizes:
        kind = take() & 0xffff
        size = 4 * take()
        if kind not in (1001, 1002, 1003, 1257) or size > capacity:
            raise ValueError(f"Unexpected segment {kind}")
        image = bytearray(capacity)
        if kind != 1003:  # BSS
            image[:size] = data[offset:offset+size]
            offset += size
        while (tag := take()) != 1010:  # HUNK_END
            if tag != 1004:
                raise ValueError(f"Unsupported relocation {tag}")
            while (items := take()):
                target = bases[take()]
                for _ in range(items):
                    at = take()
                    addend = struct.unpack_from(">I", image, at)[0]
                    struct.pack_into(">I", image, at, (target + addend) & 0xffffffff)
        images.append(bytes(image))
    if offset != len(data):
        raise ValueError("Trailing EHF data")

    # vlink omits symbol tables for sections with no named symbols.
    # Get the complete hunk order from its section mapping instead.
    mapping = (mapfile or exe.with_suffix(".map")).read_text(encoding="latin-1")
    entries = re.findall(r"^  00000000 (\S+) +\(size ([0-9a-f]+)[,)]", mapping, re.M)
    sections = {name: base for (name, _), base in zip(entries, bases)}
    if (len(entries) != count or len(sections) != count or
            [(int(size, 16) + 3) & ~3 for _, size in entries] != sizes):
        raise ValueError("Map and executable disagree")
    symbols = {}
    base = None
    for line in mapping.splitlines():
        if line.startswith("Symbols of "):
            base = sections[line[len("Symbols of "):-1]]
        elif line == "Linker symbols:":
            base = sections[".tocd"]
        m = re.match(r"  0x([0-9a-f]+) (.*?): global reloc", line)
        if m and base is not None:
            symbols[m[2]] = base + int(m[1], 16)
    if symbols["_LinkerDB"] != sections[".tocd"] + 0x7ffe:
        raise ValueError("Unexpected WarpOS small-data base")
    return symbols, bases, images
