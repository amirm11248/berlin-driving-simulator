#include "Powertrain.h"
#include <cassert>
#include <cstdio>
using namespace School;
namespace {
// Isolated inertial rig. The tyre and ground forces belong to native tests.
// Here the input is a coasting pair of hubs with known rotational inertia.
constexpr double rad=.10471975511966,engineInertia=.05/rad,hubInertia=2*39*.31*.31;
struct Pair {
    double engine,hub,work=0;
    double energy()const{return .5*(engine*engine*engineInertia+hub*hub*hubInertia);}
    void step(double dt,float ratio,float engagement){
        double before=energy();
        auto sample=clutchSample(engagement,engine/rad,hub*ratio/rad,ratio,.05f,hubInertia,dt);
        double torque=sample.torque;
        double slip=engine-hub*ratio;
        assert(std::abs(torque)<=sample.capacity);
        engine-=dt*torque/engineInertia;
        hub+=dt*ratio*torque/hubInertia;
        double after=engine-hub*ratio;
        assert(slip*after>=-1.e-7&&energy()<=before+1.e-6);
        work+=torque*.5*(slip+after)*dt;
    }
};
}
int main(){
    for(double dt:{.00025,.0005,.001}){
        for(float ratio:{-12.198f,0.f,12.934f,7.49f,5.08f}){
            Pair dump{800*rad,0},free=dump;
            double initial=dump.energy();
            for(int i=0;i<.35/dt;i++){
                dump.step(dt,ratio,1);
                free.step(dt,ratio,0);
            }
            assert(free.energy()==initial&&free.work==0&&free.hub==0);
            assert(std::abs(initial-dump.energy()-dump.work)<.00001);
            if(ratio)assert(dump.work>0&&dump.hub*ratio>0&&dump.engine<800*rad);
            else assert(dump.work==0&&dump.hub==0);
        }
        // A rolling downshift can overspeed the engine despite fuel cut.
        // Hub inertia includes translation reflected at the rolling radius.
        Transmission b;
        int gear=2;
        float hub=750,engine=4500;
        constexpr float high=7.49f,low=12.934f,W=120;
        b.step(dt,gear,hub*high,0,W,engine);
        b.request(gear,1,low,hub,88,0,0,0);
        double before=.5*(W*hub*hub+.009*hub*hub*high*high)*rad*rad;
        for(int i=0;i<.6/dt&&gear!=1;i++){
            gear=b.step(dt,gear,gear?hub*high:hub,0,W,engine);
            assert(!gear||!b.reaction);
            hub+=b.reaction*dt/(rad*W);
        }
        assert(gear==1&&b.engaged==1&&b.joules>0&&hub<750);
        double after=.5*W*hub*hub*rad*rad+.5*.009*b.shaft*b.shaft;
        assert(std::abs(before-after-b.joules)<before*.001);
        Powertrain m;
        for(int i=0;i<2/dt;i++){
            float torque=transmitted(1,engine,hub*low,low,.05f,W,dt);
            engine-=dt*torque/.05f;
            hub+=dt*torque*low/(W*rad);
            m.tick(dt,engine,6800,true,false,true,0,0);
        }
        assert(m.cut&&engine>6800&&m.stress>0);
        printf("dt %.2f ms  mechanical %.1f rpm  sync %.2f J\n",1000*dt,engine,b.joules);
    }
    puts("PASS coupled shaft sign, energy, freewheel and mechanical overspeed");
}
