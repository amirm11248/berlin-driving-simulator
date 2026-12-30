#pragma once
#include <algorithm>
#include <array>
namespace School {
// Seconds on the same monotonic clock as the render loop. A long stall
// starts a new period instead of generating catch-up frames.
struct Deadline {
    double due=0,period=0;
    double next(double start,double now,double step){
        if(step!=period||due<start-step||due>start+step)due=start;
        period=step;due+=step;
        if(due<now)due=now;
        return due;
    }
};
// Tiers 1 and 2 change upper-storey facade textures only. Tier 3
// requests the lower frame cap. Benchmarks choose a fixed tier instead.
inline int facadeRange(int profile,bool automatic,int tier){
    if(profile==4)return 0;
    int level=std::max(profile==1?2:0,automatic?tier:0);
    return level>=2?185:level==1?240:0;
}
inline bool showFacade(float x,float z,float x0,float z0,float x1,float z1,int radius,bool shown){
    if(!radius)return true;
    float dx=std::max({0.f,x0-x,x-x1});
    float dz=std::max({0.f,z0-z,z-z1});
    float cutoff=radius+(shown?15.f:0.f);
    return dx*dx+dz*dz<=cutoff*cutoff;
}
struct Budget {
    std::array<float,120> times{};
    int index=0,tier=0;
    float bad=0,good=0,p95=0;
    void update(float dt,int cap,int thermal){
        if(!(dt>0&&dt<1))return;
        times[index++]=dt;
        if(thermal>=2&&tier<2){tier=2;good=bad=0;index=0;return;}
        if(index<120)return;
        index=0;
        auto work=times;
        std::nth_element(work.begin(),work.begin()+113,work.end());
        p95=work[113];
        float elapsed=0;
        for(float t:times)elapsed+=t;
        bad=p95*cap>1.1f?bad+elapsed:0;
        good=thermal==0&&p95*cap<1.06f?good+elapsed:0;
        if(bad>=5&&tier<3){++tier;good=bad=0;}
        if(good>=60&&tier>0){--tier;good=bad=0;}
    }
};
}
