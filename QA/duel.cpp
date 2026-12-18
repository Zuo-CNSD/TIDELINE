#include "Controls.hpp"
#include <cassert>
#include <unistd.h>
#include <iostream>
using namespace tide;
namespace {
void padChecks(Game& g){
    using namespace hardware;
    Controls keys;PadInput first,second;
    double t=0;
    auto poll=[&](){return keys.poll(g,first,t+=1./60.,second);};
    auto press=[&](auto key){assert(keys.key(g,key,true));keys.key(g,key,false);};
    for(int i=0;i<6;i++)press(Down);
    press(Enter);assert(g.page==Page::Versus);
    press(Down);press(Right);assert(g.choice.course==1);
    press(Down);press(Right);assert(g.choice.hull==1&&g.choice.guestHull==1&&g.choice.paint!=g.choice.guestPaint);
    press(Down);press(Right);assert(g.choice.guestHull==2);
    press(Space);assert(g.running());press(Enter);assert(g.splitScreen());
    keys.key(g,W,true);keys.key(g,Down,true);keys.key(g,D,true);keys.key(g,Left,true);
    keys.key(g,J,true);keys.key(g,Q,true);keys.shift=true;
    auto a=poll();
    assert(a.wheel.gas==1&&!a.wheel.brake&&a.wheel.turn==1&&!a.wheel.drift&&a.wheel.boost&&a.reverse);
    assert(!a.guest.gas&&a.guest.brake==1&&a.guest.turn==-1&&a.guest.drift&&!a.guest.boost&&!a.guestReverse);
    keys.clear();poll();first.rt=.69f;first.x=-.66f;first.a=true;
    g.hasController=true;
    a=poll();assert(a.wheel.gas==0&&!a.wheel.boost&&a.guest.gas==.69f&&a.guest.turn<-.2f&&a.guest.boost);
    first.yButton=true;poll();assert(g.match.guestCamera==1&&g.settings().camera==0);
    first.yButton=false;poll();
    g.secondController=true;second.x=.73f;second.rt=.31f;second.l=true;second.xButton=true;
    a=poll();
    assert(a.wheel.gas==.69f&&a.wheel.boost&&!a.reverse&&a.wheel.turn<-.2f);
    assert(a.guest.gas==.31f&&a.guest.drift&&a.guestReverse&&a.guest.turn>.3f);
    first.yButton=true;poll();assert(g.settings().camera==1&&g.match.guestCamera==1);
    second.yButton=true;poll();assert(g.settings().camera==1&&g.match.guestCamera==2);
    second.menu=true;poll();assert(g.page==Page::Paused&&!g.splitScreen());
    second.menu=false;poll();second.menu=true;poll();assert(g.running());
    second.menu=false;poll();first.menu=true;poll();assert(g.page==Page::Paused);
    first.menu=false;poll();first.menu=true;poll();assert(g.running());
    press(L);assert(g.match.guestCamera==3);press(C);assert(g.settings().camera==2);
    g.pause();g.action(Act::Home);g.action(Act::Confirm);
    assert(g.page==Page::Versus&&!g.race);press(Escape);assert(g.page==Page::Home);
}
int run(Game& g,int idle=-1){
    assert(g.running());Race& r=*g.race;
    assert(r.cars[0].s==r.cars[1].s&&r.cars[0].x==-r.cars[1].x&&r.count()==2);
    std::array<int,2> wins=g.match.wins;
    g.navigate(Key::Confirm);
    for(int i=0;i<120*640&&g.running();++i){
        ControlState cs;
        for(int seat=0;seat<2;seat++)if(seat!=idle){
            Input& a=seat?cs.guest:cs.wheel;
            if(r.phase==Phase::Count)a.gas=r.stage>2.49f;
            else if(r.phase==Phase::Run)a=r.autopilot(seat,g.settings());
        }
        g.timeStep(tick,cs);g.tones.clear();g.sounds.clear();
        if(i==720){
            g.navigate(Key::Photo);assert(!g.splitScreen());g.navigate(Key::Next);
            assert(g.follow==1&&g.direction(1.5f).follow==1);g.back();assert(g.splitScreen());
            g.focusLost();assert(g.page==Page::Paused);g.back();
        }
    }
    assert(g.page==Page::Results&&r.resultSet&&!g.splitScreen()&&g.profile.starts==0);
    assert(r.perfectLaunch==(idle!=0)&&r.guestLaunch==(idle!=1));
    int w=r.winner();
    if(idle>=0){
        assert(w==1-idle&&r.cars[idle].finish==0&&r.cars[w].finish>0);
        assert(r.elapsed>=r.finishLimit&&r.elapsed-r.finishLimit<3.2);
    }
    if(w>=0)wins[w]++;
    g.results();assert(wins==g.match.wins);
    g.action(Act::Replay);g.navigate(Key::Next);
    assert(g.follow==1&&g.page==Page::Replay);
    g.navigate(Key::Photo);assert(g.follow==1&&g.photoFromReplay);
    g.back();g.back();assert(g.page==Page::Results&&wins==g.match.wins);
    return w;
}
}
int main(){
    auto root=std::filesystem::path("Build")/fmt("local-%d",getpid());
    Game g(root);
    padChecks(g);
    int races=0;
    for(int t=0;t<4;t++){
        g.action(Act::Duel);g.choice.course=t;
        g.action(Act::Series);assert(g.match.required==2);
        g.action(Act::SplitLayout);
        g.launch();
        for(int k=0;k<3;k++){
            assert(g.match.round==k+1&&g.choice.course==(t+k)%circuits);
            if(k==1){g.navigate(Key::Restart);g.action(Act::Confirm);assert(g.match.wins[0]==1);}
            int w=run(g,k?0:1);assert(w==(k?1:0));races++;
            assert(g.match.complete()==(k==2));g.action(Act::NewRound);
        }
        assert(!g.match.complete()&&g.match.round==1&&g.running());g.home();
        g.action(Act::Duel);g.action(Act::Series);g.choice.course=t;
        for(int i=0;i<4;i++){
            g.choice.hull=i;g.choice.guestHull=(i+2)%4;g.selectDuelPaint();
            g.choice.laps=i==3?2:1;g.launch();int w=run(g);
            std::cout<<"Course "<<t<<" / hull "<<i<<" winner "<<w+1<<" times "<<g.race->cars[0].finish<<" "<<g.race->cars[1].finish<<"\n";
            races++;g.back();assert(g.page==Page::Versus);
        }
        g.home();
    }
    g.action(Act::Duel);g.launch();
    auto& r=*g.race;r.phase=Phase::Run;r.runTicks=6800;
    for(int i=0;i<2;i++){r.cars[i].s=r.track.length-.1f;r.cars[i].speed=100;r.cars[i].x=i?4:-4;}
    g.timeStep(tick,{});assert(r.resultSet&&r.winner()==-1);g.results();
    int route=g.choice.course;g.navigate(Key::Confirm);
    assert(g.choice.course==route&&g.match.round==1&&g.running());
    assert(!g.profile.starts&&!g.profile.victories&&g.profile.course==0&&g.profile.laps==2);
    std::filesystem::remove_all(root);
    printf("OK: %d duels plus tie, best of three, both timeout directions, controls, camera, pause, photo, replay, isolated profile.\n",races);
}
