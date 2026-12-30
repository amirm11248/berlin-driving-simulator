#pragma once
#include <cmath>
namespace School {
struct Grade {
    float slope=0,settled=0;
    bool valid=false;
    void sample(float dt,const float (&height)[4],float base,float speed){
        float left=height[0]-height[2],right=height[1]-height[3];
        float raw=.5f*(left+right)/base;
        if(!(dt>0&&dt<=.15f&&base>1&&std::abs(raw)<.4f&&std::abs(left-right)<.07f&&
            std::abs(height[0]-height[1])<.16f&&std::isfinite(speed))){
            *this={};return;
        }
        slope=valid?slope+(raw-slope)*dt/(.12f+dt):raw;
        valid=true;
        settled=std::abs(speed)<.25f&&std::abs(slope)>=.025f?settled+dt:0;
    }
};
}
