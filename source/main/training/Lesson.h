#pragma once
#include "School.h"
#include "Conflict.h"
#include "MirrorGeometry.h"
#include <cstdio>
#include <vector>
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
    static constexpr int schema=2;
    double time=0;
    float x=0,z=0,fx=0,fz=0,speed=0,yaw=0;
    Controls pedals;
    int gear=0,signal=0,lane=-1,light=-1,hazard=-1;
    float gap=0,ttc=2;
    bool braking=false;
    unsigned hits=0;
    struct Agent {float x,z,fx,fz,length,width;int id=-1;};
    Agent agents[64];
    int count=0;
    enum Sight {Unknown,Outside,Blocked,InView} sight=Unknown;
    // Planar visibility of a target centre. This cannot establish gaze,
    // scenery occlusion, or whether the driver used a mirror.
    Sight cameraSight(float eyeX,float eyeZ,float horizontal)const{
        if(hazard<0||!(horizontal>0&&horizontal<180))return Unknown;
        for(int i=0;i<count;i++)if(agents[i].id==hazard){
            float dx=agents[i].x-eyeX,dz=agents[i].z-eyeZ;
            float a=yaw*Optics::rad;
            float front=(fx*dx+fz*dz)*std::cos(a)+(fz*dx-fx*dz)*std::sin(a);
            if(front<std::hypot(dx,dz)*std::cos(.5f*horizontal*Optics::rad))return Outside;
            Footprint ray{eyeX,eyeZ,1,0,0,0,dx,dz};
            for(int j=0;j<count;j++){
                const auto& b=agents[j];
                if(i==j||b.width<.7f)continue;
                Footprint box{b.x,b.z,b.fx,b.fz,b.length,b.width,0,0};
                float entry;
                if(ray.overlap(box,1,entry))return Blocked;
            }
            return InView;
        }
        return Unknown;
    }
};
struct Review {
    struct Finding {double time=0;int priority=0;const char* text="";std::vector<Snapshot> clip;};
    Finding top[3];
    static constexpr int capacity=420;
    Snapshot frames[capacity]{};
    unsigned written=0;
    int selected=0;
    void clear(){written=0;selected=0;for(auto& item:top)item={};}
    void record(const Snapshot& s){
        if(written&&s.time-frames[(written-1)%capacity].time<.045)return;
        frames[written++%capacity]=s;
        for(auto& f:top)if(f.priority&&s.time<=f.time+5.1&&f.clip.size()<capacity)f.clip.push_back(s);
    }
    const Snapshot* at(double t)const{
        const auto& clip=top[selected].clip;
        if(!clip.empty()){
            auto it=std::upper_bound(clip.begin(),clip.end(),t,[](double time,const Snapshot& snap){return time<snap.time;});
            return &*(it==clip.begin()?it:it-1);
        }
        if(!written)return nullptr;
        unsigned i=written>capacity?written-capacity:0;
        while(i+1<written&&frames[(i+1)%capacity].time<=t)++i;
        return &frames[i%capacity];
    }
    void note(double time,int rank,const char* text){
        for(auto& f:top)if(!std::strcmp(f.text,text))return;
        if(rank<=top[2].priority)return;
        Finding item{time,rank,text,{}};
        item.clip.reserve(capacity);
        for(unsigned i=written>capacity?written-capacity:0;i<written;i++){
            const auto& s=frames[i%capacity];
            if(s.time>=time-10.1)item.clip.push_back(s);
        }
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

namespace School {
// Short unscored practice drives. An observation can only be used for
// the current preparation phase. Contact and exposure are independent.
struct Drill {
    enum Stage {Ready,Prepare,Commit,Clear,Aborted};
    Stage stage=Ready;
    int selection=0,side=0;
    float x=0,z=0,fx=0,fz=0,distance=0;
    unsigned hits=0;
    double start=0,signalAt=-100;
    Observation view;
    static constexpr int count=10;
    const char* text()const{
        static const char* instructions[]={
            "", "Vom rechten Fahrbahnrand anfahren und sicher anhalten.",
            "An der nächsten geeigneten Kreuzung rechts abbiegen.",
            "An der nächsten geeigneten Kreuzung links abbiegen.",
            "An der nächsten gleichrangigen Kreuzung geradeaus fahren.",
            "Am Stoppschild anhalten. Bis zur Sichtlinie vortasten.",
            "Im Kreisverkehr die zweite Ausfahrt nehmen.",
            "Bei freiem Fahrstreifen nach links wechseln.",
            "Am Hindernis vorbeifahren. Gegenverkehr beachten.",
            "An der nächsten Haltestelle vorbeifahren, sobald es sicher ist."
        };
        return stage==Clear?"Anhalten und Auswertung in M öffnen.":stage==Aborted?"Übung unterbrochen. In M neu beginnen.":instructions[selection];
    }
    void begin(int id,const Snapshot& s){
        *this={};selection=id;
        if(!id)return;
        stage=Prepare;start=s.time;
        x=s.x;z=s.z;fx=s.fx;fz=s.fz;hits=s.hits;
        side=(id==1||id==3||id==7)?-1:id==2?1:0;
    }
    void tick(const Snapshot& s,Review& review){
        if(stage!=Prepare&&stage!=Commit)return;
        if(s.hits!=hits||s.speed< -1||s.time-start>120){
            stage=Aborted;
            if(s.hits!=hits)review.note(s.time,5,"Kontakt. Vor der Weiterfahrt den Fahrweg prüfen.");
            return;
        }
        distance=std::hypot(s.x-x,s.z-z);
        float lateral=(s.z-z)*fx-(s.x-x)*fz;
        float turn=s.fz*fx-s.fx*fz;
        if(stage==Prepare){
            view.look(s.time,s.yaw,s.hazard,s.sight!=Snapshot::Blocked);
            if(side&&s.signal==side)signalAt=s.time;
            else if(s.signal)signalAt=-100;
            bool commit=selection==1?distance>.45f:selection==7?std::abs(lateral)>.65f:
                selection==2||selection==3?std::abs(turn)>.3f:distance>3;
            if(!commit)return;
            stage=Commit;
            Encounter event{Task(selection-1)};
            event.side=side;event.signal=s.time-signalAt<2?side:0;
            if(auto msg=event.review())review.note(s.time,2,msg);
            if(side&&view.check(s.time,side,s.hazard)==Evidence::Contradicted)
                review.note(s.time,2,"Blickrichtung im Bild passt nicht zum Manöver. Erneut zur Fahrseite prüfen.");
            if((selection==2||selection==3)&&turn*side<0)
                review.note(s.time,1,"Die gewählte Richtung weicht von der Aufgabe ab.");
            if(selection==7&&lateral>0)
                review.note(s.time,1,"Beim Spurwechsel die vorgegebene Richtung prüfen.");
        }
        if(s.ttc<1&&s.braking)
            review.note(s.time,4,"Gleichzeitige Bremsung im Konfliktbereich. Lücke in der Wiederholung prüfen.");
        if(selection==2||selection==3){
            if(turn*side>.9f)stage=Clear;
        }else if(selection==7){
            if(lateral< -2.6f&&std::abs(turn)<.1f)stage=Clear;
        }else if(distance>(selection==1?8:40))stage=Clear;
    }
};
}
