#pragma once
#include <cmath>
namespace School {
inline float relief(float x,float z){
    if(z>1085&&z<1091&&x>=70&&x<=1210){
        float d=std::abs(std::abs(z-1088)-1.75f)-.72f;
        if(std::abs(d)<.09f)return .006f*(1+std::cos(34.906585f*d));
    }
    if(x>350&&x<392&&z>317&&z<323){
        float fade=std::min(1.f,std::min(x-350,392-x));
        return fade*.002f*(std::cos(28*x)+std::cos(37*z));
    }
    if(x>732&&x<735&&z>188&&z<192){
        float u=(x-733.5f)/.72f,v=(z-190.95f)/.44f;
        float q=1-u*u-v*v;
        if(q>0)return -.038f*q*q;
    }
    return 0;
}
}
