#pragma once
#include <atomic>
#include <thread>
extern "C" {
#include "g920.h"
}
namespace School {
// The solver reports signed steering work per unit steering input and
// per-contact normal forces (averaged over the last physics batch).
struct FrontAxle {
    float rack, rightLoad, leftLoad, rightRise, leftRise;
    bool valid() const {
        return std::isfinite(rack)&&std::isfinite(rightLoad)&&std::isfinite(leftLoad)
            &&std::isfinite(rightRise)&&std::isfinite(leftRise);
    }
};
struct SteeringFeel {
    float previous=0, filtered=0, slowRise=0, road=0;
    int level=0;
    int update(float steer,float kmh,float dt,float gain,float damping,float detail,const FrontAxle& axle){
        float velocity=(steer-previous)/dt;
        previous=steer;
        float rolling=clamp((std::abs(kmh)-.3f)/4.f);
        // Opposed hub travel transmits a kick through the steering.
        // Common heave cancels. Reject slow roll and tire-node chatter.
        float rise=clamp(axle.rightRise,-2,2)-clamp(axle.leftRise,-2,2);
        slowRise+=(rise-slowRise)*dt/(.09f+dt);
        float bump=std::tanh((rise-slowRise)/.28f);
        road+=(bump-road)*dt/(.014f+dt);
        float contact=clamp(axle.rightLoad/600.f)+clamp(axle.leftLoad/600.f);
        float rack=std::tanh(-axle.rack/85.f);
        float assist=.45f+.55f*clamp(std::abs(kmh)/45.f);
        filtered+=(rack-filtered)*dt/(.034f+dt);
        if(contact<=0||rolling<=0){filtered=road=slowRise=0;}
        float torque=rolling*.5f*contact*(assist*filtered+detail*road)+damping*velocity;
        int target=int(32767*clamp(gain,0,.05f)*clamp(torque,-1,1));
        int delta=std::max(1,int(5400*dt));
        level+=std::max(-delta,std::min(delta,target-level));
        return level;
    }
};
struct Feedback {
    enum Mode {Off,Opening,Free,Pulse,Confirm,Ready,Drive,Failed};
    std::atomic<Mode> mode{Off};
    std::atomic<double> stamp{0};
    std::atomic<int> demand{0};
    std::thread worker;
    SteeringFeel feel;
    float gain=.04f,damping=.12f,detail=.32f;
    ~Feedback(){close();}
    void close(){
        mode=Off;
        if(worker.joinable())worker.join();
    }
    void stop(){
        for(Mode m:{Pulse,Confirm,Ready,Drive})mode.compare_exchange_strong(m,Free);
        feel={};
    }
    void open(IOHIDDeviceRef device){
        close();
        auto service=IOHIDDeviceGetService(device);
        if(!service||IOObjectRetain(service)){mode=Failed;return;}
        mode=Opening;
        worker=std::thread([this,service]{
            char err[256]={};
            auto g=g920_open(service,err,sizeof err);
            IOObjectRelease(service);
            Mode expected=Opening;
            bool ok=g && !g920_ff_idle(g);
            if(ok)mode.compare_exchange_strong(expected,Free);
            int slot=0;
            double end=0;
            while(ok&&mode!=Off){
                auto m=mode.load();
                double t=now();
                if((m==Drive||m==Pulse)&&t-stamp.load()>.05){expected=m;mode.compare_exchange_strong(expected,Free);continue;}
                if(m==Pulse&&slot&&t>=end){
                    expected=Pulse;mode.compare_exchange_strong(expected,Confirm);
                }else if(m==Drive||(m==Pulse&&!slot)){
                    int id=g920_ff_constant(g,slot,m==Pulse?1300:demand.load(),40);
                    if(id<=0){ok=false;break;}
                    slot=id;
                    if(mode!=m)continue;
                    if(now()-t>.016||now()-stamp.load()>.05||g920_ff_play(g,slot)||now()-t>.016){ok=false;break;}
                    end=t+.35;
                }else if(m!=Pulse&&slot){
                    ok=release(g,slot);
                    slot=0;
                }
                std::this_thread::sleep_until(std::chrono::steady_clock::time_point(
                    std::chrono::duration_cast<std::chrono::steady_clock::duration>(std::chrono::duration<double>(t+1./60))));
            }
            if(slot&&!release(g,slot))ok=false;
            if(!ok){
                fprintf(stderr,"G920 FFB: %s\n",g?g920_error(g):err);
                mode=Failed;
            }
            if(g)g920_close(g);
        });
    }
    static bool release(g920* g,int slot){
        int stopped=g920_ff_stop(g,slot);
        return !g920_ff_destroy(g,slot)&&!stopped;
    }
    void drive(float steer,float kmh,float dt,const FrontAxle& axle){
        if(mode!=Ready&&mode!=Drive)return;
        if(!axle.valid()||!std::isfinite(steer)||!std::isfinite(kmh)||!(dt>0&&dt<=.05f)){stop();return;}
        if(mode==Ready)feel.previous=steer;
        demand=feel.update(steer,kmh,dt,gain,damping,detail,axle);
        stamp=now();
        Mode expected=Ready;mode.compare_exchange_strong(expected,Drive);
    }
};
}
