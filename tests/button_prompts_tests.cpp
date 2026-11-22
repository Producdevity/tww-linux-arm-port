// Button prompt glyphs (src/game/button_prompts.cpp): which icon each glyph name draws as under each
// layout, its flags, and textures whose memory changed.
#include "dolphin/gx/GX.h"
#include "game/player_options.hpp"
#include "tww_button_prompts.h"

#include <cstdio>
#include <cstring>

struct ResTIMG {
    unsigned char bytes[96];
};

namespace {

int failures = 0;
void check(bool ok, const char* what) {
    if (!ok) {
        std::fprintf(stderr, "FAIL: %s\n", what);
        ++failures;
    }
}

struct Texture {
    const unsigned char* data;
    unsigned width, height;
    bool mipmap;
};
Texture texture(const GXTexObj* obj) {
    Texture t{};
    std::memcpy(&t.data, obj->dummy, sizeof t.data);
    t.width = obj->dummy[2];
    t.height = obj->dummy[3];
    t.mipmap = obj->dummy[4] != 0;
    return t;
}

struct Rgba {
    unsigned r, g, b, a;
};
// GX_TF_RGBA8: 4x4 tiles, AR pairs then GB pairs.
Rgba pixel(const Texture& t, unsigned x, unsigned y) {
    const unsigned char* tile = t.data + ((y / 4) * (t.width / 4) + x / 4) * 64;
    const unsigned i = (y % 4) * 4 + x % 4;
    return {tile[2 * i + 1], tile[32 + 2 * i], tile[33 + 2 * i], tile[2 * i]};
}

ResTIMG timg(unsigned char seed) {
    ResTIMG t;
    for (unsigned i = 0; i < sizeof t.bytes; ++i) t.bytes[i] = static_cast<unsigned char>(seed + i);
    return t;
}

}

extern "C" void GXInitTexObj(GXTexObj* obj, void* image, u16 width, u16 height, GXTexFmt, GXTexWrapMode, GXTexWrapMode,
                             GXBool mipmap) {
    std::memset(obj, 0, sizeof *obj);
    std::memcpy(obj->dummy, &image, sizeof image);
    obj->dummy[2] = width;
    obj->dummy[3] = height;
    obj->dummy[4] = mipmap;
}
extern "C" void GXInitTexObjLOD(GXTexObj*, GXTexFilter, GXTexFilter, f32, f32, f32, GXBool, GXBool, GXAnisotropy) {}

int main() {
    ResTIMG a = timg(1), b_letter = timg(2), stick = timg(3), z = timg(4), other = timg(5);
    tww_prompt_note("font_00.bti", &a);
    tww_prompt_note("ba_b.bti", &b_letter);
    tww_prompt_note("font_07_01.bti", &stick);
    tww_prompt_note("ba_base_z.bti", &z);
    tww_prompt_note("rupy.bti", &other);

    unsigned flags = 0;
    check(!tww_prompt_texture(&a, &flags), "the GameCube layout replaces nothing");

    tww::options::set_button_layout(tww::options::xbox);
    GXTexObj* obj = tww_prompt_texture(&a, &flags);
    check(obj != nullptr, "Xbox: the A glyph is replaced");
    if (obj) {
        const Texture t = texture(obj);
        check(t.width == 64 && t.height == 64 && t.mipmap, "Xbox: icons are 64x64 with mipmaps");
        const Rgba ring = pixel(t, 10, 32);
        check(ring.a == 255 && ring.r > 200 && ring.g < 120, "Xbox: GameCube A (east) shows the red B");
    }
    check(flags == TWW_PROMPT_OWN_COLOURS, "message glyphs draw in their own colours");
    check(!tww_prompt_texture(&other, nullptr), "other textures are not replaced");

    flags = 99;
    if (GXTexObj* letter = tww_prompt_texture(&b_letter, &flags)) {
        const Texture t = texture(letter);
        unsigned white = 0, dark = 0;
        for (unsigned y = 0; y < t.height; ++y)
            for (unsigned x = 0; x < t.width; ++x) {
                const Rgba p = pixel(t, x, y);
                white += p.a == 255 && p.r == 255 && p.g == 255 && p.b == 255;
                dark += p.a > 100 && p.r < 60;
            }
        check(white > 300 && dark > 100, "HUD letters are white with a dark edge");
        check(pixel(t, 0, 0).a == 0, "HUD letters have no button around them");
    } else {
        check(false, "Xbox: the HUD's B letter is replaced");
    }
    check(flags == 0, "HUD letters take the game's tint");
    tww_prompt_hud_placed(tww::options::gamecube);
    check(!tww_prompt_texture(&z, nullptr), "the GameCube cluster keeps its Z button");
    tww_prompt_hud_placed(tww::options::xbox);
    if (GXTexObj* zobj = tww_prompt_texture(&z, nullptr)) {
        const Texture t = texture(zobj);
        check(t.width == 64 && t.height == 64, "the modern HUD's Z letter is a 64x64 texture");
        check(pixel(t, 0, 0).a == 0 && pixel(t, 63, 63).a == 0, "the Z letter has no button around it");
    } else {
        check(false, "the modern HUD's Z letter is replaced");
    }
    tww::options::set_button_layout(tww::options::gamecube);
    check(tww_prompt_texture(&z, nullptr) != nullptr, "the Z letter stays until the HUD is placed again");
    check(!tww_prompt_texture(&a, nullptr), "the letters follow the option at once");
    tww::options::set_button_layout(tww::options::xbox);

    GXTexObj* xbox_stick = tww_prompt_texture(&stick, &flags);
    check(xbox_stick && flags == 0, "turned sticks keep the game's tint");

    tww::options::set_button_layout(tww::options::nintendo);
    if (GXTexObj* n = tww_prompt_texture(&a, nullptr)) {
        const Rgba ring = pixel(texture(n), 10, 32);
        check(ring.r > 230 && ring.g > 230 && ring.b > 230, "Nintendo: GameCube A shows the white A");
    } else {
        check(false, "Nintendo: the A glyph is replaced");
    }
    check(tww_prompt_texture(&stick, nullptr) == xbox_stick, "turned sticks are the same in every layout");

    tww::options::set_button_layout(tww::options::playstation);
    if (GXTexObj* p = tww_prompt_texture(&a, nullptr)) {
        const Rgba ring = pixel(texture(p), 10, 32);
        check(ring.r > 200 && ring.b < 160, "PlayStation: GameCube A shows the circle");
    } else {
        check(false, "PlayStation: the A glyph is replaced");
    }

    a.bytes[40] ^= 0xFF;
    check(!tww_prompt_texture(&a, nullptr), "a texture whose memory changed is not replaced");
    a.bytes[40] ^= 0xFF;
    check(!tww_prompt_texture(&a, nullptr), "and stays forgotten");
    tww_prompt_note("font_00.bti", &a);
    check(tww_prompt_texture(&a, nullptr) != nullptr, "until it is loaded under its name again");
    tww_prompt_note("heart.bti", &a);
    check(!tww_prompt_texture(&a, nullptr), "the address reused by another texture is not replaced");

    // A camera_self.bti-shaped texture: 128x32 C8, an RGB5A3 palette of one opaque white colour.
    static unsigned char hint[0x20 + 128 * 32 + 32];
    hint[0] = GX_TF_C8;
    hint[2] = 0, hint[3] = 128, hint[5] = 32;
    hint[8] = 1, hint[9] = 2, hint[11] = 1;
    hint[0x0E] = (0x20 + 128 * 32) >> 8;
    hint[0x0F] = (0x20 + 128 * 32) & 0xFF;
    hint[0x1F] = 0x20;
    hint[0x20 + 128 * 32] = 0xFF, hint[0x20 + 128 * 32 + 1] = 0xFF;
    const ResTIMG* original = reinterpret_cast<const ResTIMG*>(hint);
    tww::options::set_button_layout(tww::options::gamecube);
    check(tww_prompt_camera_hint(original) == original, "the GameCube layout keeps the look hint");
    tww::options::set_button_layout(tww::options::xbox);
    const unsigned char* copy = reinterpret_cast<const unsigned char*>(tww_prompt_camera_hint(original));
    if (copy && copy != hint) {
        const Texture t{copy + 0x20, 128, 32, false};
        check(copy[0] == GX_TF_RGBA8 && copy[8] == 0 && copy[0x1F] == 0x20, "the copy is an RGBA8 texture after its header");
        const Rgba eye = pixel(t, 80, 10), left = pixel(t, 3, 10);
        unsigned stick_texels = 0;
        for (unsigned y = 0; y < 26; ++y)
            for (unsigned x = 27; x < 53; ++x) stick_texels += pixel(t, x, y).a >= 128;
        check(eye.a == 255 && eye.r == 255 && eye.g == 255, "the copy keeps the eye from the game's texture");
        check(left.a == 0, "the C stick's half is cleared");
        check(stick_texels > 100, "the right stick is drawn in the C stick's place");
    } else {
        check(false, "another layout copies the look hint");
    }

    tww::options::set_button_layout(99);
    check(tww::options::button_layout() == tww::options::gamecube, "an unknown layout is the GameCube's");

    if (failures == 0) std::printf("button prompts: ok\n");
    return failures == 0 ? 0 : 1;
}
