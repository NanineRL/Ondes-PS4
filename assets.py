"""Build the font atlas and package icon. Run from the repository root."""
from PIL import Image, ImageFont, ImageDraw
from pathlib import Path
import math
from itertools import groupby
a=Path('assets')
a.mkdir(exist_ok=True)
def font(size,weight):
    f=ImageFont.truetype("third_party/Manrope.ttf",size)
    f.set_variation_by_axes([weight])
    return f
img=Image.new("L",(2048,2048))
draw=ImageDraw.Draw(img)
x=y=row=0
with open('src/font.h','w') as fp:
    fp.write('static const unsigned short glyphs[5][224][4]={\n')
    for size,wt in [(24,620),(29,760),(44,800),(60,790),(20,800)]:
        f=font(size,wt)
        fp.write('{\n')
        for c in range(32,256):
            letter=chr(c) if c<127 or c>=160 else ' '
            w=int(f.getlength(letter)+.5);h=int(size*1.6)
            if x+w+10>img.width: x=0;y+=row;row=0
            assert y+h<img.height
            draw.text((x+4,y+size+2),letter,fill=255,font=f,anchor="ls")
            fp.write('{%d,%d,%d,%d},'%(x,y,w,h))
            if c%8==7:fp.write('\n')
            row=max(row,h+1);x+=w+10
        fp.write('},\n')
    fp.write('};\n')

# Monochrome UI symbols share the same atlas as the font. Coordinates
# use a 40-unit square and round stroke caps for readability on a TV.
assert y+row<1490
glyph_names="HOME FIND HEART HISTORY EYE PLAY CROSS CIRCLE BOX TRIANGLE SOUND MUTE CHECK BACK ERASE LEFT_RIGHT UP_DOWN SCREEN DOWN PAUSE GO STAR".split()
def symbol(name):
    u=6
    m=Image.new("L",(40*u,40*u))
    pen=ImageDraw.Draw(m)
    def xy(v):return tuple(round(n*u) for n in v)
    def line(points,w=3):
        pts=[xy(p) for p in points]
        pen.line(pts,255,round(w*u),joint="curve")
        r=w*u/2
        for px,py in pts:
            pen.ellipse((px-r,py-r,px+r,py+r),255)
    def circle(x,y,r,w=3):
        b=xy((x-r,y-r,x+r,y+r))
        if w:pen.ellipse(b,outline=255,width=round(u*w))
        else:pen.ellipse(b,fill=255)
    def path(points):
        pen.polygon([xy(p) for p in points],255)
    def curve(cx,cy,r,begin,end,wt=3):
        line([(cx+r*math.cos(math.radians(t)),cy+r*math.sin(math.radians(t))) for t in range(begin,end+1,2)],wt)
    if name=="HOME":
        line([(5,16),(20,4),(35,16),(35,32),(32,35),(25,35),(25,24),(15,24),(15,35),(8,35),(5,32),(5,16)])
    if name=="FIND":
        circle(17,17,14);line([(27,27),(36,36)],3.5)
    if name in ("HEART","STAR"):
        heart=[]
        for i in range(121):
            t=i*math.pi/60
            heart.append((20+16*math.sin(t)**3,18-(13*math.cos(t)-5*math.cos(2*t)-2*math.cos(3*t)-math.cos(4*t))))
        if name=="STAR":path(heart)
        else:line(heart)
    if name=="HISTORY":
        curve(20,20,15,200,508)
        line([(4,7),(5,16),(14,15)]);line([(20,11),(20,20),(26,24)])
    if name=="EYE":
        line([(3+34*i/40,20+sign*11*math.sin(math.pi*i/40)) for sign in (-1,1) for i in (range(41) if sign<0 else range(40,-1,-1))])
        circle(20,20,5,0)
    if name=="PLAY":path([(10,4),(36,20),(10,36)])
    if name=="CROSS":
        line([(9,9),(31,31)],4);line([(31,9),(9,31)],4)
    if name=="CIRCLE":circle(20,20,16,3.8)
    if name=="BOX":pen.rounded_rectangle(xy((6,6,34,34)),2*u,outline=255,width=round(3.6*u))
    if name=="TRIANGLE":line([(4,32),(20,5),(36,32),(4,32)],3.5)
    if name in ("SOUND","MUTE"):
        line([(4,15),(10,15),(19,7),(19,33),(10,25),(4,25),(4,15)])
        if name=="SOUND":
            curve(18,20,10,-44,44);curve(18,20,17,-46,46)
        else:
            line([(25,15),(35,25)]);line([(35,15),(25,25)])
    if name=="CHECK":line([(6,20),(16,30),(34,10)],4)
    if name=="BACK":line([(17,8),(5,20),(17,32)]);line([(6,20),(35,20)])
    if name=="ERASE":
        line([(3,20),(13,8),(36,8),(36,32),(13,32),(3,20)])
        line([(18,15),(28,25)]);line([(28,15),(18,25)])
    if name=="LEFT_RIGHT":
        line([(13,12),(5,20),(13,28)]);line([(27,12),(35,20),(27,28)])
    if name=="UP_DOWN":
        line([(12,13),(20,5),(28,13)]);line([(12,27),(20,35),(28,27)])
    if name=="SCREEN":
        pen.rounded_rectangle(xy((3,7,37,29)),4*u,outline=255,width=3*u);line([(13,35),(27,35)])
    if name=="DOWN":line([(9,15),(20,26),(31,15)])
    if name=="PAUSE":
        for x in (13,27):line([(x,8),(x,32)],6)
    if name=="GO":line([(22,8),(34,20),(22,32)]);line([(5,20),(33,20)])
    return m
with open('src/font.h','a') as fp:
    fp.write('enum Symbol {'+', '.join('S_'+s for s in glyph_names)+'};\n')
    for i,name in enumerate(glyph_names):
        m=symbol(name)
        for j,size in enumerate([24,32,40,56]):
            img.paste(m.resize((size,size),Image.Resampling.LANCZOS),(i*64,1500+64*j))
# Store alpha runs per row. The UI expands them directly into SDL pixels.
with (a/'font.bin').open('wb') as fp:
    fp.write(b'ONF1')
    raw=img.tobytes()
    for row in range(1750):
        runs=bytearray()
        for value,group in groupby(raw[row*2048:(row+1)*2048]):
            count=len(list(group))
            while count:
                n=min(255,count)
                runs.extend((n,value))
                count-=n
        fp.write(len(runs).to_bytes(2,'little'))
        fp.write(runs)
ico=Image.new("RGB",(1024,1024))
for y in range(1024):
    for x in range(1024):
        t=math.exp(-((x-830)**2+(y-90)**2)/490000)
        ico.putpixel((x,y),(int(16+42*t),int(18+26*t),int(43+86*t)))
d=ImageDraw.Draw(ico)
for i,h in enumerate([118,258,466,312,166]):
    x=512+(i-2)*117
    d.rounded_rectangle((x-40,425-h//2,x+40,425+h//2),40,fill=['#8c74ff','#ab96ff','#efeaff','#65f1d2','#38dcbc'][i])
d.text((512,805),'Ondes',font=font(155,800),fill='#faf9ff',anchor='ms')
ico.resize((512,512),Image.Resampling.LANCZOS).save(a/'icon0.png')
