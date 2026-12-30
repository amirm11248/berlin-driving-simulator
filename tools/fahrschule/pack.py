"""Generate an original 4.12 m soft-body rig for the stock Simple asphalt pad."""
import json,sys,itertools,zipfile,os
from pathlib import Path
reference=os.getenv('SCHULE_PAD')=='compact'
p=json.loads(Path(__file__).with_name('reference.json' if reference else 'compact.json').read_text())
assert p['schema']==1 and len(p['gears'])==6
dest=Path(sys.argv[1])
dest.mkdir(exist_ok=True,parents=True)
nodes=[]
def node(x,y,z):
    nodes.append((x,y,z))
    return len(nodes)-1
# X rearward, Z right. Stations at bumper, front axle, cabin, rear axle and hatch.
L=p['wheelbase']
w=p['track']/2
beams=set()
def truss(ids):
    beams.update(itertools.combinations(sorted(ids),2))
nose=.91 if reference else .76
tail=p['length']-nose if reference else L+.72
for x in [-nose,0,.68,L,tail]:
    w=p.get('rearTrack',p['track'])/2 if x>=L else p['track']/2
    a=len(nodes)
    for y in [0,.45]:
        for z in [-w+.1,w-.1]:node(x,y,z)
    if a:truss(range(a-4,a+4))
# A roof connected to both rails, keeping the view clear
for i,x in [(8,1.1),(12,2.55)]:
    a=node(x,1.14,-.61)
    b=node(x,1.14,.61)
    truss([i,i+1,i+2,i+3,a,b])
truss([10,11,14,15,20,21,22,23])
hydros=[]
wheels=[]
for front,i in [(True,4),(False,12)]:
    w=(p["track"] if front else p.get("rearTrack",p["track"]))/2
    for side in [0,1]:
        sign=side*2-1
        outer=node(0 if front else L,0,sign*(w+.1))
        inner=i+side
        if front:
            truss([inner,inner+2,outer])
            hydros.append((inner+4,outer,-sign*.134))
        else:truss([inner,inner+2,inner-4,outer])
        a,b=(inner,outer) if side else (outer,inner)
        wheels.append(f"{p['radius']}, .20, 12, {a}, {b}, 9999, {4 if front else 1}, {int(front)}, {inner+2}, 32, 240000, 145, tracks/ttwinwheelface tracks/wheelband1")
lines=['Linde 1.4 Fahrschule','globals',f"{p['mass']-128}, 0, school/body",
 'guid 19c378e2-675e-49bc-bb0b-dcdeed029d04','engine',
 ', '.join(map(str,[1000,p['limit'],p['peak'],p['final'],p['reverse'],0,*p['gears'],-1])),
 'engoption',f"0.025, c, 28, 0.3, 0.15, 0.1, {p['stall']}, {p['idle']}, .32, .03, 35",
 'torquecurve',*[f'{x}, {y}' for x,y in p['curve']],
 'minimass','10','brakes','960, 1250','cameras','0, 4, 1','nodes']
if reference:
    lines[0]='Compact 2.0 provisional 6MT'
    lines[3]='guid b5177144-3951-485c-9e45-892a0b918dda'
lines.extend(f'{i}, {x}, {y}, {z}' for i,(x,y,z) in enumerate(nodes))
lines+=['set_beam_defaults 3500000, 2400, 400000, 800000, .028','beams']
lines.extend(f'{a}, {b}, i' for a,b in sorted(beams))
lines+=['hydros',*[f'{a}, {b}, {c}, i' for a,b,c in hydros],'wheels',*wheels]
# Double sided painted panels
for a,b,c,d in [(2,3,7,6),(6,7,11,10),(20,21,23,22),(14,15,19,18),(0,1,3,2),(16,17,19,18)]+[(i,i+4,i+6,i+2) for i in range(0,16,4)]+[(i,i+4,i+6,i+2) for i in range(1,17,4)]:
    lines+=['submesh','texcoords',f'{a}, 0, 0',f'{b}, 1, 0',f'{c}, 1, 1',f'{d}, 0, 1','cab',f'{a}, {b}, {c}',f'{a}, {c}, {d}','backmesh']
lines+=['end','']
with zipfile.ZipFile(dest/'Fahrschule.zip','w') as z:
    z.writestr('compact.truck' if reference else 'linde.truck','\n'.join(lines))
    z.writestr('linde.material','''material school/body
{
 technique
 {
  pass
  {
   ambient 0.04 0.06 0.08
   diffuse 0.055 0.085 0.105 1
  }
 }
}
''')
# Local derivative of the pinned simple asphalt surface. Preserve authors in terrn2.
district=json.loads(Path(__file__).with_name('hof.json').read_text())
route=district['loop']
assert district['schema']==1 and district['vehicle']=='linde.truck'
assert route[0]==route[-1] and len(set(v[0] for v in route[:-1]))==len(route)-1
length=0
for (_,x,z),(_,u,v) in zip(route,route[1:]):
    assert (x==u)!=(z==v) and 5<x<1019 and 5<z<1019
    length+=abs(x-u)+abs(z-v)
assert 2000<=length<=3000
print(f"Hof v1: {length} m centreline")
src=Path(__file__).resolve().parents[2]/'content/simple2-terrain'
terrain=(src/'simple2_a.terrn2').read_text().replace('Simple Test Terrain Asphalt','Berlin Free Drive').replace('simple2','hofv1').replace('c8012a0a-cfbd-4005-8b10-aee9c97a1779','a15264b7-dc68-4f82-9976-83ddee8144aa')
roads=[]
for ramp in ([] if os.getenv('SCHULE_CITY') or os.getenv('SCHULE_CLEAR') else district['ramps']):
    slope=ramp['grade']
    assert 0<slope<=.1
    roads.append('begin_procedural_roads')
    for x,h in [(385,0),(390,0),(395,2.5),(420,27.5),(425,30),(440,30),(445,27.5),(470,2.5),(475,0),(480,0)]:
        roads.append(f"{x}, {h*slope+.012}, {ramp['z']}, 0, 0, 0, 6, 0.2, 0.1, flat")
    roads.append('end_procedural_roads')
with zipfile.ZipFile(dest/'Fahrschulhof.zip','w') as archive:
    archive.writestr('berlin_training.terrn2',terrain)
    archive.writestr('hofv1.tobj','\n'.join(roads)+'\nend\n')
    for name in ['simple2_a.otc','simple2_a-page-0-0.otc','simple2_groundmodel.cfg','simple2_landuse.cfg']:
        data=(src/name).read_text().replace('simple2','hofv1')
        if name=='simple2_groundmodel.cfg':
            data=data.replace('static friction coefficient = 1.2','static friction coefficient = 1.00').replace('sliding friction coefficient = 0.75','sliding friction coefficient = 0.69')
        if os.getenv('SCHULE_CITY') and name=='simple2_a.otc':
            data=data.replace('1024','1280').replace('Flat=1','Flat=0').replace('WorldSizeY=0','WorldSizeY=-3').replace('MaxPixelError=5','MaxPixelError=1')
            # 1.25 m samples, symmetric entrances with a 10% grade.
            import struct,zlib
            def chunk(kind,data):
                return struct.pack('>I',len(data))+kind+data+struct.pack('>I',zlib.crc32(kind+data))
            pixels=bytearray(1026*1025)
            for j in range(490,535):
                for i in range(775,865):
                    depth=min(1,(54-abs(i*1.25-1024))/30,(23-abs(j*1.25-640))/3)
                    pixels[j*1026+i+1]=round(255*max(0,depth))
            archive.writestr('hofv1.png',bytes.fromhex('89504e470d0a1a0a')+chunk(b'IHDR',struct.pack('>IIBBBBB',1025,1025,8,0,0,0,0))+chunk(b'IDAT',zlib.compress(pixels))+chunk(b'IEND',b''))
        archive.writestr(name.replace('simple2','hofv1'),data)
    for name in ['simple2-asphalt_diffusespecular.dds','simple2-asphalt_normalheight.dds','simple2_traction.png']:
        archive.write(src/name,name.replace('simple2','hofv1'))
with (dest.parent/'strecke-v1.txt').open('w') as f:
    print(district['schema'],len(route),file=f)
    for name,x,z in route:print(name,x,z,file=f)

if os.getenv('SCHULE_CITY'):
    scenery=dest.parent/'Scenery'
    scenery.mkdir(exist_ok=True)
    (scenery/'4.png').write_bytes(Path(__file__).with_name('signs.png').read_bytes())
