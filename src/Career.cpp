#include "Interface.hpp"
#include "Missions.hpp"
#include <bit>

namespace tide {
using namespace palette;
void Interface::career(){
    const auto& g=*game;
    int chapter=g.choice.course,id=g.choice.episode;
    const auto& m=missions[id];
    float x=gutter,span=w-2*x,top=vOffset+173;
    bool unlocked=g.profile.open(id);
    shade(1.07f);
    pageTitle("生涯航线","CAREER   /   COAST TO COAST",x,vOffset+91);
    float end=w-x;
    c.text(fmt("%02d   /   12  场",g.profile.frontier()),end-234,top-73,18,CN,milk,Right,1);
    star(end-171,top-73,18,gold);
    c.text(fmt("%02d",g.profile.storyStars()),end-142,top-74,49,Narrow,gold);
    c.text("/ 36",end,top-67,23,Mono,muted,Right);
    for(int i=0;i<circuits;i++){
        float width=span*.25f;
        Rect box{x+i*width,top,width-13,60};
        bool here=i==chapter;
        bool avail=g.profile.open(3*i);
        Color color=here?ink:avail?milk:muted;
        c.slash(box.x,box.y,box.w,box.h,11,here?sea:slate.alpha(.85f));
        c.text(fmt("%02d",i+1),box.x+28,box.cy(),19,Racer,here?ink:avail?sea:muted);
        c.text(chapters[i],box.x+80,box.cy(),21,CN,color,Left,1.2f);
        if(g.profile.completed(3*i+2)){
            c.diamond(box.x+box.w-32,box.cy(),7,here?ink:gold);
        }else if(!avail){
            c.ring({box.x+box.w-32,box.cy()-4},5.4f,2.4f,color);
            c.box(box.x+box.w-39,box.cy()-3,14,11,color);
        }
        add(box,Act::Chapter,0,-1,i);
    }
    auto menu=g.menu();
    float listW=std::min(span*.4f,555.f);
    float y=top+103;
    for(int j=0;j<5;++j){
        bool here=j==g.selected;
        int entry=chapter*3+j;
        bool avail=j>=3||g.profile.open(entry);
        Rect a{x+(here?6.f:0.f),y,listW,j<3?100.f:60.f};
        Color fg=here?ink:avail?milk:muted;
        c.slash(a.x,a.y,a.w,a.h,10,here?sea:slate.alpha(.79f));
        if(here)c.slash(a.x-9,a.y,4,a.h,10,sea);
        if(j<3){
            c.text(fmt("%02d",entry+1),a.x+25,a.cy(),37,Narrow,here?ink:avail?sea:muted);
            c.text(menu[j].label,a.x+96,y+33,24,CN,fg,Left,1.8f,.073f);
            c.text(modeName[int(missions[entry].mode)],a.x+95,y+70,16,CN,here?ink.alpha(.71f):muted,Left,1);
            if(!avail)c.text("待解锁",a.x+a.w-28,a.cy(),16,CN,fg,Right);
            else for(int k=0;k<3;k++){
                bool lit=g.profile.missions[entry]&(1<<k);
                star(a.x+a.w-91+k*31,a.cy(),12.4f,lit?(here?ink:gold):fg.alpha(.21f));
            }
            y+=111;
            if(j==2)y+=27;
        }else{
            c.text(menu[j].label,a.x+29,a.cy(),20,CN,fg,Left,1);
            if(j==3)c.text(menu[j].value,a.x+a.w-36,a.cy(),20,CN,here?ink:sea,Right);
            else c.chevron(a.x+a.w-33,a.cy(),16,3,fg);
            y+=70;
        }
        add(a,menu[j].action,0,j);
    }
    float px=x+listW+60,pw=end-px,py=top+103;
    float l=px+37,r=end-37;
    const auto& route=courses[chapter];
    c.box(px,py,pw,491,ink.alpha(.82f));c.box(px,py,pw,3,Color(route.color));
    c.text(route.title,l,py+55,30,CN,milk,Left,1.7f);
    std::string format=m.mode==Mode::Elimination?"生存   /   89 秒":fmt("%d 圈   /   %.2f KM",m.laps,g.track().length*.001f);
    if(!g.choice.rolling())format+="   /   "+std::string(difficultyName[m.level]);
    c.text(format,l,py+99,16,CN,muted,Left,.66f);
    trackMap(g.track(),{r-133,py+16,130,102},Color(route.color));
    c.horizontal(l,py+135,r-l,1,ghost,none);
    c.text(fmt("电台   /   %s",m.host),l,py+167,17,CN,sea,Left,1.1f);
    c.fitted(m.message,l,py+205,19,r-l,Regular,milk);
    bool mph=g.settings().unitsMPH;
    for(int k=0;k<3;k++){
        float gy=py+271+k*51;
        bool got=g.profile.missions[id]&(1<<k);
        star(l+12,gy,12.5f,got?gold:muted.alpha(.32f));
        c.text(k==0?"主目标":"额外",l+45,gy,16,CN,k==0?sea:muted,Left,1);
        c.fitted(m.goal[k].title(mph),l+136,gy,20,r-l-228,CN,milk);
        if(got)c.text("已达成",r,gy,16,CN,gold,Right);
        c.box(l,gy+24,r-l,1,ghost.alpha(.61f));
    }
    int paint=firstChapterPaint+chapter;
    auto& finish=paints[paint];
    c.slash(l,py+433,36,23,6,Color(finish.primary));
    c.slash(l,py+451,36,6,1.5f,Color(finish.secondary));
    c.text(fmt("%s   /   %s",g.profile.unlocked(paint)?"已解锁":"章节涂装",finish.name),l+60,py+445,18,CN,gold,Left,.7f);
    if(!unlocked)c.text("请先完成上一场",r,py+445,16,CN,muted,Right);
    else{
        c.text("出发",r-23,py+445,19,CN,sea,Right,2);
        c.chevron(r-5,py+445,14,3,sea);
        add({r-112,py+414,135,60},Act::Mission);
    }
    hintBar(true);
    keycap(x+493,h-43,g.controllerMode?"LB / RB":"Q / E","切换章节");
}

void Interface::missionGoals(const Race& r,Rect a,bool end){
    const auto& g=*game;
    int id=r.config.episode;
    const auto& m=missions[id];
    bool mph=g.settings().unitsMPH;
    float x=a.x+33,right=a.x+a.w-33,y=a.y;
    c.box(a,ink.alpha(.82f));c.box(a.x,a.y,a.w,3,sea);
    c.text(fmt("%02d   /   %s",id+1,m.name),x,y+47,26,CN,milk,Left,1);
    c.text(modeName[int(m.mode)],right,y+47,17,CN,sea,Right,.61f);
    for(int k=0;k<3;k++){
        float yy=y+112+68*k;
        bool ok=end?bool(g.earned&(1<<k)):m.goal[k].met(r);
        star(x+12,yy,14,ok?gold:muted.alpha(.44f));
        c.text(k?"额外":"主目标",x+44,yy,16,CN,k?muted:sea,Left,.42f);
        c.fitted(m.goal[k].title(mph),x+130,yy,20,right-x-310,CN,milk);
        c.fitted(m.goal[k].result(r,mph),right,yy,20,161,Bold,ok?gold:milk,Right);
        c.box(x,yy+33,right-x,1,ghost);
    }
    std::string text;
    if(!end)text="主目标通过后结算生涯星。重跑可以补齐额外目标。";
    else if(!g.earned)text="本场未达成主目标。已取得的生涯星会保留。";
    else text=fmt("本场新增 %d 颗   /   本场累计 %d 颗   /   生涯共 %d 颗",std::popcount(unsigned(g.newStars)),
        std::popcount(unsigned(g.profile.missions[id])),g.profile.storyStars());
    c.fitted(text,x,y+318,17,right-x,Regular,muted);
}
void Interface::missionResult(){
    const auto& g=*game;
    const auto& r=*g.race;
    int id=r.config.episode;
    bool clear=g.earned&1,ending=clear&&id==episodes-1;
    bool all=g.profile.storyStars()==3*episodes;
    shade(1.16f);
    float x=gutter,y=vOffset+102;
    std::string title=ending?all?"满星归航":"生涯通关":clear?"任务完成":"再试一次";
    pageTitle(title,fmt("CAREER   /   %02d   /   %s",id+1,r.track.info().english),x,y);
    c.text(fmt("第 %d 章   /   %s",id/3+1,chapters[id/3]),x+5,y+98,22,CN,muted,Left,1);
    for(int k=0;k<3;k++){
        bool got=g.earned&(1<<k);
        float u=smooth(k*.14f,k*.14f+.36f,g.age);
        star(x+45+k*107,y+212,45+(got?10*std::sin(u*pi):0),got?gold.alpha(.2f+.8f*u):muted.alpha(.22f));
    }
    std::string score=r.config.mode==Mode::Trial?timerText(r.player().best):r.config.mode==Mode::Rush?fmt("%d 分",r.score):
        r.config.knockout()?fmt("P%d   /   %.1f 秒",r.resultRank(),r.clock()):fmt("P%d   /   %s",r.resultRank(),timerText(r.resultTime).c_str());
    c.fitted(score,x+1,y+331,39,446,CN,milk,Left,.87f);
    c.text(fmt("极速   %s %s   /   %d 次完美漂移",g.speedText(r.player().peak).c_str(),g.settings().unitsMPH?"MPH":"KM/H",r.player().perfects),x+3,y+386,17,CN,muted);
    rows(x,h-305,383,61,21);
    float panelX=std::max(x+478,w*.439f),panelW=w-panelX-gutter;
    missionGoals(r,{panelX,vOffset+167,panelW,354},true);
    float py=vOffset+552;
    c.box(panelX,py,panelW,175,ink.alpha(.78f));
    float px=panelX+35;
    std::string sub=ending?"北辰频道    /    雪鸮":clear?fmt("下一场   /   %s",missions[id+1].name):"电台提示";
    std::string msg;
    if(ending)msg=all?"三十六颗星，全亮了。欢迎回港，领航员。":"看见海面上的光了吗？从海湾到北辰，整条航线都在为你亮灯。";
    else if(clear)msg=missions[id+1].message;
    else msg="下一次，先专注完成主目标。按暂停可以查看实时进度。";
    c.text(sub,px,py+39,20,CN,sea,Left,1);
    c.fitted(msg,px,py+83,19,panelW-70,Regular,milk);
    std::string ribbon;
    if(g.chapterUnlock>=0)ribbon=fmt("新涂装   /   %s",paints[g.chapterUnlock].name);
    if(g.cupUnlock)ribbon+=(ribbon.empty()?"新涂装   /   冠军黑金":"    +    冠军黑金");
    if(ribbon.empty()&&r.newRecord.valid())ribbon="刷新个人最快单圈";
    if(ribbon.empty()&&clear)ribbon="可以返回生涯航线重跑已开启的赛事。";
    if(ribbon.empty())ribbon="更换艇型，或在设置中调整转向辅助。";
    c.fitted(ribbon,px,py+132,18,panelW-70,CN,gold);
    hintBar(false);
}
} // namespace tide
