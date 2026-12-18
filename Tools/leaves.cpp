#include "Image.hpp"
#include "Noise.hpp"
using namespace tide;
namespace {
constexpr int N=512;
Image art(N,N);
Rand seed(13204);
void blade(V2 pos,V2 direction,float radius,float width,float tint,float health){
    V2 side{-direction.y,direction.x};
    int cap=int(radius+2);
    for(int y=-cap;y<=cap;++y)for(int x=-cap;x<=cap;++x){
        int sx=int(pos.x+x),sy=int(pos.y+y);
        if(sx<0||sx>=N||sy<0||sy>=N)continue;
        V2 v=V2(sx+.5f,sy+.5f)-pos;
        float t=dot(v,direction)/radius,k=dot(v,side)/width;
        float edge=(1-std::abs(t)*.64f-t*t*.36f)-std::abs(k);
        if(edge<-.1f)continue;
        float a=sat((edge+.11f)*4.8f);
        float fold=1.f+.135f*std::sin(k*4.6f)+.041f*t;
        V3 col=V3(.96f,clamp(tint*fold,0.f,1.f),health)*a;
        auto& p=art.at(sx,sy);V3 base=V3(p.r,p.g,p.b)/255.f;
        p=toPixel(vmax(mix(base,col,a),V3(base.x*.989f,0,0)));
    }
}
void branch(V2 start,float angle,float scale,int order,float tone){
    V2 d=unit(angle);
    V2 tip=start+d*scale;
    V2 mid=mix(start,tip,.5f);
    blade(mid,d,scale*.61f,std::max(1.f,scale*.025f),.165f,.24f);
    if(order){
        for(int i=0;i<4;++i){
            float t=.37f+.2f*i;
            V2 foot=mix(start,tip,t);
            float bend=(i%2==1?-1:1)*seed.f(.41f,1.44f);
            branch(foot,angle+bend,scale*seed.f(.42f,.87f),order-1,tone*seed.f(.82f,1.14f));
        }
    }else for(int i=0;i<12;++i){
        float t=seed.f(.04f,1.14f);
        V2 loc=mix(start,tip,t);
        float a=angle+seed.f(.15f,1.53f)*seed.side();
        float length=seed.f(4.4f,10.27f);
        V2 b=unit(a);
        blade(loc+b*(length*.65f),b,length,seed.f(.25f,.57f)*length,tone*(.59f+.38f*t)*seed.f(.58f,1.47f),seed.f(.12f,.93f));
    }
}
}
int main(){
    for(int i=0;i<21;++i){
        float a=(i+seed.f(-.35f,.35f))*tau/21;
        branch({N*.5f,N*.5f},a,seed.f(62.f,126.f),3,seed.f(.41f,.84f));
    }
    for(int y=0;y<N;y++)for(int x=0;x<N;x++){
        auto& p=art.at(x,y);float d=len(V2(x+.5f,y+.5f)-V2(N*.5f,N*.5f))/(N*.5f);
        p.r=byte(p.r*(1.f/255.f)*smooth(.995f,.834f,d));
    }
    return art.save("Resources/Maps/leaves.png")?0:1;
}
