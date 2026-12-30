#pragma once
#include <mutex>
namespace School {
// RoR advances several 5 ms windows in one render frame. The USB thread
// drains them in order and drops excess backlog above one 30 Hz frame.
struct RackSample {
    float rack=0,slip=0;
    unsigned serial=0;
};
struct RackBuffer {
    std::mutex lock;
    RackSample ring[7];
    unsigned written=0,read=0;
};
inline RackSample rackSample(float torque=0,float slip=0,bool publish=false,bool flush=false){
    // Process lifetime: RoR may still complete a solver batch during teardown.
    static auto& b=*new RackBuffer;
    std::lock_guard<std::mutex> guard(b.lock);
    if(publish){
        auto& next=b.ring[b.written%7];
        next.rack=torque;next.slip=slip;next.serial=++b.written;
        if(b.written-b.read>7)b.read=b.written-7;
        return next;
    }
    if(flush)b.read=b.written;
    if(b.read!=b.written)return b.ring[b.read++%7];
    return {};
}
}
