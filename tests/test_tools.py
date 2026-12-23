#!/usr/bin/env python3
"""Synthetic fixture tests for the archive and motion tools."""
import os
import struct
import subprocess
import sys
import tempfile
import unittest
import zlib

sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), "tools"))
import mkarc
import mtar
import mtsq

BONES = 3


def blob(name, frames, hdr, words):
    body = bytes((i * 7 + name) & 0xFF for i in range(words * 2))
    h = bytearray(hdr)
    struct.pack_into("<8I", h, 0, name, 0x36, 5, frames, hdr, words, BONES, 0)
    b = bytes(h) + body
    return b + bytes(mtar.align16(len(b)) - len(b))


def make_mtar(blobs, tail=b"\0" * 8):
    count = len(blobs)
    table = 0x40
    dstart = table + (count + 1) * 8
    out = bytearray(b"Mtar" + struct.pack("<4I", BONES, count, dstart, 0x10000))
    out += bytes(table - len(out))
    run = 0
    for b in blobs:
        out += struct.pack("<II", run, len(b))
        run += len(b)
    out += struct.pack("<II", 0, 16)
    for b in blobs:
        out += b
    return bytes(out + tail)


VHDR = (16 + BONES) * 4
XHDR = VHDR + 2 * BONES


class SequenceTests(unittest.TestCase):
    def setUp(self):
        pack = mtsq.ENTRY.pack
        self.base = pack(mtsq.MAGIC, 199, 4, 0) + bytes(200 * 16) + b"test"
        self.steps = struct.pack("<5I", 2, 0x41354, 0x1600, 0x41354, 0x1200)
        self.steps += struct.pack("<HHHHHH", 55, 4, 190, 260, 65535, 0)
        self.donor = pack(mtsq.MAGIC, 238, 32, 0) + bytes(238 * 16)
        self.donor += pack(0xC95A45, 0, 32, 20) + self.steps

    def test_append_by_hash(self):
        result = mtsq.append_sequence(self.base, self.donor)
        self.assertEqual(mtsq.ENTRY.unpack_from(result), (mtsq.MAGIC, 201, 36, 0))
        self.assertEqual(result[16:3216], self.base[16:3216])
        self.assertEqual(mtsq.ENTRY.unpack_from(result, 3216), (0xC95A45, 4, 32, 20))
        self.assertEqual(mtsq.ENTRY.unpack_from(result, 3232), (0, 36, 0, 0))
        self.assertEqual(result[3248:], b"test" + self.steps)

    def test_reject_bad_table(self):
        for donor in (self.donor[:-1], bytes(64), self.donor[:-32] + bytes(32)):
            with self.assertRaises(ValueError):
                mtsq.append_sequence(self.base, donor)


class MtarTests(unittest.TestCase):
    def test_roundtrip(self):
        d = make_mtar([blob(1, 10, VHDR, 20), blob(2, 5, VHDR, 9)])
        self.assertEqual(mtar.Mtar(d).build(), d)

    def test_append_raw_and_strip(self):
        base = mtar.Mtar(make_mtar([blob(1, 10, VHDR, 20)]))
        donor = mtar.Mtar(make_mtar([blob(9, 4, XHDR, 11)], tail=b""))
        base.blobs.append(donor.blobs[0])
        base.blobs.append(mtar.strip_blob(donor.blobs[0], BONES))
        out = mtar.Mtar(base.build())
        self.assertEqual(len(out.blobs), 3)
        self.assertEqual(out.blobs[1], donor.blobs[0])
        s = out.blobs[2]
        self.assertEqual(mtar.blob_header(s)[4], VHDR)
        self.assertEqual(s[VHDR:VHDR + 22], donor.blobs[0][XHDR:XHDR + 22])
        self.assertEqual(len(s) % 16, 0)

    def test_rejects_bad_bounds(self):
        d = bytearray(make_mtar([blob(1, 10, VHDR, 20)]))
        struct.pack_into("<I", d, 0x44, 0xFFFF)
        with self.assertRaises(ValueError):
            mtar.Mtar(bytes(d))

    def test_lead_layout(self):
        blobs = [blob(1, 2, XHDR, 5), blob(2, 3, XHDR, 7)]
        count = len(blobs)
        dstart = 0x40 + (count + 1) * 8
        d = bytearray(b"Mtar" + struct.pack("<4I", BONES, count, dstart, 0x10000))
        d += bytes(0x40 - len(d)) + struct.pack("<II", 0, 0)
        run = 0
        for b in blobs:
            d += struct.pack("<II", run, len(b))
            run += len(b)
        for b in blobs:
            d += b
        m = mtar.Mtar(bytes(d))
        self.assertTrue(m.lead)
        self.assertEqual(m.blobs, blobs)

    def test_fromhpk(self):
        m = make_mtar([blob(i, 2, VHDR, 4) for i in range(4)], tail=b"")
        raw = b"junk" * 5 + m + b"more"
        half = len(raw) // 2
        parts = [raw[:half], raw[half:]]
        hpk = struct.pack("<I", 2)
        hpk += struct.pack("<3I", 0, len(parts[0]), 0) + parts[0]
        c = zlib.compress(parts[1])
        hpk += struct.pack("<3I", 0, len(parts[1]), len(c)) + c
        self.assertEqual(mtar.mtar_from_hpk(hpk, BONES, 4), m)


class ArcTests(unittest.TestCase):
    def test_roundtrip(self):
        big = os.urandom(70000) + b"a" * 100000
        files = [("/assets/mtar/us/x.mtar", big), ("/b.bin", b"tiny")]
        names, read = mkarc.parse(mkarc.build(files))
        for p, d in files:
            self.assertEqual(read(names[p]), d)

    def test_encrypted_archive(self):
        with self.assertRaisesRegex(ValueError, "encrypted"):
            mkarc.parse(os.urandom(4096).replace(b"PSAR", b"xxxx"))

    def test_get_reports_reason(self):
        with tempfile.TemporaryDirectory() as tmp:
            arc, out = os.path.join(tmp, "a.psp2arc"), os.path.join(tmp, "out")
            with open(arc, "wb") as f:
                f.write(mkarc.build([("/b.bin", b"tiny")]))
            tool = [sys.executable, "-B", mkarc.__file__, "get", arc]
            bad = subprocess.run(tool + ["/nope", out], capture_output=True, text=True)
            self.assertEqual(bad.returncode, 1)
            self.assertIn("/nope is not in this archive", bad.stderr)
            self.assertIn("mgs3_eu.psp2arc", bad.stderr)
            self.assertNotIn("Traceback", bad.stderr)
            subprocess.run(tool + ["/b.bin", out], check=True)

    def test_names_wrong_archive(self):
        for path, label in (("/misc/mgs2_snaketale_a.mp4", "mgs2_misc_eu"), ("/misc/bp_se.dat", "mgs3_misc_eu"),
                            ("/sounds/mgs3_bgm.at9", "bootloader_eu"), ("/assets/kms/x.kms", "MGS2 data"),
                            ("/v2/assets/mtar/us/x.mtar", "this mod"), ("/assets/mtar/us/x.mtar", "modified"),
                            ("/b.bin", "unknown")):
            files, _ = mkarc.parse(mkarc.build([(path, b"x")]))
            with self.assertRaisesRegex(ValueError, label):
                mkarc.find(files, "/nope")

    def test_cut_short(self):
        data = mkarc.build([("/a.bin", os.urandom(200000))])
        for size in (40, 32 + 45, len(data) - 1):
            with self.assertRaisesRegex(ValueError, "cut short"):
                files, read = mkarc.parse(data[:size])
                read(files["/a.bin"])


if __name__ == "__main__":
    unittest.main()
