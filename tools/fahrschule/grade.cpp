#include "Grade.h"
#include "Practice.h"
#include "Powertrain.h"
#include <cassert>
#include <cstring>
using namespace School;
int main(){
    for(float slope:{0.f,.03f,.06f,.10f,.15f})for(int sign:{-1,1}){
        Grade g;
        float h[4]={sign*slope*2.6f,sign*slope*2.6f,0,0};
        for(int i=0;i<30;i++)g.sample(.02f,h,2.6f,0);
        assert(g.valid&&std::abs(g.slope-sign*slope)<.0001f);
        Practice p;
        p.begin(Practice::Hill,0,0,1,0,0);
        p.uphill=g.settled>.4f?sign:0;
        for(int i=1;i<=200;i++)p.update(.02,i*.02f*sign,0,1,0,3.6f*sign,0,0,0);
        for(int i=0;i<80;i++)p.update(.02,4*sign,0,1,0,0,1,0,0);
        assert((std::strncmp(p.result,"Pass",4)==0)==(slope>0));
        h[1]+=.15f;g.sample(.02,h,2.6,0);assert(!g.valid);
        h[1]=NAN;g.sample(.02,h,2.6,0);assert(!g.valid);
    }
    Thermal t;
    for(int i=0;i<2000;i++)t.step(.02f,60000,3900,25);
    assert(t.fade(350,300)<1);
    float hot=t.c;t.step(.02,0,3900,25);assert(t.c<hot);
    puts("PASS signed grades, flat rejection, missing contact, kerb, brake fade and cooling");
}
