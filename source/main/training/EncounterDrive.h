#pragma once
#include "Conflict.h"
#include <cstdlib>
#include <cstring>

namespace School {
// Closed exercises use the district's actual van and work-barrier coordinates.
// The moving actor is present before the player approaches the decision point.
struct EncounterDrive {
    enum Kind {None,Van,Works,Response};
    Kind kind=None;
    Footprint actor{};
    float elapsed=0,travel=0,limit=0,pace=0,acceleration=0,delay=0;
    float seenFor=0,firstVisible=-1,firstThreat=-1,firstMargin=0;
    bool started=false,reacted=false,exposed=false,contact=false,cleared=false;
    static constexpr Footprint van{369.5f,67.05f,1,0,2.5f,.95f,0,0};
    void restart(){
        const char* seed=std::getenv("SCHULE_SEED");
        reset(selected(),seed?unsigned(std::strtoul(seed,nullptr,10)):421);
    }
    const char* prompt()const{
        if(kind==Van)return "Fahren Sie am Lieferwagen vorbei, sobald es sicher ist.";
        if(kind==Works)return "Folgen Sie der Straße durch die Engstelle.";
        return "Fahren Sie an der nächsten Kreuzung geradeaus.";
    }
    static Kind selected(){
        auto name=std::getenv("SCHULE_ENCOUNTER");
        if(!name)return None;
        return !std::strcmp(name,"van")?Van:!std::strcmp(name,"works")?Works:!std::strcmp(name,"response")?Response:None;
    }
    void reset(Kind choice,unsigned seed){
        *this={};kind=choice;
        float variation=float((seed*2654435761u)%101)/100;
        delay=.32f+.14f*variation;
        if(kind==Van){
            actor={372.55f,68.05f,0,-1,.29f,.29f,0,0};
            limit=7.4f;pace=1.38f+.14f*variation;acceleration=1.9f;
        }else if(kind==Works){
            actor={594,321.58f,1,0,2.08f,.9f,0,0};
            limit=90;pace=7.7f+.6f*variation;acceleration=2.3f;
        }else if(kind==Response){
            actor={702.4f,932,0,1,2.08f,.9f,0,0};
            limit=78;pace=9.6f+.8f*variation;acceleration=3;
        }
    }
    // Finite line segment against an oriented obstruction. The walking actor
    // sees the approaching lane only after emerging from behind the van.
    bool sees(const Footprint& from,const Footprint& target,float halfAngleCos)const{
        float dx=target.x-from.x,dz=target.z-from.z;
        if(dx*from.fx+dz*from.fz<halfAngleCos*std::hypot(dx,dz))return false;
        Footprint ray{from.x,from.z,1,0,0,0,dx,dz};
        float entry;
        return kind!=Van||!ray.overlap(van,1,entry);
    }
    float speed()const{return std::hypot(actor.vx,actor.vz);}
    void step(const Footprint& ego,float dt){
        if(!kind||!(dt>0&&dt<=.101f))return;
        if(!started)started=kind==Van?ego.x>=348:ego.x<=(kind==Works?649:733);
        if(!started)return;
        elapsed+=dt;
        float t=0;
        bool threat=actor.overlap(ego,1.5f,t);
        if(threat&&firstThreat<0)firstThreat=elapsed;
        if(threat&&t<.8f)exposed=true;
        if(actor.overlap(ego,dt,t))contact=true;
        float v=speed();
        if(sees(ego,actor,0)){
            if(firstVisible<0)firstVisible=elapsed;
            float approach=std::max(0.f,ego.vx*ego.fx+ego.vz*ego.fz);
            float gap=(actor.x-ego.x)*ego.fx+(actor.z-ego.z)*ego.fz-ego.length-actor.extent(ego.fx,ego.fz);
            if(gap>0&&firstVisible==elapsed)firstMargin=gap-approach*.75f-approach*approach/10;
        }
        seenFor=threat&&sees(actor,ego,-.15f)?seenFor+dt:0;
        float decel=kind==Van?2.f:5.f;
        float goal=std::min(pace,std::sqrt(2*decel*std::max(0.f,limit-travel)));
        if(seenFor>=delay&&v>.1f){goal=0;reacted=true;}
        float next=std::max(v-decel*dt,std::min(v+acceleration*dt,goal));
        float distance=.5f*(v+next)*dt;
        travel+=distance;
        actor.x+=actor.fx*distance;actor.z+=actor.fz*distance;
        actor.vx=actor.fx*next;actor.vz=actor.fz*next;
        cleared=kind==Van?actor.z<62.6f:kind==Works?actor.x>652:actor.z>964;
    }
};
inline EncounterDrive& encounterDrive(){static EncounterDrive state;return state;}
}
