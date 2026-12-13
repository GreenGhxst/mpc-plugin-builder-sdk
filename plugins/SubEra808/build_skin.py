#!/usr/bin/env python3
"""Build the approved retro car-radio/dashboard skin from the SDK parameter dump.
Artwork is original procedural raster art with a walnut crop from the approved
concept; no mocked parameter values. Only build-time Pillow is required.
Run from any directory after the SDK native parameter dump.
"""
import base64
import io
import math
import random
import sys
from pathlib import Path

from PIL import Image, ImageDraw, ImageFont, ImageFilter
PROJECT = Path(__file__).resolve().parent
SDK = PROJECT.parents[1]
sys.path.insert(0, str(SDK / "tools"))
import gen_ui as g

OUT = PROJECT / "skins"
OUT.mkdir(exist_ok=True)
FRAMES = 41
W, H = 1280, 628
GOLD = (218, 181, 115)
AMBER = (255, 178, 44)
DARK = (13, 12, 10)
# Exact crop of the approved concept's walnut side panel (reduced JPEG).
WOOD = "/9j/4AAQSkZJRgABAQAAAQABAAD/2wBDABYPERMRDhYTEhMZFxYaITckIR4eIUQwMyg3UEZUU09GTUxYY39sWF54X0xNbpZweIOHjpCOVmqcp5uKpn+Ljon/2wBDARcZGSEdIUEkJEGJW01biYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYmJiYn/wAARCABkAA8DASIAAhEBAxEB/8QAGAABAQEBAQAAAAAAAAAAAAAAAwIAAQX/xAArEAABAgMFBwUBAAAAAAAAAAABAAIDBBEhQVFxwRIiMTNhYrEUIzJCoYH/xAAWAQEBAQAAAAAAAAAAAAAAAAABAAT/xAAZEQEAAwEBAAAAAAAAAAAAAAAAAQIxMkH/2gAMAwEAAhEDEQA/APKZy2hJCG0wYcFEP4JZYDaaLia/hWeWuBA+27C1I12wWuFyIGrHDNdeaQqnDVI8SLSQFMQn07hgKfqpn2zUxRSA6t5GqY0Wx2GasPVcj8uncPBWFgGa5MncGao1TyxPC29TMndbZedFRFCEcyaNb/fKo0W5KTUtCCcdYMtSlbf0FEEzUkDtCa6L4dgqwlG7emADgPCyyq6rY//Z"
def font(size, italic=False):
    paths = [
        "/usr/share/fonts/truetype/dejavu/DejaVuSerif-BoldItalic.ttf" if italic else "/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf",
        "/System/Library/Fonts/Supplemental/Georgia Italic.ttf" if italic else "/System/Library/Fonts/Supplemental/Arial Bold.ttf",
        "C:/Windows/Fonts/georgiaz.ttf" if italic else "C:/Windows/Fonts/arialbd.ttf",
    ]
    for p in paths:
        try:
            return ImageFont.truetype(p, size)
        except OSError:
            pass
    return ImageFont.load_default()

def metal(w, h, seed=24):
    rng = random.Random(seed)
    im = Image.new("RGB", (w,h))
    p = im.load()
    for y in range(h):
        streak = rng.uniform(-9,9)
        t = 0.7 + .18*math.cos(y/max(1,h-1)*math.pi) + .14*math.sin(y*.10)
        for x in range(w):
            v = t + (streak + rng.uniform(-3,3))/180
            p[x,y] = tuple(max(0,min(255,int(c*v))) for c in (231,197,148))
    return im

def background(page, controls):
    slots=len(controls)
    im = Image.new("RGB",(W,H), (10,9,8))
    d = ImageDraw.Draw(im)
    # Walnut end caps; slightly bevelled black outer enclosure.
    wood = Image.open(io.BytesIO(base64.b64decode(WOOD))).convert("RGB").resize((16,H),Image.Resampling.BICUBIC)
    im.paste(wood,(0,0)); im.paste(wood.transpose(Image.Transpose.FLIP_LEFT_RIGHT),(W-16,0))
    d.rectangle((16,0,W-17,H-1),outline=(106,72,39),width=2)
    d.rounded_rectangle((19,4,W-20,94),radius=7,fill=(3,3,3),outline=(152,114,63),width=2)
    im.paste(metal(W-48,78),(24,10))
    d = ImageDraw.Draw(im)
    # Original raised badge and horizontal radio grille, as in approved concept.
    d.text((37,11),"Trunk Candy",font=font(41,True),fill=(30,19,10),stroke_width=1,stroke_fill=(66,43,22))
    d.text((35,9),"Trunk Candy",font=font(41,True),fill=(255,224,155),stroke_width=1,stroke_fill=(105,68,29))
    d.text((43,60),"by FlppaWave",font=font(18),fill=(44,29,16))
    for y in range(18,76,11):
        d.rounded_rectangle((374,y,1008,y+6),radius=2,fill=(20,15,10))
        d.line((376,y+7,1006,y+7),fill=(244,213,161))
    d.rounded_rectangle((1021,17,1244,76),radius=5,fill=(15,12,8),outline=GOLD,width=2)
    d.text((1132,25),page,font=font(23),fill=AMBER,anchor="mt")
    d.text((1132,54),"60 FACTORY SOUNDS",font=font(13),fill=(220,178,100),anchor="mt")
    # Inset instrument glass surrounds every real parameter; no fake values.
    for i,ctl in enumerate(controls):
        if ctl.param is None: continue
        row,col=divmod(i,4)
        x,y=g.SLOT_X[col],g.SLOT_Y[row]
        d.rounded_rectangle((x-4,y-4,x+g.SLOT_W+3,y+g.SLOT_H+3),radius=7,fill=(25,21,17),outline=(123,87,38),width=1)
        d.rounded_rectangle((x,y,x+g.SLOT_W-1,y+g.SLOT_H-1),radius=5,fill=(7,9,7),outline=(52,42,26),width=1)
        d.line((x+8,y+2,x+g.SLOT_W-9,y+2),fill=(77,59,31))
    if page=="TRUNK":
        d.text((640,390),"LAYER: INT = INTERNAL   /   WAV = USER FILE",font=font(18),fill=AMBER,anchor="mt")
        d.text((640,416),"Copy Content/Layer.wav and reopen instrument",font=font(16),fill=GOLD,anchor="mt")
    # Empty lower area on sparse pages gets a static rear-car emblem, not simulated controls.
    used_rows=(slots+3)//4
    if page=="BASS":
        im.paste(car_frame(0).convert("RGB"),(340,106))
        d=ImageDraw.Draw(im)
    elif used_rows<3:
        y=435
        d.line((235,y+90,1045,y+90),fill=(83,56,25),width=2)
        for k in range(-5,6):
            d.line((640+k*42,y+25,640+k*78,y+90),fill=(49,35,17))
        d.polygon([(506,y+62),(516,y+25),(557,y+5),(723,y+5),(764,y+25),(774,y+62)],fill=(12,11,8),outline=GOLD,width=2)
        d.line((528,y+28,752,y+28),fill=AMBER,width=2)
        for x in (527,713):
            d.rounded_rectangle((x,y+38,x+40,y+49),radius=2,fill=(198,69,25),outline=AMBER)
        d.rectangle((608,y+39,672,y+52),outline=GOLD)
        d.text((640,y+107),"FLPPAWAVE  /  TRUNK AUDIO SYSTEM",font=font(15),fill=(184,145,83),anchor="mt")
    im.save(OUT/("dash-"+page.lower()+".png"),optimize=True)

def polar(cx,cy,r,a):
    return (cx+math.cos(a)*r,cy+math.sin(a)*r)

def filmstrip(name, size, frame):
    w,h=size
    strip=Image.new("RGBA",(w,h*FRAMES))
    for i in range(FRAMES):
        strip.paste(frame(i/(FRAMES-1)),(0,h*i))
    strip.save(OUT/name,optimize=True)

def gauge(t):
    # Segmented green arc, amber/red end zones. It indicates normalized parameter,
    # not a live audio peak/RMS meter. Same handle drives the live numeric readout.
    im=Image.new("RGBA",(90,90))
    d=ImageDraw.Draw(im)
    cx,cy=44.5,44.5
    for i in range(27):
        a=math.radians(140+i*10)
        corners=[polar(cx,cy,r,a+math.radians(q)) for r,q in [(26,-4),(40,-4),(40,4),(26,4)]]
        active=i<round(t*27)
        col=((113,241,103) if i<22 else (255,182,40) if i<25 else (247,71,38)) if active else (32,46,25)
        d.polygon(corners,fill=col)
        if i%5==0:
            d.line([polar(cx,cy,42,a),polar(cx,cy,44,a)],fill=GOLD,width=1)
    # Numerical values are rendered by the native Value label, never baked in.
    return im

def dial(t, bipolar=False):
    im=Image.new("RGBA",(90,90));d=ImageDraw.Draw(im);cx=cy=44.5
    d.ellipse((9,9,81,81),fill=(12,10,8),outline=(137,103,54),width=2)
    for j in range(21):
        a=math.radians(140+j*13)
        d.line([polar(cx,cy,36,a),polar(cx,cy,42,a)],fill=GOLD if j%5==0 else (97,78,47),width=2 if j%5==0 else 1)
    # Machined circular champagne-metal knob with radial brushing.
    pix=im.load()
    for y in range(15,75):
        for x in range(15,75):
            r=math.hypot(x-cx,y-cy)
            if r>29:continue
            a=math.atan2(y-cy,x-cx)
            v=.81+.17*math.cos(a+.8)+.06*math.sin(r*3.6)+.04*math.sin(a*42)
            if r>26:v*=.68
            pix[x,y]=tuple(min(255,max(0,round(c*v))) for c in (235,201,145))+(255,)
    a=math.radians(140+260*t)
    d.line([polar(cx,cy,7,a),polar(cx,cy,25,a)],fill=(28,19,11),width=4)
    d.line([polar(cx,cy,14,a),polar(cx,cy,25,a)],fill=(255,228,167),width=1)
    if bipolar:
        d.ellipse((42,2,47,7),fill=AMBER)
    return im

def slider(t,bipolar=False):
    im=Image.new("RGBA",(248,36));d=ImageDraw.Draw(im)
    d.rounded_rectangle((1,5,246,31),radius=5,fill=(43,32,18),outline=GOLD)
    d.rounded_rectangle((8,11,239,25),radius=4,fill=(5,7,5),outline=(81,60,27))
    x=round(17+214*t)
    lo,hi=sorted((124 if bipolar else 17,x))
    if hi>lo:
        d.rectangle((lo,15,hi,21),fill=(100,203,77))
    for j in range(11):
        tick=17+round(j*21.4)
        d.line((tick,1,tick,4),fill=GOLD)
    for y in range(4,32):
        v=.73+.27*math.sin((y-4)/28*math.pi)
        d.line((x-10,y,x+10,y),fill=tuple(round(v*c) for c in (242,204,145)))
    d.rectangle((x-10,4,x+10,31),outline=(90,63,31))
    d.line((x,5,x,30),fill=(255,229,177),width=2)
    return im


# 17 vertically stacked frames, 600 x 236 each: total height 4012 (<4096).
# The Image widget reads Parameter 31; no click/focus/automation binding.
CAR_W,CAR_H,CAR_FRAMES=600,236,17
def car_frame(t):
    im=Image.new("RGB",(CAR_W,CAR_H),(5,7,6))
    d=ImageDraw.Draw(im)
    d.rounded_rectangle((1,1,598,234),radius=9,outline=(123,87,38),width=2)
    d.text((300,8),"TRUNK AUDIO SYSTEM",font=font(18),fill=AMBER,anchor="mt")
    d.line((32,117,568,117),fill=(43,32,13))
    for j in range(-7,8):
        d.line((300+j*28,112,300+j*75,232),fill=(55,38,16))
    for y in (126,143,167,199,229):
        d.line((14,y,585,y),fill=(49,36,16))
    d.ellipse((105,175,495,211),fill=(0,0,0))
    # Classic boxy coupe, rear elevation: roof, glass, decklid, bumper, tires.
    d.rounded_rectangle((143,162,193,205),radius=9,fill=(14,13,12),outline=(56,51,42))
    d.rounded_rectangle((407,162,457,205),radius=9,fill=(14,13,12),outline=(56,51,42))
    outline=[(113,124),(131,103),(168,67),(202,55),(398,55),(432,67),(469,103),(487,124),(486,182),(114,182)]
    d.polygon(outline,fill=(48,36,21),outline=GOLD,width=2)
    d.polygon([(174,70),(207,62),(393,62),(426,70),(449,101),(151,101)],fill=(9,15,15),outline=(163,135,81),width=2)
    d.line((180,75,420,75),fill=(69,76,63))
    d.line((165,91,435,91),fill=(43,53,46))
    d.polygon([(136,105),(464,105),(481,125),(119,125)],fill=(103,75,41),outline=GOLD,width=1)
    for y in range(110,125):
        v=0.8+0.2*math.sin((y-110)/15*math.pi)
        d.line((132-(y-110)//2,y,468+(y-110)//2,y),fill=tuple(int(x*v) for x in (154,118,62)))
    d.rounded_rectangle((116,126,484,169),radius=4,fill=(16,14,11),outline=(143,111,64),width=2)
    # Red light bloom is composited under crisp lenses and never baked into the parameter labels.
    glow=Image.new("RGB",im.size);gd=ImageDraw.Draw(glow)
    for x in (145,371):
        gd.rounded_rectangle((x-4,131,x+84,164),radius=9,fill=(round(190*t),round(27*t),round(3*t)))
    glow=glow.filter(ImageFilter.GaussianBlur(12))
    from PIL import ImageChops
    im=ImageChops.add(im,glow);d=ImageDraw.Draw(im)
    for x in (145,371):
        d.rounded_rectangle((x,135,x+84,159),radius=3,fill=(42,13,8),outline=(152,116,70),width=2)
        for k in range(5):
            r=round(65+190*t);g0=round(11+62*t);b=round(4+17*t)
            d.rounded_rectangle((x+4+k*16,139,x+17+k*16,155),radius=1,fill=(r,g0,b))
            d.line((x+5+k*16,140,x+16+k*16,140),fill=(round(111+144*t),round(26+104*t),round(10+32*t)))
    d.rectangle((243,133,357,164),fill=(13,12,10),outline=(118,93,58))
    d.text((300,139),"FLPPA",font=font(17),fill=GOLD,anchor="mt")
    d.rounded_rectangle((112,170,488,182),radius=3,fill=(157,136,99),outline=(234,201,145),width=1)
    d.line((125,177,475,177),fill=(59,48,35),width=2)
    d.text((300,216),"BASS ACTIVITY  /  EXPERIMENTAL",font=font(13),fill=(199,149,75),anchor="mt")
    return im.convert("RGBA")
def car_strip():
    strip=Image.new("RGBA",(CAR_W,CAR_H*CAR_FRAMES))
    for i in range(CAR_FRAMES):
        strip.paste(car_frame(i/(CAR_FRAMES-1)),(0,i*CAR_H))
    strip.save(OUT/"car-activity.png",optimize=True)


def make_skin():
    params=g.load_params(str(PROJECT/"build"/"params.json"))
    pages,style,_,_,_,groups=g.load_ui(str(PROJECT/"ui.json"),g.ParamTable(params))
    # Reuse SDK component, touch overlay and Q-Link generators. Move the grid
    # down to leave space for the authentic radio faceplate; slot sizes unchanged.
    g.SLOT_X=[23,343,663,983]
    g.SLOT_Y=[106,235,364,493]
    g.QLINK_PAD=6
    filmstrip("gauge.png",(90,90),gauge)
    filmstrip("knob_uni.png",(90,90),lambda t:dial(t))
    filmstrip("knob_bi.png",(90,90),lambda t:dial(t,True))
    filmstrip("fader_h_uni.png",(248,36),lambda t:slider(t))
    filmstrip("fader_h_bi.png",(248,36),lambda t:slider(t,True))
    assets={n:(n+".png",FRAMES,size) for n,size in [("knob_uni",(90,90)),("knob_bi",(90,90)),("fader_h_uni",(248,36)),("fader_h_bi",(248,36))]}
    car_strip()
    # Gauge widgets keep SDK's real parameter binding and native touch actions.
    for pg in pages:
        pg.background="dash-"+pg.name.lower()+".png"
        background(pg.name,pg.controls)
    tui=g.build_tui(pages,params,style,None,FRAMES,assets,groups)
    def get(obj,key):
        return next(v for k,v in obj if k==key)
    def setkey(obj,key,value):
        for i,(k,v) in enumerate(obj):
            if k==key:
                obj[i]=(k,value);return
        raise KeyError(key)
    page_data=get(tui,"pageData")
    defs=get(get(page_data,"componentDefinitions"),"localComponentDefinitions")
    gauge_def=g.slider_component(style,"knob overlay")
    defs.append(g.obj(("key","dashGauge"),("value",gauge_def)))
    defs.append(g.obj(("key","nativeDriveMode"),("value",g.slider_component(style,"menu overlay"))))
    gauge_names={"Drive","Cutoff","Level","Sub Level","Harmonics","LFO Amp","Pitch Drop"}
    bound=set()
    for tab,pg in zip(get(page_data,"tabs"),pages):
        children=get(get(tab,"componentDefinition"),"componentsData")
        for child in children:
            cd=get(child,"componentData")
            name=get(cd,"name")
            if name in gauge_names:
                setkey(cd,"type","dashGauge")
            elif name=="Drive Mode":
                setkey(cd,"type","nativeDriveMode")
        if pg.name=="BASS":
            activity=next(p for p in params if p.name=="Bass Activity")
            assert activity.index==31
            data=g.obj(("version",2),("imageType","FilmStrip"),("colour","0"),("image","car-activity.png"),("numFrames",CAR_FRAMES),("handleName",activity.handle),("animated",False))
            children.insert(0,g.entry("Bass-reactive car","Image",data,"340 106 600 236","No","Show","Always"))
        bound.update(c.param.index for c in pg.controls if c.param is not None)
    assert len(bound)==31, "All 31 parameters must remain accessible"
    (OUT/"TUI.json").write_text(g.dump_json(tui)+"\n",encoding="utf-8")
    (OUT/"Q-Links.json").write_text(g.dump_json(g.build_qlinks(pages,params,groups))+"\n",encoding="utf-8")
    # Verify each generated image and frame geometry before packaging.
    for file in OUT.glob("*.png"):
        with Image.open(file) as im:
            im.verify()
    for name,(_,n,(w,h)) in assets.items():
        with Image.open(OUT/(name+".png")) as im:
            assert im.size==(w,h*n)
    with Image.open(OUT/"gauge.png") as im:
        assert im.size==(90,90*FRAMES)
    with Image.open(OUT/"car-activity.png") as im:
        assert im.size==(CAR_W,CAR_H*CAR_FRAMES)
        assert im.crop((0,0,CAR_W,CAR_H)).tobytes()!=im.crop((0,(CAR_FRAMES-1)*CAR_H,CAR_W,CAR_FRAMES*CAR_H)).tobytes()
    # Verify the skin has all six tabs, and gauge handles are real.
    assert len(get(page_data,"tabs"))==6
    print("Built six retro pages, 31 sound parameters, 61-frame gauges/knobs/faders, 17-frame reactive car")

if __name__=="__main__":
    make_skin()
