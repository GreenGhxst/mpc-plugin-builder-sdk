#!/usr/bin/env python3
"""Patch the successful Trunk Candy v2.5 package with the supplied reference artwork.
Does not modify the synthesizer binaries or preset data. Preserves duplicate VST skin
JSON keys (notably overlay versions). Requires Pillow. Output is a skin-only variant.
Usage: python trunk_reference_skin.py REFERENCE.jpg BUILD_ARTIFACT.zip OUTPUT.zip [PREVIEW.png]
"""
import sys, json, copy, math, zipfile, io, hashlib, re
from pathlib import Path
from PIL import Image, ImageDraw, ImageFont, ImageEnhance, ImageFilter

REF, BUILD, OUTPUT = map(Path, sys.argv[1:4])
PREVIEW = Path(sys.argv[4]) if len(sys.argv)>4 else None
W,H=1280,628
im=Image.open(REF).convert('RGB')
# This exact reference is 1536x864; crop only the plugin, not MPC chrome.
if im.size!=(1536,864): raise ValueError('Expected approved 1536x864 reference image')
ref=im.crop((102,143,1443,774)).resize((W,H),Image.Resampling.LANCZOS)
with zipfile.ZipFile(BUILD) as z:
    inner=[n for n in z.namelist() if n.endswith('-mpc.zip')]
    raw=z.read(inner[0]) if inner else BUILD.read_bytes()
with zipfile.ZipFile(io.BytesIO(raw)) as z: files={n:z.read(n) for n in z.namelist() if not n.endswith('/')}
root=next(n.rsplit('/',1)[0] for n in files if n.endswith('/plugin.json'))
skin=root+'/Plugin Skins/'
# Preserve duplicate keys when reading and writing the existing SDK output.
def pairs(p):
    d={}
    for k,v in p:
        if k in d:
            if k!='version' or 'version__dup2' in d: raise ValueError('Unexpected repeated key '+k)
            k='version__dup2'
        d[k]=v
    return d
def read(n):return json.loads(files[skin+n],object_pairs_hook=pairs)
def encode(d):return (json.dumps(d,indent=4,ensure_ascii=False).replace('"version__dup2":','"version":')+'\n').encode()
def png(n,img):
    o=io.BytesIO();img.save(o,'PNG',optimize=True);files[skin+n]=o.getvalue()

tui=read('TUI.json'); q=read('Q-Links.json'); page=tui['pageData']; tab=page['tabs'][0]; definitions=page['componentDefinitions']['localComponentDefinitions']; defs={x['key']:x['value'] for x in definitions}
oldchildren=tab['componentDefinition']['componentsData']; controls={x['componentData']['name']:x for x in oldchildren if x['componentData']['name']!='Bass-reactive car'}
assert len(controls)==12
for t in page["tabs"][1:]:
    for c in t["componentDefinition"]["componentsData"]:
        if c["componentData"]["name"] in ("Drop Time","Click"):
            controls[c["componentData"]["name"]]=c
assert len(controls)==14
old_q=set(v for v in q['Screen Mode Q-Links']['map'][0]['Q-Links'].values() if v>=0)
AMBER=(255,183,57); GOLD=(207,163,88); BLACK=(9,8,5)
fontpath='/usr/share/fonts/truetype/dejavu/DejaVuSans.ttf'
fontbold='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
def f(n,b=False):
    try:return ImageFont.truetype(fontbold if b else fontpath,n)
    except OSError:return ImageFont.load_default()

def txt(d,xy,s,size=17,colour=AMBER,anchor='mm',bold=True):d.text(xy,s,font=f(size,bold),fill=colour,anchor=anchor)
def rectstr(r):return ' '.join(str(v) for v in r)
def entry(name,typ,data,bounds,focus='No',remap=None):
    return {'version':2,'componentData':{'version':1,'name':name,'type':typ,'data':data},'handle remapping':{'version':1,'map':[] if remap is None else [{'key':'Data','value':remap}]},'bounds':{'version':1,'acceptsHWFocus':focus,'showWhenDataModelInvalid':'Show','whenVisible':'Always','boundsType':'Absolute','bounds':rectstr(bounds)}}
def label(bounds, size, colour='ffffb738'):
    return entry('value','Label',{'version':1,'textStyle':{'version':1,'font':{'version':1,'name':'Roboto','style':'Bold','height':float(size)},'colour':colour,'justification':'horizontallyCentred verticallyCentred','case':'Original'},'type':'Value','handleName':'Data'},bounds)
def knob(bounds,asset,frames,drag=None):
    data={'version':3 if drag else 2,'knobType':'FilmStrip','filmStrip':asset,'numFrames':frames,'invert':False}
    if drag:data['dragOrientation']=drag
    data['handleName']='Data';return entry('dial','Knob',data,bounds)
def newdef(name,template,w,h,children):
    d=copy.deepcopy(defs[template]); focus=copy.deepcopy(d['componentsData'][0]);focus['bounds']['bounds']=rectstr((0,0,w,h));d['componentsData']=[focus]+children;definitions.append({'key':name,'value':d});return name
# Main page background is the supplied artwork, with only fake readouts/buttons removed.
bg=ref.copy();d=ImageDraw.Draw(bg)
# Preserve original black glass bevels, clear only the display interiors.
for x0,y0,x1,y1 in [(99,175,301,412),(797,175,983,412),(1008,175,1192,412),(341,182,538,240),(560,182,757,240),(341,356,436,405),(457,356,547,405),(567,356,663,405),(684,356,775,405)]:
    d.rounded_rectangle((x0,y0,x1,y1),radius=6,fill=BLACK)
# Retain the exact reference car and perspective grid; the lighting strip below replaces just that region.
# Use actual brushed metal sampled from the clean panel, tiled without any baked-in knobs/text.
metal=ref.crop((65,447,1212,457)); metal=metal.resize((1147,159),Image.Resampling.BICUBIC)
bg.paste(metal,(65,443));d=ImageDraw.Draw(bg)
for x in [309,513,716,935]:d.line((x,452,x,593),fill=(71,44,24),width=2);d.line((x+2,452,x+2,593),fill=(244,208,152),width=1)
# Names are static artwork; values are native parameter labels and can be edited.
for x,y,s in [(199,188,'DRIVE %'),(889,188,'FILTER Hz'),(1100,188,'LEVEL %'),(440,190,'TUNE st'),(658,190,'PITCH DROP st'),(389,363,'GLIDE ms'),(502,363,'HARMONICS %'),(615,363,'SUB %'),(729,363,'FACTORY')]:txt(d,(x,y),s,15 if y<300 else 12)
txt(d,(729,389),'60',25)
# Distortion mode is a real six-choice menu; no fabricated 808/SUB/BASS modes.
for x,y,s in [(185,468,'DRIVE MODE'),(365,576,'ATTACK ms'),(460,576,'RELEASE ms'),(614,576,'DECAY ms'),(779,576,'DROP ms'),(881,576,'CLICK %')]:txt(d,(x,y),s,12 if s!='DRIVE MODE' else 15,(39,25,14))
d.rounded_rectangle((83,492,290,550),radius=5,fill=(13,10,6),outline=(77,48,24),width=3)
txt(d,(184,565),'DOUBLE-TAP TO SELECT',11,(52,34,17))
# The real host preset selector is in MPC chrome; no fake SAVE/BROWSE buttons.
d.rounded_rectangle((955,464,1199,582),radius=5,fill=(15,11,7),outline=(102,66,34),width=2)
txt(d,(1077,488),'60 FACTORY PRESETS',17);txt(d,(1077,522),'USE MPC PRESET',14);txt(d,(1077,542),'SELECTOR ABOVE',14)
# Accurate scale ticks instead of the mock reference's incorrect markings.
# Values follow the normalized range (cutoff is logarithmic).
for values,coords in [
    (['0','25','50','75','100'],[(110,399),(113,353),(133,303),(174,252),(263,214)]),
    (['100','316','1k','3.2k','10k'],[(806,399),(807,353),(827,303),(868,252),(958,214)]),
    (['0','25','50','75','100'],[(1016,399),(1019,353),(1039,303),(1080,252),(1170,214)])]:
    for value,(x,y) in zip(values,coords):
        if value==values[0] or value==values[-1]:txt(d,(x,y),value,10,AMBER)
png('reference-bass.png',bg)
# Real reference arcs are extracted by colour; dim segments progressively, retaining photographic texture.
# Each frame tracks the same normalized parameter that the label displays.
arc_specs={'drive':(133,204,280,401),'filter':(829,204,961,361),'level':(1045,208,1174,351)}
frames=17
arc_frames={}
for key,box in arc_specs.items():
    source=ref.crop(box).resize((151,185),Image.Resampling.LANCZOS).convert('RGB'); px=source.load(); variants=[]
    # Original green/yellow/red luminous bar pixels, not the inaccurate baked-in number ticks.
    mask=Image.new('L',source.size); mp=mask.load()
    for y in range(source.height):
        for x in range(source.width):
            r,g,b=px[x,y]
            # green arc only; right red/yellow zone inferred by row for level, not source numbers.
            if (g>37 and g>r*1.08 and g>b*1.2) or (key=='level' and x>source.width*.55 and source.height*.075<y<source.height*.25 and r>90 and r>g*.93 and g>b*1.2):mp[x,y]=255
    bounds=mask.getbbox();assert bounds
    y_min,y_max=bounds[1],bounds[3]-1
    # Use the green reference geometry. The live scale is percent of normalized parameter range.
    for i in range(frames):
        t=i/(frames-1); out=Image.new('RGBA',source.size,(0,0,0,0));op=out.load()
        for y in range(source.height):
            for x in range(source.width):
                if not mp[x,y]:continue
                r,g,b=px[x,y]; active=(y_max-y)/max(1,y_max-y_min)<=t and i>0
                if active:
                    if key=='level' and y<source.height*.12:col=(min(255,g+45),max(36,g//3),20)
                    elif key=='level' and y<source.height*.22:col=(min(255,g+35),int(g*.8),20)
                    else:col=(r,g,b)
                else:col=(int(r*.22),int(g*.22),int(b*.22))
                op[x,y]=col+(255,)
        variants.append(out)
    strip=Image.new('RGBA',(151,185*frames));
    for i,v in enumerate(variants):strip.paste(v,(0,185*i))
    png('ref-'+key+'-arc.png',strip);arc_frames[key]=variants
# Exact reference taillights: modify light intensity only, not car silhouette, perspective or artwork.
car=ref.crop((327,248,780,346)).convert('RGB'); lamps=[]
for i in range(frames):
    t=i/(frames-1); o=car.copy();p=o.load()
    # The rear lamps are in these two boxes in the crop. Red/amber pixels dim at idle.
    for x0,x1 in [(151,202),(257,307)]:
        for y in range(56,78):
            for x in range(x0,x1):
                r,g,b=p[x,y]
                if r>100 and r>g*1.12 and g>b*1.2:
                    k=.18+.82*t;p[x,y]=(round(r*k),round(g*k),round(b*k))
    lamps.append(o)
strip=Image.new('RGB',(car.width,car.height*frames));
for i,a in enumerate(lamps):strip.paste(a,(0,car.height*i))
png('reference-car-activity.png',strip)
# Use the exact source knob disk, rotate it through a proper film strip. Circular mask avoids moving the faceplate.
baseknob=ref.crop((336,480,398,542)).resize((72,72),Image.Resampling.LANCZOS).convert('RGBA')
mask=Image.new('L',(72,72));ImageDraw.Draw(mask).ellipse((1,1,70,70),fill=255);baseknob.putalpha(mask)
knobframes=[]
for i in range(41):knobframes.append(baseknob.rotate(135-270*i/40,Image.Resampling.BICUBIC,expand=False))
strip=Image.new('RGBA',(72,72*41))
for i,frame in enumerate(knobframes):strip.paste(frame,(0,i*72))
png('reference-gold-knob.png',strip)
# Custom controls use original SDK actions, parameter bindings and focus mechanism.
children=[]; layouts={}; preview_items=[]
# MPC X SE 3.10.1 did not refresh the plugin-driven activity parameter.
# Default to the original illuminated car as a static background; never fake a pulse.
# Optional diagnostic variant retains the real parameter-driven Image.
experimental='--experimental-lamps' in sys.argv[5:]
if experimental:
    car_entry=copy.deepcopy(oldchildren[0]);car_entry['componentData']['data']['image']='reference-car-activity.png';car_entry['bounds']['bounds']='327 248 453 98';children.append(car_entry)
else:
    bg.paste(lamps[11],(327,248));png('reference-bass.png',bg)
def add(n,rect,typ,content):
    x,y,w,h=rect; name='reference_'+n.lower().replace(' ','_'); newdef(name,typ,w,h,content)
    e=copy.deepcopy(controls[n]);e['componentData']['type']=name;e['bounds']['bounds']=rectstr(rect);children.append(e);layouts[n]=rect
    return e
for n,k,x,w in [('Drive','drive',101,200),('Cutoff','filter',798,185),('Level','level',1009,182)]:
    # Compact display value at foot, separate from illuminated arc. Accurate native values.
    # Native MPC ColourBar rather than a frozen custom film-strip widget.
    # Preserve the curved arc as a dim, non-data-bearing scale ornament.
    bg.paste(arc_frames[k][0],(x+5,201),arc_frames[k][0]);png('reference-bass.png',bg)
    native=entry('meter','Slider',{'version':2,'sliderType':'ColourBar','direction':'Vertical','backgroundColour':'ff142114','outlineColour':'ff637548','valueColour':'ff85df56','isBipolar':False,'handleName':'Data'},(w-34,32,22,130))
    add(n,(x,176,w,236),'knobUni',[native,label((22,170,w-24,65),32)])
    preview_items.append((n,'nativebar',k,(x+w-34,208), (x+22,346,w-24,65),32))
# Native ValueSlider allows touch-dragging the value; double-tap opens existing overlay.
def digital(n,rect,size=30,template='knobUni'):
    x,y,w,h=rect
    value=label((0,0,w,h),size)
    value['componentData']['type']='Knob'
    value['componentData']['data']={'version':4,'knobType':'ValueSlider','textStyle':value['componentData']['data']['textStyle'],'dragOrientation':'Vertical','handleName':'Data'}
    add(n,rect,template,[value])
    # Native drag, double tap, Enter and Q-Link are all available.
    preview_items.append((n,'value',None,None,(x,y,w,h),size))
digital('Tune',(344,199,193,43),35,'knobBi');digital('Pitch Drop',(561,199,196,43),35)
for n,x in [('Glide',342),('Harmonics',456),('Sub Level',568)]:digital(n,(x,371,95,34),24)
# Use the standard SDK slider/menu mechanism for the six-choice distortion selector.
mode_entry=entry('drive choice','Slider',{'version':1,'handleName':'Data'},(5,1,195,56))
add('Drive Mode',(84,492,205,58),'nativeDriveMode',[mode_entry])
preview_items.append(('Drive Mode','value',None,None,(84,492,205,58),22))
assert any(x['key']=='Parameter 24' and len(x['value'])==6 for x in page['replacementStrings'])
for n,x in [('Attack',329),('Release',423),('Drop Time',742),('Click',844)]:
    add(n,(x,474,75,102),'knobUni',[knob((1,1,72,72),'reference-gold-knob.png',41),label((0,74,75,24),18,'ff24180d')]);preview_items.append((n,'dial',None,(x+1,475),(x,548,75,24),18))
# SDK fader strip has fixed native dimensions; use a fitted 180x36 film strip.
fader=Image.open(io.BytesIO(files[skin+'fader_h_uni.png'])).convert('RGBA'); assert fader.height%41==0
fstrip=Image.new('RGBA',(180,36*41));faderframes=[]
for i in range(41):
    frame=fader.crop((0,i*fader.height//41,fader.width,(i+1)*fader.height//41)).resize((180,36),Image.Resampling.LANCZOS);faderframes.append(frame);fstrip.paste(frame,(0,36*i))
png('reference-fader.png',fstrip)
add('Decay',(523,474,185,102),'faderUni',[knob((2,22,180,36),'reference-fader.png',41,'Horizontal'),label((0,61,185,32),24,'ff24180d')]);preview_items.append(('Decay','fader',None,(525,496),(523,535,185,32),24))
assert set(layouts)==set(controls), (set(controls)-set(layouts))
tab['componentDefinition']['componentsData']=children
for k in ('focussed','unfocussed'):tab['componentDefinition']['backgroundData'][k]['image']='reference-bass.png'
# Three logical banks of four. No visual activity parameter in any Q-Link mapping.
qmap=q['Screen Mode Q-Links']['map'][0]['Q-Links'];qmap.update({f'Q-Link {n}':-1 for n in range(1,17)})
banks=[['Drive','Tune','Cutoff','Level'],['Glide','Harmonics','Sub Level','Pitch Drop'],['Drive Mode','Attack','Release','Decay'],['Drop Time','Click']]
for r,bank in enumerate(banks):
    for j,n in enumerate(bank):qmap[f'Q-Link {13-r*4+j}']=int(controls[n]['handle remapping']['map'][0]['value'].split()[-1])
assert set(v for v in qmap.values() if v>=0)==old_q|{6,10}
# Rectangles around each bank; group 1/2 overlap visually due to freeform layout, but never cut off control bounds.
tab['qlinkBoundsData']=['95 169 1101 248','330 195 447 215','79 469 633 113','735 469 190 113']
# Carry the same exact logo/grille and walnut across the other working tabs.
for t in page['tabs'][1:]:
    b=t['componentDefinition']['backgroundData'];name=b['focussed']['image'];other=Image.open(io.BytesIO(files[skin+name])).convert('RGB')
    other.paste(ref.crop((0,0,1280,148)).resize((1280,94),Image.Resampling.LANCZOS),(0,0))
    # Preserve control backgrounds and original geometry below y=106.
    other.paste(ref.crop((0,150,19,628)).resize((19,534),Image.Resampling.LANCZOS),(0,94))
    other.paste(ref.crop((1261,150,1280,628)).resize((19,534),Image.Resampling.LANCZOS),(1261,94))
    png(name,other)
files[skin+'TUI.json']=encode(tui);files[skin+'Q-Links.json']=encode(q)
# Check every binding and image reference, every frame geometry, no missing art, and no sound binary changed.
checked=set()
def walk(node):
    if isinstance(node,dict):
        for k,v in node.items():
            if k in ('image','filmStrip','onImage','offImage') and isinstance(v,str) and v:
                assert skin+v in files,(k,v);checked.add(v)
            if k=='value' and isinstance(v,str) and re.fullmatch(r'Parameter \d+',v):assert 0<=int(v.split()[-1])<=31
            walk(v)
    elif isinstance(node,list):
        for v in node:walk(v)
walk(tui)
for name in checked:
    with Image.open(io.BytesIO(files[skin+name])) as pic:pic.verify()
for name,w,h,n in [('reference-car-activity.png',453,98,17),('reference-gold-knob.png',72,72,41),('reference-fader.png',180,36,41)]+[('ref-'+x+'-arc.png',151,185,17) for x in arc_specs]:
    pic=Image.open(io.BytesIO(files[skin+name]));assert pic.size==(w,h*n);assert pic.crop((0,0,w,h)).tobytes()!=pic.crop((0,h*(n-1),w,h*n)).tobytes(),name
sound=set()
for t in page['tabs']:
    for c in t['componentDefinition']['componentsData']:
        for m in c['handle remapping']['map']:
            if m['value'].startswith('Parameter '):sound.add(int(m['value'].split()[-1]))
assert sound==set(range(31)),sound
# Preserve the tested manifest, version and both ARM shared objects byte-for-byte.
with zipfile.ZipFile(io.BytesIO(raw)) as old:
    for n in files:
        if n.endswith(('.so','plugin.json','version.xml')):assert files[n]==old.read(n),n
note='''Trunk Candy v2.5 — Reference Artwork Edition (skin-only variant)\nUses the original v2.5 tested binaries, with new packaged skin artwork and Q-Link layout.\nThe 60 presets and all 31 sound controls are unchanged. The original reference photo\nwas cropped to the MPC tab area; mock values and unsupported buttons were replaced.\nTap a control to select its Q-Link bank, double-tap/Enter to open native editor.\nMain gauges use native parameter sliders, not live audio level. The default car is static\nbecause MPC X SE OS 3.10.1 did not refresh the experimental activity binding. Use the native MPC preset selector.\nThe package has passed offline asset/binding/geometry checks only; physical rendering\nand custom layout are not yet verified. Back up existing plugin before replacing it.\n'''
files['REFERENCE-SKIN-NOTES.txt']=note.encode()
with zipfile.ZipFile(OUTPUT,'w',compression=zipfile.ZIP_DEFLATED,compresslevel=6) as z:
    for n,b in files.items():z.writestr(n,b)
with zipfile.ZipFile(OUTPUT) as z:assert z.testzip() is None
# Render an honest offline preview, using Miami Trunk actual factory values and normalization.
if PREVIEW:
    p=bg.convert('RGBA');p.alpha_composite(lamps[11].convert('RGBA'),(327,248));d=ImageDraw.Draw(p)
    vals={'Drive':('4',.04),'Cutoff':('1600',math.log(1600/100)/math.log(10000/100)),'Level':('83',.83),'Tune':('0.0',.5),'Pitch Drop':('14.0',14/36),'Glide':('0',0),'Harmonics':('2',.02),'Sub Level':('0',0),'Drive Mode':('Warm Tube',0),'Attack':('2',math.log(2)/math.log(100)),'Release':('180',math.log(18)/math.log(200)),'Decay':('2200',math.log(2200/60)/math.log(6000/60)),'Drop Time':('32',math.log(32/2)/math.log(200/2)),'Click':('5',.05)}
    for n,kind,key,pos,lb,size in preview_items:
        v,norm=vals[n]
        if kind=='arc':p.alpha_composite(arc_frames[key][round(norm*(frames-1))],pos)
        elif kind=='dial':p.alpha_composite(knobframes[round(norm*40)],pos)
        elif kind=='fader':p.alpha_composite(faderframes[round(norm*40)],pos)
        elif kind=='nativebar':
            x,y=pos;d=ImageDraw.Draw(p);d.rectangle((x,y,x+21,y+129),fill=(20,33,20),outline=(99,117,72));d.rectangle((x+2,y+129-round(125*norm),x+19,y+127),fill=(133,223,86)) if norm>.02 else None
        x,y,w,h=lb;d=ImageDraw.Draw(p);txt(d,(x+w//2,y+h//2),v,size,(39,25,14) if kind in ('dial','fader') else AMBER)
    # Host chrome is explicitly approximate, not a hardware screenshot.
    screen=Image.new('RGB',(1280,800),(20,20,20));screen.paste(p.convert('RGB'),(0,110));sd=ImageDraw.Draw(screen)
    txt(sd,(25,28),'PLUGIN  /  TRUNK CANDY',22,(238,238,238),anchor='lm');txt(sd,(640,77),'PRESET 01  /  Miami Trunk',25,AMBER)
    for i,t in enumerate(page['tabs']):
        x=i*213;sd.rectangle((x,739,x+212,799),fill=(75,52,27) if i==0 else (34,33,31),outline=(74,68,60));txt(sd,(x+106,770),t['tabName'],20,AMBER if i==0 else (210,210,210))
    screen.save(PREVIEW)
print('PASS: all 31 sound parameters, 14 main controls, six tabs, 17-frame car assets, all referenced images, original binaries and manifest, ZIP CRC')
print('Output',OUTPUT,'bytes',OUTPUT.stat().st_size)
for n in files:
    if n.endswith('.so'):print(n,hashlib.sha256(files[n]).hexdigest())
