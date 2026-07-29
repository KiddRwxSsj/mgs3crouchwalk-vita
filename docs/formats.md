# File formats

## PSARC (.psp2arc)

Sony's standard archive format, big-endian. 32 byte header:

    magic "PSAR", version u16.u16, compression "zlib",
    toc_length u32, entry_size u32 (=30), file_count u32,
    block_size u32 (=0x10000), flags u32

Followed by `file_count` entries of 30 bytes each:

    md5(path) 16B, block_index u32, uncompressed_size 5B, offset 5B

The first entry has a null hash and holds the manifest (newline separated path list).
Paths are hashed including the leading slash.
After the entries comes the block table: one u16 per block, 0 means uncompressed.

## Mtar (.mtar)

Animation archive, little-endian. 20 byte header:

    magic "Mtar", bone_count u32, entry_count u32,
    data_start u32, block_size u32

Entry table at `data_start - (entry_count+1)*8`, 8 bytes each (offset, size).
Offsets are relative to `data_start`, contiguous, with a null terminator at the end.

Each blob:

    [0] name hash, 24 bit   [1] flags        [2] version (=5)
    [3] frame count         [4] header_size  [5] data size in u16 units
    [6] bone_count          [7][8] bitmask (unclear)
    [16..16+bones] cumulative per-bone offsets

    size = align16(header_size + data_size * 2)
    header_size = (16 + bone_count) * 4

The 3DS build uses a variant with header_size 406 instead of 292 at 57 bones.
The extra 114 bytes are two tables of bone_count bytes each: blend weights
(default 127) and parent indices (0xFF = root).
These bytes must NOT be stripped, otherwise the root position breaks.

## HPK (cache.hpk, 3DS)

    block_count u32
    n x { checksum u32, uncompressed_size u32, compressed_size u32, data }

compressed_size == 0 means uncompressed_size raw bytes follow.
There is no padding between blocks.
