#include "Vehicle.h"
#include "Clutch.h"
#include <cassert>
#include <cstdio>
int main(){
    using namespace School;
    for(float step:{.00025f,.0005f,.001f}){
        IdleControl idle;
        float start=idle.update(500,800,0,step,true);
        assert(start>0&&start<.01f);
        for(int i=0;i<5000;i++)assert(idle.update(500,800,0,step,true)<=.25001f);
        assert(idle.trim<=.12f);
        for(int i=0;i<5000;i++)idle.update(1800,800,.5,step,true);
        assert(idle.output<.001f&&idle.update(0,800,0,step,false)==0);
    }
    assert(!transmitted(1,NAN,300,4,.02,6,.001));
    assert(std::abs(heatJ(-100,60,1)-628.31853)<.001);
    assert(!canHold(1300,.15,brakeCapacity(12000,.02,2000,.31),0,.0005));
    assert(canHold(1300,.15,brakeCapacity(12000,.9,2000,.31),0,.0005));
    assert(!canHold(1300,.03,0,0,.0005));
    assert(!canHold(1300,0,5000,.009,.0005));
    constexpr float dt=.0005f,rad=.104719755f,J=.025f/rad,W=2*24*.31f*.31f;
    for(float ratio:{-13.455f,0.f,14.04f,7.995f,2.652f}){
        for(float shaft:{-1200.f,0.f,799.f,800.f,801.f,4000.f}){
            float previous=0;
            for(int j=0;j<=100;j++){
                float torque=School::transmitted(j*.01f,800,shaft,ratio,.025f,W,dt);
                if(!ratio||j<=12||shaft==800)assert(torque==0);
                assert(std::abs(torque)<=260.001f&&std::abs(torque)>=previous);
                previous=std::abs(torque);
                if(!ratio)continue;
                double e=800*rad,w=shaft*rad/ratio;
                double e2=e-torque*dt/J,w2=w+torque*ratio*dt/W;
                assert((e2-w2*ratio)*(e-w*ratio)>=-1e-8);
                assert(J*e2*e2+W*w2*w2<=J*e*e+W*w*w+1e-6);
                assert(std::abs(J*(e2-e)+W*(w2-w)/ratio)<1e-6);
            }
        }
    }
    puts("PASS isolated clutch impulse and energy bounds including reverse and neutral");
}
