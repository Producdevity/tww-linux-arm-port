#include "setup/prepare.hpp"

#ifndef TWW_GZLE01_DOL_SHA1
#error "TWW_GZLE01_DOL_SHA1 must name the decompilation's main.dol SHA-1"
#endif

namespace tww::setup {

starlet::disc::Game supported_game(const starlet::disc::Manifest* manifest) {
    return {"The Legend of Zelda: The Wind Waker (USA)", {{"GZLE01", 0, 0, TWW_GZLE01_DOL_SHA1, manifest}}};
}

} // namespace tww::setup
