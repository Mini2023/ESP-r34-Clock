"""Original 2 px harbour panorama for the LCD and the web canvas.

Append four RGB565 palettes, then day sky, night sky and shoreline. Each
160 x 18 strip uses row-bounded runs of 1..16 pixels in a single byte.
"""
import struct

# Sky (bottom to top), lit and shaded clouds, sun, far and near headlands,
# ocean, waves, foam, ink, whitewash, terracotta and the lamp.
PALETTES = [
    "ffe3c3 ffc4af f29ea2 b584ae fff5d9 ffd5b6 fffab0 d98281 925477 657aba 589cc2 9cdecd 342951 fff5dc ed6059 ffff84",
    "b7eeff 8adffe 6bcefc 4caff4 ffffff def8ff ffe477 86bfd0 447c9c 237bb0 2faed3 abf9ed 193955 fff7df ef554c ffff99",
    "ffb077 ff8d72 e26280 82529b ffeab6 ffb46d fff1a6 b05675 713e70 4b4d95 815ca6 ffbb96 2a2452 ffdfa7 df4760 ffff8f",
    "202453 1b1946 171436 100d2b ffeccc a3b9eb ffe59e 383a72 232353 132555 244b81 65c3d6 0c1031 c1c4ef b04264 fff486",
]

def palette(row):
    for color in row.split():
        r, g, b = bytes.fromhex(color)
        yield ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)

def strip(band):
    rows = [[0] * 160 for _ in range(18)]

    def box(x, y, w, h, color):
        for j in range(max(y, 0), min(y+h, 18)):
            for i in range(max(x, 0), min(x+w, 160)):
                rows[j][i] = color

    def disk(x, y, r, color):
        for dy in range(-r, r+1):
            for dx in range(-r, r+1):
                if dx*dx + dy*dy <= r*r+1:
                    box(x+dx, y+dy, 1, 1, color)

    def sprite(x, y, lines):
        for j, line in enumerate(lines):
            for i, pixel in enumerate(line):
                if pixel != '.':
                    box(x+i, y+j, 1, 1, int(pixel,16))

    if band < 2:
        for i, h in enumerate((13, 8, 3)):
            box(0, 0, 160, h, i+1)
        if band:
            for i in range(48):
                x, y = (41*i+7) % 160, (i*7+i*i*3+4) % 15
                box(x, y, 1, 1, 5 if i%3 else 4)
            for x,y in [(26,4),(48,10),(101,5),(147,9)]:
                sprite(x,y,['.4.','464','.4.'])
            disk(127,8,6,6)
            # Cut a crescent from the moon using the sky gradient.
            for j in range(18):
                for i in range(118,138):
                    if (i-130)**2+(j-6)**2<32:
                        rows[j][i]=int(j<13)+int(j<8)+int(j<3)
        else:
            disk(127,8,7,5)
            disk(127,8,6,6)
            for x,y in [(-9,6),(15,12),(83,4),(112,13),(139,8)]:
                box(x,y,30,1,5)
                box(x+3,y-1,24,1,4)
                box(x+7,y-3,12,2,4)
                box(x+11,y-4,6,1,4)
                box(x+27,y+2,7,1,5)
            for x,y in [(27,3),(37,6),(49,2)]:
                sprite(x,y,['88...88','..8.8..','...8...'])
    else:
        # Islands recede into haze behind the waterline.
        for x in range(160):
            back = 5-abs((x+14)%55-28)//4
            front = 4-abs((x+31)%68-34)//5
            box(x,10-back,1,back,7)
            box(x,11-front,1,front,8)
        box(0,11,160,7,9)
        box(0,12,160,2,10)
        for i in range(40):
            box((i*37+3)%160,11+(i*3%7),2+(i*7%5),1,11 if i%4==0 else 10)
        for i in range(5):
            box(124+(i*3%5),11+i,8-i,1,5 if i%2 else 6)
        # A sailing boat, the keeper's house and a striped lighthouse.
        sprite(30,3,['.....c.....','....dc.....','...ddcd....','..dddcd....',
                     '..dddcdc...','.ddddccdd..','.ddddcddd..','.....c.....',
                     'ceeeeeeeeec','.ccccccccc.'])
        sprite(113,6,['...ccc...','..ceeecc.','.ceeeeeec','ccccccccc',
                      '.ddcdddc.','.dfcdfdc.','.ddcdddc.'])
        sprite(121,0,['....c....','...cec...','..ceeec..','..ccccc..',
                      '..cfffc..','..cfffc..',
                      '.ccccccc.','..cdddc..','..cdddc..','..ceeec..',
                      '.ceeeeec.','.cdddddc.','.cddcddc.','.cddcddc.'])
        for x in range(104,160):
            ridge=min(5,abs(x-123)//3,abs(x-136)//2+2)
            box(x,13+ridge,1,7,12)
            box(x,12+ridge,1,1,8)
        for x in range(16):
            box(x,12+x//3,1,6,12)
        for x in (4,8,133,141,148):
            box(x,9,1,7,12)
            for j in range(4):
                box(x-j,8+j*2,2*j+1,2,12)
    return rows

def encode():
    out = bytearray()
    for colors in PALETTES:
        out.extend(struct.pack('<16H',*palette(colors)))
    for band in range(3):
        for row in strip(band):
            i = 0
            while i < 160:
                size = 1
                while size < 16 and i+size < 160 and row[i+size] == row[i]:
                    size += 1
                out.append((size-1)*16+row[i])
                i += size
    return bytes(out)
