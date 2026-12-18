#include "Direction.hpp"
namespace tide {
namespace {
void glint(Mesh& mesh,const Camera& cam,V3 p,V3 tint,float w,float h,float energy){
    mesh.billboard(p,cam.right*w,cam.up*h,Material(tint,.2f,0.f,SoftGlow,0,energy));
}
void dash(Mesh& m,const Camera& cam,V3 a,V3 b,float width,V3 tint,float intensity){
    V3 axis=norm(cross(a-cam.eye,b-a))*width;
    if(len2(axis)<.0000001f)return;
    m.quad(a-axis,b-axis,b+axis,a+axis,Material(tint,.21f,0,Streak,0,intensity));
}
float shakeSignal(float t){return (.39f*std::sin(t*25.78f)+.61f*std::cos(t*33.82f));}
void angle(Shot& shot,V3 target,V3 eye,V3 up,float aimOffset,float drop,float fov){
    V3 fw=norm(target-eye),right=norm(cross(fw,up)),normal=cross(right,fw);
    float size=len(target-eye)*std::tan(fov*deg*.5f);
    shot.cam.fov=fov*deg;
    shot.cam.look(eye,target-right*(aimOffset*size*shot.cam.aspect)+normal*(drop*size),up);
}
}
Projected project(const Camera& cam,V3 point,float scale){
    auto p=cam.vp*V4(point,1);if(p.w<cam.zn)return {};
    return {std::abs(p.x)<p.w&&std::abs(p.y)<p.w,{(p.x/p.w+1)*.5f*cam.aspect*scale,(1-p.y/p.w)*.5f*scale},p.w};
}
Basis poseFrame(const Track& track,const Pose& p,float time,float phase){
    Basis b=track.at(p.s);
    float hover=.042f*std::sin(time*3.67f+phase*1.23f)+.024f*std::sin(time*6.8f-phase);
    b.pos=b.at(p.x,1.38f+p.y+hover);
    b.yaw(p.yaw);b.pitch(p.pitch);b.lean(-p.roll+.006f*std::sin(time*3.f+phase));
    return b;
}
void Director::install(const SetDesign& scene){
    id=scene.course;moving=scene.actors;
    if(!rotor.count){
        Mesh m;rotors(m);rotor.upload(m);
        m.clear();
        m.ring({},X,Y,5.09f,.18f,.19f,lamp(0xffb11d,4.8f),64,-.58f,pi+.58f);
        m.ring({},X,Y,5.38f,.079f,.052f,lamp(0xffda59,4.85f),64,-.58f,pi+.58f);
        m.ring({},X,Y,5.69f,.05f,.051f,lamp(0xff7628,2.69f),64,-.47f,pi+.47f);
        for(int d:{-1,1})for(int i=0;i<4;++i){
            float a=.317f+d*i*.102f;
            m.ring({},X,Y,5.78f,.412f,.34f,lamp(0xffdf67,3.5f),3,d<0?pi+a:-a,d<0?pi+a+.052f:-a+.052f);
        }
        m.close();gates.upload(m);
    }
}
void Director::extras(Shot& shot,const Track& track){
    for(auto& a:moving){
        if(!shot.cam.visible(a.position,a.size*1.22f,3100.f))continue;
        if(a.kind==ActorKind::Turbine){
            V3 x=norm(cross(Y,a.direction));
            M4 mat=M4::linear(x,Y,a.direction,a.position)*M4::rot(Z,a.phase+shot.time*.53f)*M4::scale(V3(a.size));
            shot.pieces.push_back({&rotor,mat,{},shot.glow,len2(a.position-shot.cam.eye)<sq(450)});
        }
    }
    if(track.id==2){
        shot.flash=(1-smooth(.05f,.62f,std::abs(nearWrap(shot.time+2.5f,21.f))))*.38f;
    }
}
void Director::compose(Shot& shot,const Track& t,const ViewSpec& spec,const Race* r,Pose p,const Settings& settings){
    shot.cam.aspect=spec.aspect;
    Frame f=t.at(p.s);
    Basis b=poseFrame(t,p,shot.time);
    float time=spec.clock;
    shot.target=b.pos;
    shot.occlusion=t.covered(p.s);
    shot.glow=rgb(paints[spec.paint].glow);
    shot.exposure=spec.exposure;shot.filter=spec.filter;
    shot.blur=spec.lens==Lens::Time||spec.lens==Lens::Replay;
    if(spec.lens==Lens::Home||spec.lens==Lens::Grid){
        bool grid=spec.lens==Lens::Grid;
        float theta=(grid?-2.56f:-.77f)+.15f*std::sin(time*.159f)+spec.yaw;
        float radius=(grid?14.1f:14.92f)+.37f*std::cos(time*.23f);
        radius*=clamp(1.68f/spec.aspect,.91f,1.53f);
        V3 eye=b.pos+f.fwd*(radius*std::cos(theta))+f.right*(radius*std::sin(theta))+f.up*((grid?3.15f:2.77f)+std::sin(time*.174f)*.64f);
        angle(shot,b.pos+f.up*.18f,eye,f.up,.424f,grid?-.04f:.084f,grid?38.f:36.5f);
        return;
    }
    if(spec.lens==Lens::Photo||spec.lens==Lens::Hangar){
        bool garage=spec.lens==Lens::Hangar;
        float yaw=spec.yaw+(garage?.038f*std::cos(time*.43f):0);
        float radius=spec.distance;
        float pass=std::cos(spec.pitch)*radius;
        float side=std::sin(yaw)*pass;
        if(!garage){
            float limit=f.half+.24f;
            side=clamp(p.x+side,-limit,limit)-p.x;
        }
        V3 eye=b.pos+f.right*side+f.fwd*(pass*std::cos(yaw))+f.up*(radius*std::sin(spec.pitch));
        Frame ground=t.at(p.s+dot(eye-b.pos,f.fwd));
        float above=dot(eye-ground.pos,ground.up);
        if(above<.6f)eye+=ground.up*(.6f-above);
        float ceiling=t.ceiling(p.s);
        if(above>ceiling-1.4f)eye-=ground.up*(above-ceiling+1.4f);
        if(len2(eye-b.pos)<5)eye+=f.up*3.5f;
        angle(shot,b.pos+f.up*.15f,eye,f.up,garage?.21f:0.f,garage?-.112f:0.f,spec.fov);
        return;
    }
    if(!r)return;
    bool playback=spec.lens==Lens::Replay;
    if(!playback&&r->phase==Phase::Intro){
        float u=r->stage/4.6f;
        if(u<.45f){
            float place=p.s+lerp(177.f,36.f,smooth(-.04f,.63f,u));
            Frame high=t.at(place);
            V3 eye=high.at(-11.f,lerp(18.f,8.6f,u*1.7f),0);
            angle(shot,b.pos,eye,high.up,0,.05f,37.f);
        }else{
            float v=smooth(.45f,1.f,u),theta=lerp(-1.37f,-pi,v);
            V3 eye=b.pos+f.right*(10.21f*std::sin(theta))+f.fwd*(10.21f*std::cos(theta))+f.up*(1.19f+v*2.876f);
            angle(shot,b.pos,eye,f.up,.06f,.148f*v,lerp(34.f,48.f,v));
        }
        return;
    }
    int camera=spec.camera;
    if(playback||r->phase==Phase::Coast||r->phase==Phase::Done){
        int mode=playback?spec.camera:2;
        float tSec=playback?spec.replayTime:spec.clock;
        if(mode==0)mode=std::array<int,5>{1,2,3,1,4}[int(tSec/5.f)%5];
        if(mode==2){
            float theta=2.2f+.715f*std::sin(tSec*.47f);
            if(!playback)theta=1.f+time*.37f;
            V3 eye=b.pos+f.fwd*(12.36f*std::cos(theta))+f.right*(12.36f*std::sin(theta))+f.up*(3.95f+1.4f*std::sin(tSec*.72f));
            angle(shot,b.pos,eye,f.up,0.f,.018f,39.f);return;
        }
        if(mode==3){
            float ahead=125.f-wrap(p.s,149.f);
            Frame g=t.at(p.s+ahead);
            float side=sign(g.k);if(side==0)side=1;
            V3 eye=g.at(-side*(g.half-2.61f),8.8f);
            V3 aim=b.pos+b.fwd*3.04f;
            float dist=len(eye-aim);
            angle(shot,aim,eye,g.up,0.f,.07f,clamp(690.f/dist,15.3f,55.f));return;
        }
        if(mode==4){
            Frame g=t.at(p.s-19.4f);
            angle(shot,b.pos,g.at(.52f*p.x,std::min(19.f,t.ceiling(p.s)-2.f)),f.up,0,-.23f,49);return;
        }
        camera=0;
    }
    float top=smooth(30.f,154.f,p.speed);
    float bankStrength=camera>=2?.92f:.72f;
    V3 up=norm(mix(Y,f.up,bankStrength));
    float trauma=playback?0.f:sq(spec.follow==1&&r->config.duel()?r->guestShake:r->shake)*settings.shake*.011f;
    V3 shake=up*(shakeSignal(shot.time*1.37f)*trauma*.44f)+f.right*(shakeSignal(shot.time+.65f)*trauma*.53f);
    float anticipation=p.yaw*.46f;
    float camScale=clamp(1.60f/spec.aspect,1.f,1.56f);
    if(spec.reverse){
        V3 eye=b.pos+f.fwd*(9.31f*camScale)+f.up*3.46f;
        shot.cam.fov=58*deg;shot.cam.look(eye,b.pos-f.fwd*11+shake,up);
    }else if(camera==2||camera==3){
        float tall=camera==3?2.06f:1.51f;
        V3 eye=f.at(p.x,tall+p.y,camera==3?.37f:3.48f);
        V3 aim=t.at(p.s+31).at(.96f*p.x+anticipation*3.9f,1.81f+.52f*p.y);
        shot.cam.fov=deg*((camera==3?65.f:62.f)+top*4+p.boost*5);
        shot.cam.look(eye+shake,aim,rotate(up,f.fwd,-p.roll*.38f));
    }else{
        bool wide=camera==1;
        float behind=(wide?15.2f:11.82f)*camScale+p.boost*.59f;
        float height=(wide?7.29f:5.35f)+.63f*p.y+top*.22f;
        float lead=wide?23.f:15.f;
        Frame g=t.at(p.s-behind);
        float offset=p.x-.95f*p.yaw;
        V3 eye=g.at(clamp(offset,-g.half+.74f,g.half-.74f),height);
        Frame ahead=t.at(p.s+lead);
        V3 aim=ahead.at(.83f*p.x+anticipation*5.7f,1.04f+p.y*.69f);
        float zoom=wide?57.f:49.2f;
        shot.cam.fov=deg*(zoom+5.8f*top+4.3f*p.boost);
        shot.cam.look(eye+shake,aim-shake*.49f,rotate(up,f.fwd,-p.roll*.085f));
    }
    shot.speed=top;shot.turn=p.yaw;shot.boost=p.boost;shot.impact=p.contact;
}
void Director::hover(Shot& shot,const Track& t,const Pose& p,V3 glow,float alpha){
    Frame f=t.at(p.s);
    f.pos=f.at(p.x,.085f);f.yaw(p.yaw*.73f);
    float scale=1.f+p.y*.079f;
    float fade=alpha/(1.f+p.y*.77f);
    shot.decals.billboard(f.at(0,.006f),f.right*(3.21f*scale),f.fwd*(3.71f*scale),Material(0x071019,.5f,0,ShadowInk,0,.73f*fade));
    float power=(.094f+p.boost*.213f+p.thrust*.062f)*fade;
    for(int d:{-1,1}){
        auto v=f.at(1.4f*d,.026f,-2.62f);
        shot.fx.billboard(v,f.right*1.32f,f.fwd*2.72f,Material(glow,.52f,0.f,SoftGlow,0,power));
    }
}
void Director::exhaust(Shot& shot,const Track& track,const Craft& model,Basis body,const Pose& p,int ix,bool enabled){
    V3 toEye=norm(shot.cam.eye-body.pos);
    float vis=smooth(-.11f,.58f,-dot(body.fwd,toEye));
    float t=shot.time;
    float throttle=enabled?p.thrust*.78f+.22f*sat(p.speed/100.f):.038f;
    float push=enabled?p.boost:0.f;
    if(vis>.002f)for(auto& j:model.jets){
        V3 root=body.matrix().pt(j.pos)+body.up*.012f;
        float flicker=.93f+.083f*std::sin(t*43.f+ix*4.37f);
        V3 color=mix(model.glow,V3(.36f,.75f,1.f),push*.42f);
        float power=vis*(.34f+throttle*.38f+push*.44f);
        glint(shot.fx,shot.cam,root-body.fwd*.17f,color,j.width*2.4f,j.height*2.4f,power*.9f);
        glint(shot.fx,shot.cam,root-body.fwd*.13f,color,j.width*(3.86f+push*4.f),j.height*.49f,power*.6f);
        if(!enabled)continue;
        float reach=(.24f+1.57f*throttle+push*3.72f)*flicker;
        V3 end=root-body.fwd*reach;
        for(auto axis:{body.up*j.height,body.right*j.width}){
            V3 far=axis*(.39f+push*.36f);
            shot.fx.quad(root-axis,root+axis,end+far,end-far,Material(color,.1f,0,Jet,0,power*1.22f));
        }
        if(push>.15f)glint(shot.fx,shot.cam,root-body.fwd*.72f,color,j.width*4.1f,j.height*4.1f,.71f*push*vis);
    }
    if(!enabled)return;
    for(int d:{-1,1}){
        V3 wing=model.wingtip;wing.x*=d;
        V3 a=body.matrix().pt(wing);
        float alpha=smooth(38.f,103.f,p.speed)*(.52f+p.drift*.82f+p.boost*1.5f);
        if(alpha>.01f){
            float extent=6.8f+p.boost*16.f+p.drift*9.f;
            V3 color=mix(model.glow,{1,.39f,.17f},p.drift*.85f);
            V3 prev=a;
            for(int i=1;i<=7;i++){
                float k=i/7.f;
                Frame path=track.at(p.s-k*extent);
                V3 b=path.at(p.x+wing.x-p.yaw*k*extent*.28f,1.383f+wing.y+p.y+.085f*std::sin(t*15.5f+.35f*i),-wing.z);
                b=mix(a-body.fwd*extent*k,b,smooth(.14f,.78f,k));
                V3 y=body.up*(.034f+.034f*push+.045f*p.drift);
                shot.fx.quad(prev-y,prev+y,b+y,b-y,Material(color,.38f,0,Grid,0,(1-k*.91f)*alpha));
                prev=b;
            }
        }
        if(p.drift>.18f){
            V3 tip=body.at(d*1.81f,-.57f,-2.62f);
            glint(shot.fx,shot.cam,tip,{1,.32f,.084f},.92f,.65f,p.drift*.74f);
        }
    }
}

void Director::lightGates(Shot& shot,const Track& track,const Race& race,float s){
    if(race.config.mode!=Mode::Rush)return;
    int n=(int)track.rings.size();
    for(int i=0;i<n;++i){
        Ring g=track.rings[i];
        float distance=g.s-s;
        if(distance<-26.f||distance>560.f)continue;
        Frame f=track.at(g.s);V3 root=f.at(g.x,2.12f);
        if(race.ringStates[i]&&distance<0)continue;
        f.pos=root;
        shot.pieces.push_back({&gates,f.matrix(),{},{1,.78f,.3f},false});
        float a=std::sin(shot.time*3.6f+i);
        auto& fx=shot.fx;
        V3 gold={1,.524f,.038f};
        for(int k=0;k<30;k++){
            float theta=pi*k/29.f+shot.time*.16f;
            V3 spark=root+f.right*(5.55f*std::cos(theta))+f.up*(5.55f*std::sin(theta));
            glint(fx,shot.cam,spark,gold,1.94f,1.94f,.47f);
        }
        glint(fx,shot.cam,root,gold,6.f,5.f,.093f+.043f*a);
        for(int k=0;k<3;k++){
            V3 tip=f.at(0,-1.91f,-2.f-k*3.1f+std::fmod(shot.time*3.4f,3.f));
            for(int d:{-1,1})dash(fx,shot.cam,tip,tip-f.fwd*1.41f+f.right*d*2.55f,.27f,gold,1.5f);
        }
    }
}
void Director::vapour(Shot& shot,const Track& t,const Pose& p,const Race& race,const ViewSpec& spec){
    const Camera& cam=shot.cam;
    float time=shot.time;
    float flow=smooth(56,127,p.speed)*(.17f+.42f*p.boost);
    Rand rng(9764);
    if(spec.lens==Lens::Time&&!spec.freeze&&flow>.06f){
        for(int k=0;k<96;++k){
            float z=wrap(rng.f(0,44.f)-time*58.f,44.f)+2.03f;
            float x=rng.side()*rng.f(3.f,22.f),y=rng.f(-4.7f,11.f);
            if(std::abs(x/z)<.55f&&std::abs(y/z)<.32f)continue;
            V3 a=cam.eye+cam.fw*z+cam.right*x+cam.up*y;
            float a0=flow*smooth(46.f,17.f,z)*rng.f(.18f,.89f);
            dash(shot.fx,cam,a,a+cam.fw*rng.f(1.74f,8.77f),rng.f(.008f,.033f),{.75f,.913f,1},a0);
        }
    }
    bool rain=t.id==2;bool snow=t.id==3;
    float strength=1.f-t.covered(p.s);
    if((rain||snow)&&strength>.025f){
        rng.state=67287;
        for(int k=0;k<(rain?450:279);++k){
            float z=wrap(rng.f(0,60.f)-time*12.f,60.f)+1.8f;
            float x=rng.f(-38.f,38.f);
            if(std::abs(x/z)>1.12f)continue;
            float y=wrap(rng.f(0,38.f)-time*(rain?17.1f:1.55f),38.f)-12;
            V3 a=cam.eye+cam.fw*z+cam.right*x+Y*y;
            float alpha=strength*rng.f(.16f,.6f)*smooth(61.f,16.f,z);
            if(rain){
                V3 end=a+Y*rng.f(.41f,.72f)+cam.fw*p.speed*.009f+X*.112f;
                dash(shot.fx,cam,a,end,z*.00089f,{.38f,.65f,.91f},alpha);
            }else if(snow){
                a+=X*(1.16f*std::sin(k+time*.66f));
                float r=rng.f(.021f,.094f);
                glint(shot.fx,cam,a,{.94f,1,1},r,r*(1+p.speed*.009f),alpha*1.65f);
            }
        }
    }
    if(p.contact>.016f||p.drift>.13f||p.y>.5){
        Basis carrier=poseFrame(t,p,time);
        bool hit=p.contact>.016f;
        rng.state=3731;
        for(int i=0;i<36;++i){
            float u=wrap(.0182f*i+time*2.1f,1.f);
            float d=hit?race.impactSide:rng.side();
            V3 start=carrier.at(d*(2.05f+rng.f(0,1.42f)*u),rng.f(-.74f,.49f)*u-.58f, -2.1f-7.f*u);
            float power=hit?p.contact*4.f:p.drift*1.95f;
            dash(shot.fx,cam,start,start+carrier.fwd*rng.f(.12,.81),.021f,{1,.39f,.071f},power*(1-u));
        }
    }
}
void Director::stage(Shot& shot,const Track& track,const ViewSpec& spec,const Settings& settings,const Race* race){
    bool racing=race&&(spec.lens==Lens::Time||spec.lens==Lens::Replay||spec.lens==Lens::Photo);
    bool playback=spec.lens==Lens::Replay||(spec.lens==Lens::Photo&&spec.replayTime>=0);
    auto re=playback&&race?race->sample(spec.replayTime):ReplayFrame{};
    auto get=[&](int i){return playback?re.poses[i]:race->cars[i].pose();};
    int focus=racing?clamp(spec.follow,0,race->count()-1):0;
    Pose lead{};
    if(racing)lead=get(focus);
    else{
        lead.s=spec.lens==Lens::Grid?std::array<float,4>{75,284,653,428}[track.id]:
            std::array<float,4>{1012,176,511,437}[track.id];
        if(spec.showcaseMetres>=0)lead.s=spec.showcaseMetres;
        lead.thrust=.06f;
    }
    shot.pieces.clear();shot.fx.clear();shot.decals.clear();
    shot.time=playback?spec.replayTime+7.6f:spec.clock;
    shot.occlusion=shot.flash=shot.speed=shot.boost=shot.turn=shot.impact=0;
    shot.rain=1.f-track.covered(lead.s)*.93f;
    compose(shot,track,spec,race,lead,settings);
    extras(shot,track);
    if(!settings.flash)shot.flash=0;
    if(racing){
        lightGates(shot,track,*race,lead.s);
        vapour(shot,track,lead,*race,spec);
    }
    for(int i=0;i<(racing?race->count():1);i++){
        Pose p=racing?get(i):lead;
        if(racing&&i!=focus&&i!=0&&race->cars[i].cutAt>0){
            float t=(playback?spec.replayTime:float(race->elapsed))-race->cars[i].cutAt;
            if(t>.63f)continue;
            if(t>0){
                p.y+=9.5f*sq(t);p.s+=p.speed*t*.76f;p.pitch+=.35f*t;
                auto f=track.at(p.s);
                glint(shot.fx,shot.cam,f.at(p.x,p.y+1.25f),{1,.33f,.12f},6.2f,1.5f,1.31f*smooth(.63f,.03f,t));
            }
        }
        Basis body=poseFrame(track,p,shot.time,float(i));
        if(i!=focus&&!shot.cam.visible(body.pos,5.1f,529))continue;
        int hull=racing?race->cars[i].hull:spec.hull;
        int paint=racing?race->cars[i].paint:spec.paint;
        bool detailed=i==focus||len2(body.pos-shot.cam.eye)<810.f;
        const Craft& model=fleet.get(hull,paint,detailed);
        bool cockpit=racing&&i==focus&&spec.lens==Lens::Time&&!spec.reverse&&spec.camera>=2&&
            (race->phase==Phase::Run||race->phase==Phase::Count);
        if(cockpit&&spec.camera==3){
            int slot=focus==1?1:0;
            auto& console=consoles[slot];
            if(consolePaint[slot]!=paint||consoleModel[slot]!=hull){
                console.upload(cockpitShell(hull,paint));
                consolePaint[slot]=paint;consoleModel[slot]=hull;
            }
            const Camera& lens=shot.cam;
            float sy=std::tan(lens.fov*.5f);
            V3 axis=lens.up+(.009f*p.yaw)*lens.right;
            V3 fx=lens.right*sy*lens.aspect;
            V3 origin=lens.eye-lens.right*(.014f*p.yaw)+lens.up*(.006f*p.boost-.004f*p.brake+.001f*std::sin(shot.time*11));
            M4 placement=M4::linear(fx,axis*sy,-lens.fw,origin);
            shot.pieces.push_back({&console,placement,{p.thrust,p.boost,p.brake,p.drift},model.glow,false});
        }
        if(!cockpit){
            shot.pieces.push_back({&model.skin,body.matrix(),{p.thrust,p.boost,p.brake,p.drift},model.glow});
            exhaust(shot,track,model,body,p,i,racing);
        }
        if(len2(body.pos-shot.cam.eye)<sq(152.f))hover(shot,track,p,model.glow,1);
    }
    if(racing&&race->config.mode==Mode::Trial&&race->targetGhost().valid()&&race->phase==Phase::Run&&!playback){
        Pose ghost=race->ghostPose();
        if(ghost.s<race->cars[0].completed*track.length+track.length-.1f){
            Basis body=poseFrame(track,ghost,shot.time);
            float alpha=smooth(2.f,9.f,len(body.pos-shot.target));
            if(alpha>.01f&&shot.cam.visible(body.pos,5.1f,428.f)){
                auto& model=fleet.get(race->targetGhost().hull,race->targetGhost().paint,false);
                shot.pieces.push_back({&model.skin,body.matrix(),{0,0,0,alpha},model.glow,false,true});
            }
        }
    }
}
} // namespace tide
