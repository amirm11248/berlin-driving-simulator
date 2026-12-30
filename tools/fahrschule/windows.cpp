#include "SolverScript.h"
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
static std::vector<std::array<float,3>> scriptAt(int fps){
    SolverScript script;
    script.sweep=true;
    std::vector<std::array<float,3>> inputs;
    for(int frame=1;frame<=fps*18;frame++){
        while(int(inputs.size())<frame*2000/fps){
            auto c=script.step(.0005f);
            inputs.push_back({c.steer,c.clutch,c.brake});
        }
    }
    assert(inputs[10000][0]>.1f&&inputs[30000][2]>.5f);
    return inputs;
}
int main(int argc,char** argv){
    Stream buttons;
    buttons.killMask=Left|Right;
    buttons.submit({},0);assert(buttons.arm());
    Controls chord;
    chord.buttons=Left;buttons.submit(chord,.001);
    chord.buttons|=Right;buttons.submit(chord,.003);
    assert(buttons.kill&&buttons.count==1&&!buttons.edges[0].press);
    if(argc>1){
        FILE* file=std::fopen(argv[1],"w");assert(file);
        SteeringFeel feel;
        RackSample s;s.seconds=.005f;s.speed=8;s.left.normal=s.right.normal=1500;
        for(int i=0;i<800;i++){
            s.rack=i<300?65*std::sin(i*.020944f):0;
            s.left.rise=(i>=380&&i<385)||(i>=650&&i<655)?.3f:0;
            s.right.rise=(i>=520&&i<525)||(i>=650&&i<655)?.3f:0;
            int request=replayWindow(feel,s,0,.05,.24,.22,false);
            std::fprintf(file,"WINDOW,%d,0,8,%.6f,0,0,%.6f,%.6f,%.6f,%d,%d,%d\n",
                        i*10,s.rack,feel.rackChannel,feel.roadChannel,feel.dampingChannel,request,feel.clipped,feel.limited);
        }
        std::fclose(file);
    }
    assert(scriptAt(20)==scriptAt(30)&&scriptAt(60)==scriptAt(30));
    assert(idealMoment(100,1,.145f)==-idealMoment(100,1,-.145f));
    assert(std::abs(idealMoment(100,1,.145f)*7.853981634f-13.92f)<.001f);
    Deadline d;double clockTime=1;
    for(int i=0;i<300;i++)clockTime=d.next(clockTime,clockTime+.012,1./30)+.002;
    assert(std::abs(clockTime-11.002)<1e-6);
    Budget budget;for(int i=0;i<120;i++)budget.update(.05,30,0);
    assert(budget.tier==1);
    for(int i=0;i<2040;i++)budget.update(.033,30,0);
    assert(budget.tier==0);
    budget.update(.016,60,2);
    assert(budget.tier==2);
    for(int i=0;i<240;i++)budget.update(.025,60,2);
    assert(budget.tier==3);
    for(int i=0;i<1800;i++)budget.update(.033,30,0);
    assert(budget.tier==3);
    for(int i=0;i<120;i++)budget.update(.033,30,0);
    assert(budget.tier==2);
    assert(facadeRange(4,true,3)==0&&facadeRange(1,false,0)==185);
    assert(facadeRange(3,true,1)==240&&facadeRange(2,false,3)==0);
    assert(showFacade(100,0,285,0,340,8,185,false));
    assert(!showFacade(100,0,290,0,340,8,185,false));
    assert(showFacade(100,0,290,0,340,8,185,true));
    assert(showFacade(100,0,900,0,940,8,0,false));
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
