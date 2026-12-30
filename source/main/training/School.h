#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace School {
inline float clamp(float x,float lo=0,float hi=1){return std::max(lo,std::min(hi,x));}
struct Raw {
    int x=32768, pedal[3]={255,255,255}, buttons=0, hat=15, gates=0;
};
inline bool decode(unsigned id,const uint8_t* bytes,int n,Raw& out){
    if (!bytes || id!=1 || (n!=9 && n!=10)) return false;
    if(n==10 && *bytes++!=1) return false;
    out.x=bytes[3]+256*bytes[4];
    out.buttons=((bytes[0]>>4)|(bytes[1]<<4))&1023;
    out.gates=((bytes[2]&63)|((bytes[1]&128)>>1));
    out.hat=bytes[0]&15;
    for(int i=0;i<3;i++) out.pedal[i]=bytes[5+i];
    return true;
}
struct Controls {
    float steer=0,gas=0,brake=0,clutch=0;
    int buttons=0,hat=15;
    bool neutral() const {
        return !buttons && hat==15 && std::abs(steer)<.08 && gas<.03 && brake<.03 && clutch<.03;
    }
};
struct Calibration {
    bool limited=false;
    int left=0,center=32768,right=65535,noise=160;
    int rest[3]={255,255,255},end[3]={0,0,0};
    bool valid() const {
        int span=limited?2400:13000;
        if(left<0||right>65535||center<24000||center>42000||center-left<span||right-center<span||noise<0||noise>(limited?400:1200)) return false;
        for(int i=0;i<3;i++) if(rest[i]<0||rest[i]>255||end[i]<0||end[i]>255||std::abs(end[i]-rest[i])<75) return false;
        return true;
    }
    Controls apply(Raw r) const {
        Controls c;
        if(!valid()) return c;
        int d=r.x-center;
        c.steer=(d<0?-1.f:1.f)*clamp(float(std::abs(d)-noise)/((d<0?center-left:right-center)-noise));
        auto p=[&](int i){return clamp(float(r.pedal[i]-rest[i])/(end[i]-rest[i]));};
        c.gas=p(0);c.brake=p(1);c.clutch=p(2);c.buttons=r.buttons;c.hat=r.hat;
        return c;
    }
};
enum Button {Start=1,Park=2,Neutral=4,Reverse=8,Up=16,Down=32,Menu=64,View=128,Right=256,Left=512};
struct Edge { int press; Controls at; double time; int gates=-1; };
struct Stream {
    Controls last;
    Raw raw;
    bool seen=false,armed=false,overflow=false,blocked=false;
    unsigned generation=0,seq=0;
    double reportTime=0;
    float rate=0;
    int killMask=Up|Down;
    bool kill=false;
    Edge edges[32];
    int count=0,lastGates=0;
    void flush(){count=0;armed=false;blocked=false;}
    void disconnect(){flush();seen=false;last={};raw={};lastGates=0;seq=0;++generation;}
    bool arm(){if(!seen||!last.neutral())return false;overflow=false;armed=true;return true;}
    void submit(Controls c,double time){
        double dt=time-reportTime;
        rate=seen&&dt>.0001&&dt<.05?clamp((c.steer-last.steer)/dt,-4,4):0;
        reportTime=time;
        if(killMask&&(c.buttons&killMask)==killMask){
            kill=true;
            for(int i=0;i<count;i++)edges[i].press&=~killMask;
        }
        int press=c.buttons&~last.buttons;
        if(killMask&&(c.buttons&killMask)==killMask)press&=~killMask;
        int gates=raw.gates!=lastGates?raw.gates:-1;
        lastGates=raw.gates;
        last=c;seen=true;++seq;
        if(!armed)return;
        if(!(c.buttons&(Up|Down)))blocked=false;
        if((c.buttons&(Up|Down))==(Up|Down)){
            blocked=true;
            for(int i=0;i<count;i++)edges[i].press&=~(Up|Down);
        }
        if(blocked)press&=~(Up|Down);
        if(!press&&gates<0)return;
        if(count==32){overflow=true;flush();return;}
        edges[count++]={press,c,time,gates};
    }
};
struct Selector {
    double held=0;
    bool latched=false;
    const char* warning="";
    int target(int gear,int press,float clutch,float speed,int top,float rpm,float limit){
        warning="";
        int next=gear;
        if(press&Neutral)next=0;
        else if(press&Reverse) {
            if(gear!=0||std::abs(speed)>=.5)return gear;
            next=-1;
        }else if((press&(Up|Down))==Up)next=std::min(top,gear+1);
        else if((press&(Up|Down))==Down && gear>0)next=gear-1;
        if(next==gear)return gear;
        if(clutch<.75f)warning="Depress clutch fully";
        else if(next>0 && speed<-.5f)warning="Gear locked";
        else if(next>0 && rpm>limit)warning="Engine speed too high";
        else return next;
        return gear;
    }
    bool reverse(Controls c,int gear,float speed,double dt){
        if(!(c.buttons&Reverse))latched=false;
        if(latched||!(c.buttons&Reverse)||gear||c.clutch<.75f||c.brake<.2f||std::abs(speed)>=.5f||dt>.1){
            held=0;return false;
        }
        held+=dt;
        return latched=held>=.5;
    }
};
}
