#include "Pacing.h"
#include "Wheel.h"
#include "Feedback.h"
#include <cassert>
#include <vector>
using namespace School;
static std::vector<int> sweep(int fps){
    RackBuffer b;
    b.reset(8);
    RackWindow window;
    RackSample s;
    s.actor=8;s.generation=b.generation;s.speed=10;
    s.left.normal=s.right.normal=1500;
    SteeringFeel feel;
    std::vector<int> levels;
    Stream input;
    for(int i=0;i<2000;i++){
        s.steer=.0002f*i;
        s.rack=-100*s.steer;
        s.left.rise=i>=320&&i<340?.22f:0;
        if(i%10==0)input.submit({s.steer},i*.0005);
        window.step(b,s,.0005f);
        if((i+1)*fps/2000!=i*fps/2000){
            for(auto r=b.pop();r.serial;r=b.pop()){
                assert(r.tick==(levels.size()+1)*10);
                levels.push_back(replayWindow(feel,r,input.rate,.5,.24,.22,false));
            }
        }
    }
    assert(!b.drops&&levels.size()==200&&levels.back()>1000);
    return levels;
}
int main(){
    Deadline d;double clockTime=1;
    for(int i=0;i<300;i++)clockTime=d.next(clockTime,clockTime+.012,1./30)+.002;
    assert(std::abs(clockTime-11.002)<1e-6);
    Budget budget;for(int i=0;i<240;i++)budget.update(.05,30,0);
    assert(budget.tier==1);
    for(int i=0;i<2040;i++)budget.update(.033,30,0);
    assert(budget.tier==0);
    auto a=sweep(20),b=sweep(30),c=sweep(60);
    double error=0,energy=0;
    for(size_t i=0;i<a.size();i++){
        error+=std::pow(a[i]-b[i],2)+std::pow(a[i]-c[i],2);
        energy+=a[i]*a[i];
    }
    printf("Window sweep relative combined RMS %.6f\n",std::sqrt(error/energy));
    assert(error<.0025*energy);
    RackBuffer bus;
    bus.reset(7);
    RackSample s;s.actor=7;s.generation=bus.generation;
    for(int i=0;i<100;i++)bus.publish(s);
    assert(bus.drops==88&&bus.pop().serial==89);
    bus.reset(9);bus.publish(s);assert(!bus.pop().serial);
    std::thread producer([&]{for(int i=0;i<20000;i++){s.actor=9;s.generation=bus.generation;bus.publish(s);}});
    for(int i=0;i<5000;i++){bus.reset(9);auto r=bus.pop();if(r.serial)assert(r.generation==bus.generation);}
    producer.join();
    for(double dt:{.049,.051,.1,.5})assert(fresh(dt,0)==(dt<.05));
    assert(!fresh(-1,0)&&!fresh(NAN,0));
    Contact t;t.longitudinal=10;t.lateral=1;
    auto angle=t.slipAngle();t.longitudinal=-10;t.rolling=-10;
    assert(angle==t.slipAngle()&&t.slipRatio()==0);
    t.longitudinal=60;assert(t.slipAngle()<angle/5);
    puts("PASS generation, overflow, concurrent resets, freshness and signed slip");
}
