#include "World.hpp"
namespace tide {
void SetBuilder::horizon(){
    auto center=track.bounds.mid();center.y=0;
    float outer=len(track.bounds.span().xz())*.54f+280.f;
    constexpr int slices=464,rows=15;
    float scale=id==0?425.f:id==1?360.f:id==2?475.f:1280.f;
    for(int k=0;k<2;k++){
        std::vector<V3> pts(slices*rows);
        for(int i=0;i<slices;i++){
            float az=float(i)/slices*tau;
            V3 heading=horiz(az);
            float rel=1.f+.103f*noise.fbm(heading*5.8f);
            for(int j=0;j<rows;j++){
                float v=j/float(rows-1);
                float radius=(outer+1650*k+v*1630.f)*rel;
                V3 p=center+heading*radius;
                float ridge=1-std::abs(noise.fbm(p.xz()*.00184f,5,.56f));
                float speckle=noise.fbm(p.xz()*.004f,5,.64f);
                float peak=std::sin((v+.15f*speckle)*pi);
                float basin=smooth(-.45f,.32f,noise.at(2*heading+V3(21.7f*k)));
                p.y=std::max(-58.f,(peak*(ridge*.94f+.35f*speckle)*(.22f+.84f*basin)*scale*(1+.55f*k))-54.f);
                if(j==0||j==rows-1)p.y=-52.f;
                pts[i*rows+j]=p;
            }
        }
        auto at=[&](int i,int j){return pts[((i+slices)%slices)*rows+clamp(j,0,rows-1)];};
        for(int g=0;g<slices;g+=29){
            for(int i=g;i<=g+29;i++)for(int j=0;j<rows;j++){
                auto p=at(i,j);
                V3 n=norm(cross(at(i,j+1)-at(i,j-1),at(i+1,j)-at(i-1,j)));
                if(n.y<0)n=-n;
                float band=smooth(25.f,scale*.91f,p.y);
                Material rock(ice?0x94b2c2:id==0?0x466163:0x55475a,.95f,.01f,ice?Ice:Rock,ice?band-.55f:-.5f);
                auto ix=m.point(p,n,rock);
                if(i>g&&j>0)m.face(ix-rows-1,ix-rows,ix,ix-1);
            }
            m.close(8050.f,false,true);
        }
    }
}
void SetBuilder::headland(V3 center,V3 size,float shift,int detail){
    int seg=detail==0?13:detail==1?28:48;
    int slices=detail==0?8:detail==1?17:28;
    float radius=std::max(size.x,size.z);
    float rough=std::min(radius,size.y);
    std::vector<V3> points(seg*(slices+1));
    float azimuth=shift*tau;
    float tilt=std::sin(shift*13.17f)*.126f;
    float cut=.34f+.54f*std::abs(noise.at(17.f,shift));
    for(int i=0;i<seg;i++){
        float t=i*tau/seg;
        V3 dir=horiz(t+azimuth);
        float radial=1.f+.127f*std::sin(t*3.f+shift)+.18f*noise.at(dir*2.7f+V3(shift));
        for(int j=0;j<=slices;j++){
            float u=j/float(slices);
            float root=std::pow(std::max(0.f,std::cos(u*pi*.5f)),ice?.62f:cut);
            float floor=std::floor(u*7.f)*.142857f;
            V3 v=dir*V3(size.x,0.f,size.z);
            V3 pt=V3(center.x,center.y-7.3f,center.z)+Y*(u*(size.y+7.3f));
            pt+=v*(root*radial*(1.f-.163f*floor));
            pt.x+=size.x*tilt*u;pt.z+=size.z*tilt*u*.47f;
            float crag=noise.fbm(pt*V3(.024f,.0102f,.024f)+V3(shift),4,.62f);
            float erosion=noise.at(pt*.034f+V3(shift*1.4f));
            pt+=dir*(rough*root*(crag*.23f+erosion*.071f));
            pt.y+=rough*(.127f*crag+.058f*erosion)*smooth(0,.18f,u);
            if(j==slices)pt={center.x+size.x*tilt,center.y+size.y,center.z+size.z*tilt*.47f};
            points[i*(slices+1)+j]=pt;
        }
    }
    auto get=[&](int i,int j){return points[((i+seg)%seg)*(slices+1)+clamp(j,0,slices)];};
    std::vector<V3> trees;
    uint32_t start=(uint32_t)m.vertices.size();
    for(int i=0;i<seg;i++)for(int j=0;j<=slices;j++){
        auto p=get(i,j);
        V3 n=norm(cross(get(i,j+1)-get(i,j-1),get(i+1,j)-get(i-1,j)));
        V3 test=norm(p-center);
        if(dot(n,test)<0)n=-n;
        if(j==slices)n=Y;
        float t=j/float(slices);
        float shade=.91f+.1f*noise.at(p*.073f)+.08f*t;
        if(p.y<1.75f)shade*=.69f;
        Material rock(ice?0x9dbbce:0xb4b2a5,.932f,.01f,ice?Ice:Rock,ice?.5f*t-.073f:.69f*t-.23f);
        auto ix=m.point(p,n,rock.shade(shade));
        if(j>0){
            int prev=(i+seg-1)%seg;
            uint32_t q=start+prev*(slices+1)+j;
            m.face(q-1,q,ix,ix-1);
        }
        if(!ice&&id==0&&detail>0&&j>0&&j<slices&&p.y>3.8f&&n.y>.32f&&t>.42f&&rng.chance(detail>1?.43f:.23f))trees.push_back(p);
    }
    m.close(3760.f,true,true);
    Rand foliage(uint32_t(std::abs(shift)*32071.f)+1851u);
    for(auto p:trees){
        float scale=clamp(radius*rng.f(.026f,.066f),1.45f,5.51f);
        V3 c=mix(rgb(0x174d34),rgb(0x60912f),rng.f());
        int tufts=detail>=2?3:1;
        for(int k=0;k<tufts;k++){
            V3 foot=p+horiz(k*2.12f+shift)*(scale*k*.43f)-Y*scale*.28f;
            float radius=scale*rng.f(.73f,1.21f);
            V3 peak=foot+Y*radius*rng.f(.95f,1.7f);
            V3 offset=horiz(k+shift)*(.23f*radius);
            float phase=rng.f(0,tau);
            V3 top=peak+offset;
            for(int n=0;n<(detail>=2?8:6);n++){
                V3 d=horiz(phase+n*2.399963f);
                V3 outward=norm(d+Y*foliage.f(.19f,1.1f));
                V3 across=norm(cross(Y,outward));
                V3 climb=norm(cross(outward,across));
                V3 centre=mix(foot,top,foliage.f(.32f,.87f))+d*radius*foliage.f(.47f,.83f);
                float wide=radius*foliage.f(.59f,.915f);
                V3 u=across*wide,v=climb*(wide*1.07f);
                Material leaves(c*foliage.f(.81f,1.23f),.91f,.03f,Leaf);
                m.quad(centre-u-v,centre+u-v,centre+u+v,centre-u+v,leaves,outward);
            }
            if(k==0){
                m.cylinder(foot-Y*scale*.74f,top-Y*radius*.31f,radius*.103f,radius*.043f,Material(0x4b3c2e,.83,.03),5);
            }
            for(int j=0;j<=8;j++){
                V3 radial=horiz(phase+j*tau/8);
                float r=radius*(.68f+.184f*std::sin(j*pi*.75f+shift));
                V3 q=foot+radial*r+Y*(radius*(.37f+.22f*std::cos(shift+j*pi*.5f)));
                auto ix=m.point(foot+radial*r*.59f-Y*radius*.39f,radial,Material(c*.43f,.9f,0.f,Grass));
                m.point(q,norm(radial+Y*.32f),Material(c*.92f,.85f,.02f,Grass));
                m.point(mix(q,peak,.45f)+offset+Y*(.13f*r),norm(Y+radial*.55f),Material(c*1.17f,.82f,0,Grass));
                m.point(peak+offset,Y,Material(c*1.33f,.91f,0,Grass));
                if(j){m.face(ix-4,ix,ix+1,ix-3);m.face(ix-3,ix+1,ix+2,ix-2);m.tri(ix-2,ix+2,ix+3);}
            }
        }
    }
    if(!trees.empty())m.close(1230.f,false,true);
    if(detail>=1&&radius>20.f)for(int i=0;i<5;i++){
        V3 d=horiz(shift+i*tau/5.f);
        float r=rng.f(.049f,.178f)*radius;
        V3 p=center+d*size*1.083f;
        m.orb(p,{r*1.23f,rng.f(.48f,1.3f)*r,r},Material(ice?0xa6cee2:0x848073,.85f,0.f,ice?Ice:Rock),7,5);
    }
    m.close(1260,true,true);
}
void SetBuilder::terrain(){
    auto scatter=[&](V2 pos,float r,float ht,int detail){
        float d=track.clearance(pos,r*1.68f+58.f);
        r=std::min(r,(d-38.f)*.695f);
        if(r<12.1f)return;
        headland({pos,0},{r,ht,r*rng.f(.62f,1.13f)},rng.f(0,721.f),detail);
    };
    V3 center=track.bounds.mid();
    if(id==0){
        scatter({-275,-560},129.f,196,2);
        scatter({-408,-676},116.f,173,2);
        scatter({-288,-727},138.f,134,2);
        scatter({194,-940},86.f,168,2);
        scatter({-440,-339},82.f,102,1);
        scatter({632,-240},196,86,1);
        scatter({748,-266},116,126,1);
        scatter({243,303},112,79,1);
    }
    int num=id==0?31:id==1?14:id==2?7:56;
    for(int i=0;i<num;++i){
        V2 p=center.xz()+V2(rng.f(-.86f,.86f)*track.bounds.span().x,rng.f(-.81f,.81f)*track.bounds.span().z);
        if(id==0&&(p.x<440&&p.y<75&&p.y>-870))continue;
        float radius=rng.f(43,ice?306:175);
        float d=track.clearance(p,570);
        float height=radius*rng.f(.39f,ice?2.67f:1.36f);
        scatter(p,radius,height,d<272?1:0);
    }
    for(auto zone:track.features)if(zone.type==Section::Canyon){
        for(int d:{-1,1})for(float s=zone.a*track.length;s<zone.b*track.length;s+=rng.f(65,139)){
            Frame f=track.at(s);
            float r=rng.f(39.f,88.f);
            V2 p=f.at(d*(r+53.f),0).xz();
            float height=f.pos.y+rng.f(46,ice?213.f:113.f);
            scatter(p,r,height,2);
        }
    }
    if(ice){
        for(int i=0;i<220;i++){
            V3 p=track.at(rng.f(0,track.length)).at(rng.side()*rng.f(46,398));
            p.y=0;
            float r=rng.f(8,48);
            if(track.clearance(p.xz(),r+36)<r+15)continue;
            m.cylinder(p-Y*4,p+Y*rng.f(.65f,4.2f),r,r*.86f,Material(0xb6dbeb,.51f,.15f,Ice,.7f),6);
            m.close(1130,false,true);
        }
    }
}
void SetBuilder::turbine(V3 pos,float size,float azimuth){
    float height=size*1.59f;
    V3 base={pos.x,-2.53f,pos.z},head=base+Y*height;
    V3 face=horiz(azimuth);
    V3 mount=head+face*(size*.074f);
    m.cylinder(base,base+Y*8,5.3f,4.42f,metal,10);
    m.cylinder(base+Y*6.1f,base+Y*8.7f,4.5f,4.5f,accent,10);
    m.cylinder(base+Y*8.65f,head,size*.045f,size*.022f,shell,12);
    m.cylinder(head-face*(size*.124f),head+face*(size*.065f),size*.035f,size*.043f,pale,10);
    m.orb(mount,V3(size*.043f),pale,10,6);
    m.orb(head+Y*(size*.042f),V3(.5f),safety,6,4);
    m.close(2790,true,true);
    data.actors.push_back({ActorKind::Turbine,mount,azimuth,size,rng.f(0,tau),face});
}
void SetBuilder::coast(){
    if(id==0){
        for(int i=0;i<6;i++)turbine({126.f+i*92,0,-156.f-68.f*i},i<2?54:69,pi*.77f+rng.f(-.15f,.25f));
        for(int i=0;i<4;i++)turbine({-136.f-98.f*i,0,-879.f-26.f*i},63,pi*.92f);
    }
    if(id!=2)for(int i=0;i<(id==0?21:10);i++){
        float s=rng.f(250.f,track.length-150);
        auto f=track.at(s);
        V3 p=f.at(rng.side()*rng.f(129.f,442.f));p.y=0;
        if(track.clearance(p.xz(),140)<115)continue;
        if(id==0&&p.x<560&&p.z<-13&&p.z>-890)continue;
        turbine(p,rng.f(39,81),pi*.78f+rng.f(-.74f,.74f));
    }
    for(int i=0;i<(ice?8:20);i++){
        auto f=track.at(track.length*(i+.18f)/20.f);
        auto p=f.at(rng.side()*rng.f(91.f,273.f));
        if(track.clearance(p.xz(),119)<84)continue;
        p.y=0;
        float size=rng.f(5.5f,16.f);
        auto scope=m.transform(M4::translate(p)*M4::rot(Y,rng.f(0,tau)));
        m.orb({},V3(.23f*size,.145f*size,.81f*size),pale,11,6);
        m.box({0,size*.115f,.075f*size},{size*.37f,size*.116f,size*.79f},rubber);
        m.pipe({0,0,0},{0,size*1.76f,0},size*.012f,metal,5);
        m.tri({.01f,1.63f*size,0},{0,size*.28f,.035f*size},{size*.12f,size*.28f,size*.67f},i%2==0?accent:pale);
        m.tri({0,1.41f*size,-.021f*size},{0,.23f*size,-size*.77f},{-.03f*size,.29f*size,0},pale);
        m.close(1150.f,false,true);
    }
}
void rotors(Mesh& m){
    Material white(0xe3e9e8,.46f,.29f),red(0xf14321,.46f,.29f);
    for(int i=0;i<3;i++){
        auto g=m.transform(M4::rot(Z,i*tau/3));
        std::array<V3,6> a={V3(0,.027f,0),V3(.012,.17,0),V3(.006,.39,.01),V3(-.006,.81,.013),V3(-.014,.914,.013),V3(-.021,1,.017)};
        float widths[]={.012f,.036f,.029f,.016f,.013f,.003f};
        for(int j=0;j<5;j++){
            V3 h=X*widths[j]+Z*(.012f*(1-a[j].y));
            V3 k=X*widths[j+1]+Z*(.012f*(1-a[j+1].y));
            m.quad(a[j]-h,a[j]+h,a[j+1]+k,a[j+1]-k,j==3?red:white);
            m.quad(a[j]-h,a[j+1]-k,a[j+1]+k,a[j]+h,(j==3?red:white).shade(.92),-Z);
        }
    }
    m.close();
}
} // namespace tide
