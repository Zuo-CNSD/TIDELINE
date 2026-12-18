#pragma once
#include "Direction.hpp"
#include "Profile.hpp"
#include <utility>

namespace tide {
enum class Page:int {Home,Event,Hangar,Options,Records,Manual,Run,Paused,Results,Standings,Replay,Photo,Confirm,Tour,Career,Versus,Archive,Export};
enum class Prompt:int {Exit,Abandon,Restart,ResetCup};
enum class Key:int {Up,Down,Left,Right,Confirm,Cancel,Pause,Perspective,Photo,Restart,Hide,Help,
                    Next,Previous,Full,ZoomIn,ZoomOut,Reset,Quick,Sound,ReturnHome,Slower,Faster,Tour,GuestCamera,Archive};
enum class Act:int {
    Race,Cup,Trial,Rush,Elimination,Hangar,Records,Options,Manual,Exit,Back,
    Start,Level,Course,Laps,ResetCup,Hull,Paint,Equip,
    OptionTab,Assist,Sensitivity,AutoGas,Camera,Names,Guide,Rumble,Quality,Screen,Master,Music,Sfx,Shake,Units,Flash,Fps,
    Resume,Photo,Restart,Home,PlayAgain,Replay,Advance,Continue,Confirm,Cancel,
    Capture,Filter,ToggleUI,Orbit,ReplayToggle,ReplayCamera,ReplaySpeed,ReplayPilot,Previous,Next,ReplaySeek,Tour,DriveTour,TourCourse,Career,Mission,Chapter,NextMission,Map,Duel,LocalHull,GuestHull,SplitLayout,Series,NewRound,DuelMenu,Archive,Watch,Export,ClipGo,ClipTime,ClipLength,ClipRate,ClipSize,ClipSound,StopClip
};
enum class Blip:int {Move,Click,Return,Error,Change,Popup,Camera,Unlock};
struct Item{
    Act action;
    std::string label,value;
    bool choice=false;
    Item(Act code,std::string title,std::string val="",bool adjust=false):action(code),label(std::move(title)),value(std::move(val)),choice(adjust){}
};
struct ControlState{
    Input wheel;
    bool reverse=false;
    float viewX=0,viewY=0,zoom=0;
    Input guest;
    bool guestReverse=false;
};
struct Game {
    SaveData save;
    Profile profile;
    std::array<Track,circuits> tracks{Track(0),Track(1),Track(2),Track(3)};
    std::unique_ptr<Race> race;
    RaceChoice choice;
    Page page=Page::Home,returnGarage=Page::Home,returnOptions=Page::Home,returnManual=Page::Home;
    Page beforePrompt=Page::Home,returnPhoto=Page::Paused;
    Prompt prompt=Prompt::Exit;
    int selected=0,optionPage=0,manualPage=0,hangarHull=0,hangarPaint=0;
    int replayCamera=0,follow=0,playRate=2,filter=0;
    static constexpr float tourDuration=18.f;
    float tourTimer=0;
    std::array<float,5> tourStarts{};
    int tourCamera=0;
    int earned=0,newStars=0,chapterUnlock=-1;
    void visitMission(int id);
    void career(int id=-1);
    void chapter(int id);
    void tour(int course,bool automatic=false);
    void tourSeek(float seconds);
    void driveTour();
    struct Match{
        std::array<int,2> wins{};
        int required=1,guestCamera=0,round=1;
        bool sideBySide=true,guestReverse=false;
        bool complete()const{return wins[0]>=required||wins[1]>=required;}
        void reset(){round=1;wins={};guestReverse=false;}
    } match;
    bool secondController=false;
    bool splitScreen()const{
        return page==Page::Run&&race&&race->config.duel()&&(race->phase==Phase::Count||race->phase==Phase::Run);
    }
    void versus(bool initial=false);
    void selectDuelPaint();
    void newRound();
    Page archiveParent=Page::Home;
    bool fromLibrary=false;
    struct Clip {
        bool rendering=false,sound=true,high=true,fast=false;
        float previousTime=0,begin=0;
        int duration=2,index=0;
        int fps()const{return fast?60:30;}
        int width()const{return high?1920:1280;}
        int height()const{return high?1080:720;}
        int seconds()const{return std::array<int,4>{5,10,15,30}[duration];}
    } clip;
    int clipFrames()const;
    std::vector<Item> clipMenu()const;
    void configureClip(Act code,int step=1);
    void clipFinished(bool ok);
    int archiveRow=0,libraryReturnIndex=0;
    std::vector<ReplayInfo> films;
    void archive(bool resume=false);
    void watch();
    int homeRow=0,settingsReturnIndex=0,garageReturnIndex=0,helpReturnIndex=0,modalReturnIndex=0;
    float age=0,clock=0,carry=0,replayTime=0,orbit=-.91f,tilt=.211f,zoom=13,photoFov=39;
    float messageTime=0,dirtyAge=0,noticeTime=0,lastShift=0,optionSlide=0;
    float hoverX=0,hoverY=0,fps=0;
    bool hideUI=false,reverse=false,replayRunning=false,quit=false,needsFullscreen=false,takePhoto=false;
    bool changed=false,hasController=false,controllerMode=false,cupUnlock=false,showFinish=false,uiAudible=true;
    bool photoFromReplay=false;
    std::string notice;
    std::vector<Blip> tones;
    std::vector<Cue> sounds;
    explicit Game(const std::filesystem::path& saveFolder);
    Settings& settings(){return profile.settings;}
    const Settings& settings()const{return profile.settings;}
    const Track& track()const{return tracks[visualCourse()];}
    int visualCourse()const;
    ViewSpec direction(float aspect)const;
    int readyPaint()const{return page==Page::Hangar?hangarPaint:choice.paint;}
    bool cupInProgress()const{return choice.mode==Mode::Cup&&profile.cup.active;}
    bool running()const{return page==Page::Run;}
    bool fromRace()const;
    void timeStep(double dt,const ControlState& control);
    void navigate(Key key);
    void action(Act code,int step=0);
    void select(int index,bool mouse=false);
    void pointerDrag(float x,float y);
    void scroll(float y);
    void focusLost();
    void flushProfile();
    void saveChanged(){changed=true;dirtyAge=0;}
    void toast(std::string msg,float t=2.25f){notice=std::move(msg);noticeTime=t;}
    void tone(Blip b){if(uiAudible)tones.push_back(b);}
    std::vector<Item> menu()const;
    void transition(Page target,int row=0);
    void newEvent(Mode type);
    void launch();
    void results();
    void home();
    void openPrompt(Prompt p);
    void pause();
    void photo();
    void replay();
    void back();
    void setOption(Act kind,int delta);
    std::string help(Act action)const;
    static constexpr float rates[4]={.25f,.5f,1.f,1.5f};
    std::string speedText(float v)const{return fmt("%03d",int(v*(profile.settings.unitsMPH?2.236936f:3.6f)+.5f));}
};
} // namespace tide
