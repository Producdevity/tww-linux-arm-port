# Third-party notices

Game data is supplied by the user and is not part of this repository or of any package.

## SwitchWaker

`third_party/switchwaker` is https://github.com/centollOS/SwitchWaker, a native port of the same game to
Aurora, licensed under the MIT License (`third_party/switchwaker/LICENSE`). This port uses:

- its `game/` tree: the decompilation imported from snrubrm/tww and zeldaret/tww (CC0-1.0,
  `third_party/switchwaker/game/LICENSE`) with SwitchWaker's native build changes. The build
  copies it and applies the patches in `patches/tww`;
- the headers in `native/include` (the configuration header, MSL shims, endian helpers from
  Dusklight, CC0-1.0, and the declarations of the hooks the game tree calls);
- `native/src/pc/game_hooks/pc_j3d_hooks.cpp`, `pc_j3d_transform.cpp`, `pc_jkr_hooks.cpp`,
  `pc_c_bg_s.cpp`, `pc_meter_hooks.cpp`, `pc_audio_hooks.cpp` and `native/src/helpers/offset_ptr.cpp`;
- `native/tools/gen_asset_stubs.py`, which writes the asset declarations at build time, and its
  runtime asset loader, adapted in `src/platform/assets.cpp`.

The PortMaster package ships SwitchWaker's MIT notice as `licenses/LICENSE.switchwaker.txt`.

## The Wind Waker decompilation

`third_party/tww` is https://github.com/snrubrm/tww, a fork of https://github.com/zeldaret/tww,
dedicated to the public domain under CC0 1.0 (`third_party/tww/LICENSE`). The build reads its `config/GZLE01` (symbols, asset locations, the main.dol SHA-1) and the resource
index headers in `assets/GZLE01/res`.

## Starlet

The renderer, the console services and the disc reader in `windwaker-setup` are Starlet,
https://github.com/Producdevity/starlet, in `third_party/starlet` (or `TWW_STARLET_DIR`). It is licensed
under the GNU General Public License, version 3. The PortMaster package ships the license as
`licenses/LICENSE.starlet.txt`.

## sbc-port-overlay

The overlay menu is https://github.com/Producdevity/sbc-port-overlay in `third_party/sbc-port-overlay`,
under the MIT License, Copyright (c) 2026 Producdevity. The PortMaster package ships the license as
`licenses/LICENSE.sbc-port-overlay.txt`. The overlay includes the Spleen font
(https://github.com/fcambus/spleen) under the BSD 2-Clause License.

## Zstandard

`windwaker-setup` links Starlet's disc module, which links the Zstandard decompressor
(https://github.com/facebook/zstd) from Starlet's `third_party/zstd` submodule under its BSD license.
The PortMaster package ships the license as `licenses/LICENSE.zstd.txt`.

## Kenney Input Prompts

`third_party/kenney-input-prompts` holds the controller icons for the Button icons option: 38 unmodified
128-pixel images from Kenney's Input Prompts 1.5A (https://kenney.nl/assets/input-prompts), dedicated to
the public domain under CC0 1.0 (`third_party/kenney-input-prompts/License.txt`). The build converts them
into the executable. The PortMaster package ships the license as
`licenses/LICENSE.kenney-input-prompts.txt`.

## System libraries

SDL2, OpenGL ES and the C/C++ runtime come from the device and are not shipped.
