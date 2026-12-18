#include "Ship.hpp"
#include <array>
#include <span>

namespace tide {
namespace {
// Longitudinal sections of a formed panel. Dimensions are in metres.
struct Station {
    float z,x,y,w,h;
};
using Loft=std::vector<Station>;
struct Plan {
    float x,y,nose,tail,thick;
};
using Wing=std::vector<Plan>;
struct Builder {
    Airframe result;
    Mesh& m=result.mesh;
    int id,paint;
    bool detail;
    Material skin,stripe,ink,under,black,metal,polished,glass,frost,tail,light,trim;
    Builder(int type,int palette,bool near):id(type),paint(palette),detail(near){
        const auto& p=paints[paint];
        skin=Material(p.primary,.254f,.415f,Enamel,palette>=firstChapterPaint?float(1+palette-firstChapterPaint):0.f);
        stripe=Material(p.secondary,.247f,.362f,Enamel);
        ink=Material(p.mark,.287f,.28f,Enamel);
        under=Material(0x242936,.5f,.46f,Carbon);
        black=Material(0x0a101b,.53f,.34f,Carbon);
        metal=Material(0x586573,.364f,.78f,Steel);
        polished=Material(0xacc0cc,.263f,.8f,Steel);
        glass=Material(0x0b1c31,.139f,.89f,Window);
        frost=lamp(0xc4faff,4.5f);
        tail=Material(0xff3024,.29f,.44f,Heat,0,4.4f);
        light=lamp(p.glow,2.75f);
        trim=Material(0x7b6352,.45f,.6f,Steel);
        m.reserve(34000,67500);
    }
    static V3 edge(const Station& k,int i){
        constexpr V2 section[]={{-.49f,1},{.49f,1},{.839f,.765f},{1,.234f},{.981f,-.379f},{.68f,-.9f},{.40f,-1},{-.4f,-1},{-.68f,-.9f},{-.981f,-.379f},{-1,.234f},{-.839f,.765f}};
        auto q=section[i%12];return {k.x+k.w*q.x,k.y+k.h*q.y,k.z};
    }
    void shell(const Loft& l,Material mat,Material bottom,bool panels=false,bool caps=true){
        int n=int(l.size());
        uint32_t start=uint32_t(m.vertices.size());
        for(int j=0;j<n;j++){
            const Station& q=l[j];
            for(int i=0;i<12;++i){
                V3 a=edge(q,i),b=edge(q,i+1);
                V3 a0=edge(l[std::max(0,j-1)],i),b0=edge(l[std::max(0,j-1)],i+1);
                V3 a1=edge(l[std::min(j+1,n-1)],i),b1=edge(l[std::min(j+1,n-1)],i+1);
                V3 t=norm(a1-a0+b1-b0);
                V3 normal=norm(cross(t,b-a));
                V3 n1=norm(cross(t,a-edge(q,i+11))),n2=norm(cross(t,edge(q,i+2)-b));
                float bevel=(i==0?.086f:.24f);
                Material face=i>=4&&i<=8?bottom:mat;
                if(panels&&(i==3||i==9))face=under;
                if(panels&&(i==2||i==10))face=mat.shade(.91f);
                float v=q.z;
                uint32_t k=m.point(a,norm(mix(normal,n1,bevel)),face,{0,v});
                m.point(b,norm(mix(normal,n2,bevel)),face,{1,v});
                if(j)m.face(k-24,k,k+1,k-23);
            }
        }
        if(caps)for(int end:{0,1}){
            const auto& q=l[end?n-1:0];
            for(int i=0;i<12;i++){
                V3 o{q.x,q.y,q.z};
                m.tri(o,edge(q,i),edge(q,i+1),i>=4&&i<=8?bottom:mat,end?Z:-Z);
            }
        }
        (void)start;
    }
    void ribbon(const Loft& l,float offset,float width,Material mat,int face=0,float height=.0068f){
        for(size_t j=0;j<l.size();++j){
            auto point=[&](int i){return edge(l[j],i);};
            V3 a=point(face),b=point(face+1);
            V3 n=norm(cross(Z,b-a));
            V3 l1=mix(a,b,offset-width*.5f)+n*height,l2=mix(a,b,offset+width*.5f)+n*height;
            float v=1.f-j/float(l.size()-1);
            auto ix=m.point(l1,n,mat,{0,v});m.point(l2,n,mat,{1,v});
            if(j)m.face(ix-2,ix,ix+1,ix-1);
        }
    }
    void seal(const Station& q,Material mat,float width=.014f){
        if(!detail)return;
        for(int i=0;i<12;i++){
            V3 a=edge(q,i),b=edge(q,i+1);
            m.pipe(a,b,width,mat,5);
        }
    }
    void aero(const Wing& plan,int d,Material top,Material bottom,Material rim){
        for(size_t j=1;j<plan.size();j++){
            auto g=plan[j-1],h=plan[j];
            auto point=[&](Plan s,float z,float y){
                return V3(s.x*d,s.y+s.thick*y,lerp(s.nose,s.tail,z));
            };
            V3 a=point(g,0,0),b=point(h,0,0),c=point(h,1,0),q=point(g,1,0);
            V3 n=norm(cross(q-a,b-a))*float(d);
            V3 high[]={point(g,.108f,1),point(h,.108f,1),point(h,.87f,.75f),point(g,.87f,.75f)};
            V3 low[]={point(g,.117f,-.72f),point(h,.117f,-.72f),point(h,.91f,-.58f),point(g,.91f,-.58f)};
            m.quad(high[0],high[1],high[2],high[3],top,n);
            m.quad(low[0],low[1],low[2],low[3],bottom,-n);
            m.quad(a,b,high[1],high[0],rim,norm(n-.66f*Z));
            m.quad(a,b,low[1],low[0],under,norm(-n-.61f*Z));
            m.quad(q,c,high[2],high[3],rim,norm(n+.7f*Z));
            m.quad(q,c,low[2],low[3],under,norm(-n+.6f*Z));
            if(j+1==plan.size()){
                V3 w=norm(cross(n,Z))*d;
                m.tri(b,high[1],low[1],rim,w);m.tri(c,high[2],low[2],rim,w);
                m.quad(high[1],high[2],low[2],low[1],rim,w);
            }
        }
    }
    void fin(V3 root,V3 top,int d,float baseChord,float tipChord,Material face,bool split=false){
        V3 a=root,b=root+Z*baseChord,c=top+Z*tipChord,q=top;
        V3 normal=norm(cross(q-a,b-a))*d;
        float t=.044f;
        for(int i:{-1,1}){
            V3 v=normal*(t*i);
            m.quad(a+v,b+v,c+v*.51f,q+v*.51f,face,normal*i);
            V3 side=normal*(i*(t+.005f));
            V3 s=mix(a,q,.63f)+side*.73f,e=mix(b,c,.63f)+side*.73f;
            m.quad(s,e,c+side*.53f,q+side*.53f,split?skin:stripe,normal*i);
            V3 s2=mix(a,q,.51f)+side*.82f,e2=mix(b,c,.51f)+side*.82f;
            m.quad(s2,e2,e2+(c-b)*.044f,s2+(q-a)*.044f,ink,normal*i);
        }
        V3 rim=normal*t;
        m.quad(a-rim,a+rim,q+rim*.51f,q-rim*.51f,under,-Z);
        m.quad(b-rim,b+rim,c+rim*.51f,c-rim*.51f,metal,Z);
        m.quad(q-rim*.51f,q+rim*.51f,c+rim*.51f,c-rim*.51f,polished,Y);
        m.bar(b+Z*.016f,c+Z*.014f,.069f,.044f,tail,Z);
        m.pipe(q+Y*.012f,c+Y*.012f,.019f,light,6);
    }
    void fan(V3 p,float radius,float deep,float squash=1.f){
        const int seg=detail?32:12;
        auto g=m.transform(M4::translate(p)*M4::scale({radius,radius*squash,radius}));
        auto band=[&](float z,float r,float w,float dz,Material mat){
            m.ring(Z*z,X,Y,r,w,dz,mat,seg);
        };
        float len=deep/radius;
        m.cylinder(-Z*len,-Z*.02f,1.05f,.955f,under,seg);
        band(-len*.65f,1.02f,.14f,len*.22f,metal);
        band(-len*.81f,1.033f,.09f,.074f,polished);
        band(-len*.41f,1.003f,.129f,.063f,light);
        band(-.064f,.96f,.126f,.17f,polished);
        band(.022f,.795f,.176f,.205f,black);
        band(.145f,.808f,.114f,.072f,trim);
        band(.178f,.734f,.061f,.075f,light.lit(4.f));
        m.disk(Z*.167f,X*.714f,Y*.714f,Material(0xffffff,.24f,.31f,Jet),seg);
        if(detail){
            for(int i=0;i<16;i++){
                float angle=tau*i/16.f;
                auto local=m.transform(M4::rot(Z,angle));
                m.quad({-.156f,.972f,-len*.37f},{.156f,.972f,-len*.37f},{.13f,.888f,.202f},{-.13f,.888f,.202f},i%3?metal:polished,Y);
                m.bar({0,.894f,.181f},{0,.914f,.237f},.202f,.052f,metal);
                m.tri({-.058f,.68f,.18f},{.044f,.68f,.18f},{.13f,.315f,.19f},trim,Z);
            }
            band(.186f,.47f,.029f,.04f,frost);
            m.disk(Z*.239f,X*.289f,Y*.289f,polished,14);
            m.disk(Z*.25f,X*.237f,Y*.237f,light.lit(5),14);
        }
        result.jets.push_back({p+Z*(.175f*radius),radius*.745f,radius*squash*.745f});
    }
    void canopy(float center,float width,float length,float base,float h){
        auto place=m.transform(M4::translate({0,base,center}));
        auto station=[&](float z,float top,float w,float b=0.f){
            return Station{z*length,0,(top+b)*h*.5f,w*width,(top-b)*h*.5f};
        };
        Loft win={station(-.51f,.014f,.23f,-.19f),station(-.39f,.358f,.675f,-.152f),station(-.19f,.837f,.96f,-.12f),
            station(-.041f,.988f,1.f,-.1f),station(.094f,1.f,.963f,-.1f),station(.318f,.71f,.792f,-.176f),station(.489f,.217f,.55f,-.17f)};
        shell(win,glass,under);
        for(int i:{3,9}){
            ribbon(win,.58f,.22f,metal,i,.011f);
            ribbon(win,.53f,.041f,light,i,.014f);
        }
        seal(win[1],under,.019f);seal(win[4],under,.028f);seal(win[5],metal,.036f);
        Loft spine={win[4],win[5],win[6]};
        ribbon(spine,.5f,.25f,skin);ribbon(spine,.5f,.046f,ink,0,.014f);
        for(int i:{1,10})ribbon(win,.72f,.083f,under,i,.008f);
        result.canopy={0,base+h*.39f,center-.13f};
    }
    void bolt(V3 p,V3 axis,float r=.028f){
        if(!detail)return;
        m.cylinder(p,p+axis*(r*.63f),r,r,metal,6);
        m.cylinder(p+axis*(r*.65f),p+axis*(r*.73f),r*.42f,r*.42f,black,6);
    }
    void noseGear();
    void fuselage();
    void nacelles(int d);
    void surfaces(int d);
    void tailGear();
    Airframe finish();
};

void Builder::fuselage(){
    const float length=std::array<float,4>{4.12f,3.47f,4.44f,3.71f}[id];
    float wide=std::array<float,4>{.97f,.87f,1.22f,1.08f}[id];
    Loft keel={{-length+.21f,0,-.198f,.16f,.092f},{-2.9f,0,-.142f,.496f,.214f},
        {-1.22f,0,-.106f,wide*.88f,.468f},{.42f,0,-.097f,wide,.543f},{1.63f,0,-.077f,.911f,.594f},
        {2.62f,0,-.012f,.786f,.533f},{3.12f,0,.019f,.59f,.378f}};
    shell(keel,under,black,true);
    ribbon(keel,.5f,.162f,light,6);
    Loft main={{-length,0,-.114f,id==2?.29f:.104f,.083f},
        {-length*.89f,0,-.064f,id==2?.454f:.275f,.133f},
        {-length*.69f,0,-.017f,wide*.49f,.209f},
        {-length*.47f,0,.033f,wide*.726f,.271f},
        {-1.03f,0,.109f,wide*.936f,.335f},
        {.18f,0,.105f,wide,.417f},
        {1.32f,0,.182f,wide*.975f,.482f},
        {2.06f,0,.19f,.827f,.413f},
        {2.82f,0,.15f,.685f,.319f}};
    shell(main,skin,under,true);
    for(int j:{2,10})ribbon(main,.497f,.66f,stripe,j);
    for(int j:{1,11})ribbon(main,.52f,.17f,ink,j);
    Loft nose(main.begin(),main.begin()+5);
    ribbon(nose,.50f,.408f,stripe);
    ribbon(nose,.50f,.066f,ink,0,.012f);
    seal(main[1],metal,.009f);seal(main[3],under,.011f);seal(main[7],under,.011f);
    if(detail){
        Loft plate={main[2],main[3]};
        ribbon(plate,.5f,.93f,ink.effect(Digits,16+id),0,.023f);
        for(int k:{2,3,4,6,7,8})for(int i:{0,1}){
            auto a=main[k];bolt({a.w*(i?.461f:-.461f),a.y+a.h+.002f,a.z},Y,.019f);
        }
    }
    canopy(id==1?-.13f:-.22f,.69f*wide,id==2?3.68f:3.06f,.368f,id==2?.83f:.737f);
    Loft spine={{.586f,0,.796f,.296f,.161f},{.916f,0,.716f,.402f,.246f},{1.212f,0,.639f,.468f,.231f},
        {1.95f,0,.55f,.415f,.18f},{2.62f,0,.452f,.302f,.169f},{3.04f,0,.357f,.208f,.165f}};
    shell(spine,stripe,under);
    for(int i:{2,10})ribbon(spine,.46f,.24f,skin,i);
    if(detail)for(int j=0;j<7;j++){
        float t=j/8.f;
        V3 p=mix({0,.829f,1.385f},{0,.615f,2.42f},t);
        m.block(p,X*(.206f-t*.044f),norm(Y+Z*.21f)*.027f,norm(Z-Y*.21f)*.047f,black);
        m.bar(p-X*.185f+Y*.03f,p+X*.185f+Y*.03f,.031f,.024f,j==0?light:metal);
    }
    for(int d:{-1,1}){
        m.bar({d*.46f,.306f,-2.03f},{d*.85f*wide,.436f,-.82f},.086f,.071f,under);
        m.bar({d*.512f,.311f,-1.98f},{d*.84f*wide,.469f,-.86f},.045f,.034f,frost);
        m.pipe({d*.63f,-.37f,-1.4f},{d*.72f,-.431f,1.88f},.11f,metal,8);
        m.pipe({d*.575f,-.43f,-1.43f},{d*.685f,-.496f,1.88f},.029f,light,6);
    }
}
void Builder::noseGear(){
    for(int d:{-1,1}){
        if(id==0){
            aero({{.29f,-.088f,-3.42f,-2.17f,.081f},{1.07f,-.203f,-2.91f,-2.06f,.074f},{1.52f,-.28f,-2.44f,-2.016f,.042f}},d,skin,under,stripe);
            m.bar({d*1.52f,-.264f,-2.42f},{d*1.49f,-.071f,-2.04f},.11f,.092f,ink);
        }else if(id==1){
            aero({{.37f,-.157f,-2.91f,-1.36f,.075f},{1.46f,-.252f,-2.376f,-1.647f,.045f},{1.962f,-.13f,-2.12f,-1.927f,.027f}},d,stripe,under,skin);
            m.pipe({d*1.468f,-.261f,-2.37f},{d*1.972f,-.127f,-2.12f},.026f,light,6);
        }else if(id==2){
            aero({{.42f,-.14f,-3.93f,-1.06f,.13f},{1.65f,-.28f,-3.02f,-.523f,.19f},{2.17f,-.37f,-1.8f,-.12f,.123f}},d,ink,black,skin);
        }else{
            aero({{.39f,-.11f,-2.89f,-.52f,.093f},{.978f,.085f,-2.66f,-1.19f,.073f},{1.684f,.206f,-2.37f,-2.14f,.041f}},d,skin,under,stripe);
        }
    }
}
void Builder::nacelles(int d){
    const float dx=std::array<float,4>{1.629f,1.495f,1.41f,1.82f}[id];
    const float r=std::array<float,4>{.512f,.418f,.542f,.346f}[id];
    const float z=std::array<float,4>{2.965f,2.76f,3.23f,2.41f}[id];
    const float side=std::array<float,4>{.02f,.067f,-.046f,.006f}[id];
    V3 engine{dx*d,side,z};
    if(id==0||id==1){
        float start=id==0?-3.31f:-1.84f;
        Loft hull={{start,d*(dx+.16f),-.144f,.123f,.093f},{start*.825f,d*(dx+.142f),-.073f,.244f,.199f},
            {start*.51f,d*(dx+.071f),-.079f,.376f,.282f},{-.398f,d*dx,-.023f,.491f,.389f},
            {.46f,d*(dx-.03f),side,.494f,.446f},{1.34f,d*(dx-.041f),side,r+.074f,r+.069f},
            {2.03f,d*dx,side,r+.097f,r+.044f},{z-.306f,d*dx,side,r+.036f,r-.006f}};
        shell(hull,skin,under,true);
        ribbon(hull,id==0?.53f:.45f,.412f,stripe);
        ribbon(hull,.82f,.068f,ink);
        ribbon(hull,.203f,.024f,ink);
        ribbon(hull,.552f,.381f,light,d==1?3:9);
        Loft stripeBand={hull[5],hull[6],hull[7]};
        ribbon(stripeBand,.53f,.986f,stripe,d==1?1:11,.008f);
        ribbon(stripeBand,.51f,.932f,stripe,d==1?2:10,.008f);
        seal(hull[1],metal,.01f);seal(hull[3],under,.013f);seal(hull[5],black);
        seal(hull[7],metal,.018f);
        if(detail){
            ribbon({hull[2],hull[3]},.5f,.866f,(paint==0?under:ink).effect(Digits,16+id),0,.016f);
            ribbon({hull[4],hull[5]},.5f,.87f,ink.effect(Digits,20+id),0,.018f);
        }
        V3 inlet={d*(dx+.070f),.26f,-.59f};
        m.bar(inlet,inlet+Z*.395f+Y*.066f,.475f,.138f,black);
        m.bar(inlet,inlet-X*.007f+Z*.145f+Y*.045f,.435f,.068f,polished);
        m.bar({d*(dx+.056f),-.04f,start+.01f},{d*(dx+.139f),.098f,start*.73f},.117f,.075f,frost);
        if(detail)for(int k=0;k<5;++k){
            float y=.076f-k*.022f;
            V3 a{d*(dx+.475f),y,.55f+k*.124f};
            m.bar(a-X*d*.025f,a+Y*.236f-Z*.067f+X*d*.048f,.069f,.051f,under,X);
        }
    }else if(id==2){
        Loft hull={{-3.66f,d*.99f,-.21f,.26f,.114f},{-2.91f,d*1.272f,-.108f,.431f,.252f},
            {-1.85f,d*1.41f,-.069f,.578f,.392f},{-.71f,d*1.52f,.016f,.649f,.454f},
            {.64f,d*1.50f,.075f,.736f,.514f},{1.97f,d*1.434f,.014f,.752f,.586f},{2.78f,d*dx,-.024f,.676f,.521f}};
        shell(hull,skin,under);
        ribbon(hull,.384f,.497f,stripe);
        ribbon(hull,.781f,.063f,ink);
        ribbon(hull,.49f,.561f,under,d==1?2:10);
        ribbon(hull,.5f,.214f,tail,d==1?3:9);
        for(int k:{1,3,4,6})seal(hull[k],black);
        if(detail)ribbon({hull[2],hull[3]},.5f,.97f,ink.effect(Digits,18),0,.015f);
        V3 front{d*1.46f,.338f,-1.46f};
        m.block(front,X*.36f,Y*.032f,Z*.155f,black);
        m.block(front+Y*.041f,X*.33f,Y*.015f,Z*.058f,frost);
        for(int j=0;j<8;j++){
            float t=j/7.f;
            V3 point{d*(1.43f+.16f*t),.61f+.03f*std::sin(t*pi),.68f+1.22f*t};
            m.block(point,{.29f,.01f,0},{0,.025f,.0f},Z*.047f,under);
        }
    }else{
        Loft hull={{-1.94f,d*.96f,-.146f,.08f,.076f},{-.996f,d*1.293f,-.061f,.25f,.172f},
            {-.086f,d*1.47f,.012f,.416f,.302f},{.781f,d*1.684f,.014f,.502f,.429f},
            {1.51f,d*dx,.066f,.536f,.463f},{2.093f,d*dx,.027f,.447f,.395f}};
        shell(hull,stripe,under,true);
        ribbon(hull,.59f,.62f,skin);
        ribbon(hull,.26f,.048f,ink);
        ribbon(hull,.63f,.75f,light,d==1?3:9);
        for(int k:{1,2,4,5})seal(hull[k],metal,.012f);
        if(detail)ribbon({hull[2],hull[3]},.5f,.87f,ink.effect(Digits,19),0,.018f);
    }
    fan(engine,r,id==2?.86f:.607f,id==3?.73f:1.f);
    // Exposed pipes and independent side fairings around the suspension.
    m.pipe({d*.642f,.085f,1.76f},engine-X*d*.08f-Z*.77f,.154f,black);
    if(detail){
        for(int k=0;k<3;++k){
            V3 a={d*.61f,.021f+k*.074f,2.08f+k*.113f},b=a+X*(d*.47f)+Z*.44f-Y*.14f;
            m.pipe(a,b,.054f,k==0?trim:metal,7);
            m.pipe(b,engine-X*d*.22f-Z*.365f,.056f,k==0?light:polished,6);
        }
        for(int k=0;k<8;++k){
            V3 p=engine+Y*(r*.22f)-Z*(.39f+k*.052f)+X*(r*.81f*d);
            m.bar(p,p+X*(.142f*d)+Y*.21f,.035f,.042f,metal,Z);
        }
    }
}
void Builder::surfaces(int d){
    switch(id){
    case 0:
        aero({{.52f,-.131f,-1.87f,2.25f,.14f},{1.08f,-.151f,-1.27f,2.08f,.108f},{2.21f,-.24f,.052f,2.06f,.133f},
            {2.54f,-.156f,.763f,2.44f,.092f}},d,under,black,metal);
        aero({{1.865f,-.054f,-.79f,2.f,.089f},{2.35f,-.068f,.26f,2.27f,.058f},{2.621f,.056f,1.32f,2.667f,.05f}},d,skin,under,stripe);
        fin({d*1.84f,.32f,.97f},{d*2.339f,1.393f,2.18f},d,1.5f,.52f,skin);
        fin({d*2.48f,-.117f,1.49f},{d*2.73f,.284f,2.24f},d,1.06f,.355f,ink);
        result.wingtip={2.596f,.07f,2.66f};
        break;
    case 1:
        aero({{.46f,-.19f,-1.64f,2.09f,.097f},{1.29f,-.044f,-.849f,1.96f,.14f},{2.061f,-.096f,.31f,2.06f,.071f},
            {2.46f,-.198f,1.02f,2.66f,.059f}},d,skin,black,ink);
        aero({{1.49f,.073f,-.82f,1.24f,.093f},{2.108f,.203f,.16f,1.33f,.053f},{2.521f,.395f,.978f,1.582f,.049f}},d,stripe,under,skin);
        fin({d*2.08f,-.041f,1.036f},{d*2.608f,1.21f,1.751f},d,1.092f,.34f,skin,true);
        fin({d*1.37f,.473f,1.5f},{d*1.51f,.953f,2.311f},d,.793f,.271f,stripe);
        result.wingtip={2.46f,-.146f,2.57f};break;
    case 2:
        aero({{.63f,-.283f,-1.811f,2.64f,.174f},{1.74f,-.301f,-1.18f,2.66f,.14f},{2.301f,-.196f,-.84f,2.43f,.172f}},d,under,metal,ink);
        aero({{1.55f,.017f,-1.46f,2.12f,.164f},{2.08f,.052f,-.41f,2.39f,.157f},{2.353f,.218f,.43f,2.735f,.094f}},d,stripe,black,skin);
        fin({d*2.10f,.27f,.45f},{d*2.34f,1.131f,1.42f},d,2.09f,1.09f,skin);
        fin({d*.56f,.46f,1.191f},{d*.647f,1.442f,2.284f},d,1.28f,.59f,stripe,true);
        result.wingtip={2.33f,.245f,2.55f};
        break;
    default:
        aero({{.419f,-.074f,-2.96f,2.836f,.147f},{1.293f,-.064f,-1.841f,2.481f,.176f},
            {2.06f,-.017f,-.92f,2.031f,.124f},{2.42f,.121f,-.303f,1.799f,.101f},{2.81f,.562f,.49f,1.677f,.086f},
            {2.94f,1.082f,1.439f,1.93f,.040f}},d,skin,under,stripe);
        aero({{2.137f,.123f,-.714f,.198f,.045f},{2.43f,.186f,-.33f,.71f,.049f},{2.82f,.609f,.585f,1.266f,.047f}},d,stripe,under,ink);
        fin({d*.777f,.359f,1.485f},{d*1.1f,.997f,2.494f},d,.868f,.285f,stripe);
        m.bar({d*2.814f,.548f,1.71f},{d*2.961f,1.082f,1.97f},.05f,.064f,light);
        result.wingtip={2.939f,1.082f,1.911f};break;
    }
    V3 tip=result.wingtip;tip.x*=d;
    m.orb(tip,{.061f,.064f,.15f},d>0?tail:light,10,5);
    m.bar({d*.632f,.236f,.183f},{d*1.409f,.244f,-.406f},.219f,.116f,metal);
    m.bar({d*.831f,.36f,.13f},{d*1.339f,.387f,.87f},.165f,.12f,under);
    if(detail){
        V3 foot={d*.875f,.388f,-.26f},head={d*1.212f,.681f,-.631f};
        m.pipe(foot,head,.031f,polished,6);
        m.orb(head,{.128f,.067f,.215f},stripe,10,5);
        m.orb(head+Z*.159f,{.091f,.041f,.067f},glass,10,5);
        for(int i=0;i<7;++i){
            V3 p{d*(.866f+.033f*i),.278f-.034f*i,.87f+.087f*i};
            m.pipe(p,p-X*(d*.171f)+Z*.444f,.043f,i%2?metal:under,6);
        }
    }
}
void Builder::tailGear(){
    if(id==2||id==3)fan({0,-.011f,3.28f},id==2?.52f:.578f,.74f,id==3?.665f:.928f);
    else{
        for(int d:{-1,1}){
            V3 a={d*.093f,.098f,3.157f},b={d*.514f,.232f,3.089f};
            m.bar(a-Z*.015f,b-Z*.015f,.123f,.157f,black,Y);
            m.bar(a+Z*.089f,b+Z*.089f,.051f,.083f,tail,Y);
            m.bar(a+Z*.091f-Y*.089f,b+Z*.091f-Y*.089f,.058f,.041f,tail,Y);
        }
        if(id==0){
            m.block({0,-.114f,3.122f},X*.472f,Y*.135f,Z*.083f,metal);
            m.block({0,-.114f,3.215f},X*.425f,Y*.117f,Z*.025f,black);
            for(int i=-4;i<=4;i++)m.box({i*.088f,-.112f,3.253f},{.043f,.14f,.073f},i%2?light:metal);
        }else fan({0,-.154f,3.204f},.286f,.49f,.759f);
        for(int i=-2;i<=2;i++){
            m.bar({i*.178f,-.574f,2.153f},{i*.153f,-.419f,3.263f},.049f,.209f,under);
        }
    }
    float height=id==1?.824f:id==0?.956f:1.06f;
    float span=id==2?2.14f:1.34f;
    if(id!=3){
        for(int d:{-1,1}){
            m.bar({d*.689f,.177f,2.019f},{d*(span*.73f),height,2.571f},.104f,.201f,under,Z);
            aero({{0,height,2.476f,2.901f,.052f},{span*.82f,height+.061f,2.38f,2.953f,.064f},
              {span,height+.101f,2.34f,3.013f,.078f}},d,id==1?skin:stripe,under,ink);
            m.bar({d*.045f,height-.014f,2.916f},{d*span,height+.126f,3.02f},.062f,.045f,tail,Z);
        }
        m.billboard({0,height+.093f,2.711f},X*(span*.68f),-Z*.14f,Material(0xffffff).effect(Digits,20+id));
    }else{
        for(int i=-1;i<=1;i++){
            V3 a={i*.171f,.498f,2.193f},b={i*.19f,.89f,3.36f};
            m.bar(a,b,.102f,.216f,under);m.bar(b-Y*.07f,b+Y*.074f,.055f,.085f,tail);
        }
    }
}
Airframe Builder::finish(){
    fuselage();noseGear();
    for(int d:{-1,1}){nacelles(d);surfaces(d);}
    tailGear();m.close();
    return std::move(result);
}
}
Airframe fabricate(int hull,int paint,bool near){return Builder(hull,paint,near).finish();}
void Craft::init(int hull,int paint,bool near){
    Airframe plane=fabricate(hull,paint,near);
    jets=std::move(plane.jets);wingtip=plane.wingtip;canopy=plane.canopy;glow=rgb(paints[paint].glow);
    skin.upload(plane.mesh);
}
const Craft& Fleet::get(int hull,int paint,bool near){
    auto& item=hangar[(hull*palettes+paint)*2+(near?1:0)];
    if(!item){
        item=std::make_unique<Craft>();item->init(hull,paint,near);
    }
    return *item;
}
} // namespace tide
