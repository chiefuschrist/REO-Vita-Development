from collections import Counter
from itertools import product

WIDTH, HEIGHT, PITCH, GUARD = 60, 64, 256, 4096
POISON = b'\xa5' * GUARD
BACKGROUND = tuple(bytes.fromhex(x) for x in ('0000ffff', '00ffffff', 'ff00ffff', 'ffffffff'))
FOREGROUND = tuple(bytes.fromhex(x) for x in ('ff0000ff', '00ff00ff', 'ffff00ff', 'ff000000'))
PALETTES = list(product(BACKGROUND, FOREGROUND))

def inside_triangle(a, b, c, pixel):
    def cross(p, q):
        return (q[0]-p[0])*(pixel[1]-p[1]) - (q[1]-p[1])*(pixel[0]-p[0])
    signs = [cross(a,b), cross(b,c), cross(c,a)]
    return all(s >= 0 for s in signs) or all(s <= 0 for s in signs)

def foreground_at(x, y):
    pixel = 2*x + 1, 2*y + 1
    a,b,c,d = (14,18),(50,18),(14,42),(50,42)
    return inside_triangle(a,b,c,pixel) or inside_triangle(c,b,d,pixel)

def reference(bg, fg, transform=lambda c:c, flip_x=False, flip_y=False, stride=PITCH):
    frame = bytearray(b'\xa5' * (2*GUARD + PITCH*HEIGHT))
    for y, x in product(range(HEIGHT),range(WIDTH)):
        sy = HEIGHT-1-y if flip_y else y
        sx = WIDTH-1-x if flip_x else x
        color = fg if foreground_at(sx,sy) else bg
        offset = GUARD + y*stride + x*4
        frame[offset:offset+4] = transform(color)
    return frame

def classify(x,y):
    if 8 <= x < 24 and 10 <= y < 20:
        return 'fore'
    if 6 <= x < 26 and 8 <= y < 22:
        return 'mask'
    return 'back'

def verify(frame, bg, fg):
    if len(frame) != 2*GUARD + PITCH*HEIGHT or frame[:GUARD] != POISON or frame[-GUARD:] != POISON:
        return False
    for y,x in product(range(HEIGHT),range(WIDTH)):
        region = classify(x,y)
        if region == 'mask':
            continue
        offset = GUARD + y*PITCH + 4*x
        if frame[offset:offset+4] != (fg if region=='fore' else bg):
            return False
    return True

counts = Counter(classify(x,y) for y,x in product(range(HEIGHT),range(WIDTH)))
assert counts == dict(fore=160, back=3560, mask=120)
frames = [reference(*palette) for palette in PALETTES]
assert all(verify(frame,*palette) for frame,palette in zip(frames,PALETTES))
assert all(verify(frame,*palette)==(i==j) for i,frame in enumerate(frames)
           for j,palette in enumerate(PALETTES))
palette = PALETTES[3]
frame = frames[3]
bad = {
    'poison-only': b'\xa5' * len(frame),
    'omitted foreground': reference(palette[0],palette[0]),
    'wrong pitch': reference(*palette,stride=WIDTH*4),
    'horizontal reversal': reference(*palette,flip_x=True),
    'vertical reversal': reference(*palette,flip_y=True),
    'red/blue permutation': reference(*palette,transform=lambda p: bytes((p[2],p[1],p[0],p[3]))),
    'forced opaque alpha': reference(*palette,transform=lambda p:p[:3]+b'\xff'),
    'prefix corruption': b'\x00'+frame[1:],
    'suffix corruption': frame[:-1]+b'\x00',
    'hole near triangle join': bytearray(frame),
}
off = GUARD + 14 * PITCH + 16 * 4
bad['hole near triangle join'][off:off+4] = palette[0]
assert all(not verify(f,*palette) for f in bad.values())
padding_changed = bytearray(frame)
padding_changed[GUARD + WIDTH*4] = 0
assert verify(padding_changed,*palette)
assert verify(reference(*PALETTES[0]),*PALETTES[0])
assert verify(frames[0],*PALETTES[0])  # Original two-palette schedule cannot detect a return from g-2.
assert 16384 + 2704 + 192 + (PITCH*HEIGHT + 2*GUARD)//1024 + 16 + 8 == 19328
print(f'{counts}: 3720 exact pixels per scene')
print('16 valid scenes accepted; all 240 wrong generation pairs rejected')
print('10 injected faults rejected; padding mutation intentionally accepted')
print('19328 KiB known subtotal with 64 tile-aligned rows')
