#include "Interface.hpp"
#include <iostream>
#include <cassert>
#include <unistd.h>
using namespace tide;
int main(int argc,char**argv){
 try{
    int W=argc>1?atoi(argv[1]):1440,H=argc>2?atoi(argv[2]):810;
    std::string path=argc>3?argv[3]:"Build/screenshots";
    std::filesystem::create_directories(path);
    auto scratch=std::filesystem::path("Build")/fmt("mock-%d",getpid());
    Offscreen gl;Game game(scratch);game.uiAudible=false;
    Interface ui;ui.init("Resources",game);
    Target target;target.init(W,H,false,false,false);Shot shot;
    Quad screen;screen.init();Program under;under.init("Resources/Shaders","quad.vert","copy.frag");
    Texture bg,road;
    auto backdrop=[](const char* file,const char* fallback){return std::filesystem::exists(file)?file:fallback;};
    bg.load(backdrop("Build/home_test.png","Resources/Maps/sky0.png"),false,false);
    road.load(backdrop("Build/manta_test.png","Resources/Maps/sky2.png"),false,false);
    auto frame=[&](std::string name){
        target.bind();glDisable(GL_DEPTH_TEST);glDisable(GL_BLEND);under.use();under.set("src",0);(game.fromRace()?road:bg).bind();screen.draw();
        game.age=1.5f;game.noticeTime=0;shot.cam.aspect=float(W)/H;
        if(game.race){auto f=game.race->track.at(game.race->cars[0].s);shot.cam.look(f.at(0,5,-11.8f),f.at(0,1,21),f.up);}
        ui.render(game,shot,W,H,target.fbo);checkGraphics("menus");auto im=target.read();
        if(!im.save(path+"/"+name+".png"))throw std::runtime_error("failed png");
        printf("%s %d regions\n",name.c_str(),ui.hitCount());
    };
    frame("home");game.action(Act::Archive);frame("library-empty");game.back();game.action(Act::Trial);frame("event");game.action(Act::Hangar);frame("hangar");game.back();game.home();
    game.action(Act::Options);frame("options");game.navigate(Key::Next);frame("display");game.back();
    game.action(Act::Manual);frame("guide");game.navigate(Key::Right);frame("drift");game.navigate(Key::Right);frame("rules");game.navigate(Key::Right);frame("career-rules");game.back();
    game.action(Act::Records);frame("records");game.back();game.action(Act::Cup);frame("cup");game.launch();game.race->stage=2;frame("intro");
    game.navigate(Key::Confirm);game.race->stage=1.8f;frame("count");
    auto& r=*game.race;
    for(int j=0;j<30000&&r.phase!=Phase::Done;++j){
        r.step(r.autopilot(0,game.settings()),game.settings());r.events.clear();
        if(j==658)frame("race");
        if(j==1002){
            game.pause();frame("paused");game.photo();frame("photo");game.back();game.openPrompt(Prompt::Restart);frame("confirm");game.back();game.back();
        }
    }
    game.results();frame("results");game.replay();frame("replay");game.navigate(Key::Tour);frame("export");game.action(Act::ClipGo);frame("exporting");game.navigate(Key::Cancel);game.back();game.back();game.action(Act::Advance);frame("standings");
    game.home();game.action(Act::Elimination);frame("knockout-event");game.launch();game.race->skipIntro();
    for(int j=0;j<120*22&&game.page==Page::Run;++j){
        game.timeStep(tick,{});
        if(j==120*18)frame("knockout-hud");
    }
    game.pause();frame("knockout-out");game.home();game.action(Act::Career);frame("career");
    game.chapter(2);game.select(1);frame("locked");game.navigate(Key::Confirm);assert(game.page==Page::Career);
    game.profile.missions.fill(7);game.profile.missions.back()=0;game.career();frame("final-stage");
    game.navigate(Key::Confirm);game.race->stage=2;frame("mission-intro");game.navigate(Key::Confirm);
    for(int j=0;j<260*120&&game.page==Page::Run;j++){
        ControlState cs;
        cs.wheel=game.race->phase==Phase::Count?Input{game.race->stage>2.5f?1.f:0.f}:game.race->autopilot(0,game.settings());
        game.timeStep(tick,cs);
        if(j==1420){frame("mission-hud");game.pause();frame("mission-paused");game.back();}
    }
    assert(game.page==Page::Results);frame("epilogue");
    game.navigate(Key::Cancel);game.action(Act::Hangar);game.hangarPaint=12;frame("hangar-final");
    game.home();game.action(Act::Duel);frame("versus");
    game.action(Act::Series);game.launch();frame("vs-intro");game.navigate(Key::Confirm);frame("vs-count");
    for(int i=0;i<120*160&&game.running();i++){
        ControlState ctrl;
        if(game.race->phase==Phase::Count)ctrl.guest.gas=game.race->stage>2.4f;
        else ctrl.guest=game.race->autopilot(1,game.settings());
        game.timeStep(tick,ctrl);
        if(i==1385){frame("vs-two");game.pause();frame("vs-pause");game.back();}
        if(i%120==1&&game.race->finishLimit&&game.race->elapsed<game.race->finishLimit-24.f)frame("vs-wait");
    }
    assert(game.page==Page::Results&&game.match.wins[1]==1);frame("vs-result");game.home();game.action(Act::Archive);frame("library");
    std::filesystem::remove_all(scratch);
    return 0;
 }catch(std::exception&e){std::cerr<<e.what()<<std::endl;return 1;}
}
