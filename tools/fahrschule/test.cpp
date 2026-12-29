#include "School.h"
#include <cassert>
#include <cstdio>
using namespace School;
int main(){
    uint8_t bytes[]={1,15,0,0,0,128,255,255,255,7};
    Raw r;
    Calibration cal;
    assert(!decode(0,bytes,10,r)&&!decode(1,bytes,8,r));
    assert(!decode(1,bytes,11,r)&&!decode(1,nullptr,10,r));
    assert(decode(1,bytes+1,9,r)&&cal.apply(r).neutral());
    bytes[0]=2;assert(!decode(1,bytes,10,r));bytes[0]=1;
    bytes[2]=193;bytes[3]=63;
    assert(decode(1,bytes,10,r)&&r.buttons==Up);
    bytes[2]=2;assert(decode(1,bytes,10,r)&&r.buttons==Down);
    r.pedal[0]=70;cal.end[0]=70;
    assert(cal.apply(r).gas==1&&cal.apply(r).brake==0);
    r.pedal[1]=0;cal.rest[2]=0;cal.end[2]=255;
    assert(cal.apply(r).brake==1&&cal.apply(r).gas==1&&cal.apply(r).clutch==1);
    r.x=0;assert(cal.apply(r).steer==-1);r.x=65535;assert(cal.apply(r).steer==1);
    cal.left=29200;cal.right=36000;
    assert(!cal.valid());cal.limited=true;assert(cal.valid());
    r.x=29200;assert(cal.apply(r).steer==-1);
    r.x=36000;assert(cal.apply(r).steer==1);
    r.x=32760;assert(cal.apply(r).steer==0);
    cal.end[0]=250;assert(!cal.valid());
    Stream s;assert(!s.arm());Controls c;
    s.submit(c,0);assert(s.arm());c.buttons=Up;c.clutch=1;
    s.submit(c,1);s.submit(c,1.001);s.submit({},1.002);
    assert(s.count==1&&s.edges[0].at.clutch==1);
    s.count=0;s.submit(c,2);c.buttons|=Down;s.submit(c,2.001);
    assert(!s.edges[0].press);s.submit({},35);assert(s.armed);
    for(int i=0;i<34;i++){c.buttons=Up;s.submit(c,36);s.submit({},36);}
    assert(!s.armed&&s.overflow&&!s.count);
    s.disconnect();s.submit(c,37);assert(!s.arm()&&s.generation==1);
    s.submit({},38);assert(s.arm());s.flush();assert(!s.armed);
    Selector q;
    int g=0;
    for(int n:{1,2,3,2,1,0,-1,0}){
        int request=n<0?Reverse:n>g?Up:Down;
        assert(q.target(g,request,.749,0,6,0,6200)==g);
        g=q.target(g,request,.75,0,6,0,6200);assert(g==n);
    }
    assert(q.target(0,Down,1,0,6,0,6200)==0);
    assert(q.target(0,Up,1,-1,6,0,6200)==0);
    assert(q.target(2,Down,1,75,6,7000,6200)==2);
    c.buttons=Reverse;c.brake=1;
    for(int i=0;i<60;i++)assert(!q.reverse(c,0,.5,.01));
    for(int i=0;i<49;i++)assert(!q.reverse(c,0,0,.01));
    assert(q.reverse(c,0,0,.01)&&!q.reverse(c,0,0,.01));
    puts("PASS synthetic HID, calibration, reconnect, edges, selector");
}
