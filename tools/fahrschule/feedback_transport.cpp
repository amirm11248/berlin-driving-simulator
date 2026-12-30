// Exercise the production worker against a HID++ test double. No device I/O.
#include "Wheel.h"
#include "Feedback.h"
#include <cassert>
using School::Feedback;
static std::atomic<int> writes{0},plays{0},stops{0},destroys{0},last{0};
static Feedback* interrupt=nullptr;
static bool failStop=false,failDestroy=false;
static bool reject=false,failPlay=false;
extern "C" {
int g920_feature_index(g920*,uint16_t f){assert(f==0x8123);return 11;}
int g920_ff_condition(g920*,int,int,const g920_condition*,unsigned){assert(false);return -1;}
int g920_ff_idle(g920*){return 0;}
int g920_ff_stop(g920*,int id){assert(id==2);++stops;return failStop?-1:0;}
int g920_ff_destroy(g920*,int id){assert(id==2);++destroys;return failDestroy?-1:0;}
const char* g920_error(g920*){return "simulated rejection";}
int g920_ff_constant(g920*,int slot,int level,unsigned duration){
    assert(slot==(writes==0?0:2) && duration==50);
    if(interrupt)interrupt->stop();
    last=level;++writes;
    return reject?-1:2;
}
int g920_ff_play(g920*,int slot){
    assert(slot==2 && writes==plays+1);
    ++plays;
    return failPlay?-1:0;
}
}
static void tick(){std::this_thread::sleep_for(std::chrono::milliseconds(5));}
int main(){
    Feedback f;
    f.mode=Feedback::Opening;
    f.worker=std::thread([&]{f.run(nullptr);});
    for(int i=0;i<100&&f.mode==Feedback::Opening;i++)tick();
    assert(f.mode==Feedback::Free&&!writes);
    for(int i=0;i<30;i++){
        f.drive(0,40,.005f,{60,1100,1100,0,0});
        tick();
    }
    assert(f.mode==Feedback::Drive&&writes>3&&last<0);
    for(int i=0;i<60&&destroys<1;i++)tick();
    assert(f.mode==Feedback::Free&&stops==1&&destroys==1&&writes==plays);
    f.close();
    writes=0;reject=true;f.mode=Feedback::Free;
    f.drive(0,40,.016f,{40,1100,1100,0,0});
    f.run(nullptr);
    assert(f.mode==Feedback::Failed&&writes==1);
    writes=plays=0;reject=false;failPlay=true;f.mode=Feedback::Free;
    f.drive(0,40,.016f,{40,1100,1100,0,0});
    f.run(nullptr);
    assert(f.mode==Feedback::Failed&&plays==1&&stops==2&&destroys==2);
    for(int i=0;i<2;++i){
        f.close();writes=plays=0;failPlay=false;interrupt=&f;
        failStop=i==0;failDestroy=i==1;
        f.mode=Feedback::Free;
        f.drive(0,40,.016f,{40,1100,1100,0,0});
        f.run(nullptr);
        assert(f.mode==Feedback::Failed&&!plays&&!f.demand&&stops==3+i&&stops==destroys);
    }
    puts("PASS HID++ signed force, play, slot reuse, heartbeat stop, cleanup and rejection");
}
