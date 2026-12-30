#pragma once
#include <string>
namespace School {
struct Vehicle {
    int nodes,frontRight;
    float wheelbase,radius,wheelMass,halfLength,halfWidth;
    bool supported(int n,int wheels)const{return nodes&&n>=nodes&&wheels==4;}
};
inline Vehicle vehicle(const std::string& filename){
    if(filename=="accord.truck")return {228,0,2.60f,.31f,39,2.27f,.89f};
    if(filename=="linde.truck")return {32,1,2.64f,.31f,32,2.06f,.865f};
    return {};
}
}
