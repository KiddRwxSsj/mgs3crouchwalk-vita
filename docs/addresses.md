# Confirmed addresses

Target: **Metal Gear Solid 3: Snake Eater - HD Edition**, EU **PCSB00118**.
The module base address is `0x81000000`; code begins at file offset `0x1000`.

| Address | Module-relative offset | Purpose | Status |
| --- | ---: | --- | --- |
| `0x810C8E04` | `0x000C8E04` | `ActionSquatStill` | Hooked by the plugin |
| `0x810C941A` | `0x000C941A` | Native crawl handler | Used as a Thumb function pointer (`0x810C941B`) |
| `0x810C6F8A` | `0x000C6F8A` | Standing / walking handler | Located |
| `0x810EFDEC` | `0x000EFDEC` | PlayerSetMotion | Located, not hooked in the clean baseline |
| `0x810AF58C` | `0x000AF58C` | PlayerStatusCheck | Located |
| `0x810AF5AC` | `0x000AF5AC` | PlayerStatusSet | Located |
| `0x814D8720` | `0x004D8720` | Archive mount path | Located |

## Relevant structure fields

| Field | Meaning |
| --- | --- |
| `plWork + 0x30` | Current action handler pointer |
| `plWork + 0x34` | Motion, low 16 bits |
| `plWork + 0x36` | Motion, high 16 bits |
| `plWork + 0x3C` | Flags |

## Motion IDs

`0` Stand, `3` StandMoveSlow, `4` StandMoveStalk, `9` Ground, `11` crouch idle,
`12` crawl, `13` crouch with stick input, `199` appended SquatMove candidate.

These values are reverse-engineering notes, not a compatibility guarantee for other
regions or game revisions.
