# MGS3 Crouch Walk for PS Vita

Walk or sneak while crouched in *Metal Gear Solid 3: Snake Eater HD*.
Hold Cross to go prone and crawl as usual.

<p align="center">
  <img src="docs/assets/crouch-walk.gif" alt="MGS3 Crouch Walk gameplay" width="600">
</p>

Tested on **Metal Gear Solid HD Collection EU 1.00 (PCSB00118)** with
Vita3K+ build 755 and its built-in taiHEN support. Physical PS Vita hardware
and other game versions are untested. The plugin uses version-specific offsets.

## Controls

| Input | Action |
| --- | --- |
| Tap Cross while standing | Crouch |
| Move the left stick while crouched | Walk with audible steps |
| Hold L while moving or tilt the stick slightly | Sneak with a slower stride and no footstep events |
| Release the stick | Stay crouched |
| Tap Cross while crouched | Stand |
| Hold Cross until prone, release it, then move | Crawl |
| Tap Cross while prone | Return to a crouch |

Foliage and equipment can still make noise. The game retains its original
camouflage calculation. Guard detection during quiet movement is unverified.

## Download

Get the latest ZIP from [Releases](https://github.com/KiddRwxSsj/mgs3crouchwalk-vita/releases).
The plugin is already compiled. The animation archive is generated on your PC
from your own games, with Python 3.9 or later and no VitaSDK.

You need two files:

- `mgs3_eu.psp2arc` from PCSB00118, decrypted, 1,868,552,930 bytes. Files copied
  straight from `ux0:app` are encrypted. In VitaShell press Triangle on
  `ux0:app/PCSB00118`, choose Open decrypted and copy it from there.
- A decrypted *Snake Eater 3D* cartridge image.

Extract the ZIP, run `build.py` and select both files, or pass them as arguments:

```sh
python3 build.py "path/to/mgs3_eu.psp2arc" "path/to/MGS3D.3ds"
```

This creates `mgs3cw.psp2arc` next to `mgs3cw.suprx`. If the build says the
archive is wrong, check that you did not pick `mgs2_eu`, `mgs2_misc_eu`,
`mgs3_misc_eu` or `bootloader_eu`, which sit in the same folder.

## Build from source

Use a Bash shell with GNU Make, Python 3, `sha256sum` and
[VitaSDK](https://vitasdk.org/). Set `VITASDK` if installed outside
`/usr/local/vitasdk`. Supply your own decrypted EU Vita installation and
decrypted *Snake Eater 3D* cartridge image. Game data is excluded from this repository.

```sh
tools/build.sh "/path/to/ux0/app/PCSB00118" "/path/to/MGS3D.3ds" build
```

The script writes `mgs3cw.suprx` and `mgs3cw.psp2arc` to `build/` and prints
their SHA-256 checksums. Always install both files from the same build.

## Install in Vita3K

1. Close the game. Back up your existing taiHEN configuration and any earlier mod files.
2. Copy `mgs3cw.suprx` to `ur0/tai/` and `mgs3cw.psp2arc` to `ux0/data/` in Vita3K storage.
3. Edit `ur0/tai/config.txt`. Add the plugin line once under the existing game section, or create the section if missing.

```text
*PCSB00118
ur0:tai/mgs3cw.suprx
```

Restart Vita3K and load a save. If moving while crouched immediately
triggers crawling, check `ux0/data/mgs3cw.log` for the plugin hooks, archive
mount and both file redirects.

To uninstall, close the game, remove the plugin line and delete the two
mod files and optional log. Keep unrelated configuration entries intact.

## Development

The plugin runs inside the existing crouch action. It suppresses automatic
crawling from stick input while preserving an explicit prone request. A FIOS2
overlay supplies two additional motions and their sound sequences at runtime.
The original game archive stays intact.

- [Testing and compatibility](docs/testing.md)
- [Player actions and addresses](docs/addresses.md)
- [Archive and animation formats](docs/formats.md)

## Credits

- [DrDecki](https://github.com/DrDecki) developed the early Vita plugin, researched the archive formats and documented the initial motion hooks.
- [KiddRwxSsj](https://github.com/KiddRwxSsj) worked on the initial Vita port, runtime analysis and current implementation.
- **cipherxof** and **ShizCalev** developed the [original PC mod](https://github.com/cipherxof/MGS3CrouchWalk).
- **Zoft** researched MTAR and the conversion of 3DS animations.

The history starts with an English snapshot of DrDecki's early port.
Imported commits were rebuilt with public attribution and new commit IDs.

## License

[MIT](LICENSE) covers the project source. Game assets remain the property of their respective owners.
