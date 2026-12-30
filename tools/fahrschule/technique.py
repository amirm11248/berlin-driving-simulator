"""Run native manual pedal trajectories sequentially using the automation profile."""
from pathlib import Path
import math, os, subprocess
here=Path(__file__).resolve().parent
result={}
for mode in ('normal','late','dump','gentle','second','flare','interrupt'):
    log=here.parents[2]/'.build'/('technique-'+mode+'.log')
    env={k:v for k,v in os.environ.items() if not k.startswith('SCHULE_')}
    env.update(SCHULE_TEST='technique',SCHULE_TECHNIQUE=mode,SCHULE_SECONDS='13',
               SCHULE_CLEAR='1',SCHULE_PAD='accord',SCHULE_FPS='30')
    with log.open('w') as stream:
        subprocess.run([here/'launch'],env=env,stdout=stream,stderr=stream,check=True,timeout=140)
    lines=log.read_text(errors='replace').splitlines()
    def data(tag):
        rows=[list(map(float,line.split(',')[1:])) for line in lines if line.startswith(tag+',')]
        assert rows and all(math.isfinite(x) for r in rows for x in r)
        return rows
    trace=data('TRACE')
    drive=data('DRIVE')
    shaft=data('SHAFT')
    support=data('SUPPORT')
    assert trace[-1][0]>=13 and any(r[9] and r[0]<2.5 for r in trace)
    assert all(r[5]==0 for r in shaft if r[1]==0 or r[2]==0 or r[10]==0)
    assert not any(r[1] for r in data('MECH'))
    result[mode]=dict(peak=max(r[2] for r in trace),energy=shaft[-1][6],
        rpm=max(r[4] for r in trace),jerk=max(abs(r[5]) for r in support),
        final_running=bool(trace[-1][9]),gears=sorted(set(r[3] for r in trace)),
        reasons=sorted(set(r[4] for r in drive)),
        events=[l.split(',')[2] for l in lines if l.startswith('LESSON,')])
    print(mode,result[mode],flush=True)
assert result['normal']['peak']>5 and result['normal']['final_running']
assert not result['late']['final_running'] and not result['dump']['final_running']
assert result['flare']['energy']>result['normal']['energy']
assert 2 in result['second']['gears']
assert 4 in result['interrupt']['reasons'] and 2 not in result['interrupt']['gears']

assert 'C01' in result['late']['events'] and 'C02' in result['dump']['events']
assert result['gentle']['final_running'] and result['gentle']['peak']>result['dump']['peak']
assert 'C04' in result['flare']['events'] and 'G02' not in result['flare']['events']
assert 'G09' in result['interrupt']['events']
assert not {'C01','C02','C05','E02'}.intersection(result['normal']['events'])
print('PASS staged launches, stall attribution, high slip and interrupted shift')
