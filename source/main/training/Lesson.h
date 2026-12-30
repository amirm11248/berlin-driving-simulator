#pragma once
#include "School.h"
#include <cstdio>
namespace School {
enum class Evidence {Unknown,Observed,Contradicted};
enum class Task {Start,Right,Left,Priority,Signal,Circle,Change,Narrow,Transit,Parking,Reverse,Hill,Brake};
struct Observation {
    double when=-100;
    int side=0,hazard=-1;
    void look(double t,float yaw,int object,bool visible){
        if(!visible){*this={};return;}
        if(std::abs(yaw)>75&&std::abs(yaw)<155)*this={t,yaw<0?1:-1,object};
    }
    Evidence check(double t,int expected,int object)const{
        if(t<when||t-when>3||hazard!=object||!side)return Evidence::Unknown;
        return side==expected?Evidence::Observed:Evidence::Contradicted;
    }
};
struct Encounter {
    Task task;
    int side=0,hazard=-1,signal=0;
    bool yield=false,stopped=false,red=false,blocked=false,contact=false,evasive=false;
    float enter=0,clear=0,otherEnter=0,otherClear=0;
    bool exposed()const{return enter<otherClear&&otherEnter<clear;}
    const char* review()const{
        if(contact)return "Kontakt. Vor dem Rangieren den gesamten Fahrweg prüfen.";
        if(evasive)return "Andere mussten ausweichen. Mehr Abstand lassen.";
        if(blocked)return "Sicht oder Weg versperrt. Langsam bis zur Sichtlinie vortasten.";
        if(task==Task::Signal&&(red||(yield&&!stopped)))return "Vor der Haltlinie vollständig anhalten.";
        if(exposed()&&yield)return "Lücke zu klein. Erst nach dem letzten Verkehrsteilnehmer fahren.";
        if(side&&signal!=side)return "Blinkrichtung und Zeitpunkt vor dem Manöver prüfen.";
        return nullptr;
    }
};
struct Snapshot {
    static constexpr int schema=1;
    double time=0;
    float x=0,z=0,fx=0,fz=0,speed=0,yaw=0;
    Controls pedals;
    int gear=0,signal=0,lane=-1,light=-1,hazard=-1;
    float gap=0,ttc=2;
    bool braking=false;
    unsigned hits=0;
    struct Agent {float x,z,fx,fz,length,width;};
    Agent agents[50];
    int count=0;
};
struct Review {
    struct Finding {double time=0;int priority=0;const char* text="";};
    Finding top[3];
    static constexpr int capacity=420;
    Snapshot frames[capacity]{};
    unsigned written=0;
    double mark=-1;
    void clear(){written=0;mark=-1;for(auto& item:top)item={};}
    void record(const Snapshot& s){
        if(mark>=0&&s.time>mark+5.1)return;
        if(written&&s.time-frames[(written-1)%capacity].time<.045)return;
        frames[written++%capacity]=s;
    }
    const Snapshot* at(double t)const{
        if(!written)return nullptr;
        unsigned i=written>capacity?written-capacity:0;
        while(i+1<written&&frames[(i+1)%capacity].time<=t)++i;
        return &frames[i%capacity];
    }
    void note(double time,int rank,const char* text){
        for(auto& f:top)if(!std::strcmp(f.text,text))return;
        if(rank>top[0].priority&&mark<0)mark=time;
        Finding item{time,rank,text};
        for(auto& f:top)if(item.priority>f.priority)std::swap(f,item);
    }
};
struct Guide {
    int mode=0,index=0;
    bool english=false;
    struct Gate {float x,z;const char *de,*en;};
    const char* next(float x,float z,bool danger){
        static const Gate route[]={
            {704,192,"An der Ampel geradeaus.","Straight through the lights."},
            {576,192,"An der nächsten Kreuzung links abbiegen.","Turn left at the next junction."},
            {576,320,"Rechts abbiegen und der Straße folgen.","Turn right and follow the road."},
            {448,320,"Links zum Kreisverkehr.","Turn left towards the roundabout."},
            {448,448,"Im Kreisverkehr die zweite Ausfahrt nehmen.","Take the second exit."},
            {448,576,"Suchen Sie eine sichere Haltemöglichkeit.","Find a safe place to stop."}
        };
        if(!mode||danger||index>=6)return "";
        auto& gate=route[index];
        if(std::hypot(x-gate.x,z-gate.z)<10){++index;return "";}
        return english?gate.en:gate.de;
    }
};
}
