# MGS3 Crouch Walk Vita

Experimental taiHEN plugin for *Metal Gear Solid 3: Snake Eater - HD Edition*.

Target: EU `PCSB00118`.

## Status

Work in progress.

- Crouch action hook.
- Overlay archive mount.
- MTAR path redirect.
- Broken skeleton/IK with replacement animation data.
- Missing motion transitions.

## Build

Requires [VitaSDK](https://vitasdk.org).

```sh
cd plugin
make
```

## Contents

- `plugin/` - plugin source.
- `docs/` - offsets and format notes.
- `tools/mtar.py` - MTAR inspector.

No game files, game-derived assets, or compiled binaries are included.

## Credits

- [DrDecki](https://github.com/DrDecki) - Vita baseline and research.
- [cipherxof](https://github.com/cipherxof) - original PC mod.
- [ShizCalev](https://github.com/ShizCalev) - original PC mod.


## License

MIT. See `LICENSE`.
