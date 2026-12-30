"""Summarize only the most recent Mac validation's matching native reports."""
import json, statistics, sys
from pathlib import Path
out=Path(__file__).resolve().parents[3]/'.build'
run=json.loads((out/'validation/mac.json').read_text())
print('Revision',run['commit'])
checks=run['checks']
failed=[name for name,test in checks.items() if test['exit']]
print(len(checks),'completed',len(failed),'failed',*failed)
def metrics(name):
    if name not in checks:return None
    path=out/'bench'/(name+'.json')
    log=out/'validation'/checks[name]['log']
    if not path.exists() or path.name not in log.read_text(errors='replace'):return None
    data=json.loads(path.read_text())
    return data if data['commit']==run['commit'] else None
for kmh in (10,30,50):
    for surface in ('dry','wet'):
        values=[]
        for i in range(5):
            data=metrics(f'brake{kmh}-{surface}-{i}')
            if data and data['valid'] and data['braking']['matched']:
                values.append(data['braking']['metres'])
        if values:
            print(kmh,surface,len(values),'stops, min / median / max m',
                  *(round(x,3) for x in (min(values),statistics.median(values),max(values))))
for grade in (0,3,6,10,15):
    for direction in ('up','down'):
        for method in ('foot','park','assist'):
            name=f'hill{grade}-{method}-{direction}'
            m=metrics(name)
            if m:
                print(name,'valid',m['valid'],'slope',m.get('grade_observed'),
                      'rollback m',round(m['rollback_m'],3),'stall',m['stalled'])
for name in ('timed-city','soak-30','soak-60'):
    m=metrics(name)
    if m:
        print(name,'valid',m['valid'],'fps',round(m['fps'],2),'frame ms',m['frame_ms'],
              'moving s',round(m['moving_s']),'misses',m['missed'],'thermal s',m['thermal_s'],
              'CPU s',round(m['child_cpu_s']),'peak MiB',round(m['child_peak_rss_bytes']/2**20))
if failed:sys.exit(1)
