#include "World.hpp"

namespace tide {
void SetBuilder::bridge(float a,float b,int n){
    bool arch=(n%2==1);
    float span=b-a;
    for(int j=0;j<2;++j){
        float s=a+span*(j?.73f:.27f);
        Frame f=track.at(s);
        float height=(arch?68.f:104.f)*(id==1?1.32f:1.f);
        const float yaw=arch?-.15f:.095f;
        V3 axis=norm(f.fwd*V3(1,0,1));
        V3 right=norm(cross(axis,Y));
        V3 apex=f.pos+Y*height+axis*(height*yaw);
        Material skin=id==1?accent:shell;
        for(int d:{-1,1}){
            float out=d*(f.half+10.6f);
            V3 foot=f.pos+right*out+Y*(f.right.y*out-1.65f);
            V3 base=V3(foot.xz(),-2.f);
            V3 crown=apex+right*d*(arch?27.5f:5.7f);
            V3 hinge=foot+right*d*(arch?10.f:5.f)+Y*14;
            m.cylinder(base,foot+Y*2.3f,7.9f,5.7f,metal,10);
            m.cylinder(base+Y*1.45f,base+Y*4.1f,11.f,10.3f,shell,12);
            m.bar(foot,hinge,6.2f,6.9f,skin,axis);
            m.bar(foot+Y*(-3.18f),f.pos-Y*4.5f,3.8f,4.1f,metal,Y);
            m.bar(hinge,crown,5.25f,6.8f,skin,axis);
            m.bar(hinge-axis*3.46f,crown-axis*3.46f,2.22f,.37f,metal,axis);
            m.bar(hinge-axis*3.68f,crown-axis*3.68f,.49f,.23f,shine,axis);
            m.bar(hinge+right*d*1.62f-axis*3.54f,crown+right*d*1.62f-axis*3.54f,.54f,.24f,accent,axis);
            m.bar(crown-Y*3.9f,crown+Y*6.8f,5.77f,7.18f,skin,axis);
            m.bar(crown+Y*3.9f,crown+Y*5.18f,5.96f,7.41f,metal,axis);
            m.bar(crown+Y*7.f,crown+Y*7.6f,5.11f,6.52f,safety,axis);
            m.pipe(crown+Y*6,crown+Y*12,.32f,rubber,6);
            m.orb(crown+Y*12,V3(.65f),safety,6,4);
            // Cable ends follow the outside edge. High anchors clear the racing line.
            for(int side:{-1,1}){
                for(int k=0;k<9;k++){
                    float travel=side*std::min(span,420.f)*(.035f+k*.0235f);
                    Frame g=track.at(s+travel);
                    V3 low=g.at(d*(g.half+5.1f),-.98f);
                    V3 high=mix(hinge,crown,.29f+.075f*k)+axis*(side*3.22f);
                    V3 bend=mix(low,high,.19f)+g.right*d*std::min(26.f,sq(travel)*std::abs(g.k)*.42f);
                    if(std::abs(travel)>33&&std::abs(g.k)>.0027f){
                        m.cylinder(high,bend,.157f,.145f,pale,5,false);
                        m.cylinder(bend,low,.145f,.21f,pale,5,false);
                    }else m.cylinder(high,low,.15f,.214f,pale,5,false);
                    m.bar(g.at(d*(g.half-.1f),-2.1f),low,.95f,1.3f,metal);
                    m.orb(low,{.61f,.72f,.62f},accent,6,4);
                }
            }
        }
        if(arch){
            m.bar(apex-right*28,apex+right*28,5.5f,4.f,skin,Y);
            m.bar(apex-right*23-Y*2.4f,apex+right*23-Y*2.4f,2.f,.68f,shine,Y);
            for(int side:{-1,1}){
                m.bar(apex+right*side*26.f-Y*21,apex+right*side*7.6f,3.5f,2.f,metal,axis);
            }
        }else{
            m.bar(apex-right*7,apex+right*7,5.61f,7.1f,metal,axis);
            m.bar(apex-Y*17-right*12.f,apex-Y*17+right*12.f,4.7f,3.f,skin,axis);
            m.ring(apex-Y*7.f-axis*4.f,right,Y,4.54f,1.23f,1.2f,shine,36);
        }
        m.close(3400.f,true,true);
    }
    for(float s=a;s<b;s+=18.f){
        auto f=track.at(s);auto g=track.at(std::min(b,s+18.4f));
        for(int d:{-1,1}){
            auto p=f.at(d*(f.half+2.21f),-2.5f);
            auto q=g.at(d*(g.half+2.21f),-2.5f);
            m.bar(p,q,1.47f,1.4f,metal,f.up);
            m.bar(p+Y*.89f,q+Y*.89f,.75f,.59f,accent,f.up);
            m.bar(p,f.at(d*(f.half-2.f),-1.39f),1.61f,1.09f,shell,f.up);
        }
    }
    m.close(1500);
}
void SetBuilder::hoops(float a,float b){
    int count=std::max(3,int((b-a)/32));
    for(int i=0;i<=count;i++){
        auto f=track.at(lerp(a,b,i/float(count)));
        V3 center=f.at(0,3.24f);float radius=f.half+6.5f;
        bool main=i==0||i==count;
        V3 x=f.right,u=f.up;
        float tilt=std::sin((i+.44f)*1.53f)*.12f;
        u=norm(f.up+f.fwd*tilt);
        if(main){
            m.ring(center,x,u,radius+1.5f,3.21f,6.55f,shell,44,-.25f,pi+.25f);
            m.ring(center-f.fwd*3.35f,x,u,radius+1.32f,.45f,.57f,accent,44,-.25f,pi+.25f);
        }else m.ring(center,x,u,radius+1.1f,1.95f,2.63f,metal,37,-.25f,pi+.25f);
        m.ring(center,x,u,radius-.09f,.65f,main?6.75f:2.83f,i%4==3?safety:shine,40,-.24f,pi+.24f);
        for(int d:{-1,1}){
            m.bar(f.at((radius+1.2f)*d,5.f),f.at((radius+1.2f)*d,-1.8f),3.9f,main?7.1f:3.7f,rubber,f.fwd);
            m.bar(f.at((radius+1.65f)*d,-1.8f),f.at((radius-9.5f)*d,-1.56f),2.8f,2.1f,shell,f.up);
        }
        m.close(1240.f,true,true);
    }
}
void SetBuilder::covered(float a,float b,bool enclosed){
    int steps=int(std::ceil((b-a)/7.2f));
    auto trim=night?safety:shine;
    auto sideLight=night?shine:safety;
    float height=enclosed?14.2f:15.8f;
    for(int i=0;i<=steps;i++){
        Frame f=track.at(lerp(a,b,i/float(steps)));
        bool end=i==0||i==steps;
        float span=f.half+2.54f;
        V3 crown=f.at(0,height);
        if(i<steps){
            Frame g=track.at(lerp(a,b,(i+1.f)/steps));
            auto at=[&](Frame& r,int side,float inset,float up){return r.at((r.half+2.54f-inset)*side,up);};
            for(int d:{-1,1}){
                auto strip=[&](float x0,float y0,float x1,float y1,Material mat,V3 n){
                    m.quad(at(f,d,x0,y0),at(g,d,x0,y0),at(g,d,x1,y1),at(f,d,x1,y1),mat,n);
                };
                if(enclosed||d==-1){
                    strip(0,-.4f,0,7.4f,metal,-f.right*float(d));
                    strip(.08f,1.76f,.08f,2.14f,trim,-f.right*float(d));
                    strip(.16f,5.3f,.16f,5.49f,sideLight,-f.right*float(d));
                    if(i%6==0){
                        auto p=at(f,d,.21f,3.85f),q=at(g,d,.21f,3.85f);
                        ad((p+q)*.5f,(q-p)*(-.46f*d),f.up*.99f,8+(i/6)%5,1.43f);
                    }
                }
                strip(0,7.4f,6.1f,height,rubber,norm(f.right*-d-f.up));
                strip(1.5f,9.4f,1.9f,9.71f,shine,norm(f.right*-d-f.up));
                if(enclosed||i%5!=3){
                    m.quad(at(f,d,5.98f,height),at(g,d,5.98f,height),g.at(0,height),crown,metal,-f.up);
                    m.quad(f.at(4.f*d,height-.21f),g.at(4.f*d,height-.21f),g.at(4.54f*d,height-.21f),f.at(4.54f*d,height-.21f),lamp(0xddefff,3.45f),-f.up);
                }
            }
        }
        if(end||i%2==0){
            float w=end?2.3f:1.1f;
            for(int d:{-1,1}){
                auto p=f.at(d*span,-1.5f);auto q=f.at(d*span,7.4f);auto r=f.at(d*(span-6.1f),height);
                m.bar(p,q,1.27f,w,shell,f.fwd);
                m.bar(q,r,1.31f,w,shell,f.fwd);
                m.bar(p+f.up*3.7f-f.right*d*.66f,q-f.up*.25f-f.right*d*.66f,.21f,w*.87f,trim,f.fwd);
                m.bar(q-f.right*d*.75f,r-f.up*.77f,.25f,w*.84f,sideLight,f.fwd);
            }
            m.bar(f.at(-span+5.73f,height),f.at(span-5.73f,height),1.41f,w,metal,f.fwd);
            if(i%4==0)m.bar(f.at(-span+6.f,height-.81f),f.at(span-6.f,height-.81f),.28f,w*.36f,trim,f.fwd);
        }
        if(end){
            m.block(crown+f.up*1.55f,f.right*(span-6.23f),f.up*1.51f,f.fwd*1.49f,shell);
            ad(crown+f.up*1.58f-f.fwd*1.51f,f.right*9.8f,f.up*1.33f,1,1.f);
        }
        if(i%11==10||i==steps)m.close(1610.f,true,true);
    }
}
} // namespace tide
