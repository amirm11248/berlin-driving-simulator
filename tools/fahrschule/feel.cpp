#include "Wheel.h"
#include "Feedback.h"
#include <cassert>
using namespace School;
static int sample(SteeringFeel& feel,FrontAxle axle,float speed=30,float detail=.32f){
    return feel.update(0,speed,1.f/60,.05f,.12f,detail,axle);
}
int main(){
    auto restoring=[](float steer,float speed,float load,float slip,float velocity){
        SteeringFeel state;
        for(int i=0;i<200;++i)
            state.update(steer,speed,.005f,.5f,.21f,.26f,{0,load,load,0,0,slip},velocity,true);
        return state.level;
    };
    int leftward=restoring(.4f,45,1200,0,0);
    assert(leftward>0&&leftward==-restoring(-.4f,45,1200,0,0));
    assert(!restoring(.4f,0,1200,0,0)&&!restoring(.4f,45,0,0,0));
    assert(restoring(.4f,45,1200,4,0)<leftward);
    assert(restoring(.4f,45,1200,0,-.5f)<leftward);
    assert(restoring(.4f,6,1200,0,0)<leftward);
    FrontAxle turn{-50,1300,1500,0,0};
    SteeringFeel physical;
    for(int i=0;i<50;i++)physical.update(0,40,.005,.05,.2,.3,turn,0,true);
    assert(physical.level>0);
    assert(!physical.update(0,0,.005,.05,.2,.3,turn,0,true));
    assert(physical.update(0,40,.005,.05,.2,.3,turn,0,true)>0);
    assert(!physical.update(0,40,.005,.05,.2,.3,{0,0,0,0,0},0,true));
    SteeringFeel feel;
    for(int i=0;i<60;++i)assert(!sample(feel,turn,0));
    for(int i=0;i<90;++i){
        int old=feel.level;
        int v=sample(feel,turn);
        assert(v>0&&v<=1638&&std::abs(v-old)<=90);
    }
    int right=feel.level;
    turn.rack=50;
    for(int i=0;i<90;++i)sample(feel,turn);
    assert(std::abs(feel.level+right)<=1);
    // No steering spring with the front tires off the ground.
    feel={};
    assert(!sample(feel,{150,0,0,1,-1}));
    assert(!sample(feel,{0,1300,1300,.3f,.3f}));
    SteeringFeel a,b,muted;
    FrontAxle bump{0,1800,1200,.4f,0};
    assert(sample(a,bump)>0);
    assert(sample(b,{0,1200,1800,0,.4f})==-a.level);
    assert(!sample(muted,bump,30,0));
    for(int i=0;i<90;++i)sample(a,{0,1200,1200,0,0});
    assert(!a.level);
    Feedback f;
    f.mode=Feedback::Free;
    f.drive(.2f,20,.016f,turn);
    assert(f.mode==Feedback::Drive && f.demand<0);
    f.drive(.2f,20,.06f,turn);
    assert(f.mode==Feedback::Free);
    f.mode=Feedback::Free;
    turn.rack=NAN;
    f.drive(0,20,.01f,turn);
    assert(f.mode==Feedback::Free);
    f.enabled=false;
    f.drive(0,20,.016f,bump);
    assert(f.mode==Feedback::Free && !f.demand);
    f.enabled=true;
    f.drive(0,0,.016f,bump);
    assert(!f.demand);
    f.drive(.02f,0,.016f,bump);
    assert(f.demand>0);
    for(int i=0;i<100;i++)f.drive(.02f,0,.016f,bump);
    assert(!f.demand);
    f.stop();
    for(int i=0;i<60;i++)f.drive(.24f,7,.016f,{-55,1300,1450,0,0});
    assert(f.demand>4000 && f.demand<6000);
    puts("PASS rack polarity, load, heave, opposed bumps, mute, settling, slew and invalid frames");
}
