// The player's options the game reads: the camera's C stick directions and the button icons. The
// settings menu sets them from any thread; the game thread reads them.
#pragma once

namespace tww::options {

enum ButtonLayout { gamecube, xbox, playstation, nintendo, button_layout_count };

// Off: the right stick turns the view the way modern games do (right turns right, up looks up).
// On: that axis turns the other way.
void set_camera_invert_x(bool on);
void set_camera_invert_y(bool on);
bool camera_invert_x();
bool camera_invert_y();

void set_button_layout(int layout);
int button_layout();

}
