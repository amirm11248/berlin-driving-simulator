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
int main(){
    Silent sink;
    for(int density=0;density<3;density++){
        trafficDensity()=density;
        CityTraffic sim;
        V p(780,0,190.2);
        sim.reset(p,nullptr);
        int passes=0,minNear=99,contacts=0;
        for(int tick=0;tick<3600;tick++){
            float v=tick<450?0:5;
            p.x-=v/30;
            sim.update(sink,p,-V::UNIT_X,-V::UNIT_X*v,1.f/30,3.6f*v,320);
            int near=0;
            for(int i=0;i<sim.active;i++){
                auto& c=sim.cars[i];
                if(c.pos.distance(p)<150)near++;
                if(c.passing&&std::abs(c.pos.x-p.x)<.3f)passes++;
                if(tick<450&&std::abs(c.pos.z-p.z)<1.8f&&std::abs(c.pos.x-p.x)<4.2f)contacts++;
            }
            minNear=std::min(minNear,near);
            if(!tick)printf("density=%d cars=%d near=%d ",density,sim.active,near);
        }
        printf("minNear=%d passingFrames=%d stationaryContacts=%d\n",minNear,passes,contacts);
        assert(minNear>0&&!contacts&&passes>0);
    }
}
