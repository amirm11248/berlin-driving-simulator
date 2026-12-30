import sys,math,statistics
mode=sys.argv[1]
lines=open('../.build/'+mode+'.log',errors='ignore').readlines()
def values(tag):return [list(map(float,l.strip().split(',')[1:])) for l in lines if l.startswith(tag+',')]
rows=values('TRACE')
assert rows[-1][0]>21
print(mode,'peak',max(r[2] for r in rows),'broken',max(r[1] for r in values('MECH')))
if mode=='stop50':
 a=next(r for r in rows if r[8]==1)
 b=next(r for r in rows if r[0]>a[0] and r[2]<.2)
 print('braking',a[2],a[1]-b[1],'metres',b[0]-a[0],'seconds')
else:
 points=values('PATH')
 for t in (8,11,14,17,20):
  group=[p for p in points if t-1<p[0]<t+1]
  print(t,*(round(statistics.mean(c),3) for c in zip(*group)))
assert not any(r[1] for r in values("MECH")), "structural damage during test"
if mode=="mistakes":
 def at(t):return min(rows,key=lambda r:abs(r[0]-t))
 assert at(2.15)[3]==0 and at(3.7)[3]==3 and at(3.7)[9]
 assert not at(4.5)[9] and not at(5.9)[9] and at(7.9)[9]
 assert at(9.4)[8]==0 and at(9.4)[3]==-1 and at(10.9)[3]==-1
 print("PASS clutchless rejection, high gear stall, restart interlock, reverse without service brake")
elif mode=="circle":
 p=[r for r in values('PATH') if r[0]>6]
 diameter=max(max(r[i] for r in p)-min(r[i] for r in p) for i in [5,7])+.20
 print("Outer front track diameter including tire width",diameter)
 assert 10.5<diameter<11.6
elif mode=="stop50":
 assert 49.8<a[2]<51 and 11<a[1]-b[1]<13
elif mode=="skid":
 assert max(r[2] for r in rows)>=50, "Did not reach skid approach speed"
 p=values('PATH')
 peak=max(r[4] for r in p)
 print("Peak speed × yaw rate / g",peak)
 assert .75<peak<.93
elif mode=="auto":
 assert max(r[3] for r in rows)>=2 and rows[-1][9] and abs(rows[-1][2])<.3
