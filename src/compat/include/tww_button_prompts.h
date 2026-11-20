// Button prompts (src/game/button_prompts.cpp): the game's button glyph textures drawn as another
// controller's icons. The game thread calls these.
#pragma once

#include "dolphin/gx/GXStruct.h"

struct ResTIMG;

enum {
    // The icon has its own colours: the picture's tint is skipped, unless it turns the whole
    // picture black (a drop shadow).
    TWW_PROMPT_OWN_COLOURS = 1,
    // A HUD letter the layout draws semi-transparent over its button; the icon is drawn opaque.
    TWW_PROMPT_HUD_LETTER = 2,
};

// `timg` was loaded under the texture name `name` ("font_00.bti").
void tww_prompt_note(const char* name, const ResTIMG* timg);
// The texture to draw in place of `timg` under the player's button layout, or NULL. *flags receives
// TWW_PROMPT_* for it.
GXTexObj* tww_prompt_texture(const ResTIMG* timg, unsigned* flags);
// The HUD's look hint (Always.arc camera_self.bti, the C stick pushed up beside an eye), which the
// map sets up when a stage loads: under another layout, a copy with the layout's right stick in the
// C stick's place; `timg` itself under the GameCube's.
const ResTIMG* tww_prompt_camera_hint(const ResTIMG* timg);

class J2DScreen;
// The HUD's button cluster (main_parts1.blo) just loaded: under another layout its panes move to that
// controller's face buttons (src/game/hud_layout.cpp). Called before the meter records the panes.
void tww_hud_layout(J2DScreen* main_parts1);
// The layout the HUD's panes were placed for (hud_layout.cpp tells button_prompts.cpp).
void tww_prompt_hud_placed(int layout);
