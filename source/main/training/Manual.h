#pragma once
#include "School.h"
namespace School {
struct Manual {
    int lastGate=-2;
    float rasp=0,rough=0,lag=0,lug=0,flare=0,slipping=0,release=0,peakSlip=0;
    float previousPedal=0,baseRPM=0;
    bool changed(int gate){
        if(gate==-2||gate==lastGate)return false;
        lastGate=gate;
        return true;
    }
    const char* blocked(int next,Controls c,float speed,float rpm,float target,float limit,bool stick){
        if(next<0&&(std::abs(speed)>=.5f||c.gas>.05f||(stick&&c.brake<.2f)))
            return "Reverse locked. Stop, brake and lift off the gas.";
        if(next>0&&speed<-.5f)return "Still rolling backwards. Stop before selecting forward.";
        if(next>0&&target>limit)return "Downshift blocked. Slow down or choose a higher gear.";
        if(c.clutch>=.75f)return nullptr;
        // A loaded lever resists coming out. Synchro noise grows with speed difference.
        if(next)rasp=clamp(std::abs(rpm-target)/1800)*clamp((.88f-c.clutch)*2);
        return c.clutch<.1f?"Shift missed. Clutch first, then reselect.":"Clutch still dragging. Press fully and reselect.";
    }
    const char* update(float dt,Controls c,int gear,float speed,float rpm,float idle,float slip,float torque){
        bool coupled=gear&&c.clutch<.25f;
        lag=coupled&&c.brake>.08f&&rpm<idle*.94f?lag+dt:0;
        lug=coupled&&gear>=2&&c.gas>.48f&&rpm<idle*1.45f&&torque>30?lug+dt:0;
        rough=clamp(std::max(lag*8,lug*2))*clamp((idle*1.5f-rpm)/idle);
        if(c.clutch<.65f||!baseRPM)baseRPM=rpm;
        flare=c.clutch>=.65f&&c.gas>.25f&&rpm>baseRPM+550&&std::abs(speed)>5?flare+dt:0;
        bool riding=gear&&c.clutch>.09f&&std::abs(slip)>120&&std::abs(torque)>8;
        slipping=riding?slipping+dt:0;
        // Remember mismatch just before the torque impulse, even if it locks within one frame.
        if(c.clutch>.65f){release=.23f;peakSlip=0;}
        else release=std::max(0.f,release-dt);
        if(gear&&release>0)peakSlip=std::max(peakSlip,std::abs(slip));
        bool dumped=previousPedal>.25f&&c.clutch<=.25f&&release>0&&peakSlip>900&&gear;
        previousPedal=c.clutch;
        if(lag>.065f)return "Engine struggling under braking. Press the clutch.";
        if(dumped)return "Abrupt clutch release. Match revs and ease through the bite.";
        if(slipping>3)return std::abs(speed)<1?"Clutch heating up. Hold with the brake.":"Clutch slipping. Ease off the clutch pedal.";
        if(lug>.55f)return "Engine labouring. Select a lower gear.";
        if(flare>.32f)return "Revs flaring. Lift off the gas as you clutch in.";
        return nullptr;
    }
};
}
