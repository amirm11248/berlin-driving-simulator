#include "EncounterDrive.h"
#include <cassert>
#include <cstdio>
#include <vector>
#include <array>
using namespace School;
int main(int argc,char** argv){
    int failed=0;
    using Case=EncounterDrive;
    for(auto scene:{Case::Van,Case::Works,Case::Response}){
        int collisions=0,exposures=0,unavoidable=0,safeHits=0;
        for(unsigned seed=421;seed<501;seed++)for(bool safe:{false,true}){
            Case c;c.reset(scene,seed);
            float sign=scene==Case::Van?1:-1;
            float speed=scene==Case::Van?6.7f:scene==Case::Works?7.f:7.15f;
            Footprint ego{scene==Case::Van?330.f:scene==Case::Works?669.f:754.f,
                          scene==Case::Van?65.5f:scene==Case::Works?318.38f:958.5f,sign,0,2.27f,.89f,0,0};
            if(scene==Case::Van)assert(!c.sees(ego,c.actor,0));
            float start=ego.x;
            bool struckFixed=false;
            float dt=1.f/(seed%3==0?20:seed%3==1?30:60);
            std::vector<std::array<float,6>> trace;
            for(int i=0;i<20/dt;i++){
                bool stop=safe&&c.started&&!c.cleared;
                speed=std::max(0.f,std::min(7.f,speed+(stop?-3.2f:1.6f)*dt));
                ego.vx=speed*sign;
                // Pull around the obstruction only after waiting on the safe path.
                if(scene!=Case::Response&&(!safe||c.cleared)){
                    float target=scene==Case::Van?64.25f:321.5f;
                    ego.vz=std::max(-1.5f,std::min(1.5f,(target-ego.z)/dt));
                }
                float entry;
                if(scene==Case::Van)struckFixed|=ego.overlap(Case::van,dt,entry);
                if(scene==Case::Works)for(int k=0;k<6;k++){
                    Footprint barrier{606.155f+k*3,319.1f-std::min(k,3)*.65f,1,0,.155f,.2f,0,0};
                    struckFixed|=ego.overlap(barrier,dt,entry);
                }
                auto prior=c.actor;
                c.step(ego,dt);
                assert(std::hypot(prior.x-c.actor.x,prior.z-c.actor.z)<11*dt);
                trace.push_back({i*dt,ego.x,ego.z,c.actor.x,c.actor.z,c.speed()});
                ego.x+=ego.vx*dt;ego.z+=ego.vz*dt;
                if(std::abs(ego.x-start)>60)break;
            }
            if(c.firstMargin<0)unavoidable++;
            if(safe)safeHits+=c.contact;
            else {collisions+=c.contact;exposures+=c.exposed;}
            bool bad=safe?(struckFixed||c.firstMargin<0||c.contact||c.exposed||!c.cleared||std::abs(ego.x-start)<55):
                (!c.exposed||c.firstThreat<0);
            if(bad||c.firstVisible<0){
                if(!failed&&argc>1){
                    FILE* f=std::fopen(argv[1],"w");assert(f);
                    std::fprintf(f,"scene,seed,safe,t,x,z,actor_x,actor_z,actor_speed\n");
                    for(auto r:trace)std::fprintf(f,"%d,%u,%d,%f,%f,%f,%f,%f,%f\n",scene,seed,safe,r[0],r[1],r[2],r[3],r[4],r[5]);
                    std::fclose(f);
                }
                failed++;
            }
        }
        printf("Scene %d safe contacts %d unsafe exposures %d contacts %d negative first sight margins %d\n",scene,safeHits,exposures,collisions,unavoidable);
    }
    printf("240 paired district exercises, %d unexpected outcomes\n",failed);
    return failed?1:0;
}
