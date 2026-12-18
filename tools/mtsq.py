"""Append the matching movement sound sequence."""
import struct
import sys
from pathlib import Path

from mtar import unpack_hpk

MAGIC = 0x154F6
ENTRY = struct.Struct("<4I")


def append_sequence(base, raw, motion=0xC95A45):
    magic, count, size, reserved = ENTRY.unpack_from(base)
    data = (count + 2) * ENTRY.size
    if magic != MAGIC or count != 199 or len(base) != data + size:
        raise ValueError("unexpected Vita MTSQ layout")
    start = raw.find(struct.pack("<II", MAGIC, 238))
    if start < 0:
        raise ValueError("missing donor sequence table")
    _, total, length, _ = ENTRY.unpack_from(raw, start)
    payload = start + (total + 2) * ENTRY.size
    if payload + length > len(raw):
        raise ValueError("truncated donor sequence table")
    for pos in range(start + 32, payload, ENTRY.size):
        name, offset, n, events = ENTRY.unpack_from(raw, pos)
        if name != motion:
            continue
        if offset + n > length or n != 32 or events != 20:
            raise ValueError("invalid step sequence")
        seq = raw[payload + offset:payload + offset + n]
        if struct.unpack_from("<5I", seq) != (2, 0x41354, 0x1600, 0x41354, 0x1200):
            raise ValueError("unexpected footstep events")
        header = ENTRY.pack(magic, count + 2, size + n, reserved)
        steps = ENTRY.pack(name, size, n, events)
        silent = ENTRY.pack(0, size + n, 0, 0)
        return header + base[16:data] + steps + silent + base[data:] + seq
    raise ValueError("no sequence for SquatMove")


if __name__ == "__main__":
    vita, donor, output = map(Path, sys.argv[1:])
    output.write_bytes(append_sequence(vita.read_bytes(), unpack_hpk(donor.read_bytes())))
