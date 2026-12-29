#include "Rules.h"
#include <cassert>
#include <cstdio>
using namespace School;
int main(){
    Rules r;
    r.advance(.1f,30,30);
    assert(!r.remaining);
    r.advance(.1f,32,30);
    assert(r.remaining==5);
    for(int i=0;i<49;i++)r.advance(.1f,35,30);
    assert(r.remaining>0);
    r.advance(.101f,35,30);
    assert(!r.remaining);
    r.line(1,1,0,true,false);
    r.line(1,-.1f,3,true,false);
    assert(!r.remaining);
    r.line(2,.2f,4,true,false);
    r.line(2,-.1f,4,true,false);
    assert(r.remaining==5);
    r.advance(5,0,50);
    r.line(3,.1f,0,false,true);
    r.line(3,-.1f,1,false,true);
    assert(r.remaining==5);
    r.enabled=false;
    r.advance(5,0,30);
    r.advance(.2f,40,30);
    assert(!r.remaining);
    puts("PASS warning duration, posted speed, red light, full and rolling stops, mute");
}
