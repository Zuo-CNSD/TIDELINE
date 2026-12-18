#include "Interface.hpp"
namespace tide {
using namespace palette;
namespace {
const char* seatLabel(int i){return i?"2P":"1P";}
Color seatColor(int i){return i?gold:sea;}
std::string localFormat(const Game& g){
    return g.match.required==1?"单场对决":fmt("三局两胜   /   第 %d 场",g.match.round);
}
}
void Interface::seating(float left,float top,float width,int seat){
    const auto& g=*game;
    const bool pad=seat?g.hasController:g.secondController;
    auto col=seatColor(seat);
    int hull=seat?g.choice.guestHull:g.choice.hull;
    auto& spec=hulls[hull];
    c.box(left,top,width,112,slate.alpha(.87f));c.box(left,top,4,112,col);
    c.text(seatLabel(seat),left+23,top+34,29,Racer,col);
    c.text(spec.title,left+91,top+34,22,CN,milk,Left,1);
    c.text(spec.className,left+174,top+35,16,CN,muted);
    auto& paint=paints[seat?g.choice.guestPaint:g.choice.paint];
    c.slash(left+width-85,top+22,53,24,6,Color(paint.primary));
    c.slash(left+width-85,top+41,53,6,1.5f,Color(paint.secondary));
    std::string keys=pad?"手柄    RT / LT 油门与刹车   ·   X 漂移   ·   A 增压   ·   Y 视角":
        seat?"方向键驾驶    ·    J 漂移    ·    K 增压    ·    U 后视    ·    L 视角":
             "WASD 驾驶    ·    空格漂移    ·    Shift 增压    ·    Q 后视    ·    C 视角";
    c.fitted(keys,left+25,top+79,17,width-50,CN,milk);
}
void Interface::matchup(){
    const auto& g=*game;
    shade(1.08f);
    float x=gutter,y=vOffset+90;
    auto& t=g.track();
    pageTitle("双人对决","LOCAL   /   SPLIT SCREEN",x,y);
    rows(x,vOffset+208,442,69,22);
    float px=std::max(x+515,w*.438f),pw=w-gutter-px,py=vOffset+186;
    c.box(px,py,pw,193,ink.alpha(.83f));c.box(px,py,pw,3,Color(t.info().color));
    c.text(t.info().title,px+31,py+48,29,CN,milk,Left,2);
    c.text(fmt("%s    /    %.2f KM    /    %d 圈",t.info().weather,t.length*.001f,g.choice.laps),px+31,py+97,18,CN,muted,Left,.61f);
    c.text(g.match.sideBySide?"左侧 1P    /    右侧 2P":"上方 1P    /    下方 2P",px+31,py+146,18,CN,sea,Left,.5f);
    trackMap(t,{px+pw-222,py+21,183,143},Color(t.info().color));
    seating(px,py+213,pw,0);seating(px,py+342,pw,1);
    c.fitted(g.match.required==1?"率先完成全部圈数获胜。先到者冲线后，另一方仍有 25 秒完赛。":
        "每场切换赛道，先胜两场夺冠。平局在同一赛道重赛。",px+3,py+504,18,pw-5,CN,milk);
    c.fitted(g.secondController?"两只手柄已连接。键盘可同时使用。":g.hasController?"手柄分配给 2P。1P 使用键盘，2P 也可以用方向键。":
        "可共用键盘。仅接一只手柄时由 2P 使用。",px+3,py+549,17,pw-5,Regular,muted);
    hintBar(true);
}
void Interface::duelSide(Rect zone,int seat){
    const auto& g=*game;
    auto& r=*g.race;
    const auto& p=r.cars[seat];const auto& rival=r.cars[1-seat];
    float x=zone.x+25,y=zone.y+24,right=zone.x+zone.w-25,base=zone.y+zone.h-24;
    Color col=seatColor(seat),paper=ink.alpha(.79f);
    bool stacked=!g.match.sideBySide;
    bool reverse=seat?g.match.guestReverse:g.reverse;
    c.vertical(zone.x,zone.y,zone.w,106,ink.alpha(.64f),none);
    c.vertical(zone.x,zone.y+zone.h-128,zone.w,128,none,ink.alpha(.42f));
    c.slash(x,y,80,49,10,col);
    c.text(seatLabel(seat),x+44,y+25,27,Racer,ink,Center);
    c.slash(x+84,y,178,49,10,paper);
    c.text(fmt("第 %d / %d 圈",clamp(p.completed+1,1,r.config.laps),r.config.laps),x+178,y+25,19,CN,milk,Center,1);
    c.slash(right-190,y,181,49,10,paper);
    c.text(timerText(p.finish?p.finish:r.clock()),right-95,y+25,22,Number,milk,Center,.3f);
    float lead=p.s-rival.s;
    if(!p.finish&&r.phase==Phase::Run){
        if(rival.finish){
            c.slash(x,y+59,213,38,8,hot);
            c.text(fmt("剩余  %.1f 秒",std::max(0.f,r.finishLimit-r.clock())),x+109,y+78,19,CN,milk,Center);
        }else{
            c.slash(x-2,y+58,158,34,7,paper);
            std::string gap=std::abs(lead)<.96f?"并驾齐驱":fmt("%s  %d m",lead>0?"领先":"落后",int(std::abs(lead)));
            c.text(gap,x+80,y+75,17,CN,lead>=0?col:milk,Center,.42f);
        }
    }
    float cx=zone.cx(),cy=zone.cy();
    if(stacked||zone.w>950){
        float span=std::min(349.f,zone.w-595);
        c.box(cx-span*.5f,y+23,span,4,ghost);
        for(int j=0;j<2;j++){
            int id=j?seat:1-seat;
            float u=sat(r.cars[id].s/(r.track.length*r.config.laps));
            c.diamond(cx+span*(u-.5f),y+25+(id==0?-3:3),7.4f,seatColor(id));
        }
    }
    if(r.phase==Phase::Count||r.elapsed<.73){
        bool started=r.phase==Phase::Run;
        bool timed=(seat?r.guestPress:r.startPress)>=2.28f&&(seat?r.guestPress:r.startPress)<=2.96f;
        bool go=started||(r.stage>=2.28f&&r.stage<=2.96f);
        float radius=stacked?47.f:61.f;
        float yy=cy-31;
        c.circle(cx,yy,radius,ink.alpha(.55f),64);
        c.arc({cx,yy},radius,4,-pi*.5f,-pi*.5f+tau*(started?1:1-wrap(r.stage,1)),col,64);
        c.text(started?"GO":std::to_string(clamp(3-int(r.stage),1,3)),cx-1,yy,radius*1.49f,Narrow,go?col:milk,Center);
        const char* button=(seat?g.hasController:g.secondController)?"RT":seat?"方向键上":"W";
        std::string caption=started?((seat?r.guestLaunch:r.perfectLaunch)?"完美起步":"出发"):
            go&&timed?"保持加速":go?fmt("按住 %s",button):fmt("最后 0.7 秒按 %s",button);
        c.slash(cx-124,yy+radius+14,242,37,8,go?col:paper);
        c.text(caption,cx,yy+radius+33,17,CN,go?ink:milk,Center,.51f);
    }else if(p.finish){
        c.slash(cx-178,cy-41,347,82,15,paper);
        c.text("已冲线",cx,cy-14,25,CN,col,Center,1);
        c.text(fmt("等待对手   /   %.1f s",std::max(0.f,r.finishLimit-r.clock())),cx,cy+18,17,CN,milk,Center);
    }else if(reverse){
        c.slash(cx-49,cy-97,92,32,7,paper);c.text("后视",cx,cy-81,17,CN,milk,Center,2);
    }
    c.slash(right-214,base-81,202,81,14,paper);
    c.text(g.speedText(p.speed),right-107,base-46,51,Narrow,milk,Right);
    c.text(g.settings().unitsMPH?"MPH":"KM/H",right-35,base-36,17,Bold,col,Right,.52f);
    for(int i=0;i<20;++i)c.slash(right-199+i*8.4f,base-15,6.15f,7,2,i<.20f*p.energy?col:ghost);
    c.slash(x,base-55,177,55,10,paper);
    if(p.driftTime>0){
        c.text("漂移蓄能",x+21,base-36,16,CN,milk);
        c.text(fmt("%d%%",int(100*p.driftHeat)),x+157,base-36,16,Mono,col,Right);
        c.box(x+17,base-18,139,5,ghost);c.box(x+17,base-18,139*p.driftHeat,5,p.driftHeat>.82f?gold:col);
    }else{
        std::string state=p.air>.27f?"腾空":p.draft>.61f?"尾流":p.boost>.44f?"增压":"能量";
        c.text(state,x+22,base-27,17,CN,milk,Left,.9f);
        c.text(fmt("%03d",int(p.energy+.5f)),x+151,base-28,26,Number,col,Right);
    }
}
void Interface::duel(){
    auto& g=*game;auto& r=*g.race;
    if(r.phase==Phase::Intro){
        c.vertical(0,h-355,w,355,none,ink.alpha(.95f));
        c.text(localFormat(g),gutter,h-282,22,CN,sea,Left,1);
        c.text(g.track().info().title,gutter,h-218,50,CN,milk,Left,2,.1f);
        float gap=26,span=w*.5f-gutter-gap*.5f;
        seating(gutter,h-159,span,0);seating(gutter+span+gap,h-159,span,1);
        c.text(g.controllerMode?"A   跳过":"ENTER   跳过",w-gutter,h-210,17,CN,milk,Right,1);
        add({w-gutter-166,h-251,186,80},Act::Start,-1);
        return;
    }
    if(r.phase==Phase::Coast||r.phase==Phase::Done){
        int champion=r.winner();
        c.vertical(0,h-331,w,331,none,ink.alpha(.94f));
        c.text(champion<0?"平局":fmt("%s  获胜",seatLabel(champion)),gutter,h-155,67,CN,champion<0?milk:seatColor(champion),Left,3,.15f);
        c.text(localFormat(g),gutter,h-78,21,CN,milk);
        c.text("查看成绩",w-gutter,h-76,18,CN,milk,Right,1);
        add({w-gutter-161,h-116,195,80},Act::Start,-1);
        return;
    }
    bool side=g.match.sideBySide;
    if(side)c.box(w*.5f-2,0,4,h,ink);
    else c.box(0,h*.5f-2,w,4,ink);
    if(g.hideUI&&r.phase==Phase::Run)return;
    for(int i=0;i<2;i++){
        Rect region=side?Rect{i*w*.5f,0,w*.5f,h}:Rect{0,i*h*.5f,w,h*.5f};
        duelSide(region,i);
    }
    float x=side?w*.5f:w-33,y=side?35:h*.5f;
    c.circle(x,y,21,ink.alpha(.85f));c.box(x-6,y-8,4,16,milk);c.box(x+2,y-8,4,16,milk);
    add({x-22,y-22,44,44},Act::Resume,-1);
    if(g.settings().flash)c.box(0,0,w,h,milk.alpha(r.flash*.4f));
}
void Interface::duelBoard(){
    auto& g=*game;
    const auto& r=*g.race;
    int winner=r.winner();
    bool full=g.match.complete();
    shade(1.08f);
    float x=gutter,y=vOffset+92;
    pageTitle(winner<0?"并列冲线":fmt("%s  %s",seatLabel(winner),full?"获胜":"拿下一场"),"LOCAL  /  RESULTS",x,y);
    c.text(localFormat(g),x+3,y+107,23,CN,milk,Left,.73f);
    c.text(fmt("%d",g.match.wins[0]),x+4,y+218,113,Narrow,sea);
    c.text("VS",x+133,y+219,30,Racer,muted,Center);
    c.text(fmt("%d",g.match.wins[1]),x+208,y+218,113,Narrow,gold);
    c.text(winner<0?"同一赛道重赛":full?"对决结束":fmt("下一场   /   %s",courses[(g.choice.course+1)%circuits].title),x+3,y+338,19,CN,muted);
    rows(x,h-361,388,60,21);
    float px=std::max(x+490,w*.437f),area=w-gutter-px,py=vOffset+163;
    c.box(px,py,area,534,ink.alpha(.85f));c.box(px,py,area,3,winner<0?milk:seatColor(winner));
    c.text(r.track.info().title,px+31,py+49,26,CN,milk,Left,1);
    c.text(fmt("%d 圈   /   %.2f KM",g.choice.laps,r.track.length*g.choice.laps*.001f),px+area-36,py+49,17,CN,muted,Right);
    c.box(px+30,py+92,area-60,1,ghost);
    for(int i=0;i<2;++i){
        float dx=px+34+i*(area-58)*.5f;
        const auto& p=r.cars[i];
        c.text(seatLabel(i),dx,py+148,37,Racer,seatColor(i));
        c.text(hulls[p.hull].title,dx+91,py+150,22,CN,milk);
        c.text("完赛时间",dx,py+227,17,CN,muted,Left,.6f);
        c.text(p.finish?timerText(p.finish):"未完赛",dx,py+274,p.finish?37:30,p.finish?Number:CN,milk);
        c.text("最快单圈",dx,py+343,17,CN,muted);
        c.text(timerText(p.best),dx,py+384,25,Mono,milk);
        c.text("极速",dx,py+445,17,CN,muted);
        c.text(fmt("%s %s",g.speedText(p.peak).c_str(),g.settings().unitsMPH?"MPH":"KM/H"),dx,py+485,24,Mono,seatColor(i));
    }
    c.box(px+area*.5f-9,py+122,1,371,ghost);
    c.text("双人对决的成绩独立于单人档案。",px+area,py+581,17,CN,muted,Right);
    hintBar(false);
}
} // namespace tide
