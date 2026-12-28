#!/usr/bin/env python3
"""Converts the Kenney input prompt icons (third_party/kenney-input-prompts, CC0) into the GX
textures src/game/button_prompts.cpp draws in place of the game's button glyphs: RGBA8 tiles with
mipmaps, written as a C++ include. --preview also writes the textures as one PNG sheet."""

import argparse
import math
import os
import struct
import sys
import zlib

# The button that drives each GameCube button in src/application/host_app.cpp, in the order of
# button_prompts.cpp's Slot.
SLOTS = ("a", "b", "x", "y", "l", "r", "z", "start", "stick_l", "stick_r", "stick_r_down", "stick_r_up")
LAYOUTS = (
    (
        "xbox",
        (
            "xbox_button_color_b",
            "xbox_button_color_a",
            "xbox_button_color_y",
            "xbox_button_color_x",
            "xbox_lb",
            "xbox_rb",
            "xbox_rt",
            "xbox_button_menu",
            "xbox_stick_l",
            "xbox_stick_r",
            "xbox_stick_r_down",
            "xbox_stick_r_up",
        ),
    ),
    (
        "playstation",
        (
            "playstation_button_color_circle",
            "playstation_button_color_cross",
            "playstation_button_color_triangle",
            "playstation_button_color_square",
            "playstation_trigger_l1",
            "playstation_trigger_r1",
            "playstation_trigger_r2",
            "playstation5_button_options",
            "playstation_stick_l",
            "playstation_stick_r",
            "playstation_stick_r_down",
            "playstation_stick_r_up",
        ),
    ),
    (
        "nintendo",
        (
            "switch_button_a",
            "switch_button_b",
            "switch_button_x",
            "switch_button_y",
            "switch_button_l",
            "switch_button_r",
            "switch_button_zr",
            "switch_button_plus",
            "switch_stick_l",
            "switch_stick_r",
            "switch_stick_r_down",
            "switch_stick_r_up",
        ),
    ),
)
# The game turns these, so they carry no letter. The order of button_prompts.cpp's Shared.
SHARED = ("generic_stick", "generic_stick_left")

ICON = 64  # 64x64 with mipmaps down to 8x8
ICON_MARGIN = 2
# The HUD's letters, like the GameCube's: white italics with a dark edge. Kenney's icons cut the letter out of
# the button, so it is the enclosed transparent part.
LETTERS = ("a", "b", "x", "y", "r", "z")
LETTER_SHEAR = 0.2  # the GameCube letters' slant
LETTER_FACE = 46.0  # the face buttons' letter height in the 64x64 texture
LETTER_WIDTH = 56.0  # the widest label (RT, R2, ZR)
LETTER_EDGE = 3.0
LETTER_EDGE_ALPHA = 0.85


def read_png(path):
    data = open(path, "rb").read()
    if data[:8] != b"\x89PNG\r\n\x1a\n":
        raise ValueError(f"{path}: not a PNG")
    pos, idat, palette, alpha = 8, b"", None, None
    while pos < len(data):
        length, kind = struct.unpack(">I4s", data[pos : pos + 8])
        body = data[pos + 8 : pos + 8 + length]
        pos += 12 + length
        if kind == b"IHDR":
            width, height, depth, color, _, _, interlace = struct.unpack(">IIBBBBB", body)
        elif kind == b"PLTE":
            palette = [tuple(body[i : i + 3]) for i in range(0, len(body), 3)]
        elif kind == b"tRNS":
            alpha = body
        elif kind == b"IDAT":
            idat += body
    channels = {2: 3, 3: 1, 6: 4}.get(color)
    if depth != 8 or channels is None or interlace:
        raise ValueError(f"{path}: unsupported PNG (depth {depth}, color type {color}, interlace {interlace})")
    raw = zlib.decompress(idat)
    stride = width * channels
    rows, previous, pos = [], bytearray(stride), 0
    for _ in range(height):
        kind, line = raw[pos], bytearray(raw[pos + 1 : pos + 1 + stride])
        pos += 1 + stride
        for i in range(stride):
            left = line[i - channels] if i >= channels else 0
            up = previous[i]
            corner = previous[i - channels] if i >= channels else 0
            if kind == 1:
                line[i] = (line[i] + left) & 255
            elif kind == 2:
                line[i] = (line[i] + up) & 255
            elif kind == 3:
                line[i] = (line[i] + (left + up) // 2) & 255
            elif kind == 4:
                p = left + up - corner
                pa, pb, pc = abs(p - left), abs(p - up), abs(p - corner)
                line[i] = (line[i] + (left if pa <= pb and pa <= pc else up if pb <= pc else corner)) & 255
        rows.append(line)
        previous = line
    pixels = []
    for line in rows:
        for x in range(width):
            if color == 3:
                index = line[x]
                r, g, b = palette[index]
                a = alpha[index] if alpha and index < len(alpha) else 255
            elif color == 2:
                r, g, b = line[3 * x : 3 * x + 3]
                a = 255
            else:
                r, g, b, a = line[4 * x : 4 * x + 4]
            pixels.append((r * a / 255.0, g * a / 255.0, b * a / 255.0, float(a)))
    return width, height, pixels


def bounds(width, height, pixels):
    xs = [i % width for i, p in enumerate(pixels) if p[3] > 0]
    ys = [i // width for i, p in enumerate(pixels) if p[3] > 0]
    return min(xs), min(ys), max(xs) + 1, max(ys) + 1


def coverage(start, end):
    """Source pixels overlapping [start, end) and the overlap of each."""
    out = []
    for i in range(math.floor(start), math.ceil(end)):
        w = min(end, i + 1) - max(start, i)
        if w > 0:
            out.append((i, w))
    return out


def fit(image, size, margin):
    """The icon's opaque part, scaled to fit size-2*margin and centred, by area averaging."""
    width, height, pixels = image
    x0, y0, x1, y1 = bounds(width, height, pixels)
    scale = (size - 2 * margin) / max(x1 - x0, y1 - y0)
    ox = (size - (x1 - x0) * scale) / 2 - x0 * scale
    oy = (size - (y1 - y0) * scale) / 2 - y0 * scale
    out = []
    for dy in range(size):
        rows = [(y, w) for y, w in coverage((dy - oy) / scale, (dy + 1 - oy) / scale) if 0 <= y < height]
        for dx in range(size):
            cols = [(x, w) for x, w in coverage((dx - ox) / scale, (dx + 1 - ox) / scale) if 0 <= x < width]
            acc = [0.0] * 4
            for y, wy in rows:
                for x, wx in cols:
                    p = pixels[y * width + x]
                    for c in range(4):
                        acc[c] += p[c] * wx * wy
            area = 1.0 / (scale * scale)
            out.append(tuple(v / area for v in acc))
    return size, size, out


def sample(image, u, v):
    """Bilinear sample at continuous pixel coordinates, transparent outside."""
    width, height, pixels = image
    x, y = u - 0.5, v - 0.5
    ix, iy = math.floor(x), math.floor(y)
    fx, fy = x - ix, y - iy
    acc = [0.0] * 4
    for yy, wy in ((iy, 1 - fy), (iy + 1, fy)):
        for xx, wx in ((ix, 1 - fx), (ix + 1, fx)):
            if 0 <= xx < width and 0 <= yy < height:
                p = pixels[yy * width + xx]
                for c in range(4):
                    acc[c] += p[c] * wx * wy
    return acc


def over(top, bottom):
    return [top[c] + bottom[c] * (1 - top[3] / 255.0) for c in range(4)]


def letter(image):
    """The icon's cut-out letter as a GameCube HUD letter in a 64x64 texture, 4x4 supersampled."""
    width, height, pixels = image
    alpha = [p[3] for p in pixels]
    outside = [False] * (width * height)
    stack = [
        i
        for i in range(width * height)
        if (i % width in (0, width - 1) or i // width in (0, height - 1)) and alpha[i] < 200
    ]
    for i in stack:
        outside[i] = True
    while stack:
        i = stack.pop()
        x, y = i % width, i // width
        for nx, ny in ((x + 1, y), (x - 1, y), (x, y + 1), (x, y - 1)):
            j = ny * width + nx
            if 0 <= nx < width and 0 <= ny < height and not outside[j] and alpha[j] < 200:
                outside[j] = True
                stack.append(j)
    rim = [
        any(
            outside[ny * width + nx]
            for nx in range(max(0, i % width - 1), min(width, i % width + 2))
            for ny in range(max(0, i // width - 1), min(height, i // width + 2))
        )
        for i in range(width * height)
    ]
    cover = [0.0 if rim[i] else (255 - alpha[i]) / 255 for i in range(width * height)]
    xs = [i % width for i, c in enumerate(cover) if c > 0.1]
    ys = [i // width for i, c in enumerate(cover) if c > 0.1]
    x0, x1, y0, y1 = min(xs), max(xs) + 1, min(ys), max(ys) + 1
    cx, cy = (x0 + x1) / 2, (y0 + y1) / 2
    scale = min(LETTER_FACE / (y1 - y0), LETTER_WIDTH / ((x1 - x0) + (y1 - y0) * LETTER_SHEAR))

    def at(u, v):
        x, y = u - 0.5, v - 0.5
        ix, iy = math.floor(x), math.floor(y)
        fx, fy = x - ix, y - iy
        total = 0.0
        for yy, wy in ((iy, 1 - fy), (iy + 1, fy)):
            for xx, wx in ((ix, 1 - fx), (ix + 1, fx)):
                if 0 <= xx < width and 0 <= yy < height:
                    total += cover[yy * width + xx] * wx * wy
        return total

    body = []
    for ty in range(ICON):
        for tx in range(ICON):
            acc = 0.0
            for sy in range(4):
                for sx in range(4):
                    v = cy + (ty + (sy + 0.5) / 4 - ICON / 2) / scale
                    u = cx + (tx + (sx + 0.5) / 4 - ICON / 2) / scale + (v - cy) * LETTER_SHEAR
                    acc += at(u, v) / 16
            body.append(min(1.0, acc))
    reach = math.ceil(LETTER_EDGE)
    disc = [
        (dx, dy, max(0.0, min(1.0, LETTER_EDGE + 0.5 - math.hypot(dx, dy))))
        for dy in range(-reach, reach + 1)
        for dx in range(-reach, reach + 1)
    ]
    out = []
    for ty in range(ICON):
        for tx in range(ICON):
            edge = 0.0
            for dx, dy, w in disc:
                x, y = tx + dx, ty + dy
                if w > 0 and 0 <= x < ICON and 0 <= y < ICON:
                    edge = max(edge, body[y * ICON + x] * w)
            fill = body[ty * ICON + tx]
            a = fill + (1 - fill) * edge * LETTER_EDGE_ALPHA
            out.append((255 * fill, 255 * fill, 255 * fill, 255 * a))
    return ICON, ICON, out


def halve(image):
    width, height, pixels = image
    out = []
    for y in range(0, height, 2):
        for x in range(0, width, 2):
            quad = [pixels[(y + j) * width + x + i] for j in (0, 1) for i in (0, 1)]
            out.append(tuple(sum(p[c] for p in quad) / 4 for c in range(4)))
    return width // 2, height // 2, out


def straight(p):
    a = p[3]
    if a <= 0:
        return 0, 0, 0, 0
    return tuple(min(255, round(p[c] * 255.0 / a)) for c in range(3)) + (min(255, round(a)),)


def rgba8_tiles(image):
    """GX_TF_RGBA8: 4x4 tiles of 16 AR pairs then 16 GB pairs."""
    width, height, pixels = image
    out = bytearray()
    for ty in range(0, height, 4):
        for tx in range(0, width, 4):
            block = [straight(pixels[(ty + j) * width + tx + i]) for j in range(4) for i in range(4)]
            for r, _, _, a in block:
                out += bytes((a, r))
            for _, g, b, _ in block:
                out += bytes((g, b))
    return bytes(out)


def mip_chain(image, smallest):
    levels = [image]
    while levels[-1][0] > smallest and levels[-1][1] > smallest // 2:
        levels.append(halve(levels[-1]))
    return levels


def write_png(path, width, height, rows):
    raw = b"".join(b"\0" + bytes(row) for row in rows)

    def chunk(kind, body):
        return struct.pack(">I", len(body)) + kind + body + struct.pack(">I", zlib.crc32(kind + body) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(
            b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", width, height, 8, 6, 0, 0, 0))
            + chunk(b"IDAT", zlib.compress(raw, 9))
            + chunk(b"IEND", b"")
        )


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--icons", required=True, help="the directory of Kenney PNGs")
    parser.add_argument("--output", required=True, help="the C++ include to write")
    parser.add_argument("--preview", help="also write the base levels as one PNG sheet")
    args = parser.parse_args()

    def load(name):
        return read_png(os.path.join(args.icons, name + ".png"))

    textures = []
    for layout, files in LAYOUTS:
        if len(files) != len(SLOTS):
            sys.exit(f"{layout}: {len(files)} icons for {len(SLOTS)} slots")
        for slot, name in zip(SLOTS, files):
            textures.append((f"{layout}_{slot}", fit(load(name), ICON, ICON_MARGIN)))
        for slot in LETTERS:
            textures.append((f"{layout}_letter_{slot}", letter(load(files[SLOTS.index(slot)]))))
    for name in SHARED:
        textures.append((name, fit(load(name), ICON, ICON_MARGIN)))

    lines = ["// Generated by tools/make_prompt_icons.py from third_party/kenney-input-prompts (CC0).", ""]
    for symbol, image in textures:
        levels = mip_chain(image, 8)
        data = b"".join(rgba8_tiles(level) for level in levels)
        body = ",".join(str(b) for b in data)
        lines.append(f"alignas(32) const unsigned char {symbol}[] = {{{body}}};")
        lines.append(f"constexpr Icon {symbol}_icon{{{symbol}, {image[0]}, {image[1]}, {len(levels)}}};")
    lines.append("")
    rows = []
    for layout, _ in LAYOUTS:
        rows.append(
            "    {"
            + ", ".join(f"{layout}_{slot}_icon" for slot in SLOTS + tuple(f"letter_{letter}" for letter in LETTERS))
            + "},"
        )
    lines.append("constexpr Icon layout_icons[][slot_count] = {")
    lines += rows
    lines.append("};")
    lines.append("constexpr Icon shared_icons[] = {" + ", ".join(f"{name}_icon" for name in SHARED) + "};")
    os.makedirs(os.path.dirname(os.path.abspath(args.output)), exist_ok=True)
    with open(args.output, "w") as f:
        f.write("\n".join(lines) + "\n")

    if args.preview:
        cell = ICON + 8
        columns = len(SLOTS) + len(LETTERS)
        sheet_w, sheet_h = cell * columns, (ICON + 8) * (len(LAYOUTS) + 1)
        sheet = [bytearray([90, 110, 140, 255] * sheet_w) for _ in range(sheet_h)]
        for index, (_, image) in enumerate(textures):
            row, column = divmod(index, columns)
            width, height, pixels = image
            for y in range(height):
                for x in range(width):
                    r, g, b, a = straight(pixels[y * width + x])
                    target = sheet[row * (ICON + 8) + 4 + y]
                    o = 4 * (column * cell + 4 + x)
                    for c, v in enumerate((r, g, b)):
                        target[o + c] = round(v * a / 255 + target[o + c] * (1 - a / 255))
        write_png(args.preview, sheet_w, sheet_h, sheet)


if __name__ == "__main__":
    main()
