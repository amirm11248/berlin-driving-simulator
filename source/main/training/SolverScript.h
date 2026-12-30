#pragma once
#include "School.h"
namespace School {
// Fixed-time replay after neutral/start/first-gear preflight. Pedals and
// handwheel are prescribed independently of frame dt and vehicle response.
inline Controls padInput(double t,bool sweep){
    Controls c;
    c.gas=t<.2?0:t<3.5?.24f:t<13.5?.12f:0;
    c.brake=t<.1?.7f:t>=13.5?.65f:0;
    c.clutch=t>=13.5?1:clamp(1-(t-.3)*.38);
    if(sweep&&t>=4&&t<9)c.steer=.15f*std::sin((t-4)*1.2566370614);
    return c;
}
struct SolverScript {
    int owner=-1;
    double elapsed=0;
    bool sweep=false;
    void reset(){owner=-1;elapsed=0;}
    Controls step(float dt){
        auto c=padInput(elapsed,sweep);
        elapsed+=double(dt);
        return c;
    }
};
// Configured only between SyncWithSimThread and UpdateActors.
inline SolverScript& script(){static SolverScript state;return state;}
}
