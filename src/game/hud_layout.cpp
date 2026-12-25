// Places the HUD's buttons as on the handheld: A east, B south, X north, Y west, Z a trigger, R the right
// shoulder. Runs before dMeter_screenDataSet records the panes, so the meter's animations keep working.
#include "d/dolzel.h" // IWYU pragma: keep
#include "JSystem/J2DGraph/J2DPicture.h"
#include "JSystem/J2DGraph/J2DScreen.h"
#include "JSystem/JUtility/JUTTexture.h"
#include "game/player_options.hpp"
#include "tww_button_prompts.h"

namespace {

constexpr f32 button = 40.0f, a_button = 44.0f, inner = 32.0f, letter = 16.0f, rim_letter = 18.0f, label = 22.0f;
// The X, Y and Z letters sit on their button's lower rim.
constexpr f32 rim = 13.0f;

// A slot of the GameCube cluster in main_parts1.blo and its new place. The panes scale around its centre; the
// item counts keep their size.
struct Slot {
    f32 old_x, old_y, old_size, x, y, size;
    u32 panes[8];
};
constexpr Slot slots[] = {
    {541, 113, 56, 562, 100, a_button, {'cent', 'bawe', 'bat2', 'yum', 'yumk', 'a10', 'a01'}},      // A, east
    {501, 143, 40, 522, 140, button, {'baat', 'weit', 'witk'}},                                    // B, south
    {590, 116, 46, 522, 60, button, {'ba01', 'xitm', 'xitk', 'blx1', 'blx2', 'blx3', 'x10', 'x01'}}, // X, north
    {537, 64, 46, 482, 100, button, {'ba02', 'yitm', 'yitk', 'bly1', 'bly2', 'bly3', 'y10', 'y01'}}, // Y, west
    {589, 63, 46, 606, 66, button, {'zitm', 'zitk', 'blz1', 'blz2', 'blz3', 'z10', 'z01'}},        // Z, trigger
};
constexpr u32 counts[] = {'a10', 'a01', 'x10', 'x01', 'y10', 'y01', 'z10', 'z01'};

struct Place {
    u32 tag;
    f32 x, y, w, h;
};
constexpr Place places[] = {
    {'baa', 562, 100, letter, letter},
    {'baa2', 562, 100, 22, 22},
    {'bab', 522, 140, letter, letter},
    {'bax1', 522, 60 + rim, rim_letter, rim_letter},
    {'bay', 482, 100 + rim, rim_letter, rim_letter},
    // The grey buttons inside X's and Y's dark base.
    {'b001', 522, 60, inner, inner},
    {'b002', 482, 100, inner, inner},
    {'ba0r', 604, 24, 44, 36},
    {'bar1', 604, 24, label, label},
    {'baz', 606, 66, button, button},
    // A's action below its button, B's left of its button, R's left of the shoulder.
    {'bawp', 584, 136, 80, 24},
    {'bawd', 460, 142, 80, 24},
    {'basv', 542, 24, 80, 24},
};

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

void grey_button(J2DPane* pane, JUtility::TColor white) {
    J2DPicture* picture = static_cast<J2DPicture*>(pane);
    picture->changeTexture("ba_base_06.bti", 0);
    picture->setBlack(JUtility::TColor(0x00000000));
    picture->setWhite(white);
}

}

void tww_hud_layout(J2DScreen* screen) {
    const int layout = tww::options::button_layout;
    tww_prompt_hud_placed(layout);
    if (layout == tww::options::gamecube || !screen) return;
    for (const Slot& slot : slots) {
        const f32 scale = slot.size / slot.old_size;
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
    for (u32 tag : {'b001', 'b002'})
        if (J2DPane* pane = screen->search(tag)) grey_button(pane, JUtility::TColor(0xFFFFFFFF));
    // The Z base (ba_base_z.bti) carries its letter, so it becomes the grey button tinted purple, with the
    // letter as a child pane that moves and fades with it.
    J2DPicture* z = static_cast<J2DPicture*>(screen->search('baz'));
    if (!z || !z->getTexture(0)) return;
    const ResTIMG* z_texture = z->getTexture(0)->getTexInfo();
    grey_button(z, JUtility::TColor(0xC83CFFFF));
    const JGeometry::TBox2<f32> box(button / 2 - label / 2, button / 2 + rim - label / 2, button / 2 + label / 2,
                                    button / 2 + rim + label / 2);
    J2DPicture* z_letter = new J2DPicture('bzlt', box, z_texture, nullptr);
    const_cast<JSUTree<J2DPane>*>(z->getPaneTree())->appendChild(const_cast<JSUTree<J2DPane>*>(z_letter->getPaneTree()));
    // A pane computes its matrix only once it is in a tree.
    z_letter->move(box.i.x, box.i.y);
}
