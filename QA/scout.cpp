#include "Client.hpp"
#include <iostream>
using namespace tide;
int main(int argc,const char*const* args){
    int id=argc>1?atoi(args[1]):0;
    int style=argc>2?atoi(args[2]):0;
    int cols=4,rows=6,w=352,h=198;
    std::string name=argc>3?args[3]:"Build/scout.png";
    float age=argc>4?atof(args[4]):.2f;
    float angle=argc>5?atof(args[5]):0;
    int start=argc>6?atoi(args[6]):0;
    int step=argc>7?atoi(args[7]):0;
    Offscreen gl;
    Client c("Build/candidates","Resources");
    c.game.profile.course=id;c.game.home();c.game.clock=age;c.game.age=1;
    c.initUI();c.initWorld();c.install();
    auto& t=c.game.track();
    auto spec=c.game.direction(float(w)/h);spec.lens=Lens(style);spec.yaw=angle;
    Image sheet(w*cols,h*rows);Target output;output.init(w,h,false,false,false);
    for(int i=0;i<cols*rows;++i){
        float d=step?float(start+i*step):(i+.34f)*t.length/(cols*rows);
        spec.showcaseMetres=std::fmod(d,t.length);
        c.director.stage(c.shot,t,spec,c.game.settings(),nullptr);
        c.renderer.render(c.shot,w,h,0,output.fbo);
        if(!std::getenv("TIDE_CLEAN"))c.drawUI(w,h,output.fbo);
        auto capture=output.read();
        for(int y=0;y<h;++y)for(int x=0;x<w;++x)
            sheet.at(i%cols*w+x,i/cols*h+y)=capture.at(x,y);
        std::cerr<<i<<" "<<int(spec.showcaseMetres)<<"m  ";if(i%4==3)std::cerr<<std::endl;
        if(i%4==3)sheet.save(name);
    }
    return 0;
}
