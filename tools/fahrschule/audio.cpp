// Render through the same OpenAL Soft mixer as the game without audio hardware.
#define AL_ALEXT_PROTOTYPES
#define USE_OPENAL
#include <AL/alext.h>
#include <cassert>
#include <cstdio>
#include <vector>
#include "School.h"
#include "StreetAudio.h"
int main(){
    auto device=alcLoopbackOpenDeviceSOFT(nullptr);
    assert(device);
    const ALCint attrs[]={ALC_FORMAT_CHANNELS_SOFT,ALC_STEREO_SOFT,
        ALC_FORMAT_TYPE_SOFT,ALC_SHORT_SOFT,ALC_FREQUENCY,44100,0};
    auto context=alcCreateContext(device,attrs);
    assert(context&&alcMakeContextCurrent(context));
    School::Cabin cabin;
    auto render=[&](float brake,float speed,bool indicator){
        cabin.update(.1f,brake,speed,indicator,false);
        short samples[8820];
        alcRenderSamplesSOFT(device,samples,4410);
        assert(alGetError()==AL_NO_ERROR&&alcGetError(device)==ALC_NO_ERROR);
        double energy=0;
        for(auto s:samples)energy+=double(s)*s;
        return std::sqrt(energy/8820);
    };
    double rest=render(1,0,false),rolling=render(0,30,false);
    double light=render(.2f,30,false),hard=render(1,30,false);
    render(0,0,false);
    double stopped=render(0,0,false),click=render(0,0,true);
    cabin.volume=0;
    render(1,30,false);
    double muted=render(1,30,true);
    printf("RMS rest %.1f rolling %.1f light %.1f full %.1f stopped %.1f indicator %.1f muted %.1f\n",
           rest,rolling,light,hard,stopped,click,muted);
    assert(rest<2&&rolling<2&&stopped<2&&muted<2);
    assert(light>20&&hard>2*light&&click>20);
    School::StreetAudio street;
    for(int i=0;i<14;i++){
        street.play(i,.6f,1,0,0,i<2?6:0);
        double rms=render(0,0,false);
        printf("Street voice %d RMS %.1f\n",i,rms);
        assert(rms>50);
        street.play(i,0,1);
        render(0,0,false);
        assert(render(0,0,false)<2);
        street.volume=0;
        street.play(i,.6f,1);
        assert(render(0,0,false)<2);
        street.volume=.55f;
    }
    // A four-cylinder four-stroke fires twice per revolution. Check the
    // rendered fundamental independently of OpenAL's requested pitch.
    for(float pitch:{.5f,1.f,2.f}){
        street.play(7,.5f,pitch);
        render(0,0,false);
        std::vector<short> pcm(88200);
        alcRenderSamplesSOFT(device,pcm.data(),44100);
        auto power=[&](float hz){
            double a=0,b=0;
            for(int i=0;i<44100;i++){
                double phase=i*hz*6.28318530718/44100;
                a+=pcm[2*i]*std::sin(phase);b+=pcm[2*i]*std::cos(phase);
                assert(std::abs(int(pcm[2*i]))<32767);
            }
            return a*a+b*b;
        };
        assert(power(50*pitch)>20*power(50*pitch+7));
        street.play(7,0,1);
        render(0,0,false);
        assert(render(0,0,false)<2);
    }
    street.close();
    cabin.close();
    alcMakeContextCurrent(nullptr);
    alcDestroyContext(context);
    alcCloseDevice(device);
    puts("PASS OpenAL loopback brake pressure, silence and indicator click");
}
