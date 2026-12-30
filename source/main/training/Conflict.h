#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace School {
// Swept separating axes for constant heading over a short horizon. Positive
// X/Z are world coordinates. Half extents include the complete footprint.
struct Footprint {
    float x,z,fx,fz,length,width,vx,vz;
    float extent(float u,float v)const{
        return length*std::abs(fx*u+fz*v)+width*std::abs(fz*u-fx*v);
    }
    bool overlap(const Footprint& b,float horizon,float& first)const{
        first=0;
        float last=horizon;
        auto axis=[&](float u,float v){
            float d=(b.x-x)*u+(b.z-z)*v;
            float radius=extent(u,v)+b.extent(u,v);
            float speed=(b.vx-vx)*u+(b.vz-vz)*v;
            if(std::abs(speed)<.00001f)return std::abs(d)<=radius;
            float a=(-radius-d)/speed,c=(radius-d)/speed;
            first=std::max(first,std::min(a,c));
            last=std::min(last,std::max(a,c));
            return first<=last;
        };
        return axis(fx,fz)&&axis(-fz,fx)&&axis(b.fx,b.fz)&&axis(-b.fz,b.fx);
    }
};
// Compact 40 m cells for the finite district. Clamping out-of-map
// coordinates can add candidates but never drops a nearby pair.
struct TrafficGrid {
    uint64_t cells[32][32]={};
    static int cell(float x){return int(std::min(31.f,std::max(0.f,x/40)));}
    void add(float x,float z,int id){cells[cell(x)][cell(z)]|=uint64_t(1)<<id;}
    uint64_t nearby(float x,float z,float radius)const{
        uint64_t mask=0;
        for(int i=cell(x-radius);i<=cell(x+radius);i++)
            for(int j=cell(z-radius);j<=cell(z+radius);j++)mask|=cells[i][j];
        return mask;
    }
};
}
