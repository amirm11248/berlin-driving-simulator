#pragma once
#include "Cabin.h"
namespace School {
// Mono sources in world coordinates. RoR owns the OpenAL listener.
struct StreetAudio {
    float volume=.55f;
#ifdef USE_OPENAL
    ALuint voices[10]={},buffers[10]={};
    bool attempted=false;
    void close(){
        if(voices[0]&&alcGetCurrentContext()){
            alDeleteSources(10,voices);alDeleteBuffers(10,buffers);
        }
        voices[0]=0;attempted=false;
    }
    void open(){
        if(attempted||!alcGetCurrentContext())return;
        attempted=true;alGetError();alGenSources(10,voices);
        if(alGetError()!=AL_NO_ERROR){voices[0]=0;return;}
        alGenBuffers(10,buffers);
        for(int i=0;i<10;i++){
            std::vector<short> wave(44100);
            unsigned seed=920;
            float lp=0,slow=0;
            for(int j=0;j<44100;j++){
                seed=seed*1664525u+1013904223u;
                float n=float(seed>>16)/32768-1;
                lp+=.31f*(n-lp);slow+=.035f*(lp-slow);
                float t=j/22050.f;
                auto tone=[&](float hz){return std::sin(6.2831853f*hz*t);};
                float v;
                if(i==0)v=.37f*tone(65)+.19f*tone(130)+.08f*tone(195)+.55f*lp+slow;
                else if(i==1)v=.2f*tone(94)+.12f*tone(376)+.06f*tone(752)+lp*(.55f+.4f*std::pow(tone(2),12))+slow;
                else if(i==2)v=.42f*(tone(410)+tone(490))+.12f*(tone(820)+tone(980));
                else if(i==4)v=.8f*slow+.24f*lp;
                else if(i==5)v=(lp+.6f*tone(140))*std::exp(-t*45);
                else if(i==6)v=(.75f*tone(49)+slow)*std::exp(-t*9);
                else if(i==9)v=(.75f*n+.28f*tone(980))*(.2f+.8f*std::pow(tone(42),6))*std::exp(-t*14);
                else if(i==7){
                    // Two combustion pulses per revolution at a 1500 rpm reference.
                    float pulse=tone(50)+.52f*tone(100)+.23f*tone(150)+.12f*tone(200);
                    v=.52f*pulse*(1+.09f*tone(12.5f))+.18f*slow;
                }else if(i==8){
                    float intake=.34f*tone(100)+.24f*tone(150)+.18f*tone(250)+.09f*tone(350);
                    v=intake+.65f*(lp-slow)*(.55f+.4f*tone(50));
                }
                else v=(1.8f*lp+tone(69)) * std::exp(-t*11)+.4f*n*std::exp(-t*6)+slow*std::exp(-t*3);
                wave[j]=short(22000*clamp(v,-1.45f,1.45f));
            }
            alBufferData(buffers[i],AL_FORMAT_MONO16,wave.data(),88200,22050);
            alSourcei(voices[i],AL_BUFFER,buffers[i]);
            alSourcei(voices[i],AL_LOOPING,i<3||i==4||(i==7||i==8));
            alSourcei(voices[i],AL_SOURCE_RELATIVE,i>=2);
            alSourcef(voices[i],AL_REFERENCE_DISTANCE,5);
            alSourcef(voices[i],AL_ROLLOFF_FACTOR,i<2?1:0);
        }
    }
    void play(int i,float gain,float pitch,float x=0,float y=0,float z=0){
        if(!gain&&!attempted)return;
        open();if(!voices[0])return;
        ALuint v=voices[i];ALint state;
        alGetSourcei(v,AL_SOURCE_STATE,&state);
        if(gain<=0){if(state==AL_PLAYING&&(i<3||i==4||(i==7||i==8)))alSourceStop(v);return;}
        alSource3f(v,AL_POSITION,x,y,z);alSourcef(v,AL_GAIN,gain*volume);
        alSourcef(v,AL_PITCH,pitch);
        if(state!=AL_PLAYING||i==3||i==5||i==6)alSourcePlay(v);
    }
#else
    void close(){}
    void play(int,float,float,float=0,float=0,float=0){}
#endif
};
inline StreetAudio& streetAudio(){static StreetAudio audio;return audio;}
}
