#pragma once

namespace tww::game {

// Routes the game's operator new to its current JKRHeap (Starlet's global operators dispatch).
void install_game_heap();

}
