// Called on the game thread.
#pragma once

#include "dolphin/gx/GXStruct.h"

struct ResTIMG;

enum {
    // The picture's tint is skipped, unless it turns the whole picture black (a drop shadow).
    TWW_PROMPT_OWN_COLOURS = 1,
};

// `timg` was loaded as the texture `name` ("font_00.bti").
void tww_prompt_note(const char* name, const ResTIMG* timg);
// The texture to draw in place of `timg`, or NULL. *flags receives TWW_PROMPT_*.
GXTexObj* tww_prompt_texture(const ResTIMG* timg, unsigned* flags);
// Always.arc camera_self.bti, which the map sets up when a stage loads: a copy with the layout's right stick,
// or `timg` itself for the GameCube's.
const ResTIMG* tww_prompt_camera_hint(const ResTIMG* timg);

class J2DScreen;
// main_parts1.blo just loaded. Call before the meter records the panes.
void tww_hud_layout(J2DScreen* main_parts1);
// The layout the HUD's panes were placed for.
void tww_prompt_hud_placed(int layout);
