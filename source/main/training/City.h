#pragma once
#include "Scenery.h"
#include "Pacing.h"
#include <ctime>
#include "Traffic.h"
#include "Conflict.h"
#include "StreetAudio.h"
#include "Rules.h"
#include "Junction.h"
#include "Collisions.h"
namespace School {
using V=Ogre::Vector3;
using C=Ogre::ColourValue;
struct District{
    District(Ogre::ManualObject* m,const RoR::TerrainPtr& t):mesh(m),land(t){}
    Ogre::ManualObject* mesh;
    const RoR::TerrainPtr& land;
    C paint{.91,.89,.81},kerb{.65,.63,.57},glass{.17,.23,.27},dark{.075,.085,.09},green{.18,.34,.12};
    V x{1,0,0},z{0,0,1},y{0,1,0};
    void face(V a,V u,V v,C col){
        unsigned k=mesh->getCurrentVertexCount();
        for(V p:{a,a+u,a+u+v,a+v}){mesh->position(p);mesh->colour(col);}
        mesh->quad(k,k+1,k+2,k+3);
    }
    void solid(V a,V size){
        land->GetCollisions()->addCollisionBox(false,false,a,V::ZERO,V::ZERO,size,V::ZERO,"","","",false,V::ZERO);
    }
    void box(V a,float w,float h,float d,C col,bool hit=false){
        face(a,x*w,y*h,col*.81f);face(a+z*d,x*w,y*h,col);
        face(a,z*d,y*h,col*.68f);face(a+x*w,z*d,y*h,col*.89f);
        face(a+y*h,x*w,z*d,col*1.12f);
        if(hit)solid(a,{w,h,d});
    }
    Ogre::ManualObject* detail[5]={};
    Ogre::SceneManager* cells=nullptr;
    Ogre::ManualObject* tiles[5][5][5]={};
    void start(Ogre::SceneManager* scene,bool partition){
        if(partition)cells=scene;
        for(int i=0;i<5;i++){
            std::string name="Block"+std::to_string(i);
            auto pass=surface(name.c_str())->getTechnique(0)->getPass(0);
            if(!pass->getNumTextureUnitStates()){
                std::string ext=i>=3?"png":"jpg";
                std::ifstream in(std::string(std::getenv("HOME"))+"/RigsOfRods/Scenery/"+std::to_string(i)+"."+ext,std::ios::binary);
                Ogre::DataStreamPtr stream(new Ogre::FileStreamDataStream(&in,false));
                Ogre::Image image;image.load(stream,ext);
                pass->createTextureUnitState()->setTexture(Ogre::TextureManager::getSingleton().loadImage(name,"General",image));
                pass->setTextureFiltering(Ogre::TFO_TRILINEAR);
                if(i>=3)pass->setAlphaRejectSettings(Ogre::CMPF_GREATER,100);
            }
            if(cells)continue;
            detail[i]=scene->createManualObject(name);
            detail[i]->begin(name);
            scene->getRootSceneNode()->createChildSceneNode()->attachObject(detail[i]);
        }
    }
    void image(int id,V o,V u,V v,float left,float top,float w,float h,C tint){
        auto m=detail[id];
        if(cells){
            auto& tile=tiles[id][std::max(0,std::min(4,int(o.x/256)))][std::max(0,std::min(4,int(o.z/256)))];
            if(!tile){
                tile=cells->createManualObject();
                tile->begin("Block"+std::to_string(id));
                cells->getRootSceneNode()->createChildSceneNode()->attachObject(tile);
            }
            m=tile;
        }
        unsigned k=m->getCurrentVertexCount();
        for(int i=0;i<4;i++){
            float a=(i==1||i==2),b=i>=2;
            m->position(o+u*a+v*b);m->textureCoord(left+w*a,top+h*(1-b));
            m->colour(tint*(b?1.f:.74f));
        }
        m->quad(k,k+1,k+2,k+3);
    }
    void tree(V a){
        box(a-x*.14f-z*.14f,.28,4,.28,C(.23,.16,.11));
        float w=6.4f+std::fmod(a.x+a.z,3.f);
        for(float t:{0.f,1.0472f,2.0944f}){
            V u=(x*std::cos(t)+z*std::sin(t))*w;
            image(3,a-u*.5f,u,y*8.6f,.446f,0,.37f,.247f,paint);
        }
    }
    void building(V a,float w,float d,int seed){
        C walls[]={C(.74,.61,.48),C(.77,.74,.66),C(.51,.32,.25),C(.62,.67,.61),C(.79,.68,.51)};
        int floors=4+seed%3;
        float h=3.2f*floors+.8f;
        box(a,w,h,d,walls[seed%5],true);
        box(a+y*h-x*.22f-z*.22f,w+.44f,.56f,d+.44f,dark);
        for(int side=0;side<4;side++){
            V u=side%2?z:x,n=side%2?x:z;
            float span=side%2?d:w;
            V o=a+n*(side>=2?(side%2?w:d)+.02f:-.02f);
            face(o,u*span,y*3.1f,glass*.61f);
            face(o+y*3.1f,u*span,y*.35f,seed%2?C(.36,.14,.1):C(.1,.28,.26));
            for(int j=0;j<span/3;j++){
                V base=o+u*(.65f+j*3)+n*(side>=2?.04f:-.04f);
                face(base,u*.16f,y*3.1f,kerb);
            }
            int style=seed%7==0?2:seed%2;
            image(style,o+y*3.48f+n*(side>=2?.06f:-.06f),u*span,y*(h-3.48f),0,0,
              style==2?span/12:span/37,(floors-1)/(style==0?11.f:style==1?10.f:5.f),
              walls[seed%5]*(side%2?1.04f:1.23f));
        }
    }
    void car(V a,V f,int id,bool brake=false){
        V r=f.crossProduct(y);
        C colors[]={C(.48,.07,.045),C(.13,.21,.33),C(.74,.76,.76),C(.15,.16,.18),C(.84,.72,.44)};
        auto body=colors[id%5];
        auto block=[&](float l,float b,float w,float h,float depth,C c){
            V o=a+f*l+y*b-r*w*.5f;
            face(o,f*depth,y*h,c*.8f);face(o+r*w,f*depth,y*h,c);
            face(o,r*w,y*h,c*.78f);face(o+f*depth,r*w,y*h,c);
            face(o+y*h,r*w,f*depth,c*1.12f);
        };
        block(-2.16,.016,1.91,.01,4.32,dark);
        block(-2.08,.2,1.8,.59,4.16,body);
        block(-1.46,.79,1.64,.55,2.48,glass);
        face(a-f*1.94f-r*.83f+y*.79f,r*1.66f,f*.48f+y*.55f,glass);
        face(a+f*1.67f-r*.83f+y*.79f,r*1.66f,-f*.65f+y*.55f,glass);
        for(float s:{-.83f,.83f}){
            face(a+r*s-f*.36f+y*.79f,f*.1f,y*.55f,body);
            face(a+r*s-f*1.94f+y*.79f,f*.12f,f*.48f+y*.55f,body);
            face(a+r*s+f*1.56f+y*.79f,f*.11f,-f*.65f+y*.55f,body);
        }
        block(-1.46,1.34,1.66,.08,2.48,body);
        for(float s:{-.91f,.91f}){
            for(float q:{-1.31f,1.31f}){
                V c=a+r*s+f*q+y*.32f;
                for(int j=0;j<12;j++){
                    float t=j*.523599f;
                    V u=f*std::cos(t)+y*std::sin(t),v=f*std::cos(t+.523599f)+y*std::sin(t+.523599f);
                    auto k=mesh->getCurrentVertexCount();
                    for(V p:{c,c+u*.17f,c+v*.17f,c+u*.32f,c+v*.32f}){
                        mesh->position(p);mesh->colour((p-c).length()>.18f?dark:kerb);
                    }
                    mesh->triangle(k,k+1,k+2);mesh->quad(k+1,k+2,k+4,k+3);
                }
            }
            face(a+r*(s*.87f)-f*2.09f+y*.51f,r*(-s*.36f),y*.19f,C(brake?1:.64,.035,.01));
            face(a+r*(s*.87f)+f*2.09f+y*.48f,r*(-s*.37f),y*.18f,paint);
        }
        face(a-f*2.095f-r*.25f+y*.39f,r*.5f,y*.12f,paint);
    }
    void indicator(V a,V f,bool left){
        V side=f.crossProduct(y)*(left?-1.f:1.f);
        for(float end:{-2.11f,2.11f})
            face(a+f*end+side*.69f+y*.52f,side*.2f,y*.15f,C(1,.55,.02));
    }
    void circle(V center){
        for(int i=0;i<64;i++){
            float a=i*.09817477f,b=a+.09817477f;
            V u=x*std::cos(a)+z*std::sin(a),v=x*std::cos(b)+z*std::sin(b);
            face(center+u*7.8f,(v-u)*7.8f,y*.2f,kerb);
            unsigned k=mesh->getCurrentVertexCount();
            for(auto p:{center,center+u*7.8f,center+v*7.8f}){mesh->position(p+y*.2f);mesh->colour(green);}
            mesh->triangle(k,k+1,k+2);
        }
        for(int i=-7;i<=7;i++){
            float w=std::sqrt(60.f-i*i);
            solid(center-x*w+z*(i-.5f),{2*w,.2f,1});
        }
        tree(center);
        for(auto f:{x,-x,z,-z}){
            auto r=f.crossProduct(y);
            V o=center+f*16;
            for(int j=0;j<5;j++)face(o-r*(.2f+j*.67f)+y*.024f,-r*.4f,f*.42f,paint);
            box(o-x*.64f-z*.64f,1.28,.17,1.28,kerb,true);
            V pole=o-r*4.7f;

            auto tri=[&](float size,C col,float offset){
                unsigned k=mesh->getCurrentVertexCount();
                V m=pole+y*2.55f+f*offset;
                for(auto p:{m+r*size,m-r*size,m-y*(size*1.7f)}){mesh->position(p);mesh->colour(col);}
                mesh->triangle(k,k+1,k+2);
            };
            tri(.51,C(.84,.06,.04),.1);tri(.37,paint,.13);sign(pole,-f,14,1.17,.82);
        }
    }
    #include "DistrictDetails.inc"
    void build(Ogre::SceneManager* scene){
        garage();
        // Rough block paving and a shallow broken patch in the westbound lane.
        for(int i=0;i<140;i++)for(int j=0;j<24;j++)
            face({350+i*.3f,.011f,317+j*.25f},x*.291f,z*.241f,kerb*(.46f+.025f*((i*17+j*7)%7)));
        for(int i=0;i<24;i++){
            auto rim=[&](int n){return V(.72f*std::cos(n*.261799f),0,.44f*std::sin(n*.261799f));};
            V p(733.5f,.014f,190.95f);
            face(p+rim(i),rim(i+1)-rim(i),-rim(i)*.45f,dark);
        }
        // A delivery van and a taper of striped work barriers.
        box({367,.27f,66.1f},5,2.18,1.9,paint);
        solid({367,0,66.1f},{5,2.45f,1.9f});
        for(float end:{367.75f,371.15f})
            for(float edge:{66.07f,67.83f})box({end,0,edge},.61,.64,.20,dark);
        for(float edge:{66.15f,67.72f})box({366.97f,.61f,edge},.05,.34,.19,C(.9,.19,.025));
        box({366.98f,1.27f,66.32f},.03,.72,1.46,glass);
        box({371,.95f,66.06f},1.06,1.05,1.98,glass);
        for(int k=0;k<6;k++){
            V p(606+k*3,0,318.9f-std::min(k,3)*.65f);
            box(p,.31,.94,.4,paint,true);
            for(int j=0;j<3;j++)box(p+V(-.01f,.14f+j*.3f,-.01f),.33,.12,.42,C(.95,.12,.02));
        }
        sign({695,0,197.44f},x,20,3.55,.59);
        sign({713,0,186.56f},-x,20,3.55,.59);
        for(float side:{-1.f,1.f}){
            for(float rail:{-.72f,.72f})
                face({70,.039f,1088+side*1.75f+rail},x*1140,z*.09f,glass);
            box({70,5.5f,1088+side*1.75f},1140,.045,.045,dark);
            for(int i=0;i<9;i++){
                float h=128+i*128;
                box({h+1,0,1088+side*6},.12,5.8,.12,glass);
                face({h+1,5.54f,1088+side*6},-z*(side*4.6f),y*.08f,dark);
                sign({h,0,192+side*5.9f},x*side,6);
                sign({h,0,1088+side*5.9f},x*side,6);
                sign({h-64-side*4,0,1088-side*28},z*side,11);
            }
        }
        for(int i=0;i<9;i++)for(int j=0;j<9;j++){
            if(i==7&&j==4)continue;
            V a(64+i*128,0,64+j*128);
            bool lot=(i==5&&j==0)||(i==3&&j==3)||(i==1&&j==4);
            if(!lot){
                box(a+x*11+z*11,106,.13,106,kerb,true);
                for(int l=0;l<4;l++){
                    auto b=a+x*(15+25*l);
                    building(b+z*15,24.9,17,i+j+l);
                    building(b+z*96,24.9,17,i*3+j+l);
                    tree(b+z*12.7f);tree(b+z*115);
                }
                for(int l=0;l<2;l++){
                    building(a+x*15+z*(32+l*32),18,31.9,i+j+l);
                    building(a+x*95+z*(32+l*32),18,31.9,i+j+l+3);
                }
            }else{
                for(int row=0;row<4;row++)for(int k=0;k<=26;k++){
                    auto b=a+x*(30+k*2.65f)+z*(30+row*18);
                    bool angled=row==3;
                    face(b+y*.022f,x*.09f,angled?z*5.3f+x*2.15f:z*5.3f,paint);
                    if(angled)continue;
                    if(k<26&&(k+row)%3==0){
                        car(b+x*1.32f+z*2.65f,z,k+row);
                        solid(b+x*.42f+z*.55f,{1.8f,1.45f,4.2f});
                    }
                }
                building(a+x*19+z*12,90,13,i+j);
            }
        }
        // Close distant sight lines beyond the outer streets.
        for(int i=0;i<36;i++){
            float pos=46+i*33;
            for(float edge:{19.f,1242.f}){
                building({pos,0,edge},32.8f,18,i+1);
                building({edge,0,pos},18,32.8f,i+4);
            }
        }
        // Each camera can cull parked vehicles and kerbs one street at a time.
        auto core=mesh;
        for(int i=0;i<=9;i++)for(int j=0;j<9;j++)for(int turn:{0,1}){
            mesh=scene->createManualObject();
            mesh->setCastShadows(false);
            mesh->begin("Kiez");
            V u=turn?z:x,v=turn?x:z;
            V a=u*(64+j*128)+v*(64+i*128);
            float lane=i==4?4.1f:(!turn&&(i==1||i==8))?3.5f:(i==0||i==9||i==7)?3.f:3.25f;

            for(float side:{-1.f,1.f}){
                V f=u*side,r=f.crossProduct(y);
                V start=a+u*(side>0?0:128);
                int tile=i==0||i==7||i==9?16:1;
                if(!turn&&i==2&&j==2)tile=22;
                if(!turn&&i==6&&j==4)tile=23;
                sign(start+f*17+r*(lane+1),f,tile);
                if(tile==22||tile==23)sign(start+f*111+r*4,f,tile==22?27:19);
                if(!turn&&i==3&&j<5)sign(start+f*42+r*4,f,17+j%2);
                if(!turn&&i==5&&j<3)sign(start+f*33+r*4,f,j==0?21:j==1?24:25);
                if(i==2||i==6)sign(a+u*(side>0?13:20)+r*(lane+2),f,9);
                if(i==7&&turn){
                    sign(start+f*118+r*4,f,j%2?2:3);
                    if(j%2)face(start+f*118+y*.035f,r*3,f*.32f,paint);
                }
                if(!turn&&((j==6&&side>0)||(j==7&&side<0)))sign(start+f*116+r*4,f,7);
                if(!turn&&i==9)sign(start+f*36+r*4,f,8);
                if(!turn&&i==8)sign(start+f*104+r*4,f,12);
                if(!turn&&i==3)sign(start+f*94+r*4,f,10);
                if(!turn&&i==7&&j==3){
                    if(side<0)sign(start+f*6+r*4,f,4);
                    else sign(start+f*8+z*5,z,13);
                }
                if(!turn&&((i==1&&j==5)||(i==4&&j==3)||(i==5&&j==1)))sign(start+f*58+r*7,f,5);
            }
            if(i!=4)for(int k=21;k<108;k+=9)face(a+u*k+y*.032f,u*3,v*.13f,paint);
            for(float side:{-1.f,1.f}){
                V edge=a+v*(side*lane);
                face(edge+u*18+y*.023f,u*92,v*.12f,paint);
                int bi=turn?i-(side<0):j,bj=turn?j:i-(side<0);
                bool drive=(bi==7&&bj==4)||(bi==5&&bj==0)||(bi==3&&bj==3)||(bi==1&&bj==4);
                if(!drive){
                    float border=lane+2.42f;
                    V curb=a+u*12+v*(side>0?border:-10.99f);
                    float depth=11-border;
                    box(curb,turn?depth:104,.13f,turn?104:depth,kerb,true);
                    for(int t=14;t<116;t+=4)
                        face(a+u*t+v*(side*border)+y*.154f,u*.035f,v*(side*depth),kerb*.73f);
                }
                if((!turn&&(i==8||i==9))||(turn&&(i==7||i==8)&&j==4))continue;
                float bay=i==0||i==7?5.15f:6.4f;
                for(int k=0;k<14;k++){
                    auto b=edge+u*(22+k*bay);
                    if(!turn&&i==1&&j==5&&side<0)continue;
                    face(b+v*(side*.13f)+y*.024f,u*.09f,v*(side*2.27f),paint);
                    if((i+j+k)%3==1||k==13||((i==2||i==6)&&k==0)||(!turn&&i==1&&k>=5&&k<=8))continue;
                    V center=b+u*(bay*.5f)+v*(side*1.19f);
                    car(center,u*(turn?-side:side),i+j+k);
                    solid(center-u*2.1f-v*.91f,u*4.2f+v*1.82f+y*1.45f);
                }
            }
            V lamp=a+u*50+v*7;
            box(lamp,.13f,7,.13f,glass);
            face(lamp+y*7,-v*3,y*.12f,dark);
            box(lamp+y*6.86f-v*3,.55f,.15f,.7f,paint);
            if(i==4){
                auto b=a+u*20-v*.67f;
                box(b,turn?1.34f:88,.16f,turn?88:1.34f,green,true);
                for(int k=25;k<106;k+=20)tree(a+u*k);
            }
            if(i==2||i==6)for(int k=-5;k<=5;k++)
                face(a+u*15+v*(k*.63f)+y*.026f,u*3.2f,v*.35f,paint);
            mesh->end();
            scene->getRootSceneNode()->createChildSceneNode()->attachObject(mesh);
        }
        mesh=core;
        for(float a:{448.f,704.f})for(float b:{448.f,704.f})circle({a,0,b});
        for(int i=0;i<4;i++){
            V o[]={V(0,0,0),V(0,0,1231),V(0,0,0),V(1231,0,0)};
            box(o[i],i<2?1280:45,2,i<2?45:1280,kerb,true);
        }
    }
};
}
#include "TrafficModel.h"
namespace School {
inline void playTraffic(District&,int i,float gain,float pitch,float x,float y,float z){
    streetAudio().play(i,gain,pitch,x,y,z);
}
inline void lamp(District& b,V pos,V r,float radius,C col){
    for(int i=0;i<12;i++){
        unsigned k=b.mesh->getCurrentVertexCount();
        for(int j:{-1,i,i+1}){
            float a=j*.523599f;
            b.mesh->position(j<0?pos:pos+(r*std::cos(a)+b.y*std::sin(a))*radius);
            b.mesh->colour(col);
        }
        b.mesh->triangle(k,k+1,k+2);
    }
}
inline void signals(District& b,float clock){
    C red(1,.035,.01),go(.04,1,.41),amber(1,.63,.01),off(.16,.18,.17);
    for(auto& signal:lights)for(V u:{b.x,-b.x,b.z,-b.z}){
        V r=u.crossProduct(b.y);
        V pole=signal.p-u*9+r*4.65f;
        auto phase=light(clock+signal.offset,u.z!=0);
        b.box(pole,.11f,5.3f,.11f,b.dark);
        b.face(pole+b.y*5.2f,-r*2.85f,b.y*.12f,b.dark);
        for(V center:{pole+b.y*3.1f,pole+b.y*5-r*2.7f}){
            b.face(center-r*.29f-b.y*.73f,r*.58f,b.y*1.46f,b.dark);
            lamp(b,center-u*.04f+b.y*.46f,r,.195f,phase==Phase::Red||phase==Phase::Ready?red:off);
            lamp(b,center-u*.04f,r,.195f,phase==Phase::Amber||phase==Phase::Ready?amber:off);
            lamp(b,center-u*.04f-b.y*.46f,r,.195f,phase==Phase::Green?go:off);
        }
        b.face(signal.p-u*10+b.y*.03f,r*3.65f,u*.32f,b.paint);
        for(float d:{6.f,8.5f})for(int i=-7;i<8;i++)
            b.face(signal.p-u*d+r*(i*.5f)+b.y*.023f,r*.29f,u*.13f,b.paint);
        for(float side:{-1.f,1.f}){
            V head=signal.p-u*7.25f+r*(side*4.65f);
            b.box(head,.1,2.2,.1,b.dark);
            b.face(head+b.y*1.7f-u*.22f,u*.44f,b.y*.63f,b.dark);
            lamp(b,head+b.y*2-r*(side*.13f),u,.16f,walking(clock+signal.offset)?go:red);
        }
    }
}
inline void drawWalker(const Walker& actor,District& b,int i){
        V dir=actor.dir;
        float progress=actor.progress;
        V a=actor.position(),y=b.y;
        V side=dir.crossProduct(y);
        float stride=.27f*std::sin(progress*5.2f);
        C jacket=i%2?C(.12,.32,.49):C(.82,.31,.08);
        b.box(a-V(.19,0,.19)+y*.81f,.38,.64,.38,jacket);
        b.box(a-V(.115,0,.115)+y*1.46f,.23,.27,.23,C(.74,.52,.36));
        b.box(a-V(.13,0,.13)+y*1.67f,.26,.1,.26,b.dark);
        for(float sign:{-1.f,1.f}){
            V hip=a+side*sign*.12f+y*.84f;
            V swing=dir*stride*sign;
            for(V width:{side,dir}){
                b.face(hip-width*.075f,width*.15f,swing-y*.8f,b.glass);
                b.face(hip+side*sign*.11f+y*.54f-width*.065f,width*.13f,-swing-y*.59f,jacket);
            }
            b.box(hip+swing-y*.83f-V(.1,0,.1),.2,.1,.2,b.dark);
        }
    }
inline bool& hasFacadeTiles(){static bool loaded=false;return loaded;}
inline void city(Ogre::SceneManager* scene,const RoR::TerrainPtr& land,V player,V heading,V velocity,
                 float dt,float measuredSpeed,float drawDistance,bool partition,int facadeDistance){
    static std::vector<Ogre::ManualObject*> facades;
    static CityTraffic traffic;
    if(!scene->hasManualObject("Kiez")){
        surface("Kiez");
        auto mesh=scene->createManualObject("Kiez");
        mesh->begin("Kiez");
        District district(mesh,land);
        facades.clear();
        hasFacadeTiles()=partition;
        district.start(scene,partition);
        district.build(scene);
        for(auto part:district.detail)if(part)part->end();
        for(auto& material:district.tiles)for(auto& row:material)for(auto part:row)if(part)part->end();
        for(int id=0;id<3;id++)for(auto& row:district.tiles[id])for(auto part:row)
            if(part)facades.push_back(part);
        mesh->end();
        scene->getRootSceneNode()->createChildSceneNode()->attachObject(mesh);
        traffic.reset(player,std::getenv("SCHULE_SEED"));
    }
    // Tiles are attached directly at the world origin. Test distance to
    // the closest edge, so no near facade disappears with the far side.
    for(auto part:facades){
        const auto& bounds=part->getBoundingBox();
        auto lo=bounds.getMinimum(),hi=bounds.getMaximum();
        bool shown=part->getVisible();
        bool next=showFacade(player.x,player.z,lo.x,lo.z,hi.x,hi.z,facadeDistance,shown);
        if(next!=shown)part->setVisible(next);
    }
    Ogre::ManualObject* mesh;
    static bool paused=false;
    if(dt==0&&paused&&scene->hasManualObject("Verkehr"))return;
    paused=dt==0;
    if(!scene->hasManualObject("Verkehr")){
        mesh=scene->createManualObject("Verkehr");
        mesh->setDynamic(true);
        mesh->begin("Kiez");
        scene->getRootSceneNode()->createChildSceneNode()->attachObject(mesh);
    }else{
        mesh=scene->getManualObject("Verkehr");mesh->beginUpdate(0);
    }
    District batch{mesh,land};
    auto& exercise=encounterDrive();
    if(exercise.kind){
        updateEncounter(exercise,player,heading,velocity,dt);
        signals(batch,exercise.elapsed);
        const auto& target=nearby().visibleArea[0];
        if(exercise.kind==EncounterDrive::Van){
            Walker walker(target.center+target.forward*(5.3f-exercise.travel),target.forward,0,false);
            walker.progress=exercise.travel;
            drawWalker(walker,batch,0);
        }else{
            batch.car(target.center,target.forward,2,nearby().braking);
            if(exercise.kind==EncounterDrive::Response){
                // Blue warning lights alone. No simulated right of way.
                for(int side:{-1,1}){
                    bool lit=std::fmod(exercise.elapsed,.64f)<.32f;
                    batch.box(target.center+V(side*.57f-.14f,1.42f,-.12f),.28f,.17f,.24f,
                              lit==(side<0)?C(.15,.64,1):C(.03,.11,.44));
                }
            }
        }
    }else traffic.update(batch,player,heading,velocity,dt,measuredSpeed,drawDistance);
    mesh->end();
}
}
namespace School {
inline void districtMap(V pos,V f){
    auto d=ImGui::GetBackgroundDrawList();
    auto size=ImGui::GetIO().DisplaySize;
    float w=std::min(size.x,size.y)*.223f;
    float scale=w/1280.f;
    float l=22,t=22;
    auto point=[&](float x,float z){return ImVec2(l+x*scale,t+z*scale);};
    d->AddRectFilled({l,t},{l+w,t+w},IM_COL32(12,21,28,217),12);
    for(int i=64;i<1250;i+=128){
        auto col=IM_COL32(159,178,180,205);
        d->AddLine(point(i,50),point(i,1230),col,i==576?4:2);
        d->AddLine(point(50,i),point(1230,i),col,i==576?4:2);
    }
    for(float a:{448.f,704.f})for(float b:{448.f,704.f}){
        d->AddCircleFilled(point(a,b),6,IM_COL32(26,42,45,255));
        d->AddCircle(point(a,b),5,IM_COL32(255,215,119,255),16,2);
    }
    for(auto lot:{V(768,0,128),V(512,0,512),V(256,0,640),V(1024,0,640)}){
        auto p=point(lot.x,lot.z);
        d->AddCircleFilled(p,9,IM_COL32(31,108,193,255));
        d->AddText(ImGui::GetFont(),15,{p.x-4,p.y-8},IM_COL32_WHITE,"P");
    }
    auto p=point(pos.x,pos.z);
    d->AddTriangleFilled({p.x+f.x*12,p.y+f.z*12},{p.x-f.x*7-f.z*7,p.y-f.z*7+f.x*7},
        {p.x-f.x*7+f.z*7,p.y-f.z*7-f.x*7},IM_COL32(89,255,199,255));
}
}
