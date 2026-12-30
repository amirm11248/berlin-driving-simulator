#pragma once
#include "School.h"
namespace School {
struct Visibility {
    bool rain=false,night=false,demist=false,belt=false,glare=false,rearFog=false;
    int wiper=0;
    float water=0,fog=0,phase=0,washer=0,wait=0,check=0;
    bool ignition=false;
    bool step(float dt,bool key,float speed){
        if(!(dt>0&&dt<=.15f&&std::isfinite(speed)))return false;
        check=key&&!ignition?1.2f:std::max(0.f,check-dt);
        ignition=key;
        water=clamp(water+dt*((rain?.13f:0)+(washer>0?.9f:0)-.022f-.0003f*std::abs(speed)));
        fog=clamp(fog+dt*(key&&demist?-.14f:rain?.009f:-.015f));
        washer=std::max(0.f,washer-dt);wait=std::max(0.f,wait-dt);
        if(!key||wait>0||(!wiper&&!washer&&!phase))return false;
        bool start=!phase;
        phase+=dt*(wiper==3?1.55f:.88f);
        water*=1-clamp(dt*4);
        if(phase>=1){phase=0;wait=wiper==1?2.8f:0;}
        return start;
    }
};
}
