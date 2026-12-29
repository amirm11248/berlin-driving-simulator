#pragma once
#include <algorithm>
#include <cmath>

namespace School {
// All quantities here are referred to the engine shaft. A conservative
// impulse bound leaves margin for the solver's one-step wheel response.
inline float transmitted(float engagement,float engineRPM,float inputRPM,
                         float ratio,float inertiaPerRPM,float wheelInertia,float dt){
    if(engagement<=.12f||ratio==0||dt<=0||wheelInertia<=0||inertiaPerRPM<=0)return 0;
    constexpr float rpmToRad=.104719755f;
    float x=std::min(1.f,(engagement-.12f)/.8f);
    float capacity=205*x*x*(3-2*x);
    float slip=(engineRPM-inputRPM)*rpmToRad;
    float invInertia=rpmToRad/inertiaPerRPM+ratio*ratio/wheelInertia;
    float match=.15f*slip/(dt*invInertia);
    return std::max(-capacity,std::min(match,capacity));
}
}
