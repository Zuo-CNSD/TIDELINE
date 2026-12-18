#include "Interface.hpp"
#include "Missions.hpp"
namespace tide {
using namespace palette;
namespace {
constexpr Color glass{0x051222,.71f};
const char* replayLens[]={"导播","追尾","环绕","路侧","俯瞰"};
const char* filterName[]={"原色","暖阳","银盐","冷调"};
std::string cupName(int pos){return std::array<const char*,4>{"","冠军","亚军","季军"}[clamp(pos,0,3)];}
}
void Interface::prism(const Shot& shot,const Race& race){
    const Camera& cam=shot.cam;auto& track=race.track;auto& player=race.cars[0];
    if(game->settings().showNames&&race.phase==Phase::Run){
        std::vector<V2> shown;
        for(int i=1;i<race.count();i++){
            auto& car=race.cars[i];if(car.cutAt>0)continue;float gap=track.signedGap(car.s,player.s);
            if(std::abs(gap)>137.f||(!game->reverse&&gap<-1.35f))continue;
            auto p=project(cam,track.at(car.s).at(car.x,car.air+3.71f),h);
            if(!p.visible||p.depth<7.f||p.xy.x<69.f||p.xy.x>w-69.f||p.xy.y<145.f||p.xy.y>h*.73f)continue;
            float opacity=smooth(138,74,p.depth)*smooth(6.f,13.f,p.depth);
            float x=p.xy.x,y=p.xy.y;
            for(auto& a:shown)if(std::abs(x-a.x)<95&&std::abs(y-a.y)<37.f)y=a.y-40.f;
            if(y<136.f)continue;
            shown.push_back({x,y});
            Color tint(paints[car.paint].primary);
            c.slash(x-46,y-43,88,24,5,ink.alpha(.76f*opacity));c.slash(x-46,y-43,24,24,5,tint.alpha(opacity));
            c.text(fmt("%d",car.position),x-32,y-31,16,Number,(car.paint==1||car.paint==3||car.paint==6?milk:ink).alpha(opacity),Center);
            c.text(lineup[i].call,x+11,y-31,14,Bold,milk.alpha(opacity),Center,.46f);
            c.tri({x-4.7f,y-12},{x+4.7f,y-12},{x,y-6},milk.alpha(.96f*opacity));
        }
    }
    if(race.phase!=Phase::Run||game->reverse)return;
    if(race.config.mode==Mode::Rush&&race.ringIndex<int(track.rings.size())){
        const Ring& gate=track.rings[race.ringIndex];
        auto pt=project(cam,track.at(gate.s).at(gate.x,8.19f),h);
        float d=gate.s-player.s;
        if(d>16.f&&pt.visible){
            float x=clamp(pt.xy.x,121.f,w-121.f),y=clamp(pt.xy.y-38.f,170.f,h*.62f);
            c.slash(x-44,y-15,82,29,6,glass);
            c.text(fmt("%d m",int(d)),x,y,17,Bold,gold,Center);
            c.tri({x-8,y+22},{x+8,y+22},{x,y+29},gold);
        }
    }else if(game->settings().guide){
        auto& t=race.track;auto turn=t.nextBend(player.s+17);
        if(turn&&std::abs(turn->strength)>.0038f){
            float dist=wrap(turn->s-player.s,t.length);
            if(dist<355.f&&dist>17&&player.s+dist<t.length*race.config.laps){
                float power=smooth(355,268,dist)*smooth(17,56,dist);
                float y=98.f;float x=w*.5f;
                int degree=std::abs(turn->strength)>.0083f?3:std::abs(turn->strength)>.0051f?2:1;
                Color accent=degree==3?hot:degree==2?gold:sea;
                c.slash(x-85,y-19,162,38,8,ink.alpha(.77f*power));
                for(int j=0;j<degree;j++)c.chevron(x-41+(j-(degree-1)*.5f)*13,y,21,6,accent.alpha(power),turn->strength>0?0:pi);
                c.text(fmt("%d m",int(dist/5)*5),x+29,y,18,Bold,milk.alpha(power),Center,.6f);
            }
        }
    }
}
void Interface::meters(const Race& race){
    float right=w-50.f,bottom=h-43.f;
    const auto& p=race.cars[0];float v=p.speed;
    float xr=right-5,by=bottom-17;
    float ratio=sat(v/154.f);
    Color glow=p.boost>.54f?Color(0x77f6ff):sea;
    // Engine revs, velocity and stored boost are separate readouts.
    c.slash(xr-277,by-132,273,157,30,Color(0x051421,.57f));
    c.slash(xr-277,by+27,273,2.5f,0,glow.alpha(.61f));
    for(int j=0;j<28;++j){
        float u=j/27.f;
        float ht=lerp(8.f,17.f,u*u);
        Color value=u>.82f?hot:u>.68f?gold:milk;
        c.slash(xr-238+j*9.47f,by-122-(ht-8),6.7f,ht,ht*.28f,j<ratio*28?value:muted.alpha(.28f));
    }
    auto speed=game->speedText(v);
    c.text(speed,xr-71,by-62,103,Narrow,ink.alpha(.42f),Right,-2.6f);
    c.text(speed,xr-73,by-66,103,Narrow,milk,Right,-2.6f);
    c.text(game->settings().unitsMPH?"MPH":"KM/H",xr-9,by-42,16,Bold,muted,Right,.89f);
    if(p.boost>.12f){
        c.flashLines(xr-59,by-95,8,27,glow.alpha(p.boost),3);
    }
    float power=sat(p.energy*.01f);
    c.text("增压",xr-253,by+4,15,CN,milk,Left,.92f);
    c.text(fmt("%02d",int(p.energy+.5f)),xr-14,by+4,19,Number,power<.1f?hot:glow,Right);
    for(int i=0;i<20;i++){
        Color ink=i<20*power?glow:muted.alpha(.25f);
        if(power<.11f&&i<2)ink=hot;
        c.slash(xr-207+i*7.54f,by-3,5.97f,14,3.3f,ink);
    }
    if(p.draft>.15f){
        c.slash(xr-179,by-180,179,31,7,ink.alpha(.71f*p.draft));
        c.text("尾流充能",xr-53,by-164,16,CN,glow.alpha(p.draft),Right,.9f);
        c.flashLines(xr-41,by-171,5,14,sea.alpha(p.draft));
    }
    if(p.drift>.08f&&race.phase==Phase::Run){
        float x=w*.5f,y=h-(game->settings().camera==3?172.f:128.f);Color accent=p.driftHeat>.81f?gold:sea;
        c.slash(x-112,y,218,36,7,glass.alpha(p.drift));
        c.text(p.driftHeat>.81f?"松开漂移":"漂移蓄能",x-98,y+17,16,CN,accent.alpha(p.drift));
        for(int i=0;i<14;i++)c.slash(x-16+8*i,y+10,6.3f,15,3.2f,(i<p.driftHeat*14?accent:ghost).alpha(p.drift));
    }
}
void Interface::driving(const Shot& shot,const Race& race){
    float left=49.f,top=42.f,right=w-left;
    auto& g=*game;auto& me=race.cars[0];
    if(g.settings().camera==3&&!g.reverse){
        float x=w*.5f,y=h*.932f;
        const auto& hull=hulls[me.hull];
        Color beam(paints[me.paint].glow);
        c.emblem(x-21,y-16,42,milk,hot);
        c.text(hull.english,x-49,y,18,Racer,milk,Right,.7f);
        c.text(std::string("N°  ")+hull.number,x+47,y,17,Mono,beam);
        for(int d:{-1,1})for(int i=0;i<10;++i){
            float a=46.f+9.5f*i;
            float fill=d==1?me.throttle:me.boost;
            c.slash(x+d*a-3,y+24,6.f,6.2f,2.f,i<fill*10?beam:muted.alpha(.28f));
        }
        c.ring({w*.5f,h*.51f},11,1.52f,milk.alpha(.48f),32);
        c.stroke({w*.5f-42,h*.51f},{w*.5f-17,h*.51f},2,milk.alpha(.46f));
        c.stroke({w*.5f+42,h*.51f},{w*.5f+17,h*.51f},2,milk.alpha(.46f));
    }
    c.vertical(0,0,w,177,ink.alpha(.71f),none);
    c.vertical(0,h-212,w,212,none,ink.alpha(.45f));
    prism(shot,race);
    float x=left-7,y=top-4;
    float headWidth=race.config.mode==Mode::Rush?309:245;
    c.slash(x,y,headWidth,101,18,glass);
    c.slash(x,y,5.2f,101,18,sea);
    if(race.config.mode==Mode::Trial){
        c.text("计时挑战",x+34,y+26,16,CN,sea,Left,2);
        c.text(timerText(race.lapClock()),x+25,y+66,39,Narrow,milk,Left,.2f);
        if(race.targetGhost().valid()){
            float delta=race.deltaBest;
            c.slash(x-4,y+109,199,34,7,glass);
            c.text("对比",x+9,y+126,14,CN,muted);
            c.text(fmt("%+.3f",delta),x+178,y+126,20,Mono,delta>0?hot:sea,Right);
        }
    }else if(race.config.mode==Mode::Rush){
        c.text("光环",x+38,y+26,16,CN,gold,Left,1.6);
        c.text(fmt("%02d",race.collected),x+24,y+69,56,Narrow,milk);
        c.text(fmt("/ %d",int(race.track.rings.size())),x+100,y+76,24,Number,muted);
        c.box(x+158,y+19,1.4f,64,ghost);
        c.text("积分",x+187,y+26,16,CN,gold);
        c.text(fmt("%05d",race.score),x+181,y+67,33,Narrow,milk);
        if(race.combo>1){
            c.slash(x-6,y+107,148,35,6,glass);
            c.text(fmt("连击   ×  %02d",race.combo),x+10,y+125,18,CN,gold);
        }
    }else{
        c.text("名次",x+100,y+28,16,CN,muted,Left,2);
        c.text(fmt("%d",me.position),x+31,y+52,83,Narrow,milk);
        c.text(fmt("/  %d",race.activeCount()),x+91,y+68,32,Number,sea,Left,.9f);
        c.box(x+154,y+18,1.2f,64,ghost);
        if(race.config.knockout()){
            bool warning=me.position==race.activeCount();
            c.text("淘汰",x+174,y+28,16,CN,muted,Left,.74f);
            c.text(fmt("%.1f",race.timeLeft()),x+171,y+68,30,Number,warning?hot:gold);
            if(warning&&race.phase==Phase::Run){
                c.slash(x-6,y+147,187,31,8,hot);
                c.text("当前末位   /   超车",x+91,y+162,16,CN,milk,Center,.6f);
            }
        }else{
            c.text("圈数",x+174,y+28,16,CN,muted,Left,.74f);
            c.text(fmt("%d/%d",race.lap(),race.config.laps),x+171,y+68,30,Number,milk);
        }
        int rank=me.position;
        if(rank>1){
            auto& lead=race.cars[race.order[rank-2]];
            float gap=std::max(0.f,lead.s-me.s);
            c.slash(x-5,y+108,196,30,6,glass);
            c.text(lineup[lead.pilot].call,x+9,y+123,15,Bold,muted,Left,1.2f);
            c.text(fmt("+%d m",int(gap)),x+175,y+123,16,Mono,milk,Right);
        }
    }
    // The horizontal progress rule also marks the two sector timing lines.
    float length=std::min(405.f,w*.28f);
    c.box(w*.5f-length*.5f,top+3,length,3.3f,Color(0xf7fbff,.33f));
    c.box(w*.5f-length*.5f,top+3,length*race.progress(),3.3f,sea);
    if(race.config.knockout()){
        for(int i=0;i<=grid-2;i++){
            float t=(Race::graceTime+Race::cutInterval*i)/Race::survivalTime;
            c.box(w*.5f+length*(t-.5f)-1.3f,top-1,2.6f,12,i<race.retired?sea:gold);
        }
    }else for(int i=0;i<=race.config.laps*3;i++){
        float x=w*.5f-length*.5f+length*i/(race.config.laps*3);
        if(i%3==0)c.box(x-1,top,2.5f,10,milk);
        else c.box(x-1,top+1,1.24f,7,milk.alpha(.54f));
    }
    c.diamond(w*.5f-length*.5f+length*race.progress(),top+4,6,sea);
    c.slash(right-304,top-7,280,97,18,glass);
    c.text("用时",right-264,top+21,16,CN,muted);
    c.text(timerText(race.clock()),right-35,top+22,32,Number,milk,Right,.3f);
    c.text(race.config.knockout()?"决胜时刻":"最佳圈",right-273,top+64,15,CN,muted);
    float best=race.config.knockout()?Race::survivalTime:race.config.mode==Mode::Trial?race.displayBest:me.best;
    c.text(timerText(best),right-43,top+65,21,Mono,sea,Right);
    if(race.config.career()){
        const auto& goal=missions[race.config.episode].goal[0];
        bool met=goal.met(race);
        float k=right-314,y=top+98;
        c.slash(k,y,294,46,8,glass);
        star(k+24,y+23,11,met?gold:muted);
        c.fitted(goal.title(g.settings().unitsMPH),k+45,y+23,16,150,CN,milk);
        c.fitted(goal.result(race,g.settings().unitsMPH),k+278,y+23,16,83,Bold,met?gold:sea,Right);
    }
    Rect pause{w-49,top-7,37,41};
    c.slash(pause.x,pause.y,pause.w,pause.h,7,glass);
    c.box(pause.x+14,pause.y+11,4,18,milk);c.box(pause.x+23,pause.y+11,4,18,milk);
    add(pause,Act::Resume,-1);
    c.horizontal(0,h-260,340,260,ink.alpha(.22f),none);
    trackMap(race.track,{left+17,h-265,211,202},Color(0xe1eef4,.9f),&race);
    c.text(race.track.info().title,left+118,h-34,17,CN,milk,Center,2.32f);
    meters(race);
    if(g.reverse){c.slash(w*.5f-76,h-98,146,36,8,glass);c.text("后视",w*.5f,h-80,18,CN,milk,Center,2.f);}
}
void Interface::overlay(const Race& r){
    auto& g=*game;auto& me=r.cars[0];float x=w*.5f;
    bool pad=g.controllerMode;
    if(r.phase==Phase::Count||r.elapsed<.72){
        int secs=clamp(3-int(r.stage),1,3);
        bool start=r.phase==Phase::Run;
        float u=start?float(r.elapsed):wrap(r.stage,1);
        float opacity=1-smooth(start?.32f:.67f,start?.68f:1.f,u);
        float y=h*.399f;
        if(!start){
            c.circle(x,y,88,ink.alpha(.41f*opacity),64);
            c.arc({x,y},88,5,-pi*.5f,-pi*.5f+tau*(1-u),sea.alpha(opacity),90);
        }
        float sz=(start?110:138)+22*(1-smooth(0,.26f,u));
        std::string text=start?"GO":std::to_string(secs);
        c.text(text,x+4,y+5,sz,Narrow,ink.alpha(.52f*opacity),Center,-2);
        c.text(text,x,y,sz,Narrow,(start?sea:milk).alpha(opacity),Center,-2);
        if(!start){
            if(!r.config.rolling()){
                bool perfect=r.stage>=2.28f&&r.stage<=2.96f;
                std::string label=perfect?(pad?"现在按 RT":"现在按 W"):r.stage<2.28f?"最后 0.7 秒加速可完美起步":"准备";
                c.slash(x-169,y+112,332,43,9,perfect?gold:glass);
                c.text(label,x,y+134,19,CN,perfect?ink:milk,Center,1.42f);
            }else{
                c.slash(x-161,y+113,318,44,8,glass);
                c.text(r.config.mode==Mode::Rush?"穿过金色光环":"挑战最快一圈",x,y+135,20,CN,gold,Center,1.4f);
            }
            float at=x-297,bottom=g.settings().camera==3?h-157:h-69;
            c.slash(x-331,bottom-31,650,61,12,glass);
            at+=keycap(at,bottom,pad?"RT":"W","加速");at+=keycap(at,bottom,pad?"L":"A / D","转向");
            at+=keycap(at,bottom,pad?"X":"SPACE","漂移");keycap(at,bottom,pad?"A":"SHIFT","增压");
        }
        return;
    }
    if(r.phase!=Phase::Run)return;
    if(r.config.knockout()&&r.timeLeft()<3.01f){
        bool danger=me.position==r.activeCount();
        float y=h*.217f;
        c.slash(x-126,y-28,248,56,9,ink.alpha(.83f));
        c.text(danger?"小心末位":"淘汰倒计时",x-33,y,20,CN,danger?hot:milk,Center,.86f);
        c.text(fmt("%.1f",r.timeLeft()),x+67,y,33,Narrow,danger?hot:gold,Center);
    }else if(me.speed<2.f&&r.elapsed>.81&&!g.settings().autoThrottle){
        c.slash(x-134,h*.45f,263,47,9,glass);
        c.text(pad?"按住 RT 加速":"按住 W 或上方向键加速",x,h*.45f+23,19,CN,sea,Center);
    }else if(r.callAge<r.callDuration&&!r.callout.empty()){
        float a=smooth(0,.099f,r.callAge)*(1-smooth(r.callDuration-.23f,r.callDuration,r.callAge));
        float y=h*.206f-16*(1-a);
        Color col{r.callColor,a};
        c.horizontal(x-154,y-21,154,67,none,ink.alpha(.5f*a));
        c.horizontal(x,y-21,154,67,ink.alpha(.5f*a),none);
        c.text(r.callout,x+2,y+2,29,CN,ink.alpha(.74f*a),Center,2,.14f);
        c.text(r.callout,x,y,29,CN,col,Center,2,.14f);
        c.text(r.callSub,x,y+29,16,CN,milk.alpha(a),Center,.9f);
    }
    if(g.settings().guide&&!g.profile.trained&&r.elapsed>2.1&&r.elapsed<16&&me.drift<.07f&&!g.reverse){
        std::string tip=r.elapsed<6.4?(pad?"X  漂移，松开获得推力":"空格  漂移，松开获得推力"):r.elapsed<10.6?(pad?"A  按住增压":"SHIFT  按住增压"):"驶上箭头带自动加速";
        float y=g.settings().camera==3?h-154:h-64;
        c.slash(x-172,y-20,338,40,8,glass);c.text(tip,x,y,17,CN,milk,Center,.55f);
    }
}
void Interface::racing(const Shot& shot){
    auto& game=*this->game;const Race& r=*game.race;const auto& info=r.track.info();
    if(game.hideUI&&r.phase==Phase::Run)return;
    if(r.phase==Phase::Intro){
        float u=smooth(0,.37f,r.stage)*(1-smooth(3.95f,4.6f,r.stage));
        c.box(0,0,w,61*u,Color(0x000407));c.box(0,h-61*u,w,61*u,Color(0x000407));
        c.vertical(0,h-364,w,349,none,ink.alpha(.79f*u));
        float x=gutter-66*(1-u);
        if(r.config.career()){
            int id=r.config.episode;
            c.text(fmt("生涯   %02d    /    %s",id+1,missions[id].name),x+5,h-344,24,CN,gold.alpha(u),Left,1.3f);
            c.text(missions[id].goal[0].title(game.settings().unitsMPH),w-gutter,h-145,28,CN,gold.alpha(u),Right,1);
        }
        c.text(fmt("ROUND  %02d    /    %s",r.track.id+1,info.english),x+7,h-294,18,Bold,sea.alpha(u),Left,2.f);
        c.text(info.title,x,h-221,72,CN,milk.alpha(u),Left,4,.15f);
        c.text(r.config.knockout()?"末位淘汰    /    17 秒后首次淘汰":fmt("%.2f KM    /    %s    /    %d 圈",r.track.length/1000,info.weather,r.config.laps),x+3,h-147,21,CN,milk.alpha(u),Left,.78f);
        c.text(game.controllerMode?"A   跳过":"ENTER   跳过",w-gutter,h-34,16,CN,milk,Right,1.f);
        add({w-gutter-196,h-76,198,74},Act::Start,-1);
        return;
    }
    if(r.phase==Phase::Coast||r.phase==Phase::Done){
        float u=smooth(0,.45f,r.stage);
        c.box(0,0,w,64*u,ink);c.box(0,h-64*u,w,64*u,ink);
        float y=h*.6f;
        c.horizontal(0,y-84,w*.58f,159,ink.alpha(.88f*u),none);
        std::string line=r.count()>1?fmt("P%d",r.resultRank()):"FINISH";
        float span=c.text(line,gutter,y,125,Narrow,milk.alpha(u),Left,-1.96f);
        c.text(r.count()>1&&r.resultRank()==1?"夺得冠军":r.config.knockout()?"本轮出局":"冲过终点",gutter+span+38,y-24,40,CN,sea.alpha(u),Left,2,.14f);
        c.text(timerText(r.resultTime),gutter+span+39,y+27,24,Mono,milk.alpha(u));
        c.text("查看成绩",w-gutter,h-33,17,CN,milk,Right,1);
        add({w-gutter-135,h-75,151,72},Act::Start,-1);
    }else{
        driving(shot,r);
        overlay(r);
    }
    if(game.settings().flash){
        c.box(0,0,w,h,milk.alpha(r.flash*.69f));
        if(std::abs(r.ringFlash)>.03f)c.vertical(0,h-212,w,212,none,(r.ringFlash>0?gold:hot).alpha(std::abs(r.ringFlash)*.32f));
    }
}

void Interface::results(bool cup){
    auto& g=*game;auto& r=*g.race;const auto& player=r.player();const auto& table=g.profile.cup;
    if(r.config.duel()){duelBoard();return;}
    if(r.config.career()){missionResult();return;}
    bool solo=r.config.rolling(),rush=r.config.mode==Mode::Rush;
    bool final=cup&&!table.active;
    int place=cup?table.rank():r.resultRank();
    shade(1.02f);
    float x=gutter,y=vOffset+96;
    std::string label=cup?final?"锦标赛落幕":"车手总积分":solo?modeName[int(r.config.mode)]:"分站成绩";
    std::string sub=cup?"CHAMPIONSHIP  /  STANDINGS":std::string("FINISH  /  ")+r.track.info().english;
    pageTitle(label,sub,x,y);
    float row1=y+182;
    if(!solo){
        c.text(fmt("P%d",place),x-4,row1,143,Narrow,place==1?gold:milk,Left,-4.7f);
        std::string descr=place<=3?cupName(place):"完赛";
        if(cup&&!final)descr="暂列第 "+std::to_string(place)+" 名";
        c.text(descr,x+186,row1+29,34,CN,milk,Left,2,.13f);
    }else{
        stars(x+36,row1-16,r.medal(),43);
        c.text(r.medal()==3?"金星达成":r.medal()?"挑战完成":"完成赛程",x+4,row1+62,29,CN,milk,Left,1.1,.1);
    }
    float blockY=y+313;
    c.text(cup?"总积分":rush?"最终得分":solo?"最佳圈速":r.config.knockout()?"坚持时间":"总用时",x+5,blockY,17,CN,muted,Left,1.2f);
    c.text(cup?fmt("%d",table.points[0]):rush?fmt("%d",r.score):timerText(solo?player.best:r.resultTime),x+3,blockY+55,50,Number,sea);
    if(g.cupUnlock)c.text("已解锁  /  冠军黑金涂装",x+4,blockY+111,20,CN,gold);
    else if(!cup&&r.config.mode==Mode::Trial&&r.newRecord.valid())c.text("刷新最佳单圈",x+4,blockY+111,20,CN,gold);
    else if(!cup)c.text(fmt("最高速度  %s %s    /    完美漂移  %d",g.speedText(player.peak).c_str(),g.settings().unitsMPH?"MPH":"KM/H",player.perfects),x+4,blockY+111,17,CN,muted);
    else if(!final)c.text(fmt("下一站  /  %s",courses[table.stage].title),x+4,blockY+111,19,CN,gold);
    rows(x,h-304,375,61,21);
    float panelX=std::max(x+518,w*.455f);
    float panelW=w-panelX-gutter;
    float py=vOffset+139;
    c.box(panelX,py,panelW,575,ink.alpha(.781f));c.box(panelX,py,panelW,3,sea);
    if(!solo){
        auto order=cup?table.standings():r.order;
        float col1=panelX+34,col2=panelX+111,col3=panelX+panelW*.492f,col4=panelX+panelW-32;
        c.text("排名",col1,py+46,17,CN,muted);
        c.text("车手",col2,py+46,17,CN,muted);
        c.text(cup?"分站冠军":"艇型",col3,py+46,17,CN,muted);
        c.text(cup?"积分":r.config.knockout()?"淘汰时间":"完赛时间 / 剩余距离",col4,py+46,17,CN,muted,Right);
        for(int i=0;i<grid;i++){
            int k=order[i];auto& c0=r.cars[k];
            float v=py+98+i*61;
            if(k==0)c.box(panelX+11,v-26,panelW-22,53,sea);
            else c.box(panelX+23,v+28,panelW-46,1,ghost.alpha(.5f));
            Color fg=k?milk:ink;
            c.text(fmt("%02d",i+1),col1,v,22,Racer,k&&i==0?gold:fg);
            c.slash(col2-18,v-11,5,22,4,Color(paints[c0.paint].primary));
            c.text(lineup[k].name,col2+4,v,20,CN,fg);
            c.text(cup?std::to_string(table.wins[k]):hulls[c0.hull].title,col3,v,19,CN,fg);
            bool finish=c0.finish>0;
            std::string score=cup?std::to_string(table.points[k]):r.config.knockout()?(c0.cutAt?timerText(c0.cutAt):"—"):finish?timerText(c0.finish):fmt("%.0f m",std::max(1.f,r.track.length*r.config.laps-c0.s));
            c.text(score,col4,v,18,Mono,fg,Right);
        }
        if(!cup&&r.config.mode==Mode::Cup)c.text(fmt("本场获得    +%d 分",leagueScore[place-1]),panelX+panelW,py+608,19,CN,gold,Right);
    }else{
        c.text(rush?"光环记录":"单圈明细",panelX+35,py+55,26,CN,milk);
        c.text(r.track.info().title,panelX+panelW-37,py+55,18,CN,muted,Right);
        auto row=[&](int k,std::string name,std::string value,bool active){
            float y=py+137+68*k;
            c.text(name,panelX+37,y,20,CN,active?sea:milk);
            c.text(value,panelX+panelW-38,y,23,Mono,active?sea:milk,Right);
            c.box(panelX+37,y+32,panelW-74,1,ghost);
        };
        if(rush){
            row(0,"命中光环",fmt("%d / %zu",r.collected,r.track.rings.size()),true);
            row(1,"最长连击",std::to_string(r.highCombo),false);
            row(2,"时间奖励",fmt("+%d",r.bonus),false);
            row(3,"总用时",timerText(r.clock()),false);
            row(4,"历史最高",std::to_string(g.profile.records[r.track.id].highScore),true);
        }else{
            for(size_t i=0;i<r.splits.size();i++)row(int(i),fmt("第 %d 圈",int(i+1)),timerText(r.splits[i]),r.splits[i]==player.best);
            row(5,"历史最快",timerText(r.displayBest),true);
        }
        c.text(rush?"收集 90% 的光环可获 3 星":"最快圈轨迹保存在本机",panelX+37,py+533,16,CN,muted);
    }
    hintBar(false);
}
void Interface::replay(){
    auto& g=*game;auto& r=*g.race;if(g.hideUI)return;
    float x=gutter,top=43,bottom=h-101;
    c.vertical(0,0,w,163,ink.alpha(.88f),none);
    c.vertical(0,h-228,w,228,none,ink.alpha(.98f));
    c.slash(x,top,129,35,7,sea);c.tri({x+24,top+9},{x+24,top+26},{x+38,top+17.5f},ink);
    c.text("回放",x+78,top+17,19,CN,ink,Center,2);
    c.text(r.track.info().title,x+173,top+17,22,CN,milk,Left,1.2f);
    c.text(fmt("%s  /  %s  /  %.2f×",r.driver(g.follow),replayLens[g.replayCamera],Game::rates[g.playRate]),w-gutter,top+17,19,CN,milk,Right,.5f);
    float start=r.replay.front().time,end=r.replay.back().time;
    float a=sat((g.replayTime-start)/std::max(.01f,end-start));
    auto stamp=[](float v){return v<.01f?std::string("00:00"):timerText(v,false);};
    c.text(stamp(g.replayTime),x,bottom-43,19,Mono,milk);
    c.text(stamp(end),w-x,bottom-43,19,Mono,milk,Right);
    c.box(x,bottom-13,w-2*x,4,ghost);c.box(x,bottom-13,(w-2*x)*a,4,sea);
    c.diamond(x+(w-2*x)*a,bottom-11,8,sea);add({x,bottom-22,w-2*x,23},Act::ReplaySeek,0,-1,0);
    float k=x;
    auto b=[&](const char* text,float width,Act action,int direction=0){
        smallButton({k,bottom+21,width,45},text,action,false,direction);k+=width+21;
    };
    b(g.replayRunning?"暂停":"播放",105,Act::ReplayToggle);b("后退 4 秒",131,Act::ReplaySeek,-1);b("前进 4 秒",131,Act::ReplaySeek,1);
    b("切换镜头",118,Act::ReplayCamera);b("速度",94,Act::ReplaySpeed);if(r.count()>1)b("切换车手",118,Act::ReplayPilot);
    b("拍照",84,Act::Photo);b(g.controllerMode?"X  导出":"V  导出",104,Act::Export);smallButton({w-gutter-103,bottom+21,98,45},"返回",Act::Back);
}
void Interface::photo(){
    auto& g=*game;if(g.hideUI||g.takePhoto)return;
    float x=gutter;
    c.vertical(0,0,w,142,ink.alpha(.79f),none);
    c.vertical(0,h-169,w,169,none,ink.alpha(.92f));
    c.text("拍照模式",x,61,28,CN,milk,Left,2,.115f);
    c.text(fmt("FOV %02d°  /  %s  /  %s",int(g.photoFov),filterName[g.filter],g.race->driver(g.follow)),w-x,61,18,CN,sea,Right,1);
    float b=h-84;
    smallButton({x,b,143,47},"保存照片",Act::Capture,true);
    smallButton({x+168,b,111,47},"滤镜",Act::Filter);
    smallButton({x+304,b,111,47},"换车手",Act::ReplayPilot);
    c.fitted(g.controllerMode?"右摇杆旋转   /   A 拍照   /   Y 滤镜":"拖动旋转   /   滚轮缩放   /   [ ] 视角   /   TAB 隐藏   /   R 重置",x+462,b+24,16,w-2*x-631,CN,milk);
    smallButton({w-x-109,b,102,47},"返回",Act::Back);
}
} // namespace tide
