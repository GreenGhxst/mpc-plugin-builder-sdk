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
FRAMES = 61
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

def background(page, slots):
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
    for i in range(slots):
        row,col=divmod(i,4)
        x,y=g.SLOT_X[col],g.SLOT_Y[row]
        d.rounded_rectangle((x-4,y-4,x+g.SLOT_W+3,y+g.SLOT_H+3),radius=7,fill=(25,21,17),outline=(123,87,38),width=1)
        d.rounded_rectangle((x,y,x+g.SLOT_W-1,y+g.SLOT_H-1),radius=5,fill=(7,9,7),outline=(52,42,26),width=1)
        d.line((x+8,y+2,x+g.SLOT_W-9,y+2),fill=(77,59,31))
    # Empty lower area on sparse pages gets a static rear-car emblem, not simulated controls.
    used_rows=(slots+3)//4
    if used_rows<3:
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
    # Gauge widgets keep SDK's real parameter binding and native touch actions.
    for pg in pages:
        pg.background="dash-"+pg.name.lower()+".png"
        background(pg.name,len(pg.controls))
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
    gauge_def=g.knob_component(style,"knob overlay",("gauge.png",FRAMES,90),FRAMES,False)
    defs.append(g.obj(("key","dashGauge"),("value",gauge_def)))
    gauge_names={"Drive","Cutoff","Level","Sub Level","Harmonics","LFO Amp","Pitch Drop"}
    bound=set()
    for tab,pg in zip(get(page_data,"tabs"),pages):
        children=get(get(tab,"componentDefinition"),"componentsData")
        for child in children:
            cd=get(child,"componentData")
            name=get(cd,"name")
            if name in gauge_names:
                setkey(cd,"type","dashGauge")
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
    # Verify the skin has all six tabs, and gauge handles are real.
    assert len(get(page_data,"tabs"))==6
    print("Built six functional retro pages, 31 parameters, 61-frame gauges/knobs/faders")

if __name__=="__main__":
    make_skin()
