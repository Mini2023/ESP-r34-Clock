"""Build the 48 x 112 indexed character atlas for the TFT and browser renderers.

The supplied sign poses are the model sheets. New casts share their linework,
eye masks and proportions, with separately drawn clothes, hair and props.
"""
from pathlib import Path
from struct import pack, unpack_from
import zlib

# Ten poses per cast, in digit order. 14 raises the sign, 15 sits astride it.
POSES = (
    (10, 3, 14, 6, 12, 4, 15, 13, 2, 9),
    (6, 11, 9, 14, 1, 15, 3, 10, 13, 12),
    (15, 4, 6, 12, 14, 3, 10, 11, 9, 13),
)
# Hair, fabric, accent. Each cast has both light and dark silhouettes.
COSTUMES = (
    ('73d7ab 307358 ffe697', 'd4e782 378b72 ffc17a', '96d7c3 356859 ffe390',
     'ffd391 239576 a3f4dc', '60b482 234f59 ffea89', 'b5ede2 426651 f6c863',
     '678881 47ac96 fbf492', 'e2f0c4 35725e f3b264', '73ca79 2f7070 ffdd66',
     '8ac4ae 499350 ffab68'),
    ('80c8ff 335899 ffd468', '4562aa 5fa5e4 f798ae', 'c5e0ff 31538d 41ecf2',
     '919cee 33478c f487a3', '62cfef 27619c fde485', '4d668e 457ed2 fca893',
     '72b1e6 364681 fbf1bb', 'a2a3ed 3159aa 63f4e3', '9becf6 334b90 ff808f',
     '667ac9 336fad ffea91'),
    ('ecdfeb a5b2ca c49955', 'e5eafb b8bdc8 7ecdd6', 'edcbae 97a4b7 88d8c8',
     'bbccde ccd1db d69594', 'efebe4 bdc2da 6fabea', '948ea6 d4cbbc 75daca',
     'e3e1ff c4cad1 f1b659', 'b6c1d9 f1e5da 7a99c2', 'efedf7 aaaab6 e9b658',
     'd2e7fa d5d0cf 6097b8'),
)


def rgb565(color):
    r, g, b = color
    return pack('<H', ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3))


def ramp(shades, steps):
    colors = [bytes.fromhex(c) for c in shades]
    result = []
    for i in range(steps):
        t = i * (len(colors) - 1) / (steps - 1)
        j = min(len(colors) - 2, int(t))
        result.append(rgb565(round(a + (b-a)*(t-j)) for a,b in zip(colors[j], colors[j+1])))
    return b''.join(result)


# Palette slots 1..16 hair, 17..32 jacket, 33..40 trim, 41..48 skin,
# 49..56 pearl fabric and 57..63 ink, eyes and highlights.
def palette(cast, digit):
    hair, coat, trim = COSTUMES[cast][digit].split()
    ink = ('162430', '181d39', '262438')[cast]
    return (b'\0\0' + ramp((ink, hair, 'fffcf8'), 16) +
            ramp((ink, coat, 'f8ffff'), 16) + ramp(('5a3748', trim, 'fff7d8'), 8) +
            ramp(('673449', 'fdab91', 'fff3df'), 8) + ramp(('343457', 'acbad3', 'ffffff'), 8) +
            ramp((ink, '24223a', trim, 'ffffff'), 7))


def unpack(source):
    for start in unpack_from('<14I', source):
        sprite = source[start:]
        data = bytearray(sprite[:258]) + bytearray(48*112)
        for y in range(112):
            index, x = unpack_from('<HB', sprite, 258+3*y)
            width = sprite[index]
            assert x+width <= 48 and index+width < len(sprite)
            off = 258+y*48+x
            data[off:off+width] = sprite[index+1:index+1+width]
        yield data


# Face centre, eye line, side lock length, typical hair brightness.
HEAD = {
    1:(27,23,33,160), 2:(25,25,48,143), 3:(27,50,59,114),
    4:(23,25,54,211), 6:(19,24,36,202), 9:(20,50,58,98),
    10:(25,23,34,182), 11:(22,25,48,183), 12:(26,46,74,112), 13:(26,42,76,197)
}


def materials(tile, pose):
    """Separate ink, skin, hair and clothes before applying a costume palette."""
    x0, eyes, locks, light = HEAD[pose]
    colors = unpack_from('<64H',tile,2)
    result = bytearray(48*112)
    for i, index in enumerate(tile[258:]):
        if not index:
            continue
        x,y = i%48, i//48
        c = colors[index&63]
        r,g,b = (c>>11)*8, ((c>>5)&63)*4, (c&31)*8
        grey = (3*r+5*g+2*b)//10
        side = x < x0-9 or x > x0+9
        hair = y <= eyes+6 or (side and y <= locks)
        if pose == 13 and x < 22 and y < 82:
            hair = True
        if pose == 6 and 7 < y < 13 and x < 29:
            hair = False
        skin = (r > g+11 and r > b+7 and g >= b-27 and
                (not hair or (not side and eyes-6 <= y <= eyes+7)))
        if index & 192:
            # Preserve the individual eyelid bit masks of the source poses.
            if skin and grey>150:
                slot = 47
            elif grey > 208:
                slot = 63
            else:
                slot = 57 + min(5,grey//37)
            slot |= index & 192
        elif abs(x-tile[0]) <= 9 and abs(y-tile[1]) <= 10:
            slot = 56
        elif grey < 39:
            slot = 57
        elif skin:
            slot = 41 + max(0,min(7,(grey-70)//22))
        elif hair:
            slot = 1 + min(15, round(grey*8/light) if grey <= light else
                           8+round((grey-light)*7/(254-light)))
        elif max(r,g,b)-min(r,g,b) < 27 and grey > 115:
            slot = 49 + min(7,grey//32)
        else:
            slot = 17 + min(15,grey//16)
        result[i]=slot
    return result


class Actor:
    def __init__(self):
        self.p = bytearray(48*112)

    def put(self,x,y,color):
        if 0 <= x < 48 and 0 <= y < 112:
            self.p[y*48+x]=color

    def bar(self,x,y,w,h,c):
        for j in range(y,y+h):
            for i in range(x,x+w):
                self.put(i,j,c)

    def oval(self,x,y,w,h,c):
        for j in range(-h,h+1):
            half=round(w*(1-(j/(h+.35))**2)**.5)
            self.bar(x-half,y+j,2*half+1,1,c)

    def line(self,x,y,u,v,c,width=1):
        steps=max(1,abs(x-u),abs(y-v))
        for i in range(steps+1):
            self.bar(x+round((u-x)*i/steps)-width//2,y+round((v-y)*i/steps)-width//2,width,width,c)

    def layer(self,data,begin,end,dx=0,dy=0):
        for y in range(begin,end):
            for x in range(48):
                c=data[y*48+x]
                if c:
                    self.put(x+dx,y+dy,c)

    def star(self,x,y):
        for j,w in enumerate((0,0,1,2,4,2,1,0,0)):
            self.bar(x-w,y-4+j,2*w+1,1,35)
        self.bar(x-2,y,5,1,39)
        self.bar(x,y-3,1,7,39)
        self.put(x,y,63)

    def bow(self,x,y):
        for s in (-1,1):
            for i in range(1,8):
                r=1+i//2
                self.bar(x+s*i,y-r,1,2*r+1,33)
                if i < 7:
                    self.bar(x+s*i,y-r+1,1,2*r-1,36 if i<4 else 37)
                    self.put(x+s*i,y-r+1,39)
            self.line(x+s*2,y+2,x+s*4,y+7,35,2)
        self.oval(x,y,2,2,34)
        self.bar(x-1,y-1,3,2,39)

    def leaf(self,x,y,s):
        for i,r in enumerate((0,1,2,2,2,1,1,0)):
            self.bar(x+s*i-r,y-i,2*r+1,1,19)
            if r:
                self.bar(x+s*i-r+1,y-i,2*r-1,1,27)
                self.put(x+s*i,y-i,30)
        self.line(x,y,x-s*2,y-6,23,2)
        self.star(x,y+1)

    def headset(self,x,y,s):
        self.line(x,y,x+s*4,y-8,57,3)
        self.line(x,y,x+s*4,y-8,53)
        self.oval(x,y,4,6,57)
        self.oval(x,y,3,5,27)
        self.bar(x-2,y-3,5,7,18)
        self.bar(x-1,y-2,3,5,37)
        self.bar(x-1,y-2,2,1,40)
        self.line(x,y+6,x-s*5,y+10,57)
        self.bar(x-s*5-1,y+9,3,2,57)

    def braid(self,x,y,s,length):
        for i in range(length):
            a=x+s*((i%2)+i//4)
            self.oval(a,y+4*i,3,3,2)
            self.oval(a,y+4*i,2,2,7)
            self.line(a-1,y+4*i-1,a+1,y+4*i,12)
        self.bar(a-2,y+4*length-2,5,2,36)
        self.line(a,y+4*length,a-s*2,y+4*length+5,6,3)

    def crown(self,x,y):
        for j in range(-9,10):
            h=6-min(abs(j),9-abs(j))
            self.bar(x+j,y-h,1,h+1,34)
            self.bar(x+j,y-h+1,1,h-1,37)
            self.put(x+j,y-h+1,40)
        self.bar(x-9,y,19,1,39)
        for k in (-9,0,9):
            self.oval(x+k,y-6,1,1,40)
        self.oval(x,y-2,2,2,21)
        self.put(x,y-3,31)

    def cap(self,x,y):
        self.oval(x,y,16,6,57)
        self.oval(x,y-1,15,5,25)
        self.bar(x-13,y-4,17,2,30)
        self.bar(x-14,y+2,29,4,19)
        self.bar(x-13,y+3,27,1,37)
        self.line(x-12,y+6,x+8,y+7,57,2)
        self.star(x+7,y+1)

    def sign(self,x,y):
        self.bar(x-12,y-13,25,27,57)
        self.bar(x-11,y-12,23,25,51)
        self.bar(x-11,y-12,22,24,63)
        self.bar(x-10,y+11,21,1,54)
        for j in (-10,10):
            self.put(x+j,y-11,37)

    def jacket(self,x,y,length):
        for j in range(length):
            r=8+abs(j-6)//3
            self.bar(x-r,y+j,2*r+1,1,57)
            self.bar(x-r+1,y+j,2*r-1,1,20)
            self.bar(x-r+3,y+j,r+1,1,25)
            self.bar(x-2,y+j,5,1,54)
            if j%4==0:
                self.put(x,y+j,37)
        for s in (-1,1):
            self.line(x+s*7,y+1,x,y+7,56,3)
            self.line(x+s*7,y,x,y+6,21)
        self.bar(x-10,y+length-3,21,2,18)
        self.bar(x-2,y+length-3,5,2,38)

    def raised(self,head,legs):
        # The shoulders sit below the ears. Both sleeves reach up past the
        # face to meet the bottom corners of the overhead sign.
        self.layer(legs,74,110,-1,0)
        self.jacket(24,56,15)
        for j in range(8):
            r=11+j//2
            self.bar(24-r,69+j,2*r+1,1,18 if j==7 else 23)
            for x in range(24-r+2,24+r,4):
                self.bar(x,69+j,2,1,27 if j<6 else 38)
        self.layer(head,0,34,0,24)
        self.sign(24,14)
        for s in (-1,1):
            for w,c in ((6,57),(4,24),(2,29)):
                self.line(24+s*10,57,24+s*19,46,c,w)
                self.line(24+s*19,46,24+s*15,29,c,w)
            x=24+s*15
            self.bar(x-3,29,6,3,54)
            self.bar(x-3,32,6,1,37)
            self.oval(x,25,3,5,42)
            self.oval(x,24,2,4,47)
            self.bar(x-s*2-1,24,3,2,46)
        return 24,14

    def sitting(self,head):
        # The feet hang either side of the panel. Thighs and fingers overlap
        # its top edge, leaving the full character cell clear.
        self.jacket(24,49,22)
        self.layer(head,0,35,1,15)
        self.sign(24,84)
        for s in (-1,1):
            knee=24+s*16
            for w,c in ((9,57),(7,23),(3,28)):
                self.line(24+s*4,68,knee,74,c,w)
            self.line(knee,74,knee+s,102,57,8)
            self.line(knee,75,knee+s,102,52,6)
            self.line(knee-s,76,knee,99,55,2)
            self.line(knee+s,86,knee+s*2,101,50,2)
            self.line(knee,88,knee+s,97,54)
            self.bar(knee-4,78,8,2,25)
            self.bar(knee-4,80,8,1,37)
            self.oval(knee+s,104,5,4,57)
            self.oval(knee+s,103,4,3,20)
            self.bar(knee-2,101,4,2,29)
            self.line(24+s*10,51,24+s*13,61,57,7)
            self.line(24+s*10,51,24+s*13,61,22,5)
            self.line(24+s*11,51,24+s*14,61,29,3)
            self.line(24+s*10,52,24+s*12,60,26)
            self.line(24+s*13,61,24+s*8,70,50,5)
            self.line(24+s*13,61,24+s*9,70,54,4)
            self.line(24+s*14,61,24+s*10,70,56)
            self.bar(24+s*9-2,68,5,2,36)
            self.oval(24+s*8,72,3,2,43)
            self.oval(24+s*8,71,2,2,47)
        self.star(24,57)
        return 24,84


def actor(tiles, layers, cast, digit):
    pose=POSES[cast][digit]
    shape=Actor()
    base=2 if pose==14 else 4 if pose==15 else pose
    x,y,*_=HEAD[base]
    if pose==14:
        cx,cy=shape.raised(layers[base],layers[2])
        y+=24
    elif pose==15:
        shape.braid(6,43,-1,6)
        cx,cy=shape.sitting(layers[base])
        x+=1
        y+=15
    else:
        cx,cy=tiles[pose][:2]
        if pose in (1,10,2,11,3,9):
            side=1 if pose in (9,11) else -1
            shape.braid(x+side*16,y+1,side,7 if pose==3 else 9)
        shape.layer(layers[pose],0,112)
        if pose in (6,12,13):
            # The original light coats meet the white board. A slim rim keeps
            # the number legible on a white panel, beneath the fingers.
            grip = shape.p[:]
            shape.sign(cx,cy)
            for py in range(cy-13,cy-10):
                for px in range(cx-11,cx+12):
                    i=py*48+px
                    if 41<=grip[i]<=48:
                        shape.p[i]=grip[i]
    # Dress each silhouette around its own eye line. Keep the face and sign clear.
    side=-1 if pose in (1,10,12,13,3,14) else 1
    if cast==0:
        if pose in (3,12,9):
            shape.crown(x,y-18)
        elif pose==6:
            shape.bow(x+12,y-11)
        else:
            shape.leaf(x+side*11,y-8,side)
        if pose!=14:
            shape.star(x-side*12,y-6)
    elif cast==1:
        if pose in (3,12,9,10):
            shape.cap(x,y-17)
        elif pose in (1,6,11,14):
            shape.headset(x+side*13,y,side)
        else:
            shape.bow(x+side*10,y-12)
        if pose in (6,9,13):
            shape.bar(x-12,y-11,6,2,55)
            shape.bar(x-12,y-8,6,2,55)
    else:
        if pose in (12,9,15):
            shape.crown(x,y-17)
        elif pose in (10,3):
            shape.bow(x+side*11,y-11)
        for s in (-1,1):
            shape.star(x+s*12,y-7)
            shape.line(x+s*13,y-4,x+s*13,y+4,53)
            shape.oval(x+s*13,y+5,1,2,39)
    if mirrored(cast,digit):
        shape.p=bytearray(v for y0 in range(112) for v in shape.p[48*y0:48*y0+48][::-1])
        cx=47-cx
    colors=palette(cast,digit)
    assert len(colors)==128
    return bytes([cx,cy])+colors+colors+shape.p


def mirrored(cast, digit):
    # Both seated poses already face each other in the model sheets.
    return POSES[cast][digit] not in (3, 9) and (digit+cast)%3==0


def variant(base_id, base, tile, flip):
    """Reuse a full pose with a palette and runs of changed pixels. No chain."""
    template=bytearray(base[258:])
    if flip:
        for i in range(0,len(template),48):
            template[i:i+48]=template[i:i+48][::-1]
    result=bytearray([0,base_id,int(flip)]) + tile[2:130]
    pixels=tile[258:]
    assert tile[0]==(47-base[0] if flip else base[0]) and tile[1]==base[1]
    # Each run has a three-byte header. Bridge shorter gaps.
    changes=[i for i,v in enumerate(pixels) if v!=template[i]]
    i=0
    while i<len(changes):
        start=end=changes[i]
        i+=1
        while i<len(changes) and changes[i]-end<=3 and changes[i]-start<255:
            end=changes[i]
            i+=1
        result.extend(pack('<HB',start,end-start+1))
        result.extend(pixels[start:end+1])
    return result


def atlas(source):
    tiles=list(unpack(source))
    layers={p:materials(tiles[p],p) for p in HEAD}
    records=[zlib.compress(tile,9) for tile in tiles]
    templates={}
    for cast,poses in enumerate(POSES):
        for d,pose in enumerate(poses):
            tile=actor(tiles,layers,cast,d)
            assert len(tile)==5634
            if pose in templates:
                idx,base,flipped=templates[pose]
                record=variant(idx,base,tile,flipped!=mirrored(cast,d))
            else:
                templates[pose]=len(records),tile,mirrored(cast,d)
                record=zlib.compress(tile,9)
            records.append(record)
    table=bytearray(4*(len(records)+1))
    for i,record in enumerate(records):
        table[4*i:4*i+4]=pack('<I',len(table))
        table.extend(record)
    table[4*len(records):4*len(records)+4]=pack('<I',len(table))
    return table


if __name__ == '__main__':
    data=atlas((Path(__file__).parent.parent/'web/signs.bin').read_bytes())
    print(len(data), 'bytes for',unpack_from('<I',data)[0]//4-1,'sprites')
