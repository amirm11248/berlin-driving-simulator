#include "Manual.h"
#include <cassert>
#include <cstdio>
using namespace School;
int main(){
    Manual m;
    Controls c;
    assert(m.changed(2)&&m.blocked(2,c,30,3000,1800,6200,true)&&m.rasp>0);
    c.clutch=.5f;
    assert(m.blocked(2,c,30,3000,1800,6200,false));
    c.clutch=1;
    assert(!m.changed(2)&&m.changed(0)&&m.changed(2));
    assert(!m.blocked(2,c,30,3000,1800,6200,true));
    assert(m.blocked(1,c,70,3000,7200,6200,true));
    c.brake=1;
    assert(m.blocked(-1,c,2,800,0,6200,true));
    assert(!m.blocked(-1,c,0,800,0,6200,true));
    for(int hz:{30,60,120}){
        auto run=[&](int count,float pedal,float gas,float brake,float rpm,float slip,float torque){
            const char* result=nullptr;
            c.clutch=pedal;c.gas=gas;c.brake=brake;
            while(count--){
                auto hint=m.update(1.f/hz,c,3,35,rpm,800,slip,torque);
                if(hint)result=hint;
            }
            return result;
        };
        m={};
        assert(!run(hz,0,0,.4,1400,0,-10));
        assert(run(hz/5,0,0,.4,700,0,-10)&&m.rough>0);
        assert(!run(hz,1,0,.4,800,500,0)&&!m.rough);
        assert(run(hz,1,.6,0,2200,1400,0));
        assert(run(1,0,0,0,900,0,100));
        assert(run(hz,0,.8,0,1050,0,100));
        assert(run(4*hz,.5,.3,0,2000,800,65));
        assert(!run(hz,1,0,0,1800,80,0));
        assert(!run(hz,0,.4,0,1720,0,70));
    }
    puts("PASS manual shift rejection, recovery and pedal timing");
}
