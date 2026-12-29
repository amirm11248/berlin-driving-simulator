#include "Wheel.h"
#include "Feedback.h"
#include <cassert>
using namespace School;
static int sample(SteeringFeel& feel,FrontAxle axle,float speed=30,float detail=.32f){
    return feel.update(0,speed,1.f/60,.05f,.12f,detail,axle);
}
int main(){
    FrontAxle turn{-50,1300,1500,0,0};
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
    f.mode=Feedback::Ready;
    f.drive(.2f,20,.016f,turn);
    assert(f.mode==Feedback::Drive && f.demand<0);
    f.drive(.2f,20,.06f,turn);
    assert(f.mode==Feedback::Free);
    f.mode=Feedback::Ready;
    turn.rack=NAN;
    f.drive(0,20,.01f,turn);
    assert(f.mode==Feedback::Free);
    puts("PASS rack polarity, load, heave, opposed bumps, mute, settling, slew and invalid frames");
}
