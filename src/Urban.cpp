#include "World.hpp"
namespace tide {
void SetBuilder::tower(V3 pos,float width,float length,float height,float angle,int type){
    float w=width*.5f,l=length*.5f,h=height;
    auto place=m.transform(M4::translate(pos)*M4::rot(Y,angle));
    int seed=rng.n(170)+2;
    bool main=h>145;
    float radius=std::max(w,l);
    auto skin=Material(mix(rgb(night?0x1c233c:0x4d718d),rgb(night?0x52637e:0xa3c8cc),rng.f()),.33f,.36f,type%2?Windows:GlassTower,seed);
    auto lit=lamp(std::array<uint32_t,6>{0x5bd1ff,0xff637e,0x52ffd8,0xf5e6af,0xfb6238,0x9e75ff}[seed%6],night?4.8f:1.55f);
    Material trim=(seed%4==0?shell:metal);
    if(ice){lit=shine;trim=shell;}
    if(type==0||type==2){
        float corner=std::min(w,l)*.28f;
        V3 points[]={{-w+corner,0,l},{w-corner,0,l},{w,0,l-corner},{w,0,-l+corner},{w-corner,0,-l},{-w+corner,0,-l},{-w,0,-l+corner},{-w,0,l-corner}};
        for(int i=0;i<8;i++){
            V3 a=points[i],b=points[(i+1)%8];
            V3 c=b+Y*h,d=a+Y*h;
            V3 n=norm(cross(b-a,Y));
            m.quad(a,b,c,d,(i%2&&type==0)?trim:skin,n,{len(b-a),h});
            m.tri(Y*h,c,d,metal,Y);
            if(i%2==1&&main){
                m.bar(a,d,1.52f,1.66f,trim,n);
                if(type==2)m.bar(a+n*.75f+Y*(h*.081f),d+n*.75f,.84f,.62f,lit,n);
            }
            m.bar(c,d,1.52f,2.4f,trim,Y);
            if(type==2||night)m.bar(c+n*.9f-Y*2.5f,d+n*.9f-Y*2.5f,.5f,.82f,lit,Y);
        }
    }else{
        auto layer=[&](float bottom,float top,float x,float z,V3 offset){
            for(int d:{-1,1}){
                V3 a=offset+V3(-x*d,bottom,z*d),b=offset+V3(x*d,bottom,z*d);
                V3 c=offset+V3(x*d,bottom,-z*d);
                m.quad(a,b,b+Y*(top-bottom),a+Y*(top-bottom),skin,Z*d,{2*x,top-bottom});
                m.quad(b,c,c+Y*(top-bottom),b+Y*(top-bottom),skin,X*d,{2*z,top-bottom});
                if(main)m.bar(a,a+Y*(top-bottom),1.67f,1.52f,trim,Z);
                if(main)m.bar(b,b+Y*(top-bottom),1.44f,1.23f,trim,Z);
                if(type==3)m.bar(a+X*(d*2.1f),a+X*(d*2.1f)+Y*(top-bottom),1.5f,1.04f,lit,Z);
            }
            m.box(offset+Y*top,{2*x+1.95f,2.88f,2*z+1.95f},trim);
            if(main||night)m.box(offset+Y*(top-1.96f),{2*x+.79f,1.05f,2*z+.79f},lit);
        };
        if(type==3){
            layer(0,h*.62f,w,l,{});layer(h*.62f,h*.846f,w*.86f,l*.85f,{});layer(h*.846f,h,w*.61f,l*.63f,{});
        }else layer(0,h,w,l,{});
        if(type==1&&h>91){
            int count=clamp(int(h/25),3,12);
            for(int i=1;i<count;i++){
                float y=h*i/count;
                m.box({0,y,0},{width+1.22f,1.13f,length+1.22f},i%3==2?lit:metal);
            }
        }
    }
    m.box({0,h+2.f,0},{w*.93f,5.f,l*.88f},metal);
    if(main&&type!=0){
        m.cylinder(Y*h,Y*(h+radius*.91f),2.64f,.71f,metal,7);
        m.pipe(Y*(h+radius*.91f),Y*(h+radius*1.48f),.23f,pale,5);
        m.orb(Y*(h+radius*1.48f),V3(.78f),safety,7,4);
    }
    if(main&&type==0){
        V3 center={0,h*.71f,l+.35f};
        m.block(center+Z*.07f,X*(w*.62f),Y*(h*.158f),Z*.78f,rubber);
        ad(center+Z*.86f,Y*(h*.155f),-X*(w*.55f),8+seed%6,night?2.61f:.62f);
    }
    if(pos.y<1.f){
        m.box({0,2.3f,0},{width*1.24f,5.4f,length*1.24f},metal);
        m.box({0,5.12f,0},{width*1.21f,.73f,length*1.21f},accent);
    }
    m.close(main?4120.f:2440.f,true,true);
}
void SetBuilder::urban(){
    // Low blocks give way to tall, narrow spires away from the racing line.
    auto group=[&](V2 pos,int count,float size,float h,float theta){
        for(int i=0;i<count;i++){
            int col=i%5,row=i/5;V2 cell{(col-2)*size,(row-2)*size};
            V2 p=pos+V2(cell.x*std::cos(theta)+cell.y*std::sin(theta),-cell.x*std::sin(theta)+cell.y*std::cos(theta));
            float w=rng.f(.48f,.82f)*size,l=rng.f(.44f,.82f)*size;
            float dis=track.clearance(p,392);
            if(dis<53+std::max(w,l)*.75f)continue;
            float elevation=h*(.29f+std::pow(rng.f(),1.72f)*1.05f)*lerp(.48f,1.f,smooth(62,320,dis));
            if(i==12)elevation=h*1.55f;
            tower(V3(p,-1.25f),w,l,elevation,theta,rng.n(4));
        }
    };
    if(id==0){
        group({811,-583},14,54,119,.4f);
        group({-519,73},15,53,138,-.64f);
        group({980,569},18,54,152,.5f);
        group({1820,-596},10,49,110,-.48f);
    }else if(id==1){
        group({419,-706},25,92,338,.44f);
        group({280,-1925},20,75,352,.07f);
        group({1641,-1132},25,72,274,.72f);
        group({-547,-240},24,83,244,-.39f);
        group({897,658},19,91,165,-.18f);
        group({436,104},21,76,220,-.36f);
        for(int i=0;i<6;i++)group(track.bounds.mid().xz()+unit(i*tau/6.f)*1675.f,20,87,391,.21f);
    }else if(id==2){
        for(int iz=0;iz<5;iz++)for(int ix=0;ix<5;ix++){
            if((iz==3&&ix==1)||(iz==1&&ix==4))continue;
            group({-576+542.f*ix,-1780.f+iz*525.f},21+rng.n(5),rng.f(72,99),rng.f(200,451),rng.f(-.18,.23));
        }
        for(int i=0;i<7;i++)group(track.bounds.mid().xz()+unit(i*tau/7.f)*1875.f,18,108,545,.46f);
    }else{
        group({446,-1346},11,48,96,.4f);
        group({-436,-203},7,57,111,-.4f);
        group({1515,-942},7,74,141,.25f);
    }
}
void SetBuilder::outposts(){
    // Pit terraces, navigation lights and timing boards.
    for(int d:{-1,1}){
        if(d>0&&id==0)continue;
        Frame f=track.at(0.f);
        auto scope=m.transform(f.matrix());
        float x=d*38.5f;
        m.box({x,-4.4f,6},{24.4f,7.5f,178.f},metal);
        m.box({x,-1.2f,6},{26.1f,1.15f,179.5f},pale);
        m.box({x,2.64f,6},{22.17f,6.12f,174},rubber);
        for(int i=0;i<14;i++){
            float z=-72.f+i*12.1f;
            m.box({x-10.13f*d,2.34f,z},{4.4f,5.8f,11.46f},Material(0x526677,.23f,.5f,Cladding,.044f));
            m.box({x-12.36f*d,4.88f,z},{.22f,.265f,9.57f},i%2==0?shine:safety);
            m.box({x-8.63f*d,9.14f,z},{4.3f,6.13f,11.47f},Material(0x324151,.18f,.64f,Window));
            m.box({x-10.86f*d,9.14f,z-5.74f},{.84f,6.61f,.64f},shell);
            if(i%2==0){
                m.pipe({x,14.32f,z},{x,22.21f,z},.12f,metal,6);
                m.billboard({x,20.65f,z+1.73f},Z*1.71f,Y*1.45f,(i%4)?accent:pale);
            }
        }
        m.box({x,6.15f,6},{26.63f,.8f,177},shell);
        m.box({x-13.41f*d,6.41f,6},{.27f,.34f,176},accent);
        m.box({x,12.76f,6},{29.36f,1.84f,181},shell);
        m.box({x-14.73f*d,12.76f,6},{.21f,.47f,181},shine);
        for(int j=0;j<7;j++){
            V3 p{x-14.76f*d,10.54f,-69+j*24.f};
            m.box(p,{.26f,3.12f,23.87f},rubber);
            ad(p-X*(.15f*d),Z*(11.3f*d),Y*1.45f,8+(j+id)%6,night?2.16:.49f);
        }
        m.close(1260,true,true);
    }
    int signs=0;
    for(float s=154;s<track.length-113;s+=rng.f(149,225)){
        if(track.in(s,Section::Tube,23)||track.in(s,Section::Canopy,26)||track.in(s,Section::Hoops,26)||track.in(s,Section::Bridge,20))continue;
        Frame f=track.at(s);int d=f.k<0?1:-1;
        if(std::abs(f.k)<.0014f)d=rng.side();
        V3 side=f.right*d;V3 stem=f.at(d*(f.half+7.61f),-3.28f);
        float h=rng.f(8.2,13.f);
        V3 p=stem+Y*h;
        V3 front=norm(-f.fwd*.58f-side);
        V3 x=norm(cross(Y,front));
        float w=rng.f(11,16);
        p+=side*(w*.62f);
        m.bar(f.at(d*(f.half-.76f),-1.31f),stem,1.11,1.16,metal);
        m.bar(stem,p,1.38f,1.54f,metal);
        m.block(p,x*(w+.36f),Y*3.31f,front*.74f,rubber);
        ad(p+front*.766f,x*w,Y*3.03f,8+signs%6,night?1.95f:.65f);
        m.bar(p-x*w+Y*3.37f,p+x*w+Y*3.37f,1.17f,.17f,signs%2?shine:safety);
        m.close(849,true,true);++signs;
    }
}
} // namespace tide
