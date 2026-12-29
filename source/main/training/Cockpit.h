#pragma once
#include <imgui.h>
#include <Ogre.h>
#include "School.h"
#include "Assist.h"
namespace School {
// Render the rear view separately. The three cameras use only buffered poses.
struct Mirror {
    Ogre::Camera* camera=nullptr;
    Ogre::TexturePtr texture;
    Ogre::RenderTexture* target=nullptr;
    void create(Ogre::SceneManager* scene,int id){
        auto name="LindeRear"+std::to_string(id);
        texture=Ogre::TextureManager::getSingleton().createManual(name,"General",Ogre::TEX_TYPE_2D,
            id?240:448,128,0,Ogre::PF_R8G8B8,Ogre::TU_RENDERTARGET);
        target=texture->getBuffer()->getRenderTarget();
        target->setAutoUpdated(false);
        camera=scene->createCamera(name);
        camera->setNearClipDistance(.1f);
        camera->setFarClipDistance(235);
        camera->setFOVy(Ogre::Degree(id?28:20));
        camera->setAspectRatio((id?240.f:448.f)/128.f);
        auto view=target->addViewport(camera);
        view->setOverlaysEnabled(false);
        view->setShadowsEnabled(false);
        view->setBackgroundColour(Ogre::ColourValue(.62,.73,.85));
    }
    void destroy(Ogre::SceneManager* scene){
        if(target)target->removeAllViewports();
        if(camera)scene->destroyCamera(camera);
        if(texture)Ogre::TextureManager::getSingleton().remove(texture);
        texture.reset();camera=nullptr;target=nullptr;
    }
    void draw(ImVec2 center,float width){
        if(!target)return;
        auto list=ImGui::GetBackgroundDrawList();
        float half=width*.5f,h=half/camera->getAspectRatio();
        list->AddRectFilled({center.x-half-8,center.y-h-8},{center.x+half+8,center.y+h+8},IM_COL32(19,25,30,255),14);
        list->AddImage(reinterpret_cast<ImTextureID>(texture->getHandle()),{center.x-half,center.y-h},
           {center.x+half,center.y+h},{1,0},{0,1});
    }
};
inline void instruments(float speed,float rpm,int gear,bool on,bool park,Controls c){
    auto d=ImGui::GetBackgroundDrawList();
    auto size=ImGui::GetIO().DisplaySize;
    float w=size.x,h=size.y,k=std::min(w/1440.f,h/900.f);
    float x=w-350*k,y=h-146*k;
    d->AddRectFilled({x,y},{w-20*k,h-18*k},IM_COL32(10,15,20,214),10*k);
    auto label=[&](float dx,float dy,float pt,ImU32 col,const char* s){
        d->AddText(ImGui::GetFont(),pt*k,{x+dx*k,y+dy*k},col,s);
    };
    char value[48];
    auto& aid=assist();
    float lamps[]={aid.abs,aid.esc,aid.tc};
    const char* names[]={"ABS","ESC","ASR"};
    for(int i=0;i<3;i++){
        bool lit=lamps[i]>0;
        float l=x+(16+69*i)*k;
        d->AddRectFilled({l,y+85*k},{l+58*k,y+111*k},lit?IM_COL32(255,176,34,255):IM_COL32(39,51,61,255),5*k);
        label(27+69*i,89,17,lit?IM_COL32_BLACK:IM_COL32(153,170,182,255),names[i]);
    }
    for(int i=0;i<30;i++){
        float l=x+(16+i*10)*k;
        d->AddRectFilled({l,y+65*k},{l+8*k,y+73*k},rpm>i*200?(i>=26?IM_COL32(252,90,66,255):IM_COL32(96,224,198,255)):IM_COL32(50,65,75,255));
    }
    label(232,90,16,IM_COL32_WHITE,park?"PARK":on?"RUNNING":"OFF");
    snprintf(value,sizeof value,"%d",gear);
    label(14,9,32,IM_COL32(125,233,200,255),gear<0?"R":gear==0?"N":value);
    snprintf(value,sizeof value,"%3.0f km/h",std::abs(speed));
    label(54,8,31,IM_COL32_WHITE,value);
    snprintf(value,sizeof value,"%.0f rpm",rpm);
    label(208,12,22,IM_COL32_WHITE,on?value:"Engine off");
    if(park)label(200,40,17,IM_COL32(255,136,90,255),"(P)");
    for(int j=0;j<3;j++){
        float l=x+(16+j*60)*k;
        float portion=j==0?c.clutch:j==1?c.brake:c.gas;
        d->AddRectFilled({l,y+50*k},{l+50*k,y+54*k},IM_COL32(87,98,108,255));
        d->AddRectFilled({l,y+50*k},{l+50*k*portion,y+54*k},j==1?IM_COL32(250,109,91,255):IM_COL32(125,233,200,255));
    }
}
}
