#include "TrafficModel.h"
#include <cassert>
#include <string>
#include <fstream>
namespace School {
struct Silent {
    void transit(V,V,bool,bool,bool){}
    void cyclist(V,V,float){}
    void car(V,V,int,bool){}
    void indicator(V,V,bool){}
};
void drawWalker(const Walker&,Silent&,int){}
void signals(Silent&,float){}
void playTraffic(Silent&,int,float,float,float,float,float){}
}
using namespace School;
int main(int argc,char** argv){
    for(auto scene:{EncounterDrive::Van,EncounterDrive::Works,EncounterDrive::Response}){
        EncounterDrive e;e.reset(scene,421);
        V p=scene==EncounterDrive::Van?V(348,0,65.5f):
            scene==EncounterDrive::Works?V(649,0,318.38f):V(733,0,958.5f);
        auto f=scene==EncounterDrive::Van?V::UNIT_X:-V::UNIT_X;
        updateEncounter(e,p,f,V::ZERO,0);
        assert(!e.started&&!nearby().count&&nearby().conflictId==200+int(scene));
        auto initial=nearby().visibleArea[0].center;
        for(int i=0;i<600;i++)updateEncounter(e,p,f,V::ZERO,1.f/30);
        assert(e.started&&e.cleared&&!e.contact&&!e.exposed);
        e.reset(scene,421);
        updateEncounter(e,p,f,V::ZERO,0);
        assert(initial.distance(nearby().visibleArea[0].center)<.001f);
    }
    Silent sink;
    CityTraffic sim;
    V start(780,0,190.2);
    sim.reset(start,nullptr);
    sim.audit=true;
    for(int i=0;i<5400;i++)sim.update(sink,start,-V::UNIT_X,V::ZERO,1.f/30,0,320);
    printf("Stationary district: red %d overlaps %d\n",sim.red,sim.overlap);
    assert(!sim.red&&!sim.overlap);

    std::ofstream failures(argc>1?argv[1]:"/dev/null");
    for(bool legacy:{true,false}){
    int red=0,walk=0,stuck=0,contact=0,agent=0;
    for(int seed=421;seed<621;seed++){
        // Each approach ends before the stop line. Never drive through a
        // signal to exercise traffic. Vary initial location and speed.
        V positions[]={{780,0,190.2},{926,0,574},{190.3,0,388},{446.3,0,370},
                       {1086.35,0,1020},{408,0,62.5},{318.3,0,230},{780,0,318.5}};
        int route=seed%8;
        V p=positions[route],origin=p;
        V f=route==2||route==3||route==4||route==6?V::UNIT_Z:-V::UNIT_X;
        auto id=std::to_string(seed);
        sim.reset(p,id.c_str(),legacy);sim.audit=true;sim.indexed=false;
        CityTraffic indexed=sim;
        indexed.indexed=true;
        bool hit=false,pair=false;
        float speed=0;
        constexpr float dt=.05f;
        for(int tick=0;tick<160;tick++){
            float target=4+(seed%7)*.30f;
            for(auto& car:sim.cars){
                auto delta=car.pos-p;
                float gap=delta.dotProduct(f)-car.half(int(&car-sim.cars))-3;
                if(delta.dotProduct(f)>0&&std::abs(delta.dotProduct(f.crossProduct(V::UNIT_Y)))<2.2f)
                    target=approach(target,gap);
            }
            speed+=clamp(target-speed,-5*dt,2*dt);
            p+=f*(speed*dt);
            sim.update(sink,p,f,f*speed,dt,speed*3.6f,320);
            indexed.update(sink,p,f,f*speed,dt,speed*3.6f,320);
            Footprint ego{p.x,p.z,f.x,f.z,2.27f,.89f,f.x*speed,f.z*speed};
            auto body=[&](int i){
                auto& car=sim.cars[i];
                return Footprint{car.pos.x,car.pos.z,car.f.x,car.f.z,car.half(i),
                    car.bike(i)?.35f:car.bus(i)?1.22f:.9f,car.f.x*car.speed,car.f.z*car.speed};
            };
            for(int i=0;i<48;i++){
                auto& car=sim.cars[i];
                assert(car.pos.distance(indexed.cars[i].pos)<.0001f);
                float entry;
                auto vehicle=body(i);
                hit|=ego.overlap(vehicle,dt,entry);
                for(int j=0;j<i;j++)if(car.pos.squaredDistance(sim.cars[j].pos)<144)
                    if(!pair&&vehicle.overlap(body(j),dt,entry)){
                        pair=true;auto q=body(j);
                        fprintf(stderr,"pair %d tick %d id %d %d (%.2f %.2f) (%.2f %.2f) v %.1f %.1f %.1f %.1f\n",seed,tick,i,j,vehicle.x,vehicle.z,q.x,q.z,vehicle.vx,vehicle.vz,q.vx,q.vz);
                    }
            }
        }
        bool blocked=p.distance(origin)<3;
        red+=sim.red>0;walk+=sim.overlap>0;stuck+=blocked;contact+=hit;agent+=pair;
        if(hit||blocked||sim.red||sim.overlap||pair)
            failures<<legacy<<","<<seed<<","<<route<<","<<p.distance(origin)<<","<<hit<<","<<blocked<<","<<sim.red<<","<<sim.overlap<<","<<pair<<"\n";
    }
    printf("200 moving approaches: red %d pedestrian %d blocked %d ego %d agent %d\n",red,walk,stuck,contact,agent);
    assert(!red&&!walk&&!stuck&&!contact&&!agent);
    }
    puts("PASS indexed vs full-scan positions on 400 seeded moving district approaches");
}
