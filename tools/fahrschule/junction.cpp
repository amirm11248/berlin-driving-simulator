#include "Junction.h"
#include <cassert>
#include <cstdio>
using namespace School;
int main(){
    for(int tick=0;tick<4400;tick++){
        float t=tick*.01f;
        bool a=light(t,false)!=Phase::Red,b=light(t,true)!=Phase::Red;
        assert(!(a&&b));
        if(walking(t))assert(!a&&!b);
    }
    assert(light(0,false)==Phase::Ready&&light(5,false)==Phase::Green);
    assert(light(11,false)==Phase::Amber&&light(15,false)==Phase::Red);
    assert(mustStop(Phase::Ready,1,0)&&mustStop(Phase::Red,5,4));
    assert(!mustStop(Phase::Amber,2,8)&&mustStop(Phase::Amber,16,8));
    assert(conflict(0,14,7,1,false,false)&&!conflict(0,-14,7,1,false,false));
    assert(!conflict(0,14,7,1,true,false)&&conflict(0,2,0,1,true,false));
    assert(approach(8,-1)==0&&approach(8,20)==8);
    puts("PASS signal separation, crossing phase, amber, occupied junction and right-side priority");
}
