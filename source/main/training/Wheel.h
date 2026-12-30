#pragma once
#include "School.h"
#ifndef SCHOOL_MOCK
#include <IOKit/hid/IOHIDManager.h>
#endif
#include <chrono>
#include <cstdio>

namespace School {
inline double now(){
    using namespace std::chrono;
    return duration<double>(steady_clock::now().time_since_epoch()).count();
}
// Cocoa main run loop owns callbacks and the consumer. No access on physics threads.
#ifndef SCHOOL_MOCK
struct Wheel {
    IOHIDManagerRef manager=nullptr;
    IOHIDDeviceRef device=nullptr;
    void (*onLoss)()=nullptr;
    Stream input;
    Calibration calibration;
    int version=0;
    char status[160]="G920 disconnected. Check USB.";
    static int property(IOHIDDeviceRef d,CFStringRef key){
        auto v=(CFNumberRef)IOHIDDeviceGetProperty(d,key);
        int n=0;
        if(v && CFGetTypeID(v)==CFNumberGetTypeID())CFNumberGetValue(v,kCFNumberIntType,&n);
        return n;
    }
    void error(IOReturn rc){
        if(onLoss)onLoss();
        input.disconnect();
        snprintf(status,sizeof status,"%s (0x%08x). Check USB and permissions.",
          rc==kIOReturnNotPermitted?"Access denied":"HID error",unsigned(rc));
        fprintf(stderr,"%s\n",status);
    }
    // Only accept a complete element cache. Some wheels only report changes.
    void seed(){
        auto list=IOHIDDeviceCopyMatchingElements(device,nullptr,0);
        if(!list)return;
        Raw r;
        unsigned mask=0;
        for(CFIndex i=0;i<CFArrayGetCount(list);++i){
            auto e=(IOHIDElementRef)CFArrayGetValueAtIndex(list,i);
            if(IOHIDElementGetReportID(e)!=1)continue;
            unsigned page=IOHIDElementGetUsagePage(e),u=IOHIDElementGetUsage(e);
            IOHIDValueRef value=nullptr;
            if(IOHIDDeviceGetValue(device,e,&value)!=kIOReturnSuccess||!value)continue;
            int x=int(IOHIDValueGetIntegerValue(value));
            if(page==9 && x && u>=12 && u<=18)r.gates|=u==12?64:1<<(u-13);
            if(page==9 && u>=1 && u<=10){
                mask|=1u<<(u+4);
                if(x)r.buttons|=1<<(u-1);
            }
            if(page!=1)continue;
            if(u==0x30){r.x=x;mask|=1;}
            if(u==0x39){r.hat=x&15;mask|=2;}
            if(u==0x31||u==0x32||u==0x35){
                int j=u==0x35?2:u-0x31;
                r.pedal[j]=x;mask|=4<<j;
            }
        }
        CFRelease(list);
        if(mask==32767 && !input.seen){
            input.raw=r;
            input.submit(calibration.apply(r),now());
            strcpy(status,"Initial readings ready");
        }
    }
    static void attach(void* ctx,IOReturn rc,void*,IOHIDDeviceRef d){
        Wheel& w=*(Wheel*)ctx;
        if(w.device)return;
        if(rc){w.error(rc);return;}
        if(property(d,CFSTR(kIOHIDProductIDKey))==0xc261){
            strcpy(w.status,"c261: Unsupported USB mode. Input locked.");return;
        }
        w.input.disconnect();
        w.device=d;
        w.version=property(d,CFSTR(kIOHIDVersionNumberKey));
        strcpy(w.status,"Waiting for input. Move the wheel slightly.");
        w.seed();
    }
    static void remove(void* ctx,IOReturn,void*,IOHIDDeviceRef d){
        Wheel& w=*(Wheel*)ctx;
        if(w.device!=d)return;
        if(w.onLoss)w.onLoss();
        w.device=nullptr;w.input.disconnect();
        strcpy(w.status,"Disconnected. Check USB.");
    }
    static void report(void* ctx,IOReturn rc,void* sender,IOHIDReportType type,uint32_t id,uint8_t* b,CFIndex n){
        Wheel& w=*(Wheel*)ctx;
        if(sender!=w.device || type!=kIOHIDReportTypeInput)return;
        if(rc){w.error(rc);return;}
        if(!decode(id,b,n,w.input.raw))return;
        w.input.submit(w.calibration.apply(w.input.raw),now());
        if(w.input.kill&&w.onLoss)w.onLoss();
        strcpy(w.status,"Input ready");
    }
    void open(){
        if(manager)return;
        manager=IOHIDManagerCreate(nullptr,0);
        if(!manager){error(kIOReturnNoMemory);return;}
        auto matches=CFArrayCreateMutable(nullptr,0,&kCFTypeArrayCallBacks);
        for(int pid:{0xc261,0xc262}){
            int vid=0x046d;
            auto v=CFNumberCreate(nullptr,kCFNumberIntType,&vid);
            auto p=CFNumberCreate(nullptr,kCFNumberIntType,&pid);
            const void* keys[]={CFSTR(kIOHIDVendorIDKey),CFSTR(kIOHIDProductIDKey)};
            const void* values[]={v,p};
            auto match=CFDictionaryCreate(nullptr,keys,values,2,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
            CFArrayAppendValue(matches,match);
            CFRelease(match);CFRelease(v);CFRelease(p);
        }
        IOHIDManagerSetDeviceMatchingMultiple(manager,matches);
        CFRelease(matches);
        IOHIDManagerRegisterDeviceMatchingCallback(manager,attach,this);
        IOHIDManagerRegisterDeviceRemovalCallback(manager,remove,this);
        IOHIDManagerRegisterInputReportCallback(manager,report,this);
        IOHIDManagerScheduleWithRunLoop(manager,CFRunLoopGetMain(),kCFRunLoopCommonModes);
        IOReturn rc=IOHIDManagerOpen(manager,0);
        if(rc)error(rc);
    }
    ~Wheel(){
        if(manager){
            IOHIDManagerUnscheduleFromRunLoop(manager,CFRunLoopGetMain(),kCFRunLoopCommonModes);
            IOHIDManagerClose(manager,0);
            CFRelease(manager);
        }
    }
};
#endif
}
