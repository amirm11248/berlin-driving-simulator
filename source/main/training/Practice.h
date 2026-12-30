#pragma once
#include <atomic>
#include <cmath>
#include <cstdio>
#include <algorithm>
namespace School {
inline std::atomic<unsigned>& contacts(){static std::atomic<unsigned> count{0};return count;}
struct Practice {
    enum {Free,Corner,Parallel,Bay,Turn,Stop};
    int kind=0;
    bool running=false,looked=false,signalled=false,reversed=false,started=false,forwardEntry=false;
    float x=0,z=0,fx=0,fz=0,peak=0,pedal=0,timer=0,reaction=-1,delay=0,rest=0,travel=0;
    unsigned hits=0;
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
    void update(float dt,float px,float pz,float dx,float dz,float speed,float brake,bool check,int signal){
        if(!running)return;
        float kmh=std::abs(speed),dot=dx*fx+dz*fz,right=(pz-z)*fx-(px-x)*fz;
        if(!started&&kmh<.5f){looked|=check;signalled|=signal!=0;return;}
        started=true;looked|=check;signalled|=signal!=0;reversed|=speed<-.5f;
        if(kmh>.5f)forwardEntry=speed>0;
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
            pass=reversed&&right>2&&dz*fx-dx*fz<-.85f&&std::abs(dot)<.26f&&looked&&peak<=9&&kerb>=0&&kerb<=1;
            snprintf(note,sizeof note,"Look %s   kerb %.2f m   peak %.1f km/h",looked?"yes":"missed",kerb,peak);
        }else if(kind==Parallel){
            pass=reversed&&error<=6&&std::abs(std::remainder((alongX?px:pz)-64,128))>15&&kerb>=0&&kerb<=.52f;
            snprintf(note,sizeof note,"Reverse %s   angle %.1f deg   kerb %.2f m",reversed?"yes":"no",error,kerb);
        }else if(kind==Bay){
            pass=inBay(px,pz,dx,dz)&&forwardEntry;
            snprintf(note,sizeof note,"%s",pass?"All corners inside the bay":!forwardEntry?"Enter forward":"Outside the bay lines");
        }else if(kind==Turn){
            bool suitable=std::abs(std::remainder(x-64,128))>15||std::abs(std::remainder(z-64,128))>15;
            // A divided lane or tram corridor is not a suitable starting point.
            if(std::abs(x-576)<6||std::abs(z-576)<6||std::abs(z-1088)<6||
               (std::abs(z-960)<6&&x>448&&x<576))suitable=false;
            pass=dot<-.94f&&looked&&signalled&&suitable;
            snprintf(note,sizeof note,"Space %s   signal %s   look %s",suitable?"clear":"restricted",signalled?"yes":"missed",looked?"yes":"missed");
        }else{
            pass=reaction>=0&&reaction<1&&pedal>=.9f;
            snprintf(note,sizeof note,"Reaction %.2f s   peak brake %.0f%%",reaction,100*pedal);
        }
        snprintf(result,sizeof result,"%s   %s%s",pass&&clean?"Pass":"Retry",note,clean?"":"   Contact");
    }
};
}
