# The Wind Waker Linux ARM

A native Linux AArch64 port of The Legend of Zelda: The Wind Waker for handhelds that run
[PortMaster](https://portmaster.games). It is built from the GameCube game's decompilation, as
[SwitchWaker](https://github.com/centollOS/SwitchWaker) prepared it for native builds, and runs on
[Starlet](https://github.com/Producdevity/starlet), a GameCube and Wii compatibility layer.

<p align="center"><img src="docs/screenshot.jpg" alt="The Wind Waker running on a handheld" width="480"></p>

No game data is included. You need your own Wind Waker disc (USA, game ID `GZLE01`, revision 0) as an ISO,
GCM, RVZ or WIA image. Installation and controls are in the
[package README](packaging/ports/windwaker/README.md).

This is an unofficial fan project, not affiliated with Nintendo.

## Status

Playable. A scripted tour on two handhelds loaded the islands, dungeons and houses a player can reach
and moved around in nearly all of them. The story has not been played from start to finish. The
[release notes](https://github.com/Producdevity/tww-linux-arm-port/releases) list the tested devices
and known issues.

## Layout

- `third_party/switchwaker`: SwitchWaker, pinned. Its `game/` tree is the game's source.
- `third_party/tww`: the decompilation that tree comes from, pinned. The build reads its configuration
  and resource index headers.
- `third_party/starlet`: Starlet, pinned.
- `third_party/sbc-port-overlay`: the
  [overlay menu](https://github.com/Producdevity/sbc-port-overlay), pinned.
- `third_party/kenney-input-prompts`: controller icons for the Button icons option.
  `tools/make_prompt_icons.py` converts them to GX textures.
- `patches/tww`: the port's changes to the game tree, applied in the order of `series`.
- `tools/prepare_tww.py`: copies the game tree into the build tree and applies the patches.
- `src/platform`: memory, audio DSP and the loader for data arrays.
- `src/graphics`: GX calls that Starlet leaves to the port.
- `src/game`: the hooks SwitchWaker's game tree calls, the game heap and the player options.
- `src/compat/include`: headers that replace SwitchWaker's Aurora SDK headers.
- `src/application`: the executable.
- `src/setup`: `windwaker-setup`, which extracts the disc image on the first launch.
- `packaging/ports/windwaker`, `tools/package-portmaster.sh`: the PortMaster package.

The executable contains no game data. The arrays that the game's code keeps in `main.dol` and its modules
are read from the extracted disc at start-up.

## Build

Requirements: CMake 3.24+, Ninja, Python 3.9+ with PyYAML, `patch`, Clang and LLD, and an AArch64 sysroot with SDL2
and OpenGL ES 3.1.

```sh
git submodule update --init --recursive
cmake -S . -B build/aarch64 -G Ninja -DCMAKE_BUILD_TYPE=RelWithDebInfo \
    -DCMAKE_TOOLCHAIN_FILE=cmake/aarch64-linux.cmake -DTWW_SYSROOT=/path/to/sysroot \
    -DTWW_CLANG=/path/to/clang -DTWW_CLANGXX=/path/to/clang++ -DTWW_LLD=/path/to/ld.lld -DTWW_GLES=ON
cmake --build build/aarch64 --target windwaker windwaker-setup
```

### Tests

The host tests need Linux with GCC or Clang and no game data:

```sh
cmake -S . -B build/host -G Ninja
cmake --build build/host --target tww_gx_arrays_tests tww_button_prompts_tests
ctest --test-dir build/host -R '^tww_' --output-on-failure
```

### Profile-guided optimization

Releases are PGO builds:

1. Build an instrumented binary with `-DTWW_PROFILE_GENERATE=ON
   -DTWW_PROFILE_RUNTIME=.../libclang_rt.profile-aarch64.a`.
2. Run it on a device with `LLVM_PROFILE_FILE=/tmp/NAME.profraw` through the title, a new save and Outset.
   The binary writes the profile when `TWW_RUN_SECONDS` is over or the frontend closes it.
3. Merge the files with `llvm-profdata merge -o FILE.profdata`.
4. Build the release with `-DTWW_PROFILE_USE=FILE.profdata`.

Keep the profile out of the repository. Record a new one when the sources change.

### Development options

| Option | Effect |
|--|--|
| `-DTWW_STARLET_DIR=DIR` | Build against another Starlet checkout. |
| `-DTWW_GAME_DIR=DIR` | Build a prepared game tree (`game/`, `assets/`) instead of the pinned one. |

## Package

```sh
tools/package-portmaster.sh build/aarch64 dist
```

The script writes the port folder `dist/windwaker` and `dist/windwaker.zip`. Without a profile the zip is
named `windwaker-no-pgo.zip`. It needs `screenshot.jpg` and `cover.jpg` (640x480) in
`packaging/ports/windwaker`. They are captures of the game and stay out of the repository.

It ships `packaging/ports/windwaker/windwaker/programs.list`, the shaders to prepare on the first launch.
`PROGRAM_LIST=FILE` ships another list.

## Contributing

See [CONTRIBUTING.md](CONTRIBUTING.md).

## License

GNU General Public License v3.0; see [LICENSE](LICENSE). SwitchWaker and sbc-port-overlay are MIT, the
decompilation and Kenney's Input Prompts are CC0-1.0, Starlet is GPL-3.0 and Zstandard is BSD; see the
[third-party notices](THIRD_PARTY_NOTICES.md).
