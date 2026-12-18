#include "Game.hpp"
#include <cassert>
#include <iostream>
#include <unistd.h>
using namespace tide;
int main(){
    auto folder=std::filesystem::path("Build")/fmt("knockout-%d",getpid());
    int count=0,gold=0,others=0;std::array<int,8> pos{};
    for(int id=0;id<circuits;id++)for(int level=0;level<3;level++)for(int k=0;k<4;k++){
        Game g(folder);
        g.action(Act::Elimination);g.choice.course=id;g.choice.level=level;g.choice.hull=(id+level)%4;
        int laps=g.profile.laps;
        g.launch();g.navigate(Key::Confirm);
        Race& r=*g.race;assert(r.config.knockout());
        float lastTime=0;int retired=0;
        while(g.running()){
            ControlState ctrl;
            if(r.phase==Phase::Count)ctrl.wheel.gas=r.stage>2.5f&&k>0;
            if(r.phase==Phase::Run){
                if(k==1)ctrl.wheel.gas=1;
                if(k==2||(k==3&&r.elapsed<47))ctrl.wheel=r.autopilot(0,g.settings());
            }
            g.timeStep(tick,ctrl);g.sounds.clear();g.tones.clear();
            assert(r.elapsed<94);
            if(r.retired!=retired){
                assert(r.retired==retired+1);
                int drop=r.order[grid-1-retired];
                float cutoff=r.cars[drop].cutAt;
                assert(cutoff==Race::graceTime+Race::cutInterval*retired);
                assert(cutoff>lastTime&&r.cars[drop].position==grid-retired);
                assert(r.activeCount()==grid-1-retired);
                lastTime=cutoff;retired=r.retired;
            }
            for(int i=0;i<r.count();i++){
                assert(r.cars[r.order[i]].position==i+1);
                for(int j=0;j<i;j++)assert(r.order[i]!=r.order[j]);
            }
        }
        assert(g.page==Page::Results&&g.profile.laps==laps&&r.clock()==lastTime);
        auto& p=r.cars[0];pos[p.position-1]++;++count;
        if(!k)assert(p.position==8&&r.clock()==17.f);
        if(p.position==1){++gold;assert(!p.cutAt&&r.clock()==Race::survivalTime&&r.retired==7);}
        else{if(p.position<8)++others;assert(p.cutAt>0&&r.clock()==p.cutAt);}
        g.replay();assert(g.page==Page::Replay&&g.replayTime<=r.replay.back().time);
        g.action(Act::ReplayPilot);g.photo();g.back();g.back();g.action(Act::PlayAgain);
        assert(g.race->activeCount()==grid&&g.race->retired==0);
        assert(g.profile.starts==count);
    }
    std::filesystem::remove_all(folder);
    printf("Elimination  %d finishes, %d gold, %d mid-field\n",count,gold,others);
    for(int i=0;i<grid;i++)printf("P%d=%d  ",i+1,pos[i]);
    puts("");assert(gold>0&&others>0);
}
