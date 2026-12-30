#pragma once
#include <atomic>
#include "Rack.h"
#include <thread>
extern "C" {
#ifdef SCHOOL_MOCK
struct g920;
int g920_ff_idle(g920*);
int g920_ff_constant(g920*,int,int,unsigned);
int g920_ff_play(g920*,int);
int g920_ff_stop(g920*,int);
int g920_ff_destroy(g920*,int);
const char* g920_error(g920*);
#else
#include "g920.h"
#endif
}
namespace School {
// The solver reports signed steering work per unit steering input and
// per-contact normal forces (averaged over the last physics batch).
struct FrontAxle {
    FrontAxle(float r=0,float a=0,float b=0,float c=0,float d=0,float s=0):rack(r),rightLoad(a),leftLoad(b),rightRise(c),leftRise(d),slip(s){}
    float rack, rightLoad, leftLoad, rightRise, leftRise, slip=0;
    bool valid() const {
        return std::isfinite(slip)&&std::isfinite(rack)&&std::isfinite(rightLoad)&&std::isfinite(leftLoad)
            &&std::isfinite(rightRise)&&std::isfinite(leftRise);
    }
};
struct SteeringFeel {
    float rate=0, previous=0, filtered=0, slowRise=0, road=0;
    int level=0;
    int update(float steer,float kmh,float dt,float gain,float damping,float detail,const FrontAxle& axle){
        float velocity=(steer-previous)/dt;
        previous=steer;
        rate+=(velocity-rate)*dt/(.022f+dt);
        float rolling=clamp((std::abs(kmh)-.3f)/4.f);
        // Opposed hub travel transmits a kick through the steering.
        // Common heave cancels. Reject slow roll and tire-node chatter.
        float rise=clamp(axle.rightRise,-2,2)-clamp(axle.leftRise,-2,2);
        slowRise+=(rise-slowRise)*dt/(.09f+dt);
        float bump=std::tanh((rise-slowRise)/.28f);
        road+=(bump-road)*dt/(.014f+dt);
        float contact=clamp(axle.rightLoad/600.f)+clamp(axle.leftLoad/600.f);
        // Pneumatic trail falls away as lateral slip grows past the grip peak.
        float trail=1-.72f*clamp((axle.slip-.75f)/2.25f)*clamp((std::abs(kmh)-8)/15);
        float rack=trail*(.91f*std::tanh(-axle.rack/85.f)+.09f*steer);
        float assist=.45f+.55f*clamp(std::abs(kmh)/45.f);
        filtered+=(rack-filtered)*dt/(.034f+dt);
        if(contact<=0||rolling<=0){filtered=road=slowRise=0;}
        // Positive HID++ force turns left. Resist steering motion even at
        // parking speeds, without pulling a stationary wheel to centre.
        float scrub=(1-rolling)*.36f*std::tanh(rate*6);
        float torque=.5f*contact*(rolling*(assist*filtered+detail*road)+scrub+damping*rate);
        int target=int(32767*clamp(gain,0,.75f)*clamp(torque,-1,1));
        int delta=std::max(1,int(5400*dt*std::max(1.f,gain/.05f)));
        level+=std::max(-delta,std::min(delta,target-level));
        return level;
    }
};
struct Feedback {
    enum Mode {Off,Opening,Free,Drive,Failed};
    std::atomic<Mode> mode{Off};
    std::atomic<double> stamp{0};
    std::atomic<int> demand{0};
    std::atomic<unsigned> sent{0};
    std::thread worker;
    SteeringFeel feel;
    std::mutex inputLock;
    FrontAxle latest{};
    float latestSteer=0, latestSpeed=0;
    bool useSolver=false;
    void submit(float steer,float speed,float dt,const FrontAxle& axle){
        if(!enabled||gain<=0||!axle.valid()||!std::isfinite(steer)||!std::isfinite(speed)||!(dt>0&&dt<=.05f)){stop();return;}
        std::lock_guard<std::mutex> guard(inputLock);
        if(mode!=Drive)rackSample(0,0,false,true);
        latest=axle; latestSpeed=speed; latestSteer=steer; useSolver=true;
        stamp=now();
        Mode expected=Free;mode.compare_exchange_strong(expected,Drive);
    }
    static constexpr float defaultGain=.50f;
    float gain=defaultGain,damping=.24f,detail=.22f;
    bool enabled=true;
    ~Feedback(){close();}
    void close(){
        mode=Off;
        if(worker.joinable())worker.join();
        mode=Off;feel={};demand=0;useSolver=false;
    }
    void stop(){
        std::lock_guard<std::mutex> guard(inputLock);
        useSolver=false;
        Mode expected=Drive;
        mode.compare_exchange_strong(expected,Free);
        demand=0;
        feel={};
    }
#ifndef SCHOOL_MOCK
    void open(IOHIDDeviceRef device){
        close();
        auto service=IOHIDDeviceGetService(device);
        if(!service||IOObjectRetain(service)){mode=Failed;return;}
        mode=Opening;
        worker=std::thread([this,service]{
            char err[256]={};
            auto g=g920_open(service,err,sizeof err);
            IOObjectRelease(service);
            if(!g){fprintf(stderr,"G920: %s\n",err);mode=Failed;return;}
            run(g);
            g920_close(g);
        });
    }
#endif
    void run(g920* g){
        Mode expected=Opening;
        const char* fault=nullptr;
        if(g920_ff_idle(g))fault="Spring release failed";
        else mode.compare_exchange_strong(expected,Free);
        int slot=0;
        double lastUpdate=0;
        unsigned serial=0;
        while(!fault && mode!=Off){
            double t=now();
            if(mode==Drive && t-stamp.load()>.05){
                expected=Drive;
                mode.compare_exchange_strong(expected,Free);
            }
            {
                std::lock_guard<std::mutex> guard(inputLock);
                if(mode==Drive && useSolver){
                    auto sample=rackSample();
                    if(t-lastUpdate>.05){feel={};feel.previous=latestSteer;}
                    if(sample.serial&&sample.serial!=serial){
                        latest.rack=sample.rack;latest.slip=sample.slip;serial=sample.serial;
                        demand=latest.valid()?feel.update(latestSteer,latestSpeed,clamp(t-lastUpdate,.001,.02),gain,damping,detail,latest):0;
                        lastUpdate=t;
                    }else if(t-lastUpdate>.05)demand=0;
                }
            }
            int level=mode==Drive?demand.load():0;
            if(!level){
                if(slot&&!release(g,slot))fault="Effect cleanup failed";
                slot=0;
            }else{
                // Explicit PLAY on every update restarts the hardware
                // expiry. Even a hung process can only request 50 ms.
                int id=g920_ff_constant(g,slot,level,50);
                if(id<=0){fault="Effect download failed";break;}
                if(slot && id!=slot){release(g,id);fault="Unexpected effect slot";break;}
                slot=id;
                if(mode==Drive && now()-stamp.load()<=.05){
                    if(g920_ff_play(g,slot))fault="Effect playback failed";
                    else ++sent;
                }
            }
            std::this_thread::sleep_for(std::chrono::duration<double>(std::max(0.,t+.005-now())));
        }
        if(slot&&!release(g,slot))fault="Effect cleanup failed";
        if(fault){
            fprintf(stderr,"G920: %s (%s)\n",fault,g920_error(g));
            mode=Failed;
        }
    }
    static bool release(g920* g,int slot){
        int stopped=g920_ff_stop(g,slot);
        return !g920_ff_destroy(g,slot)&&!stopped;
    }
    void drive(float steer,float kmh,float dt,const FrontAxle& axle){
        Mode m=mode.load();
        if(m!=Free&&m!=Drive)return;
        if(!enabled||gain<=0){stop();return;}
        if(dt==0)return;
        if(!axle.valid()||!std::isfinite(steer)||!std::isfinite(kmh)||!(dt>0&&dt<=.05f)){
            stop();return;
        }
        if(m==Free){feel={};feel.previous=steer;}
        demand=feel.update(steer,kmh,dt,gain,damping,detail,axle);
        stamp=now();
        Mode expected=Free;mode.compare_exchange_strong(expected,Drive);
    }
};
}
