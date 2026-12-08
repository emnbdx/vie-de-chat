#!/usr/bin/env python3
# Génère gfx.c / gfx.h (tuiles, sprites, cartes, textes) pour Vie de Chat GBC.
import sys, math
import numpy as np
from PIL import Image, ImageDraw, ImageFont

FONT_PATH, OUT = sys.argv[1], sys.argv[2]

# ---------------------------------------------------------------- couleurs
cream=(253,241,228); peach=(244,216,198); white=(255,255,255); tan=(222,198,180)
woodL=(231,182,114); woodM=(222,168,98); glint=(248,220,110); woodD=(186,130,66)
tealL=(180,224,218); tealM=(143,199,192); tealD=(84,150,143)
greenL=(190,230,200); green=(104,196,136); greenD=(56,136,88)
pinkL=(251,208,218); pink=(240,120,150); brown=(128,82,52)
blueL=(164,208,244); blueM=(100,164,224)
sky=(150,212,246); yellow=(243,176,74); frame=(196,150,96)
paper=(255,250,244); ink=(74,58,54); uipink=(236,106,136)
BGP=[[cream,paper,uipink,ink],[cream,peach,white,tan],[woodL,woodM,glint,woodD],
     [cream,tealL,tealM,tealD],[cream,greenL,green,greenD],[woodL,pinkL,pink,brown],
     [woodL,blueL,blueM,brown],[cream,sky,yellow,frame]]
catD=(62,52,48); catF=(146,136,120); catW=(250,244,234)
skin=(255,220,192); hairC=(104,64,40); lilac=(178,152,232)
SPP=[[catD,catF,catW],[(244,150,166),(176,200,84),(200,70,90)],
     [hairC,skin,uipink],[hairC,lilac,skin],
     [(176,60,100),uipink,white],[ink,white,(72,170,232)],
     [brown,(184,120,64),(255,214,90)],[brown,(236,206,150),blueM]]

def rgb15(c): return (c[0]>>3)|((c[1]>>3)<<5)|((c[2]>>3)<<10)

# ---------------------------------------------------------------- tuiles
def enc_tile(t):  # t: 8x8 d'indices -> 16 octets
    out=[]
    for y in range(8):
        lo=hi=0
        for x in range(8):
            v=int(t[y][x]); lo|=(v&1)<<(7-x); hi|=((v>>1)&1)<<(7-x)
        out+= [lo,hi]
    return out

class BgAlloc:
    def __init__(s): s.tiles=[]; s.map={}
    def add(s,t):
        t=np.array(t)
        for bits,v in ((0,t),(0x20,t[:,::-1]),(0x40,t[::-1,:]),(0x60,t[::-1,::-1])):
            k=v.tobytes()
            if k in s.map: return s.ref(s.map[k],bits)
        s.map[t.tobytes()]=len(s.tiles); s.tiles.append(t)
        return s.ref(len(s.tiles)-1,0)
    def ref(s,i,bits): return (i,bits) if i<128 else (i-128,bits|0x08)
BG=BgAlloc()

def img_tiles(img,pal,tx,ty,w,h,prio=0):
    """Découpe une zone d'image RGB en tuiles; renvoie (tiles, attrs)."""
    a=np.array(img); T=[];A=[]
    for j in range(h):
        for i in range(w):
            p=pal[ty+j][tx+i] if isinstance(pal,list) else pal
            cols=BGP[p]; t=np.zeros((8,8),int)
            for y in range(8):
                for x in range(8):
                    c=tuple(a[(ty+j)*8+y,(tx+i)*8+x])
                    assert c in cols,(tx+i,ty+j,c,p)
                    t[y,x]=cols.index(c)
            idx,bits=BG.add(t); T.append(idx); A.append(bits|p|prio)
    return T,A

# ---------------------------------------------------------------- police
font=ImageFont.truetype(FONT_PATH,8)
ACC={'é':('e','ac'),'è':('e','gr'),'ê':('e','ci'),'à':('a','gr'),'â':('a','ci'),'ù':('u','gr'),
     'û':('u','ci'),'î':('i','ci'),'ô':('o','ci'),'ï':('i','di')}
MARK={'ac':["....#...","...#...."],'gr':["..#.....","...#...."],'ci':["...#....","..#.#..."],'di':["........","..#.#..."]}
def glyph(ch):
    im=Image.new("1",(8,8),0); ImageDraw.Draw(im).text((0,0),ch,font=font,fill=1)
    return np.array(im).astype(int)
def art(rows,m={'.':0,'a':1,'b':2,'c':3,'#':3,'o':1}):
    return np.array([[m[c] for c in r] for r in rows])
EXTRA={}   # char -> tile index
font_tiles=[]
for c in range(32,127):
    g=glyph(chr(c)); font_tiles.append(np.where(g>0,3,1))
def add_extra(ch,t): EXTRA[ch]=128+len(font_tiles); font_tiles.append(t)
for ch,(b,m) in ACC.items():
    g=glyph(b)
    if b=='i': g[0:2,:]=0
    for r in range(2):
        for x in range(8):
            if MARK[m][r][x]=='#': g[r,x]=1
    add_extra(ch,np.where(g>0,3,1))
add_extra('ç',np.where(glyph('ç')>0,3,1))
add_extra('×',art(["........","........",".#...#..","..#.#...","...#....","..#.#...",".#...#..","........"],{'.':1,'#':3}))
add_extra('♥',art(["oooooooo","o##o##oo","#######o","#######o","o#####oo","oo###ooo","ooo#oooo","oooooooo"],{'o':1,'#':2}))
add_extra('★',art(["ooo#oooo","ooo#oooo","o#####oo","#######o","o#####oo","o##o##oo","##ooo##o","oooooooo"],{'o':1,'#':2}))
add_extra('☆',art(["ooo#oooo","ooo#oooo","o##o##oo","#ooooo#o","o#ooo#oo","o#o#o#oo","##ooo##o","oooooooo"],{'o':1,'#':3}))
add_extra('▓',art(["........","..b.....","........","......b.","........","..b.....","........","......b."],{'.':0,'b':2}))  # fond à pois
add_extra('━',art(["oooooooo"]*6+["########","oooooooo"],{'o':1,'#':2}))
# icônes de jauge (fond 0)
ICONS=[["........",".ccc...c","cbbbc.cc","cbbbbccc","cbbbc.cc",".ccc...c","........","........"],
       ["...c....","..cbc...","..cbc...",".cbbbc..",".cbbbc..",".cbbbc..","..ccc...","........"],
       [".cc.cc..","cbbcbbc.","cbbbbbc.","cbbbbbc.",".cbbbc..","..cbc...","...c....","........"],
       ["........","........",".cccccc.","c......c","cbbbbbbc","cbbbbbbc",".cccccc.","........"],
       ["..ccc...",".cbbc...","cbbc....","cbbc....","cbbc..c.",".cbbccbc","..cbbbc.","...ccc.."]]
ICON0=128+len(font_tiles)
for ic in ICONS: font_tiles.append(art(ic))
ICONBANG=128+len(font_tiles)
font_tiles.append(art(["........","...cc...","...cc...","...cc...","...cc...","........","...cc...","........"],{'.':0,'c':2}))
BAR0=128+len(font_tiles)
for k in range(9):
    t=np.zeros((8,8),int); t[1,:]=3; t[6,:]=3; t[2:6,:k]=2; font_tiles.append(t)
assert len(font_tiles)<=128,len(font_tiles)

def enc(s):
    out=[];i=0
    s=s.replace('’',"'").replace('œ','oe').replace('…','...')
    while i<len(s):
        c=s[i]
        if c=='\n': out.append(1)
        elif c=='{': out.append(2+int(s[i+1])); i+=2
        elif c in EXTRA: out.append(EXTRA[c])
        else:
            assert 32<=ord(c)<127,(c,s); out.append(96+ord(c))
        i+=1
    return out+[0]
def wrap(s,w=18,maxl=9):
    lines=[];cur=''
    for wd in s.replace(' ?',' ?').replace(' !',' !').replace(' :',' :').split(' '):
        t=(cur+' '+wd) if cur else wd
        if len(t)>w and cur: lines.append(cur);cur=wd
        else: cur=t
    lines.append(cur)
    assert len(lines)<=maxl and all(len(l)<=w for l in lines),(s,lines)
    return '\n'.join(lines).replace(' ',' ')

# ---------------------------------------------------------------- pièce
img=Image.new("RGB",(160,144),cream); d=ImageDraw.Draw(img)
pal=[[1]*20 for _ in range(18)]
for y in (20,28,36):
    for x in range(4+(8 if y==28 else 0),160,16): d.rectangle((x,y,x+1,y+1),fill=peach)
d.rectangle((0,44,159,46),fill=white); d.line((0,47,159,47),fill=tan)
# fenêtre
d.rectangle((80,16,103,39),fill=frame); d.rectangle((82,18,101,36),fill=sky)
d.rectangle((91,18,92,36),fill=frame); d.rectangle((82,27,101,28),fill=frame)
d.ellipse((94,19,99,24),fill=cream); d.rectangle((84,32,89,33),fill=cream); d.rectangle((85,31,88,31),fill=cream)
for j in range(2,5):
    for i in range(10,13): pal[j][i]=7
# plante
d.rectangle((104,24,119,47),fill=cream)
for (x0,y0,x1,y1) in ((105,28,110,39),(113,28,118,39),(108,24,115,39)):
    d.ellipse((x0,y0,x1,y1),fill=green,outline=greenD)
d.line((111,27,111,38),fill=greenD)
d.rectangle((104,39,119,47),fill=greenL,outline=greenD); d.line((105,41,118,41),fill=green)
for j in range(3,6):
    for i in (13,14): pal[j][i]=4
# canapé
d.rectangle((8,24,71,47),fill=cream)
d.rounded_rectangle((10,24,69,44),4,fill=tealM,outline=tealD)
d.rounded_rectangle((13,27,38,38),3,fill=tealL); d.rounded_rectangle((41,27,66,38),3,fill=tealL)
d.rectangle((16,38,63,47),fill=tealL); d.line((16,38,63,38),fill=tealD); d.line((40,39,40,46),fill=tealM)
d.rounded_rectangle((8,32,17,47),3,fill=tealM,outline=tealD); d.rounded_rectangle((62,32,71,47),3,fill=tealM,outline=tealD)
d.rectangle((8,45,17,47),fill=tealM); d.rectangle((62,45,71,47),fill=tealM)
d.line((8,45,8,47),fill=tealD); d.line((17,45,17,47),fill=tealD); d.line((62,45,62,47),fill=tealD); d.line((71,45,71,47),fill=tealD)
d.line((8,47,71,47),fill=tealD)
d.rounded_rectangle((19,29,28,37),2,fill=cream,outline=tealD)
for j in range(3,6):
    for i in range(1,9): pal[j][i]=3
# parquet
d.rectangle((0,48,159,127),fill=woodL)
for k in range(5):
    y0=48+16*k; jx=(k*40+24)%64
    xs=[x for x in range(jx-64,224,64)]
    for n,x in enumerate(xs):
        if (n+k)%2==0 and k in (0,3): d.rectangle((x+1,y0,x+63,y0+14),fill=woodM)
    for x in xs: d.line((x,y0,x,y0+14),fill=woodD)
    d.line((0,y0+15,159,y0+15),fill=woodD)
    for x in range((k*24+12)%64,160,64): d.line((x,y0+4,x+2,y0+4),fill=glint)
    for x in range((k*40+44)%64,160,64): d.line((x,y0+9,x+1,y0+9),fill=woodD)
for j in range(6,16): pal[j]=[2]*20
d.rectangle((10,48,69,49),fill=woodD)
# tapis
d.rectangle((56,72,103,95),fill=woodL)
d.rounded_rectangle((56,72,103,94),5,fill=pinkL)
for x in range(60,100,4):
    d.line((x,75,x+1,75),fill=pink); d.line((x,91,x+1,91),fill=pink)
for y in range(77,91,4): d.line((59,y,59,y+1),fill=pink); d.line((100,y,100,y+1),fill=pink)
for (x,y) in ((77,80),(78,80),(81,80),(82,80),(76,81),(77,81),(78,81),(79,81),(80,81),(81,81),(82,81),(83,81),
              (76,82),(77,82),(78,82),(79,82),(80,82),(81,82),(82,82),(83,82),(77,83),(78,83),(79,83),(80,83),(81,83),(82,83),
              (78,84),(79,84),(80,84),(81,84),(79,85),(80,85)): d.point((x,y),fill=pink)
d.line((58,95,101,95),fill=brown)
for j in range(9,12):
    for i in range(7,13): pal[j][i]=5
# gamelles (zones 2x2) : croquettes (2,14) et eau (16,14)
def bowl(img,x0,y0,body,rim,level,kind):
    dd=ImageDraw.Draw(img); dd.rectangle((x0,y0,x0+15,y0+15),fill=woodL)
    dd.line((x0+2,y0+15,x0+13,y0+15),fill=brown)
    if level<0: return
    dd.polygon([(x0+1,y0+7),(x0+14,y0+7),(x0+12,y0+14),(x0+3,y0+14)],fill=body)
    dd.rectangle((x0+1,y0+6,x0+14,y0+7),fill=rim)
    if kind=='c':
        if level>=1: dd.rectangle((x0+3,y0+5,x0+12,y0+6),fill=brown)
        if level>=2:
            dd.rectangle((x0+4,y0+3,x0+11,y0+4),fill=brown); dd.rectangle((x0+6,y0+2,x0+9,y0+2),fill=brown)
            for (x,y) in ((5,4),(8,3),(10,5),(4,6),(7,5)): dd.point((x0+x,y0+y),fill=pink)
    else:
        if level==0: dd.rectangle((x0+3,y0+6,x0+12,y0+6),fill=brown)
        if level>=1: dd.rectangle((x0+3,y0+6,x0+12,y0+6),fill=blueM)
        if level>=2: dd.rectangle((x0+2,y0+5,x0+13,y0+6),fill=blueL); dd.line((x0+4,y0+5,x0+6,y0+5),fill=woodL)
    dd.rectangle((x0+6,y0+10,x0+9,y0+11),fill=rim)
def litter(img,n):
    dd=ImageDraw.Draw(img); dd.rectangle((112,48,143,63),fill=woodL)
    dd.rounded_rectangle((112,49,143,62),3,fill=blueM); dd.rectangle((113,50,142,50),fill=blueL)
    dd.rounded_rectangle((115,51,140,56),2,fill=woodL)
    for (x,y) in ((118,53),(124,55),(131,52),(136,54),(128,54)): dd.point((x,y),fill=brown)
    for (x,y) in ((119,52),(133,53),(126,52))[:n]:
        dd.rectangle((x,y+1,x+4,y+3),fill=brown); dd.rectangle((x+1,y,x+3,y),fill=brown)
    dd.rectangle((112,57,143,62),fill=blueM); dd.line((114,58,141,58),fill=blueL)
    dd.rectangle((126,60,129,61),fill=blueL)
    for x in (125,127,130): dd.point((x,59),fill=blueL)
    dd.line((113,63,142,63),fill=brown)
    dd.point((112,62),fill=woodL); dd.point((143,62),fill=woodL)
for i in (2,3):
    for j in (14,15): pal[j][i]=5
for i in (16,17):
    for j in (14,15): pal[j][i]=6
for i in range(14,18):
    for j in (6,7): pal[j][i]=6
bowl(img,16,112,pink,pinkL,2,'c'); bowl(img,128,112,blueM,blueL,2,'e'); litter(img,0)
room_img=img.copy()
room_T,room_A=img_tiles(img,pal,0,2,20,14)
SP=128
room_map=[SP]*40+room_T+[SP]*40; room_attr=[0]*40+room_A+[0]*40
for i in range(14,18): room_attr[7*20+i]|=0x80
# variantes dynamiques
def variant(fn,tx,ty,w,h,p,prio=0):
    im=img.copy(); fn(im); return img_tiles(im,p,tx,ty,w,h,prio)
croq_v=[variant(lambda im,l=l: bowl(im,16,112,pink,pinkL,l,'c'),2,14,2,2,5) for l in (0,1,2,-1)]
eau_v=[variant(lambda im,l=l: bowl(im,128,112,blueM,blueL,l,'e'),16,14,2,2,6) for l in (0,1,2,-1)]
lit_v=[variant(lambda im,n=n: litter(im,n),14,6,4,1,6) for n in range(4)]
pim=Image.new("RGB",(16,8),woodL); pd=ImageDraw.Draw(pim)
pd.ellipse((1,1,14,6),fill=glint,outline=woodD); pd.line((4,3,7,3),fill=woodL)
puddle_T,puddle_A=img_tiles(pim,2,0,0,2,1)
# logo
lim=Image.new("L",(160,24),0); ld=ImageDraw.Draw(lim); x=6
for ch in "Vie de Chat":
    if ch==' ': x+=8; continue
    g=glyph(ch)
    for yy in range(8):
        for xx in range(8):
            if g[yy,xx]: ld.rectangle((x+xx*2,3+yy*2,x+xx*2+1,4+yy*2),fill=2)
    x+=14
la=np.array(lim).astype(int); lo=la.copy()
for y in range(24):
    for xx in range(160):
        if la[y,xx]==0:
            for dx,dy in ((1,0),(-1,0),(0,1),(0,-1),(1,1),(-1,1),(1,-1),(-1,-1),(0,-2),(1,2),(0,2),(-1,2)):
                X,Y=xx+dx,y+dy
                if 0<=X<160 and 0<=Y<24 and la[Y,X]==2: lo[y,xx]=3;break
logo_T=[];logo_A=[]
for j in range(3):
    for i in range(20):
        idx,bits=BG.add(lo[j*8:j*8+8,i*8:i*8+8]); logo_T.append(idx); logo_A.append(bits)
# carte de titre
wallrow=lambda r:[room_map[r*20+18+(i%2)] for i in range(20)]
wallatt=lambda r:[room_attr[r*20+18+(i%2)] for i in range(20)]
title_map=[];title_attr=[]
for r in range(18):
    if r<7: title_map+=wallrow(2+(r%3)); title_attr+=wallatt(2+(r%3))
    elif r==7: title_map+=wallrow(5); title_attr+=wallatt(5)
    elif r<16:
        rr=r if r>=8 else 8
        row=room_map[rr*20:rr*20+20]; at=room_attr[rr*20:rr*20+20]
        title_map+=row; title_attr+=at
    else: title_map+=[SP]*20; title_attr+=[0]*20
for j in range(3):
    title_map[(1+j)*20:(2+j)*20]=logo_T[j*20:(j+1)*20]; title_attr[(1+j)*20:(2+j)*20]=logo_A[j*20:(j+1)*20]
print("tuiles de décor:",len(BG.tiles)); assert len(BG.tiles)<=256

# ---------------------------------------------------------------- sprites
class SpAlloc:
    def __init__(s): s.cells=[]; s.map={}
    def add(s,c):
        k=c.tobytes()
        if k not in s.map: s.map[k]=len(s.cells); s.cells.append(c.copy())
        i=s.map[k]
        return ((i*2),0) if i<64 else ((i-64)*2,0x08)
SPA=SpAlloc(); PARTS=[]
def L(): return Image.new("L",(24,32),0)
def A(im): return np.array(im).astype(int)
def outline(g,col=1):
    out=g.copy(); H,W=g.shape
    for y in range(H):
        for x in range(W):
            if g[y,x]==0:
                for dx,dy in ((1,0),(-1,0),(0,1),(0,-1)):
                    X,Y=x+dx,y+dy
                    if 0<=X<W and 0<=Y<H and g[Y,X]!=0: out[y,x]=col;break
    return out
def comp(dst,src): m=src!=0; dst[m]=src[m]
def emit(layer,palidx,grid=None):
    """Découpe une couche (indices 0-3) en cellules 8x16. Renvoie des parts."""
    ys,xs=np.nonzero(layer); parts=[]
    if len(xs)==0: return parts
    H,W=layer.shape
    x0=0 if grid else xs.min(); y0=grid[0] if grid else ys.min(); y1=grid[1] if grid else ys.max()
    y=y0
    while y<=y1:
        x=x0
        while x<=xs.max():
            c=np.zeros((16,8),int)
            sub=layer[y:min(y+16,H),x:min(x+8,W)]; c[:sub.shape[0],:sub.shape[1]]=sub
            if c.any():
                t,b=SPA.add(c); parts.append((x,y,t,palidx|b))
            x+=8
        y+=16
    return parts
FR={}
def frame(name,parts): FR[name]=(len(PARTS),len(parts)); PARTS.extend(parts)

def cat_canvas(tail='idle',ears='up',eyes='open',mouth='n',head=(0,0),legs=0):
    C=np.zeros((32,24),int); oy=1
    im=L(); dd=ImageDraw.Draw(im)
    pts={'idle':[(4,25),(2,22),(2,17),(4,14)],'up':[(4,25),(3,20),(3,12),(5,10),(7,11)],
         'low0':[(4,25),(1,26),(0,23)],'low1':[(4,26),(1,28),(0,30)],'walk':[(4,24),(1,21),(1,17)]}[tail]
    dd.line([(x,y+oy) for x,y in pts],fill=2,width=2)
    t=A(im)
    for y in range(32):
        for x in range(24):
            if t[y,x] and (x+y)%3==0: t[y,x]=1
    comp(C,outline(t))
    im=L(); dd=ImageDraw.Draw(im)
    for x in ([3,7,12,15],[2,8,11,16],[4,6,13,14])[legs]:
        dd.rectangle((x,26+oy,x+2,29+oy),fill=2); dd.rectangle((x,29+oy,x+2,29+oy),fill=3)
    dd.ellipse((2,19+oy,17,28+oy),fill=2); dd.ellipse((6,25+oy,13,28+oy),fill=3)
    for sx in (5,8,11): dd.line((sx,19+oy,sx+1,23+oy),fill=1)
    comp(C,outline(A(im)))
    hx,hy=head; hy+=oy
    im=L(); dd=ImageDraw.Draw(im)
    if ears=='up':
        dd.polygon([(9+hx,14+hy),(10+hx,6+hy),(14+hx,10+hy)],fill=2); dd.polygon([(16+hx,10+hy),(20+hx,6+hy),(21+hx,14+hy)],fill=2)
        dd.line((10+hx,8+hy,11+hx,10+hy),fill=4); dd.line((20+hx,8+hy,19+hx,10+hy),fill=4)
    else:
        dd.polygon([(10+hx,13+hy),(6+hx,11+hy),(11+hx,10+hy)],fill=2); dd.polygon([(20+hx,13+hy),(23+hx,11+hy),(19+hx,10+hy)],fill=2)
    dd.ellipse((8+hx,10+hy,22+hx,22+hy),fill=2)
    h=A(im); mask=h!=0
    im2=L(); ImageDraw.Draw(im2).ellipse((11+hx,17+hy,19+hx,23+hy),fill=3); mz=A(im2); h[(mz!=0)&mask]=3
    def P(x,y,v):
        if 0<=y+hy<32 and 0<=x+hx<24: h[y+hy,x+hx]=v
    for (x,y) in ((13,10),(13,11),(15,10),(15,11),(15,12),(17,10),(17,11),(9,15),(9,17),(21,15),(21,17)): P(x,y,1)
    for ex in (10,18):
        if eyes=='open':
            for yy,row in enumerate(([3,1,1],[1,1,5],[1,5,5])):
                for xx,v in enumerate(row): P(ex+xx,14+yy,v)
        elif eyes=='angry':
            for yy,row in enumerate(([1,1,0],[1,1,5],[0,5,5]) if ex==18 else ([0,1,1],[1,1,5],[5,5,0])):
                for xx,v in enumerate(row):
                    if v: P(ex+xx,14+yy,v)
        elif eyes=='closed':
            P(ex,16,1);P(ex+1,15,1);P(ex+2,16,1)
        elif eyes=='sleep':
            P(ex,15,1);P(ex+1,16,1);P(ex+2,15,1)
        elif eyes=='squint':
            s=1 if ex==10 else -1; cx=ex+1
            P(cx-s,14,1);P(cx,15,1);P(cx-s,16,1)
    P(14,18,4);P(15,18,4);P(16,18,4);P(15,19,4)
    if mouth=='open':
        for (x,y) in ((14,20),(15,20),(16,20),(14,21),(15,21),(16,21)): P(x,y,6)
        P(15,22,6)
    else: P(14,20,1);P(16,20,1);P(13,19,1);P(17,19,1)
    P(10,19,4);P(20,19,4)
    comp(C,outline(h))
    return C
def sleep_canvas():
    C=np.zeros((32,24),int); im=L(); dd=ImageDraw.Draw(im)
    dd.ellipse((5,21,22,30),fill=2)
    for sx in (11,14,17,20): dd.line((sx,21,sx+1,25),fill=1)
    dd.line((21,29,9,30),fill=2,width=2)
    b=A(im)
    for x in range(9,22):
        for y in (29,30,31):
            if y<32 and b[y,x]==2 and x%3==0: b[y,x]=1
    comp(C,outline(b))
    im=L(); dd=ImageDraw.Draw(im)
    dd.polygon([(2,20),(3,15),(6,18)],fill=2); dd.polygon([(8,18),(11,15),(12,20)],fill=2)
    dd.ellipse((1,17,13,28),fill=2); h=A(im); mask=h!=0
    im2=L(); ImageDraw.Draw(im2).ellipse((4,23,10,29),fill=3); h[(A(im2)!=0)&mask]=3
    for (x,y,v) in ((3,22,1),(4,23,1),(5,22,1),(9,22,1),(10,23,1),(11,22,1),(7,24,4),(6,24,4),(8,24,4),(7,25,4),(6,19,1),(8,19,1),(7,18,1),(2,25,4),(12,25,4),(3,17,4),(11,17,4)):
        h[y,x]=v
    comp(C,outline(h)); return C
def cat_frame(name,C):
    base=np.where(C==4,2,np.where((C==5)|(C==6),1,np.where(C<=3,C,0)))
    ov=np.where(C==4,1,np.where(C==5,2,np.where(C==6,3,0)))
    frame(name,emit(ov,1)+emit(base,0,grid=(0,31)))
CATF=[('IDLE',dict()),('WALK0',dict(legs=1,tail='walk')),('WALK1',dict(legs=2,tail='walk')),
      ('EAT0',dict(head=(1,7),tail='walk')),('EAT1',dict(head=(1,6),tail='walk',eyes='closed')),
      ('ANGRY0',dict(ears='flat',eyes='angry',tail='low0')),('ANGRY1',dict(ears='flat',eyes='angry',tail='low1')),
      ('HAPPY',dict(tail='up')),('PURR',dict(tail='up',eyes='closed')),
      ('SQUINT',dict(eyes='squint',tail='walk')),('MEOW',dict(mouth='open'))]
CANV={}
for n,kw in CATF: CANV['C_'+n]=cat_canvas(**kw); cat_frame('C_'+n,CANV['C_'+n])
CANV['C_SLEEP']=sleep_canvas(); cat_frame('C_SLEEP',CANV['C_SLEEP'])

def girl_canvas(pose='stand',face='n',legs=0):
    # indices: 1 foncé, 2 peau, 3 rose, 4 lilas ; centre x=12
    C=np.zeros((32,24),int); im=L(); dd=ImageDraw.Draw(im)
    # bas du corps
    ly=[26,26]
    if legs==1: ly=[25,26]
    if legs==2: ly=[26,25]
    for i,x in enumerate((9,13)):
        dd.rectangle((x,ly[i],x+1,ly[i]+3),fill=2); dd.rectangle((x-1,ly[i]+4,x+2,ly[i]+5),fill=1)
    dd.polygon([(9,16),(14,16),(17,26),(6,26)],fill=4); dd.line((9,17,14,17),fill=3)
    dd.line((8,23,15,23),fill=3)
    if pose=='stand': dd.line((8,17,6,22),fill=2,width=2); dd.line((15,17,17,22),fill=2,width=2)
    elif pose=='up': dd.line((8,18,5,10),fill=2,width=2); dd.line((15,18,18,10),fill=2,width=2); dd.line((5,10,5,3),fill=2,width=2); dd.line((18,10,18,3),fill=2,width=2)
    elif pose=='pet': dd.line((14,18,21,21),fill=2,width=2); dd.line((11,20,20,24),fill=2,width=2)
    elif pose=='ouch': dd.line((8,18,4,14),fill=2,width=2); dd.line((15,18,19,14),fill=2,width=2)
    b=A(im); b[:16,:]=np.where(b[:16,:]==2,2,0) if pose in('up','ouch') else 0
    low=outline(b); low[:16,:]=np.where(b[:16,:]!=0,b[:16,:],0)
    comp(C,low)
    # tête
    im=L(); dd=ImageDraw.Draw(im)
    dd.ellipse((3,7,6,14),fill=1); dd.ellipse((17,7,20,14),fill=1)
    dd.ellipse((5,1,18,14),fill=1)
    dd.ellipse((6,5,17,14),fill=2)
    dd.pieslice((5,1,18,12),180,360,fill=1)
    dd.rectangle((4,6,5,7),fill=3); dd.rectangle((18,6,19,7),fill=3)
    h=A(im)
    def P(x,y,v): h[y,x]=v
    for x in (9,10,11,12,13,14): P(x,7,1 if x in(9,14) else 2)
    P(8,8,1);P(15,8,1)
    if face=='n':
        for ex in (9,14): P(ex,10,1);P(ex,11,1)
        P(11,13,1);P(12,13,1)
    elif face=='happy':
        for ex in (8,13): P(ex,11,1);P(ex+1,10,1);P(ex+2,11,1)
        P(11,13,1);P(12,13,1);P(10,12,1);P(13,12,1)
    elif face=='ouch':
        P(8,9,1);P(9,10,1);P(8,11,1);P(15,9,1);P(14,10,1);P(15,11,1)
        P(11,12,1);P(12,12,1);P(11,13,1);P(12,13,1)
    P(8,12,3);P(15,12,3)
    top=outline(h); top[16:,:]=0
    m=top!=0
    if pose in('up','ouch'):
        keep=(C!=0)&(~m); T=np.where(m,top,0); C[:16,:]=np.where(m[:16,:],T[:16,:],C[:16,:])
    else: comp(C,top)
    return C
def girl_frame(name,C):
    top=np.where(C[:16]<=3,C[:16],0); t=np.zeros((32,24),int); t[:16]=top
    bm={0:0,1:1,4:2,2:3,3:2}
    b=np.zeros((32,24),int)
    for y in range(16,32):
        for x in range(24): b[y,x]=bm[int(C[y,x])]
    frame(name,emit(t,2,grid=(0,15))+emit(b,3,grid=(16,31)))
GIRLF=[('STAND',dict()),('WALK0',dict(legs=1)),('WALK1',dict(legs=2)),('UP',dict(pose='up',face='happy')),
       ('PET',dict(pose='pet',face='happy')),('OUCH',dict(pose='ouch',face='ouch'))]
for n,kw in GIRLF: CANV['G_'+n]=girl_canvas(**kw); girl_frame('G_'+n,CANV['G_'+n])

def small(name,rows,palidx,m={'.':0,'a':1,'b':2,'c':3}):
    a=np.zeros((16,len(rows[0])),int)
    for y,r in enumerate(rows):
        for x,c in enumerate(r): a[y,x]=m[c]
    frame(name,emit(a,palidx,grid=(0,15)))
small('X_HEART',[".aa.aa..","abbabba.","abcbbba.","abbbbba.",".abbba..","..aba...","...a...."],4)
small('X_Z',["........",".aaaaa..","....a...","...a....","..a.....",".aaaaa.."],5)
small('X_SPARK',["...c....","...c....","..cbc...","ccbbbcc.","..cbc...","...c....","...c...."],6)
small('X_SLASH',["..a..a..a","..a..a..a",".a..a..a.",".a..a..a.","a..a..a..","a..a..a.."][0:6] and
      ["..a..a.a","..a..a.a",".a..a.a.",".a..a.a.","a..a.a..","a..a.a..","a..a.a.."],4)
small('X_CURSOR',["aaaaaaa.","abbbbba.",".abbba..","..aba...","...a...."],4)
small('X_ICROQ',["........","..aaa..a",".abbbaab",".abcbbbb",".abbbaab","..aaa..a"],6)
small('X_IEAU',["...a....","..aca...","..aca...",".accca..",".acbca..",".accca..","..aaa..."],5)
small('X_ILIT',["........","........",".abbbba.","acbbbbca","acccccca","acccccca",".aaaaaa."],7)
small('X_IDODO',["..aaa...",".abba...","abba....","abba....","abba..a.",".abbaaba","..abbba.","...aaa.."],3)
bim=Image.new("L",(16,16),0); bd=ImageDraw.Draw(bim)
bd.ellipse((0,0,15,12),fill=2,outline=1); bd.rectangle((3,13,4,14),fill=2); bd.point((1,15),fill=2)
bb=A(bim); bb2=outline(bb); bb2[bb!=0]=bb[bb!=0]
frame('X_BUBBLE',emit(bb2,5,grid=(0,15)))
def bowl_sprite(name,palidx):
    im=Image.new("L",(16,16),0); dd=ImageDraw.Draw(im)
    dd.polygon([(1,3),(14,3),(12,9),(3,9)],fill=2); dd.rectangle((1,1,14,2),fill=3); dd.rectangle((6,5,9,6),fill=3)
    a=A(im); o=outline(a); frame(name,emit(o,palidx,grid=(0,15)))
bowl_sprite('X_BCROQ',4); bowl_sprite('X_BEAU',5)
ncell=len(SPA.cells); print("cellules sprite:",ncell); assert ncell<=128

# ---------------------------------------------------------------- aperçu
def preview(path):
    names=list(CANV); S=5; W=len(names)*26*S; im=Image.new("RGB",(W,34*S),(231,182,114))
    for i,n in enumerate(names):
        C=CANV[n]
        for y in range(32):
            for x in range(24):
                v=int(C[y,x])
                if not v: continue
                if n[0]=='C': col={1:catD,2:catF,3:catW,4:SPP[1][0],5:SPP[1][1],6:SPP[1][2]}[v]
                else: col={1:hairC,2:skin,3:uipink if y<16 else lilac,4:lilac}[v]
                im.paste(col,((i*26+x+1)*S,(y+1)*S,(i*26+x+2)*S,(y+2)*S))
    im.save(path)
preview(OUT+"/prev_sprites.png"); room_img.resize((640,576),Image.NEAREST).save(OUT+"/prev_room.png")

# ---------------------------------------------------------------- horloge
cf=np.ones((48,48),int); cim=Image.new("L",(48,48),1); cd=ImageDraw.Draw(cim)
cd.ellipse((0,0,47,47),fill=0,outline=3); cd.ellipse((1,1,46,46),outline=3)
cf=A(cim)
DIG=["###.#.###.###.#.#.###.###.###.###.###","#.#.#...#...#.#.#.#...#.....#.#.#.#.#","#.#.#.###.###.###.###.###...#.###.###","#.#.#.#.....#...#...#.#.#...#.#.#...#","###.#.###.###...#.###.###...#.###.###"]
DW=[3,1,3,3,3,3,3,3,3,3]; DX=[0,4,6,10,14,18,22,26,30,34]
def tiny(n):
    s=str(n); w=sum(DW[int(c)] for c in s)+len(s)-1; g=np.zeros((5,w),int); x=0
    for c in s:
        k=int(c)
        for yy in range(5):
            for xx in range(DW[k]):
                if DIG[yy][DX[k]+xx]=='#': g[yy,x+xx]=1
        x+=DW[k]+1
    return g
for n in range(1,13):
    a=n/12*2*math.pi; cx=23.5+math.sin(a)*17.5; cy=23.5-math.cos(a)*17.5; g=tiny(n)
    x0=int(round(cx-g.shape[1]/2)); y0=int(round(cy-2.5))
    for yy in range(5):
        for xx in range(g.shape[1]):
            if g[yy,xx]: cf[y0+yy,x0+xx]=3
for k in range(60):
    if k%5:
        a=k/60*2*math.pi; cf[int(round(23.5-math.cos(a)*21.5)),int(round(23.5+math.sin(a)*21.5))]=3
clock_data=[]
for j in range(6):
    for i in range(6): clock_data+=enc_tile(cf[j*8:j*8+8,i*8:i*8+8])
sin_t=[int(round(math.sin(i/144*2*math.pi)*127)) for i in range(144)]
# ciel
def mixc(a,b,t): return tuple(int(a[i]+(b[i]-a[i])*t) for i in range(3))
D,U,N=sky,(248,184,140),(58,63,115); sky_t=[]
for i in range(16):
    p=(i+.5)/16
    c=D if p<.55 else mixc(D,U,(p-.55)/.15) if p<.7 else mixc(U,N,(p-.7)/.12) if p<.82 else N if p<.95 else mixc(N,D,(p-.95)/.05)
    sky_t.append(rgb15(c))

# ---------------------------------------------------------------- textes
TXT={
 'T_HINT_A':"A:", 'T_HINT_B':"B:",
 'L_SAUTER':"Sauter",'L_MANGER':"Manger",'L_BOIRE':"Boire",'L_LITIERE':"Litière",'L_SIESTE':"Sieste",
 'L_CALIN':"Câlin",'L_REMPLIR':"Remplir",'L_NETTOYER':"Nettoyer",'L_ESSUYER':"Essuyer",'L_MIAOU':"Miaou",'L_APPELER':"Appeler",
 'T_JOUR':"Jour",'T_OBSERVE':"  Observe ton chat  ",
 'S_CHAT':"Tu joues le chat.",'S_FILLE':"Tu joues la fille.",
 'S_MIAOU':"Miaou !",'S_VIENS':"Minou, viens !",'S_DORT':"Chut, il dort...",'S_FLAQUE':"Oh non, une flaque !",
 'S_VOILA':"Et voilà !",'S_PASASSEZ':"Pas assez...",'S_PROPRE':"Tout propre !",'S_RESTE':"Il en reste...",
 'S_QCROQ':"Plus de croquettes ?",'S_QEAU':"Plus d'eau ?",'S_QLIT':"La litière est sale?",'S_OUI':"Oui Minou ?",
 'S_MANGE':"Il mange !",'S_BOIT':"Il boit !",'S_DEDANS':"Il est dedans !",'S_VITE':"Vite, vite !",'S_OCCUPE':"Occupé...",
 'S_RONRON':"Ronron...",'S_NOUVJOUR':"Un nouveau jour !",
 'H_LIT1':"Litière pleine : 3 !",'H_LIT2':"Le chat n'ira plus.",
 'H_SALE1':"Litière trop sale !",'H_SALE2':"SELECT : nettoie-la.",
 'H_CROQ1':"Plus de croquettes !",'H_REMP2':"SELECT : remplis-la.",'H_EAU1':"Plus d'eau !",
 'H_FAIM1':"Il avait trop faim !",'H_FAIM2':"Nourris-le d'abord.",
 'H_PREV1':"Aïe ! Il a prévenu :",'H_PREV2':"oreilles plates=non.",
 'H_JAUGE1':"Plus de jauges !",'H_JAUGE2':"Observe ton chat.",
 'D_CROQ':"Défi croquettes",'D_EAU':"Défi eau",'D_HEURE':"Défi horloge",'D_VETO':"Question du véto",
 'D_BRAVO':"Bravo !",'D_RATE':"Pas tout à fait...",
 'Q_CROQ':"Une portion pèse\n{0} g. Tu verses\n{1} portions.\nCombien de grammes\nen tout ?",
 'Q_SAC':"Le sac contient\n{0} g. Tu verses\n{1} g.\nCombien reste-t-il\ndans le sac ?",
 'Q_BOL':"Le bol plein fait\n{0} ml. Il reste\n{1} ml dedans.\nCombien faut-il\nverser en plus ?",
 'Q_JOURS':"Le chat boit {0} ml\nd'eau par jour.\nCombien boit-il\nen {1} jours ?",
 'Q_HEURE':"Quelle heure ?",
 'E_MUL':"{1} × {0} = {2}",'E_SUB':"{0} - {1} = {2}",
 'E_HEURE':"La petite : {0} h\nLa grande : {1} min",'E_PILE':"La petite : {0} h\nLa grande : pile !",
 'F_VALIDER':"< > puis A",'F_CONT':"A : continuer",
 'U_G':" g",'U_ML':" ml",'C_VRAI':"Vrai",'C_FAUX':"Faux",
 'B_FIN':"Fin du jour",'B_REPAS':"Repas",'B_BOIRE':"Boissons",'B_CALIN':"Câlins",'B_GRIFFE':"Griffures",
 'B_ACC':"Accidents",'B_DEFI':"Défis",'B_VETO':"A : question véto",
 'B_T1':"Avant un câlin,\nregarde sa queue.",'B_T2':"Nettoie la litière\navant 3 crottes.",
 'B_T3':"Prends ton temps\npour les calculs.",'B_T4':"Journée parfaite,\nquel duo !",
 'B_DEMAIN':"Demain : plus de\njauges. Observe !",
 'P_PAUSE':"Pause",'P_1':"START : reprendre",'P_2':"B : recommencer",'P_3':"SELECT : changer\nde personnage",
 'I_SUB':"Soigne ton chat !",'I_START':"  Appuie sur START  ",'I_REC':"Record :",'I_BLANK':"                    ",
}
VETO=[("Le chocolat est dangereux pour les chats.",1,"Il est toxique pour eux, même un petit peu."),
 ("Un chat adulte a besoin de lait de vache.",0,"Il le digère mal. De l'eau fraîche suffit."),
 ("Un chat qui cligne lentement des yeux te fait confiance.",1,"C'est son sourire à lui. Réponds pareil !"),
 ("Un chat qui remue vite la queue est content, comme un chien.",0,"Queue qui fouette veut dire : je suis agacé."),
 ("Les oreilles couchées en arrière veulent dire : laisse-moi.",1,"Il a peur ou il est énervé. Attends un peu."),
 ("Le lys est une plante toxique pour les chats.",1,"Même son pollen est dangereux pour lui."),
 ("Un chat adulte dort souvent plus de 12 heures par jour.",1,"Il garde ses forces, en petit chasseur."),
 ("Il faut nettoyer la litière tous les jours.",1,"Le chat est propre : il refuse une litière sale."),
 ("Les chats voient dans le noir complet.",0,"Il leur faut un tout petit peu de lumière."),
 ("Un chat ronronne seulement quand il est content.",0,"Il ronronne aussi quand il a mal ou peur."),
 ("Les moustaches aident le chat à sentir ce qui l'entoure.",1,"Ce sont les vibrisses. On ne les coupe jamais."),
 ("On peut donner de l'oignon à un chat.",0,"L'oignon et l'ail sont toxiques pour lui."),
 ("Le chat est un carnivore.",1,"Il a besoin de viande pour rester en forme."),
 ("Un chat a besoin d'eau fraîche tous les jours.",1,"On change l'eau et on lave le bol chaque jour."),
 ("Il faut réveiller un chat qui dort pour jouer.",0,"Laisse-le dormir : il viendra jouer tout seul."),
 ("Une queue dressée bien droite veut dire : content de te voir.",1,"C'est sa façon de te dire bonjour.")]
for k,v in TXT.items():
    for l in v.split('\n'): assert len(l.replace('{0}','000').replace('{1}','000').replace('{2}','000'))<=20,(k,l)

# ---------------------------------------------------------------- sortie C
def arr(name,vals,typ="uint8_t",per=20):
    s="const %s %s[]={\n"%(typ,name)
    for i in range(0,len(vals),per): s+=" "+",".join(str(int(v)) for v in vals[i:i+per])+",\n"
    return s+"};\n"
c='#include "gfx.h"\n'; h='#ifndef GFX_H\n#define GFX_H\n#include <gb/gb.h>\n#include <stdint.h>\n'
h+="typedef struct { int8_t dx, dy; uint8_t tile, prop; } Part;\n"
def put(name,vals,typ="uint8_t",per=20):
    global c,h; c+=arr(name,vals,typ,per); h+="extern const %s %s[%d];\n"%(typ,name,len(vals))
bt=[]
for t in BG.tiles: bt+=enc_tile(t)
n0=min(128,len(BG.tiles)); n1=len(BG.tiles)-n0
put("bg_tiles0",bt[:n0*16],per=16); h+="#define BG_N0 %d\n#define BG_N1 %d\n"%(n0,n1)
if n1: put("bg_tiles1",bt[n0*16:],per=16)
ft=[]
for t in font_tiles: ft+=enc_tile(t)
put("font_tiles",ft,per=16); h+="#define FONT_N %d\n"%len(font_tiles)
st=[]
for cell in SPA.cells: st+=enc_tile(cell[:8])+enc_tile(cell[8:])
put("sp_tiles",st,per=16); h+="#define SP_CELLS %d\n"%ncell
put("room_map",room_map); put("room_attr",room_attr); put("title_map",title_map); put("title_attr",title_attr)
for nm,v in (("croq",croq_v),("eau",eau_v),("lit",lit_v)):
    put(nm+"_vt",[x for T,A_ in v for x in T]); put(nm+"_va",[x for T,A_ in v for x in A_])
put("puddle_t",puddle_T); put("puddle_a",puddle_A)
put("bg_pal",[rgb15(x) for p in BGP for x in p],"uint16_t",4)
put("sp_pal",[rgb15(x) for p in SPP for x in [(0,0,0)]+p],"uint16_t",4)
put("sky_t",sky_t,"uint16_t",8); put("sin_t",sin_t,"int8_t",12); put("clock_face",clock_data,per=16)
c+="const Part parts[]={\n"+"".join(" {%d,%d,%d,%d},\n"%p for p in PARTS)+"};\n"; h+="extern const Part parts[%d];\n"%len(PARTS)
for i,(n,(s,k)) in enumerate(FR.items()): h+="#define %s_S %d\n#define %s_N %d\n"%(n,s,n,k)
catn=['C_'+n for n,_ in CATF]+['C_SLEEP']; girln=['G_'+n for n,_ in GIRLF]
put("cat_fs",[FR[n][0] for n in catn]); put("cat_fn",[FR[n][1] for n in catn])
put("girl_fs",[FR[n][0] for n in girln]); put("girl_fn",[FR[n][1] for n in girln])
for i,n in enumerate(catn): h+="#define F%s %d\n"%(n,i)
for i,n in enumerate(girln): h+="#define F%s %d\n"%(n,i)
for k,v in TXT.items(): put(k,enc(v))
vq=[];ve=[]
for i,(q,a,e) in enumerate(VETO):
    put("VQ%d"%i,enc("Vrai ou faux ?\n"+wrap(q,18,5))); put("VE%d"%i,enc(wrap(e,18,3)))
c+="const uint8_t* const veto_q[]={"+",".join("VQ%d"%i for i in range(len(VETO)))+"};\n"
c+="const uint8_t* const veto_e[]={"+",".join("VE%d"%i for i in range(len(VETO)))+"};\n"
h+="extern const uint8_t* const veto_q[%d];\nextern const uint8_t* const veto_e[%d];\n#define VETO_N %d\n"%(len(VETO),len(VETO),len(VETO))
put("veto_a",[a for _,a,_ in VETO])
h+="#define T_SP 128\n#define T_BACK %d\n#define T_LINE %d\n#define T_HEART %d\n#define T_STAR %d\n#define T_STAR0 %d\n#define T_ICON0 %d\n#define T_BANG %d\n#define T_BAR0 %d\n"%(
    EXTRA['▓'],EXTRA['━'],EXTRA['♥'],EXTRA['★'],EXTRA['☆'],ICON0,ICONBANG,BAR0)
h+="#endif\n"
open(OUT+"/gfx.c","w").write(c); open(OUT+"/gfx.h","w").write(h)
print("parts:",len(PARTS),"octets données ~",len(bt)+len(ft)+len(st))
