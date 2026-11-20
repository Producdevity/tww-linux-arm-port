# Third-party notices

## SwitchWaker

The `third_party/switchwaker` dependency is https://github.com/centollOS/SwitchWaker, a native port
of the same game to Aurora, licensed under the MIT License (`third_party/switchwaker/LICENSE`).
This port uses:

- its `game/` tree: the decompilation imported from snrubrm/tww and zeldaret/tww (CC0-1.0,
  `third_party/switchwaker/game/LICENSE`) with SwitchWaker's native build changes, copied to a
  generated directory at build time with this port's patches in `patches/tww` on top;
- the headers in `native/include` (the configuration header, MSL shims, endian helpers from
  Dusklight, CC0-1.0, and the declarations of the hooks the game tree calls);
- `native/src/pc/game_hooks/pc_j3d_hooks.cpp`, `pc_j3d_transform.cpp`, `pc_jkr_hooks.cpp`,
  `pc_c_bg_s.cpp`, `pc_meter_hooks.cpp`, `pc_audio_hooks.cpp` and `native/src/helpers/offset_ptr.cpp`;
- `native/tools/gen_asset_stubs.py`, which writes the asset declarations at build time, and its
  runtime asset loader, adapted in `src/platform/assets.cpp`.

The PortMaster package ships SwitchWaker's MIT notice as `licenses/LICENSE.switchwaker.txt`.
Game data is user supplied and is not covered by these licenses.

## The Wind Waker decompilation

The `third_party/tww` dependency is the decompilation fork https://github.com/snrubrm/tww of
https://github.com/zeldaret/tww, dedicated under CC0 1.0 Universal (`third_party/tww/LICENSE`). The
build reads its `config/GZLE01` (symbols, asset locations, the main.dol SHA-1) and the resource
index headers in `assets/GZLE01/res`.

## Starlet

The game draws through Starlet, the GameCube and Wii compatibility layer in `third_party/starlet`
(or `TWW_STARLET_DIR`), and `windwaker-setup` and the disc services use its disc module. Starlet is
licensed under the GNU General Public License, version 3.

## sbc-port-overlay

The settings menu and performance overlay come from https://github.com/Producdevity/sbc-port-overlay
in `third_party/sbc-port-overlay`, under the MIT license. The PortMaster package ships its notice as
`licenses/LICENSE.sbc-port-overlay.txt`.

## Zstandard

`windwaker-setup` links Starlet's disc module, which links the Zstandard decompressor
(https://github.com/facebook/zstd) under its BSD license (`third_party/zstd/LICENSE` of the Starlet
tree).

## Kenney Input Prompts

`third_party/kenney-input-prompts` holds the controller icons the Button icons option draws: 38
unmodified 128-pixel images from Kenney's Input Prompts 1.5A (https://kenney.nl/assets/input-prompts),
dedicated to the public domain under CC0 1.0 (`third_party/kenney-input-prompts/License.txt`). The
build converts them into the executable. The PortMaster package ships the license as
`licenses/LICENSE.kenney-input-prompts.txt`.
