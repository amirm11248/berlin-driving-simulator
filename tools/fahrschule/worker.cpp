#include "Wheel.h"
#include "Feedback.h"
#include <cassert>
using namespace School;
static std::atomic<int> writes{0},plays{0},live{0};
static std::atomic<bool> delay{false};
extern "C" {
int g920_ff_idle(g920*){return 0;}
int g920_ff_stop(g920*,int id){assert(id==live);return 0;}
int g920_ff_destroy(g920*,int id){assert(id==live);live=0;return 0;}
const char* g920_error(g920*){return "injected";}
int g920_ff_constant(g920*,int id,int level,unsigned ms){
    assert(id==live&&ms==50&&std::abs(level)<=1638);
    live=1;++writes;
    if(delay)std::this_thread::sleep_for(std::chrono::milliseconds(65));
    return 1;
}
int g920_ff_play(g920*,int id){assert(id==live);++plays;return 0;}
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
    f.close();
    assert(!live);
    puts("PASS production submit, blocked download, generation change, live settings and cleanup");
}
