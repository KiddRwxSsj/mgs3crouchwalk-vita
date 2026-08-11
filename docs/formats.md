# Format notes

This repository contains no game data or extracted game files. The notes below are
for analysis of files obtained from a user's own copy of the game.

## PSARC (`.psp2arc`)

The Vita overlay uses a PSARC container with a big-endian header. The first entry is
the newline-delimited manifest. Archive paths are hashed with MD5, including the
leading slash. Blocks use zlib compression or are stored uncompressed.

## MTAR (`.mtar`)

MTAR is a little-endian animation archive. Its header contains the bone count, entry
count, data start, and block size. The entry table lies immediately before the data
section and stores relative offsets and sizes for animation blobs.

The 3DS source variant observed during research used a 406-byte animation header at
57 bones, whereas the Vita data uses a 292-byte header. The relationship between the
extra header data, skeleton hierarchy, and IK has not been validated. Do not remove
or synthesize header data without testing on the target build.

## HPK (`.hpk`)

An HPK file begins with a block count, followed by block checksum, uncompressed size,
compressed size, and data. A compressed size of zero indicates raw data.
