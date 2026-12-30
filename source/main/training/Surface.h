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

#include <algorithm>
#include <cstdlib>
#include <cstring>
namespace School {
struct TestStrip {
    int grade=0;
    bool surface=false;
    // Drive west from (500,512). The bypass is 5 m north.
    float height(float x,float z)const{
        float s=500-x,r=512-z;
        if(std::abs(r)>3||s< -20||s>200)return 0;
        if(!surface){
            // Integral of a trapezoidal slope profile, flat ends.
            float u=std::min(s+20,200-s);
            return .01f*grade*(u<10?u*u/20:u<80?u-5:80-(90-u)*(90-u)/20);
        }
        auto pulse=[](float d,float half){
            return std::abs(d)<half?.5f*(1+std::cos(3.14159265f*d/half)):0.f;
        };
        float h=.009f*(pulse(s-8,.12f)*pulse(r+.70f,.6f)+pulse(s-13,.12f)*pulse(r-.70f,.6f));
        h+=.045f*pulse(s-19,1.4f);
        for(float rail:{25.f,26.44f})h+=.012f*pulse(s-rail-.4f*r,.12f);
        h+=.003f*pulse(s-34,5)*std::cos(25*s)*std::cos(11*r);
        h+=.002f*pulse(s-44,5)*(std::sin(17*s+r)+std::sin(24*s-2*r));
        h+=.005f*pulse(s-54,5)*(std::sin(21*s+r)+std::sin(13*s-3*r));
        h+=.036f*(1-pulse(s-62,1))*pulse(s-62,3);
        h+=.04f*pulse(s-69,.45f);
        return h;
    }
    float friction(float x,float z)const{
        float s=500-x;
        return surface&&std::abs(z-512)<3&&((s>74&&s<84)||(s>88&&s<99&&z>512))?.58f:1;
    }
};
inline const TestStrip* strip(){
    static const char* mode=std::getenv("SCHULE_FIXTURE");
    static const TestStrip path{std::getenv("SCHULE_GRADE")?std::atoi(std::getenv("SCHULE_GRADE")):0,
                                mode&&!std::strcmp(mode,"surface")};
    return mode&&std::getenv("SCHULE_PAD")?&path:nullptr;
}
inline float gripScale(float x,float z){
    static const bool wet=std::getenv("SCHULE_TEST")&&std::getenv("SCHULE_PAD")&&std::getenv("SCHULE_WET");
    static const auto lane=strip();
    return wet?.58f:lane?lane->friction(x,z):1.f;
}
}
