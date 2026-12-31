#include "Visibility.h"
#include "Instructor.h"
#include "Grade.h"
#include "Manual.h"
#include "SchoolGame.h"
#include "Wheel.h"
#include "Vehicle.h"
#include "SolverScript.h"
#include "Driving.h"
#include "Practice.h"
#include "Pacing.h"
#include "Surface.h"
#include "Feedback.h"
#include "Cockpit.h"
#include "MirrorGeometry.h"
#include "OverlayWrapper.h"
#include "MacOS.h"
#include "Application.h"
#include "Actor.h"
#include "ActorManager.h"
#include "GameContext.h"
#include "Engine.h"
#include "SoundScriptManager.h"
#include "InputEngine.h"
#include "GfxScene.h"
#include "Terrain.h"
#include "Scenery.h"
#include "StreetAudio.h"
#include "Autobahn.h"
#include "Cabin.h"
#include "Collisions.h"
#include "CameraManager.h"
#include "AppContext.h"
#include <Ogre.h>
#include <imgui.h>
#include <fstream>
using namespace RoR;
using Ogre::Vector3;

namespace School {
static const bool replay=std::getenv("SCHULE_TEST")!=nullptr;
static Wheel wheel;
// Construct trace storage before the worker so teardown joins USB first.
[[maybe_unused]] static Trace& sessionTrace=tracer();
static Feedback feedback;
static bool motorConsent=false,motorArmed=false,emergencyLatched=false;
static double retryAfter=0,rampStart=0;
static int killChord=1;
static void emergencyStop(){emergencyLatched=true;motorConsent=motorArmed=false;feedback.stop();}
static void lostWheel(){motorConsent=motorArmed=false;feedback.stop();}
void shutdown(){motorConsent=motorArmed=false;feedback.close();}
static Stream keys;
static Selector selector;
static Manual manual;
static int routeCount=0;
static Vector3 route[32];
static bool startup=true, chase=false, accord=false;
static const bool pad=std::getenv("SCHULE_PAD")!=nullptr;
static bool direct=false,active=false,manualPause=true,menuReleased=false,resumeHeld=false;
static int actor=-1,step=-1;
static double previous=0,startTime=0,until=0;
static float speed=0,gap=15,lateral=0,yaw=0;
static Vector3 origin,axis,eye,look,forward,lastCameraBumper;
static Mirror mirrors[3];
static bool showMirrors=true,showMap=true;
static Cabin cabin;
static float fov=65,seat=0,mirrorRate=15,turnRate=1.25f;
static bool fullRange=true,automatic=false,hPattern=false;
static Practice practice;
static Review review;
static Instructor coach;
static int previousExercise=-1;
static unsigned previousStalls=0;
static float previousRollback=0;
static Guide guide;
static Drill drill;
static int selectedDrill=0;
static bool conflictActive=false;
static Budget budget;
static int powerProfile=0;
static bool autoPower=false,reviewing=false;
static float seatDepth=0,mirrorYaw[3]={},mirrorPitch[3]={},monitorWidth=53,monitorDistance=65;
static float streetLevel=1,reviewTime=0,roadVolume=.32f,engineVolume=1;
static const char* instruction="";
static int reviewView=1;
static bool slowPlay=false;
static int exercise=0;
static const char* exerciseNames[]={"Free drive","Reverse right around a corner","Reverse parallel parking","Forward bay or angled parking","Turn around","Emergency stop","Reverse bay parking","Anfahren am Berg"};
static Automatic gearbox;
static HillAssist hill;
static Grade support;
static Visibility glass;
static bool visibilityEffects=true,instrumentDetails=false,high=false,switches[7]={};
static bool hillEnabled=false;
static Cancel cancelSignal;
static int resolution=1,cap=30,range=320,thermal=0;
static float sideAngle=Optics::sideYaw,sideField=Optics::sideFov,centerField=Optics::centerFov;
static void graphics(){
    thermal=MacOS::ThermalState();
    int limit=cap;
    if(powerProfile==1||powerProfile==2)limit=30;
    if(powerProfile==3)limit=60;
    if(powerProfile!=4&&autoPower&&budget.tier>=3)limit=std::min(limit,30);
    if(manualPause&&!replay)limit=std::min(limit,20);
    if(App::gfx_fps_limit->getInt()!=limit)App::gfx_fps_limit->setVal(limit);
    if(std::getenv("SCHULE_CITY")){
        App::GetCameraManager()->GetCamera()->setFarClipDistance(range);
        App::GetGfxScene()->GetSceneManager()->setFog(Ogre::FOG_LINEAR,Ogre::ColourValue(.71,.76,.8),0,range*.58f,range*.99f);
    }
}
static std::string settingsPath(){return std::string(std::getenv("HOME"))+"/RigsOfRods/drive-v2.txt";}
static void saveSettings(){
    if(replay&&!std::getenv("SCHULE_PREF_TEST"))return;
    const auto path=settingsPath();
    if(!std::ifstream(path+".original")){
        std::ifstream existing(path);
        if(existing)std::ofstream(path+".original")<<existing.rdbuf();
    }
    std::ofstream out(path+".tmp");
    out<<seat<<" "<<fov<<" "<<showMirrors<<" "<<mirrorRate<<" "<<showMap<<" "
       <<cabin.volume<<" "<<turnRate<<" "<<rules().enabled<<" "<<fullRange<<" "<<feedback.gain<<" "<<feedback.enabled<<" "<<feedback.detail<<" "<<feedback.damping
       <<" "<<automatic<<" "<<hPattern<<" "<<resolution<<" "<<cap<<" "<<range<<" "<<sideAngle<<" "<<sideField<<" "<<centerField
       <<" "<<seatDepth<<" "<<monitorWidth<<" "<<monitorDistance<<" "<<streetLevel
       <<" "<<powerProfile<<" "<<autoPower<<" "<<killChord;
    for(int i=0;i<3;i++)out<<" "<<mirrorYaw[i]<<" "<<mirrorPitch[i];
    out<<" "<<roadVolume<<" "<<trafficDensity()<<" "<<engineVolume<<" "<<visibilityEffects<<" "<<instrumentDetails<<"\n";
    out.close();
    if(out)std::rename((path+".tmp").c_str(),path.c_str());
}
static void loadSettings(){
    if(replay&&!std::getenv("SCHULE_PREF_TEST"))return;
    std::ifstream in(settingsPath());
    if(in){
        in>>seat>>fov>>showMirrors>>mirrorRate>>showMap>>cabin.volume>>turnRate>>rules().enabled>>fullRange;
        float gain;bool enabled;
        if(in>>gain>>enabled && std::isfinite(gain)){feedback.gain=clamp(gain,0,.75f);feedback.enabled=true;}
        if(!(in>>feedback.detail>>feedback.damping>>automatic>>hPattern>>resolution>>cap>>range>>sideAngle>>sideField>>centerField))mirrorRate=15;
        if(in>>seatDepth>>monitorWidth>>monitorDistance>>streetLevel>>powerProfile>>autoPower>>killChord){
            seatDepth=clamp(seatDepth,-.18f,.18f);
            monitorWidth=clamp(monitorWidth,25,180);monitorDistance=clamp(monitorDistance,25,160);
            streetLevel=clamp(streetLevel);powerProfile=std::max(0,std::min(4,powerProfile));
            killChord=1;
            for(int i=0;i<3;i++){
                in>>mirrorYaw[i]>>mirrorPitch[i];
                mirrorYaw[i]=clamp(mirrorYaw[i],-12,12);mirrorPitch[i]=clamp(mirrorPitch[i],-8,8);
            }
        }
        if(in>>roadVolume)roadVolume=clamp(roadVolume);
        int density;
        if(in>>density&&density>=0&&density<=2)trafficDensity()=density;
        if(in>>engineVolume)engineVolume=clamp(engineVolume);
        in>>visibilityEffects>>instrumentDetails;
        if(sideAngle==16&&sideField==23){sideAngle=Optics::sideYaw;sideField=Optics::sideFov;}
        resolution=std::max(0,std::min(3,resolution));cap=cap==60?60:30;
        range=std::max(220,std::min(800,range));feedback.detail=clamp(feedback.detail,0,.5);feedback.damping=clamp(feedback.damping,0,.6);
        sideAngle=clamp(sideAngle,10,35);sideField=clamp(sideField,16,35);centerField=clamp(centerField,6,25);
        seat=clamp(seat,-.09,.16);fov=clamp(fov,15,85);mirrorRate=clamp(mirrorRate,10,60);
        cabin.volume=clamp(cabin.volume);turnRate=clamp(turnRate,.5,3);
    }
}
static double nextMirror=0,lastMirror[3]={},oldestMirror[3]={};
static float filtered=0;
static Controls c;

static const char* warning="";
static double contactUntil=0;
static bool severeContact=false;
static Stream& source(){return direct?wheel.input:keys;}
static void pause(){
    hill={};motorConsent=motorArmed=false;feedback.stop();
    keys.flush();wheel.input.flush();selector={};manual={};manualPause=true;menuReleased=resumeHeld=false;
}
void suspend(){
    shutdown();
    script().reset();rackBus().reset(-1);
    streetAudio().close();cabin.close();nearby().count=0;pause();active=false;
    for(auto& m:mirrors)if(m.camera)m.destroy(App::GetGfxScene()->GetSceneManager());
}
static void resume(){
    if(!replay&&MacOS::ThermalState()==3)return;
    reviewing=slowPlay=false;
    if(source().arm()){
        if(!startup)saveSettings();
        feedback.stop();manualPause=false;rampStart=now();
        if(!replay)graphics();
    }
}
static Vector3 bumper(ActorPtr a){return accord?(a->getNodePosition(221)+a->getNodePosition(222))*.5f:(a->getNodePosition(0)+a->getNodePosition(1))*.5f;}
static Vector3 heading(ActorPtr a){
    auto d=accord?a->GetCameraDir():bumper(a)-(a->getNodePosition(12)+a->getNodePosition(13))*.5f;
    d.y=0;return d.normalisedCopy();
}
static void park(ActorPtr a){
    encounterDrive().restart();
    nearby()={};
    if(replay)graphics();
    if(replay&&std::getenv("SCHULE_FPS"))App::gfx_fps_limit->setVal(std::atoi(std::getenv("SCHULE_FPS")));
    rules()=Rules();review.clear();guide.index=0;practice={};drill={};instruction="";
    feedback.physical=true;
    feedback.detail=.26f;feedback.damping=.21f;
    loadSettings();
    if(replay&&std::getenv("SCHULE_PREF_TEST")){
        fprintf(stderr,"PREF gain=%.2f detail=%.2f damping=%.2f resolution=%d cap=%d range=%d mirrors=%.0f\n",
            feedback.gain,feedback.detail,feedback.damping,resolution,cap,range,mirrorRate);
        fprintf(stderr,"MIXPREF road=%.2f engine=%.2f effects=%d details=%d\n",
            roadVolume,engineVolume,int(visibilityEffects),int(instrumentDetails));
        if(!std::strcmp(std::getenv("SCHULE_PREF_TEST"),"write")){
            feedback.gain=.32f;feedback.detail=.41f;feedback.damping=.16f;
            resolution=0;cap=30;range=290;mirrorRate=12;
            roadVolume=0;engineVolume=.37f;visibilityEffects=false;instrumentDetails=true;
            saveSettings();
        }
    }
    gearbox={};cancelSignal={};
    if(replay)hillEnabled=std::getenv("SCHULE_ASSIST")!=nullptr;
    if(replay)automatic=!std::strcmp(std::getenv("SCHULE_TEST"),"auto");
    assist()={};filtered=0;App::GetOverlayWrapper()->showDashboardOverlays(false,a);
    auto e=a->ar_engine;
    e->setAutoMode(SimGearboxMode::MANUAL);
    e->offStart();glass={};high=false;coach={};
    if(replay&&std::getenv("SCHULE_RAIN")){glass.rain=glass.night=instrumentDetails=true;glass.wiper=2;}
    manual={};support={};
    a->ar_parking_brake=true;
    a->ar_brake=1;
    actor=a->getInstanceId();
    script().reset();rackBus().reset(actor);
    pause();keys.disconnect();
    routeCount=0;
    int ver,n;
    std::ifstream path(std::string(std::getenv("HOME"))+"/RigsOfRods/strecke-v1.txt");
    if(path>>ver>>n&&ver==1&&n>=2&&n<=32){
        for(int i=0;i<n;i++){
            route[i].y=0;
            std::string name;
            if(!(path>>name>>route[i].x>>route[i].z))break;
            routeCount++;
        }
        if(routeCount!=n)routeCount=0;
    }
    previous=startTime=App::GetGameContext()->GetActorManager()->GetTotalTime();
    origin=bumper(a);axis=heading(a);yaw=0;
    fprintf(stderr,"SCHULE mass=%.1f radius=%.3f peak=%.1f idle=%.1f stall=%.1f final=%.3f first=%.3f\n",a->getTotalMass(),a->getAvgPropedWheelRadius(),e->getEngineTorque(),e->getIdleRPM(),e->getStallRPM(),e->getDiffRatio(),e->getGearRatio(1));
    fprintf(stderr,"SCHULE spawn %d nodes=%d position=%.2f %.2f %.2f axis=%.3f %.3f\n",actor,a->getNodeCount(),origin.x,origin.y,origin.z,axis.x,axis.z);
}
static Controls keyboard(float dt){
    auto key=[](OIS::KeyCode k){return App::GetInputEngine()->isKeyDown(k);};
    Controls v;
    v.clutch=clamp(keys.last.clutch+(key(OIS::KC_LSHIFT)?6.f:-.42f)*dt);
    v.brake=key(OIS::KC_SPACE)?1.f:key(OIS::KC_DOWN)?.55f:0;
    v.gas=key(OIS::KC_UP)?.32f:0;
    float target=float(key(OIS::KC_RIGHT))-float(key(OIS::KC_LEFT));
    float rate=dt*turnRate*(target==0&&!manualPause?clamp((std::abs(speed)-.3f)/18,0,1.8f):1.f);
    v.steer=keys.last.steer+clamp(target-keys.last.steer,-rate,rate);
    v.buttons=key(OIS::KC_S)*Start|key(OIS::KC_P)*Park|key(OIS::KC_X)*Neutral|
        key(OIS::KC_Y)*Reverse|key(OIS::KC_E)*Up|key(OIS::KC_Q)*Down|
        key(OIS::KC_V)*View|key(OIS::KC_M)*Menu|key(OIS::KC_J)*Left|key(OIS::KC_L)*Right;
    return v;
}
// Synthetic pedals exercise the same selector and real RoR simulation.
static int checkpoints=0;
static double lastGate=0;
static Controls recording(float t,Vector3 position,Vector3 direction,float rpm){
    Controls v;
    const char* mode=std::getenv("SCHULE_TEST");
    if(!std::strcmp(mode,"technique")){
        // Repeatable launch and stop using the ordinary button edge stream.
        if(t<.6f)return v;
        const char* exercise=std::getenv("SCHULE_TECHNIQUE");
        auto is=[&](const char* name){return exercise&&!std::strcmp(exercise,name);};
        v.clutch=1;v.brake=t<2.8f?.7f:0;
        if(t<1.95f)v.buttons=Start;
        else if(t<2.15f)v.buttons=Up;
        else if(t<2.4f)v.buttons=Park;
        else if(t<2.6f&&is("second"))v.buttons=Up;
        if(t>=2.8f){
            v.gas=is("dump")||is("gentle")?0:is("flare")?.6f:.26f;
            v.clutch=is("dump")?0:is("flare")?(t<4.4f?1.f:.64f):clamp(1-(t-2.8f)*(is("gentle")?.14f:.38f));
            if(is("gentle")){
                // Settle at the bite until the car catches up.
                float engagement=std::min(.275f,(t-2.8f)*.16f)+std::max(0.f,t-7)*.32f;
                v.clutch=clamp(1-engagement);
            }
            if(t>=6&&t<6.45f&&is("interrupt")){
                v.clutch=(keys.last.buttons&Up)?0:1;
                if(t>=6.08f)v.buttons=Up;
            }
            if(t>=9){v.gas=0;v.brake=.54f;v.clutch=is("late")?0:1;}
        }
        return v;
    }
    if(!std::strcmp(mode,"auto")){
        if(t<.6)return v;
        if(t<2)v.buttons=Start;
        else if(t<2.2)v.buttons=Up;
        else if(t<2.5)v.buttons=Park;
        if(t<2.6||t>13)v.brake=1;
        else v.gas=.55f;
        return v;
    }
    if(!std::strcmp(mode,"reverse")){
        if(t<.6)return v;
        v.clutch=clamp(1-(t-2.8f)*.38f);v.brake=t<2.6?.7f:0;
        if(t<2)v.buttons=Start;
        else if(t<2.2)v.buttons=Reverse;
        else if(t<2.4)v.buttons=Park;
        if(t>=2.7&&speed> -7)v.gas=.21;
        if(t>6){v.clutch=1;v.gas=0;v.brake=.65f;}
        return v;
    }
    if(!std::strcmp(mode,"gears")){
        if(t<.5f)return v;
        v.clutch=t<1?0:1;v.brake=1;
        if(t<.7f)v.buttons=Up;
        if(t>=1&&t<1.2)v.buttons=Up|Down;
        if(t>=1.5&&t<4.5){
            int k=int((t-1.5)*2);
            if(t-1.5-k*.5<.27)v.buttons=k<3?Up:Down;
        }
        if(t>=4.7&&t<5.55)v.buttons=Reverse;
        if(t>=5.8&&t<6.2)v.buttons=Up;
        return v;
    }
    if(!std::strcmp(mode,"mistakes")){
        // Try clutchless first, start in third against the brake, dump the
        // clutch and attempt an in-gear restart with the clutch still up.
        if(t<.6)return v;
        v.brake=1;
        if(t<1.8f)v.buttons=Start;
        else if(t<2.1f)v.buttons=Up;
        else if(t<3.8f){
            v.clutch=1;
            if((t>2.3f&&t<2.5f)||(t>2.8f&&t<3)||(t>3.3f&&t<3.5f))v.buttons=Up;
        }else if(t>4.5f&&t<6)v.buttons=Start;
        else if(t>=6){
            v.clutch=1;
            if(t<8)v.buttons=Start;
            else if(t<8.5f)v.buttons=Neutral;
            else if(t<9.5f){v.brake=0;v.buttons=Reverse;}
            else if(t>=10&&t<11)v.buttons=Reverse;
        }
        return v;
    }
    if(!std::strcmp(mode,"recovery")){
        if(t<.6)return v;
        if(t<5){
            v.clutch=(t<2.5||t>=3.5)?1:0;
            v.brake=1;
            if(t<2)v.buttons=Start;
            else if(t<2.3)v.buttons=Up;
            else if(t>=3.5&&t<3.8)v.buttons=Neutral;
            else if(t>=4)v.buttons=Start;
            return v;
        }
        t-=4;
    }
    if(t<.6)return v;
    if(t<.9&&std::getenv("SCHULE_CHASE"))v.buttons=View;
    v.clutch=clamp(1-(t-2.8f)*.38f);
    v.brake=t<2.6?.7f:0;
    if(t<2)v.buttons|=Start;
    else if(t<2.2)v.buttons=Up;
    else if(t<2.4)v.buttons=Park;
    if(t>3&&t<3.2)v.buttons|=Left;
    if(t>=2.7&&speed<7)v.gas=.21;
    if(t>=5&&t<6.4){
        if(!std::strcmp(mode,"right"))v.steer=.24f;
        if(!std::strcmp(mode,"left"))v.steer=-.24f;
    }
    if(!std::strcmp(mode,"encounter")&&t>=2.7f){
        v.buttons=0;
        v.gas=clamp((17-speed)*.05f,0,.32f);
        if(encounterDrive().started){v.gas=0;v.brake=.65f;v.clutch=1;}
        return v;
    }
    if(!std::strcmp(mode,"reverse-pad")){
        v.buttons=t<2?Start:t<2.8?Reverse:t<3?Park:0;
        v.brake=t<3.1||t>9?.75f:0;
        v.clutch=t>9?1:clamp(1-(t-3.1f)*.38f);
        v.gas=t>3.1&&t<8?.23f:0;
        return v;
    }
    if(!std::strcmp(mode,"brake")){
        static float target=std::getenv("SCHULE_KMH")?std::atof(std::getenv("SCHULE_KMH")):30;
        static bool stopping=false;
        if(t>3.5)v.gas=target>30?.95f:.48f;
        if(target>30&&t>=6&&t<6.45f){v.clutch=1;v.gas=0;if(t>6.1f)v.buttons=Up;}
        if(speed>=target)stopping=true;
        if(stopping){v.gas=0;v.brake=1;v.clutch=1;v.buttons=0;}
        return v;
    }
    if(!std::strcmp(mode,"hill-start")){
        // Scripted driver only. Preload at the bite and release the chosen
        // brake once the clutch can carry the grade. Never set vehicle speed.
        bool parkHold=std::getenv("SCHULE_PARK")!=nullptr;
        bool assistHold=std::getenv("SCHULE_ASSIST")!=nullptr;
        float grade=std::max(0.f,support.slope);
        float release=3.64f;
        v.buttons=0;
        if(t<2)v.buttons=Start;
        else if(t<2.2f)v.buttons=Up;
        else if(parkHold?(t>=release&&t<release+.20f):t<2.4f)v.buttons=Park;
        v.brake=t<(parkHold?2.6f:assistHold&&grade>.025f?3.1f:release)?.72f:0;
        float bite=.39f+.52f*grade;
        float engagement=bite*clamp((t-2.95f)/.75f);
        if(t>release)engagement+=clamp((speed-4)/8)*(1-bite);
        v.clutch=1-engagement;
        float demand=.42f+grade*1.6f+(1650-rpm)*.0004f;
        v.gas=t>2.65f?clamp(demand,0,.78f)*clamp((16-speed)/4):0;
        if(t>=10){v.brake=.72f;v.gas=0;v.clutch=1;}
        return v;
    }
    if(!std::strcmp(mode,"open")){
        if(std::getenv("SCHULE_PARK")&&t>=2.2f){
            v=padInput(std::max(0.f,t-2.5f),false);
            if(t>=4.1f&&t<4.4f)v.buttons=Park;
            return v;
        }
        if(t>=2.5f&&std::getenv("SCHULE_ASSIST"))return padInput(t-2.5f,false);
        if(t>=2.5f){
            auto& replayScript=script();
            replayScript.owner=actor;
            replayScript.sweep=std::getenv("SCHULE_SWEEP")!=nullptr;
            return padInput(replayScript.elapsed,replayScript.sweep);
        }
        return v;
    }
    if(!std::strcmp(mode,"route")){
        static Vector3 gates[64];
        static int count=0;
        if(!count&&std::getenv("SCHULE_ROUTE")){
            std::ifstream path(std::getenv("SCHULE_ROUTE"));
            while(count<64&&path>>gates[count].x>>gates[count].z){gates[count].y=0;++count;}
        }
        if(!count||t<3)return v;
        position.y=0;
        auto target=gates[checkpoints%count]-position;
        if(target.length()<5){
            ++checkpoints;lastGate=t;
            target=gates[checkpoints%count]-position;
        }
        auto side=direction.crossProduct(Vector3::UNIT_Y);
        float angle=std::atan2(target.dotProduct(side),target.dotProduct(direction));
        v.steer=clamp(angle*1.6f,-1,1);
        // Only slow for a bend. Intermediate gates on a straight are
        // measuring points, not junctions requiring a turn.
        auto next=gates[(checkpoints+1)%count]-gates[checkpoints%count];
        bool bend=next.dotProduct(direction)<.9f*next.length();
        float desired=std::abs(angle)>.15f||(bend&&target.length()<15)?11:29;
        auto& traffic=nearby();
        V junction(64+128*std::round((position.x-64)/128),0,64+128*std::round((position.z-64)/128));
        float distance=(junction-position).dotProduct(direction)-10;
        if(traffic.phase>=0&&mustStop(Phase(traffic.phase),distance,speed/3.6f))
            desired=std::min(desired,3.6f*approach(desired/3.6f,distance-.4f));
        if(traffic.ttc<1.4f)desired=0;
        for(int i=0;i<traffic.count;i++){
            auto& car=traffic.cars[i];
            auto delta=car.center-position;
            if(delta.dotProduct(direction)>0&&delta.length()<car.halfLength+4+speed*.4f&&
               std::abs(delta.dotProduct(side))<car.halfWidth+1)desired=0;
        }
        // Offset closed-throttle drag on the straight, lift before braking.
        v.gas=clamp((desired-speed)*.09f+(desired>20?.27f:0.f),0,.55f);
        v.brake=clamp((speed-desired)*.08f,0,.65f);
        if(v.brake>0)v.gas=0;
        if(desired<.25f){v.brake=.6f;v.clutch=1;}
        else if(t>5){
            // Scripted driver presses the clutch before braking below idle
            // speed, then feeds it back through the bite on departure.
            float launch=clamp(.64f-.025f*speed-.12f*std::max(0.f,speed-6));
            v.clutch=(desired<8 && speed<10 && speed>desired)?1.f:launch;
            if(rpm<650)v.clutch=1;
            if(rpm<300){v.buttons=Start;v.brake=.6f;v.gas=0;}
        }
        return v;
    }
    if(!std::strcmp(mode,"circle-left")){
        if(t>3)v.steer=-1;
        return v;
    }
    if(!std::strcmp(mode,"circle")||!std::strcmp(mode,"skid")||!std::strcmp(mode,"stop50")){
        bool circle=!std::strcmp(mode,"circle"), skid=!std::strcmp(mode,"skid");
        if(circle){if(t>3)v.steer=1;return v;}
        if(t>3.5)v.gas=.95f;
        if(t>=6&&t<6.45f){v.clutch=1;v.gas=0;if(t>6.1f)v.buttons=Up;}
        static bool stop=false;
        if(speed>=50)stop=true;
        static float turnStart=-1;
        if(skid&&stop){
            if(turnStart<0)turnStart=t;
            v.steer=clamp((t-turnStart)*.055f);
            v.gas=speed<52?.72f:0;
        }
        else if(!skid&&stop){v.clutch=1;v.gas=0;v.brake=1;}
        return v;
    }
    if(!std::strcmp(mode,"abs")||!std::strcmp(mode,"swerve")){
        static float approach=-1;
        if(speed>=32&&approach<0)approach=t;
        if(t>3.5)v.gas=.8f;
        if(approach>=0){
            if(t-approach>=.45f){v.clutch=1;v.gas=0;v.brake=1;}
            if(!std::strcmp(mode,"swerve")&&t-approach<.4f)v.steer=.64f;
        }
        return v;
    }
    static bool braking=false;
    braking|=gap<.5f+speed*speed/105.f;
    if(braking){v.clutch=1;v.brake=.55;v.gas=0;}
    return v;
}
static void manualShift(ActorPtr a,int next,Controls c,double time,bool stick){
    auto e=a->ar_engine;
    if(next==e->getGear()||next< -1||next>e->getNumGears())return;
    if(e->driveModel.active){
        auto& m=e->driveModel;
        m.box.request(e->getGear(),next,next?e->getGearRatio(next)*e->getDiffRatio():0,
            e->hubRPM(),speed,c.gas,vehicle(a->ar_filename).clutch.capacity(1-c.clutch)*m.factor(),
            e->trainingTorqueNm,!stick||c.brake>=.2f);
        return;
    }
    float target=next?speed*e->getGearRatio(next)*e->getDiffRatio()/(vehicle(a->ar_filename).radius*6.283185f*.06f):0;
    if(auto reason=manual.blocked(next,c,speed,e->getRPM(),target,e->getShiftUpRPM(),stick)){
        warning=reason;until=time+2;
        return;
    }
    e->setManualClutch(c.clutch);
    e->shiftTo(next);
}
static void shift(ActorPtr a,int request,Controls at,double time){
    auto e=a->ar_engine;
    int g=e->getGear();
    int next=(request&Down)?g-1:g+1;
    if(!automatic){
        manualShift(a,request&Neutral?0:request&Reverse?-1:next,at,time,false);
        return;
    }
    float predicted=next>0&&next<=e->getNumGears()?std::abs(speed)*e->getGearRatio(next)*e->getDiffRatio()/(vehicle(a->ar_filename).radius*6.283185f*.06f):0;
    int target=selector.target(g,request,at.clutch,speed,e->getNumGears(),predicted,e->getShiftUpRPM());
    if(*selector.warning){warning=selector.warning;until=time+1.6;}
    if(target==g)return;
    e->setManualClutch(at.clutch);
    e->shiftTo(target);
    if(e->getGear()!=target){warning="Gear not engaged";until=time+1.6;}
}
bool drive(ActorPtr a,float frame){
    if(!std::getenv("FAHRSCHULE")||!a->ar_engine)return false;
    auto spec=vehicle(a->ar_filename);
    if(!spec.supported(a->getNodeCount(),a->ar_num_wheels)){
        if(active&&a==App::GetGameContext()->GetPlayerActor())suspend();
        return false;
    }
    auto e=a->ar_engine;
    if(a!=App::GetGameContext()->GetPlayerActor()){
        a->ar_brake=1;e->autoSetAcc(0);e->setManualClutch(1);e->SetStarterInput(false);
        return true;
    }
    active=true;
    if(!manualPause&&!replay)budget.update(frame,std::max(1,App::gfx_fps_limit->getInt()),thermal);
    accord=a->ar_filename=="accord.truck";
    if(actor!=a->getInstanceId()||rackBus().owner!=a->getInstanceId()){
        auto hub=[&](int i){
            const auto& w=a->ar_wheels[i];
            return w.wh_axis_node_0->RelPosition.midPoint(w.wh_axis_node_1->RelPosition);
        };
        float wheelbase=hub(0).midPoint(hub(1)).distance(hub(2).midPoint(hub(3)));
        float span=hub(0).distance(hub(1));
        if(!(std::abs(wheelbase-spec.wheelbase)<.15f&&span>1.2f&&span<1.8f&&
             std::abs(a->getAvgPropedWheelRadius()-spec.radius)<.04f)){
            fprintf(stderr,"Unsupported school geometry %.3f x %.3f. Disabling helpers.\n",wheelbase,span);
            suspend();return false;
        }
        shutdown();park(a);
    }
    if(a->ar_state==ActorState::LOCAL_REPLAY){
        script().reset();e->driveModel.box.cancel();keys.flush();wheel.input.flush();
        if(motorArmed||motorConsent)shutdown();
        return true;
    }
    double time=App::GetGameContext()->GetActorManager()->GetTotalTime();
    float dt=clamp(time-previous,0,.1);previous=time;
    auto f=heading(a),p=bumper(a);
    static Vector3 lastBumper=Vector3::ZERO;
    if(lastBumper.squaredDistance(p)>25&&time-startTime>.5&&!replay)pause();
    lastBumper=lastCameraBumper=p;
    auto right=f.crossProduct(Vector3::UNIT_Y);
    speed=3.6f*f.dotProduct(a->getVelocity());
    if(time-startTime<.5)speed=0;
    filtered+=(speed-filtered)*clamp(dt/(.055f+dt));
    float angleRad=0;
    if(replay){
        auto side=axis.crossProduct(Vector3::UNIT_Y);
        angleRad=std::atan2(f.dotProduct(side),f.dotProduct(axis));
        gap=15-axis.dotProduct(p-origin)-.87f*std::abs(std::sin(angleRad));
        lateral=side.dotProduct(p-origin);
    }
    Region trainingTick("training");
    if(!direct)keys.submit(replay?recording(time-startTime,p,f,e->getRPM()):keyboard(dt),now());
    auto& s=source();
    if(replay&&time-startTime<.5)resume();
    if(tracing())tracer().push({"input",now(),{s.reportTime,double(s.seq),double(s.generation)}});
    bool focusChanged=!replay&&MacOS::ConsumeFocusChange();
    bool loading=actor>=0&&time-startTime<.5&&!e->isRunning()&&a->getParkingBrake()&&!direct;
    if((!manualPause&&(!s.armed||s.overflow))||(!replay&&((frame>.25&&!loading)||focusChanged)))pause();
    if(startup){
        startup=false;
        if(!direct&&s.seen&&s.last.neutral())resume();
    }
    if(manualPause&&s.seen&&step<0){
        if(!(s.last.buttons&Menu))menuReleased=true;
        if(menuReleased&&(s.last.buttons&Menu))resumeHeld=true;
        if(resumeHeld&&s.last.neutral()){resume();resumeHeld=false;}
    }
    const Controls applied=c;
    const float appliedEngagement=e->getClutch();
    c=s.armed?s.last:Controls{};
    if(direct&&fullRange&&!manualPause){
        auto cal=wheel.calibration;
        cal.left=0;cal.right=65535;
        c.steer=cal.apply(wheel.input.raw).steer;
    }
    if(motorArmed&&feedback.mode==Feedback::Failed){
        shutdown();retryAfter=now()+2;
        warning="G920 motor unavailable. Stop and center wheel to retry.";until=time+4;
    }
    if(direct&&(App::GetInputEngine()->isKeyDown(OIS::KC_F8)||s.kill)){
        emergencyStop();s.kill=false;
        warning="Force feedback stopped. Restart to reset.";until=time+4;
    }
    auto& model=e->driveModel;
    model.active=!automatic&&!std::getenv("SCHULE_LEGACY")&&!std::getenv("SCHULE_STOCK_CLUTCH");
    if(!model.active)model.box.cancel();
    if(model.active&&SOUND_GET_STATE(a,SS_TRIG_ENGINE)){SOUND_STOP(a,SS_TRIG_ENGINE);}
    if(c.buttons&Menu)pause();
    for(int i=0;i<s.count;i++){
        auto edge=s.edges[i];
        if(!replay&&now()-edge.time>.2){pause();break;}
        if(edge.press&Menu){pause();break;}
        if(edge.press&View)chase=!chase;
        if(edge.press&Park)a->parkingbrakeToggle();
        for(int flag:{Left,Right})if(edge.press&flag){
            auto blink=flag==Left?BLINK_LEFT:BLINK_RIGHT;
            a->setBlinkType(a->getBlinkType()==blink?BLINK_NONE:blink);
        }
        if(direct&&hPattern&&!automatic){
            if(edge.gates>=0){
                int next=gate(edge.gates);
                if(next< -1||next>e->getNumGears()){
                    if(model.active)model.box.reject(Transmission::Invalid);
                    manual.lastGate=-2;
                }else if(manual.changed(next)){
                    // A real lever crosses neutral on the way to its gate.
                    // Preserve the second edge if both arrived in one frame.
                    if(model.active&&model.box.phase==Transmission::Unload&&!model.box.target&&next)
                        model.box.cancel();
                    manualShift(a,next,edge.at,time,true);
                }
            }
            continue;
        }
        int request=edge.press&(Up|Down|Neutral);
        if(!direct&&(edge.press&Reverse))request=Reverse;
        if(!request||request==(Up|Down))continue;
        int gear=e->getGear();
        if(automatic){
            if(request==Down&&gear>0)request=Neutral;
            if(request==Up&&gear>0)continue;
            edge.at.clutch=1;
        }
        if(request==Down&&gear==0)request=Reverse;
        if(request==Reverse&&gear!=0)continue;
        if(automatic&&(request==Reverse||(gear==0&&request==Up))&&
           (std::abs(speed)>=.5f||edge.at.gas>.05f)){
            warning="Stop and release accelerator before selecting a direction";
            until=time+2;
            continue;
        }
        shift(a,request,edge.at,time);
        if(automatic&&gear!=e->getGear())gearbox.pedal=1;
    }
    s.count=0;

    static bool heldM=false;
    bool pressedM=App::GetInputEngine()->isKeyDown(OIS::KC_M);
    if(direct && pressedM && !heldM){
        if(!manualPause)pause();
        else if(step<0)resume();
    }
    heldM=pressedM;
    if((direct && !manualPause && s.armed)||replay){
        // Both school rigs list the front pair first. Resolve left/right
        // spatially because their node ordering differs.
        if(a->ar_num_wheels<2||a->ar_wheels[0].wh_is_detached||a->ar_wheels[1].wh_is_detached||a->isBeingReset()){
            feedback.stop();
        }else{
            int ri=(a->ar_wheels[0].wh_axis_node_0->RelPosition-a->ar_wheels[1].wh_axis_node_0->RelPosition).dotProduct(right)>0?0:1;
            auto& rw=a->ar_wheels[ri];
            auto& lw=a->ar_wheels[1-ri];
            auto rise=[](decltype(rw) w){return .5f*(w.wh_axis_node_0->Velocity.y+w.wh_axis_node_1->Velocity.y);};
            FrontAxle axle{a->GetFFbHydroForces(),-rw.debug_force.y,-lw.debug_force.y,rise(rw),rise(lw)};
            if(replay&&std::getenv("SCHULE_SURFACE")){
                for(int i=0;i<2;++i){
                    auto hub=a->ar_wheels[i].wh_axis_node_0->AbsPosition;
                    fprintf(stderr,"RELIEF,%.4f,%d,%.4f,%.4f,%.6f,%.4f\n",time-startTime,i,hub.x,hub.z,relief(hub.x,hub.z),i==ri?axle.rightRise:axle.leftRise);
                }
            }
            if(!replay&&motorConsent&&!emergencyLatched&&!motorArmed&&wheel.device&&feedback.gain>0&&
               now()>=retryAfter&&std::abs(speed)<.5f&&std::abs(c.steer)<.08f){
                feedback.open(wheel.device);motorArmed=true;rampStart=now();
            }
            if(!replay&&motorArmed&&feedback.mode!=Feedback::Off){
                if(feedback.mode==Feedback::Opening)rampStart=now();
                feedback.submit(c.steer,speed,dt,axle,s.rate,s.reportTime,s.seq,false,
                    clamp(float(now()-rampStart)/1.5f));
            }
            else if(replay&&axle.valid()&&dt>0){
                static SteeringFeel preview;
                static uint64_t generation=0;
                int level=preview.level;
                while(true){
                    auto window=rackBus().pop();
                    if(!window.serial)break;
                    if(generation!=window.generation){preview={};preview.previous=window.steer;generation=window.generation;}
                    axle=axleFrom(window);
                    level=replayWindow(preview,window,NAN,feedback.gain,feedback.damping,feedback.detail,feedback.physical);
                    if(std::getenv("SCHULE_FIXTURE")||std::getenv("SCHULE_SWEEP")){
                        fprintf(stderr,"LINKAGE,%llu,%.5f,%.5f,%.5f\n",(unsigned long long)window.tick,
                            window.steer*450,window.roadAngle/Optics::rad,window.idealNm);
                        for(auto contact:{&window.left,&window.right}){
                            fprintf(stderr,"CONTACT,%llu,%d,%.3f,%.3f,%.3f,%.5f,%.5f,%.5f,%.5f,%.5f,%.4f,%.4f\n",
                                (unsigned long long)window.tick,contact==&window.right,contact->normal,contact->longitudinalN,
                                contact->lateralN,contact->camberRad,contact->relativeRise,contact->rise,
                                contact->slipAngle(),contact->slipRatio(),p.x,p.z);
                        }
                        fprintf(stderr,"WINDOW,%llu,%.6f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%d,%d,%d\n",
                            (unsigned long long)window.tick,window.published,window.speed,window.rack,
                            window.left.slipAngle(),window.right.slipAngle(),preview.rackChannel,
                            preview.roadChannel,preview.dampingChannel,level,preview.clipped,preview.limited);
                    }
                }
                fprintf(stderr,"RACK,%.4f,%.2f,%.3f,%.4f,%.3f,%.3f,%.3f,%.3f,%d,%.4f\n",time-startTime,speed,c.steer,axle.rack,axle.rightLoad,axle.leftLoad,axle.rightRise,axle.leftRise,level,preview.road);
            }
        }
    }
    a->ar_physics_paused=manualPause;
    if(manualPause){model.box.cancel();c={};c.brake=1;c.clutch=1;}
    if(!manualPause){
        int signal=a->getBlinkType()==BLINK_LEFT?-1:a->getBlinkType()==BLINK_RIGHT?1:0;
        if(cancelSignal.update(signal,c.steer))a->setBlinkType(BLINK_NONE);
        int gear=e->getGear();
        if(automatic){
            c.clutch=1;

            int next=gearbox.select(gear,e->getNumGears(),e->getRPM(),speed,c.gas,c.brake,dt);
            if(next!=gear){e->setManualClutch(1);e->shiftTo(next);gearbox.pedal=1;}
            c.clutch=gearbox.clutch(e->getGear(),speed,c.gas,c.brake,dt,e->getRPM());
        }
        if(!automatic&&e->isRunning()){
            auto hint=manual.update(dt,c,e->getGear(),speed,e->getRPM(),std::max(1.f,e->getIdleRPM()),
                e->getRPM()-e->getInputShaftRPM(),e->trainingClutch.torque);
            if(!model.active&&hint&&time>=until){warning=hint;until=time+2;}
        }else manual={};
    }
    static unsigned seenReject=0;
    if(model.box.rejected!=seenReject){
        seenReject=model.box.rejected;
        if(seenReject){
            auto why=model.box.failure;
            if(why==Transmission::Drag||why==Transmission::Interrupted)manual.rasp=.6f;
            warning=why==Transmission::Invalid?"Invalid gate. Return to neutral.":
                why==Transmission::Direction?"Stop before changing direction":
                why==Transmission::Busy?"Shift in progress. Reselect.":
                why==Transmission::Timeout?"Synchronizer timed out. Reselect.":"Clutch dragging. Disengage and reselect.";
            until=time+2;
        }
    }
    e->setManualClutch(c.clutch);
    e->autoSetAcc(c.gas);
    bool sweepSound=false;
    if(!manualPause){
        model.grip=glass.rain?.65f:1;
        model.accessoryA=(a->getHeadlightsVisible()?10.f:0.f)+(a->getSideLightsVisible()?2.f:0.f)+
            (e->hasContact()?float(glass.wiper!=0)*3+float(glass.demist)*8:0);
        if(!replay){
            auto input=App::GetInputEngine();
            auto edge=[&](int i,OIS::KeyCode k){
                bool held=input->isKeyDown(k),pressed=held&&!switches[i];switches[i]=held;return pressed;
            };
            if(edge(0,OIS::KC_W))glass.wiper=(glass.wiper+1)%4;
            if(edge(1,OIS::KC_U))glass.washer=1.4f;
            if(edge(2,OIS::KC_G))glass.demist=!glass.demist;
            if(edge(3,OIS::KC_Z))a->toggleBlinkType(BLINK_WARN);
            if(edge(4,OIS::KC_N))a->toggleHeadlights();
            if(edge(5,OIS::KC_K))high=!high;
            if(edge(6,OIS::KC_I)){
                e->toggleContact();
                if(!e->hasContact()&&e->isRunning())e->stopEngine();
            }
            a->setHighBeamsVisible((high&&a->getHeadlightsVisible())||input->isKeyDown(OIS::KC_F));
        }
        sweepSound=glass.step(dt,e->hasContact(),speed);
    }
    bool crank=(c.buttons&Start)&&!e->isRunning()&&(e->getGear()==0||(c.clutch>=.95&&c.brake>=.2));
    static bool wasRunning=false;
    if(time-startTime<.5)wasRunning=false;
    if(!manualPause&&wasRunning&&!e->isRunning()&&e->hasContact()){
        warning="Stalled. Clutch and brake, then hold Start.";until=time+3;
    }
    bool stallCue=wasRunning&&!e->isRunning()&&e->hasContact();
    wasRunning=e->isRunning();
    if(!manualPause&&(c.buttons&Start)&&!crank&&!e->isRunning()){
        warning="Select neutral or hold clutch and brake";until=time+1;
    }
    if(crank&&!e->hasContact())e->toggleContact();
    e->SetStarterInput(crank);
    a->ar_brake=c.brake;
    if(!manualPause){
        float heights[4];
        for(int i=0;i<4;i++){
            const auto& w=a->ar_wheels[i];
            float total=0,y=0;
            for(int j=0;j<w.wh_num_nodes&&!w.wh_is_detached;j++){
                auto n=w.wh_nodes[j];
                if(!n->nd_has_ground_contact&&!n->nd_has_mesh_contact)continue;
                float weight=-n->nd_last_collision_force.y;
                if(weight>0){total+=weight;y+=weight*n->RelPosition.y;}
            }
            heights[i]=total>10?y/total:NAN;
        }
        support.sample(dt,heights,spec.wheelbase,speed);
        if(hillEnabled){
            float demand=a->getTotalMass()*9.81f*std::abs(support.slope)*spec.radius/std::max(.1f,std::abs(e->getDriveRatio()));
            a->ar_brake=hill.apply(dt,c.brake,speed,support.slope,e->getGear(),c.clutch,e->trainingTorqueNm,a->getParkingBrake(),e->isRunning(),demand);
        }else hill={};
    }
    auto& sounds=streetAudio();
    {
    Region audioRegion("audio");
    sounds.volume=cabin.volume*roadVolume;
    static int lastGear=0;
    static bool lastPark=true;
    if(sweepSound)sounds.play(13,.25f,1);
    sounds.play(10,!manualPause&&crank&&model.active&&model.available()?.31f:0,.75f+clamp(e->getRPM()/1200));
    sounds.play(11,!manualPause&&assist().abs>0&&c.brake>.1f?.24f:0,1);
    if(!manualPause&&lastPark!=a->getParkingBrake())sounds.play(12,.32f,1);
    lastPark=a->getParkingBrake();
    if(roadVolume>0&&!manualPause){
        auto& l=a->ar_wheels[0];auto& r=a->ar_wheels[1];
        float load=clamp(-(l.debug_force.y+r.debug_force.y)/3000);
        float heave=std::abs(l.wh_axis_node_0->Velocity.y+r.wh_axis_node_0->Velocity.y)*.5f;
        sounds.play(4,clamp(std::abs(speed)/25)*load*(.18f+.32f*clamp(heave)),.7f+clamp(std::abs(speed)/60));
        if(e->getGear()!=lastGear&&model.box.phase==Transmission::Idle)sounds.play(5,.25f,1);
        if(manual.rasp>.03f)sounds.play(9,.36f*manual.rasp,.7f+.6f*manual.rasp);
        if(stallCue)sounds.play(6,.38f,1);
    }else sounds.play(4,0,1);
    manual.rasp=0;
    lastGear=e->getGear();
    sounds.volume=cabin.volume*streetLevel;
    float rev=clamp(e->getRPM()/1500.f,.25f,5.f);
    float engine=(!manualPause&&e->isRunning())?1.f:0.f;
    sounds.volume=cabin.volume*engineVolume;
    if(model.active&&model.cut)engine*=.35f;
    sounds.play(7,engine*(1+manual.rough*.55f*std::sin(time*rev*157))*(.33f+.19f*c.gas),rev);
    sounds.play(8,engine*(.035f+(accord?.50f:.39f)*c.gas)*clamp(rev*.65f),rev);
    sounds.volume=cabin.volume*streetLevel;
    bool horn=!manualPause&&(!replay?App::GetInputEngine()->isKeyDown(OIS::KC_H):std::getenv("SCHULE_AUDIO")&&time-startTime>2&&time-startTime<3);
    sounds.play(2,horn?.68f:0,1);
    static unsigned oldContacts=0;
    static double nextCrash=0;
    unsigned hits=contacts();
    if(hits!=oldContacts&&time>nextCrash&&!manualPause){
        severeContact=std::abs(speed)>5||(time<contactUntil&&severeContact);
        contactUntil=time+3;
        sounds.play(3,clamp(std::abs(speed)/24,.14f,1),1);nextCrash=time+.55;
    }
    oldContacts=hits;
    cabin.update(dt,manualPause||std::abs(speed)<.5f?0:c.brake,speed,!manualPause&&a->getBlinkType()!=BLINK_NONE,replay);
    }
    const unsigned hits=contacts();
    a->ar_hydro_dir_command=c.steer*.96f;
    a->ar_hydro_speed_coupling_active=false;
    float angle=c.hat==6?105:c.hat==2?-105:c.hat==4?180:c.hat==0?165:0;
    if(!replay&&!manualPause){
        auto input=App::GetInputEngine();
        if(input->isKeyDown(OIS::KC_B))angle=180;
        else if(input->isKeyDown(OIS::KC_R))angle=165;
        else if(input->isKeyDown(OIS::KC_A))angle=105;
        else if(input->isKeyDown(OIS::KC_D))angle=-105;
    }
    if(yaw==180&&angle!=180)yaw=angle;
    yaw+=(angle-yaw)*clamp(dt*16);
    forward=f;
    if(!manualPause&&practice.running){
        auto center=p-f*2.27f;
        practice.update(dt,center.x,center.z,f.x,f.z,speed,c.brake,yaw,
            a->getBlinkType()==BLINK_LEFT?-1:a->getBlinkType()==BLINK_RIGHT?1:0,nearby().conflictId);
    }
    auto& scenario=encounterDrive();
    if(!manualPause&&!automatic&&model.active){
        EvidenceFrame frame;
        frame.time=time-startTime;frame.energy=e->trainingClutchJ;frame.pedals=applied;frame.x=p.x;frame.z=p.z;
        frame.speed=speed;frame.rpm=e->getRPM();frame.slip=e->getRPM()-model.box.shaft*9.5492966f;
        frame.gear=e->getGear();frame.prior=model.box.prior;frame.target=model.box.target;frame.top=e->getNumGears();
        frame.reason=model.box.failure;frame.rejected=model.box.rejected;frame.shifting=model.box.phase!=Transmission::Idle;
        frame.capacity=e->trainingClutch.capacity;frame.torque=e->trainingTorqueNm;frame.temp=model.plate.c;
        frame.pressure=model.pressure;
        for(auto& rotor:model.rotor)frame.rotor=std::max(frame.rotor,rotor.c);
        frame.key=e->hasContact();frame.running=e->isRunning();frame.park=a->getParkingBrake();
        frame.grade=support.slope;frame.assist=hillEnabled&&hill.remaining>0;
        frame.hits=hits;frame.conflict=nearby().conflictId>=0&&nearby().ttc>0&&nearby().ttc<1.5f;
        frame.slipControl=assist().tc>0||assist().esc>0||assist().abs>0;
        frame.blocked=(c.buttons&Start)&&!frame.running&&!crank;
        frame.hot=(c.buttons&Start)&&!frame.running&&!model.available();
        unsigned before=coach.count;
        coach.update(frame);
        for(unsigned n=before;n<coach.count;n++){
            auto& event=coach.events[n%coach.events.size()];
            auto& cue=cues[event.cue];
            const char* text=guide.english?cue.en:cue.de;
            if(replay)fprintf(stderr,"LESSON,%.3f,%s,%d,%.2f,%.2f,%.2f,%.2f\n",frame.time,cue.id,frame.gear,frame.rpm,frame.slip,frame.torque,frame.energy);
            else{
                review.note(frame.time,cue.priority,text);
                if(guide.mode==1&&!frame.conflict&&time>=until){warning=text;until=time+2;}
            }
        }
    }
    if(!manualPause&&!replay&&(practice.kind||guide.mode||drill.selection||scenario.kind||model.active)){
        Snapshot snap{};
        snap.time=time-startTime;snap.x=p.x;snap.z=p.z;snap.fx=f.x;snap.fz=f.z;
        snap.speed=speed;snap.pedals=c;snap.gear=e->getGear();snap.hits=hits;snap.yaw=yaw;
        snap.signal=a->getBlinkType()==BLINK_LEFT?-1:a->getBlinkType()==BLINK_RIGHT?1:0;
        snap.lane=int(std::round(((std::abs(f.x)>.7f?p.z:p.x)-64)/128));
        snap.light=nearby().phase;
        snap.gap=100;
        for(int i=0;i<nearby().recorded;i++){
            auto& car=nearby().visibleArea[i];
            snap.agents[snap.count++]={car.center.x,car.center.z,car.forward.x,car.forward.z,car.halfLength,car.halfWidth,car.id};
            auto d=car.center-p;
            float clearance=d.length()-car.halfLength;
            if(clearance<snap.gap){snap.gap=clearance;snap.hazard=car.id;}
        }
        snap.ttc=nearby().ttc;snap.braking=nearby().braking;
        if(nearby().conflictId>=0)snap.hazard=nearby().conflictId;
        auto viewport=ImGui::GetIO().DisplaySize;
        if(!chase&&angle!=180&&viewport.y>0){
            auto origin=p-f*(1.83f-seatDepth)-right*.35f;
            snap.sight=snap.cameraSight(origin.x,origin.z,Optics::horizontal(fov,viewport.x/viewport.y));
        }
        review.record(snap);
        if(scenario.kind){
            if(scenario.contact)review.note(snap.time,5,"Fahrwege überlappt. Mit mehr Abstand wiederholen.");
            else if(scenario.exposed)review.note(snap.time,4,"Geringer Zeitabstand. Vor der Engstelle oder Kreuzung eine sichere Lücke abwarten.");
            if(scenario.kind==EncounterDrive::Van&&scenario.firstMargin<0)
                review.note(snap.time,3,"Kurze Sichtweite am Lieferwagen. Schon vor der Sichtkante langsamer fahren.");
        }
        bool danger=snap.gap<2||snap.ttc<=1.5f;
        if(snap.ttc<.8f&&std::abs(speed)>4&&c.brake<.15f)
            review.note(snap.time,3,nearby().cyclist?
                "Möglicher Konflikt mit Radverkehr. Radweg vor dem Abbiegen erneut prüfen.":
                "Fahrwege könnten sich kreuzen. Abstand und Bremsbereitschaft prüfen.");
        conflictActive=danger;
        drill.tick(snap,review);
        instruction=drill.selection?(danger?"":drill.text()):guide.next(p.x,p.z,danger);
        static unsigned lastHits=0;
        if(review.written<=1)lastHits=hits;
        if(hits>lastHits)review.note(snap.time,5,"Kontakt. Vor dem Rangieren den Fahrweg prüfen.");
        lastHits=hits;
        if(!model.active&&e->trainingSlipSeconds>3)review.note(snap.time,2,"Kupplung lange im Schleifpunkt. Nach dem Anfahren ganz lösen.");
        if(practice.kind==Practice::Hill&&practice.rollback>.3f)
            review.note(snap.time,3,"Zurückgerollt. Mit der Feststellbremse erneut anfahren.");
        if(rules().remaining>0){
            auto msg=rules().message;
            if(std::strstr(msg,"Red light"))review.note(snap.time,4,"Rotlicht. Vor der Haltlinie anhalten.");
            if(std::strstr(msg,"STOP"))review.note(snap.time,4,"Am Stoppschild vollständig anhalten.");
            if(std::strstr(msg,"Signal"))review.note(snap.time,2,"Vor dem Abbiegen rechtzeitig blinken.");
            if(std::strstr(msg,"Speed"))review.note(snap.time,1,"Geschwindigkeit dem Tempolimit anpassen.");
            if(std::strstr(msg,"Give way"))review.note(snap.time,4,"Vorfahrt prüfen. Auf eine sichere Lücke warten.");
        }
    }
    eye=p-f*1.83f-right*.35f+Vector3::UNIT_Y*(.91f+seat);
    look=Ogre::Quaternion(Ogre::Degree(yaw),Vector3::UNIT_Y)*f-Vector3::UNIT_Y*.105f;
    if(accord){
        eye=(a->getNodePosition(3)+a->getNodePosition(11))*.5f-f*.12f-right*.35f+Vector3::UNIT_Y*(.86f+seat);
        look=Ogre::Quaternion(Ogre::Degree(yaw),Vector3::UNIT_Y)*a->GetCameraDir()-Vector3::UNIT_Y*.16f;
    }
    eye+=f*seatDepth;
    if(angle==180||(replay&&std::getenv("SCHULE_REAR"))){
        eye=p-f*4.68f+Vector3::UNIT_Y*.68f;
        look=-f-Vector3::UNIT_Y*.31f;
        yaw=180;
    }else if(chase){
        static Vector3 trailing=Vector3::ZERO;
        if(trailing.isZeroLength()||trailing.dotProduct(f)<.25f||time-startTime<.2)trailing=f;
        trailing=(trailing+(f-trailing)*clamp(dt/(.16f+dt))).normalisedCopy();
        auto center=p-f*2.15f;
        eye=center-trailing*6.f+Vector3::UNIT_Y*1.95f;
        eye.y=std::max(eye.y,App::GetGameContext()->GetTerrain()->getHeightAt(eye.x,eye.z)+1.15f);
        look=center-eye+Vector3::UNIT_Y*.58f;
    }
    if(replay){
        static int tick=-1;
        if(tick!=int(10*(time-startTime))){
            tick=int(10*(time-startTime));
            auto &state=assist();
#ifdef USE_OPENAL
            if(std::getenv("SCHULE_AUDIO")&&sounds.voices[0]){
                int states[4]={};
                for(int i=0;i<4;i++)alGetSourcei(sounds.voices[i],AL_SOURCE_STATE,&states[i]);
                fprintf(stderr,"MIX engine=%d car=%d tram=%d horn=%d crash=%d error=%d\n",
                  int(SOUND_GET_STATE(a,SS_TRIG_ENGINE)),states[0]==AL_PLAYING,states[1]==AL_PLAYING,states[2]==AL_PLAYING,states[3]==AL_PLAYING,alGetError());
            }
#endif
            fprintf(stderr,"AIDS,%d,%d,%d,%d,%.3f,%.3f\n",tick,state.abs>0,state.tc>0,state.esc>0,state.yaw,state.pressure);
            auto hub=[&](int i){return a->ar_wheels[i].wh_axis_node_0->AbsPosition;};
            float radius=std::abs(speed/3.6f)/std::max(.01f,std::abs(state.yaw));
            fprintf(stderr,"PATH,%.3f,%.2f,%.3f,%.3f,%.3f,%.2f,%.2f,%.2f,%.2f,%.2f\n",time-startTime,speed,state.yaw,radius,speed*state.yaw/35.316f,hub(0).x,hub(0).z,hub(1).x,hub(1).z,a->ar_hydro_dir_state);
            if(std::getenv("SCHULE_SECONDS")&&std::getenv("SCHULE_PAD")){
                const auto midpoint=[&](int i){
                    const auto& w=a->ar_wheels[i];
                    return w.wh_axis_node_0->AbsPosition.midPoint(w.wh_axis_node_1->AbsPosition);
                };
                const float mass=a->getTotalMass(false);
                Vector3 centre=Vector3::ZERO;
                for(int j=0;j<a->getNodeCount();j++)centre+=a->ar_nodes[j].AbsPosition*a->ar_nodes[j].mass;
                if(mass>0)centre/=mass;
                for(int axle:{0,2}){
                    int ri=(midpoint(axle)-midpoint(axle+1)).dotProduct(right)>0?axle:axle+1;
                    for(int side:{0,1}){
                        int i=side?2*axle+1-ri:ri;
                        const auto& w=a->ar_wheels[i];
                        auto point=midpoint(i);
                        auto axis=(w.wh_axis_node_0->AbsPosition-w.wh_axis_node_1->AbsPosition).normalisedCopy();
                        if(axis.dotProduct(right)<0)axis=-axis;
                        auto rolling=Vector3::UNIT_Y.crossProduct(axis).normalisedCopy();
                        auto velocity=w.wh_axis_node_0->Velocity.midPoint(w.wh_axis_node_1->Velocity);
                        float speedAlong=velocity.dotProduct(rolling);
                        float slip=(w.wh_speed-speedAlong)/std::hypot(speedAlong,.5f);
                        float support=0;
                        for(int j=0;j<w.wh_num_nodes;j++){
                            auto n=w.wh_nodes[j];
                            if(n->nd_has_ground_contact||n->nd_has_mesh_contact)support-=n->nd_last_collision_force.y;
                        }
                        fprintf(stderr,"WHEEL,%.4f,%d,%.5f,%.5f,%.5f,%.2f,%.4f,%.4f,%.5f,%.4f,%.4f,%.4f,%.3f,%.5f,%.3f,%.4f\n",
                            time-startTime,axle+side,point.x,point.y,point.z,support,
                            std::atan2(rolling.dotProduct(right),rolling.dotProduct(f))/Optics::rad,
                            std::asin(clamp(axis.y,-1,1))*(side?-1:1)/Optics::rad,point.y-centre.y,
                            w.wh_alb_coef,w.wh_tc_coef,w.wh_speed,mass,slip,c.brake,a->ar_hydro_dir_state);
                    }
                }
            }
            int broken=0;float strain=0;
            for(int i=0;i<a->ar_num_beams;i++){
                auto& b=a->ar_beams[i];broken+=b.bm_broken;
                if(b.refL>0)strain=std::max(strain,std::abs(b.L/b.refL-1));
            }
            fprintf(stderr,"MECH,%d,%d,%.4f,%.2f,%.2f,%.2f,%.2f,%.4f,%.4f\n",tick,broken,strain,a->ar_wheels[0].wh_speed,a->ar_wheels[1].wh_speed,a->ar_wheels[2].wh_speed,a->ar_wheels[3].wh_speed,a->ar_hydro_dir_state,angleRad);
        }
        static bool captured=false;
        if(std::getenv("SCHULE_CAPTURE")&&!captured&&time-startTime>5){
            fprintf(stderr,"VIEW rear=%d banner=%s\n",yaw==180,rules().remaining>0?rules().message:"none");
            captured=true;
            App::GetAppContext()->GetRenderWindow()->writeContentsToFile(std::string(std::getenv("HOME"))+"/hof.png");
        }
        fprintf(stderr,"SUPPORT,%.4f,%d,%.4f,%.3f,%.3f,%.3f,%d,%d\n",time-startTime,int(support.valid),support.slope,hill.remaining,coach.last.acc,coach.last.jerk,int(model.locked),int(model.available()));
        fprintf(stderr,"DRIVE,%.4f,%d,%d,%d,%d,%.2f,%.2f,%.3f,%.2f,%.3f,%.2f,%.2f,%.2f,%.3f,%d\n",
            time-startTime,e->getGear(),model.box.target,int(model.box.phase),int(model.box.failure),e->hubRPM(),
            model.box.shaft*9.5493,model.box.syncNm,model.box.joules,model.pressure,model.plate.c,model.rotor[0].c,
            model.coolant.c,model.charge,int(model.cut));
        fprintf(stderr,"TRACE,%.4f,%.4f,%.3f,%d,%.1f,%.3f,%.3f,%.2f,%.2f,%d,%d,%.3f,%.4f\n",time-startTime,gap,speed,e->getGear(),e->getRPM(),c.clutch,e->getClutch(),e->getTorque(),c.brake,e->isRunning(),a->getParkingBrake(),lateral,frame);
        if(auto seconds=std::getenv("SCHULE_SECONDS")){
            fprintf(stderr,"SHAFT,%.5f,%d,%.4f,%.2f,%.2f,%.2f,%.2f,%.3f,%.4f,%.4f,%.3f,%.3f,%.2f,%.4f,%.3f,%.4f\n",
                time-startTime,e->getGear(),appliedEngagement,e->getRPM(),model.active?model.box.shaft*9.5492966f:e->getInputShaftRPM(),
                e->trainingTorqueNm,e->trainingClutchJ,e->trainingSlipSeconds,applied.gas,applied.brake,
                e->trainingClutch.capacity,e->trainingClutch.request,e->isRunning()?e->getCurEngineTorque():0.f,
                e->trainingIdleCorrection,a->ar_wheel_speed,applied.clutch);
            fprintf(stderr,"BENCH,%.6f,%.9f,%.4f,%.4f,%.3f,%d,%u,%d,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f,%.4f\n",
                time-startTime,now(),p.x,p.z,speed,checkpoints,hits,thermal,time-startTime-lastGate,
                eye.x,eye.y,eye.z,look.x,look.y,look.z);
            if(time-startTime>std::atof(seconds)){
                const auto& exercise=encounterDrive();
                if(exercise.kind)fprintf(stderr,"ENCOUNTER,%d,%d,%d,%d,%.4f,%.4f,%d\n",
                    int(exercise.kind),exercise.started,exercise.cleared,exercise.contact,
                    exercise.firstVisible,exercise.firstMargin,exercise.exposed);
                auto window=App::GetAppContext()->GetRenderWindow();
                fprintf(stderr,"DISPLAY,%u,%u,%.1f,%.6f,%.6f,%.6f,%llu\n",
                    unsigned(window->getWidth()),unsigned(window->getHeight()),mirrorRate,
                    oldestMirror[0],oldestMirror[1],oldestMirror[2],(unsigned long long)rackBus().drops.load());
                App::GetGameContext()->PushMessage(Message(MSG_APP_SHUTDOWN_REQUESTED));
            }
        }else if(time-startTime>(!std::strcmp(std::getenv("SCHULE_TEST"),"gears")?7:!std::strcmp(std::getenv("SCHULE_TEST"),"endurance")?600:!std::strcmp(std::getenv("SCHULE_TEST"),"hold")?90:22))App::GetGameContext()->PushMessage(Message(MSG_APP_SHUTDOWN_REQUESTED));
    }
    return true;
}
void camera(){
    if(!active)return;
    auto node=App::GetCameraManager()->GetCameraNode();
    App::GetCameraManager()->GetCamera()->setNearClipDistance(.105f);
    App::GetCameraManager()->GetCamera()->setFOVy(Ogre::Degree(chase?48.f:fov));
    if(showMirrors&&!chase&&!manualPause&&now()>=nextMirror){
        nextMirror=now()+1./mirrorRate;
        auto side=forward.crossProduct(Vector3::UNIT_Y);
        for(int i=0;i<3;i++){
            int sign=i==0?0:i==1?-1:1;
            auto& m=mirrors[i];
            if(!m.target)continue;
            m.camera->setFarClipDistance(std::getenv("SCHULE_CITY")?float(range):235.f);
            m.camera->setFOVy(Ogre::Degree(sign?sideField:centerField));
            auto anchor=lastCameraBumper-forward*(1.83f-seatDepth)-side*.35f+Vector3::UNIT_Y*(.91f+seat);
            m.camera->setNearClipDistance(sign?.10f:3.05f);
            m.camera->setPosition(anchor+side*(.35f+sign*.99f)+forward*(sign?.45f:0)-Vector3::UNIT_Y*(sign?.33f:0));
            auto rear=(-forward+side*std::tan((sign*sideAngle+mirrorYaw[i])*Optics::rad)).normalisedCopy();
            m.camera->setDirection((rear-Vector3::UNIT_Y*std::tan(((sign?Optics::sidePitch:Optics::centerPitch)+mirrorPitch[i])*Optics::rad)).normalisedCopy());
            Region mirrorRegion(i==0?"mirror_center":i==1?"mirror_left":"mirror_right");
            m.target->update();
            double displayed=now();
            if(lastMirror[i]>0)oldestMirror[i]=std::max(oldestMirror[i],displayed-lastMirror[i]);
            lastMirror[i]=displayed;
        }
    }
    Region mainView("main_camera");
    node->setPosition(eye);
    node->lookAt(eye+look,Ogre::Node::TS_WORLD);
}

// One batched mesh for painted markings and non-solid distance references.
static void yard(){
    auto sm=App::GetGfxScene()->GetSceneManager();
    if(sm->hasManualObject("LindeMarkings"))return;
    auto mat=Ogre::MaterialManager::getSingleton().getByName("LindePaint");
    if(!mat){
        mat=Ogre::MaterialManager::getSingleton().create("LindePaint","General");
        mat->setLightingEnabled(false);
        mat->setCullingMode(Ogre::CULL_NONE);
        mat->getTechnique(0)->getPass(0)->setVertexColourTracking(Ogre::TVC_DIFFUSE);
    }
    auto mesh=sm->createManualObject("LindeMarkings");
    mesh->begin("LindePaint",Ogre::RenderOperation::OT_TRIANGLE_LIST);
    if(auto lane=School::strip()){
        auto vertex=[&](float x,float z){
            mesh->position(x,.012f+lane->height(x,z),z);
            bool wet=lane->friction(x,z)<1;
            mesh->colour(wet?Ogre::ColourValue(.12,.22,.31):Ogre::ColourValue(.29,.29,.28));
        };
        for(int i=-200;i<2000;i++)for(int j=-15;j<15;j++){
            float x=500-i*.1f,z=512+j*.2f;
            vertex(x,z);vertex(x-.1f,z);vertex(x,z+.2f);
            vertex(x,z+.2f);vertex(x-.1f,z);vertex(x-.1f,z+.2f);
        }
        mesh->end();
        sm->getRootSceneNode()->createChildSceneNode()->attachObject(mesh);
        return;
    }
    auto side=axis.crossProduct(Vector3::UNIT_Y);
    auto strip=[&](float x,float z,float length,float width,Ogre::ColourValue color){
        for(int i:{0,1,2,2,3,0}){
            auto pos=origin+axis*(x+(i==1||i==2?length:0))+side*(z+(i>=2?width:0));
            pos.y=.024f;
            mesh->position(pos);mesh->colour(color);
        }
    };
    Ogre::ColourValue white(.92,.93,.87),yellow(1,.63,.08),blue(.16,.55,.72);
    for(float z:{-2.f,2.f}){
        strip(-12,z,120,.1,white);
        for(int i=0;i<101;i+=5)strip(i,z-.25,.07,.5,yellow);
    }
    for(int x:{15,45,95})strip(x,-2,.32,4,white);
    for(int i=0;i<7;i++)strip(-15+i*2.6,-10,.09,5,white);
    strip(-15,-10,15.7,.1,blue);
    for(int x=25;x<95;x+=10)strip(x,x%20==5?-1:.5,.45,.45,yellow);
    // Roads and buildings use the same local coordinates, in metres.
    auto quad=[&](Vector3 a,Vector3 b,Vector3 c0,Vector3 d,Ogre::ColourValue col){
        for(auto v:{a,b,c0,c0,d,a}){mesh->position(v);mesh->colour(col);}
    };
    auto rect=[&](float x,float z,float dx,float dz,Ogre::ColourValue col){
        Vector3 a(x,.027f,z),u(dx,0,0),v(0,0,dz);
        quad(a,a+u,a+u+v,a+v,col);
    };
    for(int i=1;i<routeCount;i++){
        auto a=route[i-1],b=route[i];
        float x=std::min(a.x,b.x),z=std::min(a.z,b.z),dx=std::abs(a.x-b.x),dz=std::abs(a.z-b.z);
        for(float off:{-3.3f,3.3f})rect(x+(dz?off:0),z+(dx?off:0),dx+.1f,dz+.1f,white);
        for(float n=4;n<dx+dz-4;n+=9)rect(x+(dx?n:0),z+(dz?n:0),dx?3:.11f,dz?3:.11f,white);
    }
    // Side streets and a flat bypass along the ramps.
    for(float off:{-3.3f,3.3f}){
        rect(365+off,125,.1,399,white);
        rect(505+off,125,.1,365,white);
        rect(365,462+off,140,.1,white);
    }
    auto solid=[&](float x,float z,float dx,float dz,float h,Ogre::ColourValue col){
        Vector3 a(x,0,z),u(dx,0,0),v(0,0,dz),up(0,h,0);
        quad(a,a+u,a+u+up,a+up,col);
        quad(a+v,a+v+u,a+v+u+up,a+v+up,col);
        quad(a,a+v,a+v+up,a+up,col*.78f);
        quad(a+u,a+u+v,a+u+v+up,a+u+up,col*.78f);
        quad(a+up,a+up+u,a+up+u+v,a+up+v,Ogre::ColourValue(.26,.26,.27));
        App::GetGameContext()->GetTerrain()->GetCollisions()->addCollisionBox(false,false,a,Vector3::ZERO,
            Vector3::ZERO,Vector3(dx,h,dz),Vector3::ZERO,"","","",false,Vector3::ZERO);
        if(h<=2)return;
        for(float y=1.3;y<h-1;y+=3){
            for(float q=1;q<dx-1.6f;q+=3){
                for(float face:{-.025f,dz+.025f}){
                    Vector3 o(x+q,y,z+face),w(1.42,0,0),t(0,1.58,0);
                    quad(o,o+w,o+w+t,o+t,Ogre::ColourValue(.23,.32,.38));
                    quad(o+t,o+t+w,o+t+w+Vector3(0,.1,0),o+t+Vector3(0,.1,0),white);
                }
            }
        }
    };
    Ogre::ColourValue rust(.73,.38,.26),cream(.86,.76,.61),sage(.49,.62,.56);
    solid(470,492,17,9,6.6,cream);
    solid(528,493,23,12,5,rust);
    solid(394,500,9,16,7,sage);
    for(int i=0;i<30;i++){
        float x=138+23*i;
        auto col=i%3==0?rust:i%3==1?cream:sage;
        solid(x,538,20,14,9+(i%4)*3,col);
        solid(x,101,20,13,6+(i%3)*3,col);
        if(x<333||x>530)solid(x,139,20,13,9+(i%3)*3,col);
    }
    for(int i=0;i<16;i++){
        solid(91,150+i*22,16,20,9+(i%4)*3,i%2?sage:cream);
        solid(821,152+i*22,17,20,9+(i%3)*3,i%2?rust:cream);
    }
    // Bollards at the sides of the stop lines keep them visible from the seat.
    for(float dist:{15.f,45.f,95.f})for(float offset:{-2.5f,2.5f}){
        auto v=origin+axis*dist+side*offset;
        solid(v.x-.09,v.z-.09,.18,.18,.82,yellow);
    }
    mesh->end();
    sm->getRootSceneNode()->createChildSceneNode()->attachObject(mesh);
}

static Calibration draft;

static bool calibrated=false;
static int knownVersion=0;
static std::string profile(){
    return std::string(std::getenv("HOME"))+"/g920-"+std::to_string(wheel.version)+".txt";
}
static void loadWheel(){
    auto& s=wheel.input;
    auto r=s.raw;
    if(knownVersion!=wheel.version){
        knownVersion=wheel.version;calibrated=false;step=-1;
        std::ifstream f(profile());
        Calibration v;
        int schema;
        if(f>>schema>>v.left>>v.center>>v.right>>v.noise && (schema==1||schema==2)){
            if(schema==2)f>>v.limited;
            for(int i=0;i<3;i++)f>>v.rest[i]>>v.end[i];
            if(f&&v.valid()){wheel.calibration=v;s.last=v.apply(r);calibrated=true;}
        }
    }
}
static void setup(){
    auto& s=wheel.input;
    auto r=s.raw;
    if(!wheel.device||!s.seen){
        ImGui::TextUnformatted(wheel.device?"Move the wheel to connect":"Keyboard");
        return;
    }
    if(step<0){
        if(direct){
            ImGui::TextUnformatted("Logitech G920");
            ImGui::SameLine();
            if(ImGui::Button("Use keyboard")){pause();direct=false;shutdown();}
            float percent=feedback.gain*100;
            if(ImGui::SliderFloat("Force feedback strength",&percent,0,75,"%.0f%%"))
                feedback.gain=clamp(percent,0,75)*.01f;
            if(emergencyLatched)ImGui::TextDisabled("Emergency stop active. Restart to reset.");
            else {
                ImGui::Checkbox("Arm feedback on resume",&motorConsent);
                ImGui::TextDisabled("Stop and center first. F8 or both paddles to stop.");
                ImGui::Text("G920 session   Damper %u   Rack %u   Errors %u",
                    feedback.damperPlays.load(),feedback.sent.load(),feedback.faults.load());
            }
            if(wheel.calibration.limited)ImGui::Checkbox("Use full 900 degree range",&fullRange);
        }else if(calibrated&&ImGui::Button("Use G920")){
            direct=true;pause();shutdown();
        }
        if(ImGui::Button("Reset calibration in memory")){
            shutdown();wheel.calibration={};step=0;draft={};direct=false;calibrated=false;
        }
        if(ImGui::Button("Calibrate wheel")){
            shutdown();step=0;draft={};
        }
        return;
    }
    const char* labels[]={"Throttle","Brake","Clutch"};
    auto mapping=wheel.calibration;
    if(fullRange){mapping.left=0;mapping.right=65535;}
    Controls sample=mapping.apply(r);
    ImGui::Text("Raw %d   %d / %d / %d",r.x,r.pedal[0],r.pedal[1],r.pedal[2]);
    ImGui::Text("Steering   %+.0f degrees",(r.x-32768)*900.f/65535.f);
    for(int i=0;i<3;i++){
        ImGui::Text("%-10s",labels[i]);ImGui::SameLine();
        ImGui::ProgressBar(i==0?sample.gas:i==1?sample.brake:sample.clutch,ImVec2(220,15));
    }
    static int low,high;
    static double since;
    static bool crossed;
    if(step==0){
        ImGui::Checkbox("Short travel (more sensitive)",&draft.limited);
        ImGui::TextUnformatted("Stop turning if you feel resistance.");
        if(ImGui::Button("Release all pedals and center wheel")){
            low=high=r.x;since=now();step=1;
            for(int j=0;j<3;j++)draft.rest[j]=r.pedal[j];
        }
    }else if(step==1){
        low=std::min(low,r.x);high=std::max(high,r.x);
        ImGui::TextUnformatted("Hold steady at center");
        if(now()-since>.8){
            if(high-low>(draft.limited?350:700)||low<24000||high>42000)step=0;
            else{draft.center=(low+high)/2;draft.noise=std::max(120,high-low+40);step=2;}
        }
    }else if(step<=3){
        int span=draft.limited?2400:13000;
        ImGui::TextUnformatted(step==2?"Turn left to a comfortable limit":"Turn right to a comfortable limit");
        if(ImGui::Button(step==2?"Save left limit":"Save right limit")){
            if(step==2&&draft.center-r.x>=span){draft.left=r.x;step=3;}
            else if(step==3&&r.x-draft.center>=span){
                draft.right=r.x;step=4;crossed=false;
                for(int j=0;j<3;j++)draft.end[j]=draft.rest[j];
            }
        }
    }else if(step<=6){
        int i=step-4;
        ImGui::Text("Fully press and release only the %s",labels[i]);
        for(int j=0;j<3;j++)if(j!=i&&std::abs(r.pedal[j]-draft.rest[j])>40)crossed=true;
        if(std::abs(r.pedal[i]-draft.rest[i])>std::abs(draft.end[i]-draft.rest[i]))draft.end[i]=r.pedal[i];
        if(crossed){
            if(ImGui::Button("Another axis moved. Retry")){crossed=false;draft.end[i]=draft.rest[i];}
        }else if(std::abs(r.pedal[i]-draft.rest[i])<10&&std::abs(draft.end[i]-draft.rest[i])>=75)step++;
    }else if(draft.valid()){
        ImGui::TextUnformatted("Calibration complete");
        if(ImGui::Button("Save and use calibration")){
            auto path=profile();
            if(!std::ifstream(path+".original")){
                std::ifstream existing(path);
                if(existing)std::ofstream(path+".original")<<existing.rdbuf();
            }
            std::ofstream out(path+".tmp");
            out<<2<<' '<<draft.left<<' '<<draft.center<<' '<<draft.right<<' '<<draft.noise<<' '<<draft.limited;
            for(int i=0;i<3;i++)out<<' '<<draft.rest[i]<<' '<<draft.end[i];
            out.close();
            if(out&&std::rename((path+".tmp").c_str(),path.c_str())==0){
                wheel.calibration=draft;fullRange=!draft.limited;s.last=draft.apply(r);calibrated=direct=true;step=-1;pause();
            }
        }
    }
    if(ImGui::Button("Cancel"))step=-1;
}
void panel(){
    if(!active)return;
    auto a=App::GetGameContext()->GetPlayerActor();
    if(!a||a->getInstanceId()!=actor){suspend();return;}
    if(App::sim_state->getEnum<SimState>()!=SimState::RUNNING){if(!replay)pause();return;}
    static double thermalCheck=0;
    if(now()>=thermalCheck){
        thermalCheck=now()+2;
        if(!replay||!std::getenv("SCHULE_FPS"))graphics();
        if(thermal==3&&!replay&&!manualPause)pause();
        if(replay)thermal=MacOS::ThermalState();
        if(replay&&thermal==3&&std::getenv("SCHULE_SECONDS")){
            fprintf(stderr,"ABORT critical thermal state\n");
            App::GetGameContext()->PushMessage(Message(MSG_APP_SHUTDOWN_REQUESTED));
        }
        if(replay)fprintf(stderr,"POWER thermal=%d fps=%d mirrors=%.1f\n",thermal,App::gfx_fps_limit->getInt(),mirrorRate);
    }
    if(!replay){
        wheel.onLoss=lostWheel;
        wheel.open();
    }
    static unsigned generation=0;
    if(generation!=wheel.input.generation){
        generation=wheel.input.generation;
        if(direct)pause();
        direct=false;knownVersion=0;calibrated=false;step=-1;
        shutdown();
    }
    if(!replay && wheel.device && wheel.input.seen && knownVersion!=wheel.version){
        loadWheel();
        if(calibrated){pause();direct=true;shutdown();}
    }
    if(pad&&(strip()||!(replay&&std::getenv("SCHULE_CLEAR"))))yard();
    auto scene=App::GetGfxScene()->GetSceneManager();
    panorama(scene,eye,std::getenv("SCHULE_SKY"));
    if(std::getenv("SCHULE_FALL"))stripes(scene,App::GetGameContext()->GetTerrain());
    auto e=a->ar_engine;
    auto size=ImGui::GetIO().DisplaySize;
    {
    Region trafficRegion("traffic");
    if(motorway())autobahn(scene,App::GetGameContext()->GetTerrain(),bumper(a)-forward*2,forward,a->getVelocity(),
        manualPause?0:std::min(.1f,ImGui::GetIO().DeltaTime));
    if(std::getenv("SCHULE_CITY")){
        static const bool fixedTiles=std::getenv("SCHULE_CELLS")!=nullptr;
        static const int fixedRange=std::getenv("SCHULE_FACADES")?std::atoi(std::getenv("SCHULE_FACADES")):0;
        int distance=replay?fixedRange:facadeRange(powerProfile,autoPower,budget.tier);
        city(scene,App::GetGameContext()->GetTerrain(),bumper(a)-forward*2,forward,a->getVelocity(),
             manualPause?0:std::min(.1f,ImGui::GetIO().DeltaTime),speed,range+18.f,
             fixedTiles||distance>0||(!replay&&autoPower),distance);
    }
    }
    if(std::getenv("SCHULE_CITY")&&!manualPause&&!replay){
        // Compare approach and departure headings only at a street junction.
        static Vector3 incoming=Vector3::ZERO,center;
        static int signal=0;
        static Observation check;
        static double signalled=0;
        auto pos=bumper(a);pos.y=0;
        Vector3 node(64+128*std::round((pos.x-64)/128),0,64+128*std::round((pos.z-64)/128));
        if(actor<0||speed<-.5f||previous-startTime<1)incoming=Vector3::ZERO;
        else if(incoming.isZeroLength()){
            if(pos.distance(node)<13&&speed>1&&(node-pos).dotProduct(forward)>8){
                incoming=forward;center=node;signal=0;check={};signalled=0;
            }
        }else{
            if(a->getBlinkType()!=BLINK_NONE){
                signal=a->getBlinkType()==BLINK_LEFT?-1:1;
                signalled=previous;
            }else if(previous-signalled>2)signal=0;
            check.look(previous,yaw,nearby().conflictId,true);
            bool circle=(center.x==448||center.x==704)&&(center.z==448||center.z==704);
            if(pos.distance(center)>(circle?17:13)){
                float turn=forward.dotProduct(incoming.crossProduct(Vector3::UNIT_Y));
                if(pos.distance(center)<21&&speed>1){
                    if((guide.mode||drill.selection)&&std::abs(turn)>.8f&&check.check(previous,turn>0?1:-1,nearby().conflictId)==Evidence::Contradicted)
                        review.note(previous-startTime,2,"Kamera zur Gegenseite. Vor dem Abbiegen auch die Abbiegerichtung prüfen.");
                    if(circle&&signal!=1)rules().warn("Signal right before leaving the roundabout");
                    if(!circle&&std::abs(turn)>.8f&&signal*turn<0.5f)rules().warn("Signal before turning");
                }
                incoming=Vector3::ZERO;
            }
        }
    }
    if(accord)contact(scene,App::GetGameContext()->GetTerrain(),bumper(a),forward);
    if(!manualPause&&!chase&&visibilityEffects){
        auto layer=ImGui::GetBackgroundDrawList();
        if(glass.night){
            int darkness=a->getHighBeamsVisible()?85:a->getHeadlightsVisible()?132:195;
            layer->AddRectFilledMultiColor({0,0},size,IM_COL32(4,11,26,202),IM_COL32(4,11,26,202),
                IM_COL32(4,11,26,darkness),IM_COL32(4,11,26,darkness));
        }else if(glass.glare&&forward.x>.6f){
            layer->AddCircleFilled({size.x*(.5f+.5f*forward.z),size.y*.21f},size.y*.23f,IM_COL32(255,235,180,int(100*(forward.x-.6f))),40);
        }
        if(glass.fog>0)layer->AddRectFilled({0,0},size,IM_COL32(197,217,225,int(120*glass.fog)));
        if(glass.water>0){
            for(int i=1;i<=180;i++){
                float u=(i*313%997)*.001f,v=(i*163%991)*.001f;
                if(i>180*glass.water&&u>.08f&&u<.92f&&v>.18f)continue;
                float x=u*size.x,y=v*size.y;
                layer->AddLine({x,y},{x-1,y+5},IM_COL32(214,231,247,int(90*std::min(1.f,glass.water*8))),1.4f);
            }
        }
        if(glass.phase>0&&std::abs(yaw)<45){
            float angle=.16f+2.42f*std::sin(3.141593f*glass.phase);
            for(float u:{.31f,.68f}){
                ImVec2 pivot{size.x*u,size.y};
                layer->AddLine(pivot,{pivot.x+size.y*.64f*std::cos(angle),size.y*(1-.64f*std::sin(angle))},IM_COL32(21,27,34,210),5);
            }
        }
    }
    if(showMirrors&&!chase){
        try{
            for(int i=0;i<3;i++)if(!mirrors[i].camera)mirrors[i].create(App::GetGfxScene()->GetSceneManager(),i);
            if(std::abs(yaw)<15){
                if(e->getGear()<0)mirrors[0].draw({size.x*.5f,size.y*.15f},size.x*.41f);
                else mirrors[0].draw({size.x*.73f,size.y*.068f},size.x*.188f);

                mirrors[1].draw({size.x*.085f,size.y*.59f},size.x*.156f);
                mirrors[2].draw({size.x*.915f,size.y*.59f},size.x*.156f);
            }else if(yaw<-60)mirrors[2].draw({size.x*.82f,size.y*.66f},size.x*.18f);
            else if(yaw>60&&yaw<155)mirrors[1].draw({size.x*.18f,size.y*.66f},size.x*.18f);
        }catch(const Ogre::Exception& ex){
            fprintf(stderr,"Mirror: %s\n",ex.what());showMirrors=false;
        }
    }
    if(!manualPause){
        if(showMap&&std::getenv("SCHULE_CITY"))districtMap(bumper(a),forward);
        instruments(filtered,e->getRPM(),e->getGear(),e->isRunning(),a->getParkingBrake(),c);
        auto draw=ImGui::GetForegroundDrawList();
        if(instrumentDetails){
            auto& m=e->driveModel;
            bool test=e->hasContact()&&glass.check>0;
            char state[260];
            snprintf(state,sizeof state,"%s %s %s %s %s %s %s %s %s %s %s",
                !e->hasContact()?"OFF":e->isRunning()?"RUN":m.cranking>0?"START":"ON",
                test||(e->hasContact()&&!e->isRunning())?"BAT OIL":"",
                test||!glass.belt?"BELT":"",a->getSideLightsVisible()?"P":"",
                a->getHighBeamsVisible()?"HIGH":a->getHeadlightsVisible()?"LOW":"",
                a->getFogLightsVisible()?"FOG":"",glass.rearFog?"REAR FOG":"",
                a->getBlinkType()==BLINK_WARN?"HAZARD":"",glass.demist?"DEMIST":"",
                m.cut?"LIMIT":"",m.stress>.1f?"RPM!":"");
            draw->AddText({22,size.y-128},IM_COL32(255,219,141,255),state);
            if(m.active){
                snprintf(state,sizeof state,"~ %.0f °C   BAT %.0f%%   BRAKE %.0f%%   CL %.0f °C   WIPER %d",m.coolant.c,m.charge*100,m.pressure*100,m.plate.c,glass.wiper);
                draw->AddText({22,size.y-106},IM_COL32_WHITE,state);
            }
        }
        if(e->driveModel.box.phase!=Transmission::Idle){
            char pending[40];snprintf(pending,sizeof pending,"→ %d",e->driveModel.box.target);
            draw->AddText(ImVec2(22,size.y*.38f),IM_COL32_WHITE,pending);
        }
        if(hillEnabled&&hill.remaining>0)draw->AddText(ImVec2(22,size.y*.33f),IM_COL32_WHITE,"Berganfahrhilfe aktiv");
        if(encounterDrive().kind&&!encounterDrive().started)
            draw->AddText(ImVec2(22,size.y*.24f),IM_COL32_WHITE,encounterDrive().prompt());
        if(!encounterDrive().kind&&(guide.mode||drill.selection)&&*instruction)draw->AddText(ImVec2(22,size.y*.24f),IM_COL32_WHITE,instruction);
        if(guide.mode==1&&!conflictActive){
            char coaching[128];
            snprintf(coaching,sizeof coaching,"Kupplung %.0f%% | %.0f Nm | %.1f kJ",100*e->getClutch(),e->trainingTorqueNm,e->trainingClutchJ*.001);
            draw->AddText(ImVec2(22,size.y*.29f),IM_COL32_WHITE,coaching);
        }
        if(practice.kind){
            const char* label=practice.running?exerciseNames[practice.kind]:practice.result;
            if(practice.running&&practice.kind==Practice::Stop)label=practice.timer>=practice.delay?"BRAKE NOW":"Reach 30 km/h and wait for the brake cue";
            draw->AddRectFilled({18,96},{40+ImGui::CalcTextSize(label).x*21/ImGui::GetFontSize(),138},IM_COL32(12,28,40,230),6);
            draw->AddText(ImGui::GetFont(),21,{28,106},IM_COL32_WHITE,label);
        }
        auto& alert=rules();
        if(std::getenv("SCHULE_CITY")){
            ImVec2 center(size.x-54,55);
            draw->AddCircleFilled(center,35,IM_COL32(209,38,33,255),40);
            draw->AddCircleFilled(center,28,IM_COL32_WHITE,40);
            draw->AddText(ImGui::GetFont(),30,{center.x-15,center.y-15},IM_COL32_BLACK,alert.limit==7?"7":alert.limit==30?"30":"50");
            if(alert.remaining>0&&alert.enabled&&guide.mode!=2&&(!(guide.mode||drill.selection)||!conflictActive)){
                float scale=std::min(28.f,size.x/34);
                float width=ImGui::CalcTextSize(alert.message).x*scale/ImGui::GetFontSize()+52;
                float left=(size.x-width)*.5f;
                draw->AddRectFilled({left,18},{left+width,82},IM_COL32(141,34,25,245),10);
                draw->AddText(ImGui::GetFont(),scale,{left+26,48-scale*.5f},IM_COL32_WHITE,alert.message);
                draw->AddLine({left+8,78},{left+8+(width-16)*alert.remaining/5,78},IM_COL32(255,209,139,255),3);
            }
        }
        if(a->getBlinkType()!=BLINK_NONE&&std::fmod(previous,.76)<.38){
            float side=a->getBlinkType()==BLINK_LEFT?-1:1;
            float x=size.x*.5f+side*72,y=size.y-90;
            draw->AddTriangleFilled({x+side*22,y},{x-side*8,y-15},{x-side*8,y+15},IM_COL32(56,255,140,255));
        }
        if(previous<contactUntil){
            float x=size.x*.5f;
            draw->AddRectFilled({x-162,88},{x+162,138},IM_COL32(151,38,27,246),8);
            const char* text=severeContact?"You crashed":"Contact detected";
            float w=ImGui::CalcTextSize(text).x*24/ImGui::GetFontSize();
            draw->AddText(ImGui::GetFont(),24,{x-w*.5f,101},IM_COL32_WHITE,text);
        }
        const char* blink=a->getBlinkType()==BLINK_LEFT?"<<<":a->getBlinkType()==BLINK_RIGHT?">>>":"";
        draw->AddText(ImGui::GetFont(),18,{24,size.y-32},IM_COL32_WHITE,"M   Settings     V   Camera     B   Rear     J / L   Signals");
        draw->AddText(ImGui::GetFont(),21,{24,size.y-62},IM_COL32(255,208,112,255),previous<until&&guide.mode!=2?warning:blink);
        return;
    }
    ImGui::SetNextWindowPos(ImVec2(36,manualPause?64:48));
    ImGui::PushStyleColor(ImGuiCol_WindowBg,ImVec4(.048f,.072f,.095f,.94f));
    ImGui::PushStyleColor(ImGuiCol_TitleBgActive,ImVec4(.08f,.23f,.25f,1));
    ImGui::PushStyleColor(ImGuiCol_Button,ImVec4(.10f,.30f,.32f,1));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding,ImVec2(19,15));
    ImGui::PushStyleVar(ImGuiStyleVar_FramePadding,ImVec2(11,7));
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding,10.f);
    ImGui::SetNextWindowSize({std::min(860.f,size.x-72),std::min(850.f,size.y-100)});
    ImGui::Begin("Free drive",nullptr,ImGuiWindowFlags_NoCollapse|ImGuiWindowFlags_NoMove);
    ImGui::SetWindowFontScale(1.24f);
    if(manualPause){
        ImGui::Separator();
        if(step<0&&!source().last.neutral())ImGui::TextUnformatted("Center the wheel and release controls to resume");
        if(source().seen&&source().last.neutral()&&step<0){
            if(ImGui::Button("Resume    [M / Menu]"))resume();
        }
        setup();
        if(thermal>=2)ImGui::TextUnformatted("Mac thermal pressure elevated. Check the current cap.");
        if(thermal==3)ImGui::TextUnformatted("Cooling down. Driving will pause until thermal pressure drops.");
        ImGui::Separator();
        if(ImGui::TreeNode("Lights, weather and instruments")){
            ImGui::Checkbox("Instrument details (estimated)",&instrumentDetails);
            ImGui::Checkbox("Seat belt",&glass.belt);
            ImGui::Checkbox("Visibility effects",&visibilityEffects);
            ImGui::Checkbox("Rain and reduced tyre grip",&glass.rain);
            ImGui::Checkbox("Night visibility preview",&glass.night);
            ImGui::Checkbox("Low sun preview",&glass.glare);
            ImGui::Checkbox("Demist [G]",&glass.demist);
            ImGui::Combo("Wipers [W]",&glass.wiper,"Off\0Intermittent\0Slow\0Fast\0");
            bool side=a->getSideLightsVisible(),fog=a->getFogLightsVisible();
            if(ImGui::Checkbox("Parking lights",&side))a->setSideLightsVisible(side);
            if(ImGui::Checkbox("Fog lights",&fog))a->setFogLightsVisible(fog);
            ImGui::Checkbox("Rear fog request (panel only)",&glass.rearFog);
            ImGui::TextWrapped("N dipped beam   K high beam   F flash   Z hazards   U wash   I ignition");
            ImGui::TreePop();
        }
        ImGui::Checkbox("Berganfahrhilfe (1.5 s, optional)",&hillEnabled);
        ImGui::Combo("Traffic density",&trafficDensity(),"Light\0Middle\0Crowded\0");
        ImGui::Checkbox("Automatic transmission",&automatic);
        if(automatic)ImGui::TextUnformatted("Stop and lift off gas. Left / Q: D to N to R. Right / E: R to N to D.");
        else if(direct)ImGui::Checkbox("H-pattern shifter (replace paddles)",&hPattern);
        if(ImGui::TreeNode("Graphics and power")){
            if(ImGui::Combo("M1 profile",&powerProfile,"Manual\0Cool 30\0Balanced 30\0Smooth 60 (experimental)\0Diagnostic\0"))budget={};
            if(ImGui::Checkbox("Auto decoration and cap fallback",&autoPower))budget={};
            if(std::getenv("SCHULE_CITY")){
                if(!hasFacadeTiles()&&(autoPower||powerProfile==1))
                    ImGui::TextWrapped("Relaunch after saving to activate distance tiers for facade textures.");
                int distance=hasFacadeTiles()?facadeRange(powerProfile,autoPower,budget.tier):0;
                if(distance)ImGui::Text("Upper facade detail from nearby tiles (%d m)",distance);
                else ImGui::TextDisabled("Full facade detail");
            }
            ImGui::Text("p95 %.1f ms   thermal %d   cap %d",budget.p95*1000,thermal,App::gfx_fps_limit->getInt());
            ImGui::Combo("Resolution after restart",&resolution,"1024 x 640\0" "1280 x 800\0" "1440 x 900\0" "1680 x 1050\0");
            if(ImGui::RadioButton("Cool 30 FPS",cap==30))cap=30;
            ImGui::SameLine();if(ImGui::RadioButton("60 FPS",cap==60))cap=60;
            ImGui::SliderInt("City distance (m)",&range,220,800);
            ImGui::SliderFloat("Mirror FPS",&mirrorRate,10,30,"%.0f");
            ImGui::TreePop();
        }
        ImGui::Separator();
        if(std::getenv("SCHULE_CITY")){
            if(encounterDrive().kind){
                auto& scenario=encounterDrive();
                ImGui::TextWrapped("%s",scenario.prompt());
                if(scenario.started){
                    if(scenario.firstVisible>=0)ImGui::Text("Sichtlinie nach %.2f s (2D)",scenario.firstVisible);
                    ImGui::Text("Bremsreaktion des Gegenübers %s",scenario.reacted?"ja":"nicht erfasst");
                }
                if(ImGui::Button("Vom Startpunkt wiederholen")){
                    shutdown();pause();review.clear();a->reset(false);actor=-1;active=false;
                }
            }else{
                if(ImGui::Combo("Fahrlehrer",&guide.mode,"Free drive\0Geführte Fahrt\0Prüfungsfahrt (Übung)\0")){
                    review.clear();guide.index=0;instruction="";reviewing=false;drill={};
                }
                ImGui::Checkbox("English directions",&guide.english);
                if(guide.mode)ImGui::TextWrapped("Start in Berlin Free Drive. Ziel ist eine sichere Fahrt, keine amtliche Bewertung.");
                ImGui::Combo("Einzelaufgabe",&selectedDrill,"Aus\0Anfahren\0Rechtsabbiegen\0Linksabbiegen\0Rechts vor links\0Stoppschild\0Kreisverkehr\0Spurwechsel\0Engstelle\0Haltestelle\0");
                if(ImGui::Button("Einzelaufgabe starten / wiederholen")){
                    Snapshot start{};
                    auto pos=bumper(a);
                    start.time=previous-startTime;start.x=pos.x;start.z=pos.z;start.fx=forward.x;start.fz=forward.z;start.hits=contacts();
                    review.clear();reviewing=false;practice={};guide.mode=0;instruction="";
                    drill.begin(selectedDrill,start);
                }
                if(drill.selection)ImGui::TextWrapped("%s",drill.text());
                ImGui::Combo("Exercise",&exercise,exerciseNames,8);
            }
            if(ImGui::TreeNode(guide.english?"Manual driving review":"Schalttraining auswerten")){
                ImGui::Text(guide.english?"Stalls %u   Starts %u   Rejections %u":"Abgewürgt %u   Starts %u   Abgewiesen %u",coach.stalls,coach.starts,coach.failed);
                ImGui::Text(guide.english?"Rollback %.2f m   Restart %.1f s   Peak jerk %.1f m/s³":"Rückrollen %.2f m   Neustart %.1f s   Ruck %.1f m/s³",coach.peakRollback,coach.recovery,coach.peakJerk);
                if(previousExercise==exercise)ImGui::Text(guide.english?"Previous attempt   %u stalls   %.2f m rollback":"Letzter Versuch   %u abgewürgt   %.2f m Rückrollen",previousStalls,previousRollback);
                for(unsigned n=0;n<std::min(64u,coach.count);n++){
                    auto& event=coach.events[(coach.count-n-1)%64];
                    auto& frame=event.at;
                    auto& cue=cues[event.cue];
                    ImGui::TextWrapped("%s  %.1f s   %s",cue.id,frame.time,guide.english?cue.en:cue.de);
                    ImGui::PushID(int(n));
                    auto& clip=coach.clips[(coach.count-n-1)%64];
                    if(clip.size&&ImGui::TreeNode(guide.english?"Pedal replay (schematic)":"Pedalverlauf (schematisch)")){
                        static float offset=0;
                        ImGui::SliderFloat("s",&offset,-6,4);
                        unsigned pos=0;
                        while(pos+1<clip.size&&clip.path[pos+1].t<=frame.time+offset)++pos;
                        auto& point=clip.path[pos];
                        ImGui::Text("%+.2f s   %.1f km/h   %.0f rpm   G %d",point.t-frame.time,point.speed,point.rpm,point.gear);
                        ImGui::ProgressBar(point.gas,{230,13},"Gas");
                        ImGui::ProgressBar(point.brake,{230,13},guide.english?"Brake":"Bremse");
                        ImGui::ProgressBar(point.clutch,{230,13},guide.english?"Clutch":"Kupplung");
                        ImGui::TreePop();
                    }
                    ImGui::PopID();
                    ImGui::TextDisabled("%.1f km/h   %.0f rpm   %.0f Nm   %.1f kJ   %.0f °C",frame.speed,frame.rpm,frame.torque,frame.energy*.001,frame.temp);
                }
                if(ImGui::Button(guide.english?"Export CSV":"CSV speichern")){
                    std::ofstream out(settingsPath()+".manual.csv");
                    out<<"schema,id,start_s,end_s,x,z,grade,gas,brake,clutch,prior,gear,target,rpm,slip_rpm,capacity_Nm,torque_Nm,J,C,pressure,kmh,mss,jerk,traction,hill,reason,severity,confidence,restart_s\n";
                    for(unsigned i=coach.count>64?coach.count-64:0;i<coach.count;i++){
                        auto& event=coach.events[i%64];auto& r=event.at;
                        out<<"1,"<<cues[event.cue].id<<','<<event.start<<','<<event.end<<','<<r.x<<','<<r.z<<','<<r.grade<<','<<r.pedals.gas<<','<<r.pedals.brake<<','<<r.pedals.clutch<<','<<r.prior<<','<<r.gear<<','<<r.target<<','<<r.rpm<<','<<r.slip<<','<<r.capacity<<','<<r.torque<<','<<r.energy<<','<<r.temp<<','<<r.pressure<<','<<r.speed<<','<<r.acc<<','<<r.jerk<<','<<r.slipControl<<','<<r.assist<<','<<r.reason<<','<<cues[event.cue].priority<<','<<event.confidence<<','<<event.recovered<<'\n';
                    }
                }
                if(ImGui::Button(guide.english?"Clear manual history":"Schaltverlauf löschen"))coach={};
                ImGui::TreePop();
            }
            if(review.written&&ImGui::TreeNode("Auswertung und Wiederholung")){
                for(auto& note:review.top)if(note.priority){
                    int index=int(&note-review.top);
                    ImGui::PushID(index);
                    if(ImGui::SmallButton("Zeigen")){
                        feedback.stop();review.selected=index;reviewTime=0;reviewing=true;slowPlay=false;
                    }
                    ImGui::SameLine();ImGui::TextWrapped("%.1f s   %s",note.time,note.text);
                    ImGui::PopID();
                }
                ImGui::TextWrapped("Kamera zeigt eine Blickmöglichkeit. Aufmerksamkeit unbekannt.");
                if(ImGui::Checkbox("Replay",&reviewing)){
                    feedback.stop();reviewTime=0;slowPlay=false;
                }
                if(reviewing){
                    ImGui::Combo("View",&reviewView,"Fahrersicht\0Von oben\0Außen\0");
                    ImGui::Checkbox("0.5x",&slowPlay);
                    if(slowPlay)reviewTime=std::min(5.f,reviewTime+.5f*ImGui::GetIO().DeltaTime);
                    ImGui::SliderFloat("Seconds",&reviewTime,-10,5);
                    double mark=review.top[review.selected].priority?review.top[review.selected].time:review.at(1e12)->time;
                    auto r=review.at(mark+reviewTime);
                    ImGui::Text("%.2f s  %.1f km/h  Gang %d  Blinker %d  Blick %.0f",r->time,r->speed,r->gear,r->signal,r->yaw);
                    ImGui::Text("Konflikt-ID %d   Ampel %d   Abstand ca. %.1f m",r->hazard,r->light,r->gap);
                    static const char* sight[]={"unbekannt","außerhalb","durch Fahrzeug verdeckt","im Kamerawinkel"};
                    ImGui::Text("Sichtlinie zum Ziel (2D) %s",sight[r->sight]);
                    ImGui::Text("Gas %.0f%%  Bremse %.0f%%  Kupplung %.0f%%",100*r->pedals.gas,100*r->pedals.brake,100*r->pedals.clutch);
                    if(r->ttc<2)ImGui::Text("Prognose %.2f s   Bremsung des anderen Fahrzeugs %s",r->ttc,r->braking?"ja":"unbekannt");
                    auto origin=ImGui::GetCursorScreenPos();
                    auto canvas=ImGui::GetWindowDrawList();
                    canvas->AddRectFilled(origin,{origin.x+360,origin.y+186},IM_COL32(23,36,47,255));
                    auto project=[&](float x,float z){
                        float u=x-r->x,v=z-r->z;
                        if(reviewView==1)return ImVec2(origin.x+180+8*u,origin.y+93+8*v);
                        float ahead=u*r->fx+v*r->fz,right=v*r->fx-u*r->fz;
                        if(reviewView==2)return ImVec2(origin.x+180+9*right,origin.y+120-6*ahead);
                        float d=std::max(1.f,ahead+2);
                        return ImVec2(origin.x+180+135*right/d,origin.y+45+140/d);
                    };
                    canvas->PushClipRect(origin,{origin.x+360,origin.y+186},true);
                    for(int i=0;i<r->count;i++){
                        auto& o=r->agents[i];
                        if(reviewView==0&&(o.x-r->x)*r->fx+(o.z-r->z)*r->fz<0)continue;
                        canvas->AddLine(project(o.x-o.fx*o.length,o.z-o.fz*o.length),
                            project(o.x+o.fx*o.length,o.z+o.fz*o.length),o.id==r->hazard?IM_COL32(250,80,85,255):IM_COL32(255,160,63,255),o.width*14);
                    }
                    canvas->AddLine(project(r->x,r->z),project(r->x-r->fx*4,r->z-r->fz*4),IM_COL32(80,230,200,255),14);
                    canvas->PopClipRect();ImGui::Dummy({360,186});
                }
                if(ImGui::Button("Verlauf löschen")){review.clear();reviewing=false;}
                ImGui::TreePop();
            }
            if(!encounterDrive().kind){
                static int targetBay=-1;
                if(exercise==Practice::Bay||exercise==Practice::BackBay){
                    ImGui::SliderInt("Target bay (-1 any)",&targetBay,-1,343);
                    ImGui::TextWrapped("Lots 0 / 104 / 208 plus row x 26 plus space, counting from zero. Garage 312 north, 328 south.");
                }
                if(ImGui::Button(exercise?"Start / retry exercise":"Clear exercise")){
                    auto center=bumper(a)-forward*2.27f;
                    review.clear();reviewing=false;drill={};instruction="";
                    if(practice.kind&&practice.kind==exercise){
                        previousExercise=exercise;previousStalls=coach.stalls;previousRollback=coach.peakRollback;
                    }
                    coach={};
                    practice.begin(exercise,center.x,center.z,forward.x,forward.z,2+std::fmod(now(),3.));
                    practice.target=targetBay;
                    if(exercise==Practice::Hill){
                        if(support.settled>=.4f&&support.slope*e->getGear()>0)practice.uphill=support.slope>0?1:-1;
                        else{
                            practice.running=false;
                            snprintf(practice.result,sizeof practice.result,"%s",guide.english?"Stop uphill and select uphill gear":"Am Hang halten und Bergaufgang wählen");
                        }
                    }
                }
                ImGui::TextDisabled("Select at rest. Resume and stop for 1.4 s to score.");
            }
        }
        if(ImGui::Button("Reset vehicle")){practice={};pause();a->reset(false);actor=-1;active=false;}
        ImGui::TextUnformatted("Shift   Clutch     Arrows   Drive     Space   Full brake     S   Start");
        ImGui::TextUnformatted("E / Q   Shift     X   Neutral     P   Parking brake");
        ImGui::Separator();
        if(std::getenv("SCHULE_CITY"))ImGui::Checkbox("City map",&showMap);
        ImGui::TextUnformatted("J / L   Indicators     B   Parking camera     R   Rear window     A / D   Shoulder check");
        if(!automatic&&(!direct||!hPattern))ImGui::TextUnformatted("Stop, lift off gas and hold clutch. Left / Q: 1 to N to R. Right / E: R to N to 1.");
        ImGui::TextUnformatted("H   Horn     F8   Stop force feedback");
        if(std::getenv("SCHULE_CITY"))ImGui::Checkbox("Five-second traffic warnings",&rules().enabled);
        ImGui::SliderFloat("Engine",&engineVolume,0,1);
        ImGui::SliderFloat("Rolling, shift and stall",&roadVolume,0,1);
        ImGui::SliderFloat("Street mix",&streetLevel,0,1);
        ImGui::SliderFloat("Cabin, horn and traffic volume",&cabin.volume,0,1,"%.2f");
        if(!direct)ImGui::SliderFloat("Keyboard steering rate",&turnRate,.5,3,"%.2f");

        if(ImGui::TreeNode("View and mirrors")){

            ImGui::SliderFloat("Seat height",&seat,-.09,.16);
            ImGui::SliderFloat("Seat forward (m)",&seatDepth,-.18,.18);
            ImGui::SliderFloat("Visible width (cm)",&monitorWidth,25,180);
            ImGui::SliderFloat("Viewing distance (cm)",&monitorDistance,25,160);
            if(ImGui::Button("Apply monitor geometry"))fov=clamp(Optics::vertical(monitorWidth,monitorDistance,size.x/size.y),15,85);
            ImGui::SliderFloat("Vertical field of view",&fov,15,85);
            for(int i=0;i<3;i++){
                ImGui::PushID(i);
                ImGui::TextUnformatted(i==0?"Centre":i==1?"Left":"Right");
                ImGui::SliderFloat("Yaw trim",&mirrorYaw[i],-12,12);
                ImGui::SliderFloat("Pitch trim",&mirrorPitch[i],-8,8);
                ImGui::PopID();
            }
            ImGui::Checkbox("Mirrors",&showMirrors);
            ImGui::SliderFloat("Side angle",&sideAngle,10,35);
            ImGui::SliderFloat("Side field",&sideField,16,35);
            ImGui::SliderFloat("Centre field",&centerField,6,25);
            if(ImGui::Button("Reset mirror angles")){
                for(int i=0;i<3;i++)mirrorYaw[i]=mirrorPitch[i]=0;
                sideAngle=Optics::sideYaw;sideField=Optics::sideFov;centerField=Optics::centerFov;
            }
            ImGui::TreePop();
        }
        if(!replay&&std::ifstream(settingsPath()+".original")&&ImGui::Button("Restore pre-upgrade preferences")){
            shutdown();
            std::ifstream backup(settingsPath()+".original");
            std::ofstream restore(settingsPath()+".tmp");
            restore<<backup.rdbuf();restore.close();
            if(restore&&std::rename((settingsPath()+".tmp").c_str(),settingsPath().c_str())==0){
                powerProfile=0;autoPower=false;roadVolume=.32f;seatDepth=0;engineVolume=1;streetLevel=1;
                for(int i=0;i<3;i++)mirrorYaw[i]=mirrorPitch[i]=0;
                loadSettings();
            }
        }
        if(ImGui::Button("Restore driving defaults")){
            shutdown();
            for(int i=0;i<3;i++)mirrorYaw[i]=mirrorPitch[i]=0;
            powerProfile=0;autoPower=false;streetLevel=1;roadVolume=.32f;engineVolume=1;seatDepth=0;feedback.physical=true;
            seat=0;fov=65;showMap=showMirrors=rules().enabled=fullRange=true;
            feedback.gain=Feedback::defaultGain;feedback.enabled=true;
            feedback.detail=.26f;feedback.damping=.21f;sideAngle=Optics::sideYaw;sideField=Optics::sideFov;centerField=Optics::centerFov;
            hillEnabled=false;cap=30;range=320;resolution=1;automatic=hPattern=false;
            cabin.volume=.55f;mirrorRate=15;turnRate=1.25f;
        }


    }
    ImGui::End();
    ImGui::PopStyleVar(3);ImGui::PopStyleColor(3);
}
}
