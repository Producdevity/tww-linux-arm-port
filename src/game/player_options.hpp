// The player's options the game reads: the camera's C stick directions and the button icons. The
// settings menu sets them from any thread; the game thread reads them.
#pragma once

#include <atomic>

namespace tww::options {

enum ButtonLayout { gamecube, xbox, playstation, nintendo, button_layout_count };

// Off: the right stick turns the view the way modern games do (right turns right, up looks up).
// On: that axis turns the other way.
inline std::atomic<bool> camera_invert_x{false}, camera_invert_y{false};

inline std::atomic<int> button_layout{gamecube};

}
