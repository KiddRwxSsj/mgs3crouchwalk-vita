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
After the entries comes the block table: one u16 per block. 0 means a full
raw block, a value equal to the remaining size means a raw tail, anything else
is the zlib-compressed size. The manifest has no trailing newline.

## Mtar (.mtar)

Animation archive, little-endian. 20 byte header:

    magic "Mtar", bone_count u32, entry_count u32,
    data_start u32, block_size u32

Entry table at `data_start - (entry_count+1)*8`, 8 bytes each (offset, size).
Offsets are relative to `data_start` and contiguous.

- Vita: the entries come first and a null pair ends the table.
- 3DS: a null pair comes first and the entries follow, without a terminator.
- PC Master Collection: 16-byte entries (u64 offset from file start, u64 size)
  at 0x200, and 308-byte blob headers.

The Vita, PC and 3DS Snake archives (006891cc) share the first 199 motions,
except 3DS entries 1-3 and 29-36. Only the 3DS archive has more (238 total).

Each blob:

    [0] name hash, 24 bit   [1] flags        [2] version (=5)
    [3] frame count         [4] header_size  [5] data size in u16 units
    [6] bone_count          [7][8] bitmask (unclear)
    [16..16+bones] cumulative per-bone offsets

    size = align16(header_size + data_size * 2)
    header_size = (16 + bone_count) * 4

The 3DS build uses a variant with header_size 406 instead of 292 at 57 bones.
The extra 114 bytes are two tables of bone_count bytes each (meaning unverified).
On Vita the stripped 292-byte form of 3DS entry 205 plays and travels
without visible root problems. The raw 406-byte form was not tested with the
final motion packing, so the old claim that stripping breaks root motion
remains unconfirmed either way.

## HPK (resident.hpk / cache.hpk, 3DS)

Snake's 3DS MTAR is in RomFS `/stage/r_sna01/resident.hpk`.

    block_count u32
    n x { checksum u32, uncompressed_size u32, compressed_size u32, data }

compressed_size == 0 means uncompressed_size raw bytes follow.
There is no padding between blocks.

## Motion sound sequences

The EU Snake MTSQ starts with magic 0x154F6, count and payload size
(little-endian u32). The payload starts at (count + 2) × 16 bytes.
Each 16-byte row holds a name hash, payload-relative offset, byte length
and event-list offset. Empty entries can share offsets.

The 3DS donor hash 0xC95A45 matches SquatMove. The two walking events use
0x41354 at ticks 55 and 190 of a 270-tick cycle. The new Vita rows place
that sequence at motion 200 and an empty sequence at motion 201. The
quiet motion uses 3DS MTAR entry 204 (112 frames). The normal motion
uses entry 205 (54 frames). Both use the stripped Vita header.
