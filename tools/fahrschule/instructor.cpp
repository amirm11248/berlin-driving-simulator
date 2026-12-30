#include "Instructor.h"
#include <cassert>
#include <cstdio>
using namespace School;
int main(){
    for(int hz:{30,60,120})for(int i=0;i<32;i++){
        if(i==29)continue; // No evidenced engine-driven steering pump.
        Instructor m;
        EvidenceFrame f;
        f.gear=2;f.running=f.key=true;f.rpm=1100;f.speed=30;f.pedals.gas=.12f;
        for(int k=0;k<6*hz;k++){f.time=double(k)/hz;m.update(f);}
        assert(!m.count);
        auto& c=f.pedals;
        switch(i){
            case 0:m.last.pedals.brake=.5;m.last.acc=-1;f.speed=3;f.running=false;break;
            case 1:f.running=false;f.speed=0;break;
            case 2:case 11:m.last.pedals.clutch=1;m.last.slip=-650;f.prior=i==11?3:1;f.torque=80;f.speed=34;break;
            case 3:f.speed=4;f.rpm=3400;f.slip=3000;f.torque=70;break;
            case 4:c.clutch=.3;f.slip=300;f.torque=40;break;
            case 5:f.grade=.08;f.speed=0;f.slip=800;f.torque=40;break;
            case 6:c.clutch=1;break;
            case 7:f.park=true;f.torque=40;break;
            case 8:case 15:c.gas=.6;f.torque=60;break;
            case 9:f.rpm=5400;break;
            case 10:case 12:case 16:f.rejected=1;f.reason=i==10?Transmission::Drag:i==12?Transmission::Direction:Transmission::Interrupted;break;
            case 13:f.speed=0;c.clutch=1;c.gas=.5;f.rpm=3500;break;
            case 14:f.gear=0;c.gas=.6;break;
            case 17:c.brake=.7;f.speed=25;break;
            case 18:f.pressure=.6;m.last.speed=.21;m.last.acc=-9;f.speed=.2;break;
            case 19:f.conflict=true;break;
            case 20:c.brake=.6;c.gas=.6;break;
            case 21:f.rotor=390;break;
            case 22:case 23:f.grade=.06;f.speed=-3;m.expired=i==23?1:0;break;
            case 24:f.key=f.running=false;f.speed=2;f.grade=.06;break;
            case 25:f.blocked=true;break;
            case 26:f.running=false;break;
            case 27:f.slipControl=true;break;
            case 28:f.hits=1;break;
            case 30:f.rpm=7200;f.torque=-60;break;
            case 31:f.hot=true;break;
        }
        for(int k=0;k<6*hz;k++){
            if(i==15)f.speed-=2.f/hz;
            f.time=6+double(k)/hz;
            m.update(f);
        }
        int matches=0;
        for(unsigned j=0;j<m.count;j++)matches+=m.events[j].cue==i;
        assert(m.count&&m.clips[0].size>30&&m.clips[0].size<=104);
        assert(m.clips[0].path[0].t<m.events[0].at.time&&m.clips[0].path[m.clips[0].size-1].t>m.events[0].at.time);
        if(matches!=1){printf("%s at %d Hz count %d\n",cues[i].id,hz,matches);return 1;}
        if(i<2||i==26){
            assert(m.stalls==1&&m.count==1);
            f.time=12;f.running=true;m.update(f);assert(m.recovery==6);
        }
    }
    puts("PASS instructor evidence, light cruise, stall recovery, deduplication at 30/60/120 Hz");
}
