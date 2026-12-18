#include "Game.hpp"
#include "Missions.hpp"
#include <algorithm>
namespace tide {
namespace {
int cycle(int n,int delta,int total){return ((n+delta)%total+total)%total;}
const char* on(bool flag){return flag?"开":"关";}
const char* qualities[]={"流畅","均衡","精细"};
const char* filters[]={"原色","暖阳","银盐","冷调"};
}
Game::Game(const std::filesystem::path& folder):save(folder){
    if(save.exists()&&!save.read(profile))toast("存档无法读取，已使用默认设置",4);
    choice={Mode::Race,profile.course,profile.hull,profile.paint,profile.settings.difficulty,profile.laps};
    hangarHull=profile.hull;hangarPaint=profile.paint;
}
bool Game::fromRace()const{
    if(!race)return false;
    return page==Page::Run||page==Page::Paused||page==Page::Photo||page==Page::Replay||page==Page::Export||page==Page::Tour||
        page==Page::Results||page==Page::Standings||
        (page==Page::Confirm&&beforePrompt==Page::Paused)||
        (page==Page::Options&&returnOptions==Page::Paused)||(page==Page::Manual&&returnManual==Page::Paused);
}
int Game::visualCourse()const{
    if(fromRace())return race->track.id;
    if(page==Page::Event||page==Page::Hangar||page==Page::Records||page==Page::Career||page==Page::Versus||
       (page==Page::Confirm&&beforePrompt==Page::Event)||
       (page==Page::Manual&&(returnManual==Page::Event||returnManual==Page::Career||returnManual==Page::Versus)))return choice.course;
    return profile.course;
}
ViewSpec Game::direction(float aspect)const{
    ViewSpec spec;
    spec.aspect=aspect;spec.clock=clock;spec.camera=settings().camera;
    spec.hull=profile.hull;spec.paint=profile.paint;
    spec.reverse=reverse;spec.filter=0;
    if(fromRace()){
        spec.lens=Lens::Time;spec.hull=race->config.hull;spec.paint=race->config.paint;
        spec.clock=race->sceneTime;spec.freeze=page!=Page::Run;
        if(page==Page::Results||page==Page::Standings)spec.clock+=age*.29f;
        if(race->config.duel()&&race->resultSet&&race->winner()==1){
            spec.follow=1;spec.hull=choice.guestHull;spec.paint=choice.guestPaint;
        }
        if(page==Page::Tour){
            spec.lens=Lens::Replay;spec.replayTime=replayTime;spec.camera=tourCamera;spec.follow=0;
        }
        if(page==Page::Replay||page==Page::Export){spec.lens=Lens::Replay;spec.replayTime=replayTime;spec.camera=replayCamera;spec.follow=follow;}
        if(page==Page::Photo){
            spec.lens=Lens::Photo;spec.yaw=orbit;spec.pitch=tilt;spec.distance=zoom;spec.fov=photoFov;
            spec.filter=filter;spec.follow=follow;spec.replayTime=photoFromReplay?replayTime:-1;
            if(photoFromReplay)spec.clock=replayTime+7.6f;
        }
    }else if(page==Page::Hangar){
        spec.lens=Lens::Hangar;spec.yaw=orbit;spec.pitch=tilt;spec.distance=zoom;spec.fov=39;
        spec.hull=hangarHull;spec.paint=hangarPaint;
    }else if(page==Page::Event||page==Page::Career||page==Page::Versus){
        spec.lens=Lens::Grid;spec.hull=choice.hull;spec.paint=choice.paint;
    }
    return spec;
}
void Game::flushProfile(){
    if(changed){
        if(!save.write(profile))toast("无法写入本机存档",4);
        changed=false;dirtyAge=0;
    }
}
void Game::transition(Page target,int row){
    page=target;age=0;selected=row;lastShift=0;hideUI=false;reverse=false;match.guestReverse=false;
    messageTime=0;carry=0;hoverX=-10;hoverY=-10;
}
void Game::newEvent(Mode type){
    if(type==Mode::Duel){versus(true);return;}
    homeRow=int(type==Mode::Race?0:type==Mode::Cup?1:int(type));
    choice={type,profile.course,profile.hull,profile.paint,profile.settings.difficulty,profile.laps};
    if(type==Mode::Rush)choice.laps=1;
    if(type==Mode::Cup){
        auto& cup=profile.cup;
        choice.course=0;choice.laps=2;
        if(cup.active){choice.course=cup.stage;choice.level=cup.difficulty;choice.hull=cup.hull;choice.paint=cup.paint;}
    }
    transition(Page::Event);tone(Blip::Click);
}
void Game::visitMission(int id){
    if(id<0||id>=episodes)return;
    auto& m=missions[id];
    choice={m.mode,id/3,profile.hull,profile.paint,m.level,m.laps,id};
}
void Game::career(int id){
    homeRow=5;race.reset();showFinish=false;
    if(id<0||id>=episodes)id=std::min(episodes-1,profile.frontier());
    visitMission(id);
    transition(Page::Career,id%3);
    tone(Blip::Click);
}
void Game::chapter(int id){
    int first=3*cycle(id,0,circuits);
    int next=profile.frontier();
    int destination=next>=first&&next<first+3?next:first;
    visitMission(destination);selected=destination%3;lastShift=0;
    tone(Blip::Change);
}
void Game::home(){
    flushProfile();race.reset();showFinish=false;
    choice={Mode::Race,profile.course,profile.hull,profile.paint,settings().difficulty,profile.laps};
    transition(Page::Home,homeRow);tone(Blip::Return);
}
void Game::launch(){
    if(choice.career()){
        if(!profile.open(choice.episode)){
            toast(fmt("请先完成第 %02d 场  ·  %s",choice.episode,missions[choice.episode-1].name));
            tone(Blip::Error);return;
        }
        visitMission(choice.episode);
    }else if(choice.mode==Mode::Cup){
        auto& cup=profile.cup;
        if(!cup.active){
            cup={};cup.active=true;cup.difficulty=choice.level;cup.hull=choice.hull;cup.paint=choice.paint;
        }
        choice.course=cup.stage;choice.level=cup.difficulty;choice.hull=cup.hull;choice.paint=cup.paint;choice.laps=2;
    }else if(!choice.duel()){
        profile.course=choice.course;
        if(choice.mode!=Mode::Rush&&!choice.knockout())profile.laps=choice.laps;
    }
    if(!choice.rolling()&&!choice.career()&&!choice.duel())settings().difficulty=choice.level;
    if(!choice.duel())saveChanged();
    flushProfile();
    auto& route=tracks[choice.course];
    LapRecord ghost=choice.mode==Mode::Trial?save.loadGhost(choice.course,route.length):LapRecord{};
    race=std::make_unique<Race>(route,choice,&ghost);
    cupUnlock=false;showFinish=false;follow=0;noticeTime=0;
    earned=newStars=0;chapterUnlock=-1;
    transition(Page::Run);sounds.clear();tone(Blip::Click);
}
void Game::results(){
    if(!race||!race->resultSet||showFinish)return;
    if(!save.remember(*race))toast("本场录像未写入本机，可在结算页回看",4);
    if(choice.duel()){
        int winner=race->winner();if(winner>=0)++match.wins[winner];
        showFinish=true;transition(Page::Results);tone(match.complete()?Blip::Unlock:Blip::Click);return;
    }
    bool prior=profile.goldPaint();
    if(choice.career()){
        int id=choice.episode;
        earned=missions[id].check(*race);
        newStars=earned&~profile.missions[id];
        if((newStars&1)&&id%3==2)chapterUnlock=firstChapterPaint+id/3;
    }
    profile.trained=true;
    if(profile.finish(*race)){saveChanged();flushProfile();}
    cupUnlock=!prior&&profile.goldPaint();showFinish=true;
    if(cupUnlock||newStars)tone(Blip::Unlock);
    transition(Page::Results);
}
void Game::openPrompt(Prompt p){
    prompt=p;beforePrompt=page;modalReturnIndex=selected;transition(Page::Confirm,0);tone(Blip::Popup);
}
void Game::pause(){
    if(!race||page!=Page::Run)return;
    if(race->phase==Phase::Coast||race->phase==Phase::Done){results();return;}
    transition(Page::Paused);tone(Blip::Popup);
}
void Game::focusLost(){
    if(page==Page::Run)pause();
    if(page==Page::Replay)replayRunning=false;
    reverse=false;flushProfile();
}
void Game::photo(){
    if(!race||!(running()||page==Page::Paused||page==Page::Replay||page==Page::Tour))return;
    returnPhoto=page;photoFromReplay=page==Page::Replay||page==Page::Tour;
    orbit=2.59f;tilt=.242f;zoom=12.1f;photoFov=42;filter=0;
    if(!photoFromReplay)follow=0;
    transition(Page::Photo);tone(Blip::Camera);
}
void Game::replay(){
    if(!race||race->replay.size()<2){tone(Blip::Error);return;}
    fromLibrary=page==Page::Archive;
    replayTime=fromLibrary?race->replay.front().time:std::max(race->replay.front().time,race->resultTime-26.f);playRate=2;
    replayRunning=true;replayCamera=0;follow=0;transition(Page::Replay);tone(Blip::Click);
}
void Game::timeStep(double dt,const ControlState& ctrl){
    dt=std::clamp(dt,0.,.15);
    float t=float(dt);
    clock+=t;age+=t;lastShift+=t;
    noticeTime=std::max(0.f,noticeTime-t);messageTime=std::max(0.f,messageTime-t);
    if(changed&&(dirtyAge+=t)>1.25f)flushProfile();
    if(page==Page::Tour&&race){
        if(replayRunning){
            if(tourTimer+t>=tourDuration)tour((race->track.id+1)%circuits,true);
            else tourSeek(tourTimer+t);
        }
    }else if(page==Page::Run&&race){
        reverse=ctrl.reverse;match.guestReverse=ctrl.guestReverse;
        carry+=t;
        int loops=0;
        while(carry>=tick&&loops++<21&&page==Page::Run){
            carry-=tick;race->step(ctrl.wheel,settings(),ctrl.guest);
            if(race->recordReady){
                if(!save.record(race->newRecord))toast("本圈轨迹没有写入本机");
                race->recordReady=false;
            }
            sounds.insert(sounds.end(),race->events.begin(),race->events.end());race->events.clear();
            if(race->phase==Phase::Done)results();
        }
    }else if(page==Page::Photo||page==Page::Hangar){
        orbit+=ctrl.viewX*t*1.87f;tilt=clamp(tilt+ctrl.viewY*t,.021f,page==Page::Photo?1.45f:1.12f);
        zoom=clamp(zoom+ctrl.zoom*t*12.f,page==Page::Photo?5.2f:10.2f,page==Page::Photo?29.f:17.f);
    }else if(page==Page::Replay&&replayRunning&&race){
        replayTime+=t*rates[playRate];float last=race->replay.back().time;
        if(replayTime>=last){replayTime=last;replayRunning=false;}
    }
}
std::vector<Item> Game::menu()const{
    const auto& s=settings();
    const auto& cup=profile.cup;
    switch(page){
    case Page::Home:
        return {{Act::Race,"单站竞速"},{Act::Cup,cup.active?"继续锦标赛":"巡回锦标赛"},{Act::Trial,"计时挑战"},{Act::Rush,"逐光试炼"},
            {Act::Elimination,"末位淘汰"},{Act::Career,"生涯航线"},{Act::Duel,"双人对决"},{Act::Hangar,"竞速艇库"},{Act::Records,"车手档案"},{Act::Options,"系统设置"}};
    case Page::Versus:
        return {{Act::Start,"开始对决"},{Act::Course,"赛道",courses[choice.course].title,true},
            {Act::LocalHull,"1P 艇型",hulls[choice.hull].title,true},{Act::GuestHull,"2P 艇型",hulls[choice.guestHull].title,true},
            {Act::Laps,"每场圈数",fmt("%d 圈",choice.laps),true},
            {Act::Series,"赛制",match.required==1?"单场":"三局两胜",true},
            {Act::SplitLayout,"分屏方向",match.sideBySide?"左右":"上下",true},{Act::Back,"返回主菜单"}};
    case Page::Career:{
        int i=choice.course*3;
        return {{Act::Mission,missions[i].name},{Act::Mission,missions[i+1].name},{Act::Mission,missions[i+2].name},
            {Act::Hangar,"竞速艇",hulls[profile.hull].title},{Act::Back,"返回主菜单"}};
    }
    case Page::Event:{
        std::vector<Item> rows;
        rows.emplace_back(Act::Start,cupInProgress()?fmt("出发  ·  第 %d 站",cup.stage+1):"开始比赛");
        if(choice.mode!=Mode::Cup)rows.emplace_back(Act::Course,"赛道",courses[choice.course].title,true);
        if(!cupInProgress()){
            rows.emplace_back(Act::Hangar,"竞速艇",hulls[choice.hull].title);
            if(!choice.rolling())rows.emplace_back(Act::Level,"对手",difficultyName[choice.level],true);
            if(choice.mode==Mode::Race||choice.mode==Mode::Trial)rows.emplace_back(Act::Laps,"圈数",fmt("%d 圈",choice.laps),true);
        }else rows.emplace_back(Act::ResetCup,"重新开始锦标赛");
        rows.emplace_back(Act::Back,"返回主菜单");
        return rows;
    }
    case Page::Hangar:
        return {{Act::Hull,"艇型",hulls[hangarHull].title,true},{Act::Paint,"涂装",paints[hangarPaint].name,true},
                {Act::Equip,"确认使用"},{Act::Back,"取消"}};
    case Page::Options:
        if(optionPage==0)return {{Act::OptionTab,"分类","驾驶与操作",true},{Act::Assist,"转向辅助",assistName[s.assist],true},
            {Act::Sensitivity,"转向灵敏度",fmt("%d%%",s.sensitivity),true},{Act::AutoGas,"自动加速",on(s.autoThrottle),true},
            {Act::Camera,"驾驶视角",cameraName[s.camera],true},{Act::Guide,"弯道提示",on(s.guide),true},
            {Act::Names,"对手标记",on(s.showNames),true},{Act::Units,"速度单位",s.unitsMPH?"MPH":"KM/H",true},
            {Act::Rumble,"手柄震动",on(s.rumble),true},{Act::Back,"完成"}};
        return {{Act::OptionTab,"分类","画面与声音",true},{Act::Quality,"画质",qualities[s.quality],true},
            {Act::Screen,"全屏",on(s.fullscreen),true},{Act::Master,"总音量",fmt("%d%%",s.master),true},
            {Act::Music,"音乐",fmt("%d%%",s.music),true},{Act::Sfx,"音效",fmt("%d%%",s.sfx),true},
            {Act::Shake,"镜头震动",fmt("%d%%",s.shake),true},{Act::Flash,"闪光效果",on(s.flash),true},
            {Act::Fps,"显示帧率",on(s.showFPS),true},{Act::Back,"完成"}};
    case Page::Paused:
        return {{Act::Resume,"继续比赛"},{Act::Photo,"拍照模式"},{Act::Restart,"重新开始"},{Act::Manual,"驾驶指南"},{Act::Options,"系统设置"},{Act::Home,"结束本场"}};
    case Page::Results:
        if(choice.duel())return {{Act::NewRound,match.complete()?"再来一组":race->winner()<0?"平局重赛":"下一场"},
            {Act::Replay,"观看回放"},{Act::DuelMenu,"对决设置"},{Act::Home,"返回主菜单"}};
        if(choice.career()){
            Item primary=earned&&choice.episode<episodes-1?Item(Act::NextMission,"前往下一场"):Item(Act::PlayAgain,"再跑一次");
            return {primary,{Act::Replay,"观看回放"},{Act::Map,"返回生涯航线"}};
        }
        return {{choice.mode==Mode::Cup?Act::Advance:Act::PlayAgain,choice.mode==Mode::Cup?"查看总积分":"再跑一次"},
            {Act::Replay,"观看回放"},{Act::Home,"返回主菜单"}};
    case Page::Standings:
        if(cup.active)return {{Act::Continue,"前往下一站"},{Act::Home,"保存并返回"}};
        return {{Act::Home,"返回主菜单"}};
    case Page::Records:return {{Act::Course,"赛道",courses[choice.course].title,true},{Act::Archive,"比赛录像"},{Act::Back,"返回"}};
    case Page::Export:return clipMenu();
    case Page::Archive:{
        std::vector<Item> filmRows;
        for(const auto& f:films)filmRows.emplace_back(Act::Watch,courses[f.setup.course].title);
        filmRows.emplace_back(Act::Back,"返回");
        return filmRows;
    }
    case Page::Manual:return {{Act::Next,"切换页面","",true},{Act::Back,"返回"}};
    case Page::Confirm:return {{Act::Cancel,"取消"},{Act::Confirm,"确认"}};
    default:return {};
    }
}

void Game::select(int index,bool mouse){
    int count=int(menu().size());if(!count)return;
    int row=cycle(index,0,count);
    if(page==Page::Career&&row<3)visitMission(choice.course*3+row);
    if(row!=selected){selected=row;lastShift=0;if(!mouse||age>.15f)tone(Blip::Move);}
}
void Game::back(){
    switch(page){
    case Page::Home:openPrompt(Prompt::Exit);return;
    case Page::Hangar:transition(returnGarage,garageReturnIndex);break;
    case Page::Manual:transition(returnManual,helpReturnIndex);break;
    case Page::Options:flushProfile();transition(returnOptions,settingsReturnIndex);break;
    case Page::Run:pause();return;
    case Page::Paused:transition(Page::Run);break;
    case Page::Photo:transition(returnPhoto,returnPhoto==Page::Paused?1:0);if(returnPhoto!=Page::Replay)follow=0;break;
    case Page::Replay:
        follow=0;
        if(fromLibrary){archive(true);return;}
        transition(Page::Results,1);break;
    case Page::Export:
        if(clip.rendering){configureClip(Act::StopClip);return;}
        replayTime=clip.previousTime;replayRunning=false;transition(Page::Replay);break;
    case Page::Archive:films.clear();transition(archiveParent,libraryReturnIndex);break;
    case Page::Confirm:transition(beforePrompt,modalReturnIndex);break;
    case Page::Results:if(choice.career())career(choice.episode);else if(choice.duel())versus();else home();return;
    default:home();return;
    }
    tone(Blip::Return);
}
void Game::setOption(Act kind,int d){
    auto& s=settings();d=d?d:1;
    switch(kind){
    case Act::OptionTab:optionPage=1-optionPage;selected=0;break;
    case Act::Assist:s.assist=cycle(s.assist,d,3);break;
    case Act::Sensitivity:s.sensitivity=clamp(s.sensitivity+5*d,60,150);break;
    case Act::AutoGas:s.autoThrottle=!s.autoThrottle;break;
    case Act::Camera:s.camera=cycle(s.camera,d,4);break;
    case Act::Names:s.showNames=!s.showNames;break;
    case Act::Guide:s.guide=!s.guide;break;
    case Act::Rumble:s.rumble=!s.rumble;break;
    case Act::Units:s.unitsMPH=!s.unitsMPH;break;
    case Act::Quality:s.quality=cycle(s.quality,d,3);break;
    case Act::Screen:s.fullscreen=!s.fullscreen;needsFullscreen=true;break;
    case Act::Master:s.master=clamp(s.master+d*5,0,100);break;
    case Act::Music:s.music=clamp(s.music+d*5,0,100);break;
    case Act::Sfx:s.sfx=clamp(s.sfx+d*5,0,100);break;
    case Act::Shake:s.shake=clamp(s.shake+d*5,0,100);break;
    case Act::Flash:s.flash=!s.flash;break;
    case Act::Fps:s.showFPS=!s.showFPS;break;
    default:return;
    }
    saveChanged();tone(Blip::Change);lastShift=0;
}
void Game::action(Act code,int step){
    int d=step==0?1:step;
    switch(code){
    case Act::Tour:homeRow=selected;tour(profile.course);return;
    case Act::DriveTour:driveTour();return;
    case Act::TourCourse:if(page==Page::Tour&&race)tour(cycle(race->track.id,d,circuits));return;
    case Act::Race:newEvent(Mode::Race);return;
    case Act::Cup:newEvent(Mode::Cup);return;
    case Act::Trial:newEvent(Mode::Trial);return;
    case Act::Elimination:newEvent(Mode::Elimination);return;
    case Act::Rush:newEvent(Mode::Rush);return;
    case Act::Back:case Act::Cancel:back();return;
    case Act::Duel:versus(true);return;
    case Act::DuelMenu:versus();return;
    case Act::Series:match.required=3-match.required;tone(Blip::Change);return;
    case Act::LocalHull:choice.hull=cycle(choice.hull,d,chassis);selectDuelPaint();tone(Blip::Change);return;
    case Act::GuestHull:choice.guestHull=cycle(choice.guestHull,d,chassis);selectDuelPaint();tone(Blip::Change);return;
    case Act::SplitLayout:match.sideBySide=!match.sideBySide;tone(Blip::Change);return;
    case Act::NewRound:newRound();return;
    case Act::Career:career();return;
    case Act::Map:career(choice.episode);return;
    case Act::NextMission:career(choice.episode+1);return;
    case Act::Mission:if(page==Page::Career)launch();return;
    case Act::Chapter:chapter(choice.course+d);return;
    case Act::Export:case Act::ClipGo:case Act::ClipTime:case Act::ClipLength:case Act::ClipRate:
    case Act::ClipSize:case Act::ClipSound:case Act::StopClip:configureClip(code,d);return;
    case Act::Archive:archive();return;
    case Act::Watch:watch();return;
    case Act::Records:homeRow=8;transition(Page::Records);break;
    case Act::Options:
        if(page==Page::Home)homeRow=9;
        returnOptions=page;settingsReturnIndex=selected;optionPage=0;transition(Page::Options);break;
    case Act::Manual:
        returnManual=page;manualPage=0;helpReturnIndex=selected;transition(Page::Manual);break;
    case Act::Hangar:
        if(page==Page::Home)homeRow=7;
        returnGarage=page;garageReturnIndex=selected;
        hangarHull=profile.hull;hangarPaint=profile.paint;orbit=-.716f;tilt=.237f;zoom=13.71f;
        transition(Page::Hangar);break;
    case Act::Exit:openPrompt(Prompt::Exit);return;
    case Act::Start:case Act::PlayAgain:launch();return;
    case Act::Level:choice.level=cycle(choice.level,d,divisions);tone(Blip::Change);return;
    case Act::Course:choice.course=cycle(choice.course,d,circuits);tone(Blip::Change);return;
    case Act::Laps:choice.laps=1+cycle(choice.laps-1,d,5);tone(Blip::Change);return;
    case Act::ResetCup:openPrompt(Prompt::ResetCup);return;
    case Act::Hull:
        hangarHull=cycle(hangarHull,d,chassis);hangarPaint=hulls[hangarHull].paint;tone(Blip::Change);return;
    case Act::Paint:hangarPaint=cycle(hangarPaint,d,palettes);tone(Blip::Change);return;
    case Act::Equip:
        if(!profile.unlocked(hangarPaint)){
            toast(profile.condition(hangarPaint));tone(Blip::Error);return;
        }
        profile.select(hangarHull,hangarPaint);choice.hull=hangarHull;choice.paint=hangarPaint;saveChanged();flushProfile();
        transition(returnGarage,garageReturnIndex);toast(std::string("已装备  ")+hulls[profile.hull].title+"  /  "+paints[profile.paint].name);break;
    case Act::Resume:transition(Page::Run);break;
    case Act::Photo:photo();return;
    case Act::Restart:openPrompt(Prompt::Restart);return;
    case Act::Home:
        if(page==Page::Paused)openPrompt(Prompt::Abandon);
        else home();
        return;
    case Act::Replay:replay();return;
    case Act::Advance:transition(Page::Standings);break;
    case Act::Continue:race.reset();newEvent(Mode::Cup);return;
    case Act::Confirm:
        switch(prompt){
        case Prompt::Exit:flushProfile();quit=true;return;
        case Prompt::Restart:launch();return;
        case Prompt::Abandon:if(choice.career())career(choice.episode);else if(choice.duel())versus();else home();return;
        case Prompt::ResetCup:profile.cup={};saveChanged();flushProfile();newEvent(Mode::Cup);return;
        }
        return;
    case Act::Filter:filter=cycle(filter,d,4);toast(filters[filter],1.f);tone(Blip::Change);return;
    case Act::Capture:takePhoto=true;tone(Blip::Camera);return;
    case Act::ToggleUI:hideUI=!hideUI;return;
    case Act::Orbit:orbit+=.514f*d;return;
    case Act::ReplayToggle:
        if(!race||race->replay.empty())return;
        if(replayTime>=race->replay.back().time-.01f)replayTime=race->replay.front().time;
        replayRunning=!replayRunning;break;
    case Act::ReplaySpeed:playRate=cycle(playRate,d,4);break;
    case Act::ReplayCamera:replayCamera=cycle(replayCamera,d,5);if(page==Page::Tour)tourSeek(tourTimer);break;
    case Act::ReplayPilot:if(race)follow=cycle(follow,d,race->count());break;
    case Act::ReplaySeek:
        if(race&&!race->replay.empty())replayTime=clamp(replayTime+d*4.f,race->replay.front().time,race->replay.back().time);
        return;
    case Act::Previous:case Act::Next:manualPage=cycle(manualPage,code==Act::Previous?-1:d,4);break;
    default:setOption(code,d);return;
    }
    tone(Blip::Click);
}
void Game::navigate(Key key){
    if(clip.rendering){if(key==Key::Cancel)configureClip(Act::StopClip);return;}
    if(key==Key::Full){setOption(Act::Screen,1);return;}
    if(key==Key::Cancel){back();return;}
    if(key==Key::Sound){
        auto& s=settings();s.master=s.master?0:80;saveChanged();toast(s.master?"声音已开启":"已静音");return;
    }
    if((page==Page::Home||page==Page::Records)&&key==Key::Archive){action(Act::Archive);return;}
    if(page==Page::Home&&key==Key::Tour){action(Act::Tour);return;}
    if(page==Page::Tour){
        switch(key){
        case Key::Confirm:driveTour();return;
        case Key::Previous:case Key::Left:action(Act::TourCourse,-1);return;
        case Key::Next:case Key::Right:action(Act::TourCourse,1);return;
        case Key::Perspective:replayCamera=cycle(replayCamera,1,5);tourSeek(tourTimer);tone(Blip::Change);return;
        case Key::Quick:case Key::Pause:replayRunning=!replayRunning;return;
        case Key::Hide:hideUI=!hideUI;return;
        case Key::Photo:photo();return;
        case Key::Tour:home();return;
        default:return;
        }
    }
    if(page==Page::Run){
        if(key==Key::Pause){pause();return;}
        if(key==Key::Confirm||key==Key::Quick){
            if(race->phase==Phase::Intro)race->skipIntro();
            else if(race->phase==Phase::Coast)results();
            return;
        }
        if(key==Key::GuestCamera&&choice.duel()){
            match.guestCamera=cycle(match.guestCamera,1,4);tone(Blip::Change);
            toast(std::string("2P   /   ")+cameraName[match.guestCamera],1.1f);return;
        }
        if(key==Key::Perspective){setOption(Act::Camera,1);toast(cameraName[settings().camera],1.38f);return;}
        if(key==Key::Photo){photo();return;}
        if(key==Key::Hide){hideUI=!hideUI;return;}
        if(key==Key::Restart){pause();if(page==Page::Paused)openPrompt(Prompt::Restart);return;}
        if(key==Key::Help){pause();if(page==Page::Paused)action(Act::Manual);return;}
        return;
    }
    if(page==Page::Replay){
        switch(key){
        case Key::Tour:action(Act::Export);return;
        case Key::Confirm:case Key::Pause:case Key::Quick:action(Act::ReplayToggle);return;
        case Key::Perspective:action(Act::ReplayCamera);return;
        case Key::Photo:photo();return;
        case Key::Up:case Key::Faster:action(Act::ReplaySpeed,1);return;
        case Key::Down:case Key::Slower:action(Act::ReplaySpeed,-1);return;
        case Key::Left:action(Act::ReplaySeek,-1);return;
        case Key::Right:action(Act::ReplaySeek,1);return;
        case Key::Previous:action(Act::ReplayPilot,-1);return;
        case Key::Next:action(Act::ReplayPilot,1);return;
        case Key::Hide:hideUI=!hideUI;return;
        case Key::Restart:replayTime=race->replay.front().time;replayRunning=true;return;
        default:return;
        }
    }
    if(page==Page::Photo){
        switch(key){
        case Key::Confirm:case Key::Quick:action(Act::Capture);return;
        case Key::Perspective:action(Act::Filter);return;
        case Key::Photo:back();return;
        case Key::Previous:action(Act::ReplayPilot,-1);return;
        case Key::Next:action(Act::ReplayPilot,1);return;
        case Key::Hide:hideUI=!hideUI;return;
        case Key::Reset:case Key::Restart:zoom=12.1f;tilt=.242f;orbit=2.59f;filter=0;photoFov=42;return;
        case Key::Faster:photoFov=clamp(photoFov-3.f,22.f,80.f);return;
        case Key::Slower:photoFov=clamp(photoFov+3.f,22.f,80.f);return;
        default:return;
        }
    }
    if(key==Key::Help&&(page==Page::Home||page==Page::Event||page==Page::Career||page==Page::Versus||page==Page::Paused)){action(Act::Manual);return;}
    if(key==Key::Pause&&page==Page::Paused){back();return;}
    if(key==Key::Photo&&page==Page::Paused){photo();return;}
    if(page==Page::Career&&(key==Key::Next||key==Key::Previous||key==Key::Left||key==Key::Right)){
        action(Act::Chapter,key==Key::Previous||key==Key::Left?-1:1);return;
    }
    if(page==Page::Manual&&(key==Key::Next||key==Key::Previous)){
        action(Act::Next,key==Key::Previous?-1:1);return;
    }
    if(page==Page::Options&&(key==Key::Next||key==Key::Previous)){setOption(Act::OptionTab,1);return;}
    if(page==Page::Hangar&&(key==Key::Next||key==Key::Previous)){action(Act::Paint,key==Key::Previous?-1:1);return;}
    if((page==Page::Event||page==Page::Versus)&&key==Key::Quick){launch();return;}
    auto options=menu();if(options.empty())return;
    selected=clamp(selected,0,int(options.size())-1);
    if(key==Key::Up||key==Key::Down){select(selected+(key==Key::Up?-1:1));return;}
    auto& row=options[selected];
    if(key==Key::Confirm||key==Key::Quick){
        if(page==Page::Hangar&&selected<2){action(Act::Equip);return;}
        action(row.action);
    }else if(key==Key::Left||key==Key::Right){
        int dir=key==Key::Left?-1:1;
        if(row.choice)action(row.action,dir);
        else if(page==Page::Event&&choice.mode!=Mode::Cup)action(Act::Course,dir);
        else if(page==Page::Hangar)action(Act::Hull,dir);
        else if(page==Page::Manual)action(Act::Next,dir);
        else if(page==Page::Confirm)select(selected+dir);
    }
}
void Game::pointerDrag(float x,float y){
    if(page==Page::Photo||page==Page::Hangar){
        orbit-=x*.0081f;tilt=clamp(tilt+y*.006f,.015f,page==Page::Photo?1.47f:1.12f);
    }
}
void Game::scroll(float y){
    if(page==Page::Photo||page==Page::Hangar)zoom=clamp(zoom-y*.057f,page==Page::Photo?5.2f:10.2f,page==Page::Photo?29.f:17.f);
}
std::string Game::help(Act a)const{
    switch(a){
    case Act::Assist:return "辅助越强，艇身越容易随弯道转向。";
    case Act::AutoGas:return "松开刹车后自动全速前进，转向和增压仍由你控制。";
    case Act::Sensitivity:return "调低可减少键盘大幅摆动。";
    case Act::Quality:return "均衡和精细开启水面倒影、环境遮蔽和湿地反射。";
    case Act::Shake:return "只调节碰撞、跃升与加速带引起的震动。";
    case Act::Flash:return "关闭可减少起步闪光和雨夜闪电。";
    case Act::Rumble:return "用于支持触觉反馈的手柄。";
    case Act::Screen:return "按 F 可随时切换窗口和全屏。";
    case Act::Camera:return "比赛中按 C 依次切换四个视角。";
    case Act::Guide:return "接近急弯时在画面上方显示方向和距离。";
    case Act::Names:return "显示前方对手的代号和实时名次。";
    case Act::Fps:return "在左下角显示本机帧率。";
    default:return "设置会自动保存在本机。";
    }
}
} // namespace tide
