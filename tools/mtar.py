#!/usr/bin/env python3
"""MTAR inspection and editing for PCSB00118 (Vita, 32-bit table).

Usage:
  mtar.py info FILE
  mtar.py fromhpk HPK OUT [--bones 57] [--min-entries 200]
  mtar.py append BASE DONOR OUT INDICES [--strip]   (e.g. 198,199,29-36)
"""
import argparse
import struct
import sys
import zlib

VITA_HDR = 292


def align16(n):
    return (n + 15) & ~15


class Mtar:
    def __init__(self, data):
        if data[:4] != b"Mtar":
            raise ValueError("not an Mtar")
        self.bones, count, dstart, self.blk = struct.unpack_from("<4I", data, 4)
        table = dstart - (count + 1) * 8
        if table < 20:
            raise ValueError("table overlaps header")
        pairs = [struct.unpack_from("<II", data, table + i * 8) for i in range(count + 1)]
        # 3DS tables start with a null pair.
        self.lead = pairs[0] == (0, 0) and count > 0 and pairs[1][0] == 0
        ents = pairs[1:] if self.lead else pairs[:count]
        self.term_size = 0 if self.lead else pairs[count][1]
        self.prefix = data[:table]
        self.blobs = []
        run = 0
        for i, (off, size) in enumerate(ents):
            if off != run:
                raise ValueError("entry %d not contiguous" % i)
            end = dstart + off + size
            if end > len(data):
                raise ValueError("entry %d out of bounds" % i)
            self.blobs.append(data[dstart + off:end])
            run += size
        self.tail = data[dstart + run:]
        for i, b in enumerate(self.blobs):
            check_blob(b, self.bones, i)

    def build(self):
        if self.lead:
            raise ValueError("only Vita layout is written")
        count = len(self.blobs)
        table = len(self.prefix)
        out = bytearray(self.prefix)
        run = 0
        for b in self.blobs:
            out += struct.pack("<II", run, len(b))
            run += len(b)
        out += struct.pack("<II", 0, self.term_size)
        dstart = len(out)
        assert dstart == table + (count + 1) * 8
        for b in self.blobs:
            out += b
        out += self.tail
        struct.pack_into("<II", out, 8, count, dstart)
        return bytes(out)


def blob_header(b):
    return struct.unpack_from("<8I", b, 0)


def check_blob(b, bones, i):
    h = blob_header(b)
    if h[2] != 5 or h[6] != bones:
        raise ValueError("entry %d: version %d bones %d" % (i, h[2], h[6]))
    if align16(h[4] + h[5] * 2) != len(b):
        raise ValueError("entry %d: size mismatch" % i)
    if h[4] < (16 + bones) * 4:
        raise ValueError("entry %d: header too small" % i)


def strip_blob(b, bones):
    """Drop 3DS extra header tables, keeping Vita 292-byte layout."""
    h = blob_header(b)
    base = (16 + bones) * 4
    if h[4] == base:
        return b
    nb = bytearray(b[:base]) + bytearray(b[h[4]:h[4] + h[5] * 2])
    struct.pack_into("<I", nb, 16, base)
    nb += bytes(align16(len(nb)) - len(nb))
    return bytes(nb)


def unpack_hpk(raw_hpk):
    n = struct.unpack_from("<I", raw_hpk, 0)[0]
    p = 4
    raw = bytearray()
    for _ in range(n):
        _chk, us, cs = struct.unpack_from("<3I", raw_hpk, p)
        if cs == 0:
            raw += raw_hpk[p + 12:p + 12 + us]
            p += 12 + us
        else:
            chunk = zlib.decompress(raw_hpk[p + 12:p + 12 + cs])
            if len(chunk) != us:
                raise ValueError("HPK block size mismatch")
            raw += chunk
            p += 12 + cs
    if p != len(raw_hpk):
        raise ValueError("HPK trailing bytes")
    return raw


def mtar_from_hpk(raw_hpk, bones, min_entries):
    raw = unpack_hpk(raw_hpk)
    q = raw.find(b"Mtar")
    while q >= 0:
        b, c, ds, _ = struct.unpack_from("<4I", raw, q + 4)
        if b == bones and c >= min_entries:
            m = Mtar(bytes(raw[q:]))
            end = ds + sum(len(b) for b in m.blobs)
            return bytes(raw[q:q + end])
        q = raw.find(b"Mtar", q + 1)
    raise ValueError("no matching Mtar")


def parse_indices(spec):
    out = []
    for part in spec.split(","):
        lo, _, hi = part.partition("-")
        out.extend(range(int(lo), int(hi or lo) + 1))
    return out


def main(argv):
    ap = argparse.ArgumentParser()
    sub = ap.add_subparsers(dest="cmd", required=True)
    s = sub.add_parser("info"); s.add_argument("file")
    s = sub.add_parser("fromhpk"); s.add_argument("hpk"); s.add_argument("out")
    s.add_argument("--bones", type=int, default=57)
    s.add_argument("--min-entries", type=int, default=200)
    s = sub.add_parser("append"); s.add_argument("base"); s.add_argument("donor")
    s.add_argument("out"); s.add_argument("indices")
    s.add_argument("--strip", action="store_true")
    a = ap.parse_args(argv)
    if a.cmd == "info":
        m = Mtar(open(a.file, "rb").read())
        print("bones=%d entries=%d tail=%d" % (m.bones, len(m.blobs), len(m.tail)))
        for i, b in enumerate(m.blobs):
            h = blob_header(b)
            print("%3d %06x frames=%d hdr=%d size=%d" % (i, h[0], h[3], h[4], len(b)))
    elif a.cmd == "fromhpk":
        data = mtar_from_hpk(open(a.hpk, "rb").read(), a.bones, a.min_entries)
        Mtar(data)
        open(a.out, "wb").write(data)
        print("wrote %d bytes" % len(data))
    elif a.cmd == "append":
        base = Mtar(open(a.base, "rb").read())
        donor = Mtar(open(a.donor, "rb").read())
        if donor.bones != base.bones:
            raise SystemExit("bone count differs")
        for i in parse_indices(a.indices):
            b = donor.blobs[i]
            base.blobs.append(strip_blob(b, base.bones) if a.strip else b)
        out = base.build()
        Mtar(out)
        open(a.out, "wb").write(out)
        print("entries=%d size=%d" % (len(base.blobs), len(out)))


if __name__ == "__main__":
    main(sys.argv[1:])
