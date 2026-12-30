#include "Practice.h"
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
        overlap|=nx>=-3.16f&&x<=3.16f&&nz>=-3.16f&&z<=3.16f;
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
    Observation o;
    o.look(0,105,4,true);
    assert(o.check(1,1,4)==Evidence::Contradicted&&o.check(1,-1,4)==Evidence::Observed);
    assert(o.check(4,-1,4)==Evidence::Unknown&&o.check(1,-1,5)==Evidence::Unknown);
    o.look(1,-105,4,false);assert(o.check(1,1,4)==Evidence::Unknown);
    Review r;Snapshot s;
    for(int i=0;i<=600;i++){
        s.time=i*.05;
        if(i==460)r.note(s.time,4,"stop");
        r.record(s);
    }
    assert(r.at(13)->time==13&&r.at(28)->time==28&&r.at(30)->time<28.2);
    r.clear();assert(!r.at(2));
    assert(std::abs(Optics::horizontal(Optics::vertical(60,60,1.6f),1.6f)-53.13f)<.01f);
    for(unsigned i=421;i<681;i++){crossing(i,false);crossing(i,true);}
    puts("PASS 260 seeded perpendicular conflicts, paired safe/unsafe paths, reverse parking, view expiry, replay and FOV");
}
