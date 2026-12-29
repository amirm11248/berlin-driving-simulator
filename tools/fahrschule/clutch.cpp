#include "Clutch.h"
#include <cassert>
#include <cstdio>
int main(){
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
