#pragma once
#include <string>
#include "Clutch.h"
namespace School {
struct Vehicle {
    int nodes,frontRight;
    float wheelbase,radius,wheelMass,halfLength,halfWidth;
    ClutchCurve clutch{};
    bool supported(int n,int wheels)const{return nodes&&n>=nodes&&wheels==4;}
};
inline Vehicle vehicle(const std::string& filename){
    if(filename=="accord.truck")return {228,0,2.60f,.31f,39,2.27f,.89f};
    if(filename=="compact.truck")return {32,1,2.73558f,.313f,32,2.2733f,.90043f};
    if(filename=="linde.truck")return {32,1,2.64f,.31f,32,2.06f,.865f};
    return {};
}
}

#include <algorithm>
#include <cmath>
namespace School {
inline float brakeCapacity(float normal,float friction,float torque,float radius){
    return radius>0&&normal>0&&friction>0&&torque>0?std::min(normal*friction,torque/radius):0;
}
inline bool canHold(float mass,float sine,float available,float drift,float dt){
    return mass>0&&dt>0&&available>0&&mass*(9.81f*std::abs(sine)+drift/dt)<=available;
}
}
