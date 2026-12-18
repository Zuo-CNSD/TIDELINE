#include "World.hpp"
namespace tide {
namespace {
V3 on(const Frame& f,int side,float inward,float height,float forward=0){
    return f.at(side*(f.half-inward),height,forward);
}
}
SetBuilder::SetBuilder(const Track& t,SetDesign& dst):track(t),data(dst),m(dst.mesh),id(t.id),rng(638+2591*t.id),noise(311+t.id),
    night(id==2),ice(id==3),
    shell(night?0x8795a2:0xe4e8e4,.36f,.34f,Cladding,.038f),
    pale(night?0xa9b1c1:0xdce1df,.42f,.26f),
    metal(0x465569,.42f,.54f,Cladding,.072f),rubber(0x172234,.57f,.38f),
    accent(std::array<uint32_t,4>{0xf0431d,0xf57423,0xe34087,0xff602c}[id],.35f,.43f),
    shine(lamp(std::array<uint32_t,4>{0x37e6ff,0xffcc5c,0x3ed4ff,0x7dfff1}[id],night?4.8f:3.2f)),
    safety(lamp(night?0xff3279:0xff5a19,night?4.6f:2.85f)){}
void SetBuilder::build(const std::string& root,std::atomic<int>* progress){
    data.course=id;data.mid=track.bounds.mid();data.extent=.5f*len(track.bounds.span())+210.f;
    auto report=[&](int p){if(progress)progress->store(p);};
    report(1);
    if(!root.empty()&&!data.sky.load(root+"/Maps/sky"+std::to_string(id)+".png"))throw std::runtime_error("Missing environment map.");
    report(12);
    m.reserve(int(track.length*140),int(track.length*230));
    ribbon();borders();m.close();data.pieceSizes[0]=int(m.vertices.size());
    report(28);pitLine();energyStrips();
    int n=0;
    for(auto z:track.features){
        float a=track.length*z.a,b=track.length*z.b;
        switch(z.type){
            case Section::Bridge:bridge(a,b,n++);break;
            case Section::Tube:covered(a,b,true);break;
            case Section::Canopy:covered(a,b,false);break;
            case Section::Hoops:hoops(a,b);break;
            default:break;
        }
    }
    for(int i=1;i<3;i++)gateway(track.length*i/3.f,i);
    m.close();data.pieceSizes[1]=int(m.vertices.size());
    report(45);horizon();terrain();coast();m.close();data.pieceSizes[2]=int(m.vertices.size());
    report(73);urban();outposts();m.close();data.pieceSizes[3]=int(m.vertices.size());
    report(94);
}
void SetBuilder::ribbon(){
    int segments=int(std::ceil(track.length/3.4f));
    int repeats=int(std::round(track.length/32.f));
    const Material deck(0xffffff,.58,.05,Deck);
    const Material outer(0x727e8c,.47,.34f,Cladding,.072);
    for(int first=0;first<segments;first+=32){
        int last=std::min(segments,first+32);
        // Sharing the vertices of each longitudinal strip keeps the bank smooth.
        auto band=[&](int side,float ax,float ay,float bx,float by,float nx,float ny,Material mat,int road=0){
            for(int i=first;i<=last;++i){
                float t=i/float(segments),v=t*repeats;
                auto f=track.at(track.length*t);
                V3 a=road?f.at(-f.half,ay):on(f,side,ax,ay);
                V3 b=road?f.at(f.half,by):on(f,side,bx,by);
                V3 n=norm(f.right*(nx*side)+f.up*ny);
                auto k=m.point(a,n,mat,{0,v});m.point(b,n,mat,{1,v});
                if(i>first)m.face(k-2,k-1,k+1,k);
            }
        };
        // A transverse grid also behaves well where the camera cuts through the road frustum.
        auto sheet=[&](int lateralSteps,float h,Material mat,float dir){
            for(int i=first;i<=last;i++){
                float frac=float(i)/segments;
                Frame f=track.at(track.length*frac);
                for(int j=0;j<=lateralSteps;j++){
                    float u=j/float(lateralSteps);
                    uint32_t k=m.point(f.at((u*2-1)*f.half,h),f.up*dir,mat,{u,frac*repeats});
                    if(i>first&&j>0)m.face(k-lateralSteps-2,k-lateralSteps-1,k,k-1);
                }
            }
        };
        sheet(10,0,deck,1);
        sheet(4,-1.65f,metal,-1);
        for(int side:{-1,1}){
            band(side,.13f,-.12f,-.36f,.74f,-.88f,.44f,outer);
            band(side,-.36f,.74f,-.36f,1.f,-1,0,rubber);
            band(side,-.36f,1.f,-.55f,1.36f,-.8f,.47f,pale);
            band(side,-.55f,1.36f,-1.15f,1.36f,0,1,metal);
            band(side,-1.15f,1.36f,-1.15f,-.58f,1,0,outer);
            band(side,-1.15f,-.58f,.04f,-1.66f,.72f,-.64f,rubber);
            band(side,-.34f,.78f,-.34f,.90f,-1,0,night&&side>0?safety:shine);
        }
        m.close(3100);
    }
    // Concrete piers bear the road. Steel outriggers split below the deck.
    int posts=int(track.length/77);
    for(int i=0;i<posts;i++){
        float s=track.length*(i+.44f)/posts;Frame f=track.at(s);
        V3 floor=V3(f.pos.xz(),-2.4f);
        float h=f.pos.y;
        auto cap=f.pos-Y*3.3f;
        if(h>24){
            m.cylinder(floor,cap,3.95f,2.54f,metal,8);
            for(float dh=6;dh<h-6.f;dh+=19.f){
                m.cylinder(floor+Y*dh,floor+Y*(dh+.93f),3.65f,3.65f,accent,8);
            }
        }else m.cylinder(floor,cap,5.4f,3.f,shell,10);
        m.cylinder(floor,floor+Y*4.6f,6.f,5.8f,metal,10);
        m.cylinder(floor+Y*4.6f,floor+Y*5.f,5.85f,5.86f,accent,10);
        for(int side:{-1,1}){
            m.bar(cap-Y*std::min(7.f,h*.42f),on(f,side,3.f,-2.52f),2.7f,2.12f,shell,f.up);
        }
        m.block(f.at(0,-2.27f),f.right*(f.half-.32f),f.up*.71f,f.fwd*1.79f,metal);
        m.close(1690);
    }
}
void SetBuilder::ad(V3 center,V3 right,V3 top,int label,float power){
    auto ink=Material(0xffffff,.48f,.075f,Board,float(label),power);
    m.billboard(center,right,top,ink);
}
void SetBuilder::borders(){
    for(float s=0;s<track.length;s+=11.8f){
        Frame f=track.at(s);
        float k=track.curve(s+10.f);
        int ix=int(s/11.8f+.51f);bool hard=std::abs(k)>.00355f;
        for(int d:{-1,1}){
            bool outside=d*k<0&&hard;
            V3 rc=f.right*float(d);
            V3 p=on(f,d,-.78f,1.36f);
            m.block(p+f.up*.063f,rc*.355f,f.up*.074f,f.fwd*(outside?3.8f:2.35f),outside?accent:pale);
            if(outside){
                V3 back=p+rc*1.6f+f.up*.92f;
                m.bar(p-f.up*.96f,back+f.up*.62f,.33f,.52f,metal);
                V3 along=norm(f.fwd-rc*.29f);
                V3 aim=norm(-rc-f.fwd*.29f);
                m.block(back,along*5.1f,aim*.23f,f.up*.98f,rubber);
                V3 face=back+aim*.242f;
                m.billboard(face,along*(d<0?4.95f:-4.95f),f.up*.82f,
                    Material(std::abs(k)>.0063f?0xff6126:0xffcb4e,.52,.03,Indicator,d>0?-5:5,night?2.55:1.62));
                m.bar(back-along*5.f+f.up,back+along*5.f+f.up,.163f,.084f,safety,f.up);
            }else if(ix%4==2&&!track.in(s,Section::Tube)){
                m.bar(p-rc*.31f,p+rc*.62f+f.up*1.8f,.21f,.28f,metal,f.fwd);
                m.bar(p+rc*.54f+f.up*1.59f,p+rc*.72f+f.up*1.97f,.23f,.31f,shine,f.fwd);
            }
        }
        if(ix%8==7)m.close(492.f,false,false);
    }
    m.close(492.f,false,false);
    // Approach markers and open-sided lamp masts alternate along the service lane.
    for(float s=56.f;s<track.length;s+=54.f){
        if(track.in(s,Section::Tube,14)||track.in(s,Section::Canopy,15)||track.in(s,Section::Hoops,20))continue;
        Frame f=track.at(s);
        int d=(int(s/54.f)%2)?1:-1;
        if(std::abs(f.k)>.003)d=f.k>0?1:-1;
        V3 rc=f.right*float(d);V3 foot=on(f,d,-.91f,-1.04f);
        float ht=night?13.2f:10.45f;
        V3 shoulder=foot+f.up*(ht-2.21f)+rc*1.25f;
        V3 head=foot+f.up*ht-rc*2.83f;
        m.bar(foot,shoulder,.42,.48,metal,f.fwd);
        m.bar(shoulder,head,.45,.46,pale,f.fwd);
        m.bar(foot,foot+f.up*3.75f+rc*.58f,.76,.7,rubber,f.fwd);
        m.bar(shoulder+rc*.23f,shoulder+rc*.14f-f.up*1.21f,.49f,.37f,accent,f.fwd);
        m.bar(head+rc*.38f,head-rc*2.6f,.86f,.39f,rubber,f.up);
        m.bar(head+rc*.26f-f.up*.205f,head-rc*2.49f-f.up*.205f,.66f,.12f,lamp(night?0x89eaff:0xfff5d3,night?7:2.2),f.up);
        m.close(880.f,true,false);
    }
    for(auto& turn:track.turns){
        if(std::abs(turn.strength)<.004f)continue;
        int side=turn.strength>0?-1:1;
        for(int j=0;j<3;++j){
            float s=turn.s-90.f-50.f*j;Frame f=track.at(s);V3 root=on(f,side,-.86f,1.2f);
            V3 p=root+f.up*3.2f+f.right*float(side);
            m.bar(root,p,.31,.29,metal,f.fwd);
            m.block(p,f.right*1.84f,f.up*.975f,f.fwd*.192f,rubber);
            ad(p-f.fwd*.207f,f.right*1.73f,f.up*.89f,24+j,night?1.84f:.59f);
            m.close(542.f,false,false);
        }
    }
}
void SetBuilder::gateway(float s,int number){
    const Frame f=track.at(s);float half=f.half;float h=number==0?13.7f:13.6f;
    auto frame=m.transform(f.matrix());
    bool major=number==0;
    for(int d:{-1,1}){
        float x=d*(half+1.f);
        m.bar({x,-1.8f,0},{x+d*2.1f,6,0},1.42f,2.7f,metal,Z);
        m.bar({x+d*2.1f,6,0},{x-d*1.1f,h+.52f,0},1.28f,2.9f,shell,Z);
        m.bar({x-.68f*d,.65f,1.35f},{x+d*1.68f,5.94f,1.35f},.28f,.32f,safety);
        m.bar({x+1.6f*d,6,1.38f},{x-1.33f*d,h+.17f,1.38f},.36f,.28f,shine);
        m.box({x,1.47f,0},{2.25f,3.77f,3.75f},rubber);
        m.box({x,3.26f,0},{2.32f,.36f,3.84f},accent);
        if(major){
            m.box({x,14.1f,0},{1.26f,4.65f,1.5f},shell);
            m.box({x,16.48f,0},{1.31f,.23f,1.57f},safety);
            m.pipe({x,16,0},{x,19,0},.085f,rubber,5);
        }
    }
    m.box({0,h-.61f,0},{half*2+1.4f,2.83f,2.84f},rubber);
    m.box({0,h+.83f,0},{half*2+1.56f,.38f,2.91f},shell);
    m.box({0,h-2.071f,0},{half*2-.39f,.11f,2.88f},shine);
    ad({0,h-.55f,1.45f},X*(major?10.63f:8.7f),Y*1.21f,major?0:13+number,night?1.68f:.83f);
    for(int side:{-1,1}){
        float x=side*(half-3.45f);
        ad({x,h-.55f,1.46f},X*3.25f,Y*1.16f,major?4+id:1,.85f);
        for(int j=0;j<4;j++)m.box({(6.8f+.82f*j)*side,h-2.45f,0},{.39f,.59f,.67f},lamp(0xb9fff3,3.2f));
    }
    m.close(1390.f,true,true);
}
void SetBuilder::pitLine(){
    gateway(0,0);
    Frame f=track.at(0);
    m.billboard(f.at(0,.055f),f.right*14.f,f.fwd*1.158f,Material(0xfcf8ed,.57f,.02f,Grid,32));
    for(int i=0;i<grid;i++){
        float s=-float(i/2)*14.f-(i%2?3.f:0.f);auto a=track.at(s);
        float x=i%2?4.65f:-4.65f;
        for(int d:{-1,1}){
            for(int z:{-1,1}){
                auto q=a.at(x+d*3.2f,.055f,z*4.35f);
                m.billboard(q-d*a.right*.68f,a.right*.68f,a.fwd*.072f,pale);
                m.billboard(q-z*a.fwd*1.06f,a.right*.071f,a.fwd*1.06f,pale);
            }
        }
    }
    m.close(370.f,false,false);
}
void SetBuilder::energyStrips(){
    for(const Pad& p:track.pads){
        for(int j=0;j<6;j++){
            float s=p.s-13.f+j*4.f;
            Frame a=track.at(s),b=track.at(s+4.f);
            float w=p.half;
            auto stripe=Material(p.jump?0xff982b:0x20eafa,.22f,.19f,PadStripe,p.jump?1.f:0.f,1);
            m.quad(a.at(p.x-w,.078f),a.at(p.x+w,.078f),b.at(p.x+w,.078f),b.at(p.x-w,.078f),stripe,a.up,{1,1.f/6.f},{0,j/6.f});
            for(int d:{-1,1}){
                m.quad(a.at(p.x+d*(w+.12f),.073f),a.at(p.x+d*(w+.33f),.073f),b.at(p.x+d*(w+.33f),.073f),b.at(p.x+d*(w+.12f),.073f),p.jump?safety:shine,a.up);
            }
        }
        if(p.jump){
            auto f=track.at(p.s);
            for(int d:{-1,1}){
                V3 root=on(f,d,-.52f,.73f);
                m.bar(root,root+f.up*6.6f,.52f,.77f,accent);
                m.bar(root+f.up*.25f-f.fwd*.42f,root+f.up*6.66f-f.fwd*.42f,.23f,.24f,lamp(0xffc637,4));
            }
        }
        m.close(555.f,false,false);
    }
}
} // namespace tide
