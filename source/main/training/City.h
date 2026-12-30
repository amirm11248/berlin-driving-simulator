#pragma once
#include "Scenery.h"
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
    void start(Ogre::SceneManager* scene){
        if(std::getenv("SCHULE_CELLS"))cells=scene;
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
namespace School {
struct Signal{
    V p;
    float offset;
};
static const Signal lights[]={{{704,0,192},31},{{448,0,192},8},{{192,0,448},17},{{832,0,576},23},{{576,0,576},0}};
inline const Signal* signalAt(V p){
    for(auto& s:lights)if(s.p.squaredDistance(p)<1)return &s;
    return nullptr;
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
    void draw(District& b,int i){
        V a=position(),y=b.y;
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
};

struct Driver{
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
        float rad=id%2?8.2f:11.8f,arc=rad*1.5707963f;
        float width=east-west,height=south-north,total=2*(width+height)+4*arc;
        // Change the next turn only on the common straight. Both routes
        // share the east tangent, so changing route cannot jump a vehicle.
        if(id>=32&&id%2==0&&distance>=total){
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
        if(id>=32&&i==0&&f.x>.9f){
            // Pass the double-parked van, returning smoothly on the far side.
            float t=clamp((23-std::abs(pos.x-369.5f))/16);
            pos.z-=1.65f*t*t*(3-2*t);
            f.z=(pos.x<369.5f?-1:1)*1.65f*6*t*(1-t)/16;
            f.normalise();
        }
        if(bike(id)&&d<span)pos+=f.crossProduct(V::UNIT_Y)*(.68f*clamp(std::min(d,span-d)/8));
        if(id>=24&&id<32&&(i==0||i==2))for(float cx:{448.f,704.f}){
            float delta=pos.x-cx;
            if(std::abs(delta)>=19)continue;
            float k=.165347f;
            float sign=f.x;
            pos.z+=sign*4.25f*(1+std::cos(k*delta));
            f.z=-sign*4.25f*k*std::sin(k*delta)*f.x;
            f.normalise();
        }
        if(cross&&i==3)for(float cz:{448.f,704.f}){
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
inline void city(Ogre::SceneManager* scene,const RoR::TerrainPtr& land,V player,V heading,V velocity,float dt,float measuredSpeed,float drawDistance){
    constexpr int count=48;
    static Driver cars[count];
    static float clock=0;
    static std::vector<Walker> walkers;
    if(!scene->hasManualObject("Kiez")){
        surface("Kiez");
        auto mesh=scene->createManualObject("Kiez");
        mesh->begin("Kiez");
        District district(mesh,land);
        district.start(scene);
        district.build(scene);
        for(auto part:district.detail)if(part)part->end();
        for(auto& material:district.tiles)for(auto& row:material)for(auto part:row)if(part)part->end();
        mesh->end();
        scene->getRootSceneNode()->createChildSceneNode()->attachObject(mesh);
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
            if(auto seed=std::getenv("SCHULE_SEED"))cars[i].distance+=(std::strtoul(seed,nullptr,10)*2654435761u+i*97u)%31;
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
    static const bool test=std::getenv("SCHULE_TRAFFIC_TEST")&&std::getenv("SCHULE_TEST");
    static bool checked=false;
    const int steps=test&&!checked?5400:1;
    if(steps>1)dt=1.f/30;
    int red=0,stops=0,starts=0,crossings=0,priority=0,pedStops=0,rounds=0,overlap=0;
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
        static int minute=-1;
        static bool schoolTime=false;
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
        static V entry;
        static bool tracking=false;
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
        static float location[]={128,1152},direction[]={1,-1},wait[]={2,2},rate[]={0,0};
        static int next[]={256,1024};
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
                    person.progress=t*3.1f;person.middle-=side*person.progress;person.draw(batch,k);
                }
            }
        }
        if(dt>0&&vertical&&kmh>2&&std::abs(nose.z-p.z)<2.5f&&
           (nose.x-x)*dir>0&&(nose.x-x)*dir<7+rate[id]*1.3f&&rate[id]>1)
            monitor.warn("Tram crossing - keep the tracks clear");
        if(p.squaredDistance(player)<400)snapshot.cars[snapshot.count++]={p,f,rate[id],7,1.22f};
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
        if(draw&&w.position().squaredDistance(player)<drawDistance*drawDistance)w.draw(batch,i);
        if(draw&&w.active&&w.position().squaredDistance(player)<225){
            auto pos=w.position();
            auto motion=w.dir*(w.back?-1.46f:1.46f);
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
    static const bool indexed=std::getenv("SCHULE_GRID")!=nullptr;
    static TrafficGrid grid;
    if(indexed){
        grid={};
        for(int j=0;j<count;j++)grid.add(cars[j].pos.x,cars[j].pos.z,j);
    }
    Driver previous[count];
    std::copy(cars,cars+count,previous);
    for(int i=0;i<count;i++){
        Driver& car=cars[i];
        float want=i>=32?6.9f:4.5f+i%4*1.6f;
        bool bus=car.bus(i),bike=car.bike(i);
        float half=car.half(i);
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
        if(i>=32&&car.f.x>.9f&&car.pos.z<68&&car.pos.x>310&&car.pos.x<347){
            auto approaching=[&](V p,V v){
                return p.x>345&&p.x<398+std::max(0.f,-v.x)*4&&p.z>60&&p.z<65&&v.x<.1f;
            };
            bool busy=approaching(player,velocity);
            for(auto& other:previous)busy|=approaching(other.pos,other.f*other.speed);
            if(busy)want=approach(want,346-car.pos.x);
        }
        follow(player,2.1f);
        for(int j=0;j<count;j++)if(j!=i)follow(previous[j].pos,previous[j].half(j));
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
            for(int j=0;j<count;j++)if(j!=i&&(candidates&(uint64_t(1)<<j))){
                auto& other=previous[j];
                yield(other.pos,other.f,other.f*other.speed);
            }
            if(wait)want=approach(want,along-stop);
        }
        bool braking=want<car.speed;
        car.speed+=clamp(want-car.speed,-5.f*dt,1.5f*dt);
        if(car.pos.squaredDistance(player)<19 && (player-car.pos).dotProduct(car.f)>0)car.speed=0;
        car.distance+=(i%2?-1:1)*dt*car.speed;

        car.locate(i);
        if(draw&&car.pos.squaredDistance(player)<drawDistance*drawDistance){
            if(!bike)listen(0,car.pos,car.speed);
            if(bus)batch.transit(car.pos,car.f,false,braking,car.dwell>0&&std::fmod(clock,1.f)<.5f);
            else if(bike)batch.cyclist(car.pos,car.f,car.distance*2);
            else batch.car(car.pos,car.f,i,braking);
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
        if(steps>1){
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
            streetAudio().play(i,gain,.73f+soundSpeed[i]*.062f,p.x,p.y+1,p.z);
        }
    }
    }
    if(steps>1){
        fprintf(stderr,"TRAFFIC red=%d stopFrames=%d greens=%d crossings=%d yieldFrames=%d pedFrames=%d circleFrames=%d overlaps=%d\n",red,stops,starts,crossings,priority,pedStops,rounds,overlap);
        checked=true;
    }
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
