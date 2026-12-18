# MGS3 Crouch Walk Mod on Vita

A port of the MGS3 Crouch Walk mod to the PSVita HD Collection (PCSB00118).

**Status: work in progress, not playable yet.**

## Credits

- [DrDecki](https://github.com/DrDecki) - Vita baseline and research.
- **cipherxof** - original mod for the PC Master Collection
- [ShizCalev](https://github.com/ShizCalev) - original PC mod.
- **Zoft** - mtar research, porting the 3DS animations
- **KiddRwxSsj** - first Vita port attempt, dump procedure

## What works

- FIOS2 overlay: a custom PSARC archive is mounted at runtime
- Crouch walk animation located in the 3DS build and converted to the Vita format
- Hook on ActionSquatStill, suppressing the automatic transition to crawling
- Playback speed control

## What is missing

- The animation swap does not take effect. SetMotionData and MotionPlaySequence have not been located yet.

## Layout

- `plugin/` - taiHEN plugin (C, VitaSDK)
- `tools/` - Python tools for PSARC, Mtar and HPK
- `docs/` - file format documentation and located addresses

No game files, game-derived assets, or compiled binaries are included.

## Building

Requires [VitaSDK](https://vitasdk.org).

    cd plugin && make

Copy `mgs3cw.suprx` to `ur0:tai/` and add it under `*PCSB00118` in `ur0:tai/config.txt`.

## License

MIT. The original Vita port attempt by KiddRwxSsj is also MIT licensed; the copyright
notice is retained.

The PC reference code by cipherxof is deliberately not included because that
repository does not state a license: https://github.com/cipherxof/MGS3CrouchWalk

## Installation

Requires a hacked PsVita with taiHEN and Metal Gear Solid HD Collection (PCSB00118).

1. Copy `mgs3cw.suprx` to `ur0:tai/`
2. Add `ur0:tai/mgs3cw.suprx` under `*PCSB00118` in `ur0:tai/config.txt`
3. Copy `mgs3cw.psp2arc` to `ux0:data/`
4. Reload taiHEN plugins or reboot

The archive and the plugin are attached to the releases.
