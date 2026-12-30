"""Analyse native pad samples. Wheel order is spatial FR, FL, RR, RL."""
from math import atan2, cos, hypot, isfinite, pi, sin
from statistics import mean, median

def fit(points):
    # Centre first so that a pad far from the origin does not dominate
    # the small road-wheel displacements in the normal equations.
    mx,mz=map(mean,zip(*points))
    p=[(x-mx,z-mz) for x,z in points]
    xx=sum(x*x for x,z in p)
    zz=sum(z*z for x,z in p)
    xz=sum(x*z for x,z in p)
    xr=sum(x*(x*x+z*z) for x,z in p)/2
    zr=sum(z*(x*x+z*z) for x,z in p)/2
    det=xx*zz-xz*xz
    if det<=1e-8*(xx+zz)**2:raise ValueError('degenerate circle')
    cx=(xr*zz-zr*xz)/det
    cz=(zr*xx-xr*xz)/det
    radii=[hypot(x-cx,z-cz) for x,z in p]
    angles=[atan2(z-cz,x-cx) for x,z in p]
    sweep=sum(atan2(sin(b-a),cos(b-a)) for a,b in zip(angles,angles[1:]))
    if abs(sweep)<1.9*pi:raise ValueError('insufficient full-lock sweep')
    return dict(radius_m=mean(radii),sweep_deg=sweep*180/pi,
                rms_m=mean((r-mean(radii))**2 for r in radii)**.5,
                center=[mx+cx,mz+cz])

def analyse(rows,circle=False):
    if not rows or any(len(r)!=16 or not all(map(isfinite,r)) for r in rows):
        raise ValueError('missing or malformed wheel samples')
    groups=[rows[i:i+4] for i in range(0,len(rows),4)]
    if any([w[1] for w in g]!=[0,1,2,3] or len({w[0] for w in g})!=1 for g in groups):
        raise ValueError('incomplete wheel set')
    rest=[g for g in groups if 1<=g[0][0]<2 and all(abs(w[11])<.15 for w in g)]
    if len(rest)<4:raise ValueError('insufficient stationary samples')
    load=[mean(w[5] for w in wheels) for wheels in zip(*rest)]
    weight=mean(g[0][12] for g in rest)*9.81
    if weight<=0 or sum(load)<=0:raise ValueError('missing support')
    result=dict(normal_n=load,weight_n=weight,support_fraction=sum(load)/weight,
                static_front_fraction=sum(load[:2])/sum(load),wheels={})
    for i,name in enumerate(('FR','FL','RR','RL')):
        wheel=[g[i] for g in groups]
        static=[g[i] for g in rest]
        data=dict(toe_right_deg=median(w[6] for w in static),camber_deg=median(w[7] for w in static),
                  hub_y_m=median(w[3] for w in static),hub_body_travel_m=max(w[8] for w in wheel)-min(w[8] for w in wheel),
                  abs_samples=sum(w[9]<.99 and w[14]>.01 for w in wheel),tc_samples=sum(w[10]<.99 for w in wheel),
                  peak_slip=max(abs(w[13]) for w in wheel))
        if circle:
            locked=[w for w in wheel if w[0]>7 and abs(w[15])>.9]
            if len(locked)<30:raise ValueError('steering lock not reached')
            data['lock_deg']=median(w[6] for w in locked)
            data['path']=fit([(w[2],w[4]) for w in locked])
        result['wheels'][name]=data
    if circle:
        radii=[w['path']['radius_m'] for w in result['wheels'].values()]
        result.update(front_outer_hub_diameter_m=2*max(radii[:2]),
                      inner_rear_cut_in_m=min(radii[:2])-min(radii[2:]))
    return result

def self_test():
    for sign in (-1,1):
        rows=[]
        for tick in range(220):
            a=sign*max(0,tick-70)*.055
            for i,r in enumerate((5.5,4,5,3.5)):
                rows.append([tick/10,i,500+r*cos(a),.31,512+r*sin(a),2452.5,0,0,.15,1,1,0,1000,0,0,sign])
        g=analyse(rows,True)
        assert abs(g['support_fraction']-1)<1e-6
        assert abs(g['front_outer_hub_diameter_m']-11)<1e-6
        assert abs(g['inner_rear_cut_in_m']-.5)<1e-6
        for bad in (rows[:-1],rows[:95*4]):
            try:analyse(bad,True)
            except ValueError:pass
            else:raise AssertionError('accepted incomplete circle')
    print('PASS wheel load, signed circle, rear cut-in and partial coverage rejection')
