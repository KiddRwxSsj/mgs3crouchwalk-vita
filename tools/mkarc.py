#!/usr/bin/env python3
"""Build or read a PSARC (.psp2arc) like the PCSB00118 archives.

Usage:
  mkarc.py build OUT ARCPATH=FILE [ARCPATH=FILE ...]
  mkarc.py list ARCHIVE
  mkarc.py get ARCHIVE ARCPATH OUT
"""
import hashlib
import struct
import sys
import zlib

BLOCK = 0x10000
ENTRY = 30


def build(files):
    names = [p for p, _ in files]
    for p in names:
        if not p.startswith("/"):
            raise SystemExit("archive paths need a leading slash")
    payloads = [("\n".join(names)).encode()] + [d for _, d in files]
    blocks, chunks = [], []
    for data in payloads:
        for i in range(0, max(len(data), 1), BLOCK):
            raw = data[i:i + BLOCK]
            comp = zlib.compress(raw, 9)
            if len(comp) < len(raw):
                blocks.append(len(comp))
                chunks.append(comp)
            else:
                # Stored raw: 0 means one full block.
                blocks.append(0 if len(raw) == BLOCK else len(raw))
                chunks.append(raw)
    toc = 32 + len(payloads) * ENTRY + len(blocks) * 2
    out = bytearray(b"PSAR" + struct.pack(">HH", 1, 4) + b"zlib")
    out += struct.pack(">IIIII", toc, ENTRY, len(payloads), BLOCK, 2)
    bi, off = 0, toc
    for k, data in enumerate(payloads):
        nb = max(1, (len(data) + BLOCK - 1) // BLOCK)
        md5 = b"\0" * 16 if k == 0 else hashlib.md5(names[k - 1].encode()).digest()
        out += md5 + struct.pack(">I", bi) + len(data).to_bytes(5, "big") + off.to_bytes(5, "big")
        off += sum(len(c) for c in chunks[bi:bi + nb])
        bi += nb
    for b in blocks:
        out += struct.pack(">H", b)
    for c in chunks:
        out += c
    return bytes(out)


def parse(src):
    """Return (name->index, reader) for PSARC bytes or a binary file."""
    if isinstance(src, (bytes, bytearray)):
        import io
        src = io.BytesIO(src)

    def rd(off, n):
        src.seek(off)
        return src.read(n)

    head = rd(0, 32)
    if head[:4] != b"PSAR":
        raise ValueError("not a PSARC archive, or still encrypted. Files copied straight "
                         "from ux0:app are encrypted: in VitaShell press Triangle on the "
                         "game folder, choose Open decrypted and copy the file from there")
    toc, esz, n, bsz, _flags = struct.unpack_from(">IIIII", head, 12)
    tocb = rd(32, toc - 32)
    ents = []
    for i in range(n):
        e = tocb[i * esz:(i + 1) * esz]
        ents.append((e[:16], struct.unpack(">I", e[16:20])[0],
                     int.from_bytes(e[20:25], "big"), int.from_bytes(e[25:30], "big")))
    bt = tocb[n * esz:]
    btab = [struct.unpack_from(">H", bt, i)[0] for i in range(0, len(bt) - 1, 2)]

    def read(k):
        _, bi, size, off = ents[k]
        out = bytearray()
        while len(out) < size:
            want = min(bsz, size - len(out))
            cs = btab[bi]
            if cs == 0:
                out += rd(off, bsz)
                off += bsz
            else:
                chunk = rd(off, cs)
                off += cs
                out += chunk if cs == want else zlib.decompress(chunk)
            bi += 1
        return bytes(out[:size])

    names = read(0).decode().split("\n")
    files = {}
    for k, name in enumerate(names, 1):
        if hashlib.md5(name.encode()).digest() != ents[k][0]:
            raise ValueError("hash mismatch for %s" % name)
        files[name] = k
    return files, read


def main(argv):
    if len(argv) >= 3 and argv[0] == "build":
        files = []
        for spec in argv[2:]:
            p, f = spec.split("=", 1)
            files.append((p, open(f, "rb").read()))
        data = build(files)
        parse(data)
        open(argv[1], "wb").write(data)
        print("wrote %d bytes" % len(data))
    elif len(argv) == 2 and argv[0] == "list":
        files, read = parse(open(argv[1], "rb"))
        for name, k in files.items():
            print(len(read(k)), name)
    elif len(argv) == 4 and argv[0] == "get":
        files, read = parse(open(argv[1], "rb"))
        if argv[2] not in files:
            raise ValueError("%s is not in this archive, use mgs3_eu.psp2arc from PCSB00118" % argv[2])
        open(argv[3], "wb").write(read(files[argv[2]]))
    else:
        print(__doc__)
        return 2
    return 0


if __name__ == "__main__":
    try:
        sys.exit(main(sys.argv[1:]))
    except (OSError, ValueError, struct.error, zlib.error, IndexError) as error:
        sys.exit("mkarc: %s" % error)
