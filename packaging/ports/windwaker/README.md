# The Legend of Zelda: The Wind Waker

A native port of The Legend of Zelda: The Wind Waker, built from the game's decompilation
([zeldaret/tww](https://github.com/zeldaret/tww) and [snrubrm/tww](https://github.com/snrubrm/tww), CC0)
with the native build changes of [SwitchWaker](https://github.com/centollOS/SwitchWaker) (MIT). It runs
on [Starlet](https://github.com/Producdevity/starlet) (GPL-3.0). Not affiliated with Nintendo.

No game data is included. You need your own copy of The Wind Waker.

## Installation

1. Dump your own Wind Waker disc (USA, game ID `GZLE01`, revision 0) as `.iso`, `.gcm`, `.rvz` or `.wia`.
   Convert other formats (NKit, GCZ, CISO, WBFS) first, for example with Dolphin.
2. Install the port, then copy the disc image into `windwaker/gamefiles/`. Any filename works. The
   `windwaker` folder is in your ports folder, next to `The Wind Waker.sh`. On muOS it is
   `ports/windwaker` at the top of the card. With two cards, PortMaster uses the second one.
3. Start The Wind Waker from the Ports list. The first launch prepares the game files. This takes a few
   minutes and needs about 1.2 GB of free space. You can delete the disc image afterwards.

## Controls

Buttons follow the Nintendo layout: A is the right face button, B the bottom, X the top and Y the left.

| Button | GameCube control |
|--|--|
| A, B, X, Y | A, B, X, Y (Nintendo layout) |
| L1 / R1 | L / R |
| L2 / R2 | Z |
| Left stick | Control stick |
| Right stick | C stick |
| D-pad | D-pad |
| Start | Start |
| Select + Start | Exit |
| Guide (Menu) | Overlay menu |

The overlay menu's Game tab has:

- **Invert camera X** and **Invert camera Y**: the view follows the right stick, also in first person
  and while aiming. Turn an axis on for the GameCube's direction.
- **Invert aiming Y**: the left stick aims the other way up and down in first-person views.
- **Button icons**: GameCube, Xbox, PlayStation or Nintendo. Choose the one printed on your handheld.
  Messages, menus and the HUD then show your buttons, and the HUD places each action where its button is.
  The HUD changes when the next area loads.
- **Fast text**: messages appear at once. Hold B to skip through them.
- **Skip song replays**: songs take effect without being played again.
- **Faster actions**: quicker climbing, crawling, block pushing and grappling hook.
- **Swift sail**: the boat sails twice as fast, with the wind always behind it.

## Saves

Saves are `.gci` files in `windwaker/saves/USA/Card A`. Copy the folder to back them up. To move a save to
or from Dolphin, copy its `.gci` file between this folder and Dolphin's `GC/USA/Card A`.

## Troubleshooting

Include `windwaker/log.txt` (the last launch) and `windwaker/setup.log` (the first-launch setup) when you
report a problem.

The game can pause for a moment the first time you visit an area, while it builds shaders.

## Requirements

OpenGL ES 3.1 and glibc 2.30 or newer.

## Thanks

- The [zeldaret/tww](https://github.com/zeldaret/tww) decompilation and
  [snrubrm's fork](https://github.com/snrubrm/tww) (CC0).
- [SwitchWaker](https://github.com/centollOS/SwitchWaker) by Pulpparty, depende3000 and its contributors
  (MIT).
- [Starlet](https://github.com/Producdevity/starlet) (GPL-3.0) and
  [Zstandard](https://github.com/facebook/zstd) (BSD).
- [Kenney](https://kenney.nl)'s Input Prompts, the button icons (CC0).
