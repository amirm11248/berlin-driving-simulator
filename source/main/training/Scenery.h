#pragma once
#include <Ogre.h>
#include "Terrain.h"
#include "TerrainGeometryManager.h"
#include <Terrain/OgreTerrainGroup.h>
#include <fstream>
namespace School {
using Ogre::Vector3;
inline Ogre::MaterialPtr surface(const char* name){
    auto& mm=Ogre::MaterialManager::getSingleton();
    auto mat=mm.getByName(name);
    if(!mat){
        mat=mm.create(name,"General");
        mat->setLightingEnabled(false);
        mat->setCullingMode(Ogre::CULL_NONE);
        mat->getTechnique(0)->getPass(0)->setVertexColourTracking(Ogre::TVC_DIFFUSE);
    }
    return mat;
}
inline void panorama(Ogre::SceneManager* scene,Vector3 position,const char* file){
    if(!file)return;
    const char* name="DriveSky";
    if(!scene->hasManualObject(name)){
        auto mat=surface(name);
        auto pass=mat->getTechnique(0)->getPass(0);
        if(!pass->getNumTextureUnitStates()){
            std::ifstream input(file,std::ios::binary);
            if(!input)return;
            Ogre::DataStreamPtr stream(new Ogre::FileStreamDataStream(&input,false));
            Ogre::Image image;
            image.load(stream,"jpg");
            image.resize(4096,2048);
            auto texture=Ogre::TextureManager::getSingleton().loadImage("DaySky","General",image);
            pass->createTextureUnitState()->setTexture(texture);
            pass->setDepthWriteEnabled(false);
            pass->setDepthCheckEnabled(false);
            pass->setFog(true,Ogre::FOG_NONE);
        }
        auto dome=scene->createManualObject(name);
        dome->setCastShadows(false);
        dome->setRenderQueueGroup(Ogre::RENDER_QUEUE_SKIES_EARLY+1);
        dome->begin(name);
        for(int j=0;j<=32;j++)for(int i=0;i<=96;i++){
            float u=i/96.f,v=j/32.f,a=u*6.283185f,b=v*3.141593f;
            dome->position(150*std::sin(b)*std::cos(a),150*std::cos(b),150*std::sin(b)*std::sin(a));
            dome->textureCoord(u,v);
            if(i&&j){int k=j*97+i;dome->quad(k-98,k-97,k,k-1);}
        }
        dome->end();
        scene->getRootSceneNode()->createChildSceneNode()->attachObject(dome);
        scene->setSkyBoxEnabled(false);
        scene->setAmbientLight(Ogre::ColourValue(.62,.67,.73));
    }
    scene->getManualObject(name)->getParentSceneNode()->setPosition(position);
}
// Surveyed from Fall Run's 2 km traction map. Round each bend before
// draping the stripes over the native heightfield. All pieces share one draw.
inline void stripes(Ogre::SceneManager* scene,const RoR::TerrainPtr& land){
    const char* name="FallPaint";
    if(scene->hasManualObject(name))return;
    auto group=land->getGeometryManager()->getTerrainGroup();
    auto page=group->getTerrain(0,0);
    std::ifstream input(std::string(std::getenv("HOME"))+"/RigsOfRods/Road.jpg",std::ios::binary);
    if(input&&page&&page->getLayerCount()>1){
        Ogre::DataStreamPtr stream(new Ogre::FileStreamDataStream(&input,false));
        Ogre::Image image;
        image.load(stream,"jpg");
        const auto tex="DriveAsphalt.jpg";
        if(!Ogre::TextureManager::getSingleton().getByName(tex)){
            Ogre::TextureManager::getSingleton().loadImage(tex,group->getResourceGroup(),image);
        }
        page->setLayerWorldSize(1,5);
        page->setLayerTextureName(1,0,tex);
    }
    auto mat=surface(name);
    mat->setDepthBias(1,1);
    auto road=scene->createManualObject(name);
    road->setCastShadows(false);
    road->begin(name);
    using P=Ogre::Vector2;
    const P path[]={{167,125},{371,125},{371,615},{1021,615},{1021,409},{576,409},
      {576,125},{1852,125},{1852,331},{1282,331},{1282,572},{1847,572},{1847,768},
      {1158,768},{1158,974},{1849,974},{1849,1862},{167,1862},{167,1450},{853,1450},
      {853,1240},{167,1240},{167,1008},{1042,1008},{1042,798},{167,798}};
    constexpr int n=sizeof(path)/sizeof(P);
    float distance=0;
    auto sample=[&](P p){
        road->position(p.x,land->getHeightAt(p.x,p.y)+.034f,p.y);
        road->colour(.86f,.86f,.79f);
    };
    auto segment=[&](P a,P b){
        float len=(b-a).length();
        int steps=int(std::ceil(len));
        if(!steps)return;
        P normal=(b-a).perpendicular().normalisedCopy();
        for(int j=0;j<steps;j++){
            P start=a+(b-a)*(j/float(steps)),end=a+(b-a)*((j+1)/float(steps));
            for(float offset:{-6.f,0.f,6.f}){
                if(!offset&&std::fmod(distance,12.f)>4)continue;
                P l=normal*(offset-.085f),r=normal*(offset+.085f);
                sample(start+l);sample(start+r);sample(end+r);
                sample(end+r);sample(end+l);sample(start+l);
            }
            distance+=len/steps;
        }
    };
    for(int i=0;i<n;i++){
        P a=path[(i+n-1)%n],b=path[i],c=path[(i+1)%n];
        P incoming=(b-a).normalisedCopy(),outgoing=(c-b).normalisedCopy();
        P center=b+(outgoing-incoming)*44;
        P last=b-incoming*44;
        segment(a+incoming*44,last);
        for(int j=1;j<=48;j++){
            float t=1.5707963f*j/48;
            P point=center+(incoming*std::sin(t)-outgoing*std::cos(t))*44;
            segment(last,point);last=point;
        }
    }
    road->end();
    scene->getRootSceneNode()->createChildSceneNode()->attachObject(road);
}

// Feathered contact patch, faded as the chassis lifts off the road.
inline void contact(Ogre::SceneManager* scene,const RoR::TerrainPtr& land,Vector3 nose,Vector3 f){
    const char* name="DriveContact";
    Ogre::ManualObject* patch;
    if(!scene->hasManualObject(name)){
        auto mat=surface(name);
        mat->setSceneBlending(Ogre::SBT_TRANSPARENT_ALPHA);
        mat->setDepthWriteEnabled(false);
        mat->setDepthBias(2,1);
        patch=scene->createManualObject(name);
        patch->setDynamic(true);
        patch->setCastShadows(false);
        scene->getRootSceneNode()->createChildSceneNode()->attachObject(patch);
        patch->begin(name);
    }else{
        patch=scene->getManualObject(name);
        patch->beginUpdate(0);
    }
    float alpha=.78f*clamp(1.7f-(nose.y-land->getHeightAt(nose.x,nose.z)),0.f,1.f);
    Vector3 right=f.crossProduct(Vector3::UNIT_Y);
    for(int j=0;j<=10;j++)for(int i=0;i<=6;i++){
        auto v=nose+f*(.36f-j*.51f)+right*(i*.41f-1.23f);
        v.y=land->getHeightAt(v.x,v.z)+.045f;
        patch->position(v);
        patch->colour(.02f,.025f,.04f,(i==0||i==6||j==0||j==10)?0:alpha);
        if(i&&j){int k=j*7+i;patch->quad(k-8,k-7,k,k-1);}
    }
    patch->end();
}
}
