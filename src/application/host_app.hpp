#pragma once

namespace tww::application {

int run(int argc, char** argv, int (*guest_main)());

void report_target_fps(unsigned fps);

const char* build_id();

}
