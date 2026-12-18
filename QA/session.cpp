#include "Game.hpp"
#include <cassert>
#include <iostream>
#include <fstream>
#include <unistd.h>
using namespace tide;

namespace {
void clear(Game& g){g.tones.clear();g.sounds.clear();}
void drive(Game& g,bool restart=false,int driver=0){
    assert(g.page==Page::Run&&g.race);
    if(restart){
        g.navigate(Key::Restart);assert(g.page==Page::Confirm);
        g.navigate(Key::Right);g.navigate(Key::Confirm);assert(g.race->phase==Phase::Intro);
    }
    g.navigate(Key::Confirm);
    assert(g.race->phase==Phase::Count);
    bool tested=false;
    int steps=0;
    while(g.page==Page::Run&&steps++<120*1200){
        auto& r=*g.race;
        ControlState input;
        if(r.phase==Phase::Count)input.wheel.gas=r.stage>2.41f;
        else if(r.phase==Phase::Run)input.wheel=r.autopilot(0,g.settings());
        g.timeStep(tick,input);
        if(!tested&&r.elapsed>4.5f){
            float p=r.cars[0].s;
            g.focusLost();assert(g.page==Page::Paused);g.timeStep(.1,input);assert(r.cars[0].s==p);
            g.navigate(Key::Photo);assert(g.page==Page::Photo);g.pointerDrag(32,49);
            g.navigate(Key::Perspective);assert(g.filter==1);
            g.navigate(Key::Cancel);assert(g.page==Page::Paused);
            g.action(Act::Options);g.navigate(Key::Next);g.navigate(Key::Cancel);
            g.navigate(Key::Cancel);assert(g.page==Page::Run);
            tested=true;
        }
        clear(g);
    }
    assert(g.page==Page::Results&&g.showFinish&&g.race->cars[0].finish>0);
    auto& r=*g.race;
    assert(r.cars[0].completed==r.config.laps);
    int starts=g.profile.starts;
    g.action(Act::Replay);assert(g.page==Page::Replay&&g.replayRunning);
    g.navigate(Key::Restart);g.timeStep(.1,{});assert(g.replayTime>0);
    g.navigate(Key::Photo);assert(g.photoFromReplay);g.navigate(Key::Cancel);assert(g.page==Page::Replay);
    g.navigate(Key::Cancel);assert(g.page==Page::Results);assert(g.profile.starts==starts);
    printf("Course %d (%d laps) %s, P%d, peak %.0f, contacts %d, best lap %s, replay %.1fs, %d/%zu gates\n",r.track.id,r.config.laps,modeName[int(r.config.mode)],r.resultRank(),r.cars[0].peak*3.6,r.cars[0].hits,timerText(r.cars[0].best).c_str(),r.replay.back().time-r.replay.front().time,r.collected,r.track.rings.size());
    (void)driver;
}
void championship(const std::filesystem::path& root){
    for(int stage=0;stage<circuits;stage++){
        Game g(root);
        g.navigate(Key::Down);g.navigate(Key::Confirm);assert(g.page==Page::Event);
        assert(g.choice.mode==Mode::Cup&&g.choice.course==stage);
        g.navigate(Key::Confirm);assert(g.page==Page::Run&&g.race->track.id==stage);
        drive(g,stage==0);
        assert(g.profile.cup.stage==stage+1);
        assert(g.profile.cup.active==(stage<3));
        g.action(Act::Advance);assert(g.page==Page::Standings);
        int sum=0;for(int score:g.profile.cup.points)sum+=score;
        assert(sum==58*(stage+1));
        g.action(Act::Home);assert(g.page==Page::Home);
    }
    Game g(root);assert(g.profile.starts==4);assert(!g.profile.cup.active);
    printf("Championship final place %d; gold paint %d, wins %d\n",g.profile.cup.rank(),g.profile.goldPaint(),g.profile.victories);
}
void allModes(const std::filesystem::path& root){
    for(int i=0;i<4;i++){
        Game g(root);
        g.newEvent(Mode::Trial);g.choice.course=i;g.choice.laps=2;
        g.action(Act::Hangar);g.hangarHull=i;g.hangarPaint=hulls[i].paint;g.action(Act::Equip);
        g.launch();drive(g);
        auto record=g.save.loadGhost(i,g.tracks[i].length);assert(record.valid());
        assert(std::abs(g.profile.records[i].fastestLap-record.seconds)<.0002f);
        assert(record.hull==i&&record.paint==g.profile.paint);
        assert(std::abs(record.delta(record.at(32).s,32))<.05f);
        g.action(Act::PlayAgain);assert(g.race->ghost.valid());g.pause();g.action(Act::Home);g.action(Act::Confirm);
        g.newEvent(Mode::Rush);g.choice.course=i;g.launch();drive(g);
        assert(g.race->collected>int(g.tracks[i].rings.size()*.8f));
        g.home();g.newEvent(Mode::Race);g.choice.laps=1;g.launch();drive(g);
        g.home();
    }
}
}
int main(){
    auto root=std::filesystem::path("Build")/fmt("spec-%d",getpid());
    championship(root);allModes(root);
    {
        Game test(root);assert(test.profile.starts==16);test.action(Act::Options);
        test.action(Act::Master,-1);test.action(Act::Music,-1);test.action(Act::Sensitivity,1);test.back();
        Game check(root);assert(check.profile.settings.master==73);
        assert(check.profile.settings.sensitivity==105&&check.profile.settings.music==49);
        test.navigate(Key::Cancel);assert(test.page==Page::Confirm);test.navigate(Key::Cancel);assert(test.page==Page::Home);
        std::ofstream(root/"course_01.tlg")<<"bad";assert(!test.save.loadGhost(0,test.tracks[0].length).valid());
        std::ofstream(root/"profile.dat")<<"bad";assert(!test.save.read(test.profile));
    }
    std::filesystem::remove_all(root);
    puts("OK: local progress, profiles, valid and corrupt ghosts, restart, camera, replay, pause and finish");
}
