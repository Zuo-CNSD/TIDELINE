#include "Direction.hpp"
#include <chrono>
using namespace tide;
int main(int argc,char**argv){
    if(argc<8){puts("Build/lens COURSE HULL PAINT LENS PROGRESS WIDTH PATH [CAMERA] [QUALITY] [MODE]");return 1;}
    try{
        int id=atoi(argv[1]),type=atoi(argv[2]),paint=atoi(argv[3]),style=atoi(argv[4]),width=atoi(argv[6]);
        int height=width*9/16;
        std::string path=argv[7];
        ViewSpec spec;
        spec.aspect=float(width)/height;spec.hull=type;spec.paint=paint;spec.lens=Lens(style);
        spec.yaw=style==2?-.89f:0;spec.clock=6;spec.camera=argc>8?atoi(argv[8]):0;
        int q=argc>9?atoi(argv[9]):1;
        Settings settings;
        Offscreen gl;
        Track track(id);SetDesign scene;SetBuilder(track,scene).build("Resources");
        Renderer renderer;renderer.init("Resources");renderer.install(scene);Target out;out.init(width,height,false,false,false);
        Director director;director.install(scene);
        Shot shot;
        RaceChoice choice={argc>10?Mode(atoi(argv[10])):Mode::Race,id,type,paint,0,2};
        Race race(track,choice);
        if(style>2){
            float progress=atof(argv[5]);float s=progress>0&&progress<1?progress*track.length:progress;
            race.skipIntro();
            for(int i=0;i<120*200&&race.cars[0].s<s&&race.phase!=Phase::Done;i++){
                Input ctrl=race.autopilot(0,settings);race.step(ctrl,settings);
                race.events.clear();
            }
            spec.clock=race.sceneTime;spec.replayTime=std::max(0.f,race.clock()-.43f);
            printf("car at %.2fm x=%.2f v=%.2f stage %d\n",race.cars[0].s,race.cars[0].x,race.cars[0].speed,int(race.phase));
        }
        director.stage(shot,track,spec,settings,&race);
        auto before=std::chrono::steady_clock::now();
        renderer.render(shot,width,height,q,out.fbo);glFinish();
        checkGraphics("lens");auto image=out.read();if(!image.save(path))return 1;
        printf("frame %s %d submissions %.1f seconds\n",path.c_str(),renderer.stats.calls,std::chrono::duration<double>(std::chrono::steady_clock::now()-before).count());
    }catch(std::exception& e){fprintf(stderr,"%s\n",e.what());return 2;}
}
