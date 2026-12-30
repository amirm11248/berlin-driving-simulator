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
    int uphill=0;
    float rollback=0,maxDecel=0,lastSpeed=0;
    int entry=-1,target=-1;
    float lastX=0,lastZ=0,lastFx=0,lastFz=0;
    bool sweptOutside=false;
    static int garageCell(float x,float z){
        int k=int(std::floor((x-1004)/2.5f));
        float depth=std::abs(z-640)-9;
        if(depth<0||depth>5.2f||k<0||k>=16||k%3==0)return -1;
        return 312+(z>640?16:0)+k;
    }
    bool entered=false;
    // The projected centre selects the painted cell. Freeze the direction
    // when the centre crosses into that cell, even through later corrections.
    static int cell(float x,float z){
        if(int id=garageCell(x,z);id>=0)return id;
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
        *this=Practice();kind=id;running=id!=0;x=px;z=pz;fx=dx;fz=dz;hits=contacts();delay=wait;lastX=x;lastZ=z;lastFx=fx;lastFz=fz;
    }
    static bool inBay(float x,float z,float dx,float dz){
        int garage=garageCell(x,z);
        if(garage>=0){
            for(float a:{-2.27f,2.27f})for(float b:{-.89f,.89f}){
                if(garageCell(x+dx*a-dz*b,z+dz*a+dx*b)!=garage)return false;
            }
            return true;
        }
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
    void sweep(float px,float pz,float dx,float dz,float speed){
        float turn=std::atan2(dz*lastFx-dx*lastFz,dx*lastFx+dz*lastFz);
        float start=std::atan2(lastFz,lastFx);
        int n=std::min(64,1+int(10*(std::hypot(px-lastX,pz-lastZ)+2.5f*std::abs(turn))));
        for(int i=1;i<=n;i++){
            float u=float(i)/n,a=start+turn*u;
            float ax=std::cos(a),az=std::sin(a);
            float cx=lastX+(px-lastX)*u,cz=lastZ+(pz-lastZ)*u;
            int id=cell(cx,cz);
            if(id<0)entered=false;
            else if(!entered&&std::abs(speed)>.25f){
                entry=id;entered=true;forwardEntry=speed>0;
            }
            if(target<0)continue;
            for(float length:{-2.27f,2.27f})for(float width:{-.89f,.89f}){
                float x=cx+ax*length-az*width,z=cz+az*length+ax*width;
                int other=cell(x,z);
                if(other>=0&&other!=target)sweptOutside=true;
            }
        }
        lastX=px;lastZ=pz;lastFx=dx;lastFz=dz;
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
        rollback=std::max(rollback,-float(uphill?uphill:1)*((px-x)*fx+(pz-z)*fz));
        if(dt>0&&brake>.08f)maxDecel=std::max(maxDecel,(lastSpeed-kmh)/(3.6f*dt));
        lastSpeed=kmh;
        if(kind==Bay||kind==BackBay){
            sweep(px,pz,dx,dz,speed);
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
            float along=alongX?px:pz;
            float station=along-64-128*std::floor((along-64)/128)-22;
            float spacing=road==0||road==7?5.15f:6.4f;
            float offset=std::fmod(station,spacing);
            float extent=2.27f*std::abs(alongX?dx:dz)+.89f*std::abs(alongX?dz:dx);
            bool marked=station>=0&&station<14*spacing&&offset>=extent&&offset+extent<=spacing;
            int block=int(std::floor((along-64)/128));
            int k=int(station/spacing);
            bool free=(road+block+k)%3==1||k==13||((road==2||road==6)&&k==0)||(alongX&&road==1&&k>=5&&k<=8);
            float side=(cross-64-road*128)*(alongX?dx:-dz);
            pass=marked&&free&&side>0&&reversed&&error<=6&&std::abs(std::remainder((alongX?px:pz)-64,128))>15&&kerb>=0&&kerb<=.52f;
            snprintf(note,sizeof note,"Reverse %s   angle %.1f deg   kerb %.2f m",reversed?"yes":"no",error,kerb);
        }else if(kind==Hill){
            pass=uphill&&rollback<=.3f&&uphill*((px-x)*fx+(pz-z)*fz)>3;
            snprintf(note,sizeof note,"Rückrollen %.2f m",rollback);
        }else if(kind==Bay||kind==BackBay){
            pass=!sweptOutside&&(target<0||target==entry)&&entered&&entry==cell(px,pz)&&inBay(px,pz,dx,dz)&&forwardEntry==(kind==Bay);
            snprintf(note,sizeof note,"%s",pass?"All corners inside the bay":sweptOutside?"Swept across another space":target>=0&&entry!=target?"Wrong bay":forwardEntry!=(kind==Bay)?"Wrong entry direction":"Outside the bay lines");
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
