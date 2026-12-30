#pragma once
#include "Junction.h"
#include <deque>
#include <cstring>
namespace School {
struct Rules {
    float remaining=0;
    const char* message="";
    std::deque<const char*> pending;
    int limit=50;
    bool speeding=false,stopped=false,enabled=true,arrowPending=false;
    int approachId=-1;
    float last=100;
    void warn(const char* reason){
        if(!enabled)return;
        if(remaining>0){
            if(!std::strcmp(message,reason)||pending.size()>=12)return;
            for(auto p:pending)if(!std::strcmp(p,reason))return;
            pending.push_back(reason);return;
        }
        message=reason;remaining=5;
    }
    void advance(float dt,float kmh,int posted){
        remaining=std::max(0.f,remaining-dt);
        if(!enabled){limit=posted;remaining=0;pending.clear();speeding=false;return;}
        if(!remaining&&!pending.empty()){warn(pending.front());pending.pop_front();}
        if(limit!=posted)speeding=false;
        limit=posted;
        if(kmh>limit+.5f&&!speeding){warn("Speed limit exceeded");speeding=true;}
        if(kmh<limit-.5f)speeding=false;
    }
    void line(int id,float distance,float kmh,bool stopSign,bool red,bool arrow=false){
        if(id!=approachId||distance>4){approachId=id;stopped=false;last=distance;}
        if(distance>=0&&distance<3&&kmh<.15f)stopped=true;
        if(last>=0&&distance<0&&last-distance<3){
            if(red&&arrow&&stopped)arrowPending=true;
            else if(red)warn("Red light - stop before the line");
            else if(stopSign&&!stopped)warn("STOP sign - come to a complete stop");
        }
        last=distance;
    }
    void turn(bool right,bool unsafe){
        if(!arrowPending)return;
        if(!right||unsafe)warn("Green arrow - right only after stopping and yielding");
        arrowPending=false;
    }
};
inline Rules& rules(){static Rules state;return state;}
}
