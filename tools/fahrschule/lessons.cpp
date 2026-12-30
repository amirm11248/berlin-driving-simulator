#include "Practice.h"
#include "Conflict.h"
#include "MirrorGeometry.h"
#include "Junction.h"
#include <cassert>
#include <random>
using namespace School;
static void testParking(){
    for(bool reverse:{false,true}){
        Practice p;
        p.begin(Practice::BackBay,738,91,0,-1,0);
        for(int i=0;i<55;i++)p.update(.1,738,91+i*.1f,0,-1,reverse?-3.6:3.6,0,180,0);
        p.update(.1,738,96.65,0,-1,reverse?1:-1,0,0,0);
        for(int i=0;i<20;i++)p.update(.1,738,96.65,0,-1,0,1,0,0);
        assert(!p.running&&(!std::strncmp(p.result,"Pass",4))==reverse);
    }
    assert(Practice::inBay(1007.75f,628.4f,0,-1));
    assert(!Practice::inBay(1005.25f,628.4f,0,-1));
    Practice wrong;
    wrong.begin(Practice::Bay,738,91,0,1,1);
    wrong.target=2;
    for(int i=0;i<56;i++)wrong.update(.1,738,91+i*.1f,0,1,3.6,0,0,0);
    for(int i=0;i<18;i++)wrong.update(.1,738,96.65,0,1,0,1,0,0);
    assert(wrong.sweptOutside&&!std::strncmp(wrong.result,"Retry",5));
    assert(!Practice::inBay(738.8f,96.65f,0,-1));
}
static void crossing(unsigned seed,bool unsafe){
    std::mt19937 rng(seed);
    float v=5+(rng()%60)*.1f, other=2+(rng()%70)*.1f;
    float reaction=(3+rng()%5)*.1f;
    float x=-v*4,z=-other*4;
    float firstSeen=-1,previous=v;
    bool overlap=false,escaped=false;
    Encounter event{Task(seed%13)};
    event.yield=true;
    event.enter=4-3/v;event.clear=4+3/v;
    event.otherEnter=4-3/other;event.otherClear=4+3/other;
    assert(event.exposed()&&event.review());
    for(int tick=0;tick<800;tick++){
        float t=tick*.02f;
        if(firstSeen<0&&t>=.4f+float(seed%8)*.1f)firstSeen=t;
        if(!unsafe&&firstSeen>=0&&t>=firstSeen+reaction){
            float target=z>4?8:approach(v,-x-5);
            v+=clamp(target-v,-.1f,.04f);
        }
        assert(std::abs(v-previous)<.101f);
        previous=v;
        // Exact swept interval for perpendicular axis-aligned footprints.
        float nx=x+v*.02f,nz=z+other*.02f;
        Footprint ego{x,0,1,0,2.27f,.89f,v,0};
        Footprint vehicle{0,z,0,1,2.27f,.89f,0,other};
        float first;
        overlap|=ego.overlap(vehicle,.02f,first);
        x=nx;z=nz;
        escaped|=x>6;
    }
    if(!escaped||overlap!=unsafe){
        fprintf(stderr,"seed=%u unsafe=%d x=%f z=%f\n",seed,unsafe,x,z);
        std::abort();
    }
}
int main(){
    testParking();
    for(int id=1;id<Drill::count;id++){
        Review r;
        Snapshot s{};s.fx=1;
        Drill drill;drill.begin(id,s);
        s.x=5;s.z=id==7?-1:0;
        s.fz=id==2?.4f:id==3?-.4f:0;
        s.signal=drill.side;
        drill.tick(s,r);
        assert(drill.stage==Drill::Commit&&!r.top[0].priority);
        s.hits=1;drill.tick(s,r);
        assert(drill.stage==Drill::Aborted&&r.top[0].priority==5);
        if(drill.side){
            r.clear();
            Snapshot start{};start.fx=1;
            drill.begin(id,start);
            s.hits=0;s.signal=-drill.side;
            drill.tick(s,r);
            assert(r.top[0].priority==2);
        }
    }
    TrafficGrid grid;
    for(int i=0;i<48;i++)grid.add(i*25,i*27,i);
    for(int x=0;x<1300;x+=3)for(int i=0;i<48;i++){
        if(std::abs(x-i*25)<=34)assert(grid.nearby(x,i*27,34)&(uint64_t(1)<<i));
    }
    Footprint fast{-10,0,1,0,2,1,100,0},still{0,0,0,1,2,1,0,0};
    float first;
    assert(fast.overlap(still,.2f,first)&&std::abs(first-.07f)<.0001f);
    assert(!fast.overlap(still,.05f,first));
    Observation o;
    o.look(0,105,4,true);
    assert(o.check(1,1,4)==Evidence::Contradicted&&o.check(1,-1,4)==Evidence::Observed);
    assert(o.check(4,-1,4)==Evidence::Unknown&&o.check(1,-1,5)==Evidence::Unknown);
    o.look(1,-105,4,false);assert(o.check(1,1,4)==Evidence::Unknown);
    Snapshot line;
    line.fx=1;line.hazard=7;
    assert(line.cameraSight(0,0,65)==Snapshot::Unknown);
    line.agents[line.count++]={0,10,1,0,.9f,.3f,7};
    assert(line.cameraSight(0,0,65)==Snapshot::Outside);
    line.yaw=-105;
    assert(line.cameraSight(0,0,65)==Snapshot::InView);
    line.agents[line.count++]={0,5,0,1,2.4f,1,8};
    assert(line.cameraSight(0,0,65)==Snapshot::Blocked);
    line.agents[1].x=4;
    assert(line.cameraSight(0,0,65)==Snapshot::InView);
    Review r;Snapshot s;
    for(int i=0;i<=600;i++){
        s.time=i*.05;
        if(i==460)r.note(s.time,4,"stop");
        r.record(s);
    }
    assert(r.at(13)->time==13&&r.at(28)->time==28&&r.at(30)->time<28.2);
    for(int i=601;i<=1800;i++){
        s.time=i*.05;
        r.record(s);
        if(i==1000)r.note(s.time,5,"collision");
        if(i==1500)r.note(s.time,2,"signal");
    }
    assert(r.at(40)->time==40&&r.at(55)->time==55);
    r.selected=1;assert(r.at(13)->time==13&&r.at(28)->time==28);
    r.selected=2;assert(r.at(65)->time==65&&r.at(80)->time==80);
    r.clear();assert(!r.at(2));
    assert(std::abs(Optics::horizontal(Optics::vertical(60,60,1.6f),1.6f)-53.13f)<.01f);
    for(unsigned i=421;i<681;i++){crossing(i,false);crossing(i,true);}
    puts("PASS 260 seeded perpendicular conflicts, paired safe/unsafe paths, reverse parking, view expiry, replay and FOV");
}
