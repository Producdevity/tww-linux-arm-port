#pragma once

#include <string>

namespace tww::platform {

// Fills the data arrays that the game's code keeps in main.dol and its RELs. Call before the game's main().
// Throws when a file is missing or its SHA-1 differs.
void load_assets(const std::string& gamedata);

}
