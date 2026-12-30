#pragma once
#include "Lesson.h"
#include <atomic>
#include <cmath>
#include <cstdio>
#include <algorithm>
namespace School {
inline std::atomic<unsigned>& contacts(){static std::atomic<unsigned> count{0};return count;}
struct Practice {
    enum {Free,Corner,Parallel,Bay,Turn,Stop,BackBay,Hill};
    int kind=0;
    bool running=false,looked=false,signalled=false,reversed=false,started=false,forwardEntry=false;
    float x=0,z=0,fx=0,fz=0,peak=0,pedal=0,timer=0,reaction=-1,delay=0,rest=0,travel=0;
    unsigned hits=0;
    Observation view;
    double clock=0,signalTime=-100;
    float rollback=0,maxDecel=0,lastSpeed=0;
    int entry=-1;
    bool entered=false;
    // The projected centre selects the painted cell. Freeze the direction
    // when the centre crosses into that cell, even through later corrections.
    static int cell(float x,float z){
        for(int lot=0;lot<3;++lot)for(int row=0;row<4;++row){
            float left=(lot==0?704:lot==1?448:192)+30;
            float v=z-((lot==0?64:lot==1?448:576)+30+row*18);
            int k=int(std::floor((x-left-(row==3?v*2.15f/5.3f:0))/2.65f));
            if(v>=0&&v<=5.3f&&k>=0&&k<26&&(row==3||(k+row)%3))return 104*lot+26*row+k;
        }
        return -1;
    }
    char result[180]={};
    void begin(int id,float px,float pz,float dx,float dz,float wait){
        *this=Practice();kind=id;running=id!=0;x=px;z=pz;fx=dx;fz=dz;hits=contacts();delay=wait;
    }
    static bool inBay(float x,float z,float dx,float dz){
        // Test the whole body against parallel or slanted paint boundaries.
        for(int lot=0;lot<3;lot++)for(int row=0;row<4;row++){
            float left=(lot==0?704:lot==1?448:192)+30;
            float top=(lot==0?64:lot==1?448:576)+30+row*18;
            float depth=5.3f,slope=row==3?2.15f/depth:0;
            int k=int(std::floor((x-left-(z-top)*slope)/2.65f));
            if(k<0||k>=26||(row!=3&&(k+row)%3==0))continue;
            bool inside=true;
            for(float a:{-2.27f,2.27f})for(float b:{-.89f,.89f}){
                float v=z+dz*a+dx*b-top,u=x+dx*a-dz*b-left-v*slope-k*2.65f;
                if(v<0||v>depth||u<.09f||u>2.65f)inside=false;
            }
            if(inside)return true;
        }
        return false;
    }
    void update(float dt,float px,float pz,float dx,float dz,float speed,float brake,float signedYaw,int signal,int hazard=-1){
        if(!running)return;
        float kmh=std::abs(speed),dot=dx*fx+dz*fz,right=(pz-z)*fx-(px-x)*fz;
        clock+=dt;
        view.look(clock,signedYaw,hazard,true);
        int expected=kind==Corner?1:-1;
        if(signal==expected)signalTime=clock;
        else if(signal)signalTime=-100;
        if(!started||kmh>.5f){
            looked=view.check(clock,expected,hazard)==Evidence::Observed;
            signalled=clock-signalTime<3;
        }
        if(!started&&kmh<.5f)return;
        started=true;reversed|=speed<-.5f;
        rollback=std::max(rollback,-((px-x)*fx+(pz-z)*fz));
        if(dt>0&&brake>.08f)maxDecel=std::max(maxDecel,(lastSpeed-kmh)/(3.6f*dt));
        lastSpeed=kmh;
        if(kind==Bay||kind==BackBay){
            int id=cell(px,pz);
            if(id<0)entered=false;
            else if(!entered&&kmh>.25f){forwardEntry=speed>0;entry=id;entered=true;}
        }
        peak=std::max(peak,kmh);travel+=kmh*dt/3.6f;
        bool clean=hits==contacts();
        if(kind==Stop){
            if(peak<30)return;
            timer+=dt;
            if(timer>=delay&&reaction<0&&brake>.08f)reaction=timer-delay;
            if(timer>=delay)pedal=std::max(pedal,brake);
            if(timer<delay&&brake>.08f){running=false;snprintf(result,sizeof result,"Early braking. Restart the exercise in M.");return;}
        }
        rest=kmh<.25f?rest+dt:0;
        if(rest<1.4f||travel<1)return;
        if((kind==Bay||kind==BackBay)&&!entered&&travel<30)return;
        if(kind==Turn&&dot>-.8f&&travel<24)return;
        if(kind==Corner&&std::abs(dot)>.55f&&travel<16)return;
        if(kind==Parallel&&!reversed&&travel<18)return;
        running=false;
        bool alongX=std::abs(dx)>std::abs(dz);
        float cross=alongX?pz:px;
        int road=int(std::round((cross-64)/128));
        float distance=std::abs(cross-64-road*128);
        float lane=road==4?4.1f:(road==0||road==7||road==9)?3.f:alongX&&(road==1||road==8)?3.5f:3.25f;
        float kerb=lane+2.42f-distance-.89f;
        float error=std::asin(std::min(1.f,std::abs(alongX?dz:dx)))*57.296f;
        bool pass=false;
        char note[120]={};
        if(kind==Corner){
            pass=reversed&&right>2&&dz*fx-dx*fz<-.85f&&std::abs(dot)<.26f&&peak<=9&&kerb>=0&&kerb<=1;
            snprintf(note,sizeof note,"Look %s   kerb %.2f m   peak %.1f km/h",looked?"view":"unknown",kerb,peak);
        }else if(kind==Parallel){
            pass=reversed&&error<=6&&std::abs(std::remainder((alongX?px:pz)-64,128))>15&&kerb>=0&&kerb<=.52f;
            snprintf(note,sizeof note,"Reverse %s   angle %.1f deg   kerb %.2f m",reversed?"yes":"no",error,kerb);
        }else if(kind==Hill){
            pass=rollback<=.3f&&travel>3;
            snprintf(note,sizeof note,"Rückrollen %.2f m",rollback);
        }else if(kind==Bay||kind==BackBay){
            pass=entered&&entry==cell(px,pz)&&inBay(px,pz,dx,dz)&&forwardEntry==(kind==Bay);
            snprintf(note,sizeof note,"%s",pass?"All corners inside the bay":forwardEntry!=(kind==Bay)?"Wrong entry direction":"Outside the bay lines");
        }else if(kind==Turn){
            bool suitable=std::abs(std::remainder(x-64,128))>15||std::abs(std::remainder(z-64,128))>15;
            // A divided lane or tram corridor is not a suitable starting point.
            if(std::abs(x-576)<6||std::abs(z-576)<6||std::abs(z-1088)<6||
               (std::abs(z-960)<6&&x>448&&x<576))suitable=false;
            pass=dot<-.94f&&signalled&&suitable;
            snprintf(note,sizeof note,"Space %s   signal %s   look %s",suitable?"clear":"restricted",signalled?"yes":"missed",looked?"view":"unknown");
        }else{
            pass=reaction>=0&&reaction<1&&pedal>=.9f&&maxDecel>3&&dot>.9f;
            snprintf(note,sizeof note,"Reaction %.2f s   peak brake %.0f%%",reaction,100*pedal);
        }
        snprintf(result,sizeof result,"%s   %s%s",pass&&clean?"Pass":"Retry",note,clean?"":"   Contact");
    }
};
}
