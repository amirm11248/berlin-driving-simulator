#pragma once
#include "City.h"
namespace School {
inline bool motorway(){static bool enabled=std::getenv("SCHULE_AUTOBAHN");return enabled;}
inline void autobahn(Ogre::SceneManager* scene,const RoR::TerrainPtr& land,V player,V heading,V velocity,float dt){
    constexpr float mid=4096, lane=3.65f;
    struct Car{float x=0,z=0,speed=0,target=0;int dir=0;bool left=false;float cooldown=0;};
    static Car cars[48];
    static unsigned sequence=7;
    static float elapsed=0;
    if(!scene->hasManualObject("A10")){
        surface("A10");
        for(int start=0;start<8192;start+=256){
            auto mesh=scene->createManualObject();
            mesh->begin("A10");
            District b(mesh,land);
            if(!start)b.start(scene,true);else b.cells=scene;
            for(float sign:{-1.f,1.f}){
                b.box({float(start),0,mid+sign*.8f-.18f},256,.86f,.36f,b.kerb,true);
                b.box({float(start),.4f,mid+sign*11.85f},256,.32f,.16f,b.kerb,true);
                b.face({float(start),.012f,mid+(sign>0?12.f:-132.f)},b.x*256,b.z*120,C(.17,.29,.12));
                for(float edge:{1.35f,8.65f})
                    b.face({float(start),.025f,mid+sign*edge-.08f},b.x*256,b.z*.16f,b.paint);
                for(int j=0;j<256;j+=16){
                    V p(start+j,.032f,mid+sign*5-.075f);
                    b.face(p,b.x*6,b.z*.15f,b.paint);
                    b.box(p+b.z*(sign*6.8f)-b.y*.032f,.13,1,.13,b.paint);
                    if(j%32==0)b.tree(p+b.z*(sign*(13+(start/256+j)%17)));
                }
            }
            if(start==0||start==7936)b.box({start==0?24.f:8166.f,0,mid-12},1,1,24,b.kerb,true);
            for(auto& material:b.tiles)for(auto& row:material)for(auto tile:row)if(tile)tile->end();
            mesh->end();
            scene->getRootSceneNode()->createChildSceneNode()->attachObject(mesh);
        }
    }
    elapsed+=dt;
    auto mesh=scene->hasManualObject("Autoverkehr")?scene->getManualObject("Autoverkehr"):nullptr;
    if(!mesh){
        mesh=scene->createManualObject("Autoverkehr");mesh->setDynamic(true);
        scene->getRootSceneNode()->createChildSceneNode()->attachObject(mesh);
        mesh->begin("A10");
    }else mesh->beginUpdate(0);
    District b(mesh,land);
    Nearby frame{};
    const int counts[]={10,22,40};
    float nearest=80,volume=0;
    V sound=V::ZERO;
    for(int i=0;i<48;i++){
        auto& car=cars[i];
        if(!car.dir||std::abs(car.x-player.x)>465||car.x<30||car.x>8160){
            bool fresh=!car.dir&&elapsed<1;
            car={};
            if(i>=counts[trafficDensity()])continue;
            int dir=(i%4<2?-1:1);
            bool fast=i%2;
            float z=mid+dir*(fast?3.175f:6.825f);
            for(int j=0;j<48;j++){
                sequence=sequence*1664525u+1013904223u;
                float delta=fresh?float(int(sequence%800)-400):-dir*(365.f+sequence%80);
                if(fresh&&i<2&&j==0)delta=dir*(fast?-60.f:93.f);
                float x=player.x+delta;
                if(x<35||x>8155||std::abs(delta)<45)continue;
                bool free=true;
                for(auto& o:cars)if(o.dir&&std::abs(o.z-z)<3&&std::abs(o.x-x)<39)free=false;
                if(!free)continue;
                float target=(fast?34.f:22.f)+(sequence%70)*.1f;
                car={x,z,target,target,dir,bool(fast),2};break;
            }
        }
        if(!car.dir)continue;
        float inner=mid+car.dir*3.175f,outer=mid+car.dir*6.825f;
        car.cooldown=std::max(0.f,car.cooldown-dt);
        bool impeded=false,clear=true;
        auto inspect=[&](float x,float z,float speed){
            float gap=(x-car.x)*car.dir;
            float closing=car.speed-speed;
            if(std::abs(z-outer)<2&&gap>0&&gap<36+std::max(0.f,closing)*3&&speed<car.target-1)
                impeded=true;
            if(std::abs(z-(car.left?outer:inner))<2.1f&&
               gap> -20+std::min(0.f,closing)*4&&gap<24+std::max(0.f,closing)*4)clear=false;
        };
        inspect(player.x,player.z,velocity.x*car.dir);
        for(auto& o:cars)if(o.dir==car.dir && &o!=&car)inspect(o.x,o.z,o.speed);
        if(car.cooldown==0&&clear&&impeded!=car.left){
            car.left=impeded;
            car.cooldown=5;
        }
        float shift=(car.left?inner:outer)-car.z;
        if(car.cooldown<4.2f)car.z+=clamp(shift,-dt*1.15f,dt*1.15f);
        float desired=car.target;
        auto follow=[&](float x,float z,float v){
            float gap=(x-car.x)*car.dir;
            if(gap>0&&std::abs(z-car.z)<2.05f)
                desired=std::min(desired,std::max(0.f,v+(gap-7-1.6f*car.speed)*.5f));
        };
        follow(player.x,player.z,velocity.x*car.dir);
        for(auto& o:cars)if(o.dir==car.dir)follow(o.x,o.z,o.speed);
        bool braking=desired<car.speed-1;
        car.speed+=clamp(desired-car.speed,-8*dt,2*dt);
        car.x+=car.dir*car.speed*dt;
        V pos(car.x,0,car.z),f(float(car.dir),0,0);
        b.car(pos,f,i,braking);
        if(std::abs(shift)>.05f&&std::fmod(elapsed,.72f)<.36f)
            b.indicator(pos,f,car.left);
        float dist=pos.distance(player);
        if(dist<nearest){nearest=dist;sound=pos;volume=.8f*clamp((80-dist)/50);}
        if(dist<25)frame.cars[frame.count++]={pos,f,car.speed,2.08f,.9f,i};
    }
    mesh->end();nearby()=frame;
    playTraffic(b,0,dt?volume:0,1.35f,sound.x,1,sound.z);
    float remaining=heading.x<0?player.x-25:8166-player.x;
    char label[96];
    snprintf(label,sizeof label,remaining<420?"Autobahn ends in %.0f m  -  Brake":"Autobahn    %.1f km",remaining<420?remaining:remaining/1000);
    ImGui::GetBackgroundDrawList()->AddText(ImGui::GetFont(),22,{24,30},IM_COL32_WHITE,label);
}
}
