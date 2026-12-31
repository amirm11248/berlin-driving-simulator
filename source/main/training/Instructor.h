#pragma once
#include "School.h"
#include "Powertrain.h"
namespace School {
struct LessonCue {const char *id,*de,*en;float delay;int priority;};
inline constexpr LessonCue cues[]={
 {"C01","Beim Bremsen früher auskuppeln","Disengage earlier as you stop",0,3},
 {"C02","Am Schleifpunkt mehr Zeit oder Motorkraft geben","Pause at the bite or add power",0,3},
 {"C03","Kupplung sanfter lösen","Ease through the clutch bite",0,1},
 {"C04","Hohe Schleifenergie. Gas reduzieren","High slip energy. Reduce launch revs",.7f,2},
 {"C05","Kupplung schleift. Pedal ganz lösen","Clutch slipping. Release fully",3,2},
 {"C06","Am Hang mit der Bremse halten","Hold the hill with the brake",1.3f,2},
 {"C07","Lange ausgekuppelt. Motorbremse nutzen","Long coast. Consider engine braking",5,1},
 {"C08","Feststellbremse prüfen","Check parking brake",.4f,2},
 {"G01","Untertourig. Kleineren Gang prüfen","Labouring. Consider a lower gear",.6f,2},
 {"G02","Hohe Drehzahl. Hochschalten prüfen","High RPM. Consider shifting up",2,1},
 {"G03","Schaltung abgewiesen. Auskuppeln und neu wählen","Shift rejected. Disengage and reselect",0,2},
 {"G04","Vor dem Herunterschalten Drehzahl anpassen","Match revs on downshifts",0,2},
 {"G05","Richtung gesperrt. Erst anhalten","Direction locked. Stop first",0,3},
 {"G06","Beim Auskuppeln Gas zurücknehmen","Revs flaring. Ease off throttle",.85f,1},
 {"G07","Leerlauf. Gangwahl prüfen","Neutral. Check selection",1,1},
 {"G08","Drehzahl fällt unter Last. Gang prüfen","Losing speed under load. Check gear",.65f,2},
 {"G09","Schaltung unterbrochen. Neu wählen","Interrupted shift. Reselect",0,2},
 {"B01","Bremsdruck gleichmäßiger aufbauen","Build brake pressure smoothly",0,1},
 {"B02","Vor dem Stillstand Bremsdruck verringern","Ease pressure before stopping",0,1},
 {"B03","Konflikt voraus. Bremsbereitschaft prüfen","Closing conflict. Prepare to brake",.2f,4},
 {"B04","Gas und Bremse gleichzeitig","Throttle and brake overlap",.55f,2},
 {"B05","Bremsen heiß. Motorbremse nutzen","Hot brakes. Use engine braking",1,3},
 {"H01","Rückrollen. Bremse nutzen","Rolling downhill. Apply brake",0,3},
 {"H02","Anfahrhilfe abgelaufen. Fahrzeug sichern","Hill assist expired. Secure vehicle",0,3},
 {"P01","Fahrzeug rollt. Feststellbremse prüfen","Rolling with ignition off. Secure vehicle",.4f,4},
 {"E01","Start gesperrt. Leerlauf oder Kupplung und Bremse","Start blocked. Neutral or clutch and brake",.2f,2},
 {"E02","Motor abgewürgt. Sichern und neu starten","Stall. Secure and restart",0,3},
 {"S01","Radschlupf. Last reduzieren","Wheel slip. Reduce demand",.35f,2},
 {"S02","Kontakt. Abstand prüfen","Contact. Check clearance",0,5},
 {"S03","Motor aus. Lenkhilfe prüfen","Engine off. Check steering assist",0,1},
 {"G05","Überdrehzahl durch Räder. Auskuppeln","Mechanical over-rev. Disengage clutch",.04f,3},
 {"E01","Anlasser abkühlen lassen oder Batterie prüfen","Rest starter or check charge",.1f,2}
};
struct EvidenceFrame {
    double time=0,energy=0;
    Controls pedals;
    float x=0,z=0,grade=0,speed=0,rpm=0,slip=0,torque=0,capacity=0,temp=20,pressure=0,rotor=20,acc=0,jerk=0;
    int gear=0,prior=0,target=0,top=5,reason=0;
    unsigned rejected=0,hits=0;
    bool running=false,key=false,park=false,assist=false,conflict=false,slipControl=false,blocked=false,hot=false,shifting=false;
};
// Six seconds before and four after each event, sampled at up to 10 Hz.
// Retain only the driver's trajectory here. Review owns the traffic clips.
struct ManualClip {
    struct Point {double t;float x,z,rpm,speed,gas,brake,clutch;int gear;};
    std::array<Point,104> path{};
    unsigned size=0;
};
struct Instructor {
    struct Event {EvidenceFrame at;int cue=0;double start=0,end=0,recovered=0;float confidence=0;};
    std::array<Event,64> events{};
    std::array<ManualClip,64> clips{};
    std::array<ManualClip::Point,61> history{};
    unsigned samples=0;
    double sampled=-1;
    struct Timer {float duration=0;double until=0;bool active=false;unsigned serial=0;};
    Timer timer[sizeof cues/sizeof *cues]{};
    EvidenceFrame last;
    unsigned count=0,stalls=0,starts=0,failed=0;
    float finalStop=0,rollback=0,peakRollback=0,peakJerk=0,release=0,expired=0;
    double recovery=0,stallAt=-1;
    bool ready=false;
    void update(EvidenceFrame f){
        float dt=f.time-last.time;
        if(!ready||!(dt>0&&dt<=.15f)){
            last=f;ready=true;return;
        }
        f.acc=last.acc+((f.speed-last.speed)/(3.6f*dt)-last.acc)*dt/(.09f+dt);
        f.jerk=last.jerk+((f.acc-last.acc)/dt-last.jerk)*dt/(.08f+dt);
        peakJerk=std::max(peakJerk,std::abs(f.jerk));
        if(f.time-sampled>=.099){
            sampled=f.time;
            ManualClip::Point point{f.time,f.x,f.z,f.rpm,f.speed,f.pedals.gas,f.pedals.brake,f.pedals.clutch,f.gear};
            history[samples++%61]=point;
            for(unsigned k=0;k<std::min(count,64u);k++){
                unsigned index=(count-1-k)%64;
                if(f.time-events[index].at.time>4)break;
                auto& clip=clips[index];
                if(clip.size<clip.path.size())clip.path[clip.size++]=point;
            }
        }
        auto mark=[&](int i,bool state){
            Timer& t=timer[i];
            if(!state){t.active=false;t.duration=0;return;}
            t.duration+=dt;
            if(t.active){
                if(count-t.serial<events.size())events[t.serial%events.size()].end=f.time;
                return;
            }
            if(t.duration<cues[i].delay||f.time<t.until)return;
            t.active=true;t.until=f.time+2;t.serial=count++;
            auto& clip=clips[t.serial%64];
            clip.size=0;
            for(unsigned k=samples>61?samples-61:0;k<samples;k++)
                if(f.time-history[k%61].t<=6)clip.path[clip.size++]=history[k%61];
            events[t.serial%events.size()]={f,i,f.time-t.duration,f.time,0,cues[i].priority>=3?.9f:.65f};
        };
        auto c=f.pedals;
        float v=std::abs(f.speed),rpm=f.rpm,power=std::abs(f.slip*f.torque)*.10472f;
        bool coupled=f.gear&&c.clutch<.3f,drive=f.running&&f.gear;
        bool stall=last.running&&!f.running&&f.key;
        if(stall){++stalls;stallAt=f.time;}
        if(f.running&&!last.running){
            ++starts;
            if(stallAt>=0){
                recovery=f.time-stallAt;
                for(auto& e:events)if(e.at.time==stallAt)e.recovered=recovery;
                stallAt=-1;
            }
        }
        bool stop=stall&&coupled&&v<12&&last.pedals.brake>.1f&&last.acc<-.1f;
        bool launch=stall&&!stop&&f.gear&&c.clutch<.82f&&v<6&&last.pedals.brake<.1f;
        mark(0,stop);mark(1,launch);mark(26,stall&&!stop&&!launch);
        release=last.pedals.clutch-c.clutch>dt*2?.18f:std::max(0.f,release-dt);
        bool shock=drive&&release>0&&std::abs(f.jerk)>12&&std::abs(f.torque-last.torque)>35;
        bool down=f.gear>0&&f.prior>f.gear&&last.slip< -300;
        mark(2,shock&&!down);mark(11,shock&&down);
        bool hill=std::abs(f.grade)>.025f;
        mark(3,drive&&v<9&&power>8000&&rpm>(hill?3500:2600));
        mark(4,drive&&v>12&&c.clutch>.09f&&power>350);
        mark(5,drive&&hill&&v<.6f&&!f.park&&c.brake<.1f&&f.grade*f.gear>0&&power>550);
        mark(6,v>25&&c.clutch>.93f&&c.brake<.05f&&!f.conflict);
        mark(7,drive&&v>1&&f.park&&f.torque>20);
        bool lug=drive&&coupled&&f.gear>1&&rpm<1200&&c.gas>.43f&&f.torque>25;
        mark(8,lug&&f.acc>=-.25f);mark(15,lug&&f.acc<-.25f);
        mark(9,drive&&coupled&&std::abs(f.slip)<150&&f.gear>0&&f.gear<f.top&&rpm>5000&&c.gas>.1f&&c.gas<.65f);
        bool miss=f.rejected!=last.rejected;
        if(miss)++failed;
        bool interrupted=f.reason==Transmission::Interrupted||f.reason==Transmission::Timeout;
        mark(10,miss&&!interrupted&&f.reason!=Transmission::Direction);
        mark(12,miss&&f.reason==Transmission::Direction);mark(16,miss&&interrupted);
        mark(30,coupled&&rpm>6900&&f.torque< -5);
        mark(13,f.running&&(c.clutch>.85f||(!f.gear&&v<1))&&rpm>2700&&c.gas>.25f&&!f.shifting);
        mark(14,!f.gear&&!f.shifting&&v>5&&c.gas>.3f&&c.clutch<.2f);
        bool comfort=stallAt<0&&!f.conflict&&!f.slipControl&&c.brake<.85f;
        mark(17,comfort&&f.speed>8&&f.jerk< -18&&c.brake-last.pedals.brake>.15f);
        if(last.speed>.2f&&v<=.2f)finalStop=.12f;else finalStop=std::max(0.f,finalStop-dt);
        mark(18,comfort&&finalStop>0&&v<=.2f&&f.jerk>10&&f.pressure>.45f);
        mark(19,f.conflict&&v>8&&c.brake<.1f&&f.acc> -1);
        mark(20,c.brake>.3f&&c.gas>.3f&&!f.shifting&&!(hill&&v<1&&f.grade*f.gear>0&&c.clutch>.45f));mark(21,f.rotor>350);
        if(f.assist)expired=1;else expired=std::max(0.f,expired-dt);
        rollback=hill&&f.gear*f.grade>0&&f.speed*f.grade<0?rollback+v*dt/3.6f:0;
        peakRollback=std::max(rollback,peakRollback);
        mark(22,rollback>.3f&&!expired);mark(23,rollback>.3f&&expired>0&&!f.assist);
        mark(24,!f.key&&!f.park&&hill&&v>.5f&&v<6&&c.brake<.05f);
        mark(25,f.blocked&&!f.hot);mark(31,f.hot);mark(27,f.slipControl&&v>8);
        mark(28,f.hits>last.hits);
        last=f;
    }
};
}
