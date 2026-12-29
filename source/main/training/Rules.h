#pragma once
#include "Junction.h"
namespace School {
struct Rules {
    float remaining=0;
    const char* message="";
    int limit=50;
    bool speeding=false,stopped=false,enabled=true;
    int approachId=-1;
    float last=100;
    void warn(const char* reason){
        if(!enabled||remaining>0)return;
        message=reason;
        remaining=5;
    }
    void advance(float dt,float kmh,int posted){
        remaining=std::max(0.f,remaining-dt);
        limit=posted;
        if(kmh>limit+.5f&&!speeding){warn("Speed limit exceeded");speeding=true;}
        if(kmh<limit-.5f)speeding=false;
    }
    void line(int id,float distance,float kmh,bool stopSign,bool red){
        if(id!=approachId){approachId=id;stopped=false;last=distance;}
        if(distance>=0&&distance<3&&kmh<.25f)stopped=true;
        if(last>=0&&distance<0&&last-distance<3){
            if(red)warn("Red light - stop before the line");
            else if(stopSign&&!stopped)warn("STOP sign - come to a complete stop");
        }
        last=distance;
    }
};
inline Rules& rules(){static Rules state;return state;}
}
