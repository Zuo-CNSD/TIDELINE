#include "Interface.hpp"
#include "Missions.hpp"
namespace tide {
using namespace palette;
void Game::archive(bool resume){
    if(!resume){
        archiveParent=page;libraryReturnIndex=selected;archiveRow=0;
    }
    race.reset();follow=0;fromLibrary=false;showFinish=false;
    films=save.library();archiveRow=clamp(archiveRow,0,int(films.size()));
    transition(Page::Archive,archiveRow);
    tone(resume?Blip::Return:Blip::Click);
}
void Game::watch(){
    if(page!=Page::Archive||selected<0||selected>=int(films.size()))return;
    const auto& f=films[selected];archiveRow=selected;
    race=save.restore(f,tracks[f.setup.course]);
    if(!race){
        archive(true);toast("这场录像已更改或无法读取");tone(Blip::Error);return;
    }
    replay();
}
void Interface::archive(){
    auto& g=*game;
    float left=gutter,right=w-gutter,top=vOffset+90;
    shade(1.36f);
    pageTitle("比赛录像","REPLAY  /  HIGHLIGHTS",left,top);
    int n=int(g.films.size());
    c.text(fmt("最近 %d 场   /   每场最多三分钟",replaySlots),right,top+14,18,CN,muted,Right,.51f);
    if(!n){
        c.emblem(w*.5f-50,h*.42f-50,100,milk,sea);
        c.text("还没有比赛录像",w*.5f,h*.42f+91,33,CN,milk,Center,2);
        c.text("下一次完赛后，回到这里切换镜头、拍照或导出片段。",w*.5f,h*.42f+145,19,CN,muted,Center);
        rows(left,h-187,333,61,21);
        hintBar(false);return;
    }
    float span=right-left,list=std::min(744.f,span*.53f);
    float y=vOffset+200;
    for(int i=0;i<n;i++){
        const auto& f=g.films[i];const auto& s=f.setup;
        bool active=g.selected==i;
        Rect frame{left+(active?5.f:0.f),y+84*i,list,73};
        Color col=active?ink:milk;
        c.slash(frame.x,frame.y,frame.w,frame.h,9,active?sea:slate.alpha(.84f));
        c.text(fmt("%02d",i+1),frame.x+28,frame.cy(),25,Racer,active?ink:Color(courses[s.course].color));
        c.text(courses[s.course].title,frame.x+94,frame.cy(),21,CN,col,Left,1.08f);
        c.text(s.career()?fmt("生涯  %02d",s.episode+1):modeName[int(s.mode)],frame.x+list*.426f,frame.cy(),17,CN,active?ink:muted,Left,.52f);
        c.text(f.date(),frame.x+list-52,frame.cy(),16,Mono,col,Right);
        if(active)c.chevron(frame.x+list-22,frame.cy(),16,3,ink);
        add(frame,Act::Watch,0,i);
    }
    bool focus=g.selected>=n;
    Rect back{left,y+84*n+8,301,54};
    c.slash(back.x,back.y,back.w,back.h,10,focus?sea:dim);
    c.text("返回",left+33,back.cy(),20,CN,focus?ink:milk,Left,1);
    add(back,Act::Back,0,n);
    const auto& f=g.films[focus?0:g.selected];
    const auto& s=f.setup;
    float x=left+list+57,pw=right-x;
    auto& course=courses[s.course];Color hue(course.color);
    c.box(x,y,pw,493,ink.alpha(.83f));
    c.box(x,y,pw,3,hue);
    c.text(course.english,x+32,y+44,22,Racer,hue,Left,.86f);
    c.text(timerText(f.to-f.from,false),right-33,y+44,20,Mono,milk,Right);
    trackMap(g.tracks[s.course],{x+24,y+83,pw-48,213},hue,nullptr,true);
    c.text(s.career()?missions[s.episode].name:modeName[int(s.mode)],x+32,y+354,24,CN,milk,Left,1);
    if(!s.rolling())c.text(s.duel()?(f.place?fmt("%dP 胜",f.place):"平局"):fmt("P%d",f.place),right-32,y+354,23,CN,gold,Right);
    c.text(fmt("%s   /   %s",hulls[s.hull].title,paints[s.paint].name),x+32,y+407,17,CN,muted);
    c.text(s.duel()?"双人":s.rolling()?"单人":"八艇同场",right-32,y+407,17,CN,muted,Right);
    c.horizontal(x+32,y+440,pw-64,1,ghost,none);
    c.text("切换镜头   /   定格拍照   /   导出片段",x+32,y+464,16,CN,muted);
    if(!focus)smallButton({x,y+513,pw-7,57},"播放录像",Act::Watch,true);
    hintBar(false);
}
} // namespace tide
