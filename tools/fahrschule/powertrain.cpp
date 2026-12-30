#include "Powertrain.h"
#include <cassert>
#include <cstdio>
using namespace School;
int main(){
    for(float dt:{.00025f,.0005f,.001f})for(int hz:{30,60,120}){
        Transmission b;
        int gear=1;
        float hub=210;
        int frame=-1;
        for(int i=0;i<int(1/dt);i++){
            int next=int(i*dt*hz);
            if(next!=frame){
                frame=next;
                if(frame==hz/3)b.request(gear,2,8,hub,25,0,0,0);
            }
            gear=b.step(dt,gear,gear?hub*(gear==1?13:8):hub,0,7,1900);
            hub+=b.reaction*dt/7*9.5493f;
            assert(b.joules>=0&&std::isfinite(hub));
        }
        assert(gear==2&&b.engaged==1&&b.joules>0&&hub>210&&hub<220);
        b.request(gear,1,13,hub,25,0,0,0);
        for(int i=0;i<int(.04/dt);i++)gear=b.step(dt,gear,gear?hub*8:hub,0,7,1200);
        assert(!gear);
        assert(!b.step(dt,0,hub,205,7,1200)&&b.failure==Transmission::Interrupted);
        b.request(0,-1,-12,0,0,0,0,0,false);assert(b.failure==Transmission::Direction);
        b.request(0,-1,-12,0,0,0,0,0);assert(b.phase==Transmission::Unload);
        b.request(0,1,13,0,0,0,0,0);assert(b.failure==Transmission::Busy&&b.target==-1);
        b.cancel();b.request(0,1,13,0,0,0,205,0);assert(b.failure==Transmission::Drag);
        b.request(0,1,13,0,0,0,0,0);b.step(NAN,0,0,0,7,0);assert(b.failure==Transmission::Invalid);
    }
    Powertrain p;
    for(int i=0;i<18000;i++){
        p.heatW=150000;p.tick(.0005f,7200,6800,false,true,true,0,1);
    }
    assert(!p.available()&&p.cut&&p.charge<1&&p.factor()<1&&p.pressure>.99f);
    float hot=p.plate.c;
    p.tick(.001f,6700,6800,true,false,true,0,0);
    assert(p.cut&&p.plate.c<hot&&p.available());
    p.tick(.001f,6500,6800,true,false,true,0,0);assert(!p.cut);
    puts("PASS coupled shaft reaction, cadence, interruption, heat, battery and limiter");
}
