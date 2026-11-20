#include "game/player_options.hpp"

#include <atomic>

namespace tww::options {
namespace {
std::atomic<bool> invert_x{false}, invert_y{false};
std::atomic<int> layout{gamecube};
}

void set_camera_invert_x(bool on) { invert_x.store(on, std::memory_order_relaxed); }
void set_camera_invert_y(bool on) { invert_y.store(on, std::memory_order_relaxed); }
bool camera_invert_x() { return invert_x.load(std::memory_order_relaxed); }
bool camera_invert_y() { return invert_y.load(std::memory_order_relaxed); }

void set_button_layout(int value) {
    layout.store(value >= 0 && value < button_layout_count ? value : gamecube, std::memory_order_relaxed);
}
int button_layout() { return layout.load(std::memory_order_relaxed); }

}
