#pragma once
#include <algorithm>
#include <cmath>

namespace School {
// All quantities here are referred to the engine shaft. A conservative
// impulse bound leaves margin for the solver's one-step wheel response.
struct ClutchCurve {
    float freeTravel=.12f, coupled=.92f, capacityNm=205;
    float capacity(float engagement)const{
        if(!(coupled>freeTravel&&capacityNm>0)||!std::isfinite(engagement+capacityNm))return 0;
        float x=std::max(0.f,std::min(1.f,(engagement-freeTravel)/(coupled-freeTravel)));
        return capacityNm*x*x*(3-2*x);
    }
};
inline double heatJ(float torque,float slipRPM,float dt){
    return dt>0&&std::isfinite(torque+slipRPM+dt)?std::abs(double(torque)*slipRPM)*.10471975511966*dt:0;
}
struct ClutchSample {
    float capacity=0,request=0,torque=0;
};
inline ClutchSample clutchSample(float engagement,float engineRPM,float inputRPM,
                         float ratio,float inertiaPerRPM,float wheelInertia,float dt,ClutchCurve curve={}){
    if(!std::isfinite(engagement+engineRPM+inputRPM+ratio+inertiaPerRPM+wheelInertia+dt))return {};
    if(engagement<=curve.freeTravel||ratio==0||dt<=0||wheelInertia<=0||inertiaPerRPM<=0)return {};
    constexpr float rpmToRad=.104719755f;
    float capacity=curve.capacity(engagement);
    float slip=(engineRPM-inputRPM)*rpmToRad;
    float invInertia=rpmToRad/inertiaPerRPM+ratio*ratio/wheelInertia;
    float match=.15f*slip/(dt*invInertia);
    return {capacity,match,std::max(-capacity,std::min(match,capacity))};
}
inline float transmitted(float engagement,float engineRPM,float inputRPM,
                         float ratio,float inertiaPerRPM,float wheelInertia,float dt,ClutchCurve curve={}){
    return clutchSample(engagement,engineRPM,inputRPM,ratio,inertiaPerRPM,wheelInertia,dt,curve).torque;
}
}

namespace School {
// Provisional compact only. A limited integral trims out steady accessory
// loads. Freeze integration on saturation and bleed it away off idle.
struct IdleControl {
    float trim=0,output=0;
    float update(float rpm,float target,float throttle,float dt,bool running){
        if(!running||!std::isfinite(rpm+target+throttle+dt)||dt<=0){
            trim=output=0;return 0;
        }
        float error=target-rpm;
        float request=.045f+error*.00085f+trim;
        if(throttle>.1f||error< -100)trim*=1-std::min(dt*4,1.f);
        else if((request<.25f||error<0)&&(request>0||error>0))
            trim=std::max(-.03f,std::min(.12f,trim+dt*.0005f*error));
        output+=(std::max(0.f,std::min(.25f,request))-output)*dt/(.09f+dt);
        return output;
    }
};
}
