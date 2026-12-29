#pragma once
#include <cmath>
#include <algorithm>
namespace School {
struct Assist {
    float abs=0,tc=0,esc=0,yaw=0;
    int wheel=-1;
    float pressure=0;
    void update(float dt,float speed,float steer,float measured){
        abs=std::max(0.f,abs-dt);
        tc=std::max(0.f,tc-dt);
        esc=std::max(0.f,esc-dt);
        yaw+=(measured-yaw)*dt/(.075f+dt);
        float limit=7.5f/std::max(speed,1.f);
        float target=std::max(-limit,std::min(limit,speed*steer*.48f/2.6f));
        float error=target-yaw;
        pressure=speed>7?std::min(.28f,std::max(0.f,(std::abs(error)-.16f)*.7f)):0;
        // Outside front wheel for excessive yaw, inside rear for insufficient yaw.
        wheel=(error*yaw<0?0:2)+(error>0?0:1);
    }
};
inline Assist& assist(){static Assist state;return state;}
}
