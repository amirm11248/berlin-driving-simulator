#pragma once
#include <atomic>
#include <chrono>
#include <cmath>
#include <mutex>
#include <cstdint>
namespace School {
inline double monotonic(){
    return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
// Tangential components use the collision force increment. Normal load
// uses the solver reaction. Velocities assume stationary terrain.
struct Contact {
    float normal=0, rise=0, lateral=0, longitudinal=0, rolling=0, nodes=0;
    float lateralN=0,longitudinalN=0,camberRad=0,relativeRise=0;
    float slipAngle()const{return std::atan2(lateral,std::hypot(longitudinal,.5f));}
    float slipRatio()const{return (rolling-longitudinal)/std::hypot(longitudinal,.5f);}
    bool valid()const{return std::isfinite(normal+rise+lateral+longitudinal+rolling+nodes+lateralN+longitudinalN+camberRad+relativeRise);}
    void add(const Contact& b,float k){
        lateralN+=b.lateralN*k;longitudinalN+=b.longitudinalN*k;
        camberRad+=b.camberRad*k;relativeRise+=b.relativeRise*k;
        normal+=b.normal*k;rise+=b.rise*k;lateral+=b.lateral*k;
        longitudinal+=b.longitudinal*k;rolling+=b.rolling*k;nodes+=b.nodes*k;
    }
};
inline float idealMoment(float stressN,float refM,float factor){
    // L = refM * (1 - 0.96 * factor * theta / radians(450)).
    return stressN*refM*factor*.96f/7.853981634f;
}
struct RackSample {
    uint64_t generation=0,tick=0,serial=0;
    int actor=-1;
    double published=0;
    float rack=0,seconds=0,speed=0,steer=0;
    // Virtual work for ideal direction-only hydros, before compliance.
    float idealNm=0,roadAngle=0;
    Contact left,right;
    bool valid()const{return left.valid()&&right.valid()&&std::isfinite(speed+steer+rack+idealNm+roadAngle)&&seconds>0&&seconds<=.01f;}
};
struct RackBuffer {
    std::mutex lock;
    RackSample ring[12];
    std::atomic<uint64_t> generation{1},drops{0};
    std::atomic<int> owner{-1};
    uint64_t read=0,written=0;
    void reset(int actor){
        std::lock_guard<std::mutex> guard(lock);
        owner=actor;++generation;read=written;
    }
    void publish(RackSample s){
        std::lock_guard<std::mutex> guard(lock);
        if(s.actor!=owner||s.generation!=generation){++drops;return;}
        s.published=monotonic();s.serial=written+1;
        ring[written++%12]=s;
        if(written-read>12){++read;++drops;}
    }
    RackSample pop(){
        std::lock_guard<std::mutex> guard(lock);
        return read==written?RackSample{}:ring[read++%12];
    }
};
inline RackBuffer& rackBus(){static auto* bus=new RackBuffer;return *bus;}
struct RackWindow {
    RackSample sum;
    uint64_t tick=0;
    void step(RackBuffer& bus,const RackSample& s,float dt){
        if(sum.generation!=s.generation||sum.actor!=s.actor){
            sum={};sum.generation=s.generation;sum.actor=s.actor;tick=0;
        }
        sum.tick=++tick;
        sum.seconds+=dt;sum.rack+=s.rack*dt;sum.speed+=s.speed*dt;sum.steer+=s.steer*dt;
        sum.idealNm+=s.idealNm*dt;sum.roadAngle+=s.roadAngle*dt;
        sum.left.add(s.left,dt);sum.right.add(s.right,dt);
        if(sum.seconds<.00499f)return;
        auto out=sum;
        float k=1/sum.seconds;
        out.rack*=k;out.speed*=k;out.steer*=k;
        out.idealNm*=k;out.roadAngle*=k;
        out.left={};out.right={};out.left.add(sum.left,k);out.right.add(sum.right,k);
        bus.publish(out);
        sum={};sum.actor=s.actor;sum.generation=s.generation;
    }
};
}
