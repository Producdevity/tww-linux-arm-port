// The Wind Waker executable: the host application running the game's main().
#include "application/host_app.hpp"

#include <cstdio>
#include <cstdlib>
#include <exception>

int tww_game_main(int argc, char* argv[]);
extern const char tww_port_version[];

namespace {
int guest_main() {
    static char name[] = "windwaker";
    static char* argv[] = {name, nullptr};
    return tww_game_main(1, argv);
}
}

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 0);
    std::printf("The Wind Waker port %s, build %s\n", tww_port_version, tww::application::build_id());
    int status = 0;
    try {
        status = tww::application::run(argc, argv, guest_main);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "windwaker: %s\n", error.what());
        status = 1;
    }
    // The game's static objects point into its arena; the console never destroys them, so neither
    // does this process.
    std::fflush(nullptr);
    std::_Exit(status);
}
