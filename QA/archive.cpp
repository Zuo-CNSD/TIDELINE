#include "Controls.hpp"
#include <cassert>
#include <fstream>
#include <unistd.h>
using namespace tide;

int main(){
    auto root=std::filesystem::path("Build")/fmt("replay-spec-%d",getpid());
    Game g(root);
    g.navigate(Key::Archive);assert(g.page==Page::Archive&&g.menu().size()==1);g.back();
    for(int i=0;i<10;i++){
        int id=(i+1)%circuits;
        Mode mode=std::array<Mode,5>{Mode::Duel,Mode::Trial,Mode::Elimination,Mode::Race,Mode::Rush}[i%5];
        g.newEvent(mode);g.choice.course=id;g.choice.laps=i==8?5:1;
        g.launch();g.navigate(Key::Confirm);
        while(g.running()){
            auto& r=*g.race;
            ControlState state;
            if(r.phase==Phase::Count)state.wheel.gas=r.stage>2.45f;
            else if(r.phase==Phase::Run)state.wheel=r.autopilot(0,g.settings());
            g.timeStep(tick,state);g.sounds.clear();g.tones.clear();
            assert(r.elapsed<630);
        }
        auto list=g.save.library();assert(int(list.size())==std::min(i+1,replaySlots));
        auto& src=*g.race;
        auto& f=list.front();
        assert(f.setup.mode==mode&&f.setup.course==id&&f.to==src.replay.back().time&&f.from==src.replay.front().time);
        auto copy=g.save.restore(f,g.tracks[id]);
        assert(copy&&copy->replay.size()==src.replay.size());
        assert(!g.save.restore(f,g.tracks[(id+1)%circuits]));
        if(i==8)assert(f.from>0&&copy->replay.size()==180*samplesPerSec+1);
        for(int seat=0;seat<src.count();seat++){
            assert(src.cars[seat].cutAt==copy->cars[seat].cutAt&&src.cars[seat].hull==copy->cars[seat].hull);
            for(float t=f.from;t<=f.to;t+=.173f){
                auto a=src.sample(t).poses[seat],b=copy->sample(t).poses[seat];
                assert(!std::memcmp(&a,&b,sizeof(Pose)));
            }
        }
        printf("Slot %d   %s   %s   %s   %.2f - %.2f\n",f.slot+1,f.date().c_str(),courses[id].title,modeName[int(mode)],f.from,f.to);
        g.home();
    }
    Game again(root);
    again.navigate(Key::Archive);assert(again.films.size()==replaySlots);
    auto before=again.profile.starts;
    for(int i=0;i<replaySlots;i++){
        if(i)assert(again.films[i].saved<again.films[i-1].saved);
        again.select(i);again.navigate(Key::Confirm);
        assert(again.page==Page::Replay&&again.fromLibrary&&again.replayTime==again.films[i].from);
        again.navigate(Key::Right);again.navigate(Key::Next);
        float prev=again.replayTime;
        again.navigate(Key::Tour);
        assert(again.page==Page::Export&&again.clipFrames()>0&&!again.replayRunning);
        int frames=again.clipFrames();
        again.action(Act::ClipRate);assert(std::abs(again.clipFrames()-(again.clip.fast?2*frames:frames/2))<=1);
        again.action(Act::ClipTime,-1);again.navigate(Key::Confirm);
        assert(again.clip.rendering);again.navigate(Key::Photo);assert(again.page==Page::Export);
        again.navigate(Key::Cancel);assert(!again.clip.rendering);again.navigate(Key::Cancel);
        assert(again.page==Page::Replay&&std::abs(prev-again.replayTime)<.001);
        again.navigate(Key::Photo);
        assert(again.page==Page::Photo);again.back();again.back();
        assert(again.page==Page::Archive&&again.selected==i&&again.profile.starts==before&&!again.race);
    }
    auto f=again.films[1];
    std::ofstream(root/"Replays"/fmt("race-%02d.tlr",f.slot+1))<<"broken file";
    again.select(1);again.navigate(Key::Confirm);
    assert(again.page==Page::Archive&&!again.race&&again.films.size()==replaySlots-1);
    again.back();assert(again.page==Page::Home);again.action(Act::Records);
    again.select(1);again.navigate(Key::Confirm);again.back();assert(again.page==Page::Records&&again.selected==1);
    assert(again.save.read(again.profile)&&again.profile.starts==8);
    std::filesystem::remove_all(root);
    puts("OK: recent six, three-minute rollover, subframe comparisons, isolated corruption, hotkey and back paths");
}
