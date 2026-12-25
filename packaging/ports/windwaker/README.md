# The Legend of Zelda: The Wind Waker

A native port of The Legend of Zelda: The Wind Waker, built from the game's decompilation
([zeldaret/tww](https://github.com/zeldaret/tww) and [snrubrm/tww](https://github.com/snrubrm/tww),
CC0) with the native build changes of [SwitchWaker](https://github.com/centollOS/SwitchWaker)
(MIT). The game runs on [Starlet](https://github.com/Producdevity/starlet) (GPL-3.0). This project
is not affiliated with Nintendo.

No game data is included. You need your own copy of the game.

## Installation

1. Dump your own disc (USA, game ID `GZLE01`, revision 0) and keep it as `.iso`, `.gcm`, `.rvz` or
   `.wia`. Other formats (NKit, GCZ, CISO, WBFS) need converting first, for example with Dolphin.
2. Install the port, then copy the disc image into `windwaker/gamefiles/`. The `windwaker` folder
   sits in your ports folder, next to the `The Wind Waker.sh` launcher. On muOS it is
   `ports/windwaker` at the top of the card, while the launcher is in `ROMS/Ports`, and with two
   cards PortMaster uses the second one. Any filename works.
3. Launch The Wind Waker from the Ports list. The first launch extracts the game files on the
   device, which takes a few minutes and needs about 1.2 GB of free space. You can delete the disc
   image afterwards.

## Saves

The memory card is the folder `windwaker/saves/USA/Card A`, laid out like Dolphin's GCI folder:
each save file is one `.gci` file. Back it up by copying the folder. To move saves between Dolphin
and the port, copy the `.gci` files between Dolphin's `GC/USA/Card A` folder and this one.

## Troubleshooting

`windwaker/log.txt` describes the last launch, including the reason when the game stops;
`windwaker/setup.log` describes the first-launch setup. Include them when you report a problem.

## Controls

Buttons follow the Nintendo layout: A is the right face button, B the bottom, X the top and Y the
left.

| Button | GameCube control |
|--|--|
| A, B, X, Y | A, B, X, Y (Nintendo layout) |
| L1 / R1 | L / R |
| L2 / R2 | Z |
| Left stick | Control stick |
| Right stick | C stick |
| D-pad | D-pad |
| Start | Start |
| Select + Start | Exit and save the memory card |

## Options

Press Menu (the Guide button) to open the settings menu. Its Game tab has:

- **Invert camera X** and **Invert camera Y**: the view follows the right stick, also in first person
  and while aiming. Turn an axis on for the GameCube's direction.
- **Invert aiming Y**: the left stick aims the other way up and down in first-person views.
- **Button icons**: GameCube, Xbox, PlayStation or Nintendo. Choose the one printed on your
  device. Messages, menus and the HUD then show your buttons, and the HUD places each action where its
  button is. The HUD changes when the next area loads.
- **Fast text**: messages appear at once. Hold B to skip through them.
- **Skip song replays**: songs take effect without being played again.
- **Faster actions**: quicker climbing, crawling, block pushing and grappling hook.
- **Swift sail**: the boat sails twice as fast, with the wind always behind it.

## Notes

- Requires OpenGL ES 3.1 and glibc 2.30 or newer.
- The first visit to a place builds its shaders; a short pause can happen then.

## Thanks

- The zeldaret/tww decompilation and snrubrm's fork (CC0).
- SwitchWaker (MIT) by Pulpparty, depende3000 and its contributors.
- Starlet (GPL-3.0). RVZ decompression: zstd (BSD).
- Button icons: [Kenney](https://kenney.nl)'s Input Prompts (CC0).
