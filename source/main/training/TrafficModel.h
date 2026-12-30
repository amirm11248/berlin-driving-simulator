#pragma once
#include "School.h"
#include "Traffic.h"
#include "Conflict.h"
#include "EncounterDrive.h"
#include "Rules.h"
#include <vector>
#include <ctime>
#include <cstdio>
#include <cstdlib>
namespace School {
using V=Ogre::Vector3;
struct Signal{
    V p;
    float offset;
};
static const Signal lights[]={{{704,0,192},31},{{448,0,192},8},{{192,0,448},17},{{832,0,576},23},{{576,0,576},0}};
inline const Signal* signalAt(V p){
    for(auto& s:lights)if(s.p.squaredDistance(p)<1)return &s;
    return nullptr;
}
struct Walker{
    V middle,dir;
    float offset,progress=0;
    bool controlled,back=false,active=false;
    Walker(V m,V d,float o,bool c):middle(m),dir(d),offset(o),controlled(c){}
    V position()const{return middle+dir*((back?-1:1)*(progress-5.3f));}
    void step(float time,float dt,V player,V velocity,bool clear){
        float t=time+offset;
        bool start=controlled?walking(t)&&std::fmod(t,44.f)<33.f:std::fmod(t,21.f)<1.f;
        V delta=player-middle;
        bool unsafe=delta.squaredLength()<18||(delta+velocity*.9f).squaredLength()<17;
        if(!active&&start&&clear&&!unsafe)active=true;
        if(active&&!unsafe){
            progress+=1.46f*dt;
            if(progress>=10.6f){progress=0;back=!back;active=false;}
        }
    }

};

inline int& trafficDensity(){static int level=1;return level;}
struct Driver{
    bool local=false,passing=false;
    float west=0,east=0,north=0,south=0,offset=0;
    float distance=0,speed=0;
    bool amberStop=false,shortRoute=false;
    int trips=0;
    float dwell=0;
    int served=-1;
    bool bus(int id)const{return id==0||id==3||id==7;}
    bool bike(int id)const{return id==5||id==9||id==14||id==17||id==20||id==26||id==29||id==33||id==41||id==44;}
    float half(int id)const{return bus(id)?4.5f:bike(id)?.9f:2.08f;}
    V pos,f;
    void locate(int id){
        bool cross=id>=12&&id<24;
        float west=cross?330:202,east=cross?694:822,north=cross?74:202,south=cross?950:822;
        if(id>=24){west=74;east=950;north=458;south=694;}
        if(id>=32){west=shortRoute?202:74;east=1206;north=74;south=1206;}
        if(local){west=this->west;east=this->east;north=this->north;south=this->south;}
        float rad=id%2?8.2f:11.8f,arc=rad*1.5707963f;
        float width=east-west,height=south-north,total=2*(width+height)+4*arc;
        // Change the next turn only on the common straight. Both routes
        // share the east tangent, so changing route cannot jump a vehicle.
        if(!local&&id>=32&&id%2==0&&distance>=total){
            distance-=total;
            shortRoute=((++trips+id/2)%3)!=0;
            width=east-(shortRoute?202.f:74.f);west=east-width;
            total=2*(width+height)+4*arc;
        }
        distance=std::fmod(distance,total);
        if(distance<0)distance+=total;
        float d=distance;
        int i=0;
        float span=width;
        while(i<3&&d>=span+arc){d-=span+arc;i++;span=i%2?height:width;}
        V a[]={V(east,0,north),V(west,0,north),V(west,0,south),V(east,0,south)};
        V dir[]={-V::UNIT_X,V::UNIT_Z,V::UNIT_X,-V::UNIT_Z};
        V u=dir[i],v=dir[(i+1)%4];
        if(d<span){pos=a[i]+u*d-v*rad;f=u;}
        else{
            float t=(d-span)/rad;
            f=u*std::cos(t)+v*std::sin(t);
            pos=a[(i+1)%4]+(u*std::sin(t)-v*std::cos(t))*rad;
        }
        if(id%2)f=-f;
        if((local||id>=32)&&i==0&&f.x>.9f){
            // Pass the double-parked van, returning smoothly on the far side.
            float t=clamp((23-std::abs(pos.x-369.5f))/16);
            pos.z-=1.65f*t*t*(3-2*t);
            f.z=(pos.x<369.5f?-1:1)*1.65f*6*t*(1-t)/16;
            f.normalise();
        }
        if(bike(id)&&d<span)pos+=f.crossProduct(V::UNIT_Y)*(.68f*clamp(std::min(d,span-d)/8));
        if(local?(i==0&&(north==458||north==714)):(id>=24&&id<32&&(i==0||i==2)))for(float cx:{448.f,704.f}){
            float delta=pos.x-cx;
            if(std::abs(delta)>=19)continue;
            float k=.165347f;
            float sign=f.x;
            pos.z+=sign*4.25f*(1+std::cos(k*delta));
            f.z=-sign*4.25f*k*std::sin(k*delta)*f.x;
            f.normalise();
        }
        if(local?(i==1&&(west==458||west==714)):(cross&&i==3))for(float cz:{448.f,704.f}){
            float delta=pos.z-cz;
            if(std::abs(delta)>=19)continue;
            float k=.165347f;
            float sign=id%2?-1.f:1.f;
            pos.x+=sign*4.25f*(1+std::cos(k*delta));
            f.x=-sign*4.25f*k*std::sin(k*delta)*f.z;
            f.normalise();
        }
    }
};

// Publish the same moving actor to drawing, contact and review. Dedicated
// exercises run separately from free traffic so the initial gap is repeatable.
inline void updateEncounter(EncounterDrive& e,V player,V heading,V velocity,float dt){
    Footprint ego{player.x,player.z,heading.x,heading.z,2.27f,.89f,velocity.x,velocity.z};
    e.step(ego,dt);
    const auto& a=e.actor;
    Nearby frame{};
    Obstacle target{{a.x,0,a.z},{a.fx,0,a.fz},e.speed(),a.length,a.width,200+int(e.kind)};
    frame.visibleArea[frame.recorded++]=target;
    if(e.kind==EncounterDrive::Van){
        auto v=EncounterDrive::van;
        frame.visibleArea[frame.recorded++]={{v.x,0,v.z},V::UNIT_X,0,v.length,v.width,204};
    }else if(target.center.squaredDistance(player)<100)frame.cars[frame.count++]=target;
    float t;
    if(ego.overlap(a,1.5f,t))frame.ttc=t;
    frame.conflictId=target.id;
    frame.braking=e.seenFor>=e.delay&&e.speed()>.1f;
    nearby()=frame;
}

struct CityTraffic {
    static constexpr int count=48;
    Driver cars[count];
    float clock=0;
    std::vector<Walker> walkers;
    float location[2]={128,1152},direction[2]={1,-1},wait[2]={2,2},rate[2]={0,0};
    int next[2]={256,1024};
    bool checked=false,tracking=false,schoolTime=false;
    V entry=V::ZERO;
    int minute=-1;
    TrafficGrid grid;
    bool indexed=false,audit=false;
    int red=0,overlap=0;
    void reset(V player,const char* seed,bool legacy=false){
        *this=CityTraffic{};
        indexed=std::getenv("SCHULE_GRID")!=nullptr;
        clock=0;walkers.clear();
        for(auto& sig:lights){
            walkers.emplace_back(sig.p+V(7.25f,0,0),V::UNIT_Z,sig.offset,true);
            walkers.emplace_back(sig.p+V(0,0,7.25f),V::UNIT_X,sig.offset,true);
        }
        for(float road:{320.f,832.f})for(int n=0;n<9;n++){
            float s=80.6f+n*128;
            walkers.emplace_back(V(s,0,road),V::UNIT_Z,n*3,false);
            walkers.emplace_back(V(road,0,s),V::UNIT_X,n*2,false);
        }
        for(int i=0;i<count;i++){
            cars[i]=Driver();
            cars[i].shortRoute=i==32||i==34;
            cars[i].distance=i<12?75+i*209:i<24?46+(i-12)*214:i<32?112+(i-24)*280:51+(i-32)*285;
            if(seed&&legacy)cars[i].distance+=(std::strtoul(seed,nullptr,10)*2654435761u+i*97u)%31;
            else if(seed){
                uint32_t stream=uint32_t(std::strtoul(seed,nullptr,10))+i*0x9e3779b9u;
                stream^=stream>>16;stream*=0x7feb352du;stream^=stream>>15;
                cars[i].distance+=float(stream%3100)*.01f;
            }
            cars[i].speed=0;
            cars[i].locate(i);
            // Test spawns and alternate starts can coincide with a bus.
            // Find a clear section before publishing any collision volumes.
            for(int attempt=0;attempt<48;++attempt){
                auto& car=cars[i];
                bool occupied=car.pos.distance(player)<car.half(i)+5;
                for(auto& sig:lights)occupied|=car.pos.distance(sig.p)<19;
                for(int j=0;j<i;++j){
                    auto d=car.pos-cars[j].pos;
                    if(std::abs(d.dotProduct(car.f))<car.half(i)+cars[j].half(j)+1&&
                       std::abs(d.dotProduct(car.f.crossProduct(V::UNIT_Y)))<2.6f)occupied=true;
                }
                if(!occupied)break;
                car.distance+=32;
                car.locate(i);
            }
        }
    }

#include "LocalTraffic.inc"
    template<typename Batch>
    void update(Batch& batch,V player,V heading,V velocity,float dt,float measuredSpeed,float drawDistance){
        static const bool test=std::getenv("SCHULE_TRAFFIC_TEST")&&std::getenv("SCHULE_TEST");

        const int steps=test&&!checked?5400:1;
        if(steps>1)dt=1.f/30;
        int stops=0,starts=0,crossings=0,priority=0,pedStops=0,rounds=0;
        for(int tick=0;tick<steps;tick++){
        bool draw=tick==steps-1;
        Nearby snapshot{};
        float nearest[2]={75,110};
        V soundAt[2]={V::ZERO,V::ZERO};
        float soundSpeed[2]={};
        auto listen=[&](int i,V p,float rate){
            float distance=player.distance(p);
            if(draw&&distance<nearest[i]){nearest[i]=distance;soundAt[i]=p;soundSpeed[i]=rate;}
        };
        clock+=dt;
        if(draw)signals(batch,clock);
        auto& monitor=rules();
        V nose=player+heading*2;
        nose.y=0;
        bool vertical=std::abs(heading.z)>std::abs(heading.x);
        V axis=vertical?V::UNIT_Z:V::UNIT_X;
        if(axis.dotProduct(heading)<0)axis=-axis;
        int col=std::lround((nose.x-64)/128),row=std::lround((nose.z-64)/128);
        V junction(64+128*col,0,64+128*row);
        float gap=(junction-nose).dotProduct(axis);
        int road=vertical?col:row;
        float kmh=std::abs(measuredSpeed);
        if(steps>1||clock<.6f)kmh=0;
        bool street=std::abs((junction-nose).dotProduct(axis.crossProduct(V::UNIT_Y)))<5.8f;
        if(dt>0&&clock>.6f){
            if(int(clock/60)!=minute){
                minute=int(clock/60);
                auto now=std::time(nullptr);
                std::tm local={};localtime_r(&now,&local);
                schoolTime=local.tm_wday>=1&&local.tm_wday<=5&&local.tm_hour>=7&&local.tm_hour<17;
            }
            bool timed=schoolTime&&street&&!vertical&&row==6&&nose.x>=593&&nose.x<=687;
            bool slow=street&&!vertical&&row==2&&nose.x>=337&&nose.x<=431;
            monitor.advance(dt,kmh,slow?7:(timed||(street&&(road==0||road==7||road==9)))?30:50);
            auto sig=signalAt(junction);
            auto phase=sig?light(clock+sig->offset,vertical):Phase::Green;
            int block=row-(axis.z>0);
            monitor.line(street?1000*col+10*row+(vertical?2:0)+(axis.x+axis.z>0):-1,gap-10,kmh,
                street&&vertical&&col==7&&block>=0&&block%2,street&&(phase==Phase::Red||phase==Phase::Ready),
                !vertical&&col==5&&row==1&&phase==Phase::Red);
            if(!monitor.arrowPending)tracking=false;
            else{
                if(!tracking){entry=axis;tracking=true;}
                V delta=nose-V(704,0,192);
                float right=delta.dotProduct(entry.crossProduct(V::UNIT_Y));
                bool unsafe=false;
                for(auto& w:walkers)if(w.active&&w.position().distance(nose)<4)unsafe=true;
                for(auto& car:cars)if(car.pos.distance(nose)<4||(car.pos+car.f*car.speed*.8f).distance(nose)<3)unsafe=true;
                if(unsafe||right>8||right<-4||delta.dotProduct(entry)>5||delta.length()>14)
                    monitor.turn(right>8,unsafe);
            }
            if(!vertical&&row==7&&street&&nose.x>448&&nose.x<576&&velocity.x<-.6f)
                monitor.warn("No entry - one-way street");
            if(row==9&&!vertical&&street&&kmh<.2f&&std::abs(nose.z-1216)>3&&std::abs(gap)<88&&std::abs(gap)>16)
                monitor.warn("No stopping along this kerb");
        }
        // Two independent double-ended trams on parallel tracks.
        for(int id=0;id<2;id++){
            float& x=location[id];
            float& dir=direction[id];
            V f=V::UNIT_X*dir,p(x,0,1088+(id? -1.75f:1.75f));
            float distance=std::abs(next[id]-x);
            float target=wait[id]>0?0:approach(10,distance);
            if(std::abs(player.z-p.z)<2.35f&&(player.x-x)*dir>0)
                target=approach(target,(player.x-x)*dir-10);
            wait[id]=std::max(0.f,wait[id]-dt);
            rate[id]+=clamp(target-rate[id],-4*dt,1.3f*dt);
            x+=dir*std::min(distance,dt*rate[id]);
            if(distance<.08f){
                if(next[id]==1152||next[id]==128)dir=-dir;
                next[id]+=int(dir)*128;wait[id]=5;rate[id]=0;
            }
            if(draw){
                listen(1,p,rate[id]);
                batch.transit(p,f,true,target<rate[id],false);
                if(wait[id]>0){
                    for(int k=0;k<2;k++){
                        float t=clamp((5-wait[id]-k*2)/2);
                        if(k==1&&t==1)continue;
                        V side=V::UNIT_Z*(id?-1.f:1.f);
                        V foot=p+f*(k?4.8f:-4.8f)+side*(1.35f+3.1f*(k?1-t:t));
                        Walker person(foot+side*5.3f,side,0,false);
                        person.progress=t*3.1f;person.middle-=side*person.progress;drawWalker(person,batch,k);
                    }
                }
            }
            if(dt>0&&vertical&&kmh>2&&std::abs(nose.z-p.z)<2.5f&&
               (nose.x-x)*dir>0&&(nose.x-x)*dir<7+rate[id]*1.3f&&rate[id]>1)
                monitor.warn("Tram crossing - keep the tracks clear");
            if(p.squaredDistance(player)<400)snapshot.cars[snapshot.count++]={p,f,rate[id],7,1.22f,50+id};
            if(draw&&p.squaredDistance(player)<1600)snapshot.visibleArea[snapshot.recorded++]={p,f,rate[id],7,1.22f,50+id};
        }
        for(unsigned i=0;i<walkers.size();i++){
            auto& w=walkers[i];
            bool clear=true;
            for(auto& car:cars){
                auto d=w.middle-car.pos;
                float ahead=d.dotProduct(car.f);
                if(std::abs(w.dir.dotProduct(car.f))<.2f && std::abs(d.dotProduct(w.dir))<4 &&
                   ahead> -1-car.half(int(&car-cars)) && ahead<2+car.half(int(&car-cars))+car.speed*car.speed/8)clear=false;
            }
            bool active=w.active;
            w.step(clock,dt,player,velocity,clear);
            if(active&&!w.active)crossings++;
            if(draw&&w.position().squaredDistance(player)<drawDistance*drawDistance)drawWalker(w,batch,i);
            if(draw&&w.active&&w.position().squaredDistance(player)<225){
                auto pos=w.position();
                auto motion=w.dir*(w.back?-1.46f:1.46f);
                if(snapshot.recorded<16)snapshot.visibleArea[snapshot.recorded++]={pos,w.dir,1.46f,.3f,.3f,100+int(i)};
                Footprint ego{player.x,player.z,heading.x,heading.z,2.27f,.89f,velocity.x,velocity.z};
                Footprint other{pos.x,pos.z,w.dir.x,w.dir.z,.3f,.3f,motion.x,motion.z};
                float first;
                if(ego.overlap(other,1.5f,first)&&first<snapshot.ttc){
                    snapshot.ttc=first;snapshot.conflictId=100+int(i);
                }
            }
            if(dt>0&&w.active&&kmh>1&&nose.squaredDistance(w.position())<5)
                monitor.warn("Give pedestrians room to cross");
        }
        const bool local=!std::getenv("SCHULE_TEST")&&!audit;
        if(local)populate(player,heading);
        int n=local?active:count;
        if(indexed){
            grid={};
            for(int j=0;j<n;j++)grid.add(cars[j].pos.x,cars[j].pos.z,j);
        }
        Driver previous[count];
        std::copy(cars,cars+n,previous);
        for(int i=0;i<n;i++){
            Driver& car=cars[i];
            if(local&&!car.local)continue;
            float want=i>=32?6.9f:4.5f+i%4*1.6f;
            bool bus=car.bus(i),bike=car.bike(i);
            float half=car.half(i);
            if(local&&!bike&&!bus){
                auto right=car.f.crossProduct(V::UNIT_Y);
                V delta=player-car.pos;
                float gap=delta.dotProduct(car.f), lateral=delta.dotProduct(right);
                bool vertical=std::abs(car.f.z)>.9f;
                int street=std::lround(((vertical?car.pos.x:car.pos.z)-64)/128);
                want=street==0||street==7||street==9?8.f:10.f+.85f*(i%5);
                if(!vertical&&street==2&&car.pos.x>310&&car.pos.x<438)want=1.9f;
                float coordinate=vertical?car.pos.z:car.pos.x;
                float next=64-std::remainder(coordinate-128,128.f)*(vertical?car.f.z:car.f.x);
                float gain=want-velocity.dotProduct(car.f);
                float need=want*(gap+11)/std::max(1.f,gain)+16;
                bool clear=street!=4&&street!=0&&street!=7&&street!=9&&
                    heading.dotProduct(car.f)>.97f&&std::abs(lateral)<1.1f&&
                    gap>10&&gap<26&&gain>5&&next>need&&next<110&&
                    std::abs(car.f.x*car.f.z)<.01f;
                if(clear)for(int j=0;j<n;j++)if(j!=i){
                    V d=previous[j].pos-car.pos;
                    float a=d.dotProduct(car.f);
                    if(a>-9&&a<(previous[j].f.dotProduct(car.f)<0?need*2.2f:gap+16)&&std::abs(d.dotProduct(right))<5){clear=false;break;}
                }
                if(clear)car.passing=true;
                if(gap< -10||heading.dotProduct(car.f)<.8f||gap>35||next<15)car.passing=false;
                car.offset+=clamp((car.passing?3.25f:0.f)-car.offset,-1.65f*dt,1.65f*dt);
            }
            if(bike)want=3.9f;
            if(bus&&std::abs(car.pos.z-192)<3&&std::abs(car.f.x)>.99f){
                int stopId=std::lround(car.pos.x/128);
                float left=(stopId*128-car.pos.x)*car.f.x;
                if(stopId!=car.served&&left>=0&&left<36){
                    want=approach(want,left);
                    if(left<.15f){car.served=stopId;car.dwell=6;}
                }
            }
            if(car.dwell>0){
                car.dwell=std::max(0.f,car.dwell-dt);want=0;
                if(dt>0&&kmh>7&&std::abs(player.x-car.pos.x)<5&&std::abs(player.z-car.pos.z)<6)
                    monitor.warn("Bus with hazards - pass at walking speed");
            }
            auto follow=[&](V other,float length){
                V d=other-car.pos;
                float along=d.dotProduct(car.f);
                if(along>0&&std::abs(d.dotProduct(car.f.crossProduct(V::UNIT_Y)))<2.1f)
                    want=std::min(want,std::max(0.f,(along-half-length-1.84f)*.52f));
            };
            // Wait for oncoming traffic before swinging out past the van.
            if((local||i>=32)&&car.f.x>.9f&&car.pos.z<68&&car.pos.x>310&&car.pos.x<347){
                auto approaching=[&](V p,V v){
                    return p.x>345&&p.x<398+std::max(0.f,-v.x)*4&&p.z>60&&p.z<65&&v.x<.1f;
                };
                bool busy=approaching(player,velocity);
                for(auto& other:previous)busy|=approaching(other.pos,other.f*other.speed);
                if(busy)want=approach(want,346-car.pos.x);
            }
            if(!car.passing||car.offset<1.6f)follow(player,2.1f);
            for(int j=0;j<n;j++)if(j!=i)follow(previous[j].pos,previous[j].half(j));
            auto right=car.f.crossProduct(V::UNIT_Y);
            for(auto& w:walkers){
                if(!w.active)continue;
                V d=w.middle-car.pos;
                float ahead=d.dotProduct(car.f);
                if(ahead>0&&ahead<32&&std::abs(d.dotProduct(right))<4&&std::abs(w.dir.dotProduct(right))>.9f)
                    {want=approach(want,ahead-3-half);pedStops++;}
            }
            V node(64+128*std::round((car.pos.x-64)/128),0,64+128*std::round((car.pos.z-64)/128));
            V delta=node-car.pos;
            float along=delta.dotProduct(car.f);
            bool circle=(node.x==448||node.x==704)&&(node.z==448||node.z==704);
            if(circle&&delta.length()<32)want=std::min(want,4.2f);
            float stop=(circle?18.7f:12.6f)+half-2.08f;
            if(along>=stop-.1f&&along<38){
                auto signal=signalAt(node);
                bool wait=false;
                if(signal){
                    Phase phase=light(clock+signal->offset,std::abs(car.f.z)>.7f);
                    if(phase==Phase::Amber){
                        car.amberStop=car.amberStop||car.speed<2||mustStop(phase,along-stop,car.speed);
                        wait=car.amberStop;
                    }else{
                        car.amberStop=false;
                        wait=phase!=Phase::Green;
                    }
                }
                auto yield=[&](V pos,V facing,V movement){
                    V d=pos-node;
                    if(d.squaredLength()>1156)return;
                    float side=d.dotProduct(right);
                    if(circle){
                        if(d.length()<14&&side<0&&d.dotProduct(car.f)<5){wait=true;rounds++;}
                        return;
                    }
                    if(std::abs(facing.dotProduct(car.f))>.75f)return;
                    if(conflict(d.dotProduct(car.f),side,-movement.dotProduct(right),along/std::max(3.f,car.speed),signal!=nullptr,false)){wait=true;priority++;}
                };
                yield(player,heading,velocity);
                auto candidates=indexed?grid.nearby(node.x,node.z,34):~uint64_t(0);
                for(int j=0;j<n;j++)if(j!=i&&(candidates&(uint64_t(1)<<j))){
                    auto& other=previous[j];
                    yield(other.pos,other.f,other.f*other.speed);
                }
                if(wait)want=approach(want,along-stop);
            }
            // A spawn or a changing gap can put us beyond the usual stop
            // line. Keep checking crossing traffic until the tail clears.
            if(along<stop&&along> -half-3&&!circle){
                for(int j=0;j<n;++j){
                    auto& other=previous[j];
                    if(i==j||std::abs(car.f.dotProduct(other.f))>.2f)continue;
                    V d=other.pos-car.pos;
                    float gap=d.dotProduct(car.f)-half-(other.bus(j)?1.22f:other.bike(j)?.35f:.9f);
                    float side=d.dotProduct(right);
                    float toward=-other.f.dotProduct(right)*other.speed;
                    float width=other.half(j)+(bus?1.22f:bike?.35f:.9f);
                    if(gap<0||std::abs(side)>24)continue;
                    bool occupied=std::abs(side)<width+.3f;
                    if(!occupied&&(side<0||toward<=0||side-width>toward*(1.8f+gap/std::max(2.f,car.speed))))continue;
                    float margin=std::max(0.f,gap-.6f);
                    want=std::min(want,std::min(margin*2,std::sqrt(6.f*margin)));
                }
            }
            bool braking=want<car.speed;
            car.speed+=clamp(want-car.speed,-5.f*dt,1.5f*dt);
            if(car.pos.squaredDistance(player)<19 && std::abs((player-car.pos).dotProduct(right))<2.1f && (player-car.pos).dotProduct(car.f)>0)car.speed=0;
            car.distance+=(i%2?-1:1)*dt*car.speed;

            car.locate(i);
            if(local)car.pos-=car.f.crossProduct(V::UNIT_Y)*car.offset;
            if(draw&&car.pos.squaredDistance(player)<drawDistance*drawDistance){
                if(!bike)listen(0,car.pos,car.speed);
                if(bus)batch.transit(car.pos,car.f,false,braking,car.dwell>0&&std::fmod(clock,1.f)<.5f);
                else if(bike)batch.cyclist(car.pos,car.f,car.distance*2);
                else {
                    batch.car(car.pos,car.f,i,braking);
                    if((car.passing||car.offset>.05f)&&std::fmod(clock,.72f)<.36f)
                        batch.indicator(car.pos,car.f,car.passing);
                }
            }
            V rel=player-car.pos;
            if(dt>0&&bike&&heading.dotProduct(car.f)>.86f&&velocity.dotProduct(car.f)>car.speed+.4f&&
               std::abs(rel.dotProduct(car.f))<2.6f&&std::abs(rel.dotProduct(right))<2.75f)
                monitor.warn("Leave 1.5 m when passing a cyclist in town");
            if(dt>0&&street&&kmh>3&&gap>13&&gap<16&&(col==3||col==5)&&(row==3||row==5)){
                V d=car.pos-junction;
                if(d.length()<13&&d.dotProduct(axis.crossProduct(V::UNIT_Y))<0&&d.dotProduct(axis)<-3)
                    monitor.warn("Give way to traffic in the roundabout");
            }
            if(dt>0&&street&&gap>3&&gap<6&&kmh>3&&!signalAt(junction)&&
               std::abs(axis.dotProduct(car.f))<.2f&&!(col==7&&!vertical)&&!((col==3||col==5)&&(row==3||row==5))){
                auto d=car.pos-junction;
                V r=axis.crossProduct(V::UNIT_Y);
                if(vertical&&col==7&&d.dotProduct(r)<0)r=-r;
                if(conflict(d.dotProduct(axis),d.dotProduct(r),-car.speed*car.f.dotProduct(r),gap*3.6f/kmh,false,false))
                    monitor.warn("Give way to conflicting traffic");
            }
            if(steps>1||audit){
                auto signal=signalAt(node);
                if(signal){
                    auto phase=light(clock+signal->offset,std::abs(car.f.z)>.7f);
                    if(phase==Phase::Red&&along>stop-1&&along<stop+1&&car.speed<.1f)stops++;
                    if(along>=10+half&&(node-car.pos).dotProduct(car.f)<10+half){
                        if(phase==Phase::Red||phase==Phase::Ready){
                            fprintf(stderr,"RED car=%d t=%.2f phase=%.2f along=%.2f speed=%.2f\n",i,clock,std::fmod(clock+signal->offset,44.f),along,car.speed);
                            red++;
                        }
                        if(phase==Phase::Green)starts++;
                    }
                }
                for(auto& w:walkers){
                    auto d=w.position()-car.pos;
                    if(std::abs(d.dotProduct(car.f))<half&&std::abs(d.dotProduct(right))<(bus?1.22f:bike?.35f:.9f))overlap++;
                }
            }
            if(draw&&car.pos.squaredDistance(player)<1600){
                if(snapshot.recorded<64)snapshot.visibleArea[snapshot.recorded++]={car.pos,car.f,car.speed,half,bike?.35f:bus?1.22f:.9f,i};
                Footprint ego{player.x,player.z,heading.x,heading.z,2.27f,.89f,velocity.x,velocity.z};
                Footprint other{car.pos.x,car.pos.z,car.f.x,car.f.z,half,bike?.35f:bus?1.22f:.9f,
                                car.f.x*car.speed,car.f.z*car.speed};
                float first;
                if(ego.overlap(other,1.5f,first)&&first<snapshot.ttc){
                    snapshot.ttc=first;snapshot.conflictId=i;snapshot.cyclist=bike;
                    snapshot.braking=dt>0&&previous[i].speed-car.speed>3.f*dt;
                }
            }
            if(car.pos.squaredDistance(player)<100 && snapshot.count<50)
                snapshot.cars[snapshot.count++]={car.pos,car.f,car.speed,half,bike?.35f:bus?1.22f:.9f,i};
        }
        if(draw){
            if(auto sig=signalAt(junction))snapshot.phase=int(light(clock+sig->offset,vertical));
            nearby()=snapshot;
            for(int i=0;i<2;i++){
                auto p=soundAt[i];
                float gain=(dt>0&&!p.isZeroLength())?(.12f+.65f*clamp(soundSpeed[i]/10))*clamp(((i?110:75)-nearest[i])/15):0;
                playTraffic(batch,i,gain,.73f+soundSpeed[i]*.062f,p.x,p.y+1,p.z);
            }
        }
        }
        if(steps>1){
            fprintf(stderr,"TRAFFIC red=%d stopFrames=%d greens=%d crossings=%d yieldFrames=%d pedFrames=%d circleFrames=%d overlaps=%d\n",red,stops,starts,crossings,priority,pedStops,rounds,overlap);
            checked=true;
        }
    }
};
}
