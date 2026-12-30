#pragma once
#include "Clutch.h"
#include <array>
namespace School {
struct Thermal {
    float c=20;
    void step(float dt,float watts,float capacity,float loss){
        if(!(dt>0&&dt<=.1f&&capacity>0&&loss>=0&&watts>=0&&std::isfinite(watts+capacity+loss)))return;
        c=std::clamp(20+((c-20)+dt*watts/capacity)/(1+dt*loss/capacity),20.f,1000.f);
    }
    float fade(float onset,float range)const{return 1-.45f*std::clamp((c-onset)/range,0.f,1.f);}
};
struct Transmission {
    enum Phase {Idle,Unload,Sync,Engage} phase=Idle;
    enum Failure {None,Busy,Direction,Drag,Interrupted,Timeout,Invalid} failure=None;
    int target=0,prior=0;
    unsigned rejected=0,engaged=0;
    float elapsed=0,shaft=0,reaction=0,syncNm=0,ratio=0;
    double joules=0;
    void cancel(){phase=Idle;reaction=syncNm=0;}
    void reject(Failure reason){failure=reason;++rejected;if(reason!=Busy)cancel();}
    void request(int gear,int next,float total,float wheelRPM,float speed,float gas,float capacity,float torque,bool gateBrake=true){
        if(phase!=Idle)return reject(Busy);
        if(next==gear)return;
        target=next;prior=gear;elapsed=0;failure=None;ratio=total;
        if(!std::isfinite(total+wheelRPM+speed+gas+capacity+torque)||next< -1||
           (next&&(std::abs(total)<.1f||std::abs(total)>40||total*next<=0)))return reject(Invalid);
        if((next<0&&(std::abs(speed)>=.5f||std::abs(wheelRPM)>6||gas>.05f||!gateBrake))||
           (next>0&&(speed<-.5f||wheelRPM< -6)))return reject(Direction);
        if(std::abs(torque)>12||(next&&capacity>18&&(!gear||std::abs(shaft-wheelRPM*ratio*.104719755f)>5)))return reject(Drag);
        phase=Unload;
    }
    int step(float dt,int gear,float wheel,float capacity,float inertia,float engine){
        constexpr float rad=.104719755f;
        reaction=syncNm=0;
        if(!(dt>0&&dt<=.01f&&inertia>0&&std::isfinite(wheel+capacity+engine+inertia))){
            if(phase!=Idle)reject(Invalid);
            return gear;
        }
        if(gear)shaft=wheel*rad;
        else if(phase==Idle)shaft+=(engine*rad-shaft)*std::min(1.f,dt*capacity*2);
        if(phase==Idle)return gear;
        elapsed+=dt;
        if(elapsed>.75f){reject(Timeout);return gear;}
        // wheel is current input RPM in gear, hub RPM in neutral.
        if(phase==Unload){
            if(elapsed<.025f)return gear;
            if(!target){cancel();++engaged;return 0;}
            phase=Sync;return 0;
        }
        float error=wheel*ratio*rad-shaft;
        if(wheel*ratio< -90){reject(Direction);return 0;}
        if(capacity>18&&std::abs(engine*rad-shaft)>5){reject(Interrupted);return 0;}
        if(std::abs(error)>1){
            phase=Sync;
            float inverse=1/.009f+ratio*ratio/inertia;
            float limit=std::max(0.f,18-capacity);
            syncNm=std::clamp(error/(inverse*dt),-limit,limit);
            reaction=-ratio*syncNm;
            shaft+=syncNm*dt/.009f;
            joules+=syncNm*dt*(error-.5f*syncNm*dt*inverse);
        }else if(phase==Sync)phase=Engage;
        else if(elapsed>=.065f){cancel();++engaged;return target;}
        return 0;
    }
};
struct Powertrain {
    float grip=1,accessoryA=0;
    bool active=false,cut=false,locked=false;
    Transmission box;
    Thermal plate,coolant,starter;
    std::array<Thermal,4> rotor{};
    float wear=0,charge=1,cranking=0,low=0,stress=0,pressure=0,heatW=0;
    float factor()const{return plate.fade(220,240)*(1-.18f*wear);}
    bool available()const{return charge>.1f&&starter.c<145&&cranking<8;}
    void tick(float dt,float rpm,float limit,bool running,bool start,bool ignition,float load,float brake){
        if(!(dt>0&&dt<=.01f&&limit>0&&std::isfinite(rpm+limit+load+brake)))return;
        cut=rpm>=(cut?limit-180:limit);
        low=running&&rpm<430?low+dt:0;
        stress=std::clamp(stress+dt*std::max(0.f,rpm/limit-1.06f)*.1f,0.f,1.f);
        bool draw=start&&available()&&!running&&ignition;
        cranking=start&&!running?cranking+dt:0;
        charge=std::clamp(charge+dt*(running?20.f-accessoryA:draw?-160.f:ignition?-5.f-accessoryA:-accessoryA)/180000,0.f,1.f);
        starter.step(dt,draw?950:0,570,3);
        coolant.step(dt,running?4500+load*26000:0,82000,45+std::max(0.f,coolant.c-88)*45);
        plate.step(dt,heatW,5200,14);
        wear=std::min(1.f,wear+heatW*dt*(1+std::max(0.f,plate.c-200)*.01f)/2e9f);
        heatW=0;
        pressure+=(brake*(.85f+.15f*brake)-pressure)*dt/(dt+.012f);
    }
};
}
