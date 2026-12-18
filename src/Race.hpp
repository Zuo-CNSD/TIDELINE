#pragma once
#include "Track.hpp"
#include <deque>
#include <functional>

namespace tide {
constexpr float tick=1.f/120.f;
constexpr int samplesPerSec=20;
constexpr int sampleTicks=120/samplesPerSec;
struct Input {
    float gas=0.f,brake=0.f,turn=0.f;
    bool drift=false,boost=false;
};
struct Pose{
    float s=0,x=0,y=0,speed=0;
    float yaw=0,roll=0,pitch=0;
    float boost=0,thrust=0,drift=0,brake=0,contact=0,draft=0;
};
inline Pose interpolate(const Pose& a,const Pose& b,float u){
    Pose o;
    #define TIDE_MIX(field) o.field=lerp(a.field,b.field,u)
    TIDE_MIX(s);TIDE_MIX(x);TIDE_MIX(y);TIDE_MIX(speed);
    TIDE_MIX(yaw);TIDE_MIX(roll);TIDE_MIX(pitch);
    TIDE_MIX(boost);TIDE_MIX(thrust);TIDE_MIX(drift);TIDE_MIX(brake);
    TIDE_MIX(contact);TIDE_MIX(draft);
    #undef TIDE_MIX
    return o;
}
struct LapRecord{
    int course=0,hull=0,paint=0;
    float seconds=0;
    std::vector<Pose> frames;
    bool valid()const{return seconds>1&&frames.size()>=20;}
    Pose at(float time)const;
    float delta(float s,float sec)const;
};
struct Car {
    int pilot=0,hull=0,paint=0,slot=0;
    float s=0,x=0,speed=0,heading=0;
    float lateral=0,wheel=0,yaw=0,bank=0,nose=0;
    float health=1.f,energy=64,burst=0,boost=0,boostLock=0;
    float drift=0,driftHeat=0,driftTime=0,slip=0;
    float air=0,flyTime=0,flyDuration=0,flightH=0,contact=0,wallLock=0;
    float throttle=0,brake=0,draft=0,starts=0;
    float finish=0,best=0,last=0,lapStart=0,cutAt=0;
    float peak=0,boostSeconds=0,driftMeters=0,airMeters=0;
    int completed=0,padCount=0,hits=0,passed=0,perfects=0;
    int position=1;
    float navLane=0,decision=0,risk=0;
    bool drifting=false,pushing=false;
    Pose pose()const{return {s,x,air,speed,yaw,bank,nose,boost,throttle,drift,brake,contact,draft};}
};
enum class Event:int {
    Count, Launch, Perfect, Boost, Empty, Pad, Air, Land, Drift, Brush, Impact, Bump, Draft,
    Lead, Pass, Ring, Miss, Sector, LastLap, Lap, Record, Finish
};
struct Cue{
    Event event;
    float intensity=1;
    int pilot=-1;
};
enum class Phase:int {Intro,Count,Run,Coast,Done};
struct ReplayFrame{
    float time=0;
    std::array<Pose,grid> poses{};
};
struct Race {
    RaceChoice config;
    Phase phase=Phase::Intro;
    std::array<Car,grid> cars{};
    Car atFinish{};
    const Car& player()const{return resultSet?atFinish:cars[0];}
    std::array<int,grid> order{};
    std::vector<Cue> events;
    std::deque<ReplayFrame> replay;
    std::vector<float> splits;
    std::vector<int> ringStates;
    LapRecord ghost,lapRecord,newRecord;
    float sceneTime=0,stage=0,flash=0,shake=0,ringFlash=0,deltaBest=0;
    float displayBest=0,leadTime=0,newLapTime=0,impactSide=0;
    float raceDistance=0;
    float guestShake=0,guestPress=-4,guestPrevious=0,finishLimit=0;
    int guestLaunch=0;
    static constexpr float duelGrace=25.f;
    bool driving(int id)const{return id==0||(id==1&&config.duel());}
    int winner()const{
        if(!config.duel()||!resultSet)return -1;
        if(cars[0].finish&&cars[1].finish&&std::lround(cars[0].finish*1000)==std::lround(cars[1].finish*1000))return -1;
        return order[0];
    }
    const char *driver(int id)const{return config.duel()?(id?"2P":"1P"):lineup[id].name;}
    float resultTime=0,startPress=-4,sectorTime=0,prevGas=0;
    double elapsed=0;
    int runTicks=0,lapFrameTick=0,ringIndex=0,collected=0,combo=0,highCombo=0;
    int score=0,lastScore=0,bonus=0,firstStart=0,perfectLaunch=0;
    int bestChanged=0,oldPosition=0,sector=0,retired=0;
    bool resultSet=false,recordReady=false;
    std::string callout,callSub;
    float callAge=0,callDuration=0;
    uint32_t callColor=0x66fff3;
    const Track& track;
    explicit Race(const Track& t,RaceChoice race,const LapRecord *pb=nullptr);
    void skipIntro();
    void step(Input input,const Settings& settings,Input guest={});
    void endCoast(){if(phase==Phase::Coast)phase=Phase::Done;}
    Input autopilot(int id,const Settings& settings,float skill=1.f);
    int count()const{return config.participants();}
    int lap()const{return clamp(cars[0].completed+1,1,config.laps);}
    int resultRank()const{return cars[0].position;}
    int medal()const;
    float clock()const{return config.duel()?(resultSet?resultTime:float(elapsed)):cars[0].finish>0?cars[0].finish:float(elapsed);}
    float lapClock()const{return std::max(0.f,clock()-cars[0].lapStart);}
    static constexpr float graceTime=17.f,cutInterval=12.f;
    int activeCount()const{return count()-retired;}
    float nextCut()const{return graceTime+cutInterval*retired;}
    float timeLeft()const{return std::max(0.f,nextCut()-clock());}
    static constexpr float survivalTime=graceTime+cutInterval*(grid-2);
    float progress()const{return config.knockout()?sat(clock()/survivalTime):sat(cars[0].s/(track.length*config.laps));}
    ReplayFrame sample(float seconds)const;
    Pose ghostPose()const;
    const LapRecord& targetGhost()const{return newRecord.valid()?newRecord:ghost;}
private:
    int source=-1;
    void emit(Event what,float amount=1){events.push_back({what,amount,source});}
    void show(const char *label,std::string detail="",float seconds=1.15f,uint32_t tint=0x66fff3);
    void simulate(int id,Input control,const Settings &settings);
    void rank(bool official=false);
    void collide();
    void applyCut();
    void finish();
    void recordFrame();
    void startLapRecord();
    void lapLine(int id,float time);
    void gates(float prev);
};
} // namespace tide
