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

# The icon of the button that drives each GameCube button under the port's controller mapping
# (src/application/host_app.cpp): A east, B south, X north, Y west, L and R the shoulders, Z either
# trigger. The slot order is button_prompts.cpp's Slot.
SLOTS = ('a', 'b', 'x', 'y', 'l', 'r', 'z', 'start', 'stick_l', 'stick_r', 'stick_r_down', 'stick_r_up')
LAYOUTS = (
    ('xbox', ('xbox_button_color_b', 'xbox_button_color_a', 'xbox_button_color_y', 'xbox_button_color_x',
              'xbox_lb', 'xbox_rb', 'xbox_rt', 'xbox_button_menu', 'xbox_stick_l', 'xbox_stick_r', 'xbox_stick_r_down',
              'xbox_stick_r_up')),
    ('playstation', ('playstation_button_color_circle', 'playstation_button_color_cross',
                     'playstation_button_color_triangle', 'playstation_button_color_square',
                     'playstation_trigger_l1', 'playstation_trigger_r1', 'playstation_trigger_r2',
                     'playstation5_button_options', 'playstation_stick_l', 'playstation_stick_r',
                     'playstation_stick_r_down', 'playstation_stick_r_up')),
    ('nintendo', ('switch_button_a', 'switch_button_b', 'switch_button_x', 'switch_button_y', 'switch_button_l',
                  'switch_button_r', 'switch_button_zr', 'switch_button_plus', 'switch_stick_l', 'switch_stick_r',
                  'switch_stick_r_down', 'switch_stick_r_up')),
)
# Letterless control sticks for the message icons the game turns; button_prompts.cpp's Shared order.
SHARED = ('generic_stick', 'generic_stick_left')

ICON = 64            # square icons: 64x64 with mipmaps down to 8x8
ICON_MARGIN = 2
# The HUD's Z button (main_parts1.blo pane 'baz'): a 48x32 pane rotated 315 degrees, which shows its
# x axis pointing right and down. The badge is a pill filling the pane with the Z icon upright inside.
BADGE_W, BADGE_H = 128, 64
PANE_W, PANE_H = 48.0, 32.0
PANE_TURN = math.radians(45.0)
BADGE_ICON = 22.0    # screen pixels: the largest upright square inside the turned pane
PILL_FILL = (40, 40, 48, 210)
PILL_EDGE = (235, 235, 240, 255)


def read_png(path):
    data = open(path, 'rb').read()
    if data[:8] != b'\x89PNG\r\n\x1a\n':
        raise ValueError(f'{path}: not a PNG')
    pos, idat, palette, alpha = 8, b'', None, None
    while pos < len(data):
        length, kind = struct.unpack('>I4s', data[pos:pos + 8])
        body = data[pos + 8:pos + 8 + length]
        pos += 12 + length
        if kind == b'IHDR':
            width, height, depth, color, _, _, interlace = struct.unpack('>IIBBBBB', body)
        elif kind == b'PLTE':
            palette = [tuple(body[i:i + 3]) for i in range(0, len(body), 3)]
        elif kind == b'tRNS':
            alpha = body
        elif kind == b'IDAT':
            idat += body
    channels = {2: 3, 3: 1, 6: 4}.get(color)
    if depth != 8 or channels is None or interlace:
        raise ValueError(f'{path}: unsupported PNG (depth {depth}, color type {color}, interlace {interlace})')
    raw = zlib.decompress(idat)
    stride = width * channels
    rows, previous, pos = [], bytearray(stride), 0
    for _ in range(height):
        kind, line = raw[pos], bytearray(raw[pos + 1:pos + 1 + stride])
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
                r, g, b = line[3 * x:3 * x + 3]
                a = 255
            else:
                r, g, b, a = line[4 * x:4 * x + 4]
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


def badge(image):
    """The Z badge in pane space: a pill with the icon upright on screen, 4x4 supersampled."""
    icon = fit(image, ICON, 0)
    cos, sin = math.cos(PANE_TURN), math.sin(PANE_TURN)
    radius, reach = PANE_H / 2, PANE_W / 2 - PANE_H / 2
    edge = 1.5
    out = []
    for ty in range(BADGE_H):
        for tx in range(BADGE_W):
            acc = [0.0] * 4
            for sy in range(4):
                for sx in range(4):
                    px = (tx + (sx + 0.5) / 4) * PANE_W / BADGE_W - PANE_W / 2
                    py = (ty + (sy + 0.5) / 4) * PANE_H / BADGE_H - PANE_H / 2
                    d = math.hypot(max(abs(px) - reach, 0.0), py)
                    color = [0.0] * 4
                    if d <= radius:
                        base = PILL_EDGE if d > radius - edge else PILL_FILL
                        color = [base[c] * base[3] / 255.0 for c in range(3)] + [float(base[3])]
                    qx, qy = px * cos - py * sin, px * sin + py * cos
                    u, v = (qx / BADGE_ICON + 0.5) * ICON, (qy / BADGE_ICON + 0.5) * ICON
                    color = over(sample(icon, u, v), color)
                    for c in range(4):
                        acc[c] += color[c] / 16
            out.append(tuple(acc))
    return BADGE_W, BADGE_H, out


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
            for r, g, b, a in block:
                out += bytes((a, r))
            for r, g, b, a in block:
                out += bytes((g, b))
    return bytes(out)


def mip_chain(image, smallest):
    levels = [image]
    while levels[-1][0] > smallest and levels[-1][1] > smallest // 2:
        levels.append(halve(levels[-1]))
    return levels


def write_png(path, width, height, rows):
    raw = b''.join(b'\0' + bytes(row) for row in rows)

    def chunk(kind, body):
        return struct.pack('>I', len(body)) + kind + body + struct.pack('>I', zlib.crc32(kind + body) & 0xffffffff)

    with open(path, 'wb') as f:
        f.write(b'\x89PNG\r\n\x1a\n' + chunk(b'IHDR', struct.pack('>IIBBBBB', width, height, 8, 6, 0, 0, 0)) +
                chunk(b'IDAT', zlib.compress(raw, 9)) + chunk(b'IEND', b''))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--icons', required=True, help='the directory of Kenney PNGs')
    parser.add_argument('--output', required=True, help='the C++ include to write')
    parser.add_argument('--preview', help='also write the base levels as one PNG sheet')
    args = parser.parse_args()

    def load(name):
        return read_png(os.path.join(args.icons, name + '.png'))

    textures = []  # (symbol, base level)
    for layout, files in LAYOUTS:
        if len(files) != len(SLOTS):
            sys.exit(f'{layout}: {len(files)} icons for {len(SLOTS)} slots')
        for slot, name in zip(SLOTS, files):
            textures.append((f'{layout}_{slot}', fit(load(name), ICON, ICON_MARGIN)))
        textures.append((f'{layout}_z_badge', badge(load(files[SLOTS.index('z')]))))
    for name in SHARED:
        textures.append((name, fit(load(name), ICON, ICON_MARGIN)))

    lines = ['// Generated by tools/make_prompt_icons.py from third_party/kenney-input-prompts (CC0).', '']
    for symbol, image in textures:
        levels = mip_chain(image, 8)
        data = b''.join(rgba8_tiles(level) for level in levels)
        body = ','.join(str(b) for b in data)
        lines.append(f'alignas(32) const unsigned char {symbol}[] = {{{body}}};')
        lines.append(f'constexpr Icon {symbol}_icon{{{symbol}, {image[0]}, {image[1]}, {len(levels)}}};')
    lines.append('')
    rows = []
    for layout, _ in LAYOUTS:
        rows.append('    {' + ', '.join(f'{layout}_{slot}_icon' for slot in SLOTS + ('z_badge',)) + '},')
    lines.append('constexpr Icon layout_icons[][slot_count] = {')
    lines += rows
    lines.append('};')
    lines.append('constexpr Icon shared_icons[] = {' + ', '.join(f'{name}_icon' for name in SHARED) + '};')
    os.makedirs(os.path.dirname(os.path.abspath(args.output)), exist_ok=True)
    with open(args.output, 'w') as f:
        f.write('\n'.join(lines) + '\n')

    if args.preview:
        cell = BADGE_W + 8
        columns = len(SLOTS) + 1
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


if __name__ == '__main__':
    main()
