"""Generate an offline SVG of a WINDOW stream, without plotting dependencies."""
import math,sys
from pathlib import Path
src=Path(sys.argv[1])
with src.open(errors='replace') as stream:
    samples=[list(map(float,line.split(',')[1:])) for line in stream if line.startswith('WINDOW,')]
if len(samples)<2 or any(len(row)!=12 or not all(map(math.isfinite,row)) for row in samples):
    sys.exit('Need finite WINDOW records')
plots=[('Hydro rack, raw',3),('Left slip, rad',4),('Right slip, rad',5),('Rack',6),('Road',7),
       ('Damping and scrub',8),('HID request',9),('Clipping',10),('Slew limited',11)]
svg=['<svg xmlns="http://www.w3.org/2000/svg" width="1180" height="1010" viewBox="0 0 1180 1010">',
     '<rect width="1180" height="1010" fill="#10222d"/>',
     '<g fill="#e1f4f3" font-family="sans-serif" font-size="15">',
     '<text x="20" y="32">Steering observations in solver order · amplitudes scaled independently</text>']
for k,(label,col) in enumerate(plots):
    vals=[r[col] for r in samples]
    peak=max(map(abs,vals))
    y=98+k*103
    svg.extend([f'<text x="20" y="{y-4}">{label}</text>',f'<text x="20" y="{y+17}">Peak {peak:.4g}</text>',
                f'<path d="M205 {y}h950" stroke="#516876"/>'])
    # Preserve both extrema per pixel rather than decimating short pulses.
    step=max(1,len(vals)//950)
    points=[]
    for i in range(0,len(vals),step):
        idx=range(i,min(i+step,len(vals)))
        for j in sorted({min(idx,key=vals.__getitem__),max(idx,key=vals.__getitem__)}):
            points.append(f'{205+950*j/(len(vals)-1):.2f},{y-42*vals[j]/(peak or 1):.2f}')
    color='#f7bd78' if col>=9 else '#60dbc2'
    svg.append(f'<polyline points="{" ".join(points)}" stroke="{color}" stroke-width="1.45" fill="none"/>')
svg.extend([f'<text x="205" y="986">{len(samples)} windows · {sum(r[10] for r in samples)/len(samples):.2%} hard clipped · {sum(r[11] for r in samples)/len(samples):.2%} slew limited</text>','</g></svg>'])
src.with_suffix('.svg').write_text('\n'.join(svg))
