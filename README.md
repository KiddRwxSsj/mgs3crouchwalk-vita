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

## Build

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
