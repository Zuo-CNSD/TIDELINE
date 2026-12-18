#include "Client.hpp"
#include "Mixer.hpp"
#include <chrono>
#include <fstream>
#include <unistd.h>
using namespace tide;
namespace fs=std::filesystem;
namespace {
constexpr int hz=24;
// Start distance and camera cuts for an export of the four exhibition runs.
struct Cut {int course,hull,cam;float metres;int frames;Mode mode=Mode::Race;};
constexpr Cut reel[]={
    {0,0,0,141,54},
    {0,0,3,319,42},
    {1,2,0,883,74},
    {2,3,0,487,88},
    {3,1,1,3472,78,Mode::Rush}
};
constexpr int outW=1280,outH=720;
struct Temp{
    fs::path dir=fs::path("Build")/fmt("record-%d",getpid());
    ~Temp(){std::error_code e;fs::remove_all(dir,e);}
};
}
int main(int argc,char**argv){
    try{
        fs::path path=argc>1?argv[1]:"Build/film";
        int w=argc>2?atoi(argv[2]):768,h=w*9/16;
        int skip=argc>3?atoi(argv[3]):0,end=argc>4?atoi(argv[4]):999;
        int quality=argc>5?atoi(argv[5]):1;
        fs::create_directories(path);
        bool audio=skip<0;bool picks=std::getenv("TIDE_PICKS");
        std::ofstream wave;
        if(audio)wave.open(path/"audio.f32",std::ios::binary);
        Offscreen gl;Temp tmp;
        auto player=std::make_unique<Client>(tmp.dir,"Resources");
        auto& c=*player;Game& g=c.game;
        if(!audio){c.initUI();c.initWorld();}
        Target world,out;
        if(!audio){world.init(w,h,false,false,false);out.init(outW,outH,false,false,false);}
        auto mix=std::make_unique<Mixer>();mix->prepare("Resources");
        std::array<float,800> pcm;
        int frame=0;
        auto start=std::chrono::steady_clock::now();
        for(const auto& cut:reel){
            if(frame>=end)break;
            if(!audio&&frame+cut.frames<=skip){frame+=cut.frames;continue;}
            g.home();g.profile.select(cut.hull,hulls[cut.hull].paint);g.profile.trained=true;
            g.newEvent(cut.mode);g.choice.course=cut.course;g.choice.level=0;g.choice.laps=cut.mode==Mode::Race?2:1;
            g.settings().camera=cut.cam;g.settings().quality=quality;
            g.launch();g.navigate(Key::Confirm);auto& race=*g.race;
            auto advance=[&](bool record){
                g.timeStep(tick,{race.autopilot(0,g.settings())});
                if(audio&&record){
                    mix->push(AudioScene::read(g));mix->render(pcm.data(),400);
                    wave.write((char*)pcm.data(),sizeof(pcm));
                }
                g.sounds.clear();g.tones.clear();
            };
            while(race.cars[0].s<cut.metres&&race.phase!=Phase::Done)advance(false);
            if(race.phase==Phase::Done)throw std::runtime_error("Replay extrapolation");
            for(int i=0;i<cut.frames&&frame<end;++i,++frame){
                fs::path file=path/fmt("%04d.png",frame);
                if(!audio&&frame>=skip&&(!picks||i==cut.frames/2)&&!fs::is_regular_file(file)){
                    auto before=std::chrono::steady_clock::now();
                    c.drawScene(w,h,world.fbo);
                    glBindFramebuffer(GL_READ_FRAMEBUFFER,world.fbo);
                    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,out.fbo);
                    glBlitFramebuffer(0,0,w,h,0,0,outW,outH,GL_COLOR_BUFFER_BIT,GL_LINEAR);
                    c.drawUI(outW,outH,out.fbo);
                    auto pixels=captureFrame(outW,outH,out.fbo);
                    std::string temporary=file.string()+".part";
                    if(!pixels.save(temporary))throw std::runtime_error("Capture failed");
                    fs::rename(temporary,file);
                    auto clock=std::chrono::steady_clock::now();
                    printf("%03d course %d @ %.0fm  %.2f s/frame  wall %.0fs\n",frame,cut.course,race.cars[0].s,
                        std::chrono::duration<double>(clock-before).count(),std::chrono::duration<double>(clock-start).count());
                    fflush(stdout);
                }
                for(int j=0;j<120/hz;j++)advance(true);
            }
        }
        printf("%d frames at %d fps\n",frame,hz);
        if(audio&&!wave)return 3;
    }catch(std::exception& e){fprintf(stderr,"reel: %s\n",e.what());return 1;}
}
