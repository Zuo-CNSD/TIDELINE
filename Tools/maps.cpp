#include "Math.hpp"
#include "Image.hpp"
#include "Noise.hpp"
#include <atomic>
#include <thread>
using namespace tide;
namespace {
Noise field(1003);
std::string output;
float fb(float u,float v,int n,int oct,float fall=.56f,int stretch=1){
    float total=0,amp=.51f;
    for(int i=0;i<oct;++i){
        total+=amp*field.at(u*n*stretch+i*19.37f,v*n-i*7.82f,std::min(256,n));
        n*=2;amp*=fall;
    }
    return total;
}
float seam(float p,float scale){return std::abs(nearWrap(p,scale));}
float line(float x,float a,float w){return smooth(w+.008f,w-.008f,std::abs(x-a));}
float inside(float x,float a,float b){return smooth(a-.008f,a+.008f,x)*smooth(b+.008f,b-.008f,x);}
template<class F> void scan(Image& im,F paint){
    std::atomic<int> counter{0};
    auto job=[&](){
        for(;;){
            int y=counter++;if(y>=im.h)break;
            Rand rng(y+9825);
            for(int x=0;x<im.w;++x){
                float u=(x+.5f)/im.w,v=(y+.5f)/im.h;
                im.at(x,y)=toPixel(paint(u,v,rng));
            }
        }
    };
    std::thread workers[5];for(auto& t:workers)t=std::thread(job);
    job();for(auto& t:workers)t.join();
}
void save(Image& im,const char *name){if(!im.save(output+"/"+name))throw std::runtime_error(name);printf("%s\n",name);}
void noise(){
    Image im(1024,1024);
    scan(im,[](float u,float v,Rand& r){
        float red=fb(u,v,4,7,.58f),green=fb(u+.51f,v+.17f,16,6,.615f),blue=fb(u,v,128,4,.48f);
        return V3(.5f+.57f*red,.5f+.57f*green,.5f+.57f*blue+r.f(-.082f,.082f));
    });
    save(im,"noise.png");
    constexpr int n=1024;
    std::vector<float> wave(n*n);
    for(int y=0;y<n;y++)for(int x=0;x<n;x++){
        float u=x/float(n),v=y/float(n);
        float u2=u+.068f*fb(u,v,4,3);
        float v2=v+.09f*fb(u+.38f,v,4,4);
        float a=fb(v2,u2,8,5,.57f,3)+.45f*fb(u,v,24/3,6,.56f);
        wave[y*n+x]=a+.085f*std::sin((v*17+u*4+fb(u,v,4,4))*tau);
    }
    auto get=[&](int x,int y){return wave[(y&(n-1))*n+(x&(n-1))];};
    for(int y=0;y<n;y++)for(int x=0;x<n;x++){
        float dx=get(x-1,y)-get(x+1,y),dy=get(x,y-1)-get(x,y+1);
        V3 q=norm({dx*4.1f,dy*3.4f,1});
        im.at(x,y)=toPixel({.5f+.5f*q.x,.5f+.5f*q.y,.5f+.6f*get(x,y)});
    }
    save(im,"wave.png");
}
void deck(){
    constexpr int n=2048;
    Image im(n,n),detail(n,n);
    std::vector<float> h(n*n),rough(n*n);
    scan(im,[&](float u,float v,Rand& r){
        float x=(u-.5f)*34,z=v*32,side=std::abs(x),edge=17-side;
        float a=fb(u,v,8,8,.56f),b=fb(u+.31f,v,64,6,.63f),c=fb(u,v,16,6,.58f,14);
        float d=fb(u,v,4,7,.65f,42);
        float grain=r.f(-1,1)+.32f*b;
        float rubber=std::pow(sat(.7f+.45f*std::sin(x*1.6f+d*.38f)),2.9f);
        int lane=int((side+2.65f)/5.3f);
        float panel=field.value(lane+(x>0?1:8),int(z/8.f));
        float height=grain*.004f+a*.008f+b*.006f,rg=.58f+.23f*a+.073f*b+.12f*c-.12f*rubber;
        V3 color=rgb(0x545d65)*(1.f+a*.156f+grain*.114f+b*.085f+c*.046f+d*.041f+panel*.034f-rubber*.077f);
        float sx=seam(side+2.65f,5.3f),sz=seam(z,8);
        auto cut=[&](float dist,float w,float amt=.75f){
            float groove=smooth(w+.014f,w-.005f,dist);
            height-=groove*.044f;
            color*=1.f-groove*amt;
            color+=V3(.088f)*line(dist,w+.017f,.008f);
            rg+=groove*.2f;
        };
        cut(sx,.0175f);cut(sz,.023f);
        if(edge<2.95f){
            color=rgb(0x242e38)*(1+grain*.087f+a*.21f);
            rg=.47f+a*.21f;height-=.021f;
            if(edge>.62f&&edge<2.14f){
                float slot=smooth(.055f,.038f,seam(z-edge*.33f,.24f))*inside(edge,.76f,2.02f);
                color*=.82f-.64f*slot;
                height-=.043f*slot;
                float rim=std::max(line(edge,.68f,.062f),line(edge,2.1f,.063f));
                color+=V3(.29f*rim);
                cut(seam(z,2),.025f);
            }else{
                float m=seam(z+edge*.37f,4.f);
                if(edge<.53f)color=rgb(0x85919a)*(1+grain*.091f);
                cut(m,.045f);
            }
            cut(std::abs(edge-2.33f),.032f);
        }
        float rivetD=std::sqrt(sq(sx-.127f)+sq(sz-.154f));
        if(rivetD<.081f){
            height-=.016f;color*=.31f+.68f*smooth(.055f,.035f,rivetD);
        }
        float scuff=sat(.9f+1.45f*b+.38f*grain);
        auto paint=[&](float m,V3 tint){
            m*=.81f+.19f*scuff;
            color=mix(color,tint*(.91f+.055f*grain+.21f*b),m);
            rg=lerp(rg,.45f,m);height+=.011f*m;
        };
        if(edge<3.4f){
            paint(line(edge,2.92f,.153f),rgb(0xedf1e9));
            paint(line(edge,2.58f,.042f),rgb(0xe6e1d3));
            paint(line(edge,2.36f,.024f),rgb(0x91a5b8));
            paint(line(edge,.27f,.21f)*smooth(1.2f,1.17f,seam(z,4.f)),rgb(0xf4782b));
            if(z<4&&edge>2.2f&&edge<2.8f)paint(smooth(.12f,.101f,seam(z-edge*.73f,.36f)),rgb(0xf49d35));
            if(z>12.2f&&z<12.96f)paint(line(edge,3.13f,.055f),rgb(0xf7fbff));
        }
        float laneMark=inside(wrap(z,16),2.7f,8.8f);
        paint(line(side,5.52f,.087f)*laneMark,rgb(0xc4ccd0));
        paint(line(side,5.52f,.06f)*inside(wrap(z,16),9.18f,9.83f),rgb(0xb4bec2));
        float strip=inside(side,10.72f,11.14f);
        paint(strip*line(z,16,.075f),rgb(0xffc056));
        if(sz<.58f&&sx<.56f&&edge>3.85f){
            float m=std::max(line(sx,.248f,.019f)*inside(sz,.25f,.56f),line(sz,.248f,.019f)*inside(sx,.25f,.56f));
            paint(m,rgb(0x82959c));
        }
        if(side<.87f){
            float m=inside(z+side*.82f,2.1f,2.27f)+inside(z+side*.82f,2.6f,2.77f);
            paint(m*inside(side,0,.82f),rgb(0x8a9ca6));
        }
        float seamDark=1.f-smooth(.071f,.0f,sz)*.56f;
        int off=int(u*n)+int(v*n)*n;h[off]=height;rough[off]=rg;
        return color*seamDark;
    });
    auto get=[&](int x,int y){return h[(y&(n-1))*n+(x&(n-1))];};
    for(int y=0;y<n;y++)for(int x=0;x<n;x++){
        V3 q=norm({(get(x-1,y)-get(x+1,y))*11.f,(get(x,y-1)-get(x,y+1))*11.f,1});
        detail.at(x,y)=toPixel({.5f+.5f*q.x,.5f+.5f*q.y,rough[y*n+x]});
    }
    save(im,"deck.png");save(detail,"deck_detail.png");
}
void stone(){
    Image im(1536,1536);
    scan(im,[](float u,float v,Rand& r){
        float slope=fb(u,v,4,5,.53f);
        float z=v+.115f*slope;
        float k=fb(u,z,16,6,.6f);
        float stratum=fb(z,u,16,5,.55f,5);
        float detail=fb(u+.62f,v,64,6,.59f);
        float crack=1.f-smooth(0,.03f,std::abs(k+slope*.26f));
        float scalar=.82f+.28f*slope+.38f*k+.29f*stratum+.25f*detail+.11f*r.f(-1,1);
        V3 tint=mix({.49f,.53f,.55f},{.74f,.642f,.498f},smooth(-.4f,.5f,stratum+slope));
        return tint*(scalar-.156f*crack);
    });
    save(im,"cliff.png");
    Image metal(1024,1024);
    scan(metal,[](float u,float v,Rand& r){
        float a=fb(u,v,4,6),b=fb(u,v,64,4);
        float x=u*8,y=v*8;
        int nx=int(x),ny=int(y);
        float tone=field.value(nx,ny);
        float scale=tone>.36f?.5f:1.f;
        float edge=std::min(seam(x,1.f),seam(y,scale));
        float shade=.765f+.08f*tone+.086f*a+.037f*b+.022f*r.f(-1,1);
        if(edge<.019f)shade*=.31f;
        else if(edge<.034f)shade*=1.17f;
        float xx=wrap(x,1.f),yy=wrap(y,scale);
        if(xx>.08f&&xx<.43f&&yy>.09f&&yy<.28f&&tone<-.51f)shade*=.47f+.33f*std::sin(yy*183);
        if(seam(x+.058f,1.f)<.014f&&seam(y+.064f,scale)<.019f)shade*=.38f;
        return V3(shade,shade*.996f,shade*1.02f);
    });
    save(metal,"alloy.png");
}
}
int main(int argc,char**argv){
    output=argc>1?argv[1]:"Resources/Maps";
    if(argc<3||std::string(argv[2])=="noise")noise();
    if(argc<3||std::string(argv[2])=="deck")deck();
    if(argc<3||std::string(argv[2])=="stone")stone();
}
