"""Factory data consistency and generated asset checks. No simulator claims."""
from pathlib import Path
import math, json, os, subprocess, sys, tempfile, zipfile
base=Path(__file__).resolve().parent
spec=json.loads((base/'reference.json').read_text())
assert abs(spec['wheelbase']-107.7*.0254)<.00001
assert abs(spec['mass']-75-2932*.45359237)<1
assert abs(spec['peak']-138*1.35581795)<.1
assert abs(6500*math.pi/30*spec['peak']*.925-158*745.7)<100
assert spec['gears']==[3.643,2.08,1.361,1.024,.83,.686]
rpm={kmh:[round(kmh/3.6*60/(2*math.pi*spec['radius'])*spec['final']*ratio) for ratio in spec['gears']] for kmh in (30,50,80)}
print('Reference kinematics (assumed rolling radius)',json.dumps(rpm))
if (base.parents[1]/'content/simple2-terrain/simple2_a.terrn2').exists():
    with tempfile.TemporaryDirectory() as t:
        for car in ('linde','compact'):
            mods=Path(t)/'mods'
            subprocess.run([sys.executable,base/'pack.py',mods],check=True,env=dict(os.environ,SCHULE_PAD=car))
            with zipfile.ZipFile(mods/'Fahrschule.zip') as z:
                data=z.read(car+'.truck').decode().splitlines()
            params=json.loads((base/('compact.json' if car=='linde' else 'reference.json')).read_text())
            gears=list(map(float,data[data.index('engine')+1].split(',')))
            assert gears[6:-1]==params['gears'] and gears[3]==params['final']
            nodes=data[data.index('nodes')+1:]
            assert abs(float(nodes[12].split(',')[1])-float(nodes[4].split(',')[1])-params['wheelbase'])<.0001
    print('PASS generated Linde and compact rigs')
else:
    print('SKIP generated asset validation (content submodule absent)')
