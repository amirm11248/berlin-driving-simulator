#include "Wheel.h"
#include <cstdlib>
int main(int argc,char** argv){
    School::Wheel w;
    w.open();
    int seconds=argc==2?std::clamp(std::atoi(argv[1]),1,120):2;
    unsigned seq=0,gen=0;
    int seen=0,hat=0;
    int lo[4]={65535,255,255,255},hi[4]={};
    double start=School::now();
    while(School::now()-start<seconds){
        CFRunLoopRunInMode(kCFRunLoopDefaultMode,.02,false);
        if(w.input.generation!=gen){gen=w.input.generation;seq=0;}
        if(!w.input.seen||seq==w.input.seq)continue;
        seq=w.input.seq;
        School::Raw r=w.input.raw;
        if(seq==1)printf("X=%d Throttle=%d Brake=%d Clutch=%d Buttons=%x Hat=%d\n",r.x,r.pedal[0],r.pedal[1],r.pedal[2],r.buttons,r.hat);
        for(int i=0;i<4;i++){
            int v=i?r.pedal[i-1]:r.x;
            lo[i]=std::min(v,lo[i]);hi[i]=std::max(v,hi[i]);
        }
        seen|=r.buttons;hat|=1<<r.hat;
    }
    printf("046d:c262 version=%04x samples=%u generation=%u %s\n",w.version,w.input.seq,gen,w.status);
    if(w.input.seen)printf("ranges %d..%d %d..%d %d..%d %d..%d buttons=%03x hats=%04x\n",lo[0],hi[0],lo[1],hi[1],lo[2],hi[2],lo[3],hi[3],seen,hat);
    return !w.input.seen;
}
