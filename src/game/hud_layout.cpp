// The HUD's button cluster for the Xbox, PlayStation and Nintendo button layouts: the four face
// buttons in a diamond with the trigger and the right shoulder above its right side, each slot on the
// physical button the port's controller mapping (application/host_app.cpp) gives it: A east, B
// south, X north, Y west, Z a trigger, R the right shoulder. The panes move as soon as d_meter.cpp
// loads main_parts1.blo, before dMeter_screenDataSet records them, so the meter's own animations and
// fades run around the new places. The bases are the game's own round button art, darkened as the
// GameCube cluster darkens X and Y; the letters are the layout's icons (button_prompts.cpp).
#include "d/dolzel.h" // IWYU pragma: keep
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "game/player_options.hpp"
#include "tww_button_prompts.h"

namespace {

constexpr f32 button = 38.0f, icon = 18.0f;
// Where the icons sit on the item buttons: their top-left, clear of the item counts at the bottom right.
constexpr f32 icon_dx = -10.0f, icon_dy = -10.0f;

// A slot of the GameCube cluster: its base's centre and size in main_parts1.blo, where its button
// sits in the diamond, and the panes that move with it, scaled to the new button around its centre.
// The item counts keep their size.
struct Slot {
    f32 old_x, old_y, old_size, x, y;
    u32 panes[8];
};
constexpr Slot slots[] = {
    {541, 113, 56, 560, 100, {'cent', 'bawe', 'bat2', 'yum', 'yumk', 'a10', 'a01'}},              // A, east
    {501, 143, 40, 520, 140, {'baat', 'weit', 'witk'}},                                            // B, south
    {590, 116, 46, 520, 60, {'ba01', 'xitm', 'xitk', 'blx1', 'blx2', 'blx3', 'x10', 'x01'}},       // X, north
    {537, 64, 46, 480, 100, {'ba02', 'yitm', 'yitk', 'bly1', 'bly2', 'bly3', 'y10', 'y01'}},       // Y, west
    {589, 63, 46, 600, 52, {'zitm', 'zitk', 'blz1', 'blz2', 'blz3', 'z10', 'z01'}},                // Z, trigger
};
constexpr u32 counts[] = {'a10', 'a01', 'x10', 'x01', 'y10', 'y01', 'z10', 'z01'};

struct Place {
    u32 tag;
    f32 x, y, w, h;
};
constexpr Place places[] = {
    // The icons: A's in the middle of its button, the item buttons' at their top-left.
    {'baa', 560, 100, 22, 22},
    {'baa2', 560, 100, 26, 26},
    {'bab', 520 + icon_dx, 140 + icon_dy, icon, icon},
    {'bax1', 520 + icon_dx, 60 + icon_dy, icon, icon},
    {'bay', 480 + icon_dx, 100 + icon_dy, icon, icon},
    {'bar1', 604, 18, 28, 28},
    // The Z button's base, which carries its icon (button_prompts.cpp's Z slot).
    {'baz', 600, 52, button, button},
    // The actions: A's below its button, B's left of its button, R's left of the shoulder.
    {'bawp', 582, 133, 80, 24},
    {'bawd', 458, 142, 80, 24},
    {'basv', 548, 18, 80, 24},
    // The kidney-shaped X and Y and the R trigger shape have no part in this layout.
    {'b001', 0, 0, 0, 0},
    {'b002', 0, 0, 0, 0},
    {'ba0r', 0, 0, 0, 0},
};
// Drawn over the item icons.
constexpr u32 on_top[] = {'bab', 'bax1', 'bay', 'baa', 'baa2'};

bool is_count(u32 tag) {
    for (u32 c : counts)
        if (c == tag) return true;
    return false;
}

void place(J2DPane* pane, f32 x, f32 y, f32 w, f32 h) {
    pane->rotate(0.0f);
    pane->resize(w, h);
    pane->move(x - w / 2, y - h / 2);
}

// A base drawn as the GameCube cluster draws X's and Y's: the round button art in black at alpha 100.
void darken(J2DPane* pane) {
    J2DPicture* picture = static_cast<J2DPicture*>(pane);
    picture->setBlack(JUtility::TColor(0x00000000));
    picture->setWhite(JUtility::TColor(0x000000FF));
    picture->setAlpha(100);
}

}

void tww_hud_layout(J2DScreen* screen) {
    const int layout = tww::options::button_layout();
    tww_prompt_hud_placed(layout);
    if (layout == tww::options::gamecube || !screen) return;
    for (const Slot& slot : slots) {
        const f32 scale = button / slot.old_size;
        for (u32 tag : slot.panes) {
            J2DPane* pane = tag ? screen->search(tag) : nullptr;
            if (!pane) continue;
            const JGeometry::TBox2<f32>& b = pane->getBounds();
            const f32 cx = (b.i.x + b.f.x) / 2, cy = (b.i.y + b.f.y) / 2;
            const f32 size = is_count(tag) ? 1.0f : scale;
            place(pane, slot.x + (cx - slot.old_x) * scale, slot.y + (cy - slot.old_y) * scale, b.getWidth() * size,
                  b.getHeight() * size);
        }
    }
    for (const Place& p : places)
        if (J2DPane* pane = screen->search(p.tag)) place(pane, p.x, p.y, p.w, p.h);
    if (J2DPane* a = screen->search('bawe')) {
        static_cast<J2DPicture*>(a)->changeTexture("ba_base_02.bti", 0);
        darken(a);
    }
    if (J2DPane* b = screen->search('baat')) darken(b);
    J2DPane* root = screen->search('ROOT');
    if (!root) return;
    JSUTree<J2DPane>* tree = const_cast<JSUTree<J2DPane>*>(root->getPaneTree());
    for (u32 tag : on_top)
        if (J2DPane* pane = screen->search(tag)) {
            JSUTree<J2DPane>* node = const_cast<JSUTree<J2DPane>*>(pane->getPaneTree());
            tree->removeChild(node);
            tree->appendChild(node);
        }
}
