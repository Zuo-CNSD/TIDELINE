#include "Catalog.hpp"
#include "Image.hpp"
#include "Noise.hpp"
#include <atomic>
#include <chrono>
#include <thread>
using namespace tide;
namespace {
struct Atmosphere{
    int id;
    Noise n;
    V3 sun,offset;
    float coverage,thickness;
    Atmosphere(int index):id(index),n(249+index*7861){
        sun=courses[id].sun();offset=V3(13.3f,2.6f,-24.8f)+V3(18.71f*id);
        coverage=std::array<float,4>{-.127f,-.046f,.183f,-.186f}[id];
        thickness=std::array<float,4>{2.36f,1.58f,1.4f,1.75f}[id];
    }
    float density(V3 p,int detail=5)const{
        float h=(p.y-1.f)/thickness;
        if(h<0||h>1)return 0;
        V3 q=p*V3(.46f,.39f,.46f)+offset;
        float mask=coverage+.295f*std::abs(n.at(q*.91f))-h*.42f-.065f;
        mask+=n.at(q*1.76f)*.288f;
        float base=smooth(.0f,.115f,h)*smooth(1,.42f,h);
        float b=mask-(1-base)*.88f;
        if(b<-.414f)return 0;
        // Billow the edge at successively smaller scales.
        q=q*3.79f;
        float w=.26f;
        for(int i=0;i<detail;i++){
            b+=w*(.392f-std::abs(n.at(q)));
            q=q*2.082f+V3(3.241f,7.715f,.24f);
            if(b<-w*.68f)return 0;
            w*=.526f;
        }
        return smooth(-.047f,.335f,b)*1.25f;
    }
    V3 background(V3 d)const{
        float sy=sat(d.y),mu=sat(dot(d,sun));
        V3 zenith,horizon,glow;
        float e=smooth(.0f,1.f,std::pow(sy,.45f));
        switch(id){
            case 0:
                horizon={.61f,.84f,1.14f};zenith={.018f,.214f,.568f};glow={.76f,.75f,.69f};break;
            case 1:
                horizon={1.34f,.48f,.19f};zenith={.051f,.101f,.284f};glow={2.36f,1.10f,.37f};break;
            case 2:
                horizon={.125f,.105f,.246f};zenith={.005f,.009f,.041f};glow={.05f,.17f,.37f};break;
            default:
                horizon={.175f,.316f,.472f};zenith={.006f,.014f,.057f};glow={.37f,.57f,.75f};break;
        }
        V3 base=mix(horizon,zenith,e);
        if(id==1)base+=V3(.255f,.063f,.078f)*std::exp(-sq((sy-.18f)*7.5f));
        if(id==3)base+=V3(.03f,.046f,.118f)*std::exp(-sq((sy-.22f)*5));
        base+=glow*(.27f*std::pow(mu,5.f)+.7f*std::pow(mu,39.f)+1.28f*std::pow(mu,352.f));
        float cirrus=n.fbm(d*V3(8.4f,39.8f,12.5f)+offset,6,.57f);
        V3 high=id==0?V3(1.35f,1.52f,1.69f):id==1?V3(2.4f,.89f,.31f):V3(.14f,.26f,.42f);
        return mix(base,high,smooth(.18f,.48f,cirrus)*.136f);
    }
    V3 sample(V3 d,float jitter,int quality)const{
        V3 sky=background(d);
        if(d.y<.023f)return sky;
        V3 col{};float trans=1;
        float ray=1.f/d.y,end=std::min(36.f,(1+thickness)/d.y);
        float ds=clamp((end-ray)/(quality?84.f:52.f),.019f,quality?.152f:.19f);
        float mu=sat(dot(d,sun));
        float phase=.63f+.75f*std::pow(mu,5.f)+1.21f*std::pow(mu,35.f);
        ray+=ds*jitter;
        for(;ray<end&&trans>.0075f;ray+=ds){
            V3 p=d*ray;
            float den=density(p,quality?6:4);
            den*=smooth(36.f,26.f,ray);if(den<.0001f)continue;
            float rel=(p.y-1)/thickness;
            float optical=0;
            float dist=.046f;
            for(int i=0;i<(quality?7:5);i++){
                float inc=dist*.72f;
                optical+=inc*density(p+sun*dist,i<3?4:2);
                dist+=inc;
            }
            float light=std::exp(-optical*6.2f)*phase*(1-.22f*den);
            float mscatter=std::exp(-optical*1.6f)*(.19f+.32f*rel);
            V3 amb,lit;
            switch(id){
            case 0:amb=mix({.315f,.49f,.75f},{.85f,1.02f,1.25f},rel);lit={1.75f,1.64f,1.49f};break;
            case 1:amb=mix({.16f,.108f,.195f},{.48f,.29f,.315f},rel);lit={2.42f,.87f,.31f};break;
            case 2:amb=mix({.065f,.048f,.119f},{.047f,.074f,.142f},rel);lit={.056f,.112f,.215f};break;
            default:amb=mix({.105f,.184f,.31f},{.24f,.408f,.525f},rel);lit={.18f,.33f,.43f};break;
            }
            V3 radiance=amb*(.75f+.25f*std::exp(-den*3.f))+lit*(light+mscatter);
            float f=1-std::exp(-ds*den*6.3f);
            float haze=std::exp(-.039f*ray);
            col+=mix(sky,radiance,haze)*(f*trans);
            trans*=1-f;
        }
        return col+sky*trans;
    }
};
}
int main(int argc,char**argv){
    if(argc<4)return 1;
    int id=std::atoi(argv[1]);int width=std::atoi(argv[2]);int height=width*9/32;
    Atmosphere a(id);
    Image out(width,height);
    std::atomic<int> row(0);std::vector<std::thread> workers;
    int count=std::max(1,std::min(7,int(std::thread::hardware_concurrency())-2));
    auto begin=std::chrono::steady_clock::now();
    for(int worker=0;worker<count;worker++)workers.emplace_back([&]{
        for(;;){
            int y=row++;if(y>=height)break;
            float v=(1-(y+.5f)/height)*(pi*.5f+.12f)-.12f;
            Rand r(y+74u);
            for(int x=0;x<width;++x){
                float az=((x+.5f)/width-.5f)*tau;
                V3 d=polar(az,v);
                V3 sky=a.sample(d,r.f(),width>=3072);
                V3 color=vpow(sky/4.f,.5f)+V3((r.f()-.5f)/255.f);
                out.at(x,y)=toPixel(color);
            }
        }
    });
    for(auto &w:workers)w.join();
    if(!out.save(argv[3]))return 2;
    std::printf("%s %dx%d %.2fs\n",argv[3],width,height,std::chrono::duration<float>(std::chrono::steady_clock::now()-begin).count());
}
