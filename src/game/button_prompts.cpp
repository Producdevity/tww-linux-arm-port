// Button prompts: with an Xbox, PlayStation or Nintendo button layout chosen, the game's GameCube
// button glyphs draw as Kenney's icons (third_party/kenney-input-prompts) of the buttons that drive
// them. Glyphs are known by the texture names the game loads them under (tww_prompt_note, from the
// screen layouts and J2DPicture's name lookups); the 2D renderer asks for the replacement each time
// it loads a texture (tww_prompt_texture). The game's own data stays as it is.
#include "tww_button_prompts.h"

#include "dolphin/gx/GX.h"
#include "game/player_options.hpp"

#include <cstring>

namespace {

struct Icon {
    const unsigned char* data;
    unsigned short width, height;
    unsigned char levels;
};
enum Slot {
    slot_a, slot_b, slot_x, slot_y, slot_l, slot_r, slot_z, slot_start, slot_stick_l, slot_stick_r, slot_stick_r_down,
    slot_stick_r_up, slot_letter_a, slot_letter_b, slot_letter_x, slot_letter_y, slot_letter_r, slot_letter_z, slot_count
};
enum Shared { shared_stick, shared_stick_tilt_left, shared_count };

#include "prompt_icons.inc"

static_assert(sizeof layout_icons / sizeof layout_icons[0] == tww::options::button_layout_count - 1);
static_assert(sizeof shared_icons / sizeof shared_icons[0] == shared_count);

struct Glyph {
    const char* name;
    signed char slot, shared;
    unsigned char flags;
};
constexpr unsigned char own = TWW_PROMPT_OWN_COLOURS;
constexpr Glyph glyphs[] = {
    // Messages and menus (fopMsgM_buttonTex). font_12 is the flashing A.
    {"font_00.bti", slot_a, -1, own},
    {"font_01.bti", slot_b, -1, own},
    {"font_02.bti", slot_x, -1, own},
    {"font_03.bti", slot_y, -1, own},
    {"font_04.bti", slot_l, -1, own},
    {"font_05.bti", slot_r, -1, own},
    {"font_06.bti", slot_z, -1, own},
    {"font_11.bti", slot_start, -1, own},
    {"font_12.bti", slot_a, -1, own},
    // The control stick's message icons spin or turn to point the way to push: letterless, in the
    // game's tint, so no letter reads upside down.
    {"font_07_01.bti", -1, shared_stick, 0},
    {"font_07_02.bti", -1, shared_stick_tilt_left, 0},
    // The C stick: the HUD's look hint and messages draw it upright; only the telescope and Picto Box
    // zoom hint turns it over.
    {"font_09.bti", slot_stick_r, -1, own},
    {"font_09_02.bti", slot_stick_r_down, -1, own},
    // The HUD's button letters (main_parts1.blo), white letters in the game's tint as the GameCube's,
    // and the sticks drawn upright. The Z button's base carries its letter: the modern layouts draw
    // their Z letter with it over the game's round button (hud_layout.cpp).
    {"ba_a.bti", slot_letter_a, -1, 0},
    {"ba_b.bti", slot_letter_b, -1, 0},
    {"ba_x.bti", slot_letter_x, -1, 0},
    {"ba_y.bti", slot_letter_y, -1, 0},
    {"ba_r.bti", slot_letter_r, -1, 0},
    {"ba_s.bti", slot_start, -1, own},
    {"ba_base_z.bti", slot_letter_z, -1, 0},
    {"con_stick.bti", slot_stick_l, -1, own},
    {"c_stick.bti", slot_stick_r, -1, own},
};
constexpr int glyph_count = sizeof glyphs / sizeof glyphs[0];

// A texture seen under a glyph's name. Archives come and go, so a texture is only replaced while
// the bytes at its address are still the ones it was noted with.
constexpr unsigned fingerprint_bytes = 64;
struct Entry {
    const ResTIMG* timg;
    unsigned char fingerprint[fingerprint_bytes];
    unsigned char glyph;
};
constexpr int max_entries = 64;
Entry entries[max_entries];
int entry_count = 0, next_reused = 0;

GXTexObj layout_objects[tww::options::button_layout_count - 1][slot_count];
// The layout the HUD's panes were placed for when it loaded (tww_hud_layout), which the Z letter
// follows until the next load; GameCube when it has the console's cluster.
int hud_layout = tww::options::gamecube;
GXTexObj shared_objects[shared_count];
bool objects_ready = false;

void init_object(GXTexObj& object, const Icon& icon) {
    GXInitTexObj(&object, const_cast<unsigned char*>(icon.data), icon.width, icon.height, GX_TF_RGBA8, GX_CLAMP,
                 GX_CLAMP, icon.levels > 1 ? GX_TRUE : GX_FALSE);
    GXInitTexObjLOD(&object, GX_LIN_MIP_LIN, GX_LINEAR, 0.0f, float(icon.levels - 1), 0.0f, GX_FALSE, GX_FALSE,
                    GX_ANISO_1);
}

void init_objects() {
    for (int layout = 0; layout < tww::options::button_layout_count - 1; ++layout)
        for (int slot = 0; slot < slot_count; ++slot) init_object(layout_objects[layout][slot], layout_icons[layout][slot]);
    for (int i = 0; i < shared_count; ++i) init_object(shared_objects[i], shared_icons[i]);
    objects_ready = true;
}

int find_glyph(const char* name) {
    if (name[0] != 'f' && name[0] != 'b' && name[0] != 'c') return -1;
    for (int i = 0; i < glyph_count; ++i)
        if (std::strcmp(name, glyphs[i].name) == 0) return i;
    return -1;
}

Entry* find_entry(const ResTIMG* timg) {
    for (int i = 0; i < entry_count; ++i)
        if (entries[i].timg == timg) return &entries[i];
    return nullptr;
}

void forget(Entry* entry) { *entry = entries[--entry_count]; }

}

void tww_prompt_note(const char* name, const ResTIMG* timg) {
    if (!name || !timg) return;
    const int glyph = find_glyph(name);
    Entry* entry = find_entry(timg);
    if (glyph < 0) {
        if (entry) forget(entry);
        return;
    }
    if (!entry) {
        if (entry_count < max_entries) {
            entry = &entries[entry_count++];
        } else {
            entry = &entries[next_reused];
            next_reused = (next_reused + 1) % max_entries;
        }
    }
    entry->timg = timg;
    entry->glyph = static_cast<unsigned char>(glyph);
    std::memcpy(entry->fingerprint, timg, fingerprint_bytes);
}

GXTexObj* tww_prompt_texture(const ResTIMG* timg, unsigned* flags) {
    const int layout = tww::options::button_layout();
    if ((layout == tww::options::gamecube && hud_layout == tww::options::gamecube) || entry_count == 0) return nullptr;
    Entry* entry = find_entry(timg);
    if (!entry) return nullptr;
    if (std::memcmp(entry->fingerprint, timg, fingerprint_bytes) != 0) {
        forget(entry);
        return nullptr;
    }
    const Glyph& glyph = glyphs[entry->glyph];
    const int drawn = glyph.slot == slot_letter_z ? hud_layout : layout;
    if (drawn == tww::options::gamecube) return nullptr;
    if (!objects_ready) init_objects();
    if (flags) *flags = glyph.flags;
    return glyph.slot >= 0 ? &layout_objects[drawn - 1][glyph.slot] : &shared_objects[glyph.shared];
}

namespace {

// The look hint's copy: a ResTIMG header, then GX_TF_RGBA8 texels at image offset 0x20.
constexpr unsigned hint_width = 128, hint_height = 32, hint_header = 0x20;
alignas(32) unsigned char hint_copy[hint_header + hint_width * hint_height * 4];
// camera_self.bti draws the C stick in columns 27-52 and rows 0-24, the eye from column 55.
constexpr unsigned hint_stick_end = 54, hint_stick_x = 27, hint_stick_size = 26;

struct Rgba {
    unsigned char r, g, b, a;
};

unsigned be16(const unsigned char* p) { return unsigned(p[0]) << 8 | p[1]; }
unsigned be32(const unsigned char* p) { return unsigned(p[0]) << 24 | unsigned(p[1]) << 16 | unsigned(p[2]) << 8 | p[3]; }

Rgba palette_colour(unsigned format, unsigned v) {
    const auto c = [](unsigned x) { return static_cast<unsigned char>(x); };
    if (format == 0) return {c(v & 0xFF), c(v & 0xFF), c(v & 0xFF), c(v >> 8)};
    if (format == 1) return {c((v >> 11 & 31) * 255 / 31), c((v >> 5 & 63) * 255 / 63), c((v & 31) * 255 / 31), 255};
    if (v & 0x8000) return {c((v >> 10 & 31) * 255 / 31), c((v >> 5 & 31) * 255 / 31), c((v & 31) * 255 / 31), 255};
    return {c((v >> 8 & 15) * 17), c((v >> 4 & 15) * 17), c((v & 15) * 17), c((v >> 12 & 7) * 255 / 7)};
}

// Texel (x, y) of GX_TF_RGBA8 tiles: 4x4 blocks of AR pairs, then GB pairs.
unsigned char* rgba8_texel(unsigned char* tiles, unsigned width, unsigned x, unsigned y) {
    return tiles + ((y / 4) * (width / 4) + x / 4) * 64 + ((y % 4) * 4 + x % 4) * 2;
}
Rgba get(const unsigned char* tiles, unsigned width, unsigned x, unsigned y) {
    const unsigned char* t = rgba8_texel(const_cast<unsigned char*>(tiles), width, x, y);
    return {t[1], t[32], t[33], t[0]};
}
void put(unsigned char* tiles, unsigned width, unsigned x, unsigned y, Rgba c) {
    unsigned char* t = rgba8_texel(tiles, width, x, y);
    t[0] = c.a;
    t[1] = c.r;
    t[32] = c.g;
    t[33] = c.b;
}

// Bilinear sample of a square RGBA8 image of side `size` at texel coordinates (u, v).
Rgba sample(const unsigned char* tiles, unsigned size, float u, float v) {
    const float x = u - 0.5f, y = v - 0.5f;
    const int x0 = int(x < 0 ? x - 1 : x), y0 = int(y < 0 ? y - 1 : y);
    const float fx = x - float(x0), fy = y - float(y0);
    float acc[4] = {};
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 2; ++i) {
            const int sx = x0 + i, sy = y0 + j;
            if (sx < 0 || sy < 0 || sx >= int(size) || sy >= int(size)) continue;
            const float w = (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
            const Rgba c = get(tiles, size, unsigned(sx), unsigned(sy));
            const float a = c.a / 255.0f;
            acc[0] += c.r * a * w;
            acc[1] += c.g * a * w;
            acc[2] += c.b * a * w;
            acc[3] += c.a * w;
        }
    if (acc[3] <= 0) return {};
    const float a = acc[3] / 255.0f;
    const auto c = [](float v) { return static_cast<unsigned char>(v > 255 ? 255 : v + 0.5f); };
    return {c(acc[0] / a), c(acc[1] / a), c(acc[2] / a), c(acc[3])};
}

}

const ResTIMG* tww_prompt_camera_hint(const ResTIMG* timg) {
    const int layout = tww::options::button_layout();
    const auto* src = reinterpret_cast<const unsigned char*>(timg);
    if (layout == tww::options::gamecube || !timg || src[0] != GX_TF_C8 || src[8] == 0 ||
        be16(src + 2) != hint_width || be16(src + 4) != hint_height)
        return timg;
    const unsigned char* indices = src + be32(src + 0x1C);
    const unsigned char* palette = src + be32(src + 0x0C);
    const unsigned colours = be16(src + 10), palette_format = src[9];
    unsigned char* tiles = hint_copy + hint_header;
    // GX_TF_C8: 8x4 blocks of palette indices.
    for (unsigned y = 0; y < hint_height; ++y)
        for (unsigned x = 0; x < hint_width; ++x) {
            const unsigned index = indices[((y / 4) * (hint_width / 8) + x / 8) * 32 + (y % 4) * 8 + x % 8];
            Rgba c{};
            if (x >= hint_stick_end && index < colours) c = palette_colour(palette_format, be16(palette + 2 * index));
            put(tiles, hint_width, x, y, c);
        }
    // The layout's right stick pushed up, from the icon's 32x32 mip level.
    const Icon& icon = layout_icons[layout - 1][slot_stick_r_up];
    const unsigned char* level1 = icon.data + icon.width * icon.height * 4;
    const float scale = 32.0f / hint_stick_size;
    for (unsigned y = 0; y < hint_stick_size; ++y)
        for (unsigned x = 0; x < hint_stick_size; ++x)
            put(tiles, hint_width, hint_stick_x + x, y, sample(level1, 32, (x + 0.5f) * scale, (y + 0.5f) * scale));
    // The original header with the format, palette and image offset of the copy (big-endian).
    std::memcpy(hint_copy, src, hint_header);
    hint_copy[0] = GX_TF_RGBA8;
    std::memset(hint_copy + 8, 0, 8);
    hint_copy[0x1C] = hint_copy[0x1D] = hint_copy[0x1E] = 0;
    hint_copy[0x1F] = hint_header;
    return reinterpret_cast<const ResTIMG*>(hint_copy);
}

void tww_prompt_hud_placed(int layout) { hud_layout = layout; }
