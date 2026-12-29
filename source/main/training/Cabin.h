#pragma once
#ifdef USE_OPENAL
#include <AL/al.h>
#include <AL/alc.h>
#endif
namespace School {
// Two short, locally synthesized effects. Leave listener gain to RoR.
struct Cabin {
    float volume=.55f;
#ifdef USE_OPENAL
    ALuint sources[2]={},buffers[2]={};
    float timer=0;
    bool attempted=false;
    void close(){
        if(sources[0]&&alcGetCurrentContext()){
            alDeleteSources(2,sources);
            alDeleteBuffers(2,buffers);
        }
        sources[0]=0;attempted=false;
    }
    void update(float dt,float brake,float speed,bool indicator,bool test){
        if(!alcGetCurrentContext())return;
        if(!attempted){
            attempted=true;
            alGetError();
            alGenSources(2,sources);
            if(alGetError()!=AL_NO_ERROR)return;
            alGenBuffers(2,buffers);
            unsigned random=42;
            for(int i=0;i<2;i++){
                std::vector<short> wave(i?1800:22050);
                float last=0;
                for(unsigned j=0;j<wave.size();j++){
                    float t=j/22050.f;
                    random=1664525u*random+1013904223u;
                    float n=float(random>>16)/32768-1;
                    last+=.24f*(n-last);
                    wave[j]=i?18000*std::exp(-t*82)*(n+.6f*std::sin(t*4300)):
                        8800*(last+.13f*std::sin(t*6.2831853f*1770)*std::sin(t*6.2831853f*4));
                }
                alBufferData(buffers[i],AL_FORMAT_MONO16,wave.data(),wave.size()*2,22050);
                alSourcei(sources[i],AL_BUFFER,buffers[i]);
                alSourcei(sources[i],AL_SOURCE_RELATIVE,AL_TRUE);
                alSourcef(sources[i],AL_ROLLOFF_FACTOR,0);
            }
            alSourcei(sources[0],AL_LOOPING,AL_TRUE);
        }
        if(!sources[0])return;
        float gain=volume*brake*clamp(std::abs(speed)/8);
        alSourcef(sources[0],AL_GAIN,gain);
        alSourcef(sources[0],AL_PITCH,.78f+.36f*clamp(std::abs(speed)/35));
        ALint state=0;
        alGetSourcei(sources[0],AL_SOURCE_STATE,&state);
        if(gain>.003f&&state!=AL_PLAYING){
            alSourcePlay(sources[0]);
            alGetSourcei(sources[0],AL_SOURCE_STATE,&state);
            if(test)fprintf(stderr,"BRAKE_AUDIO playing=%d gain=%.3f error=%d\n",state==AL_PLAYING,gain,alGetError());
        }else if(gain<=.003f&&state==AL_PLAYING)alSourceStop(sources[0]);
        if(!indicator)timer=0;
        else if((timer-=dt)<=0){
            timer=.38f;
            alSourcef(sources[1],AL_GAIN,volume*.55f);
            alSourcePlay(sources[1]);
            if(test)fprintf(stderr,"INDICATOR_AUDIO error=%d\n",alGetError());
        }
    }
#else
    void close(){}
    void update(float,float,float,bool,bool){}
#endif
};
}
