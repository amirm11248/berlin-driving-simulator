#include "Assist.h"
#include <cassert>
#include <cstdio>
int main(){
    School::Assist aid;
    for(int i=0;i<2000;i++)aid.update(.0005f,5,1,1);
    assert(aid.pressure==0);
    for(float sign:{-1.f,1.f}){
        aid={};
        aid.update(.0005f,16,.4f*sign,0);
        assert(aid.pressure>0&&aid.wheel==(sign>0?2:3));
        for(int i=0;i<800;i++)aid.update(.0005f,16,0,sign);
        assert(aid.pressure>0&&aid.pressure<=.28f&&aid.wheel==(sign>0?1:0));
        aid.abs=aid.tc=aid.esc=.25f;
        for(int i=0;i<1000;i++)aid.update(.0005f,15,0,0);
        assert(!aid.abs&&!aid.tc&&!aid.esc&&!aid.pressure);
    }
    puts("PASS yaw request direction, cap, low speed inhibit and indicator decay");
}
