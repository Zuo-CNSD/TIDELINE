#include "Controls.hpp"
#include <unistd.h>
#include <cassert>
#include <iostream>
#include <fstream>
using namespace tide;
namespace fs=std::filesystem;
std::string bytes(fs::path p){std::ifstream stream(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(stream),{});}
int main(){
    using namespace hardware;
    auto path=fs::path("Build")/fmt("input-%d",getpid());
    Game g(path);Controls c;PadInput p;
    float t=0;auto poll=[&](float step=1.f/60.f){t+=step;return c.poll(g,p,t);};
    auto press=[&](unsigned code){assert(c.key(g,code,true));c.key(g,code,false);};
    g.newEvent(Mode::Cup);g.launch();g.pause();g.action(Act::Home);g.action(Act::Confirm);
    assert(g.profile.cup.active&&g.page==Page::Home);
    auto orig=bytes(path/"profile.dat");assert(orig.size()>50);
    press(V);assert(g.page==Page::Tour&&g.race);
    for(int i=0;i<4;i++){
        assert(g.race->track.id==i);
        for(float s=.2f;s<Game::tourDuration;s+=.213f){
            g.tourSeek(s);
            assert(g.replayTime>0&&g.replayTime<g.race->replay.back().time);
            assert(g.direction(16.f/9).camera>=1&&g.direction(16.f/9).camera<=4);
        }
        press(Space);assert(!g.replayRunning);
        float frozen=g.replayTime;g.timeStep(.1f,poll());assert(g.replayTime==frozen);
        press(C);press(P);assert(g.page==Page::Photo&&g.photoFromReplay);
        press(BracketR);assert(g.photoFov==39);
        press(E);assert(g.follow==1);press(P);assert(g.page==Page::Tour);
        press(Space);g.tourSeek(Game::tourDuration-.01f);g.timeStep(.08,poll());
        assert(g.race->track.id==(i+1)%4);
    }
    press(Q);assert(g.race->track.id==3);press(E);press(E);assert(g.race->track.id==1);
    press(Escape);assert(g.page==Page::Home&&!g.race);
    g.flushProfile();assert(bytes(path/"profile.dat")==orig&&g.profile.starts==0);
    press(V);press(E);press(Enter);assert(g.page==Page::Run&&g.race->track.id==1&&g.race->phase==Phase::Intro);
    press(Enter);assert(g.race->phase==Phase::Count);
    for(int k=0;k<300;k++)g.timeStep(tick,poll(tick));
    c.key(g,W,true);
    for(int k=0;k<207;k++)g.timeStep(tick,poll(tick));
    assert(g.race->perfectLaunch&&g.race->cars[0].speed>35);
    c.key(g,D,true);c.key(g,Space,true);c.shift=true;
    for(int k=0;k<50;k++)g.timeStep(tick,poll(tick));
    assert(g.race->cars[0].x>4&&g.race->cars[0].drifting&&g.race->cars[0].pushing);
    c.clear();assert(poll().wheel.turn==0&&!poll().wheel.boost&&!poll().wheel.drift);
    press(Tab);assert(g.hideUI);press(C);assert(g.settings().camera==1);
    c.key(g,Q,true);assert(poll().reverse);c.key(g,Q,false);
    p.menu=true;poll();assert(g.page==Page::Paused);p.menu=false;poll();
    p.menu=true;poll();assert(g.page==Page::Run);p.menu=false;poll();
    p.rt=.72f;p.x=.53f;p.a=true;p.xButton=true;p.yButton=true;
    auto wheel=poll().wheel;assert(g.controllerMode&&wheel.gas==.72f&&wheel.turn>.2f&&wheel.boost&&wheel.drift);
    assert(g.settings().camera==2);poll();assert(g.settings().camera==2);
    p={};poll();p.view=true;poll();assert(g.page==Page::Photo);
    p={};p.a=true;poll();assert(g.takePhoto);g.takePhoto=false;
    p={};p.b=true;poll();assert(g.page==Page::Run);p={};poll();
    p.b=true;poll();assert(g.page==Page::Confirm);press(Escape);assert(g.page==Page::Paused);
    press(Escape);g.focusLost();assert(g.page==Page::Paused);
    g.action(Act::Home);g.action(Act::Confirm);assert(g.page==Page::Home);
    assert(g.profile.cup.active&&g.profile.cup.stage==0);
    fs::remove_all(path);puts("OK: 4 tours, no record changes, rollover, photo, direct start, keyboard and pad mapping");
}
