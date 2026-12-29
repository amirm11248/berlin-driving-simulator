#pragma once
#include <algorithm>
#include <cmath>
namespace School {
enum class Phase { Red,Ready,Green,Amber };
inline Phase light(float clock,bool vertical){
    float t=std::fmod(clock,44.f)-(vertical?16:0);
    if(t<0||t>=14)return Phase::Red;
    if(t<1)return Phase::Ready;
    return t<11?Phase::Green:Phase::Amber;
}
inline bool walking(float clock){float t=std::fmod(clock,44.f);return t>=32&&t<40;}
inline bool mustStop(Phase phase,float gap,float speed){
    if(gap<-.15f||phase==Phase::Green)return false;
    return phase!=Phase::Amber||gap>speed*.35f+speed*speed/8;
}
inline float approach(float speed,float gap){
    gap=std::max(0.f,gap);
    return std::min(speed,std::min(gap*1.6f,std::sqrt(6*gap)));
}
inline bool conflict(float ahead,float lateral,float toward,float ownArrival,bool signal,bool circle){
    if(std::abs(ahead)<4.4f&&std::abs(lateral)<4.4f)return true;
    if(circle)return lateral<0&&std::abs(lateral)<15&&std::abs(ahead)<13;
    if(signal||lateral<0||lateral>32||std::abs(ahead)>4||toward<.35f)return false;
    return lateral/toward<ownArrival+2.3f;
}
}
