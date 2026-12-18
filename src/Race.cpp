#include "Race.hpp"
#include <numeric>

namespace tide {
Pose LapRecord::at(float time)const{
    if(frames.empty())return {};
    float i=clamp(time*samplesPerSec,0.f,float(frames.size()-1));
    int l=int(i),r=std::min(l+1,int(frames.size())-1);
    return interpolate(frames[l],frames[r],i-l);
}
float LapRecord::delta(float s,float sec)const{
    if(!valid())return 0;
    auto it=std::lower_bound(frames.begin(),frames.end(),s,[](const Pose& a,float b){return a.s<b;});
    if(it==frames.end())return sec-seconds;
    if(it==frames.begin())return 0;
    float u=(s-(it-1)->s)/std::max(.001f,it->s-(it-1)->s);
    return sec-(float(it-frames.begin()-1)+u)/samplesPerSec;
}
Race::Race(const Track& t,RaceChoice race,const LapRecord *pb):config(race),track(t){
    config.hull=clamp(config.hull,0,chassis-1);
    config.level=clamp(config.level,0,divisions-1);
    config.paint=clamp(config.paint,0,palettes-1);
    config.laps=config.knockout()?4:config.mode==Mode::Rush?1:clamp(config.laps,1,5);
    if(pb&&pb->course==track.id&&pb->valid())ghost=*pb;
    if(config.mode==Mode::Trial)displayBest=ghost.seconds;
    ringStates.resize(track.rings.size());
    std::iota(order.begin(),order.end(),0);
    // Starting places alternate sides, with the human on the third row.
    for(int i=0;i<grid;i++){
        Car& c=cars[i];
        c.pilot=i;c.hull=i?lineup[i].hull:config.hull;
        c.paint=i?lineup[i].paint:config.paint;
        if(i&&c.paint==config.paint)c.paint=0;
        if(config.duel()&&i==1){
            c.hull=clamp(config.guestHull,0,chassis-1);
            c.paint=clamp(config.guestPaint,0,palettes-1);
        }
        c.slot=i==0?5:((i-1)*3+track.id*2)%7;
        if(i&&c.slot>=5)++c.slot;
        if(config.rolling())c.slot=0;
        if(config.duel())c.slot=i;
        c.s=-float(c.slot/2)*14.f-(c.slot%2?3.f:0.f);
        if(config.duel())c.s=-3.f;
        c.x=config.rolling()?0.f:(c.slot%2?4.65f:-4.65f);
        c.navLane=c.x;
        c.energy=config.rolling()?80.f:58.f;
        c.position=c.slot+1;
    }
    rank();oldPosition=cars[0].position;
}
void Race::show(const char *label,std::string detail,float seconds,uint32_t tint){
    callout=label;callSub=std::move(detail);callDuration=seconds;callAge=0;callColor=tint;
}
void Race::skipIntro(){
    if(phase==Phase::Intro){phase=Phase::Count;stage=0;emit(Event::Count,.68f);}
}
void Race::startLapRecord(){
    lapRecord={track.id,config.hull,config.paint,0,{}};
    lapRecord.frames.reserve(3800);lapFrameTick=0;
    Pose p=cars[0].pose();p.s=0;lapRecord.frames.push_back(p);
}
void Race::recordFrame(){
    ReplayFrame f;f.time=(float)elapsed;
    for(int i=0;i<count();i++)f.poses[i]=cars[i].pose();
    replay.push_back(f);
    // Keep at least the final three minutes of a race.
    while(replay.size()>size_t(samplesPerSec*180+1))replay.pop_front();
}
ReplayFrame Race::sample(float time)const{
    if(replay.empty())return {};
    auto it=std::lower_bound(replay.begin(),replay.end(),time,[](const ReplayFrame& a,float v){return a.time<v;});
    if(it==replay.end())return replay.back();
    if(it==replay.begin())return replay.front();
    auto &a=*(it-1),&b=*it;
    float u=sat((time-a.time)/std::max(1e-5f,b.time-a.time));
    ReplayFrame out;out.time=time;
    for(int i=0;i<count();++i)out.poses[i]=interpolate(a.poses[i],b.poses[i],u);
    return out;
}
Pose Race::ghostPose()const{
    Pose p=targetGhost().at(lapClock());p.s+=cars[0].completed*track.length;
    return p;
}
int Race::medal()const{
    if(config.mode==Mode::Rush){
        float share=float(collected)/std::max(1,int(track.rings.size()));
        return share>=.90f?3:share>=.70f?2:share>=.50f?1:0;
    }
    if(config.mode==Mode::Trial){
        if(!cars[0].best)return 0;
        float pace=track.length/cars[0].best;
        return pace>=113.f?3:pace>=99.f?2:pace>=84.f?1:0;
    }
    return resultRank()<=3?4-resultRank():0;
}
Input Race::autopilot(int id,const Settings& settings,float skill){
    Car& c=cars[id];const auto &h=hulls[c.hull];
    float v=c.speed,absV=std::max(44.f,v),s=c.s;
    const bool user=driving(id);
    const float speedBias=(user?1.f:lineup[id].talent);
    float handling=c.finish?.76f:(!user?std::array<float,3>{.814f,.884f,.978f}[config.level]*speedBias:skill);
    float k=track.curve(s+v*.22f),k1=track.curve(s+v*.82f+14),k2=track.curve(s+v*1.43f+25);
    float kMax=std::max(std::abs(k)*.85f,std::max(std::abs(k1),std::abs(k2)*.81f));
    float time=float(elapsed);
    c.decision-=tick;
    if(c.decision<=0){
        c.decision=(.096f+.032f*((id+runTicks/15)%4))*(1.3f-handling*.5f);
        float target=clamp(k1*1000.f+k*500.f-k2*830.f,-8.8f,8.8f);
        float laneNoise=std::sin(id*8.142f+.87f*time+.7f*config.course)+.44f*std::cos(time*1.3f+id*2);
        target+=laneNoise*std::max(1.f,5.1f-(handling-.78f)*12);
        auto p=track.nextPad(s);
        float gap=wrap(p->s-s,track.length);
        float willingness=.58f+.35f*std::sin(p->s+id*13.572f);
        if(gap<absV*1.48f+23 && (user || willingness<(.32f+config.level*.196f)))
            target=lerp(target,p->x,smooth(1.6f,.54f,gap/absV));
        if(id==0&&config.mode==Mode::Rush&&ringIndex<(int)track.rings.size()){
            const auto &r=track.rings[ringIndex];
            target=lerp(target,r.x,smooth(1.6f,.56f,(r.s-s)/absV));
        }
        // Avoid close rivals by choosing the less occupied side.
        if(time<2.8f&&count()>1)target=lerp((c.slot%2?5.7f:-5.7f),target,smooth(1.2f,2.8f,time));
        if(!c.finish)for(int i=0;i<count();++i){
            if(i==id||cars[i].cutAt>0)continue;
            const Car& o=cars[i];
            float g=track.signedGap(o.s,s);
            if(g<-5.f||g>40.f||o.finish)continue;
            float w=smooth(40,9,g)*smooth(7.f,2.f,std::abs(target-o.x));
            if(w>.001f){
                int dir=c.x<o.x?-1:1;
                if(std::abs(o.x)>7)dir=o.x>0?-1:1;
                target+=w*(o.x+dir*5.8f-target);
            }
        }
        c.navLane=clamp(target,-11.f,11.f);
        c.risk=std::sin(s*.0048f+id*2.4f)+std::cos(time*.47f+id*3.2f);
    }
    float boostMargin=std::abs(c.x)+std::abs(c.heading)*14;
    float pace=handling*(1.016f+.021f*c.risk)*h.speed;
    if(user)pace=h.speed*1.08f;
    float target=std::min(pace,152.f-smooth(.003f,.013f,kMax)*69.f/h.agility);
    target-=std::max(0.f,boostMargin-11.f)*2.f;
    if(c.finish)target=78;
    Input control;
    float accelerate=sat((target-v+6)*.115f);
    control.gas=accelerate;
    control.brake=sat((v-target-10)*.061f)*smooth(.004f,.009f,kMax);
    control.drift=v>62.f&&std::abs(k)>.0046f && (user||config.level>0)&&!c.finish&&std::abs(c.navLane-c.x)<8.5f;
    float assist=!user?.51f:std::array<float,3>{.07f,.53f,.86f}[settings.assist];
    float steerEff=h.agility*(.89f+.28f*sat(v/100.f));
    float lateralAim=clamp((c.navLane-c.x)*2.08f,-23.f,23.f);
    float desiredHeading=lateralAim/absV;
    float correction=desiredHeading*(control.drift?3.65f:4.45f)+(desiredHeading-c.heading)*3.1f;
    control.turn=clamp((correction+(1.f-assist)*v*k)/(steerEff*(control.drift?1.28f:1.f)),-1.f,1.f);
    if(user)control.turn=clamp(control.turn*100.f/settings.sensitivity,-1.f,1.f);
    bool can=!c.finish&&kMax<.0059f&&boostMargin<11.5f&&v>51.f&&c.burst<.27f;
    control.boost=can&&(c.energy>(c.pushing?5.f:50.f+(user?0:id)*2.f))&&(user||config.level==2||c.risk>(config.level==1?-.18f:.92f));
    if(can&&(s>track.length*config.laps-385||(config.knockout()&&timeLeft()<2.3f&&c.position>=activeCount()-1)))control.boost=true;
    if(control.boost||c.boost>.1f||c.burst>0)control.gas=1;
    if(!user&&v>pace+6.f&&c.boost<.15f)control.brake=std::max(control.brake,sat((v-pace-6.f)*.021f)*(.65f-.23f*config.level));
    return control;
}
void Race::simulate(int id,Input in,const Settings& settings){
    Car& c=cars[id];const auto &spec=hulls[c.hull];const bool human=driving(id)&&!c.finish;
    source=human?id:-1;
    float& motion=id==1?guestShake:shake;
    const float dt=tick;
    Frame f=track.at(c.s);
    float v=c.speed;
    float assist=human?std::array<float,3>{.07f,.53f,.86f}[settings.assist]:.51f;
    if(human&&settings.autoThrottle&&in.brake<.15f)in.gas=1;
    in.gas=sat(in.gas);in.brake=sat(in.brake);
    in.turn=clamp(in.turn*(human?settings.sensitivity*.01f:1.f),-1.f,1.f);
    c.throttle=expTo(c.throttle,in.gas,14,dt);c.brake=expTo(c.brake,in.brake,16,dt);
    c.wheel=expTo(c.wheel,in.turn,((c.wheel*in.turn<0)?17.f:11.f)*spec.agility,dt);
    c.wallLock=std::max(0.f,c.wallLock-dt);c.burst=std::max(0.f,c.burst-dt);
    c.contact=approach(c.contact,0,dt*3.25f);c.boostLock=std::max(0.f,c.boostLock-dt);
    float wake=0;
    for(int j=0;j<count();j++)if(id!=j&&!cars[j].finish&&!cars[j].cutAt){
        const Car& o=cars[j];float gap=track.signedGap(o.s,c.s);
        if(gap>5 && gap<60 && std::abs(c.air-o.air)<3.5f){
            wake=std::max(wake,smooth(60,27,gap)*smooth(6.6f,2.5f,std::abs(c.x-o.x))*smooth(30,65,v));
        }
    }
    float oldDraft=c.draft;
    c.draft=expTo(c.draft,wake,wake>c.draft?4.85f:2.8f,dt);
    if(human&&oldDraft<.79f&&c.draft>=.79f&&callAge>1.75f){
        emit(Event::Draft);show("尾流加速","能量回收",.95f);
    }
    c.drifting=in.drift&&v>40.f&&c.air<.35f&&
        (std::abs(c.wheel)>.1f||std::abs(f.k)>.0026f||c.driftTime>0);
    c.drift=expTo(c.drift,c.drifting?1.f:0.f,c.drifting?9.3f:6.6f,dt);
    float match=std::abs(f.k)>.0017f&&f.k*c.wheel>0?1.f:.37f;
    float driftPower=c.drifting?(smooth(.0012f,.0053f,std::abs(f.k))*.8f+smooth(.14f,.6f,std::abs(c.wheel))*.5f)*match:0;
    if(c.drifting){
        c.driftTime+=dt;
        c.driftHeat=sat(c.driftHeat+dt*driftPower*1.08f*spec.overdrive);
        c.driftMeters+=v*dt;
    }else if(c.driftTime>0){
        if(c.driftHeat>.24f&&c.driftTime>.29f&&c.contact<.1f){
            float heat=c.driftHeat;
            c.burst=std::max(c.burst,.24f+.74f*heat);
            if(heat>.82f)++c.perfects;
            c.energy=std::min(100.f,c.energy+heat*15.f);
            if(human){
                emit(Event::Drift,heat);
                show(heat>.82f?"完美漂移":"出弯加速",fmt("能量  +%d",int(heat*15.f+.5f)),.92f,0xffdb88);
            }
        }
        c.driftHeat=0;c.driftTime=0;
    }
    bool spend=in.boost&&c.boostLock<=0&&c.energy>(c.pushing?.06f:6.f)&&v>12.f&&in.brake<.5f;
    if(spend){
        if(!c.pushing&&human){emit(Event::Boost);motion=std::max(motion,.18f);}
        c.energy=std::max(0.f,c.energy-28.4f*dt);c.boostSeconds+=dt;
        if(c.energy<=.06f){c.boostLock=.75f;if(human)emit(Event::Empty);}
    }else{
        c.energy=std::min(100.f,c.energy+dt*(1.25f+10.f*c.draft+driftPower*16.2f+4.f*sat(c.air))*smooth(12,60,v));
    }
    c.pushing=spend;
    c.boost=expTo(c.boost,spend||c.burst>0?1.f:0.f,spend||c.burst>0?14.f:4.f,dt);
    // Frenet-frame dynamics: yaw relative to the road tangent, lateral slip,
    // and the shorter distance on the inside of a turn all affect lap time.
    float bend=f.k*v;
    float steering=c.wheel*spec.agility*(.89f+.28f*sat(v/100))*(1+.31f*c.drift);
    float gravity=-f.grade*8.5f;
    float centre=assist*smooth(4.6f,15.f,std::abs(c.x))*sign(c.x)*(.12f+assist*.13f);
    float friction=(4.54f-1.28f*c.drift)*spec.grip;
    float yawForce=steering-(1-assist)*bend-centre;
    float env=smooth(0,24,v);
    c.heading+=dt*(yawForce*env-friction*c.heading);
    c.heading=clamp(c.heading,-.52f,.52f);
    float targetLat=v*std::sin(c.heading);
    c.lateral=expTo(c.lateral,targetLat,lerp(14.f,6.f,c.drift)*spec.grip,dt);
    if(v<.2f)c.lateral=0;
    float cap=spec.speed+spec.overdrive*(c.boost*34.f)+c.draft*8.3f;
    float drag=3.45f+sq(v/spec.speed)*10.f;
    float accel=(28.f+18.f*sat(1-v/spec.speed))*spec.accel*in.gas;
    if(c.boost>.05f)accel+=c.boost*32;
    float cornerLoss=std::abs(c.heading)*8.f+c.drift*(6.7f+std::abs(bend)*3.8f);
    float a=accel-drag-cornerLoss-in.brake*59.f+gravity;
    if(v>cap)a=std::min(a,-7.f-(v-cap)*.89f);
    else a=std::min(a,(cap-v)*2.5f);
    if(in.gas<.1f&&c.boost<.1f)a=std::min(a,-5.8f-.095f*v-in.brake*42.f);
    if(v<.85f&&!in.gas&&c.boost<.1f)a=-30.f;
    c.speed=clamp(v+a*dt,0.f,170.f);c.peak=std::max(c.peak,c.speed);
    float travel=c.speed*std::cos(c.heading)*dt/clamp(1.f-c.x*f.k,.77f,1.23f);
    float prev=c.s;c.s+=travel;
    c.x+=c.lateral*dt;
    float limit=f.half-2.12f;
    if(std::abs(c.x)>limit){
        int side=c.x<0?-1:1;c.x=side*limit;
        float hit=sat(std::abs(c.lateral)*.034f);
        if(c.wallLock<=0&&v>4.f){
            c.speed*=1.f-.046f-.151f*hit;c.contact=std::max(.2f,hit);
            ++c.hits;c.burst=0;c.driftHeat=0;c.wallLock=.56f;
            if(human){
                impactSide=float(side);motion=std::max(motion,.3f+hit*.6f);
                emit(hit>.41f?Event::Impact:Event::Brush,hit);
            }
        }else if(v>20)c.speed=std::max(20.f,c.speed-20.f*dt);
        c.heading=-side*(.046f+.105f*hit);c.lateral=-side*std::max(2.f,hit*9.5f);
    }
    if(c.flyTime>0){
        c.flyTime=std::max(0.f,c.flyTime-dt);
        float u=1-c.flyTime/c.flyDuration;
        c.air=4.f*c.flightH*u*(1-u);c.airMeters+=travel;
        if(c.flyTime<=0&&human){motion=std::max(motion,.32f);emit(Event::Land);}
    }
    if(!c.finish&&c.air<.32f){
        const Pad* p=track.nextPad(prev);
        if(wrap(p->s-prev,track.length)<=travel+.000002f&&std::abs(c.x-p->x)<p->half+.6f){
            c.energy=std::min(100.f,c.energy+(p->jump?21.f:13.f));
            c.burst=std::max(c.burst,p->jump?1.34f:.92f);c.speed=std::min(158.f,c.speed+6.f);
            ++c.padCount;
            if(p->jump){
                c.flightH=3.6f+1.65f*sat(c.speed/130.f);
                c.flyDuration=c.flyTime=1.23f+sat(c.speed/140.f)*.34f;
            }
            if(human){
                motion=std::max(motion,.23f);
                emit(p->jump?Event::Air:Event::Pad);
                if(config.mode!=Mode::Rush&&callAge>.9f)show(p->jump?"跃升":"增压带",p->jump?"能量  +21":"能量  +13",.9f,0x9bffdf);
            }
        }
    }
    float driftSide=std::abs(c.wheel)>.1f?c.wheel:clamp(bend*1.5f,-1.f,1.f);
    float lean=-(.21f*c.wheel+.21f*bend+.10f*c.drift*driftSide)*env;
    c.yaw=expTo(c.yaw,c.heading+.105f*c.wheel*env+c.drift*.47f*driftSide,11,dt);
    c.bank=expTo(c.bank,clamp(lean,-.44f,.44f),8.7f,dt);
    c.nose=expTo(c.nose,(c.flyTime>0?(.19f*(c.flyTime/c.flyDuration*2-1)):0)+clamp(a*.00125f,-.058f,.055f),8,dt);
    if(!c.finish&&!(config.duel()&&resultSet)&&c.s>=track.length*(c.completed+1)){
        float traversed=(c.s-track.length*(c.completed+1))/std::max(1e-6f,travel);
        lapLine(id,float(elapsed)-dt*sat(traversed));
    }
    if(human&&config.mode==Mode::Rush)gates(prev);
    source=-1;
}

void Race::gates(float prev){
    if(ringIndex>=int(track.rings.size()))return;
    auto ring=track.rings[ringIndex];
    if(cars[0].s<ring.s||prev>ring.s)return;
    bool pass=std::abs(cars[0].x-ring.x)<5.35f;
    ringStates[ringIndex++]=pass?1:-1;
    if(pass){
        ++collected;++combo;highCombo=std::max(highCombo,combo);
        lastScore=100+10*std::min(combo-1,10);score+=lastScore;
        ringFlash=1;emit(Event::Ring,std::min(combo,10)*.1f);
        show(fmt("+%d",lastScore).c_str(),fmt("连击  × %02d",combo),.82f,0xffd468);
        cars[0].energy=std::min(100.f,cars[0].energy+9.f);
    }else{
        ringFlash=-1;combo=0;emit(Event::Miss);
        show("错过光环","连击中断",.72f,0xff875f);
    }
}
void Race::collide(){
    for(int i=0;i<count();i++)for(int j=i+1;j<count();j++){
        Car& a=cars[i];Car& b=cars[j];
        if(a.finish||b.finish||a.cutAt||b.cutAt)continue;
        float ds=track.signedGap(a.s,b.s);
        float dx=a.x-b.x;
        if(std::abs(ds)>6.9f||std::abs(dx)>4.25f||std::abs(a.air-b.air)>1.35f)continue;
        float overlap=4.25f*(1.f-sq(ds/6.9f)*.77f)-std::abs(dx);
        if(overlap<0)continue;
        float side=dx>=0?1:-1;
        float impulse=clamp(1.2f+overlap*6.f+std::abs(a.speed-b.speed)*.22f,1.35f,10.f);
        float lim=track.at(a.s).half-2.17f;
        a.x=clamp(a.x+side*overlap*.46f,-lim,lim);b.x=clamp(b.x-side*overlap*.46f,-lim,lim);
        if((a.lateral-b.lateral)*side<impulse*.5f){
            a.lateral+=side*impulse;b.lateral-=side*impulse;
            a.heading+=side*.019f;b.heading-=side*.019f;
        }
        if((a.speed-b.speed)*ds<0&&std::abs(a.speed-b.speed)>2.f&&std::abs(ds)>3.3f){
            float k=(b.speed-a.speed)*.105f;
            a.speed+=k;b.speed-=k;
        }
        if(!i&&a.contact<.02f&&b.contact<.02f){
            emit(Event::Bump,sat(impulse*.12f));shake=std::max(shake,.21f);impactSide=-side;
            if(config.duel())guestShake=std::max(guestShake,.21f);
        }
        a.contact=std::max(a.contact,.39f);b.contact=std::max(b.contact,.39f);
    }
}
void Race::lapLine(int id,float time){
    Car& c=cars[id];c.last=time-c.lapStart;
    if(!c.best||c.last<c.best)c.best=c.last;
    ++c.completed;
    if(id==0){
        newLapTime=c.last;splits.push_back(c.last);
        if(config.mode==Mode::Trial){
            lapRecord.seconds=c.last;auto p=c.pose();p.s=track.length;
            if(lapRecord.frames.back().s<track.length)lapRecord.frames.push_back(p);
            if(!displayBest||c.last<displayBest){
                displayBest=c.last;newRecord=lapRecord;
                bestChanged=1;recordReady=true;emit(Event::Record);
            }else bestChanged=0;
            if(c.completed<config.laps)startLapRecord();
        }
    }
    if(c.completed==config.laps){
        c.finish=time;
        if(config.duel()&&!finishLimit){finishLimit=time+duelGrace;emit(Event::Lap);}
    }else{
        c.lapStart=time;
        if(driving(id)&&!config.knockout()){
            bool final=c.completed+1==config.laps;
            emit(final?Event::LastLap:Event::Lap);
            show(bestChanged?"刷新最佳圈速":final?"最后一圈":"完成一圈",timerText(c.last),2.05f,0xffdf83);
        }
    }
}
void Race::rank(bool official){
    std::sort(order.begin(),order.begin()+count(),[&](int lhs,int rhs){
        const auto& a=cars[lhs];const auto& b=cars[rhs];
        if(a.cutAt>0||b.cutAt>0){if(!a.cutAt||!b.cutAt)return !a.cutAt;return a.cutAt>b.cutAt;}
        if(a.finish&&b.finish)return a.finish==b.finish?lhs<rhs:a.finish<b.finish;
        if(a.finish||b.finish)return a.finish!=0;
        return a.s==b.s?lhs<rhs:a.s>b.s;
    });
    for(int i=0;i<count();i++)cars[order[i]].position=i+1;
    int pos=cars[0].position;
    if(!official&&pos<oldPosition&&phase==Phase::Run)cars[0].passed+=oldPosition-pos;
    if(!official&&pos<oldPosition&&phase==Phase::Run&&elapsed>2){
        if(pos==1){emit(Event::Lead);if(callAge>1.25f)show("取得领先","P1",1.16f);}
        else if(elapsed-leadTime>1)emit(Event::Pass);
        leadTime=float(elapsed);
    }
    oldPosition=pos;
}
void Race::applyCut(){
    if(activeCount()<=1||float(elapsed)+.00001f<nextCut())return;
    rank(true);
    int last=order[activeCount()-1];
    cars[last].cutAt=float(elapsed);
    ++retired;
    if(last==0||activeCount()==1){
        cars[0].finish=float(elapsed);
    }else{
        flash=.094f;
        emit(Event::Sector);
        show("末位淘汰",fmt("%s 已出局    /    剩余 %d 艘",lineup[last].name,activeCount()),1.48f,0xffcc72);
    }
}
void Race::finish(){
    phase=Phase::Coast;stage=0;flash=.54f;
    emit(Event::Finish);resultTime=cars[0].finish;
    if(config.duel())resultTime=std::max(cars[0].finish,cars[1].finish);
    raceDistance=config.knockout()?std::max(0.f,cars[0].s):config.laps*track.length;
    if(config.mode==Mode::Rush){
        bonus=std::max(0,int((track.length/80.f-resultTime)*20.f));
        score+=bonus;
    }
    rank(true);atFinish=cars[0];resultSet=true;
}
void Race::step(Input input,const Settings& settings,Input guest){
    if(phase==Phase::Done)return;
    float prev=stage;sceneTime+=tick;stage+=tick;
    guestShake=approach(guestShake,0.f,tick*1.9f);
    shake=approach(shake,0.f,tick*1.9f);flash=approach(flash,0.f,tick*1.8f);
    ringFlash=approach(ringFlash,0,tick*2.3f);callAge+=tick;
    if(phase==Phase::Intro){
        if(stage>=4.6f)skipIntro();
        return;
    }
    if(phase==Phase::Count){
        if(int(prev)!=int(stage)&&stage<3)emit(Event::Count,.65f+.1f*stage);
        if(input.gas>.45f&&prevGas<=.45f)startPress=stage;
        prevGas=input.gas;
        if(config.duel()){
            if(guest.gas>.45f&&guestPrevious<=.45f)guestPress=stage;
            guestPrevious=guest.gas;
            cars[1].throttle=expTo(cars[1].throttle,guest.gas,12,tick);
        }
        cars[0].throttle=expTo(cars[0].throttle,input.gas,12,tick);
        if(stage+1.e-4f<3.f)return;
        phase=Phase::Run;elapsed=0;stage=0;flash=.19f;
        for(int i=0;i<count();i++){
            auto& c=cars[i];
            if(config.rolling())c.speed=98;
            else if(i&&config.duel()){
                if(guest.gas>.45f&&guestPress>=2.28f&&guestPress<=2.96f){
                    c.burst=1.1f;c.speed=14.f;guestLaunch=1;source=1;emit(Event::Perfect);source=-1;
                }
            }else if(i){c.speed=1+(grid-i)*.7f;c.burst=config.level==2?.45f:0;}
            else if(input.gas>.45f&&startPress>=2.28f&&startPress<=2.96f){
                c.burst=1.1f;c.speed=14.f;perfectLaunch=1;
                source=0;emit(Event::Perfect);source=-1;show("完美起步","起步增压",1.45f,0xffd574);
            }
        }
        if(config.mode==Mode::Trial)startLapRecord();
        emit(Event::Launch);recordFrame();
        return;
    }
    if(phase==Phase::Coast&&stage>3.15f){phase=Phase::Done;return;}
    ++runTicks;elapsed=runTicks/120.;
    std::array<Input,grid> controls;
    for(int i=0;i<count();i++)if(!i||!cars[i].cutAt)
        controls[i]=driving(i)&&!cars[i].finish?(i?guest:input):autopilot(i,settings);
    for(int i=0;i<count();i++)if(!i||!cars[i].cutAt)simulate(i,controls[i],settings);
    collide();
    if(phase==Phase::Run){
        if(config.mode==Mode::Trial&&!cars[0].finish){
            if(++lapFrameTick%sampleTicks==0){
                auto p=cars[0].pose();p.s-=cars[0].completed*track.length;
                lapRecord.frames.push_back(p);
            }
            if(targetGhost().valid())deltaBest=targetGhost().delta(cars[0].s-cars[0].completed*track.length,lapClock());
        }
        if(runTicks%6==0)rank();
        if(config.knockout())applyCut();
        if(config.duel()){
            if((cars[0].finish&&cars[1].finish)||(finishLimit&&elapsed>=finishLimit))finish();
        }else if(cars[0].finish)finish();
    }
    if(runTicks%sampleTicks==0)recordFrame();
}
} // namespace tide
