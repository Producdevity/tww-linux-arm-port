#pragma once

#include <string>

namespace tww::platform {

// Reads the game's data arrays from gamedata/sys/main.dol and the RELs, checks each file's SHA-1
// against the decompilation's, and fills the arrays. Call before the game's main(); throws when
// the files are missing or another revision.
void load_assets(const std::string& gamedata);

}
