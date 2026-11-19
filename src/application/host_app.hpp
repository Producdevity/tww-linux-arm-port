#pragma once

namespace tww::application {

// The console underneath the game: SDL window and OpenGL ES context, Starlet's renderer on the GPU
// thread, audio, controller sampling on this thread, and guest_main on the guest CPU. Returns the
// process status.
int run(int argc, char** argv, int (*guest_main)());

// The game's intended frames a second, reported whenever its pacing is read; the overlay colours
// its counter against it.
void report_target_fps(unsigned fps);

// The executable's GNU build ID, as fatal-signal reports print it.
const char* build_id();

}
