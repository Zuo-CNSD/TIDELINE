#include "Ship.hpp"
namespace tide {
// Canopy, forward fairings and instrument console. Model-space depth is in
// metres. The view mount scales the two lateral axes to the current lens.
Mesh cockpitShell(int hull,int paint){
    Mesh m;m.reserve(8200,17000);
    auto& livery=paints[paint];
    Material dark(0x171f2a,.38f,.46f,Carbon),rubber(0x070d13,.86f,.06f);
    Material tube(0x303f54,.34f,.69f,Steel),alloy(0x8c9aaa,.286f,.81f,Steel);
    Material rim(0x8095aa,.22f,.48f),glass(0x05101d,.19f,.72f,Window);
    Material paintcoat(livery.primary,.29f,.41f,Enamel),stripe(livery.secondary,.36f,.4f,Enamel);
    Material light=lamp(livery.glow,2.23f),cold=lamp(0x60ffdc,1.84f),orange=lamp(0xff5117,1.86f);
    auto point=[](float x,float y,float d){return V3(x*d,y*d,-d);};
    for(int side:{-1,1}){
        float s=side;
        auto pos=[&](float x,float y,float d){return point(s*x,y,d);};
        auto panel=[&](V3 a,V3 b,V3 c,V3 d,Material mat){
            V3 n=norm(cross(b-a,d-a));if(dot(n,a)>0)n=-n;
            m.quad(a,b,c,d,mat,n);
        };
        // Exposed, tapered sides of the nose visible through the windscreen.
        float neck=hull==3?.55f:hull==2?.495f:hull==1?.63f:.57f;
        V3 tip=pos(neck,.026f-.411f,2.22f),tipOut=pos(neck+.092f,-.392f,2.16f);
        V3 mid=pos(.692f,-.544f,1.66f),a=pos(.416f,-.912f,1.21f);
        V3 b=pos(1.127f,-.781f,1.03f);
        panel(tip,tipOut,b,a,paintcoat);
        panel(tip-Y*.031f,a-Y*.04f,mid-Y*.046f,tipOut-Y*.03f,paintcoat.shade(.95f));
        panel(pos(neck-.041f,-.434f,2.17f),tip,a,pos(.332f,-.85f,1.09f),tube);
        panel(tipOut,pos(neck+.151f,-.434f,2.13f),pos(1.19f,-.801f,1.13f),b,stripe);
        m.bar(tip+Y*.006f,a+Y*.009f,.024f,.01f,stripe);
        m.bar(tip+Y*.012f,mix(tip,a,.61f)+Y*.014f,.005f,.004f,light);
        m.pipe(tip-Y*.007f,tipOut-Y*.007f,.009f,rubber,8);
        // Each canopy upright is a bent extrusion with trim and a gasket.
        V3 prev{},last{};
        for(int i=0;i<=13;++i){
            float u=i/13.f;
            float x=lerp(.595f,1.026f,u)+std::sin(u*pi)*.084f;
            float y=1.2f-1.89f*u;
            V3 p=pos(x,y,.56f+.307f*std::sin(u*pi*.73f));
            V3 cap=p+X*(s*.0093f)+Z*.018f;
            if(i){
                m.bar(prev,p,.034f,.041f,dark,Z);
                m.pipe(prev-X*(s*.016f),p-X*(s*.016f),.005f,tube,6);
                m.pipe(last,cap,.0043f,alloy,6);
                if(i>2&&i<8)m.pipe(last-X*(s*.013f),cap-X*(s*.013f),.0016f,light,5);
                if(i==4||i==10)m.pipe(mix(last,cap,.31f),mix(last,cap,.59f),.007f,rubber,7);
            }
            prev=p;last=cap;
        }
        // Interior sills and carbon fibre dashboard sections.
        V3 p=pos(0,-.789f,.78f);
        V3 q=pos(.293f,-.749f,.825f);
        V3 r=pos(.64f,-.52f,.866f);
        V3 t=pos(1.17f,-.474f,.779f);
        V3 q1=pos(.267f,-.883f,.577f),r1=pos(.658f,-.662f,.58f),t1=pos(1.17f,-.578f,.58f);
        panel(p,q,q1,pos(0,-.936f,.575f),tube);
        panel(q,r,r1,q1,dark);panel(r,t,t1,r1,tube);
        panel(q1,r1,pos(.68f,-1.29f,.53f),pos(.218f,-1.3f,.532f),rubber);
        panel(r1,t1,pos(1.23f,-1.36f,.524f),pos(.68f,-1.29f,.53f),dark);
        m.bar(p,q,.016f,.012f,rubber);
        m.bar(q,r,.012f,.017f,rim);
        m.bar(r,t,.016f,.018f,tube);
        m.bar(q1,r1,.015f,.017f,alloy);
        m.bar(r1,t1,.015f,.017f,dark);
        m.pipe(q1+Y*.0083f,r1+Y*.0083f,.00187f,light,6);
        m.pipe(r1+Y*.0083f,t1+Y*.0083f,.00187f,light,6);
        for(int k=0;k<14;k++){
            float u=.035f+.067f*k;
            V3 l=mix(q,q1,.41f),z=mix(r,r1,.41f);
            V3 start=mix(l,z,u)+Y*.002f,end=mix(q1,r1,u)+Y*.005f;
            m.bar(start,end,.008f,.0052f,k==0||k==13?tube:rubber);
        }
        for(int k=0;k<4;k++){
            V3 lug=mix(r,t,.094f+k*.243f)+Y*.006f;
            m.cylinder(lug,lug+Y*.014f,.011f,.01f,alloy,6);
            m.disk(lug+Y*.0144f,X*.0054f,Z*.0054f,rubber,6);
        }
        // Hand grips and wing-shaped readout fascia.
        V3 hub=pos(.268f,-1.03f,.455f),wing=pos(.417f,-.836f,.504f);
        m.cylinder(hub,wing,.038f,.025f,tube,12);
        m.cylinder(mix(hub,wing,.49f),wing,.034f,.031f,dark,14);
        m.pipe(mix(hub,wing,.84f),mix(hub,wing,.90f),.033f,light,14);
        m.pipe(wing,wing+Y*.006f,.024f,alloy,12);
        m.cylinder(wing,wing+Z*.022f,.019f,.015f,rubber,14);
        m.disk(wing+Z*.0221f,X*.009f,Y*.009f,s>0?cold:orange,17);
        for(int j=0;j<3;j++){
            V3 pt=pos(.296f+j*.023f,-.94f-j*.021f,.522f);
            m.box(pt,{.0074f,.0093f,.005f},j==2?orange:tube);
        }
        m.bar(pos(0,-.764f,.542f),pos(.22f,-.764f,.542f),.043f,.019f,tube);
        m.bar(pos(.22f,-.764f,.542f),pos(.308f,-.963f,.543f),.042f,.021f,dark);
        m.bar(pos(.22f,-.764f,.519f),pos(.302f,-.963f,.52f),.009f,.005f,alloy);
        panel(pos(0,-.764f,.538f),pos(.219f,-.764f,.538f),pos(.356f,-1.096f,.538f),pos(0,-1.096f,.538f),dark);
        panel(pos(0,-.79f,.535f),pos(.194f,-.79f,.535f),pos(.29f,-1.091f,.535f),pos(0,-1.09f,.535f),glass);
        m.bar(pos(0,-.75f,.532f),pos(.207f,-.75f,.532f),.007f,.004f,light);
    }
    m.close();return m;
}
} // namespace tide
