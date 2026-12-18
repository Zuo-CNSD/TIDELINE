#include "Interface.hpp"
#include <stdexcept>
namespace tide {
namespace {
// Shot openings are distances along each track. Race::sample supplies the
// exact poses of a separate exhibition race, including the other pilots.
constexpr float openings[][5]={
    {.028f,.057f,.396f,.722f,.816f},
    {.091f,.128f,.481f,.723f,.888f},
    {.017f,.062f,.135f,.577f,.898f},
    {.061f,.274f,.481f,.598f,.807f}
};
constexpr int highlights[]={4,1,2,1,3};
constexpr int models[]={0,2,3,1};
constexpr float clips[]={0.f,3.5f,7.5f,11.f,15.f};
}
void Game::tour(int id,bool automatic){
    bool clean=hideUI&&page==Page::Tour;
    if(!automatic){replayCamera=0;tone(Blip::Click);}
    int h=models[id];
    RaceChoice display={Mode::Race,id,h,hulls[h].paint,1,1};
    const Track& route=tracks[id];
    race=std::make_unique<Race>(route,display);
    Race& r=*race;
    r.skipIntro();
    int n=0;
    Settings neutral=settings();neutral.sensitivity=100;neutral.assist=1;neutral.autoThrottle=false;
    for(int step=0;step<120*170&&r.phase!=Phase::Done;step++){
        Input control;
        if(r.phase==Phase::Count)control.gas=r.stage>2.54f;
        else if(r.phase==Phase::Run)control=r.autopilot(0,neutral);
        r.step(control,neutral);r.events.clear();
        if(n<5&&r.cars[0].s>=route.length*openings[id][n])tourStarts[n++]=r.clock();
    }
    if(n!=5||r.replay.empty())throw std::runtime_error("Exhibition replay incomplete");
    transition(Page::Tour);hideUI=clean;
    follow=0;playRate=2;replayRunning=true;showFinish=false;
    tourSeek(0);
}
void Game::tourSeek(float seconds){
    tourTimer=clamp(seconds,0.f,tourDuration);
    int n=4;while(n>0&&tourTimer<clips[n])--n;
    tourCamera=replayCamera?replayCamera:highlights[n];
    float speed=n==2?.67f:n==4?.77f:1.f;
    replayTime=tourStarts[n]+(tourTimer-clips[n])*speed;
}
void Game::driveTour(){
    if(page!=Page::Tour||!race)return;
    int id=race->track.id;
    race.reset();newEvent(Mode::Race);choice.course=id;launch();
}
void Interface::tour(){
    using namespace palette;
    auto& g=*game;
    auto& t=g.race->track;
    const auto& info=t.info();
    float clock=g.tourTimer;
    float alpha=smooth(.01f,.79f,clock)*smooth(Game::tourDuration,Game::tourDuration-.52f,clock);
    if(!g.hideUI){
        const auto& craft=hulls[g.race->cars[0].hull];
        auto p=g.race->sample(g.replayTime).poses[0];
        float x=gutter;
        c.vertical(0,0,w,157,ink.alpha(.85f),none);
        c.vertical(0,h-350,w,350,none,ink.alpha(.96f));
        c.emblem(x,45,41,milk,hot);
        c.text("TIDELINE",x+60,60,28,Racer,milk,Left,-.92f);
        c.text("赛道巡览",x+232,61,17,CN,sea,Left,2.f);
        c.text(fmt("%02d   /   %02d",t.id+1,circuits),w-x,61,23,Mono,milk,Right);
        c.text(info.english,x+4,h-296,17,Bold,Color(info.color),Left,3);
        c.text(info.title,x,h-225,75,CN,milk,Left,3,.116f);
        c.text(fmt("%.2f KM   /   %s   /   %s",t.length*.001f,info.weather,craft.english),x+5,h-158,20,CN,milk,Left,1);
        c.text(g.speedText(p.speed),w-x-87,h-189,73,Narrow,milk,Right,-1.45f);
        c.text(g.settings().unitsMPH?"MPH":"KM/H",w-x,h-177,18,Bold,sea,Right,1);
        float available=w-2*x;
        for(int i=0;i<circuits;++i){
            float a=x+available*i/circuits,b=available/circuits-6;
            c.box(a,h-107,b,3.5f,ghost);
            if(i<t.id)c.box(a,h-107,b,3.5f,milk);
            if(i==t.id)c.box(a,h-107,b*clock/Game::tourDuration,4.5f,sea);
        }
        bool pad=g.controllerMode;
        float y=h-53;
        auto key=[&](const char* k,const char* name,Act action,int dir=1,Color tint=milk){
            float b=keycap(x,y,k,name,tint);add({x-3,y-21,b-11,43},action,dir);x+=b;
        };
        key(pad?"A":"ENTER","开始比赛",Act::DriveTour,0,sea);
        key(pad?"LB":"Q","上一站",Act::TourCourse,-1);
        key(pad?"RB":"E","下一站",Act::TourCourse);
        key(pad?"X":"SPACE",g.replayRunning?"暂停":"继续",Act::ReplayToggle);
        key(pad?"Y":"C","镜头",Act::ReplayCamera);
        key(pad?"VIEW":"P","拍照",Act::Photo);
        x=w-gutter-112;
        key(pad?"B":"ESC","返回",Act::Back);
    }
    c.box(0,0,w,h,ink.alpha((1-alpha)*.97f));
}
} // namespace tide
