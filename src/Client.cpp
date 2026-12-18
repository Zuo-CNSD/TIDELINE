#include "Client.hpp"
#include <chrono>
#include <unistd.h>
namespace tide {
namespace fs=std::filesystem;
void Client::install(){
    if(!pending())return;
    SetDesign scene;
    SetBuilder(game.track(),scene).build(root);
    renderer.install(scene);director.install(scene);active=scene.course;
}
void Client::drawScene(int w,int h,GLuint target){
    install();
    if(game.splitScreen()){
        bool vertical=game.match.sideBySide;
        int rw=vertical?(w+1)/2:w,rh=vertical?h:(h+1)/2;
        auto spec=game.direction(float(rw)/rh);
        director.stage(shot,game.track(),spec,game.settings(),game.race.get());
        renderer.render(shot,rw,rh,game.settings().quality,target,0,h-rh,true);
        auto first=renderer.stats;
        spec.follow=1;spec.camera=game.match.guestCamera;spec.reverse=game.match.guestReverse;
        spec.paint=game.choice.guestPaint;spec.hull=game.choice.guestHull;
        director.stage(guestShot,game.track(),spec,game.settings(),game.race.get());
        renderer.render(guestShot,rw,rh,game.settings().quality,target,w-rw,0,true);
        renderer.stats.tris+=first.tris;renderer.stats.calls+=first.calls;
        renderer.stats.casters+=first.casters;renderer.stats.opaque+=first.opaque;
        return;
    }
    director.stage(shot,game.track(),game.direction(float(w)/h),game.settings(),game.race.get());
    // Keep the chosen export resolution independent of the live window's performance preset.
    int quality=game.clip.rendering?(game.clip.high?2:std::max(1,game.settings().quality)):game.settings().quality;
    renderer.render(shot,w,h,quality,target);
}
void Client::drawUI(int w,int h,GLuint target){
    ui.render(game,shot,w,h,target);
    drawnPage=game.page;interactive=true;
}
bool Client::mouse(float x,float y,bool click){
    if(!interactive||drawnPage!=game.page)return false;
    bool taken=ui.mouse(game,x,y,click);
    if(drawnPage!=game.page)interactive=false;
    return taken;
}
Image captureFrame(int w,int h,GLuint target){
    glBindFramebuffer(GL_READ_FRAMEBUFFER,target);
    glReadBuffer(target?GL_COLOR_ATTACHMENT0:GL_BACK);
    Image im(w,h);glPixelStorei(GL_PACK_ALIGNMENT,1);
    glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,im.pixels.data());
    checkGraphics("capture");im.flip();
    for(auto& p:im.pixels)p.a=255;
    return im;
}
namespace {
struct Scratch {
    fs::path folder;
    Scratch(){
        std::string mask=(fs::temp_directory_path()/"tideline-XXXXXX").string();
        auto* p=mkdtemp(mask.data());
        if(!p)throw std::runtime_error("Could not create a temporary profile.");
        folder=p;
    }
    ~Scratch(){std::error_code ec;fs::remove_all(folder,ec);}
};
}
int snapshot(int argc,const char*const* argv,const std::string& resources){
    try{
        if(argc<3){
            std::fprintf(stderr,"--snapshot png [width height course page hull paint metres quality camera mode age]\n");
            return 1;
        }
        auto val=[&](int i,int d){return argc>i?std::atoi(argv[i]):d;};
        auto scalar=[&](int i,float d){return argc>i?float(std::atof(argv[i])):d;};
        std::string path=argv[2],page=argc>6?argv[6]:"home";
        int w=clamp(val(3,1280),320,5120),h=clamp(val(4,w*9/16),180,3200);
        int id=clamp(val(5,0),0,circuits-1),hull=clamp(val(7,0),0,chassis-1),paint=clamp(val(8,hulls[hull].paint),0,palettes-1);
        int q=clamp(val(10,1),0,2),cam=clamp(val(11,0),0,3),mode=clamp(val(12,1),0,5);
        float age=scalar(13,4.38f);
        Offscreen gl;Scratch scratch;
        Client client(scratch.folder,resources);
        Game& g=client.game;
        // Snapshot mode uses a scratch profile. Include every finish in material previews.
        if(paint==championPaint)g.profile.trophies=1;
        if(paint>=firstChapterPaint)for(int i=0;i<3*(paint-firstChapterPaint+1);i++)g.profile.missions[i]=7;
        g.profile.select(hull,paint);g.profile.course=id;g.home();g.clock=age;
        g.settings().quality=q;g.settings().camera=cam;g.age=age;
        client.initUI();client.initWorld();
        if(page=="tour"){g.tour(id);g.tourSeek(age);}
        else if(page=="career"){
            int id0=id*3+clamp(val(9,0),0,2);
            for(int i=0;i<id0;i++)g.profile.missions[i]=7;
            g.career(id0);
        }
        else if(page=="hangar")g.action(Act::Hangar);
        else if(page=="manual")g.action(Act::Manual);
        else if(page=="options")g.action(Act::Options);
        else if(page=="records")g.action(Act::Records);
        else if(page!="home"){
            g.newEvent(Mode(mode));g.choice.course=id;
            if(g.choice.duel()){g.match.sideBySide=val(14,1);g.match.guestCamera=clamp(val(15,0),0,3);}
            if(page!="event"){
                g.launch();
                Race& race=*g.race;
                if(page!="intro")race.skipIntro();
                float s=scalar(9,560.f);
                if(s>0&&s<1)s*=race.track.length;
                auto drive=[&](){
                    ControlState state;state.wheel=race.autopilot(0,g.settings());
                    if(race.config.duel())state.guest=race.autopilot(1,g.settings());
                    g.timeStep(tick,state);g.sounds.clear();
                };
                if(page=="count"||page=="intro"){
                    for(int i=0;i<int(clamp(age,0.f,4.5f)/tick);++i)drive();
                }else{
                    bool finish=page=="results"||page=="replay"||page=="standings";
                    for(int i=0;i<72000&&g.running()&&(finish||race.cars[0].s<s);++i)drive();
                    if(page=="paused")g.pause();
                    if(page=="photo"){g.photo();g.orbit=scalar(14,g.orbit);g.tilt=scalar(15,g.tilt);g.zoom=scalar(16,g.zoom);g.filter=val(17,0);}
                    if(page=="standings"&&g.choice.mode==Mode::Cup)g.action(Act::Advance);
                    if(page=="replay"){g.replay();g.replayCamera=cam;g.replayTime=clamp(s,race.replay.front().time,race.replay.back().time);}
                }
                std::fprintf(stderr,"phase=%d player=%.1fm rank=%d v=%.1f km/h\n",int(race.phase),race.cars[0].s,race.resultRank(),race.cars[0].speed*3.6f);
            }
        }
        g.age=age;g.tones.clear();g.noticeTime=0;
        Target target;target.init(w,h,false,false,false);
        auto before=std::chrono::steady_clock::now();
        client.drawScene(w,h,target.fbo);
        if(!std::getenv("TIDE_CLEAN"))client.drawUI(w,h,target.fbo);
        glFinish();checkGraphics("headless");auto im=captureFrame(w,h,target.fbo);
        if(!im.save(path))throw std::runtime_error("Could not write PNG");
        printf("%s  %dx%d  calls=%d  tris=%d  render=%.2fs\n",path.c_str(),w,h,client.renderer.stats.calls,client.renderer.stats.tris,
            std::chrono::duration<double>(std::chrono::steady_clock::now()-before).count());
        return 0;
    }catch(std::exception& e){std::fprintf(stderr,"Snapshot error: %s\n",e.what());return 2;}
}
} // namespace tide
