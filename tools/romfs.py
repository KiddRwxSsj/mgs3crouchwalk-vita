#!/usr/bin/env python3
"""List or extract RomFS files from a decrypted 3DS NCSD image.

Usage:
  romfs.py IMAGE list
  romfs.py IMAGE get ROMFS_PATH OUT
"""
import struct
import sys


def files(f):
    def rd(o, n):
        f.seek(o)
        return f.read(n)

    if rd(0x100, 4) != b"NCSD":
        raise SystemExit("not an NCSD image")
    po, _ = struct.unpack("<II", rd(0x120, 8))
    n = po * 0x200
    if rd(n + 0x100, 4) != b"NCCH":
        raise SystemExit("partition 0 is not NCCH")
    if not rd(n + 0x188, 8)[7] & 4:
        raise SystemExit("image is encrypted; decrypt it first")
    ro, _ = struct.unpack("<II", rd(n + 0x1B0, 8))
    r = n + ro * 0x200
    iv = rd(r, 0x60)
    if iv[:4] != b"IVFC":
        raise SystemExit("missing IVFC header")
    mh = struct.unpack_from("<I", iv, 8)[0]
    bs = 1 << struct.unpack_from("<I", iv, 0x4C)[0]
    l3 = r + ((0x60 + mh + bs - 1) & ~(bs - 1))
    h = struct.unpack("<10I", rd(l3, 40))
    dm, fm, fdo = rd(l3 + h[3], h[4]), rd(l3 + h[7], h[8]), h[9]
    out = []

    def name(b, o, ln):
        return b[o:o + ln].decode("utf-16le")

    def walk(off, path):
        _, _, child, fo, _, nl = struct.unpack_from("<6I", dm, off)
        p = path + "/" + name(dm, off + 24, nl) if off else ""
        while fo != 0xFFFFFFFF:
            _, sib, doff, dsz, _, fnl = struct.unpack_from("<IIQQII", fm, fo)
            out.append((p + "/" + name(fm, fo + 32, fnl), l3 + fdo + doff, dsz))
            fo = sib
        while child != 0xFFFFFFFF:
            walk(child, p)
            child = struct.unpack_from("<I", dm, child + 4)[0]

    walk(0, "")
    return out


def main(argv):
    if len(argv) < 2:
        print(__doc__)
        return 2
    with open(argv[0], "rb") as f:
        entries = files(f)
        if argv[1] == "list":
            for p, _, s in entries:
                print(s, p)
            return 0
        if argv[1] == "get" and len(argv) == 4:
            for p, o, s in entries:
                if p == argv[2]:
                    f.seek(o)
                    open(argv[3], "wb").write(f.read(s))
                    return 0
            raise SystemExit("not found: " + argv[2])
    print(__doc__)
    return 2


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
