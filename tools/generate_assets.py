#!/usr/bin/env python3
"""Generate original 4bpp GBA tiles and sprites for Cats vs Dogs.

Run from the repository root with Python 3. No external packages are needed.
The output is src/assets.h; the game itself does not run this generator.
"""
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
W, H = 240, 160
POSES = 12
FONT_CHARS = list(range(32, 91))

# Original 5x7 glyphs. Each row is a five-bit mask, bit 4 leftmost.
FONT = {
    ' ': [0, 0, 0, 0, 0, 0, 0],
    'A': [0x0E,0x11,0x11,0x1F,0x11,0x11,0x11],
    'B': [0x1E,0x11,0x11,0x1E,0x11,0x11,0x1E],
    'C': [0x0F,0x10,0x10,0x10,0x10,0x10,0x0F],
    'D': [0x1E,0x11,0x11,0x11,0x11,0x11,0x1E],
    'E': [0x1F,0x10,0x10,0x1E,0x10,0x10,0x1F],
    'F': [0x1F,0x10,0x10,0x1E,0x10,0x10,0x10],
    'G': [0x0F,0x10,0x10,0x17,0x11,0x11,0x0F],
    'H': [0x11,0x11,0x11,0x1F,0x11,0x11,0x11],
    'I': [0x1F,0x04,0x04,0x04,0x04,0x04,0x1F],
    'J': [0x07,0x02,0x02,0x02,0x12,0x12,0x0C],
    'K': [0x11,0x12,0x14,0x18,0x14,0x12,0x11],
    'L': [0x10,0x10,0x10,0x10,0x10,0x10,0x1F],
    'M': [0x11,0x1B,0x15,0x15,0x11,0x11,0x11],
    'N': [0x11,0x19,0x15,0x13,0x11,0x11,0x11],
    'O': [0x0E,0x11,0x11,0x11,0x11,0x11,0x0E],
    'P': [0x1E,0x11,0x11,0x1E,0x10,0x10,0x10],
    'Q': [0x0E,0x11,0x11,0x11,0x15,0x12,0x0D],
    'R': [0x1E,0x11,0x11,0x1E,0x14,0x12,0x11],
    'S': [0x0F,0x10,0x10,0x0E,0x01,0x01,0x1E],
    'T': [0x1F,0x04,0x04,0x04,0x04,0x04,0x04],
    'U': [0x11,0x11,0x11,0x11,0x11,0x11,0x0E],
    'V': [0x11,0x11,0x11,0x11,0x11,0x0A,0x04],
    'W': [0x11,0x11,0x11,0x15,0x15,0x15,0x0A],
    'X': [0x11,0x11,0x0A,0x04,0x0A,0x11,0x11],
    'Y': [0x11,0x11,0x0A,0x04,0x04,0x04,0x04],
    'Z': [0x1F,0x01,0x02,0x04,0x08,0x10,0x1F],
    '0': [0x0E,0x11,0x13,0x15,0x19,0x11,0x0E],
    '1': [0x04,0x0C,0x04,0x04,0x04,0x04,0x0E],
    '2': [0x0E,0x11,0x01,0x02,0x04,0x08,0x1F],
    '3': [0x1E,0x01,0x01,0x0E,0x01,0x01,0x1E],
    '4': [0x02,0x06,0x0A,0x12,0x1F,0x02,0x02],
    '5': [0x1F,0x10,0x10,0x1E,0x01,0x01,0x1E],
    '6': [0x0E,0x10,0x10,0x1E,0x11,0x11,0x0E],
    '7': [0x1F,0x01,0x02,0x04,0x08,0x08,0x08],
    '8': [0x0E,0x11,0x11,0x0E,0x11,0x11,0x0E],
    '9': [0x0E,0x11,0x11,0x0F,0x01,0x01,0x0E],
    '!': [0x04,0x04,0x04,0x04,0x04,0x00,0x04],
    '?': [0x0E,0x11,0x01,0x02,0x04,0x00,0x04],
    '.': [0,0,0,0,0,0x0C,0x0C],
    ',': [0,0,0,0,0x0C,0x04,0x08],
    ':': [0,0x0C,0x0C,0,0x0C,0x0C,0],
    '-': [0,0,0,0x1F,0,0,0],
    '+': [0,0x04,0x04,0x1F,0x04,0x04,0],
    '/': [0x01,0x02,0x02,0x04,0x08,0x08,0x10],
    '%': [0x19,0x1A,0x02,0x04,0x08,0x0B,0x13],
    '<': [0x02,0x04,0x08,0x10,0x08,0x04,0x02],
    '>': [0x08,0x04,0x02,0x01,0x02,0x04,0x08],
    '=': [0,0,0x1F,0,0x1F,0,0],
    '_': [0,0,0,0,0,0,0x1F],
    '(': [0x02,0x04,0x08,0x08,0x08,0x04,0x02],
    ')': [0x08,0x04,0x02,0x02,0x02,0x04,0x08],
    "'": [0x04,0x04,0x08,0,0,0,0],
    '"': [0x0A,0x0A,0,0,0,0,0],
}


def image(w, h, color=0):
    return [color] * (w * h)


def plot(im, w, h, x, y, c):
    if 0 <= x < w and 0 <= y < h:
        im[y * w + x] = c


def rect(im, w, h, x, y, rw, rh, c):
    for yy in range(max(0, y), min(h, y + rh)):
        for xx in range(max(0, x), min(w, x + rw)):
            im[yy * w + xx] = c


def ellipse(im, w, h, cx, cy, rx, ry, c):
    if rx <= 0 or ry <= 0:
        return
    for y in range(max(0, cy - ry), min(h, cy + ry + 1)):
        for x in range(max(0, cx - rx), min(w, cx + rx + 1)):
            dx, dy = x - cx, y - cy
            if dx * dx * ry * ry + dy * dy * rx * rx <= rx * rx * ry * ry:
                im[y * w + x] = c


def circle(im, w, h, cx, cy, r, c):
    ellipse(im, w, h, cx, cy, r, r, c)


def line(im, w, h, x0, y0, x1, y1, c, thickness=1):
    dx, sx = abs(x1 - x0), 1 if x0 < x1 else -1
    dy, sy = -abs(y1 - y0), 1 if y0 < y1 else -1
    err = dx + dy
    r = thickness // 2
    while True:
        rect(im, w, h, x0 - r, y0 - r, thickness, thickness, c)
        if x0 == x1 and y0 == y1:
            break
        e2 = 2 * err
        if e2 >= dy:
            err += dy; x0 += sx
        if e2 <= dx:
            err += dx; y0 += sy


def triangle(im, w, h, points, c):
    (x0,y0),(x1,y1),(x2,y2) = points
    def edge(ax,ay,bx,by,px,py):
        return (px-ax)*(by-ay) - (py-ay)*(bx-ax)
    area = edge(x0,y0,x1,y1,x2,y2)
    for y in range(max(0,min(y0,y1,y2)), min(h-1,max(y0,y1,y2))+1):
        for x in range(max(0,min(x0,x1,x2)), min(w-1,max(x0,x1,x2))+1):
            a=edge(x1,y1,x2,y2,x,y); b=edge(x2,y2,x0,y0,x,y); c=edge(x0,y0,x1,y1,x,y)
            if (area >= 0 and a >= 0 and b >= 0 and c >= 0) or (area < 0 and a <= 0 and b <= 0 and c <= 0):
                im[y*w+x] = c


def pack_image(im, width):
    """Pack a square indexed image into row-major 8x8 4bpp tiles."""
    tiles = width // 8
    out = bytearray(tiles * tiles * 32)
    for ty in range(tiles):
        for tx in range(tiles):
            tile = (ty * tiles + tx) * 32
            for y in range(8):
                for x in range(4):
                    px = tx * 8 + x * 2
                    py = ty * 8 + y
                    a = im[py * width + px] & 15
                    b = im[py * width + px + 1] & 15
                    out[tile + y * 4 + x] = a | (b << 4)
    return out


def add_tile(tiles, pattern, dedup=False):
    if dedup:
        for i, old in enumerate(tiles):
            if old == bytes(pattern):
                return i
    if len(tiles) >= 1024:
        raise RuntimeError('BG tile region exceeds 1024 tiles')
    tiles.append(bytes(pattern))
    return len(tiles) - 1


def make_background():
    im = image(W, H, 1)
    for y in range(H):
        c = 1 if y < 42 else (2 if y < 82 else 3)
        rect(im, W, H, 0, y, W, 1, c)
    circle(im, W, H, 190, 30, 18, 4)
    circle(im, W, H, 196, 27, 16, 5)
    circle(im, W, H, 190, 30, 14, 4)
    rect(im, W, H, 0, 78, W, 34, 5)
    for x in range(0, W, 18):
        bh = 12 + (x * 7 % 25)
        rect(im, W, H, x, 92 - bh, 14, bh + 18, 6)
        rect(im, W, H, x + 3, 96 - bh, 2, 3, 7)
        rect(im, W, H, x + 8, 103 - bh, 2, 3, 7)
    rect(im, W, H, 0, 105, W, 9, 5)
    for x in range(4, W, 13):
        rect(im, W, H, x, 107, 5, 2, 6)
    rect(im, W, H, 0, 132, W, 28, 8)
    rect(im, W, H, 0, 132, W, 1, 10)
    rect(im, W, H, 0, 144, W, 1, 9)
    rect(im, W, H, 0, 157, W, 1, 9)
    for x in range(-40, W + 40, 64):
        line(im, W, H, 120, 132, x, 159, 10)
    # A subtle arena signature in the background.
    text = ''  # The title screen draws the logo; keep the background tile count low.
    scale = 2
    tw = len(text) * 6 * scale - scale
    x0 = (W - tw) // 2
    for n, ch in enumerate(text):
        glyph = FONT.get(ch, FONT['?'])
        for gy in range(7):
            for gx in range(5):
                if glyph[gy] & (1 << (4 - gx)):
                    rect(im, W, H, x0 + (n * 6 + gx) * scale,
                         60 + gy * scale, scale, scale, 15)
    tiles = []
    mapping = [0] * 1024
    for ty in range(20):
        for tx in range(30):
            pattern = []
            for y in range(8):
                for x in range(8):
                    pattern.append(im[(ty * 8 + y) * W + tx * 8 + x])
            mapping[ty * 32 + tx] = add_tile(tiles, pattern, True)
    return tiles, mapping


def make_glyph(ch, scale):
    size = 8 * scale
    # Palette slot 15 is the opaque dark UI background in every text bank.
    # Keeping glyphs off color zero also works on hardware where BG zero is
    # treated as transparent rather than as a normal palette entry.
    im = image(size, size, 15)
    glyph = FONT.get(chr(ch), FONT['?'])
    for y in range(7):
        for x in range(5):
            if glyph[y] & (1 << (4 - x)):
                rect(im, size, size, x * scale, y * scale, scale, scale, 1)
    return im


def make_fighter(index, pose):
    """Draw an original 32x32 cat/dog pose, facing right."""
    im = image(32, 32, 0)
    fur, light, dark = (2, 3, 4)
    bob = 1 if pose == 1 else 0
    step = 2 if pose == 3 else (-2 if pose == 2 else 0)
    body_y = 19 + bob
    head_x, head_y = 20, 9 + bob
    lean = 1 if pose in (4,5,6,11) else 0
    if pose == 8:
        lean = -2
    if pose == 10:
        # Knockout pose: a compact heap on the floor.
        ellipse(im,32,32,13,26,11,5,1)
        ellipse(im,32,32,13,26,9,3,fur)
        circle(im,32,32,25,23,7,1)
        circle(im,32,32,25,23,5,light)
        line(im,32,32,22,21,25,24,1,1); line(im,32,32,25,21,22,24,1,1)
        line(im,32,32,27,21,30,24,1,1); line(im,32,32,30,21,27,24,1,1)
        return im
    # Special attack aura behind the fighter.
    if pose == 6:
        for x,y in [(3,5),(29,4),(2,16),(30,17),(5,28),(27,29),(15,1),(16,30)]:
            line(im,32,32,16,17,x,y,8 if (x+y)%2 else 9,1)
    # Tail.
    if index == 0:
        line(im,32,32,9,body_y,3,body_y-5,1,4)
        line(im,32,32,3,body_y-5,2,body_y-13,1,4)
        line(im,32,32,9,body_y,3,body_y-5,fur,2)
        line(im,32,32,3,body_y-5,2,body_y-13,light,2)
    else:
        line(im,32,32,8,body_y-2,2,body_y-8,1,5)
        line(im,32,32,8,body_y-2,2,body_y-8,dark,3)
    # Legs and feet.
    front_x, back_x = 20 + step, 11 - step
    front_y, back_y = 30, 30
    if pose in (5,11):
        front_x, front_y = 29, 25
    if pose == 9:
        front_x, front_y, back_x, back_y = 21, 26, 10, 27
    line(im,32,32,13,23,back_x,back_y,1,5); line(im,32,32,13,23,back_x,back_y,dark,3)
    line(im,32,32,18,23,front_x,front_y,1,5); line(im,32,32,18,23,front_x,front_y,fur,3)
    rect(im,32,32,front_x-2,front_y-1,5,2,1); rect(im,32,32,back_x-2,back_y-1,5,2,1)
    # Body with a dark outline and a lighter belly.
    ellipse(im,32,32,15+lean,body_y,9,11,1)
    ellipse(im,32,32,15+lean,body_y,7,9,fur)
    ellipse(im,32,32,12+lean,body_y-2,3,5,light)
    # Back arm.
    line(im,32,32,10+lean,body_y-5,5,body_y+3,1,4)
    line(im,32,32,10+lean,body_y-5,5,body_y+3,dark,2)
    # Front arm / attack pose.
    if pose == 7:
        line(im,32,32,19,body_y-5,25,head_y+4,1,5)
        line(im,32,32,19,body_y-5,25,head_y+4,light,3)
        line(im,32,32,21,body_y,26,head_y+7,1,4)
        line(im,32,32,21,body_y,26,head_y+7,light,2)
    elif pose == 4:
        line(im,32,32,19+lean,body_y-5,29,body_y-3,1,5)
        line(im,32,32,19+lean,body_y-5,29,body_y-3,light,3)
        circle(im,32,32,29,body_y-3,2,1)
    elif pose == 6:
        line(im,32,32,19+lean,body_y-6,30,body_y-7,1,5)
        line(im,32,32,19+lean,body_y-6,30,body_y-7,light,3)
        line(im,32,32,18+lean,body_y,29,body_y+2,1,4)
        line(im,32,32,18+lean,body_y,29,body_y+2,light,2)
        circle(im,32,32,30,body_y-7,2,8)
    else:
        hand_y = body_y-8 if pose == 8 else body_y+3
        line(im,32,32,19+lean,body_y-5,24,hand_y,1,4)
        line(im,32,32,19+lean,body_y-5,24,hand_y,light,2)
    # Collar and head.
    line(im,32,32,16,head_y+8,23,head_y+8,6,3)
    if index == 0:
        triangle(im,32,32,[(12,head_y-3),(13,head_y-10),(18,head_y-5)],1)
        triangle(im,32,32,[(20,head_y-5),(26,head_y-10),(27,head_y-2)],1)
        triangle(im,32,32,[(14,head_y-4),(14,head_y-8),(17,head_y-5)],light)
        triangle(im,32,32,[(22,head_y-5),(25,head_y-8),(25,head_y-3)],light)
    else:
        ellipse(im,32,32,11,head_y,4,8,1); ellipse(im,32,32,28,head_y,4,8,1)
        ellipse(im,32,32,11,head_y,2,6,dark); ellipse(im,32,32,28,head_y,2,6,dark)
    circle(im,32,32,head_x,head_y,8,1)
    circle(im,32,32,head_x,head_y,6,fur)
    ellipse(im,32,32,head_x+4,head_y+4,5,3,light)
    # Face.
    if pose == 8 or pose == 10:
        line(im,32,32,18,head_y-2,21,head_y+1,1,1); line(im,32,32,21,head_y-2,18,head_y+1,1,1)
        line(im,32,32,23,head_y-2,26,head_y+1,1,1); line(im,32,32,26,head_y-2,23,head_y+1,1,1)
    else:
        rect(im,32,32,19,head_y-3,2,3,5 if index == 0 else 8)
        rect(im,32,32,24,head_y-3,2,3,5 if index == 0 else 8)
        plot(im,32,32,20,head_y-2,1); plot(im,32,32,25,head_y-2,1)
    circle(im,32,32,head_x+7,head_y+3,1,1)
    if index == 0:
        line(im,32,32,25,head_y+4,31,head_y+2,7,1)
        line(im,32,32,25,head_y+5,31,head_y+7,7,1)
    else:
        rect(im,32,32,23,head_y+6,4,1,10)
    return im


def make_sprites():
    result = bytearray()
    for index in range(2):
        for pose in range(POSES):
            result.extend(pack_image(make_fighter(index, pose), 32))
    shadow = image(16,16,0)
    for y in range(16):
        for x in range(16):
            dx,dy=x-8,y-8
            if dx*dx*9 + dy*dy*49 <= 49*9:
                shadow[y*16+x]=1
    result.extend(pack_image(shadow,16))
    particle=image(8,8,0)
    rect(particle,8,8,2,2,4,4,1)
    result.extend(pack_image(particle,8))
    return result


def c_array(f, name, data, alignment=True):
    attr = ' __attribute__((aligned(4)))' if alignment else ''
    f.write(f'static const u8 {name}[{len(data)}]{attr} = {{\n')
    for i in range(0,len(data),16):
        f.write('    ' + ', '.join(f'0x{x:02X}' for x in data[i:i+16]) + ',\n')
    f.write('};\n\n')


def main():
    bg_tiles, mapping = make_background()
    tiles = list(bg_tiles)
    glyph1 = len(tiles)
    for ch in FONT_CHARS:
        add_tile(tiles, make_glyph(ch,1))
    glyph2 = len(tiles)
    for ch in FONT_CHARS:
        im=make_glyph(ch,2)
        for ty in range(2):
            for tx in range(2):
                pattern=[]
                for y in range(8):
                    for x in range(8): pattern.append(im[(ty*8+y)*16+tx*8+x])
                add_tile(tiles,pattern)
    glyph3 = len(tiles)
    for ch in FONT_CHARS:
        im=make_glyph(ch,3)
        for ty in range(3):
            for tx in range(3):
                pattern=[]
                for y in range(8):
                    for x in range(8): pattern.append(im[(ty*8+y)*24+tx*8+x])
                add_tile(tiles,pattern)
    solids=len(tiles)
    for color in range(16): add_tile(tiles,[color]*64)
    if len(tiles)>1024:
        raise RuntimeError(f'too many BG tiles: {len(tiles)}')
    packed=bytearray()
    for tile in tiles: packed.extend(pack_image(list(tile),8))
    sprites=make_sprites()
    out=ROOT/'src'/'assets.h'
    with out.open('w') as f:
        f.write('#ifndef ASSETS_H\n#define ASSETS_H\n\n')
        f.write('#define BG_MAP_WIDTH 32\n#define BG_MAP_HEIGHT 32\n#define BG_GLYPH_CHARS 59\n')
        f.write(f'#define BG_GLYPH1_BASE {glyph1}\n#define BG_GLYPH2_BASE {glyph2}\n')
        f.write(f'#define BG_GLYPH3_BASE {glyph3}\n#define BG_SOLID_BASE {solids}\n')
        f.write(f'#define BG_TOTAL_TILES {len(tiles)}\n')
        f.write(f'#define SPRITE_POSES {POSES}\n#define SPRITE_TILES_PER_POSE 16\n')
        f.write('#define CAT_SPRITE_BASE 0\n')
        f.write(f'#define DOG_SPRITE_BASE {POSES*16}\n#define SHADOW_SPRITE_BASE {POSES*16*2}\n')
        f.write(f'#define PARTICLE_SPRITE_BASE {POSES*16*2+4}\n\n')
        c_array(f,'bg_tiles',packed)
        f.write('static const u16 background_map[1024] = {\n')
        for i in range(0,1024,16): f.write('    '+', '.join(f'0x{x:04X}' for x in mapping[i:i+16])+',\n')
        f.write('};\n\n')
        c_array(f,'sprite_tiles',sprites)
        f.write('#endif\n')
    print(f'Generated {out}: {len(tiles)} BG tiles ({len(packed)} bytes), {len(sprites)} sprite bytes')
    print(f'Glyph bases: 1={glyph1}, 2={glyph2}, 3={glyph3}, solids={solids}')

if __name__ == '__main__':
    main()
