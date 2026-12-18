#include "Missions.hpp"
#include "Game.hpp"
#include <cassert>
#include <bit>
#include <fstream>
#include <unistd.h>
using namespace tide;
namespace {
void legacy(const std::filesystem::path& root){
    Profile seed;seed.select(2,4);seed.trophies=1;seed.course=2;seed.laps=4;seed.settings.difficulty=2;
    seed.records[0].fastestLap=51.3f;seed.cup.active=true;seed.cup.stage=2;seed.cup.points[0]=20;
    SaveData save(root);assert(save.write(seed));
    std::ifstream file(root/"profile.dat");std::string word;
    file>>word>>word;assert(word=="TIDELINE.2");
    std::vector<std::string> values;
    while(file>>word)values.push_back(word);
    file.close();assert(values.size()>episodes+circuits);
    values.resize(values.size()-episodes-circuits);
    std::string body="TIDELINE.1\n";for(const auto& token:values)body+=token+" ";
    uint32_t hash=2166136261u;for(unsigned char c:body)hash=(hash^c)*16777619u;
    std::ofstream(root/"profile.dat")<<hash<<'\n'<<body;
    Profile p;
    assert(save.read(p)&&p.hull==2&&p.paint==4&&p.goldPaint()&&p.laps==4);
    assert(!p.storyStars()&&!p.survivalBest[0]&&p.records[0].fastestLap==51.3f);
    assert(p.cup.active&&p.cup.stage==2&&p.cup.points[0]==20);
}
void play(Game& g,bool drive=true){
    g.navigate(Key::Confirm);assert(g.page==Page::Run&&g.choice.career());
    g.navigate(Key::Confirm);
    auto& r=*g.race;
    int atLine=-1;
    for(int n=0;g.running()&&n<260*120;n++){
        ControlState state;
        if(drive&&r.phase==Phase::Count)state.wheel.gas=r.stage>=2.56;
        if(drive&&r.phase==Phase::Run)state.wheel=r.autopilot(0,g.settings());
        g.timeStep(tick,state);g.sounds.clear();g.tones.clear();
        if(r.resultSet){
            int got=missions[r.config.episode].check(r);
            if(atLine<0)atLine=got;
            assert(got==atLine);
        }
    }
    assert(g.page==Page::Results&&g.earned==atLine);
    int total=g.profile.starts;g.results();assert(total==g.profile.starts);
    g.action(Act::Replay);assert(g.page==Page::Replay);
    g.back();assert(g.page==Page::Results&&g.selected==1);
    g.select(0);
}
}
int main(){
    auto root=std::filesystem::path("Build")/fmt("career-%d",getpid());
    legacy(root);
    {
        Game g(root);g.select(5);g.navigate(Key::Confirm);
        assert(g.page==Page::Career&&g.choice.episode==0);
        g.navigate(Key::Previous);assert(g.choice.episode==9);
        g.navigate(Key::Confirm);assert(!g.race&&g.noticeTime>0);
        g.navigate(Key::Next);assert(g.choice.episode==0);
        g.select(3);g.navigate(Key::Confirm);assert(g.page==Page::Hangar);
        g.hangarPaint=firstChapterPaint;g.action(Act::Equip);assert(g.page==Page::Hangar);
        g.hangarHull=0;g.hangarPaint=0;g.action(Act::Equip);assert(g.page==Page::Career&&g.selected==3);
        g.select(0);g.navigate(Key::Confirm);g.pause();g.action(Act::Home);g.action(Act::Confirm);
        assert(g.page==Page::Career&&g.profile.starts==0);
    }
    for(int id=0;id<episodes;id++){
        Game g(root);g.action(Act::Career);assert(g.choice.episode==id);
        if(id==4){
            play(g,false);assert(!g.earned&&!g.profile.open(5)&&g.profile.survivalBest[1]==8);
            assert(g.menu()[0].action==Act::PlayAgain);
            g.navigate(Key::Cancel);assert(g.page==Page::Career&&g.choice.episode==4);
        }
        play(g);
        const auto& r=*g.race;const auto& m=missions[id];
        printf("%02d  %-18s  %d/3  %s  %s  %s\n",id+1,m.name,std::popcount(unsigned(g.earned)),m.goal[0].result(r).c_str(),
            m.goal[1].result(r).c_str(),m.goal[2].result(r).c_str());
        assert(g.earned==7&&g.newStars==7&&g.profile.frontier()==id+1);
        assert(g.profile.storyStars()==3*(id+1));
        assert(g.profile.course==2&&g.profile.laps==4&&g.settings().difficulty==2);
        assert(g.profile.cup.active&&g.profile.cup.stage==2&&g.profile.cup.points[0]==20);
        assert(g.chapterUnlock==(id%3==2?firstChapterPaint+id/3:-1));
        for(int j=0;j<circuits;j++)assert(g.profile.unlocked(firstChapterPaint+j)==(3*j+2<=id));
        if(id<episodes-1){
            g.navigate(Key::Confirm);assert(g.page==Page::Career&&g.choice.episode==id+1);
        }else{g.navigate(Key::Cancel);assert(g.page==Page::Career&&g.choice.episode==11);}
    }
    {
        Game g(root);
        assert(g.profile.storyStars()==36&&g.profile.frontier()==episodes);
        assert(g.profile.starts==13&&g.profile.survivalBest[1]==1);
        for(int i=0;i<4;i++)assert(g.save.loadGhost(i,g.tracks[i].length).valid());
        g.profile.missions[0]=3;
        g.career(0);play(g);assert(g.newStars==4&&g.profile.storyStars()==36);
        g.career(0);play(g);assert(!g.newStars);
        g.action(Act::Map);g.action(Act::Hangar);g.hangarPaint=12;g.action(Act::Equip);g.back();
        Game check(root);assert(check.profile.paint==12&&check.profile.storyStars()==36);
        g.profile.missions[0]=0;
        assert(g.save.write(g.profile)&&!check.save.read(check.profile));
    }
    std::filesystem::remove_all(root);
    puts("OK: legacy profile, locked races, chapters, 36 targets, failed mission, retry, four paints and ghosts.");
}
