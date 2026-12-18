#include "Mixer.hpp"

namespace tide {
namespace {
constexpr float dt=1.f/soundHz;
float step(float& p,float f){
    p+=tau*dt*f;
    if(p>tau)p-=tau;
    return std::sin(p);
}
float limit(float x){
    // Leave headroom for multiple competitors passing the listener at once.
    return x/std::sqrt(1.f+x*x);
}
}
AudioScene AudioScene::read(const Game& g,bool audible){
    AudioScene a;
    const Settings& setting=g.settings();
    a.gain=audible?setting.master*.01f:0.f;
    a.music=setting.music*.01f;a.effects=setting.sfx*.01f;
    a.course=g.visualCourse();
    a.wet=a.course==2?1:0;a.surf=a.course==2?.14f:1;
    a.model=g.page==Page::Hangar?g.hangarHull:g.profile.hull;
    a.motor=g.page==Page::Hangar?.58f:g.page==Page::Home||g.page==Page::Event?.36f:.05f;
    bool replay=g.page==Page::Replay||g.page==Page::Tour||g.page==Page::Export;
    if(g.race&&g.fromRace()){
        auto& race=*g.race;
        int view=replay?g.follow:0;
        if(g.running()||replay){
            a.transit=1;a.room=1;
            auto frame=replay?race.sample(g.replayTime):ReplayFrame{};
            auto car=[&](int i){return replay?frame.poses[i]:race.cars[i].pose();};
            Pose p=car(view);
            a.model=race.cars[view].hull;
            float cockpit=!replay&&setting.camera==3?.76f:1.f;
            a.velocity=sat(p.speed/149.f);
            a.motor=cockpit;a.throttle=p.thrust;a.drift=p.drift;
            a.brake=p.brake;a.boost=p.boost;a.sway=clamp(p.yaw*1.64f,-.95f,.95f);
            a.air=sat(p.y*.5f);a.draft=p.draft;
            a.underground=race.track.covered(p.s);a.wet*=1.f-a.underground*.86f;
            a.surf*=1-smooth(8,90,p.speed);
            if(!replay&&race.config.duel()&&race.phase!=Phase::Intro){
                Pose q=car(1);
                a.pair=1;
                a.guestGas=q.thrust;a.guestVelocity=sat(q.speed/149.f);a.guestBoost=q.boost;
                a.guestBrake=q.brake;a.guestDrift=q.drift;a.guestAir=sat(q.y*.5f);
                a.guestScale=std::array<float,4>{1,1.16f,.84f,1.069f}[race.cars[1].hull];
                a.underground=.5f*(a.underground+race.track.covered(q.s));
                a.motor=1.f;
            }
            float dominance=0;
            for(int i=0;i<race.count();++i)if(i!=view&&!a.pair){
                float cut=race.cars[i].cutAt;
                if(cut>0&&(replay?g.replayTime:float(race.elapsed))>=cut)continue;
                Pose o=car(i);
                float side=o.x-p.x;
                float d=race.track.signedGap(o.s,p.s);
                float dist=std::sqrt(side*side+d*d+2.f);
                float k=sq(smooth(65,3,dist));
                float pan=clamp(side/(dist*.72f),-1.f,1.f);
                a.passL+=k*(1-pan);a.passR+=k*(1+pan);
                if(k>dominance){a.doppler=clamp((p.speed-o.speed)*d/(dist*56),-.79f,.79f);dominance=k;}
            }
            a.passL=sat(a.passL*.55f);a.passR=sat(a.passR*.55f);
            if(replay){
                bool moving=g.replayRunning||g.clip.rendering;
                a.scale=moving?std::sqrt(Game::rates[g.playRate]):.81f;
                if(!moving){a.motor=.04f;a.transit=.08f;a.passL=a.passR=0;}
            }
            if(race.phase==Phase::Intro){a.motor=.58f;a.room=0;}
        }else{
            a.wet*=.41f;a.surf*=.42f;
            if(g.page==Page::Results||g.page==Page::Standings)a.room=2;
        }
    }
    if(!audible)return a;
    auto post=[&](int code,float gain,float pan=0,float seat=0){
        if(a.hitCount<int(a.hits.size()))a.hits[a.hitCount++]={code,gain,pan,seat};
    };
    for(auto e:g.tones)post(-1-int(e),1);
    for(auto e:g.sounds){
        float side=(a.pair&&e.pilot>=0)?(e.pilot==1?.56f:-.56f):0;
        post(int(e.event),e.intensity,g.race?g.race->impactSide:0,side);
    }
    return a;
}
void Mixer::prepare(const std::string& root){(void)root;arrangement.init(soundHz);}
void Mixer::push(const AudioScene& frame){
    auto head=writer.load(std::memory_order_relaxed);
    if(head-reader.load(std::memory_order_acquire)>=fifo.size())return;
    fifo[head%fifo.size()]=frame;
    writer.store(head+1,std::memory_order_release);
}
void Mixer::read(){
    uint32_t tail=reader.load(std::memory_order_relaxed),head=writer.load(std::memory_order_acquire);
    for(;tail!=head;++tail){
        target=fifo[tail%fifo.size()];
        for(int j=0;j<target.hitCount;j++)event(target.hits[j]);
    }
    arrangement.update(target.room,target.course,target.boost);
    reader.store(tail,std::memory_order_release);
}
float Mixer::AirBus::rush(const AudioScene& a){
    float n=random();
    float bass=sub.next(n,.009f);
    float body=low.next(n,.045f)-bass;
    float wash=mid.next(n,.151f)-low.value;
    float top=high.next(n,.45f)-mid.value;
    float hiss=n-fizz.next(n,.69f);
    float slow=sea.next(n,.00031f);
    float pressure=surf.next(slow,.000057f);
    float cushion=1.f-a.air*.71f;
    float wind=a.velocity*a.velocity*(.87f+.25f*a.boost-.16f*a.draft);
    float moving=.52f*bass+body*(.24f+.10f*cushion)+wash*.094f+top*.063f+hiss*.012f;
    float spray=(top*.074f+hiss*.064f)*a.wet+(body*.18f+wash*.1f)*a.draft;
    float slide=(.19f*top+.147f*wash+.109f*hiss)*a.drift+(.16f*wash+.095f*top)*a.brake;
    float windBed=a.surf*(.31f*bass+.115f*body+.052f*wash+.015f*top)*clamp(.48f+pressure*19,.09f,.96f);
    float rain=a.wet*(.033f*wash+.035f*top+.023f*hiss);
    return windBed+rain+(wind*(moving+spray)+slide)*a.transit;
}
float Mixer::AirBus::reflect(float in,float mix,int length){
    if(echoPos>=length)echoPos=0;
    float tail=reflection.next(echo[echoPos],.38f);
    echo[echoPos++]=in+tail*(.17f+.28f*mix);
    return in+tail*(.047f+.29f*mix);
}
float Mixer::turbine(Turbine& engine,bool other){
    auto& [ring,impeller,casePhase,flywheel,variation,thump]=engine;
    const auto& a=current;
    float speed=other?a.guestVelocity:a.velocity,load=other?a.guestGas:a.throttle;
    float boost=other?a.guestBoost:a.boost,brake=other?a.guestBrake:a.brake;
    float air=other?a.guestAir:a.air,drift=other?a.guestDrift:a.drift;
    float drive=clamp(speed*.72f+load*.19f+boost*.12f,0.f,1.18f);
    variation+=(left.random()-variation)*.0028f;
    thump+=(variation-thump)*.00091f;
    float rpm=(26.4f+68.f*drive+22.f*speed*speed+9.5f*boost-8.f*brake);
    rpm*=(other?a.guestScale:a.scale)*(1.f+variation*.087f+thump*.18f);
    float chopper=step(flywheel,rpm*.483f);
    float hub=step(impeller,rpm*(1.001f+variation*.044f));
    float turbine=step(ring,rpm*(4.41f-.33f*air)+29.f+18.f*load);
    float shell=step(casePhase,rpm*(2.078f+.008f*chopper)+1.23f);
    float rotor=.061f*hub+.039f*shell+.049f*chopper+.025f*std::sin(impeller*3+shell*.62f);
    float whine=.021f*turbine+.013f*std::sin(2*ring+.6f*chopper)+.009f*std::sin(4*ring+hub*.42f);
    float inlet=(right.mid.value-left.low.value)*(.044f+.071f*load+.173f*boost);
    float rasp=(.063f+.32f*drift+.085f*boost)*left.low.value;
    float pressure=.063f*right.sub.value*(.75f+boost)+.21f*left.sub.value;
    float duct=(1.f+.08f*hub+.13f*shell);
    return a.motor*(duct*(rotor*(.63f+.35f*load)+whine*(.37f+.58f*drive))+inlet+rasp+pressure);
}
float Mixer::OneShot::next(float raw){
    if(elapsed>=life||life<=0)return 0;
    float t=elapsed/life;
    float env=sat(elapsed/attack)*sq(1.f-t)/(1.f+window*t);
    float f=f0+range*sq(1.f-t);
    float signal=step(phase,std::abs(f));
    signal=signal*(1-grit)+grit*std::sin(phase*2.f+raw*.7f);
    float wash=band.next(raw,freq)-body.next(raw,freq*.143f);
    elapsed+=dt;
    return env*volume*(chirp*signal+noise*wash);
}
void Mixer::event(AudioScene::Hit hit){
    auto play=[&](float time,float vol,float hz,float span,float tone,float fuzz,float color,float pan=0.f,float attack=.0016f,float grit=.04f,float damping=1.f){
        OneShot s;
        s.life=time;s.volume=vol;s.f0=hz;s.range=span;s.chirp=tone;s.noise=fuzz;s.freq=color;s.pan=hit.seat==0?pan:clamp(hit.seat+.33f*pan,-.93f,.93f);
        if(hit.seat!=0)s.volume*=.78f;
        s.attack=attack;s.grit=grit;s.window=damping;
        voices[index++%voices.size()]=s;
    };
    auto air=[&](float level,float time,float pan=0.f){
        play(time,level,52,101,.57f,3.3f,.139f,pan,.01f,.18f,.41f);
        play(time*.91f,level*.72f,537,-457,.17f,1.36f,.51f,-pan,.058f,.14f,.13f);
    };
    if(hit.type<0){
        switch(Blip(-1-hit.type)){
        case Blip::Move:play(.057f,.079f,383,661,.69f,.94f,.54f);break;
        case Blip::Click:play(.133f,.15f,161,54,.76f,.94f,.19f);play(.074f,.086f,1130,-581,.71f,1.25f,.7f);break;
        case Blip::Return:play(.143f,.126f,78,195,.69f,1.23f,.43f);break;
        case Blip::Error:play(.198f,.14f,109,51,.93f,1.21f,.35f,0,.002f,.52f);break;
        case Blip::Change:play(.095f,.112f,513,391,.77f,.59f,.47f);break;
        case Blip::Popup:air(.14f,.34f);break;
        case Blip::Camera:play(.121f,.23f,101,281,.44f,1.91f,.68f);play(.246f,.172f,49,92,.85f,.82f,.32f,0,.031f);break;
        case Blip::Unlock:air(.188f,.94f);play(.56f,.109f,1142,-772,.66f,.61f,.39f);break;
        }
        return;
    }
    float k=hit.amp,pan=.69f*hit.pan;
    switch(Event(hit.type)){
    case Event::Count:play(.218f,.25f,713,9,.93f,.071f,.4f);break;
    case Event::Launch:play(.63f,.232f,1368,-11,.81f,.085f,.39f);air(.17f,.7f);break;
    case Event::Perfect:air(.22f,1.28f);break;
    case Event::Boost:air(.204f,.97f);break;
    case Event::Empty:play(.19f,.116f,114,461,.96f,1.1f,.46f);break;
    case Event::Pad:air(.193f,.69f);break;
    case Event::Air:air(.27f,1.05f);break;
    case Event::Land:play(.66f,.33f,35,75,.8f,3.78f,.108f,0,.005f,.17f,2.1f);break;
    case Event::Drift:air(.12f+.117f*k,.56f+.33f*k);break;
    case Event::Brush:play(.33f,.34f,92,439,.31f,1.28f,.83f,pan,.001f,.9f);break;
    case Event::Impact:case Event::Bump:
        play(.47f,.22f+.32f*sat(k),38,113,.87f,2.4f,.22f,pan,.0012f,.27f,1.93f);
        play(.32f,.19f+.13f*sat(k),235,593,.23f,1.42f,.86f,-pan*.57f,.004f,.74f,3.3f);break;
    case Event::Draft:air(.12f,.83f);break;
    case Event::Pass:air(.082f,.479f,.56f);break;
    case Event::Lead:play(.241f,.11f,965,-539,.78f,.51f,.39f);break;
    case Event::Ring:play(.336f,.178f,1481,-759,.93f,.31f,.62f);air(.103f,.36f);break;
    case Event::Miss:play(.214f,.11f,102,122,.84f,1.23f,.43f);break;
    case Event::Sector:case Event::LastLap:case Event::Lap:
        play(.344f,.121f,913,184,.86f,.51f,.47f);break;
    case Event::Record:play(.74f,.158f,1335,-918,.65f,.94f,.39f);break;
    case Event::Finish:air(.32f,1.92f);play(1.42f,.199f,39,115,.86f,2.51f,.119f);break;
    }
}
Stereo Mixer::mixFrame(){
    const auto& a=current;
    float l=left.rush(a),r=right.rush(a);
    float engine=turbine(pilot,false);
    float partner=a.pair>.0001f?turbine(guest,true):0;
    float near=step(nearRotor,(112+168*a.velocity)*(1.f+.41f*a.doppler));
    float flyby=near*.059f+.035f*std::sin(nearRotor*3+.3f)+.28f*right.low.value+.17f*left.mid.value;
    l+=engine*(1.f-.13f*a.sway)+flyby*a.passL;
    r+=engine*(1.f+.13f*a.sway)+flyby*a.passR;
    if(a.pair>.0001f){
        l+=a.pair*(partner*.22f-engine*.17f);
        r+=a.pair*(partner*.83f-engine*.78f);
    }
    for(auto& s:voices)if(s.life>s.elapsed){
        float v=s.next(right.random());l+=v*(1.f-s.pan);r+=v*(1.f+s.pan);
    }
    float wetL=left.reflect(l,a.underground,2797),wetR=right.reflect(r,a.underground,3529);
    wetFilterL+=.0072f*(wetL-wetFilterL);wetFilterR+=.0072f*(wetR-wetFilterR);
    V2 score=arrangement.sample();
    return Stereo{wetL-wetFilterL,wetR-wetFilterR}*(a.effects*1.43f)+Stereo{score.x,score.y}*(a.music*1.31f);
}
void Mixer::render(float* buffer,int frames){
    read();
    for(int i=0;i<frames;++i){
        if(!(i%8)){
            #define MOVE(x) current.x+=(target.x-current.x)*.008f
            MOVE(gain);MOVE(music);MOVE(effects);MOVE(throttle);MOVE(velocity);MOVE(boost);MOVE(drift);
            MOVE(brake);MOVE(sway);MOVE(air);MOVE(transit);MOVE(draft);MOVE(underground);MOVE(wet);
            MOVE(surf);MOVE(passL);MOVE(passR);MOVE(doppler);MOVE(motor);
            MOVE(pair);MOVE(guestVelocity);MOVE(guestGas);MOVE(guestBoost);MOVE(guestBrake);MOVE(guestAir);MOVE(guestDrift);MOVE(guestScale);
            #undef MOVE
            current.scale+=(target.scale*(1.f+std::array<float,4>{0,.16f,-.16f,.069f}[target.model])-current.scale)*.008f;
        }
        Stereo v=mixFrame()*current.gain;
        buffer[i*2]=limit(v.l);buffer[i*2+1]=limit(v.r);
    }
}
} // namespace tide
