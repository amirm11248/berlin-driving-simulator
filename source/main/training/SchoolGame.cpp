#include "SchoolGame.h"
#include "Wheel.h"
#include "Feedback.h"
#include "Cockpit.h"
#include "OverlayWrapper.h"
#include "MacOS.h"
#include "Application.h"
#include "Actor.h"
#include "ActorManager.h"
#include "GameContext.h"
#include "Engine.h"
#include "InputEngine.h"
#include "GfxScene.h"
#include "Terrain.h"
#include "Scenery.h"
#include "City.h"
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
static Feedback feedback;
static Stream keys;
static Selector selector;
static int routeCount=0;
static Vector3 route[32];
static bool startup=true, chase=false, accord=false;
static const bool pad=std::getenv("SCHULE_PAD")!=nullptr;
static bool direct=false,active=false,manualPause=true,menuReleased=false,resumeHeld=false;
static int actor=-1,step=-1;
static double previous=0,startTime=0,until=0;
static float speed=0,gap=15,lateral=0,yaw=0;
static Vector3 origin,axis,eye,look,forward;
static Mirror mirrors[3];
static bool showMirrors=true,showMap=true;
static Cabin cabin;
static float fov=65,seat=0,mirrorRate=24,turnRate=1.25f;
static bool fullRange=true;
static std::string settingsPath(){return std::string(std::getenv("HOME"))+"/RigsOfRods/drive-v2.txt";}
static void saveSettings(){
    if(replay)return;
    std::ofstream out(settingsPath());
    out<<seat<<" "<<fov<<" "<<showMirrors<<" "<<mirrorRate<<" "<<showMap<<" "
       <<cabin.volume<<" "<<turnRate<<" "<<rules().enabled<<" "<<fullRange<<"\n";
}
static void loadSettings(){
    if(replay)return;
    std::ifstream in(settingsPath());
    if(in){
        in>>seat>>fov>>showMirrors>>mirrorRate>>showMap>>cabin.volume>>turnRate>>rules().enabled>>fullRange;
        seat=clamp(seat,-.09,.16);fov=clamp(fov,45,85);mirrorRate=clamp(mirrorRate,10,60);
        cabin.volume=clamp(cabin.volume);turnRate=clamp(turnRate,.5,3);
    }
}
static double nextMirror=0;
static float filtered=0;
static Controls c;

static const char* warning="";
static Stream& source(){return direct?wheel.input:keys;}
static void pause(){
    feedback.stop();
    keys.flush();wheel.input.flush();selector={};manualPause=true;menuReleased=resumeHeld=false;
}
void suspend(){
    cabin.close();nearby().count=0;pause();active=false;
    for(auto& m:mirrors)if(m.camera)m.destroy(App::GetGfxScene()->GetSceneManager());
}
static void resume(){
    if(source().arm()){if(!startup)saveSettings();if(feedback.mode!=Feedback::Ready)feedback.stop();manualPause=false;}
}
static Vector3 bumper(ActorPtr a){return accord?(a->getNodePosition(221)+a->getNodePosition(222))*.5f:(a->getNodePosition(0)+a->getNodePosition(1))*.5f;}
static Vector3 heading(ActorPtr a){
    auto d=accord?a->GetCameraDir():bumper(a)-(a->getNodePosition(12)+a->getNodePosition(13))*.5f;
    d.y=0;return d.normalisedCopy();
}
static void park(ActorPtr a){
    if(replay&&std::getenv("SCHULE_FPS"))App::gfx_fps_limit->setVal(std::atoi(std::getenv("SCHULE_FPS")));
    rules()=Rules();loadSettings();assist()={};filtered=0;App::GetOverlayWrapper()->showDashboardOverlays(false,a);
    auto e=a->ar_engine;
    e->setAutoMode(SimGearboxMode::MANUAL);
    e->offStart();
    a->ar_parking_brake=true;
    a->ar_brake=1;
    actor=a->getInstanceId();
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
    float rate=dt*turnRate*(target==0?1.5f:1.f);
    v.steer=keys.last.steer+clamp(target-keys.last.steer,-rate,rate);
    v.buttons=key(OIS::KC_S)*Start|key(OIS::KC_P)*Park|key(OIS::KC_X)*Neutral|
        key(OIS::KC_Y)*Reverse|key(OIS::KC_E)*Up|key(OIS::KC_Q)*Down|
        key(OIS::KC_V)*View|key(OIS::KC_M)*Menu|key(OIS::KC_J)*Left|key(OIS::KC_L)*Right;
    return v;
}
// Synthetic pedals exercise the same selector and real RoR simulation.
static Controls recording(float t){
    Controls v;
    const char* mode=std::getenv("SCHULE_TEST");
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
    if(!std::strcmp(mode,"abs")||!std::strcmp(mode,"swerve")){
        if(t>3.5&&t<7)v.gas=.8f;
        if(t>=7){v.clutch=1;v.gas=0;v.brake=1;}
        if(!std::strcmp(mode,"swerve")&&t>6.55&&t<6.95)v.steer=.64f;
        return v;
    }
    static bool braking=false;
    braking|=gap<.5f+speed*speed/105.f;
    if(braking){v.clutch=1;v.brake=.55;v.gas=0;}
    return v;
}
static void shift(ActorPtr a,int request,Controls at,double time){
    auto e=a->ar_engine;
    int g=e->getGear();
    int next=(request&Down)?g-1:g+1;
    float predicted=next>0&&next<=e->getNumGears()?std::abs(speed)*e->getGearRatio(next)*e->getDiffRatio()/(.31f*6.283185f*.06f):0;
    int target=selector.target(g,request,at.clutch,speed,e->getNumGears(),predicted,e->getShiftUpRPM());
    if(*selector.warning){warning=selector.warning;until=time+1.6;}
    if(target==g)return;
    e->setManualClutch(at.clutch);
    e->shiftTo(target);
    if(e->getGear()!=target){warning="Gear not engaged";until=time+1.6;}
}
bool drive(ActorPtr a,float frame){
    if(!std::getenv("FAHRSCHULE") || (a->ar_filename!="linde.truck" && (a->ar_filename!="accord.truck"||a->getNodeCount()<228)) || !a->ar_engine || a->getNodeCount()<28)return false;
    auto e=a->ar_engine;
    if(a!=App::GetGameContext()->GetPlayerActor()){
        a->ar_brake=1;e->autoSetAcc(0);e->setManualClutch(1);e->SetStarterInput(false);
        suspend();return true;
    }
    active=true;
    accord=a->ar_filename=="accord.truck";
    if(actor!=a->getInstanceId())park(a);
    double time=App::GetGameContext()->GetActorManager()->GetTotalTime();
    float dt=clamp(time-previous,0,.1);previous=time;
    auto f=heading(a),p=bumper(a);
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
    if(!direct)keys.submit(replay?recording(time-startTime):keyboard(dt),now());
    auto& s=source();
    if(replay&&time-startTime<.5)resume();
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
    c=s.armed?s.last:Controls{};
    if(direct&&fullRange&&!manualPause){
        auto cal=wheel.calibration;
        cal.left=0;cal.right=65535;
        c.steer=cal.apply(wheel.input.raw).steer;
    }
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
        if(edge.press&(Up|Down|Neutral))shift(a,edge.press,edge.at,time);
    }
    s.count=0;
    if(direct && App::GetInputEngine()->isKeyDown(OIS::KC_F8))feedback.stop();
    if(direct && App::GetInputEngine()->isKeyDown(OIS::KC_M))pause();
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
            if(!replay)feedback.drive(c.steer,speed,dt,axle);
            else if(axle.valid()&&dt>0){
                static SteeringFeel preview;
                int level=preview.update(c.steer,speed,dt,feedback.gain,feedback.damping,feedback.detail,axle);
                fprintf(stderr,"RACK,%.4f,%.2f,%.3f,%.4f,%.3f,%.3f,%.3f,%.3f,%d,%.4f\n",time-startTime,speed,c.steer,axle.rack,axle.rightLoad,axle.leftLoad,axle.rightRise,axle.leftRise,level,preview.road);
            }
        }
    }
    a->ar_physics_paused=manualPause;
    if(manualPause){c={};c.brake=1;c.clutch=1;}
    if(selector.reverse(c,e->getGear(),speed,dt))shift(a,Reverse,c,time);
    e->setManualClutch(c.clutch);
    e->autoSetAcc(c.gas);
    bool crank=(c.buttons&Start)&&!e->isRunning()&&(e->getGear()==0||(c.clutch>=.95&&c.brake>=.2));
    if(crank&&!e->hasContact())e->toggleContact();
    e->SetStarterInput(crank);
    a->ar_brake=c.brake;
    cabin.update(dt,manualPause||std::abs(speed)<.5f?0:c.brake,speed,!manualPause&&a->getBlinkType()!=BLINK_NONE,replay);
    a->ar_hydro_dir_command=c.steer;
    a->ar_hydro_speed_coupling_active=!direct;
    float angle=c.hat==6?105:c.hat==2?-105:c.hat==4?180:c.hat==0?165:0;
    if(!replay&&!manualPause){
        auto input=App::GetInputEngine();
        if(input->isKeyDown(OIS::KC_B))angle=180;
        else if(input->isKeyDown(OIS::KC_A))angle=105;
        else if(input->isKeyDown(OIS::KC_D))angle=-105;
    }
    if(yaw==180&&angle!=180)yaw=angle;
    yaw+=(angle-yaw)*clamp(dt*16);
    forward=f;
    eye=p-f*1.83f-right*.35f+Vector3::UNIT_Y*(.91f+seat);
    look=Ogre::Quaternion(Ogre::Degree(yaw),Vector3::UNIT_Y)*f-Vector3::UNIT_Y*.105f;
    if(accord){
        eye=(a->getNodePosition(3)+a->getNodePosition(11))*.5f-f*.12f-right*.35f+Vector3::UNIT_Y*(.86f+seat);
        look=Ogre::Quaternion(Ogre::Degree(yaw),Vector3::UNIT_Y)*a->GetCameraDir()-Vector3::UNIT_Y*.16f;
    }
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
            fprintf(stderr,"AIDS,%d,%d,%d,%d,%.3f,%.3f\n",tick,state.abs>0,state.tc>0,state.esc>0,state.yaw,state.pressure);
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
        fprintf(stderr,"TRACE,%.4f,%.4f,%.3f,%d,%.1f,%.3f,%.3f,%.2f,%.2f,%d,%d,%.3f,%.4f\n",time-startTime,gap,speed,e->getGear(),e->getRPM(),c.clutch,e->getClutch(),e->getTorque(),c.brake,e->isRunning(),a->getParkingBrake(),lateral,frame);
        if(time-startTime>(!std::strcmp(std::getenv("SCHULE_TEST"),"gears")?7:22))App::GetGameContext()->PushMessage(Message(MSG_APP_SHUTDOWN_REQUESTED));
    }
    return true;
}
void camera(){
    if(!active)return;
    auto node=App::GetCameraManager()->GetCameraNode();
    App::GetCameraManager()->GetCamera()->setNearClipDistance(.105f);
    App::GetCameraManager()->GetCamera()->setFOVy(Ogre::Degree(chase?48.f:fov));
    if(showMirrors&&!chase&&now()>=nextMirror){
        nextMirror=now()+1./mirrorRate;
        auto side=forward.crossProduct(Vector3::UNIT_Y);
        for(int i=0;i<3;i++){
            int sign=i==0?0:i==1?-1:1;
            auto& m=mirrors[i];
            if(!m.target)continue;
            m.camera->setPosition(eye+side*(.35f+sign*.99f)+forward*(sign?.45f:-2.42f));
            m.camera->setDirection((-forward+side*(sign*.32f)-Vector3::UNIT_Y*(sign?.18f:.10f)).normalisedCopy());
            m.target->update();
        }
    }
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
static void setup(){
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
    ImGui::Text("046d:c262   Version %04x   %s",wheel.version,wheel.status);
    if(!replay && wheel.device){
        auto mode=feedback.mode.load();
        if(mode==Feedback::Off||mode==Feedback::Failed){
            if(mode==Feedback::Failed)ImGui::TextUnformatted("Force feedback unavailable. Input only.");
            if(ImGui::Button("Release centering spring"))feedback.open(wheel.device);
        }else if(mode==Feedback::Opening)ImGui::TextUnformatted("Connecting G920 ...");
        else{
            ImGui::TextUnformatted("Centering spring off   |   F8: Stop feedback");
            if(direct && step<0 && s.seen && s.last.neutral()){
                if(mode==Feedback::Free){
                    ImGui::TextUnformatted("Secure wheel and keep hands clear. Test moves wheel!");
                    if(ImGui::Button("Test left pulse (40 ms)")){
                        feedback.stamp=now();feedback.mode=Feedback::Pulse;
                    }
                }
                if(mode==Feedback::Pulse)feedback.stamp=now();
                if(mode==Feedback::Confirm){
                    if(ImGui::Button("I felt a brief left pulse then no force. Enable feedback"))feedback.mode=Feedback::Ready;
                }
            }
            if(mode==Feedback::Ready){
                ImGui::TextUnformatted("Driving feedback");
                ImGui::SliderFloat("Strength",&feedback.gain,0,.05f,"%.3f");
                ImGui::SliderFloat("Road texture",&feedback.detail,0,.65f);
                ImGui::SliderFloat("Damping",&feedback.damping,0,.3f);
            }
            if(mode!=Feedback::Free && ImGui::Button("Disable feedback"))feedback.stop();
        }
    }
    if(!s.seen)return;
    const char* labels[]={"Throttle","Brake","Clutch"};
    auto mapping=wheel.calibration;
    if(fullRange){mapping.left=0;mapping.right=65535;}
    Controls sample=mapping.apply(r);
    ImGui::Text("Wheel %d   %+.1f degrees     Buttons %03x    POV %d",r.x,(r.x-32768)*900.f/65535.f,r.buttons,r.hat);
    for(int i=0;i<3;i++){
        ImGui::Text("%-10s %3d",labels[i],r.pedal[i]);ImGui::SameLine();
        ImGui::ProgressBar(i==0?sample.gas:i==1?sample.brake:sample.clutch,ImVec2(220,15));
    }
    ImGui::Text("Steering %+.0f%%    %s",sample.steer*100,fullRange?"900 degrees":wheel.calibration.limited?"Short travel":"Calibrated");
    if(step<0){
        if(ImGui::Button("Calibrate wheel")){if(feedback.mode==Feedback::Off && wheel.device)feedback.open(wheel.device);feedback.stop();step=0;draft={};}
        if(calibrated){
            ImGui::SameLine();
            if(!direct&&ImGui::Button("Use G920")){direct=true;pause();if(feedback.mode==Feedback::Off)feedback.open(wheel.device);}
        }
        return;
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
        ImGui::Text("Hold at a comfortable limit. Raw %d / %d",std::abs(r.x-draft.center),span);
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
        for(int i=0;i<3;i++)ImGui::Text("%s: %d -> %d",labels[i],draft.rest[i],draft.end[i]);
        if(ImGui::Button("Save and use calibration")){
            auto path=profile();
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
    if(!replay)wheel.open();
    static unsigned generation=0;
    if(generation!=wheel.input.generation){
        generation=wheel.input.generation;
        feedback.close();
    }
    if(direct&&knownVersion!=wheel.version){pause();direct=false;}
    if(pad)yard();
    auto scene=App::GetGfxScene()->GetSceneManager();
    panorama(scene,eye,std::getenv("SCHULE_SKY"));
    if(std::getenv("SCHULE_FALL"))stripes(scene,App::GetGameContext()->GetTerrain());
    auto e=a->ar_engine;
    auto size=ImGui::GetIO().DisplaySize;
    if(std::getenv("SCHULE_CITY"))city(scene,App::GetGameContext()->GetTerrain(),bumper(a)-forward*2,forward,a->getVelocity(),manualPause?0:std::min(.1f,ImGui::GetIO().DeltaTime),speed);
    if(std::getenv("SCHULE_CITY")&&!manualPause&&!replay){
        // Compare approach and departure headings only at a street junction.
        static Vector3 incoming=Vector3::ZERO,center;
        static int signal=0;
        auto pos=bumper(a);pos.y=0;
        Vector3 node(64+128*std::round((pos.x-64)/128),0,64+128*std::round((pos.z-64)/128));
        if(actor<0||speed<-.5f||previous-startTime<1)incoming=Vector3::ZERO;
        else if(incoming.isZeroLength()){
            if(pos.distance(node)<13&&speed>1&&(node-pos).dotProduct(forward)>8){
                incoming=forward;center=node;signal=0;
            }
        }else{
            if(a->getBlinkType()==BLINK_LEFT)signal=-1;
            if(a->getBlinkType()==BLINK_RIGHT)signal=1;
            bool circle=(center.x==448||center.x==704)&&(center.z==448||center.z==704);
            if(pos.distance(center)>(circle?17:13)){
                float turn=forward.dotProduct(incoming.crossProduct(Vector3::UNIT_Y));
                if(pos.distance(center)<21&&speed>1){
                    if(circle&&signal!=1)rules().warn("Signal right before leaving the roundabout");
                    if(!circle&&std::abs(turn)>.8f&&signal*turn<0.5f)rules().warn("Signal before turning");
                }
                incoming=Vector3::ZERO;
            }
        }
    }
    if(accord)contact(scene,App::GetGameContext()->GetTerrain(),bumper(a),forward);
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
        auto& alert=rules();
        if(std::getenv("SCHULE_CITY")){
            ImVec2 center(size.x-54,55);
            draw->AddCircleFilled(center,35,IM_COL32(209,38,33,255),40);
            draw->AddCircleFilled(center,28,IM_COL32_WHITE,40);
            draw->AddText(ImGui::GetFont(),30,{center.x-15,center.y-15},IM_COL32_BLACK,alert.limit==30?"30":"50");
            if(alert.remaining>0&&alert.enabled){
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
        const char* blink=a->getBlinkType()==BLINK_LEFT?"<<<":a->getBlinkType()==BLINK_RIGHT?">>>":"";
        draw->AddText(ImGui::GetFont(),18,{24,size.y-32},IM_COL32_WHITE,"M   Settings     V   Camera     B   Rear     J / L   Signals");
        draw->AddText(ImGui::GetFont(),21,{24,size.y-62},IM_COL32(255,208,112,255),previous<until?warning:blink);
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
        ImGui::TextUnformatted("Manual transmission     /     V   Change view");
        ImGui::Separator();
        if(ImGui::Button("Reset vehicle")){pause();a->reset(false);actor=-1;active=false;}
        ImGui::TextUnformatted("Shift   Clutch     Arrows   Drive     Space   Full brake     S   Start");
        ImGui::TextUnformatted("E / Q   Shift     X   Neutral     Y   Reverse     P   Parking brake");
        ImGui::Separator();
        if(std::getenv("SCHULE_CITY"))ImGui::Checkbox("City map",&showMap);
        ImGui::TextUnformatted("J / L   Indicators     B   Rear view     A / D   Shoulder check");
        ImGui::TextUnformatted("For reverse, hold clutch and brake in neutral, then hold Y.");
        if(std::getenv("SCHULE_CITY"))ImGui::Checkbox("Five-second traffic warnings",&rules().enabled);
        ImGui::SliderFloat("Brake and indicator volume",&cabin.volume,0,1,"%.2f");
        ImGui::SliderFloat("Keyboard steering rate",&turnRate,.5,3,"%.2f");
        ImGui::Checkbox("G920 full range (900 degrees, overrides short travel)",&fullRange);
        if(ImGui::TreeNode("View and mirrors")){
            ImGui::SliderFloat("Mirror refresh (Hz)",&mirrorRate,10,60,"%.0f");
            ImGui::SliderFloat("Seat height",&seat,-.09,.16);
            ImGui::SliderFloat("Field of view",&fov,45,85);
            ImGui::Checkbox("Mirrors",&showMirrors);
            ImGui::TreePop();
        }
        if(ImGui::Button("Restore driving defaults")){
            seat=0;fov=65;showMap=showMirrors=rules().enabled=fullRange=true;
            cabin.volume=.55f;mirrorRate=24;turnRate=1.25f;
        }
        setup();
        ImGui::Separator();
        if(ImGui::Button("Keyboard")){direct=false;pause();}
        ImGui::SameLine();ImGui::Text("%s   |   Release controls to resume",direct?"G920":"Keyboard");
        if(source().seen&&source().last.neutral()&&step<0){
            if(ImGui::Button("Resume    [M / Menu]"))resume();
        }
    }
    ImGui::End();
    ImGui::PopStyleVar(3);ImGui::PopStyleColor(3);
}
}
