#pragma once
#include "Rack.h"
#include <thread>
#include <cstdio>
#include <cstdlib>
namespace School {
// A single consumer writes outside the producer critical section. Drop on
// contention, never stall physics or motor writes for a diagnostic.
struct Trace {
    struct Record {const char* name;double time;double value[10];};
    Record ring[4096];
    std::mutex guard;
    unsigned read=0,written=0;
    std::atomic<unsigned> lost{0};
    std::atomic<bool> done{false};
    std::thread writer;
    void start(){
        if(writer.joinable())return;
        writer=std::thread([this]{
            while(true){
                Record r;
                bool empty=false;
                {
                    std::lock_guard<std::mutex> hold(guard);
                    empty=read==written;
                    if(!empty)r=ring[read++%4096];
                    else if(done)break;
                }
                if(empty){std::this_thread::sleep_for(std::chrono::milliseconds(15));continue;}
                auto v=r.value;
                fprintf(stderr,"REGION,%s,%.9f,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g,%.9g\n",
                    r.name,r.time,v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9]);
            }
            fprintf(stderr,"TRACE_DROPS,%u\n",lost.load());
        });
    }
    void push(const Record& r){
        std::unique_lock<std::mutex> hold(guard,std::try_to_lock);
        if(!hold||written-read>=4096){++lost;return;}
        ring[written++%4096]=r;
    }
    ~Trace(){done=true;if(writer.joinable())writer.join();}
};
inline Trace& tracer(){static Trace trace;return trace;}
inline bool tracing(){static bool enabled=std::getenv("SCHULE_TIMING")!=nullptr;return enabled;}
struct Region {
    const char* name;
    double start;
    explicit Region(const char* label):name(label),start(tracing()?monotonic():0){}
    ~Region(){if(start){double t=monotonic();tracer().push({name,t,{(t-start)*1000}});}}
};
}
