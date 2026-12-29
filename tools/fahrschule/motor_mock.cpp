// Test-only contract. No transport or physical device access.
#include <cassert>
#include <cmath>
#include <algorithm>
#include <cstdio>
enum class Fault {None,NoFeature,Reader,Stale,Focus,Sleep,Removed,Quit,Menu,Vehicle};
struct MockTransport {
    int writes=0,stops=0,destroys=0;
    double delay=0,expiry=0;
    bool reachable=true;
    double write(double t,int level,int durationMs){
        assert(std::abs(level)<=1638 && durationMs>0 && durationMs<=50);
        ++writes;expiry=t+durationMs*.001;return delay;
    }
    void release(){if(reachable){++stops;++destroys;}}
};
struct Guard {
    MockTransport io;
    bool armed=false,owned=false;
    int level=0;
    void stop(){
        if(owned)io.release();
        level=0;owned=armed=false;
    }
    void arm(bool consent,bool replay,bool polarity,bool expiry){
        stop();armed=consent&&!replay&&polarity&&expiry;
    }
    void pump(double t,double stamp,double demand,Fault f){
        if(!armed)return;
        if(!std::isfinite(demand)||t-stamp>.05||stamp>t||f!=Fault::None){stop();return;}
        int target=int(std::clamp(demand,-1.,1.)*1638);
        level+=std::clamp(target-level,-90,90);
        owned=true;
        if(io.write(t,level,40)>.016)stop();
    }
};
int main(){
    for(auto f:{Fault::NoFeature,Fault::Reader,Fault::Stale,Fault::Focus,Fault::Sleep,Fault::Removed,Fault::Quit,Fault::Menu,Fault::Vehicle}){
        Guard g;
        g.pump(0,0,1,Fault::None);assert(!g.io.writes);
        g.arm(true,true,true,true);assert(!g.armed);
        g.arm(true,false,true,false);assert(!g.armed);
        g.arm(true,false,false,true);assert(!g.armed);
        g.arm(true,false,true,true);
        for(int i=0;i<60;i++)g.pump(i/60.,i/60.,2,Fault::None);
        assert(g.level==1638);
        g.io.reachable=f!=Fault::Removed;
        g.pump(1,1,0,f);
        assert(!g.armed&&!g.level&&g.io.stops==int(g.io.reachable)&&g.io.destroys==g.io.stops);
    }
    Guard g;
    g.arm(true,false,true,true);g.io.delay=.03;g.pump(0,0,1,Fault::None);assert(!g.armed);
    g.arm(true,false,true,true);g.io.delay=0;g.pump(0,0,1,Fault::None);
    assert(g.io.expiry<.05);g.pump(.06,0,1,Fault::None);assert(!g.armed);
    puts("PASS simulated finite effect guard only, no physical FFB transport");
}
