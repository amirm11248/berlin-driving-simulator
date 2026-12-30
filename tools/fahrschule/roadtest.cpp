#include "Driving.h"
#include "MirrorGeometry.h"
#include "Rules.h"
#include "Practice.h"
#include "Surface.h"
#include "Wheel.h"
#include "Feedback.h"
#include <cassert>
using namespace School;
int main(){
    for(int grade:{0,3,6,10,15}){
        TestStrip hill{grade,false};
        assert(std::abs(hill.height(490,512)-hill.height(500,512)-grade*.1f)<.0001f);
        assert(hill.height(490,507)==0);
    }
    TestStrip lane{0,true};
    assert(lane.height(492,512.7f)>.008f&&lane.height(492,511.3f)==0);
    assert(lane.friction(410,513)<lane.friction(410,511));
    // Check near and far exterior coverage in the horizontal plane.
    float half=Optics::horizontal(Optics::sideFov,240.f/128)*.5f;
    for(float distance:{4.f,20.f}){
        float width=distance==4?1:4;
        for(float edge:{-.10f,width-.1f}){
            float azimuth=std::atan2(edge,distance+.45f)/Optics::rad;
            assert(std::abs(azimuth-Optics::sideYaw)<half);
        }
    }
    assert(std::atan2(1.38f,4.45f)/Optics::rad<Optics::sidePitch+Optics::sideFov*.5f);
    assert(Optics::sidePitch<Optics::sideFov*.5f);
    assert(Optics::horizontal(Optics::centerFov,448.f/128)>20);
    printf("Mirror horizontal fields %.1f / %.1f degrees\n",2*half,Optics::horizontal(Optics::centerFov,448.f/128));
    Rules r;
    r.warn("one");r.warn("two");r.warn("two");r.advance(5,0,50);
    assert(!strcmp(r.message,"two")&&r.pending.empty());
    r.advance(5,0,7);r.advance(.1f,9,7);assert(r.remaining==5);
    r.advance(5,0,50);
    r.line(1,1,0,false,true,true);r.line(1,-.1f,1,false,true,true);
    assert(r.arrowPending);r.turn(true,false);assert(!r.remaining);
    r.line(2,1,3,false,true,true);r.line(2,-.1f,3,false,true,true);assert(r.remaining);
    r.advance(5,0,50);r.arrowPending=true;r.turn(false,false);assert(r.remaining);
    r.advance(5,0,50);r.arrowPending=true;r.turn(true,true);assert(r.remaining);
    HillAssist assist;
    for(int gear:{1,-1}){
        float incline=gear*.06f;
        assist.apply(.05f,.6f,0,incline,gear,1,0,false,true);
        assert(assist.apply(.05f,0,0,incline,gear,1,0,false,true)>.59f);
        for(int i=0;i<32;i++)assist.apply(.05f,0,0,incline,gear,1,0,false,true);
        assert(assist.remaining==0);
        assist.apply(.05f,.6f,0,-incline,gear,1,0,false,true);
        assert(!assist.apply(.05f,0,0,-incline,gear,1,0,false,true));
    }
    Automatic a;assert(a.select(1,5,4100,30,.25,0,.1)==2);
    assert(a.select(2,5,1000,5,0,0,.8)==1);
    assert(a.clutch(1,0,0,1,.1)==1);
    Cancel c;assert(!c.update(-1,.7)&&!c.update(-1,0));assert(!c.update(1,.4)&&c.update(1,.02));
    Raw raw;uint8_t report[9]={15,128,0,0,128,255,255,255,7};
    assert(decode(1,report,9,raw)&&gate(raw.gates)==-1);
    report[1]=0;for(int i=0;i<6;i++){report[2]=1<<i;assert(decode(1,report,9,raw)&&gate(raw.gates)==i+1);}
    assert(gate(0)==0&&gate(3)==-2&&gate(64)==-1);
    for(int i=0;i<6;i++)assert(gate(1<<i)==i+1);
    assert(relief(733.5,190.95)<-.035&&relief(350,321)==0&&relief(400,1090.47)>.01);
    SteeringFeel grip,slide;
    for(int i=0;i<100;i++){
        grip.update(.4,50,.005,.5,.24,.2,{-80,1300,1200,0,0});
        slide.update(.4,50,.005,.5,.24,.2,{-80,1300,1200,0,0,3});
    }
    assert(slide.level>0&&slide.level<grip.level*.35);
    printf("Slide %d vs grip %d\n",slide.level,grip.level);
    assert(Practice::inBay(734+1.325+1.075,148+2.65,.376,.927));
    assert(!Practice::inBay(734,150,0,1));
    for(int id=1;id<=5;id++){
        Practice p;p.begin(id,395,62,1,0,1);
        for(int i=0;i<40;i++)p.update(.1,395,62,1,0,id==5?35:id<=2?-5:5,i>15,id==1?-105:105,id==4?-1:1);
        if(id==3)p.update(.1,738,95,0,1,2,0,0,0);
        for(int i=0;i<16;i++)p.update(.1,id==1?452.3:id==3?738:id==2?401.225:395,id==3?96.65:id==1?70:id==2?68.3:59.7,id==1||id==3?0:id==4?-1:1,id==1?-1:id==3?1:0,0,1,0,0);
        printf("%d %s\n",id,p.result);fflush(stdout);
        assert(!p.running&&!strncmp(p.result,"Pass",4));
    }
    Practice bad;
    bad.begin(Practice::Parallel,395,62,1,0,1);
    for(int i=0;i<30;i++)bad.update(.1,395,62,1,0,-4,0,false,0);
    ++contacts();
    for(int i=0;i<20;i++)bad.update(.1,395,59.7,1,0,0,1,false,0);
    assert(!bad.running&&strstr(bad.result,"Contact")&&strstr(bad.result,"Retry"));
    puts("PASS rules, transmission, cancel, road relief, slip, practice");
}
