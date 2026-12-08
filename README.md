# The Wind Waker Linux ARM

A native Linux AArch64 port of The Legend of Zelda: The Wind Waker for handhelds that run
[PortMaster](https://portmaster.games). The game is compiled from its decompilation, as
[SwitchWaker](https://github.com/centollOS/SwitchWaker) prepared it for native builds, and runs on
[Starlet](https://github.com/Producdevity/starlet), a GameCube and Wii compatibility layer. This
project is not affiliated with Nintendo.

<p align="center"><img src="docs/screenshot.jpg" alt="The Wind Waker running on a handheld" width="480"></p>

No game data is distributed. You need your own copy of the game (USA, game ID GZLE01, revision 0)
as an ISO, GCM, RVZ or WIA image. The executable carries no game data: the data arrays the game's
code keeps in `main.dol` and its modules are read from the extracted disc at start-up.

## Source layout

- `third_party/switchwaker`: SwitchWaker, pinned; its `game/` tree is the game's source.
- `third_party/tww`: the decompilation the game tree comes from, pinned; the build reads its
  configuration and resource index headers.
- `third_party/starlet`: Starlet, pinned.
- `third_party/sbc-port-overlay`: the [settings menu and performance overlay](https://github.com/Producdevity/sbc-port-overlay), pinned.
- `third_party/kenney-input-prompts`: the controller icons the button-icon option draws, from
  Kenney's Input Prompts (CC0); `tools/make_prompt_icons.py` converts them to GX textures at build time.
- `patches/tww`: the patch series applied to a generated copy of the game tree by
  `tools/prepare_tww.py`.
- `src/platform`: console services besides Starlet's modules (memory, the DSP, the asset loader).
- `src/graphics`: GX calls Starlet leaves to the port.
- `src/game`: the hooks SwitchWaker's game tree calls, and the game's heap glue.
- `src/compat/include`: headers that stand in for SwitchWaker's Aurora SDK headers.
- `src/setup`: `windwaker-setup`, which extracts the disc image with Starlet's disc module.
- `src/application`: the executable.

## Build

Requirements: CMake 3.24+, Ninja, Python 3.9+ with PyYAML, Clang and LLD, and an aarch64 sysroot
with SDL2 and GLES 3.1.

```sh
git submodule update --init --recursive
cmake -S . -B build/aarch64 -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_TOOLCHAIN_FILE=cmake/aarch64-linux.cmake -DTWW_SYSROOT=SYSROOT \
    -DTWW_CLANG=clang -DTWW_CLANGXX=clang++ -DTWW_LLD=ld.lld -DTWW_GLES=ON
cmake --build build/aarch64 --target windwaker windwaker-setup
```

`-DTWW_STARLET_DIR=DIR` builds against another Starlet checkout, and `-DTWW_GAME_DIR=DIR` against a
prepared game tree (`game/`, `assets/`) instead of the pinned one, for patch development.

### Profile-guided optimization

Releases are PGO builds. Build an instrumented binary with `-DTWW_PROFILE_GENERATE=ON
-DTWW_PROFILE_RUNTIME=.../libclang_rt.profile-aarch64.a`, run it on a device with
`LLVM_PROFILE_FILE=/tmp/NAME.profraw` through the title, a new save and Outset, merge the `.profraw`
files with `llvm-profdata merge -o FILE.profdata`, then build the release with
`-DTWW_PROFILE_USE=FILE.profdata`. The instrumented binary writes its profile from its exit paths
(`TWW_RUN_SECONDS` or a frontend quit). The profile stays out of the repository. Without a profile
the packager names the zip `windwaker-no-pgo.zip`.

## Licenses

This project is licensed under the GNU General Public License v3.0; see [LICENSE](LICENSE).
SwitchWaker is MIT, the decompilation CC0-1.0, Starlet GPL-3.0 and Kenney's Input Prompts
CC0-1.0; see [third-party notices](THIRD_PARTY_NOTICES.md).
