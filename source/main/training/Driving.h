#pragma once
#include "School.h"
namespace School {
struct Automatic {
    float hold=0,pedal=1;
    int select(int gear,int top,float rpm,float speed,float gas,float brake,float dt){
        hold=std::max(0.f,hold-dt);
        if(gear<=0)return gear;
        if(speed<7&&gear>1)return 1;
        if(hold>0)return gear;
        int target=gear;
        if(brake<.08f&&gas>.02f&&gear<top&&rpm>2400+2400*gas)++target;
        else if(gear>1&&(rpm<1200+600*gas||speed<8))--target;
        if(target!=gear)hold=.65f;
        return target;
    }
    float clutch(int gear,float speed,float gas,float brake,float dt,float rpm=800){
        float target=!gear?1:clamp(1-std::abs(speed)/8-.52f*gas-(brake<.08f?.36f:0));
        if(brake>.6f||(brake>.08f&&std::abs(speed)<10)||rpm<650)target=1;
        if(brake>.6f||rpm<650)pedal=1;
        pedal+=clamp(target-pedal,-dt*1.35f,dt*6);
        return pedal;
    }
};
struct Cancel {
    int armed=0;
    bool update(int signal,float steer){
        if(signal!=armed)armed=0;
        if(signal*steer>.18f)armed=signal;
        if(armed&&armed*steer<.045f){armed=0;return true;}
        return false;
    }
};
inline int gate(int bits){
    if(!bits)return 0;
    for(int i=0;i<7;i++)if(bits==(1<<i))return i==6?-1:i+1;
    return -2;
}
}

namespace School {
// Optional training aid. Hold only pressure the driver actually applied.
// The normal brake and tyre solver still decides whether the car moves.
struct HillAssist {
    float remaining=0,pressure=0;
    float apply(float dt,float brake,float speed,float grade,int gear,float clutch,float torque,bool park,bool running,float demand=25){
        if(!running||park||!gear||grade*(gear<0?-1:1)<.025f||std::abs(speed)>1||
           !(dt>0&&dt<=.1f)||!std::isfinite(brake+grade+speed+torque+clutch)){
            *this={};return brake;
        }
        if(brake>.3f&&std::abs(speed)<.25f&&clutch>.75f){
            pressure=brake;remaining=1.5f;
        }else{
            remaining=std::max(0.f,remaining-dt);
            if(torque>demand&&clutch<.7f)remaining=std::min(remaining,.2f);
        }
        return std::max(brake,pressure*clamp(remaining/.2f));
    }
};
}
