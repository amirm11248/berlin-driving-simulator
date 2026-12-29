"""Rebuild signs.png on macOS with Pillow."""
from PIL import Image,ImageDraw,ImageFont
import math
im=Image.new('RGBA',(1024,2048))
for i in range(16):
    tile=Image.new('RGBA',(256,256))
    d=ImageDraw.Draw(tile)
    red='#c61c24'; blue='#0457a5'; white='#fffdf6'; black='#171920'
    def label(t,size,c=black,y=128):
        font=ImageFont.truetype('/System/Library/Fonts/Supplemental/Arial Bold.ttf',size)
        d.text((128,y),t,c,font,anchor='mm')
    def disc(c,edge=red,width=22):d.ellipse((6,6,250,250),c,edge,width)
    def square(c):d.rounded_rectangle((8,8,248,248),12,c,white,8)
    if i<2:disc(white);label(['30','50'][i],125)
    if i==2:
        d.regular_polygon((128,128,127),8,fill=red,outline=white,width=8);label('STOP',76,white)
    if i==3:
        for a,c in [(124,red),(91,white)]:
            d.polygon([(128-a,100-a*.56),(128+a,100-a*.56),(128,100+a*1.14)],c)
    if i==4:disc(red);d.rectangle((37,102,219,154),white)
    if i==5:square(blue);label('P',207,white)
    if i==6:disc('#ffe228','#006e42',17);label('H',166,'#006e42')
    if i==7:
        for a,c in [(124,black),(118,white),(86,'#ffcb13')]:
            d.polygon([(128,128-a),(128+a,128),(128,128+a),(128-a,128)],c)
    if i==8:
        disc(blue);d.line((50,206,206,50),red,17);d.line((50,50,206,206),red,17)
    if i in (9,10,11,12):
        if i==9:square(blue);d.polygon([(24,215),(128,34),(232,215)],white)
        else:
            d.polygon([(3,236),(128,9),(253,236)],red)
            d.polygon([(35,216),(128,49),(221,216)],white)
        if i==9:
            for x in range(60,210,29):d.rectangle((x,191,x+13,205),black)
            d.ellipse((119,89,139,109),black);d.line([(128,114),(121,148),(101,184)],black,12);d.line([(121,148),(151,185)],black,10);d.line([(96,145),(128,116),(151,143)],black,9)
        if i==10:
            for x in (88,168):d.ellipse((x-23,155,x+23,201),outline=black,width=7)
            d.line([(88,178),(154,145),(126,178),(88,178),(105,140),(126,178),(154,145),(168,178),(149,128),(162,128)],black,6)
        if i==11:
            d.rounded_rectangle((88,113,168,188),9,black);d.rectangle((97,124,159,157),white)
            d.line([(128,113),(108,97),(128,81),(148,97),(128,113)],black,5)
            for x in (104,152):d.ellipse((x-6,165,x+6,177),white);d.line((x,184,2*x-128,208),black,6)
        if i==12:label('!',143,y=147)
    if i==13:
        square(blue);d.polygon([(33,107),(145,107),(145,63),(222,128),(145,193),(145,149),(33,149)],white)
    if i==14:
        disc(blue,white,5)
        for t in (0,120,240):
            d.arc((62,62,194,194),t,t+84,white,17)
            def pt(a,r):return (128+r*math.cos(math.radians(t+a)),128+r*math.sin(math.radians(t+a)))
            d.polygon([pt(-18,60),pt(12,86),pt(12,36)],white)
    if i==15:square(blue);label('P',145,white,91);label('2.3 m',50,white,195)
    im.paste(tile,(256*(i%4),256*(i//4)))
    back=Image.new('RGBA',tile.size,'#848983')
    back.putalpha(tile.getchannel('A'))
    im.paste(back,(256*(i%4),1024+256*(i//4)))
im.save(__file__.replace('.py','.png'))
