#!/usr/bin/env python3
"""Gera src/assets_data.h (sprites, tiles, itens, fonte) + ICON0/PIC1 do XMB.
Os sprites vem de tools/sprites_raw.npz (extraidos dos PNGs 8-bit do Jason/Ginny/Tommy/Chris)."""
import numpy as np, random, os, sys
from PIL import Image, ImageDraw, ImageFont
HERE=os.path.dirname(os.path.abspath(__file__)); ROOT=os.path.dirname(HERE)

# ---------- paleta de tiles (estilo NES) ----------
C=dict(
 g0=(11,42,18),g1=(20,80,31),g2=(31,122,43),g3=(61,160,67),g4=(127,207,90),
 b0=(42,22,8),b1=(74,42,16),b2=(122,74,28),b3=(168,116,47),b4=(217,166,90),
 s0=(28,28,36),s1=(58,58,72),s2=(106,106,124),s3=(154,154,174),s4=(207,207,224),
 w0=(10,26,74),w1=(18,58,138),w2=(42,106,208),w3=(106,168,240),w4=(184,224,255),
 r0=(74,8,8),r1=(138,16,16),r2=(208,32,32),r3=(255,96,80),
 y1=(168,138,16),y2=(240,200,40),y3=(255,240,136),
 o1=(192,90,16),o2=(240,138,32),
 k=(0,0,0),wh=(244,244,244),
)
def hexc(c): return '%02x%02x%02x'%c

# ---------- sprites (desenhados em codigo: tools/gen_sprites.py) ----------
sys.path.insert(0,HERE)
import import_sheets as IS
spal=[]
def spidx(rgb):
    k=tuple(int(v) for v in rgb)
    if k not in spal: spal.append(k)
    return spal.index(k)

# ---------- tiles ----------
rnd=random.Random(1313)
def new(): return Image.new('RGBA',(16,16),(0,0,0,0))
def dot(im,x,y,c):
    if 0<=x<16 and 0<=y<16: im.putpixel((x,y),C[c]+(255,))
def fill(im,c):
    for y in range(16):
        for x in range(16): im.putpixel((x,y),C[c]+(255,))
def rect(im,x0,y0,x1,y1,c):
    for y in range(y0,y1+1):
        for x in range(x0,x1+1): dot(im,x,y,c)
def speck(im,base,cols,n,seed):
    r=random.Random(seed); fill(im,base)
    for _ in range(n): dot(im,r.randrange(16),r.randrange(16),r.choice(cols))
def grass(seed,flowers=False):
    im=new(); speck(im,'g2',['g3','g3','g1'],22,seed)
    r=random.Random(seed+9)
    for _ in range(3):
        x,y=r.randrange(1,15),r.randrange(2,15); dot(im,x,y,'g4'); dot(im,x,y-1,'g3')
    if flowers:
        for _ in range(3):
            x,y=r.randrange(1,15),r.randrange(1,15); dot(im,x,y,r.choice(['y2','wh','r3']))
    return im
def dirt():
    im=new(); speck(im,'b3',['b2','b4','b2'],26,5); return im
def tree():
    im=grass(77)
    rect(im,7,11,8,15,'b1'); dot(im,7,12,'b2'); dot(im,7,13,'b2')
    cx,cy=8,6
    for y in range(16):
        for x in range(16):
            d=(x-cx+0.5)**2+(y-cy)**2*1.1
            if d<=36: dot(im,x,y,'g1')
            if d<=30: dot(im,x,y,'g2')
            if d<=18 and x+y<14: dot(im,x,y,'g3')
            if d<=36 and d>30: dot(im,x,y,'g0')
    r=random.Random(3)
    for _ in range(10):
        x,y=r.randrange(3,13),r.randrange(1,11)
        if (x-cx)**2+(y-cy)**2<20: dot(im,x,y,r.choice(['g1','g3']))
    dot(im,5,3,'g4'); dot(im,6,3,'g4'); dot(im,5,4,'g4')
    return im
def pine():
    im=grass(78); 
    rect(im,7,13,8,15,'b1')
    for i,(w,y) in enumerate([(2,1),(4,4),(6,7),(7,10)]):
        for yy in range(3):
            ww=w+yy
            for x in range(8-ww,8+ww): dot(im,x,y+yy,'g1' if x>=8-ww+1 and x<8+ww-1 else 'g0')
        dot(im,8-w+1,y+1,'g2'); dot(im,8-w,y+2,'g2')
    for x in range(1,15): dot(im,x,12,'g0')
    return im
def water(f):
    im=new(); fill(im,'w1')
    r=random.Random(21)
    for _ in range(8): dot(im,r.randrange(16),r.randrange(16),'w0')
    for k in range(3):
        y=3+k*5; off=(f*3+k*5)%16
        for x in range(0,5): dot(im,(x+off)%16,y,'w3')
        dot(im,(off+6)%16,y,'w2'); dot(im,(off+7)%16,y,'w2')
    return im
def wall():
    im=new(); fill(im,'b2')
    for y in (0,5,10,15): 
        for x in range(16): dot(im,x,y,'b0')
    for y in (1,6,11):
        for x in range(16): dot(im,x,y,'b3')
    for y,xo in ((2,3),(7,10),(12,6)):
        for x in range(0,16): 
            pass
        dot(im,xo,y+1,'b1'); dot(im,xo+1,y+1,'b1'); dot(im,xo,y,'b1')
    for y in (3,4,8,9,13,14):
        for x in range(16):
            if (x+y*3)%7==0: dot(im,x,y,'b1')
    return im
def window():
    im=wall()
    rect(im,3,3,12,12,'b0'); rect(im,4,4,11,11,'w2')
    rect(im,4,4,7,7,'w3'); rect(im,8,8,11,11,'w1')
    for i in range(4,12): dot(im,7,i,'b1'); dot(im,8,i,'b1'); dot(im,i,7,'b1'); dot(im,i,8,'b1')
    dot(im,5,5,'w4'); dot(im,6,5,'w4')
    return im
def floor():
    im=new(); fill(im,'b3')
    for y in (0,5,10,15):
        for x in range(16): dot(im,x,y,'b2')
    for y,xo in ((1,4),(6,11),(11,2)):
        for yy in range(y,y+4): dot(im,xo,yy,'b2')
    r=random.Random(8)
    for _ in range(12): dot(im,r.randrange(16),r.randrange(16),'b4')
    return im
def door():
    im=floor()
    rect(im,0,0,15,15,'b3'); 
    rect(im,1,0,14,15,'b2'); rect(im,2,1,13,15,'b3')
    for x in (5,8,11):
        for y in range(1,16): dot(im,x,y,'b2')
    rect(im,1,0,1,15,'b0'); rect(im,14,0,14,15,'b0'); rect(im,1,0,14,0,'b0')
    dot(im,11,9,'y2'); dot(im,12,9,'y2')
    return im
def floor2():
    im=new(); fill(im,'s1')
    for y in (0,8):
        for x in range(16): dot(im,x,y,'s0')
    for x in (0,8):
        for y in range(16): dot(im,x,y,'s0')
    r=random.Random(4)
    for _ in range(10): dot(im,r.randrange(16),r.randrange(16),'s2')
    return im
def carpet():
    im=new(); fill(im,'r1')
    for i in range(16):
        dot(im,i,0,'y1'); dot(im,i,15,'y1'); dot(im,0,i,'y1'); dot(im,15,i,'y1')
    for y in range(3,13,4):
        for x in range(3,13,4): dot(im,x,y,'r2'); dot(im,x+1,y+1,'r0')
    return im
def bed():
    im=floor(); rect(im,2,1,13,15,'b1'); rect(im,3,2,12,14,'wh'); rect(im,3,2,12,5,'s4'); rect(im,3,6,12,14,'r2'); rect(im,3,6,12,7,'r3'); rect(im,3,14,12,14,'r1')
    rect(im,4,3,7,4,'wh'); return im
def table():
    im=floor(); 
    for y in range(16):
        for x in range(16):
            if (x-8+.5)**2+(y-8+.5)**2<=30: dot(im,x,y,'b2')
            if (x-8+.5)**2+(y-8+.5)**2<=20: dot(im,x,y,'b4')
    rect(im,7,7,9,9,'y2'); dot(im,8,6,'r3'); return im
def crate():
    im=floor(); rect(im,1,1,14,14,'b0'); rect(im,2,2,13,13,'b2')
    for i in range(2,14): dot(im,i,i,'b0'); dot(im,15-i,i,'b0')
    rect(im,2,2,13,2,'b3'); return im
def grave():
    im=grass(90)
    rect(im,4,3,11,14,'s1'); rect(im,5,2,10,2,'s1'); rect(im,5,3,10,13,'s3'); rect(im,6,1,9,1,'s1')
    rect(im,6,2,9,2,'s3'); rect(im,7,4,8,9,'s1'); rect(im,5,6,10,7,'s1')
    rect(im,3,14,12,15,'g0'); rect(im,4,14,11,14,'b1'); 
    return im
def cross():
    im=grass(91); rect(im,7,2,8,14,'b1'); rect(im,4,5,11,6,'b1'); rect(im,7,2,7,13,'b2'); rect(im,4,5,11,5,'b2'); return im
def fence():
    im=grass(92)
    for x in (1,6,11): rect(im,x,3,x+2,15,'b1'); rect(im,x,3,x,15,'b2'); dot(im,x+1,2,'b1')
    rect(im,0,6,15,7,'b2'); rect(im,0,6,15,6,'b3'); rect(im,0,11,15,11,'b0'); rect(im,0,10,15,10,'b2')
    return im
def rock():
    im=grass(93); 
    for y in range(16):
        for x in range(16):
            d=((x-8+.5)/6.5)**2+((y-9)/5.0)**2
            if d<=1: dot(im,x,y,'s2')
            if d<=.8: dot(im,x,y,'s3')
            if d<=1 and d>.85: dot(im,x,y,'s1')
    dot(im,6,6,'s4'); dot(im,7,6,'s4'); dot(im,5,7,'s4'); rect(im,5,13,11,13,'g1'); return im
def bush():
    im=grass(94)
    for y in range(16):
        for x in range(16):
            d=((x-8+.5)/7)**2+((y-9)/5.5)**2
            if d<=1: dot(im,x,y,'g1')
            if d<=.75: dot(im,x,y,'g2')
            if d<=.3: dot(im,x,y,'g3')
            if d<=1 and d>.88: dot(im,x,y,'g0')
    for p in ((5,8),(10,7),(8,11),(11,10),(4,11)): dot(im,*p,'r2')
    return im
def fire(f):
    im=grass(95)
    for x in range(3,13): dot(im,x,13,'s1'); dot(im,x,14,'s0')
    for x in (3,5,7,9,11): dot(im,x,12,'s2')
    rect(im,4,11,11,12,'b1'); dot(im,6,11,'b2')
    fl=[[(6,10),(7,9),(8,8),(9,9),(7,7)],[(5,10),(7,9),(8,8),(8,7),(9,9)]][f]
    for y in range(6,12):
        w=max(0,(y-5)//2+(1 if f else 0))
        for x in range(8-w-1,8+w): dot(im,x,y,'o1')
    for y in range(8,12):
        w=(y-7)//2
        for x in range(8-w,8+w): dot(im,x,y,'o2')
    for y in range(9,12): dot(im,7,y,'y2'); dot(im,8,y,'y2')
    dot(im,7+f,5,'o2'); dot(im,8,4+f,'o1'); dot(im,7,10,'y3')
    return im
def dock():
    im=new(); fill(im,'b3')
    for y in (0,5,10,15):
        for x in range(16): dot(im,x,y,'b1')
    for y in (2,7,12):
        dot(im,3,y,'b4'); dot(im,11,y,'b4'); 
    for y in range(16):
        dot(im,0,y,'b0'); dot(im,15,y,'b0')
    return im
def stone():
    im=new(); fill(im,'s2')
    for y in (0,5,10): 
        for x in range(16): dot(im,x,y,'s1')
    for (y,xo) in ((1,6),(6,2),(6,11),(11,8)):
        for yy in range(y,y+4): dot(im,xo,yy,'s1')
    r=random.Random(17)
    for _ in range(12): dot(im,r.randrange(16),r.randrange(16),'s3')
    return im
def car():
    im=dirt(); 
    rect(im,1,3,14,12,'r1'); rect(im,2,2,13,3,'r2'); rect(im,2,12,13,13,'r1')
    rect(im,3,4,12,11,'r2'); rect(im,4,5,6,10,'w3'); rect(im,9,5,11,10,'w2')
    rect(im,7,4,8,11,'r2'); rect(im,0,4,1,5,'k'); rect(im,0,10,1,11,'k'); rect(im,14,4,15,5,'k'); rect(im,14,10,15,11,'k')
    rect(im,2,2,3,2,'y3'); rect(im,12,2,13,2,'y3'); rect(im,2,13,3,13,'r3'); rect(im,12,13,13,13,'r3')
    return im
def boat():
    im=water(0)
    for y in range(2,15):
        w=7 if y<9 else max(1,7-(y-8)); 
        for x in range(8-w,8+w): dot(im,x,y,'b2')
    for y in range(3,14):
        w=5 if y<9 else max(0,5-(y-8))
        for x in range(8-w,8+w): dot(im,x,y,'b3')
    rect(im,5,7,10,7,'b1'); rect(im,7,2,8,3,'b1'); rect(im,7,9,8,9,'y3')
    return im
def brick():
    im=new(); fill(im,'s1')
    for y in (0,4,8,12):
        for x in range(16): dot(im,x,y,'s0')
    for y,off in ((1,0),(5,4),(9,0),(13,4)):
        for xo in range(off,16,8):
            for yy in range(y,y+3): dot(im,xo,yy,'s0')
    r=random.Random(77)
    for _ in range(10): dot(im,r.randrange(16),r.randrange(16),'s2')
    return im
def bones():
    im=floor2(); rect(im,4,6,9,9,'s4'); rect(im,5,10,8,11,'s4'); dot(im,5,7,'k'); dot(im,8,7,'k'); dot(im,6,10,'k'); dot(im,7,10,'k')
    for p in ((10,12),(11,13),(12,12),(11,11)): dot(im,*p,'s3')
    return im
def altar():
    im=floor2(); rect(im,2,4,13,13,'s0'); rect(im,3,5,12,12,'s3'); rect(im,3,5,12,6,'s4'); rect(im,6,1,9,4,'r1'); rect(im,7,0,8,3,'r2'); dot(im,7,0,'y3')
    rect(im,5,8,10,9,'r1'); return im

# ---------- tiles de cenario extras ----------
def sand():
    im=new(); speck(im,'b4',['b3','b3','y3'],20,31); 
    r=random.Random(32)
    for _ in range(3): x,y=r.randrange(1,14),r.randrange(1,15); dot(im,x,y,'b3'); dot(im,x+1,y,'b3')
    return im
def shore(f):
    im=water(f)
    for y in range(16):
        w=3+int(1.6*__import__('math').sin((y+f*4)*0.9))
        for x in range(0,w): dot(im,x,y,'b4' if x<w-1 else 'y3')
        dot(im,w,y,'w4'); 
        if (y+f)%3==0: dot(im,w+1,y,'w3')
    return im
def flowers(seed):
    im=grass(seed); r=random.Random(seed*3)
    for _ in range(7):
        x,y=r.randrange(1,14),r.randrange(2,14); c=r.choice(['r3','y2','wh','r2'])
        dot(im,x,y,c); dot(im,x+1,y,c); dot(im,x,y+1,'g4' if False else 'g3'); dot(im,x,y-1,'y3' if c!='y2' else 'wh')
    return im
def tall():
    im=speck(new(),'g2',[],0,1) or new(); fill(im,'g2'); r=random.Random(41)
    for _ in range(14): dot(im,r.randrange(16),r.randrange(16),r.choice(['g1','g3']))
    for x in range(0,16,2):
        h=r.randrange(5,10); y0=15-r.randrange(0,4)
        for k in range(h): dot(im,x+(k//4 if x%4 else -(k//4)),y0-k,'g1' if k<h-2 else 'g4')
        dot(im,x,y0-h,'g3')
    return im
def leaves():
    im=new(); speck(im,'g1',['g0','g0','g2'],26,51); r=random.Random(52)
    for _ in range(6):
        x,y=r.randrange(1,15),r.randrange(1,15); c=r.choice(['o1','b2','y1','b3']); dot(im,x,y,c); dot(im,x+1,y+1,c)
    return im
def mush():
    im=leaves()
    for (x,y,c) in ((4,9,'r2'),(10,5,'r1'),(11,11,'r2')):
        rect(im,x-1,y,x+1,y,c); dot(im,x,y-1,c); dot(im,x,y+1,'wh'); dot(im,x,y+2,'wh'); dot(im,x,y,'wh') if c=='r1' else None
    return im
def stump():
    im=grass(61); rect(im,4,7,11,13,'b1'); rect(im,5,5,10,6,'b3'); rect(im,4,6,11,6,'b2'); rect(im,5,7,10,12,'b2')
    rect(im,6,5,9,5,'b4'); dot(im,7,5,'b2'); dot(im,8,6,'b2'); rect(im,4,13,11,13,'b0'); dot(im,3,12,'b1'); dot(im,12,12,'b1'); return im
def log():
    im=grass(62); rect(im,1,6,14,12,'b1'); rect(im,1,6,14,7,'b3'); rect(im,1,8,14,10,'b2'); rect(im,1,12,14,12,'b0')
    for x in (4,8,11): dot(im,x,9,'b1')
    rect(im,12,7,14,11,'b4'); rect(im,13,8,13,10,'b3'); rect(im,1,13,14,13,'g1'); return im
def tent():
    im=grass(63)
    for y in range(2,14):
        w=(y-1)//2+1
        for x in range(8-w,8+w): dot(im,x,y,'y2' if x<8 else 'o2')
        dot(im,8-w,y,'y1'); dot(im,7+w,y,'o1')
    rect(im,6,9,9,13,'b0'); rect(im,7,9,8,13,'b1'); rect(im,7,0,8,1,'b3'); rect(im,2,14,13,14,'b0'); dot(im,1,14,'s3'); dot(im,14,14,'s3'); return im
def lamp():
    im=grass(64); rect(im,7,5,8,14,'s1'); rect(im,7,5,7,14,'s2'); rect(im,5,14,10,14,'s0')
    rect(im,5,1,10,5,'s0'); rect(im,6,2,9,4,'y3'); rect(im,7,2,8,3,'wh'); rect(im,6,0,9,0,'s1'); return im
def sign():
    im=grass(65); rect(im,7,6,8,14,'b1'); rect(im,2,2,13,7,'b3'); rect(im,2,2,13,2,'b4'); rect(im,2,7,13,7,'b1')
    for x in (4,6,8,10): rect(im,x,4,x+1,4,'b0')
    rect(im,4,5,9,5,'b0'); return im
def deadtree():
    im=grass(66)
    rect(im,7,6,8,15,'b1'); rect(im,7,6,7,15,'b2')
    for (x0,y0,x1,y1) in ((7,9,3,5),(8,8,12,3),(7,6,5,1),(8,6,10,1)):
        n=max(abs(x1-x0),abs(y1-y0))
        for k in range(n+1): dot(im,x0+(x1-x0)*k//n,y0+(y1-y0)*k//n,'b1')
    dot(im,3,4,'b1'); dot(im,12,2,'b1'); rect(im,5,15,10,15,'b0'); return im
def statue():
    im=grass(67); rect(im,4,12,11,14,'s2'); rect(im,4,12,11,12,'s3'); rect(im,5,9,10,11,'s1')
    rect(im,6,4,9,9,'s3'); rect(im,7,2,8,3,'s4'); rect(im,3,5,5,8,'s2'); rect(im,10,5,12,8,'s2'); rect(im,2,4,3,6,'s3'); rect(im,12,4,13,6,'s3')
    dot(im,7,3,'s0'); dot(im,8,3,'s0'); rect(im,4,14,11,14,'s0'); return im
def puddle():
    im=grass(68)
    for y in range(16):
        for x in range(16):
            d=((x-8+.5)/6.5)**2+((y-8)/3.8)**2
            if d<=1: dot(im,x,y,'w1')
            if d<=.7: dot(im,x,y,'w2')
    dot(im,6,7,'w4'); dot(im,7,7,'w4'); dot(im,10,9,'w3'); return im
def cobble():
    im=new(); fill(im,'s2'); r=random.Random(69)
    for (x0,y0) in ((0,0),(5,1),(10,0),(2,5),(8,5),(13,5),(0,10),(6,10),(11,10),(3,13),(9,14)):
        rect(im,x0,y0,x0+3,y0+2,'s3'); rect(im,x0,y0+2,x0+3,y0+2,'s1'); dot(im,x0,y0,'s4')
    for _ in range(5): dot(im,r.randrange(16),r.randrange(16),'g1')
    return im
def well():
    im=grass(70); rect(im,2,7,13,14,'s1'); rect(im,3,7,12,12,'s2'); rect(im,3,7,12,8,'s3'); rect(im,4,8,11,10,'w0'); rect(im,5,9,10,9,'w1')
    rect(im,2,2,3,8,'b1'); rect(im,12,2,13,8,'b1'); rect(im,2,1,13,2,'b2'); rect(im,3,0,12,1,'r1'); rect(im,7,3,8,7,'b3'); rect(im,2,14,13,14,'s0'); return im
def barrel():
    im=grass(71); rect(im,4,3,11,14,'b2'); rect(im,3,5,12,12,'b2'); rect(im,3,5,3,12,'b1'); rect(im,12,5,12,12,'b1')
    rect(im,3,5,12,5,'s1'); rect(im,3,11,12,11,'s1'); rect(im,4,3,11,3,'b4'); rect(im,5,8,6,9,'b3'); rect(im,4,14,11,14,'b0'); return im
TILES=[('grass',grass(1)),('grass2',grass(2,True)),('dirt',dirt()),('tree',tree()),('pine',pine()),
 ('water0',water(0)),('water1',water(1)),('wall',wall()),('window',window()),('door',door()),
 ('floor',floor()),('floor2',floor2()),('carpet',carpet()),('bed',bed()),('table',table()),('crate',crate()),
 ('grave',grave()),('cross',cross()),('fence',fence()),('rock',rock()),('bush',bush()),
 ('fire0',fire(0)),('fire1',fire(1)),('dock',dock()),('stone',stone()),('car',car()),('boat',boat()),
 ('brick',brick()),('bones',bones()),('altar',altar()),
 ('sand',sand()),('shore0',shore(0)),('shore1',shore(1)),('flowers',flowers(7)),('tall',tall()),('leaves',leaves()),('mush',mush()),
 ('stump',stump()),('log',log()),('tent',tent()),('lamp',lamp()),('sign',sign()),('deadtree',deadtree()),('statue',statue()),
 ('puddle',puddle()),('cobble',cobble()),('well',well()),('barrel',barrel())]

# ---------- itens 16x16 ----------
def ln(im,x0,y0,x1,y1,c):
    n=max(abs(x1-x0),abs(y1-y0),1)
    for i in range(n+1): dot(im,round(x0+(x1-x0)*i/n),round(y0+(y1-y0)*i/n),c)
def outline(im):
    out=im.copy()
    for y in range(16):
        for x in range(16):
            if im.getpixel((x,y))[3]==0:
                for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
                    xx,yy=x+dx,y+dy
                    if 0<=xx<16 and 0<=yy<16 and im.getpixel((xx,yy))[3]>0: out.putpixel((x,y),C['k']+(255,)); break
    return out
def i_key():
    im=new(); rect(im,3,3,7,7,'y2'); rect(im,4,4,6,6,'k'); rect(im,5,5,5,5,'y1'); 
    rect(im,8,5,13,6,'y2'); rect(im,11,7,12,9,'y2'); rect(im,13,7,13,8,'y1'); rect(im,3,3,7,3,'y3'); return outline(im)
def i_fuse():
    im=new(); rect(im,4,2,11,3,'s3'); rect(im,5,4,10,12,'w4'); rect(im,5,4,6,12,'wh'); rect(im,4,13,11,14,'s3'); ln(im,6,11,9,6,'y2'); rect(im,7,8,8,8,'o2'); return outline(im)
def i_gas():
    im=new(); rect(im,3,4,12,14,'r2'); rect(im,3,4,12,5,'r3'); rect(im,4,2,7,3,'r1'); rect(im,5,1,6,1,'y2'); rect(im,8,6,11,9,'y2'); rect(im,9,7,10,8,'k'); rect(im,3,13,12,14,'r1'); return outline(im)
def i_bat():
    im=new(); rect(im,3,5,12,12,'g3'); rect(im,3,5,12,6,'g4'); rect(im,12,7,13,10,'s3'); rect(im,5,7,5,10,'y3'); rect(im,7,7,7,10,'y3'); rect(im,9,7,9,10,'y3'); rect(im,3,12,12,12,'g1'); return outline(im)
def i_med():
    im=new(); rect(im,2,4,13,13,'wh'); rect(im,2,12,13,13,'s3'); rect(im,6,5,9,12,'r2'); rect(im,3,7,12,10,'r2'); rect(im,5,2,10,3,'s3'); return outline(im)
def i_knife():
    im=new(); ln(im,12,2,5,9,'s4'); ln(im,11,2,4,9,'s3'); ln(im,13,3,6,10,'s2'); rect(im,3,10,5,12,'b2'); rect(im,2,11,4,13,'b1'); ln(im,3,8,7,12,'y1'); return outline(im)
def i_axe():
    im=new(); ln(im,3,13,11,3,'b2'); ln(im,4,13,12,3,'b3'); rect(im,9,2,14,7,'s3'); rect(im,12,2,14,7,'s4'); rect(im,9,6,12,7,'s2'); return outline(im)
def i_bat2():
    im=new(); ln(im,3,13,12,4,'b3'); ln(im,4,13,13,4,'b4'); ln(im,2,13,11,4,'b2'); rect(im,10,2,13,5,'b3'); dot(im,13,2,'b4'); dot(im,6,9,'s2'); dot(im,8,7,'s2'); return outline(im)
def i_heart(full=True):
    im=new(); col='r2' if full else 's1'; hi='r3' if full else 's2'
    for (x0,x1,y) in ((2,6,3),(9,13,3),(1,14,4),(1,14,5),(1,14,6),(2,13,7),(3,12,8),(4,11,9),(5,10,10),(6,9,11),(7,8,12)):
        rect(im,x0,y,x1,y,col)
    dot(im,3,4,hi); dot(im,4,4,hi); dot(im,3,5,hi); return outline(im)
def i_skull():
    im=new(); rect(im,3,2,12,9,'s4'); rect(im,4,10,11,12,'s4'); rect(im,4,5,6,7,'k'); rect(im,9,5,11,7,'k'); rect(im,7,8,8,9,'k'); rect(im,5,12,5,13,'s3'); rect(im,7,12,8,13,'s3'); rect(im,10,12,10,13,'s3'); return outline(im)
def i_flash():
    im=new(); rect(im,3,6,9,10,'s2'); rect(im,3,6,9,7,'s3'); rect(im,9,5,12,11,'y2'); rect(im,12,4,13,12,'y3'); rect(im,1,7,2,9,'s1'); return outline(im)
def i_star():
    im=new(); rect(im,7,1,8,14,'y2'); rect(im,1,7,14,8,'y2'); ln(im,3,3,12,12,'y3'); ln(im,12,3,3,12,'y3'); return outline(im)
ITEMS=[('key',i_key()),('fuse',i_fuse()),('gas',i_gas()),('battery',i_bat()),('medkit',i_med()),('knife',i_knife()),
 ('axe',i_axe()),('bat',i_bat2()),('heart',i_heart(True)),('heart_e',i_heart(False)),('skull',i_skull()),('flash',i_flash()),('star',i_star())]

# ====================================================================== arte importada das folhas do usuario
def build_sprite_dict():
    out={}
    out.update(IS.build_survivors('survivors1.jpg',300,['tommy','vanessa','deborah','reed','aj'],extra_row='s1'))
    out.update(IS.build_survivors('survivors2.jpg',300,['eddie','claire','roxie','arthur','lucas'],extra_row='s2'))
    out.update(IS.build_counselors_a()); out.update(IS.build_counselors_b())
    out.update(IS.build_jason_all())
    pam,_=IS.build_pamela(); out.update(pam)
    out.update(IS.build_run()); out.update(IS.build_finishers())
    npc,_,_=IS.build_npcs_exp(); out.update(npc)
    ex={}
    for k in list(out):
        if k.startswith('__'):
            for n,a in enumerate(out.pop(k)): ex['%s%d'%({'__actions_s1':'act1_','__actions_s2':'act2_','__panic_a':'panic_a','__panic_b':'panic_b'}[k],n)]=a
    out.update(ex)
    return out
sprite_src=build_sprite_dict()
imp_tiles=IS.build_tiles(); imp_items=IS.build_items()
imp_t2=IS.build_tiles2({'grass':imp_tiles['grass'],'floor':imp_tiles['floor'],'wall':imp_tiles['wall']})
imp_hud=IS.build_hud_icons()

def pil(a): return Image.fromarray(np.asarray(a,dtype=np.uint8),'RGBA')
TD=dict(TILES)
for k_new,k_old in (('grass','grass'),('grass2','grass2'),('dirt','dirt'),('flowers','flowers'),('cobble','cobble'),('water0','water0'),('water1','water1'),
    ('shore0','shore0'),('shore1','shore1'),('wall','wall'),('window','window'),('door','door'),('floor','floor'),('floor2','floor2'),('brick','brick'),
    ('dock','dock'),('pine','pine'),('tree','tree'),('stump','stump'),('log','log'),('rock','rock'),('bush','bush'),('mush','mush'),('tall','tall'),
    ('fence','fence'),('lamp','lamp'),('sign','sign'),('barrel','barrel'),('table','table')):
    TD[k_old]=pil(imp_tiles[k_new])
NEW_TILES=['birch','bench','generator','canoe','trash','target','fireplace','rocks','bramble']
TILES=[(n,TD[n]) for n,_ in TILES]+[(n,pil(imp_tiles[n])) for n in NEW_TILES]
T2_FIRST=len(TILES)
TILES+= [(t[0],pil(imp_t2[t[0]])) for t in IS.TILE2]
T2_SOLID=[t[6] for t in IS.TILE2]
ID=dict(ITEMS)
for k_new,k_old in (('key','key'),('fuse','fuse'),('gascan','gas'),('battery','battery'),('medkit','medkit'),('kitchenknife','knife'),('axe','axe'),('skull','skull'),('flashlight','flash')):
    ID[k_old]=pil(imp_items[k_new])
NEW_ITEMS=['machete','pitchfork','crowbar','sledge','lantern','bandage','mask','locket','vhs','trophy','carkeys','keycard','map','walkie','toolbox','cooler','lifering','campfire','beartrap','padlock','propeller','sparkplug','harpoon','warning','chainsaw','bloodvial']
ITEMS=[(n,ID[n]) for n,_ in ITEMS]+[(n,pil(imp_items[n])) for n in NEW_ITEMS]
I2_FIRST=len(ITEMS)
NEW_ITEMS2=[('boot','BOOT'),('pack','PACK'),('compass','COMPASS'),('radio','RADIO'),('extinguisher','EXTING'),('bell','BELL'),('trapitem','TRAPI')]
ITEMS+=[(n,pil(imp_hud[n])) for n,_ in NEW_ITEMS2]

# ---------- quantizacao por grupo (paleta total <= 254) ----------
def quant(arrs,k):
    px=np.concatenate([a[a[...,3]>0][:,:3] for a in arrs]).astype(np.uint8)
    im=Image.new('RGB',(len(px),1)); im.putdata([tuple(int(v) for v in p) for p in px])
    q=im.quantize(colors=k,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
    pal=np.array(q.getpalette()[:3*k],dtype=np.int32).reshape(-1,3)
    outs=[]
    for a in arrs:
        o=a.copy(); m=a[...,3]>0
        if m.any():
            p=a[m][:,:3].astype(np.int32)
            d=((p[:,None,:]-pal[None,:,:])**2).sum(axis=2); o[m,:3]=pal[d.argmin(axis=1)].astype(np.uint8)
        outs.append(o)
    return outs
sp_names=list(sprite_src)
sp_q=quant([sprite_src[n] for n in sp_names],112); sprite_src={n:a for n,a in zip(sp_names,sp_q)}
tl_q=quant([np.array(t[1]) for t in TILES],100); TILES=[(t[0],pil(a)) for t,a in zip(TILES,tl_q)]
it_q=quant([np.array(t[1]) for t in ITEMS],42); ITEMS=[(t[0],pil(a)) for t,a in zip(ITEMS,it_q)]

sp_idx={}
def grid_arr(a):
    h,w=a.shape[:2]
    return [[(spidx(a[y,x,:3]) if a[y,x,3]>0 else -1) for x in range(w)] for y in range(h)]
for name,s in sprite_src.items(): sp_idx[name]=grid_arr(s)
tile_idx=[(n,grid_arr(np.array(im))) for n,im in TILES]
item_idx=[(n,grid_arr(np.array(im))) for n,im in ITEMS]
assert len(spal)<=254, len(spal)
def enc2(grid): return ''.join('ff' if v<0 else '%02x'%v for row in grid for v in row)

# ---------- fonte ----------
font=ImageFont.truetype(os.path.join(HERE,'PS2P.ttf'),8)
glyphs=[]
for c in range(32,127):
    im=Image.new('1',(8,8),0); ImageDraw.Draw(im).text((0,0),chr(c),font=font,fill=1)
    a=np.array(im); glyphs.append([int(''.join('1' if v else '0' for v in row),2) for row in a])

# ---------- capa (240x136, 56 cores) + PIC1 / ICON0 do XMB ----------
cover=IS.build_cover()
c_small=cover.resize((240,136),Image.LANCZOS).quantize(colors=56,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
cpal=c_small.getpalette()[:56*3]; cidx=list(c_small.getdata())
cover.resize((480,272),Image.LANCZOS).quantize(colors=96,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE).save(os.path.join(ROOT,'PIC1.PNG'),optimize=True)
cover.crop((300,20,1060,448)).resize((144,81),Image.LANCZOS).crop((0,0,144,80)).quantize(colors=96,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE).save(os.path.join(ROOT,'ICON0.PNG'),optimize=True)

menu=IS.build_menu_art()
m_small=menu.resize((240,136),Image.LANCZOS).quantize(colors=60,method=Image.Quantize.MEDIANCUT,dither=Image.Dither.NONE)
mpal=m_small.getpalette()[:60*3]; midx=list(m_small.getdata())
# ---------- escreve header ----------
o=[]
o.append('/* GERADO por tools/gen_assets.py - nao edite */\n#ifndef ASSETS_DATA_H\n#define ASSETS_DATA_H\n')
o.append('typedef struct{const char*name;int w,h;const char*px;}ArtSpr;')
o.append('static const unsigned char ART_SPAL[][3]={'+','.join('{%d,%d,%d}'%p for p in spal)+'};')
o.append('#define ART_SPAL_N %d'%len(spal))
o.append('static const ArtSpr ART_SPR[]={')
for n,g in sp_idx.items(): o.append(' {"%s",%d,%d,"%s"},'%(n,len(g[0]),len(g),enc2(g)))
o.append('};\n#define ART_SPR_N %d'%len(sp_idx))
o.append('static const ArtSpr ART_TILES[]={')
for n,g in tile_idx: o.append(' {"%s",16,16,"%s"},'%(n,enc2(g)))
o.append('};\n#define ART_TILES_N %d'%len(tile_idx))
o.append('static const ArtSpr ART_ITEMS[]={')
for n,g in item_idx: o.append(' {"%s",16,16,"%s"},'%(n,enc2(g)))
o.append('};\n#define ART_ITEMS_N %d'%len(item_idx))
o.append('static const unsigned char ART_COVER_PAL[][3]={'+','.join('{%d,%d,%d}'%(cpal[i*3],cpal[i*3+1],cpal[i*3+2]) for i in range(56))+'};')
o.append('#define ART_COVER_W 240\n#define ART_COVER_H 136')
o.append('static const char ART_COVER[]="'+''.join('%02x'%v for v in cidx)+'";')
o.append('static const unsigned char ART_MENU_PAL[][3]={'+','.join('{%d,%d,%d}'%(mpal[i*3],mpal[i*3+1],mpal[i*3+2]) for i in range(60))+'};')
o.append('static const char ART_MENU[]="'+''.join('%02x'%v for v in midx)+'";')
o.append('static const unsigned char ART_FONT[95][8]={')
for g in glyphs: o.append(' {'+','.join('0x%02x'%v for v in g)+'},')
o.append('};\n#endif')
open(os.path.join(ROOT,'src','assets_data.h'),'w').write('\n'.join(o)+'\n')
ids=['/* GERADO por tools/gen_assets.py - nao edite */','#ifndef ASSETS_IDS_H','#define ASSETS_IDS_H','#define T2_FIRST %d'%T2_FIRST]
for k,t in enumerate(IS.TILE2): ids.append('#define T_%s %d'%(t[0].upper(),T2_FIRST+k))
ids.append('static const unsigned char TILE2_SOLID[]={'+','.join(str(v) for v in T2_SOLID)+'};')
for k,(n,c) in enumerate(NEW_ITEMS2): ids.append('#define I_%s %d'%(c,I2_FIRST+k))
ids.append('#endif')
open(os.path.join(ROOT,'src','assets_ids.h'),'w').write('\n'.join(ids)+'\n')
print('cores',len(spal),'sprites',len(sp_idx),'tiles',len(tile_idx),'items',len(item_idx))
print('tiles:',[t[0] for t in tile_idx]); print('items:',[t[0] for t in item_idx])

# ---------- previa ----------
def sheet_of(arrs,names,cols,sc,w,h):
    rows=(len(arrs)+cols-1)//cols
    sh=Image.new('RGBA',(cols*w*sc,rows*h*sc),(40,60,50,255))
    for i,a in enumerate(arrs):
        sh.alpha_composite(Image.fromarray(a,'RGBA').resize((a.shape[1]*sc,a.shape[0]*sc),Image.NEAREST),((i%cols)*w*sc,(i//cols)*h*sc))
    return sh
sheet_of([np.array(t[1]) for t in TILES],None,12,3,16,16).save(os.path.join(HERE,'preview_tiles.png'))
sheet_of([np.array(t[1]) for t in ITEMS],None,13,3,16,16).save(os.path.join(HERE,'preview_items.png'))
