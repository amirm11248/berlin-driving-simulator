#include "Wheel.h"
#include "Feedback.h"
#include <cassert>
using namespace School;
static std::atomic<int> writes{0},plays{0},live{0};
static std::atomic<bool> delay{false},damper{false};
static std::atomic<unsigned> resistance{0};
extern "C" {
int g920_ff_condition(g920*,int id,int type,const g920_condition* c,unsigned ms){
    assert(id==(damper?2:0)&&type==G920_COND_DAMPER&&ms==50);
    assert(c->left_coeff>0&&c->left_coeff==c->right_coeff);
    assert(c->left_saturation==c->right_saturation&&c->left_saturation<=1638);
    resistance=c->left_saturation;damper=true;return 2;
}
int g920_ff_idle(g920*){return 0;}
int g920_ff_stop(g920*,int id){assert(id==live||(id==2&&damper));return 0;}
int g920_ff_destroy(g920*,int id){if(id==2){damper=false;return 0;}assert(id==live);live=0;return 0;}
const char* g920_error(g920*){return "injected";}
int g920_ff_constant(g920*,int id,int level,unsigned ms){
    assert(id==live&&ms==50&&std::abs(level)<=1638);
    live=1;++writes;
    if(delay)std::this_thread::sleep_for(std::chrono::milliseconds(65));
    return 1;
}
int g920_ff_play(g920*,int id){if(id==2){assert(damper);return 0;}assert(id==live);++plays;return 0;}
}
int main(){
    Feedback f;
    auto& bus=rackBus();
    bus.reset(1);
    auto publish=[&]{
        RackSample s;
        s.actor=1;s.generation=bus.generation;s.seconds=.005f;s.speed=15;
        s.left.normal=s.right.normal=1600;s.rack=-95;
        f.submit(0,54,.005f,axleFrom(s),0,now(),1);
        bus.publish(s);
    };
    auto wait=[](int ms){std::this_thread::sleep_for(std::chrono::milliseconds(ms));};
    f.mode=Feedback::Opening;
    delay=true;
    f.worker=std::thread([&]{f.run(nullptr);});
    for(int i=0;i<200&&f.mode==Feedback::Opening;i++)wait(1);
    // A renderer stall can leave expired samples ahead of current physics.
    RackSample stale;
    stale.actor=1;stale.generation=bus.generation;stale.seconds=.005f;
    stale.speed=15;stale.left.normal=stale.right.normal=1600;stale.rack=95;
    bus.publish(stale);wait(65);
    publish();
    for(int i=0;i<200&&!writes;i++)wait(1);
    assert(writes==1);
    f.stop();bus.reset(2);
    wait(90);
    assert(!plays&&!live);
    delay=false;bus.reset(1);
    for(int i=0;i<30;i++){
        f.gain=.05f+.02f*i;f.detail=i*.01f;
        publish();wait(5);
    }
    assert(plays>0&&f.samples>0);
    bus.reset(2);
    wait(15);
    assert(!f.demand);
    f.stop();bus.reset(1);f.physical=true;
    for(int i=0;i<20;i++){publish();wait(5);}
    assert(damper&&live&&f.damperPlays>1);
    unsigned moving=resistance;
    for(int i=0;i<20;i++){
        RackSample s;
        s.actor=1;s.generation=bus.generation;s.seconds=.005f;
        s.left.normal=s.right.normal=1500;
        f.submit(0,0,.005f,axleFrom(s),0,0,1);
        bus.publish(s);wait(5);
    }
    assert(resistance>moving&&damper&&!live);
    wait(90);
    assert(!damper&&f.mode==Feedback::Free);
    f.close();
    assert(!live);
    puts("PASS production submit, blocked download, generation change, live settings and cleanup");
}
