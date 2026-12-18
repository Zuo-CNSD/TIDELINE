#include "Mixer.hpp"
#include "Controls.hpp"
#include <filesystem>
#include <cassert>
#include <fstream>
#include <unistd.h>
using namespace tide;
namespace {
struct Check {
    double energy=0,spread=0,peak=0,rate=0;
    float prev=0;
    int samples=0;
    void push(const float* stereo,int frames){
        for(int i=0;i<frames;++i){
            double l=stereo[2*i],r=stereo[2*i+1];
            assert(std::isfinite(l)&&std::isfinite(r));
            assert(std::abs(l)<=1.&&std::abs(r)<=1.);
            energy+=(l*l+r*r)*.5;spread+=(l-r)*(l-r);
            peak=std::max({peak,std::abs(l),std::abs(r)});
            rate=std::max(rate,std::abs(l-prev));prev=l;samples++;
        }
    }
    double db(double x)const{return 20*std::log10(std::max(1e-12,x));}
    double rms()const{return std::sqrt(energy/samples);}
    void show(const char* label){
        printf("%-14s %4.1fs Peak %6.2f dBFS  rms %6.2f dBFS  L-R %6.2f dB   max-slope %.4f\n",label,samples/double(soundHz),db(peak),db(rms()),db(std::sqrt(spread/samples)),rate);
    }
};
}
int main(int argc,char**argv){
    std::ofstream wave;
    if(argc>1)wave.open(argv[1],std::ios::binary);
    auto root=std::filesystem::path("Build")/fmt("audio-test-%d",getpid());
    auto q=std::make_unique<Mixer>();
    q->prepare("Resources");Game g(root);
    std::array<float,800> chunk;
    auto run=[&](const char* label,float seconds,bool active=true){
        Check meter;
        for(int i=0;i<seconds*120;i++){
            ControlState c;
            if(g.running()){
                if(g.race->phase==Phase::Count)c.wheel.gas=g.race->stage>=2.53f;
                else if(g.race->phase==Phase::Run)c.wheel=g.race->autopilot(0,g.settings());
            }
            g.timeStep(tick,c);
            q->push(AudioScene::read(g,active));g.sounds.clear();g.tones.clear();
            q->render(chunk.data(),400);
            meter.push(chunk.data(),400);
            if(wave)wave.write((char*)chunk.data(),sizeof(chunk));
        }
        meter.show(label);return meter;
    };
    if(argc>2)g.settings().music=atoi(argv[2]);
    if(argc>3)g.settings().sfx=atoi(argv[3]);
    run("menu",4);
    g.newEvent(Mode::Race);g.choice.course=2;
    run("settings",1);
    g.launch();run("intro",2);g.navigate(Key::Confirm);run("start",4);
    auto meter=run("race",23);
    assert(meter.rms()>.001&&meter.spread>0);
    for(int i=0;i<=int(Event::Finish);++i)g.sounds.push_back({Event(i),.78f});
    run("all cues",1);
    g.focusLost();run("falloff",.35f,false);auto muted=run("unfocused",1,false);assert(muted.rms()<1e-5);
    g.back();run("resume",5);g.navigate(Key::Sound);run("fade",.35f);
    auto silence=run("mute",1);assert(silence.rms()<1e-5);
    g.home();g.versus(true);g.launch();g.navigate(Key::Confirm);
    g.settings().master=100;g.settings().sfx=100;g.settings().music=0;
    std::array<double,2> difference{};
    for(int pass=0;pass<2;pass++){
        Check pair;
        for(int j=0;j<120*9;j++){
            ControlState cs;
            if(g.race->phase==Phase::Count){
                cs.wheel.gas=cs.guest.gas=g.race->stage>2.49f;
            }else{
                if(!pass)cs.wheel=g.race->autopilot(0,g.settings());
                else cs.guest=g.race->autopilot(1,g.settings());
            }
            g.timeStep(tick,cs);
            auto a=AudioScene::read(g);assert(a.pair==1);
            q->push(a);g.sounds.clear();g.tones.clear();q->render(chunk.data(),400);
            for(int k=0;k<400;k++)difference[pass]+=std::abs(chunk[2*k]-chunk[2*k+1]);
            pair.push(chunk.data(),400);
        }
        pair.show(pass?"guest motor":"pilot motor");
        assert(pair.rms()>.01&&difference[pass]>2&&pair.peak<1.0);
    }
    std::filesystem::remove_all(root);
    puts("OK: finite stereo, muted, focus fade and simultaneous events");
}
