## Notes

Thanks to everyone who worked on the decompilation this port is built on,
[zeldaret/tww](https://github.com/zeldaret/tww) and [snrubrm's fork](https://github.com/snrubrm/tww)
(CC0), and to Pulpparty, depende3000 and the contributors of
[SwitchWaker](https://github.com/centollOS/SwitchWaker) (MIT) for the native build changes. The port runs
on [Starlet](https://github.com/Producdevity/starlet) (GPL-3.0), reads RVZ images with
[Zstandard](https://github.com/facebook/zstd) (BSD) and shows [Kenney](https://kenney.nl)'s Input Prompts
as button icons (CC0).

This is an unofficial fan project, not affiliated with Nintendo. Report problems as a
[GitHub issue](https://github.com/Producdevity/tww-linux-arm-port/issues) and attach `windwaker/log.txt` and
`windwaker/setup.log` from the run where it happened.

The port needs OpenGL ES 3.1 and glibc 2.30 or newer.

## Installation

1. Dump your own Wind Waker disc (USA, game ID `GZLE01`, revision 0) as `.iso`, `.gcm`, `.rvz` or `.wia`.
   Convert other formats (NKit, GCZ, CISO, WBFS) first, for example with Dolphin.
2. Install the port, then copy the disc image into `windwaker/gamefiles/`. Any filename works. The
   `windwaker` folder is in your ports folder, next to `The Wind Waker.sh`. On muOS it is
   `ports/windwaker` at the top of the card. With two cards, PortMaster uses the second one.
3. Start The Wind Waker from the Ports list. The first launch prepares the game files. This takes a few
   minutes and needs about 1.2 GB of free space. You can delete the disc image afterwards.

## Saves

Saves are `.gci` files in `windwaker/saves/USA/Card A`. Copy the folder to back them up. To move a save to
or from Dolphin, copy its `.gci` file between this folder and Dolphin's `GC/USA/Card A`.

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
| Menu (Guide) | Settings menu and performance overlay |

## Options

The Game page of the settings menu has:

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

## Troubleshooting

The game can pause for a moment the first time you visit an area, while it builds shaders.

## Compile

Source and build instructions:
[tww-linux-arm-port](https://github.com/Producdevity/tww-linux-arm-port) (GPL-3.0).
