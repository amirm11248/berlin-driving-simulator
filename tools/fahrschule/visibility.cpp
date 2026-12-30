#include "Visibility.h"
#include <cassert>
#include <cstdio>
using namespace School;
int main(){
    Visibility v;v.rain=true;
    for(int i=0;i<500;i++)v.step(.02,true,0);
    assert(v.fog>0&&v.water>.9&&v.check==0);
    v.demist=true;v.rain=false;
    int previous=0;
    for(int setting:{1,2,3}){
        v.wiper=setting;
        int starts=0;
        for(int i=0;i<500;i++)starts+=v.step(.02,true,0);
        assert(starts>previous&&v.water==0&&v.fog==0);previous=starts;
    }
    v={};v.washer=1.4;assert(v.step(.02,true,0)&&v.check>0&&v.water>0);
    float phase=v.phase;
    assert(!v.step(0,true,0)&&phase==v.phase);
    assert(!v.step(.02,false,0)&&phase==v.phase);
    puts("PASS rain, demist, washer, wipe cadence, pause and ignition check");
}
