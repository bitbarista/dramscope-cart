# Patches to the public DRAMscope

`firmware/build.sh` exports the release named in `../dramscope.pin` and applies
every `*.patch` here, in name order, with `patch -p1`. Name them `NN-what.patch`.

- **Empty means the cartridge serves the published release, byte for byte**,
  and build.sh checks that it does.
- **Any patch means the public test suite must pass on the patched build**
  before the firmware is built (cached per tag + patch set in
  `build/tested-*`).

Make a patch against the pinned tag, never against the public working tree:

    git -C ~/Projects/dramscope diff v1.8 -- src/ > NN-what.patch   # from a branch

⚠ Cartridge features live here, not in DRAMscope itself: DRAMscope stays a plain
EasyFlash program that runs on any cartridge, and its repository carries nothing of this one.
