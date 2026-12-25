#pragma once

namespace tww::application {

// Runs guest_main on the guest CPU and returns the process status.
int run(int argc, char** argv, int (*guest_main)());

// The frame rate the game aims for, for the overlay's counter.
void report_target_fps(unsigned fps);

const char* build_id();

}
