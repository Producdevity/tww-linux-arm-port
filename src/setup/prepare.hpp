#pragma once

#include "starlet/disc/install.hpp"

namespace tww::setup {

// The Legend of Zelda: The Wind Waker (USA): GZLE01 disc 0 revision 0, with the main.dol SHA-1 the
// decompilation records. With a manifest, the extracted gamedata files must match it.
starlet::disc::Game supported_game(const starlet::disc::Manifest* manifest);

} // namespace tww::setup
