"""Read the native test stream, never treat a missing actor or empty run as a pass."""
from pathlib import Path
import math,sys,statistics,csv,os,re
path=Path(sys.argv[1])
if os.getenv("SCHULE_TRAFFIC_TEST"):
    summary=next(s for s in path.read_text(errors='replace').splitlines() if s.startswith("TRAFFIC "))
    print(summary)
    metrics={key:int(value) for key,value in re.findall(r"(\w+)=(\d+)",summary)}
    assert metrics['red']==metrics['overlaps']==0,metrics
    assert all(metrics[k]>0 for k in ('stopFrames','greens','crossings','yieldFrames','pedFrames','circleFrames')),metrics
rows=[]
names='seconds gap_m kmh gear rpm clutch engagement torque_nm brake running parked lateral_m frame_s'.split()
for line in path.read_text(errors='replace').splitlines():
    if 'TRACE,' not in line:continue
    values=list(map(float,line.split('TRACE,')[-1].split(',')))
    assert len(values)==len(names) and all(map(math.isfinite,values)),line
    rows.append(dict(zip(names,values)))
if not rows:sys.exit('FAIL no vehicle spawned')
with path.with_suffix('.csv').open('w') as f:
    w=csv.DictWriter(f,fieldnames=names);w.writeheader();w.writerows(rows)
last=rows[-1]
frames=sorted(r['frame_s']*1000 for r in rows if r['seconds']>2)
if not frames:sys.exit('FAIL incomplete drive')
for key in ('kmh','rpm','gap_m','lateral_m','gear','torque_nm'):
    data=[r[key] for r in rows]
    print(key,'min',min(data),'max',max(data),'last',data[-1])
print('Frame dt ms, median / p95 / p99:',statistics.median(frames),*[frames[int(len(frames)*p)] for p in (.95,.99)])
print('Stalls:',sum(a['running']>b['running'] for a,b in zip(rows,rows[1:])))
print('Time, gap, speed, rpm, clutch, torque')
for i in range(0,22):
    r=min(rows,key=lambda r:abs(r['seconds']-i))
    print(*(r[k] for k in ('seconds','gap_m','kmh','rpm','clutch','torque_nm')))
if path.stem in ('abs','swerve'):
    aids=[line.split(',') for line in path.read_text(errors='replace').splitlines() if line.startswith("AIDS,")]
    print("ABS, TC, ESC samples", [sum(int(a[i]) for a in aids) for i in [2,3,4]])
    assert max(r['kmh'] for r in rows)>25 and abs(last['kmh'])<.2
    assert any(int(a[2 if path.stem=='abs' else 4]) for a in aids)
    print("PASS intervention",path.stem)
    sys.exit(0)
if path.stem=='reverse':
    assert min(r['kmh'] for r in rows)<-2 and any(r['gear']==-1 for r in rows) and abs(last['kmh'])<.5
    print('PASS reverse engagement, motion and braking')
    sys.exit(0)
if path.stem=='gears':
    from itertools import groupby
    phases=[line.split(',') for line in path.read_text(errors='replace').splitlines() if line.startswith('DRIVE,')]
    assert len(phases)==len(rows)
    assert all(int(p[2])==0 for p in phases if int(p[4]) in (2,3))
    gears=[g for g,_ in groupby(int(p[2]) for p in phases if int(p[4])==0)]
    assert gears==[0,1,2,3,2,1,0,-1,0],gears
    assert all(r['gear']==0 for r in rows if r['seconds']<1.49)
    print("PASS settled RoR gears",gears)
    sys.exit(0)
if path.stem in ('left','right'):
    sign=1 if path.stem=='right' else -1
    assert sign*last['lateral_m']>.5,last
    # Positive game steering turns right. Positive HID force pushes left.
    samples=[list(map(float,line.split(',')[1:])) for line in path.read_text(errors='replace').splitlines() if line.startswith('RACK,')]
    assert samples and all(len(r)==10 and all(map(math.isfinite,r)) and abs(r[8])<=int(32767*.50) for r in samples)
    held=[r for r in samples if 5.4<r[0]<6.4]
    rack=statistics.median(r[3] for r in held)
    output=statistics.median(r[8] for r in held)
    assert sign*rack<0 and sign*output>32767*.10,(rack,output)
    assert any(abs(r[9])>.001 for r in held)
    assert all(r[8]==0 for r in samples if r[0]>20)
    print("PASS feedback preview, median rack and HID level",rack,output)
if path.stem=='recovery':
    from itertools import groupby
    states=[g for g,_ in groupby(r['running'] for r in rows)]
    assert states==[0,1,0,1],states
    assert any(not r['running'] and r['gear']==1 for r in rows if 2.6<r['seconds']<3.5)
assert last['seconds']>21 and any(r['running'] for r in rows)
assert any(r['gear']==1 and r['kmh']>1 for r in rows)
assert all(abs(r['clutch']+r['engagement']-1)<.01 for r in rows)
assert all(abs(r['kmh'])<.15 and r['running'] and not r['parked'] for r in rows if r['seconds']>=20) and 0<=last['gap_m']<=1 and abs(last['kmh'])<.15
print('PASS native drive and measured stop')
