#pragma once
#include <atomic>
#include "Rack.h"
#include "Trace.h"
#include <thread>
extern "C" {
#ifdef SCHOOL_MOCK
struct g920;
struct g920_condition {int left_coeff,right_coeff;unsigned left_saturation,right_saturation,deadband;int center;};
enum {G920_COND_DAMPER=7};
int g920_ff_condition(g920*,int,int,const g920_condition*,unsigned);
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
    float rackChannel=0,roadChannel=0,dampingChannel=0;
    bool clipped=false,limited=false;
    int update(float steer,float kmh,float dt,float gain,float damping,float detail,const FrontAxle& axle,float reportRate=NAN,bool physical=false){
        float velocity=std::isfinite(reportRate)?reportRate:(steer-previous)/dt;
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
        // Candidate keeps mechanical rack load independent of inferred tyre trail.
        if(physical){
            // Preserve mechanical load. Approximate caster return from steering
            // travel, reducing aligning torque near the tyre grip limit.
            float caster=clamp(kmh/18.f)*trail*.32f*std::tanh(steer*3.2f);
            rack=.82f*std::tanh(-axle.rack/85.f)+caster;
        }
        float assist=.45f+.55f*clamp(std::abs(kmh)/45.f);
        filtered+=(rack-filtered)*dt/(.034f+dt);
        if(contact<=0||rolling<=0){filtered=road=slowRise=0;}
        // Positive HID++ force turns left. Resist steering motion even at
        // parking speeds, without pulling a stationary wheel to centre.
        float scrub=(1-rolling)*.36f*std::tanh(rate*6);
        rackChannel=.5f*contact*rolling*assist*filtered;
        dampingChannel=.5f*contact*(scrub+damping*rate);
        roadChannel=.5f*contact*rolling*detail*road;
        float base=rackChannel+dampingChannel;
        if(physical){
            float room=clamp(1-std::abs(base));
            roadChannel=clamp(roadChannel,-room,room);
        }
        float torque=base+roadChannel;
        clipped=std::abs(torque)>=1;
        // The firmware damper owns stationary resistance. Do not retain
        // earlier rack torque through a stop or loss of both front contacts.
        if(physical&&(contact<=0||(rolling<=0&&reportRate==0))){
            level=0;limited=false;return 0;
        }
        int target=int(32767*clamp(gain,0,.75f)*clamp(torque,-1,1));
        int delta=std::max(1,int(5400*dt*std::max(1.f,gain/.05f)));
        limited=std::abs(target-level)>delta;
        level+=std::max(-delta,std::min(delta,target-level));
        return level;
    }
};
inline FrontAxle axleFrom(const RackSample& s){
    auto load=[](const Contact& c){return c.normal/std::max(1.f,c.nodes);};
    return {s.rack,load(s.right),load(s.left),s.right.rise,s.left.rise,
            .5f*(std::abs(s.left.lateral)+std::abs(s.right.lateral))};
}
inline int replayWindow(SteeringFeel& feel,const RackSample& s,float rate,float gain,float damping,float detail,bool physical){
    if(!s.valid()){feel={};return 0;}
    return feel.update(s.steer,s.speed*3.6f,s.seconds,gain,damping,detail,axleFrom(s),rate,physical);
}
inline bool fresh(double t,double stamp){return t>=stamp&&t-stamp<=.05;}
struct Feedback {
    enum Mode {Off,Opening,Free,Drive,Failed};
    std::atomic<Mode> mode{Off};
    std::atomic<double> stamp{0};
    std::atomic<int> demand{0};
    std::atomic<float> rackValue{0},roadValue{0},dampingValue{0};
    std::atomic<unsigned> age[52]{};
    unsigned age95()const{
        unsigned total=samples.load(),count=0;
        for(unsigned i=0;i<52;i++){
            count+=age[i];
            if(count>=.95*total)return i;
        }
        return 51;
    }
    std::atomic<unsigned> sent{0},damperPlays{0},faults{0};
    std::thread worker;
    SteeringFeel feel;
    std::mutex inputLock;
    struct Settings {float gain=0,damping=0,detail=0;bool physical=false;} config;
    bool physical=false,useSolver=false;
    std::atomic<uint64_t> epoch{0};
    std::atomic<double> published{0},reportStamp{0},consumed{0},downloaded{0},played{0};
    std::atomic<unsigned> samples{0},clips{0},limits{0},missed{0},inputSeq{0};
    float velocity=0;
    void submit(float steer,float speed,float dt,const FrontAxle& axle,float rate,double report,unsigned seq,bool fullStrength=false,float ramp=1.f){
        if(!enabled||gain<=0||!axle.valid()||!std::isfinite(steer+speed+gain+damping+detail+rate)
           ||!(dt>0&&dt<=.05f)){stop();return;}
        std::lock_guard<std::mutex> guard(inputLock);
        if(mode!=Free&&mode!=Drive)return;
        if(mode==Free){feel={};feel.previous=steer;published=0;demand=0;}
        velocity=rate;reportStamp=report;inputSeq=seq;
        config={clamp(ramp)*std::min(gain,fullStrength?.75f:.05f),damping,detail,physical};
        useSolver=true;stamp=now();
        Mode expected=Free;mode.compare_exchange_strong(expected,Drive);
    }
    static constexpr float defaultGain=.50f;
    float gain=defaultGain,damping=.24f,detail=.22f;
    bool enabled=true;
    ~Feedback(){close();}
    void close(){
        stop();mode=Off;
        if(worker.joinable())worker.join();
        mode=Off;feel={};demand=0;useSolver=false;
    }
    void stop(){
        std::lock_guard<std::mutex> guard(inputLock);
        ++epoch;
        rackBus().reset(rackBus().owner.load());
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
            if(!g){++faults;fprintf(stderr,"G920: %s\n",err);mode=Failed;return;}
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
        int slot=0,damperSlot=0,drag=0;
        double refresh=0;
        uint64_t activeGeneration=0;
        double previousWrite=0;
        int previousLevel=0;
        uint64_t previousToken=0;
        while(!fault && mode!=Off){
            double t=now();
            if(previousWrite&&t-previousWrite>.010)missed+=unsigned((t-previousWrite)/.005)-1;
            double writeDt=previousWrite?std::min(.01,t-previousWrite):.005;
            previousWrite=t;
            uint64_t token=0;
            int level=0;
            {
                std::lock_guard<std::mutex> guard(inputLock);
                token=epoch;
                if(mode!=Drive||!useSolver||previousToken!=token)drag=0;
                if(mode==Drive&&useSolver){
                    // Integrate each observation once. Only one USB write per slot.
                    for(int i=0;i<12;++i){
                        auto s=rackBus().pop();
                        if(!s.serial)break;
                        // Discard expired backlog, never replay it to the motor.
                        if(s.generation!=rackBus().generation||!fresh(now(),s.published))continue;
                        if(!s.valid()){
                            demand=0;feel={};published=0;mode=Free;break;
                        }
                        activeGeneration=s.generation;
                        consumed=now();published=s.published;
                        // Compute motion resistance in the wheel firmware, independent of
                        // Cocoa report batching. Reserve headroom for both effects.
                        auto axle=axleFrom(s);
                        float load=.5f*(clamp(axle.leftLoad/600.f)+clamp(axle.rightLoad/600.f));
                        float parking=1-clamp(std::abs(s.speed)*3.6f/10.f);
                        drag=config.physical?int(32767*config.gain*load*(.5f*config.damping+.22f*parking)):0;
                        float rate=!config.physical&&fresh(now(),reportStamp)?velocity:0;
                        demand=replayWindow(feel,s,rate,config.gain,config.damping,config.detail,config.physical);
                        ++age[std::min(51u,unsigned(1000*(consumed.load()-s.published)))];
                        rackValue=feel.rackChannel;roadValue=feel.roadChannel;dampingValue=feel.dampingChannel;
                        if(tracing())tracer().push({"window",consumed.load(),{double(s.actor),double(s.generation),
                            double(s.serial),double(s.tick),s.published,reportStamp.load(),double(inputSeq.load()),
                            double(demand.load()),double(missed.load()),double(rackBus().drops.load())}});
                        ++samples;if(feel.clipped)++clips;if(feel.limited)++limits;
                    }
                }
                if(mode==Drive){
                    if(!fresh(now(),stamp)||(useSolver&&published!=0&&
                       (!fresh(now(),published)||activeGeneration!=rackBus().generation))){
                        demand=0;mode=Free;feel={};++epoch;
                    }else{
                        level=demand;
                        if(useSolver&&level){
                            int room=std::max(0,int(32767*config.gain)-drag);
                            level=std::max(-room,std::min(room,level));
                            if(previousToken!=token)previousLevel=0;
                            int step=std::max(1,int(5400*writeDt*std::max(1.f,config.gain/.05f)));
                            level=std::max(previousLevel-step,std::min(previousLevel+step,level));
                        }
                    }
                }
            }
            auto current=[&]{
                return mode==Drive&&epoch==token&&fresh(now(),stamp)&&
                    (!activeGeneration||(activeGeneration==rackBus().generation&&fresh(now(),published)));
            };
            if(!current())drag=level=0;
            if(!drag||previousToken!=token){
                if(damperSlot&&!release(g,damperSlot)){fault="Damper cleanup failed";break;}
                damperSlot=0;
            }
            if(drag&&(!damperSlot||now()>=refresh)){
                unsigned cap=unsigned(drag);
                int coefficient=std::min(32767,drag*4);
                g920_condition c{coefficient,coefficient,cap,cap,0,0};
                int id=g920_ff_condition(g,damperSlot,G920_COND_DAMPER,&c,50);
                if(id<=0){fault="Damper download failed";break;}
                if(damperSlot&&id!=damperSlot){release(g,id);fault="Unexpected damper slot";break;}
                damperSlot=id;
                if(current()){
                    if(g920_ff_play(g,id)){fault="Damper playback failed";break;}
                    ++damperPlays;
                    refresh=now()+.016;
                }else{level=0;refresh=0;}
            }
            previousToken=token;
            if(!level){
                previousLevel=0;
                if(slot&&!release(g,slot))fault="Effect cleanup failed";
                slot=0;
            }else{
                // Explicit PLAY on every update restarts the hardware
                // expiry. Even a hung process can only request 50 ms.
                Region usb("usb");
                int id=g920_ff_constant(g,slot,level,50);
                if(id<=0){fault="Effect download failed";break;}
                if(slot && id!=slot){release(g,id);fault="Unexpected effect slot";break;}
                slot=id;
                downloaded=now();
                if(current()){
                    if(g920_ff_play(g,slot))fault="Effect playback failed";
                    else {
                        previousLevel=level;++sent;played=now();
                        if(tracing())tracer().push({"play",played.load(),{downloaded.load(),double(level),double(token)}});
                    }
                }
            }
            // Do not immediately catch up after a blocked transfer.
            std::this_thread::sleep_for(std::chrono::duration<double>(std::max(.0005,t+.005-now())));
        }
        if(slot&&!release(g,slot))fault="Effect cleanup failed";
        if(damperSlot&&!release(g,damperSlot))fault="Damper cleanup failed";
        if(fault){
            ++faults;
            fprintf(stderr,"G920: %s (%s)\n",fault,g920_error(g));
            demand=0;mode=Failed;
        }
    }
    static bool release(g920* g,int slot){
        int stopped=g920_ff_stop(g,slot);
        return !g920_ff_destroy(g,slot)&&!stopped;
    }
#ifdef SCHOOL_MOCK
    void drive(float steer,float kmh,float dt,const FrontAxle& axle){
        Mode m=mode.load();
        if(m!=Free&&m!=Drive)return;
        if(!enabled||gain<=0){stop();return;}
        if(dt==0)return;
        if(!axle.valid()||!std::isfinite(steer)||!std::isfinite(kmh)||!(dt>0&&dt<=.05f)){
            stop();return;
        }
        // Match submit(): publish demand and heartbeat as one observation.
        std::lock_guard<std::mutex> guard(inputLock);
        m=mode.load();
        if(m!=Free&&m!=Drive)return;
        if(m==Free){feel={};feel.previous=steer;}
        demand=feel.update(steer,kmh,dt,gain,damping,detail,axle);
        stamp=now();
        Mode expected=Free;mode.compare_exchange_strong(expected,Drive);
    }
#endif
};
}
