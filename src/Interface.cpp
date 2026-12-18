#include "Interface.hpp"
namespace tide {
using namespace palette;
namespace {
constexpr const char* eventTags[]={"QUICK RACE","GRAND PRIX","TIME ATTACK","LIGHT RUN","ELIMINATION","CAREER","LOCAL DUEL","HANGAR","PILOT LOG","SYSTEM"};
const char* descriptions[]={
    "四站积分赛，每站两圈。全程使用同一艘竞速艇。",
    "与七名对手竞速。靠漂移、尾流和加速带抢先冲线。",
    "独自飞驰，挑战最快单圈。最佳轨迹将自动保存。",
    "穿过金色光环，连续命中可累积奖励。",
    "第 17 秒首次淘汰，之后每 12 秒淘汰末位，留到最后获胜。"
};
}
void Interface::init(const std::string& root,const Game& g){
    c.init(root);for(int i=0;i<circuits;++i)maps[i]=g.tracks[i].minimap(230);
}
const Hit* Interface::at(float x,float y)const{
    for(auto i=hits.rbegin();i!=hits.rend();++i)if(i->box.has(x,y))return &*i;
    return nullptr;
}
bool Interface::mouse(Game& g,float nx,float ny,bool press){
    float x=nx*w,y=ny*h;
    g.hoverX=x;g.hoverY=y;
    auto zone=at(x,y);if(!zone)return false;
    auto item=*zone;
    if(item.row>=0&&g.page!=Page::Run)g.select(item.row,true);
    if(!press)return true;
    if(g.page==Page::Run&&item.dir==-1){
        if(item.action==Act::Resume)g.pause();else g.navigate(Key::Confirm);
        return true;
    }
    if(item.jump>=0){
        if(item.action==Act::Paint){g.hangarPaint=item.jump;g.tone(Blip::Move);}
        if(item.action==Act::Hull){g.hangarHull=item.jump;g.hangarPaint=hulls[item.jump].paint;g.tone(Blip::Move);}
        if(item.action==Act::Course){g.choice.course=item.jump;g.tone(Blip::Move);}
        if(item.action==Act::OptionTab&&g.optionPage!=item.jump)g.action(item.action);
        if(item.action==Act::Chapter)g.chapter(item.jump);
        if(item.action==Act::Next){g.manualPage=item.jump;g.tone(Blip::Change);}
        if(item.action==Act::ReplaySeek&&g.race&&!g.race->replay.empty()){
            auto& r=g.race->replay;
            g.replayTime=lerp(r.front().time,r.back().time,sat((x-item.box.x)/item.box.w));
        }
        return true;
    }
    g.action(item.action,item.dir);return true;
}
void Interface::loading(int width,int height,float progress,GLuint target){
    c.begin(width,height);w=c.W;h=c.H;float x=w*.5f;
    c.box(0,0,w,h,ink);c.vertical(0,0,w,h,Color(0x0d2837),ink);
    c.emblem(x-58,h*.5f-86,116,milk,hot);
    c.text("TIDELINE",x,h*.5f+48,48,Racer,milk,Center,-2);
    c.box(x-163,h*.5f+113,326,3,ghost);
    c.box(x-163,h*.5f+113,326*sat(progress),3,sea);
    c.text("正在准备赛道",x,h*.5f+153,17,CN,muted,Center,4);
    c.draw(target);
}
void Interface::shade(float power){
    c.box(0,0,w,h,ink.alpha(.37f*power));
    c.horizontal(0,0,w*.77f,h,ink.alpha(.939f*power),ink.alpha(.08f*power));
    c.horizontal(w*.77f,0,w*.23f,h,ink.alpha(.08f*power),none);
    c.vertical(0,0,w,h*.27f,ink.alpha(.23f*power),none);
    c.vertical(0,h*.66f,w,h*.34f,none,ink.alpha(.72f*power));
}
void Interface::logo(float x,float y,float size){
    c.emblem(x,y-size*.39f,size*1.04f,milk,hot);
    c.text("TIDELINE",x+size*1.25f,y,size,Racer,milk,Left,-size*.046f);
}
void Interface::pageTitle(std::string_view title,std::string_view sub,float x,float y){
    c.flashLines(x+6,y-46,5.5f,15,sea);
    c.text(sub,x+44,y-37.f,15,Mono,sea,Left,2.3f);
    c.text(title,x,y+17,52,CN,milk,Left,2.3f,.129f);
}
float Interface::keycap(float x,float y,std::string_view key,std::string_view label,Color tint){
    float wid=std::max(31.f,c.measure(key,15,Mono)+16);
    c.box(x,y-13.5f,wid,27,ink.alpha(.33f));c.edge({x,y-13.5f,wid,27},1.25f,tint.alpha(.61f));
    c.text(key,x+wid*.5f,y,15,Mono,tint,Center,.1f);
    float span=c.text(label,x+wid+10,y+1,16,CN,tint,Left,.35f);
    return wid+span+34;
}
void Interface::hintBar(bool help,bool accept,bool back){
    bool pad=game->controllerMode;float x=gutter,y=h-43;
    c.vertical(0,h-112,w,112,none,ink.alpha(.39f));
    c.horizontal(gutter,h-84,w-2*gutter,1.2f,ghost,ghost.alpha(.49f));
    if(accept)x+=keycap(x,y,pad?"A":"ENTER","确认");
    if(back&&game->page!=Page::Manual)x+=keycap(x,y,pad?"B":"ESC","返回");
    if(help){
        float span=keycap(x,y,pad?"Y":"H","驾驶指南",sea);
        add({x-3,y-21,span,45},Act::Manual);
    }
    if(game->page==Page::Home){
        auto* g=game;
        float end=w-gutter;
        c.text("退出",end,y,16,CN,muted,Right,1);
        c.text(pad?"B":"ESC",end-48,y,15,Mono,milk,Right);
        add({end-104,y-21,110,42},Act::Exit);
        if(!pad){keycap(end-275,y,"F","全屏",muted);add({end-281,y-21,99,42},Act::Screen);}
        float tourX=x+164;
        float span=keycap(tourX,y,pad?"X":"V","赛道巡览",milk);
        add({tourX-3,y-21,span,45},Act::Tour);
        float filmX=tourX+span;
        float cinema=keycap(filmX,y,pad?"RS":"B","比赛录像",milk);
        add({filmX-4,y-21,cinema,45},Act::Archive);
        if(!g->profile.trained&&w>1620)c.text("首次驾驶建议查看指南",filmX+cinema+8,y,15,Regular,muted,Left,.5f);
    }else{
        float end=w-gutter;
        if(back){c.text("返回",end,y,17,CN,milk,Right,1);c.chevron(end-52,y,13,2.8f,sea,pi);
            add({end-104,y-22,112,44},Act::Back);}
    }
}
void Interface::smallButton(Rect r,std::string_view title,Act a,bool active,int d){
    bool over=r.has(game->hoverX,game->hoverY);bool highlighted=active||over;
    c.slash(r.x,r.y,r.w,r.h,6,highlighted?sea:dim);
    if(!highlighted)c.box(r.x,r.y+r.h-1.8f,r.w,1.8f,ghost);
    c.fitted(title,r.cx()+3,r.cy(),18,r.w-10,CN,highlighted?ink:milk,Center,.3f);
    add(r,a,d);
}
void Interface::rows(float x,float y,float width,float spacing,float fontSize,bool numbered){
    auto list=game->menu();int i=0;
    float bh=spacing*.885f;
    for(auto& item:list){
        bool focus=i==game->selected;
        float dx=(focus?7.f:0.f)+(anim-1.f)*29.f;
        float top=y+i*spacing;
        float mid=top+bh*.5f;
        Rect r{x+dx,top,width,bh};
        bool destructive=game->page==Page::Confirm&&i==1;
        Color accent=destructive?hot:sea;
        Color fg=focus?ink:milk;
        if(focus){
            c.slash(r.x-7,top,bh*.081f,bh,bh*.21f,accent);
            c.slash(r.x+3,top,width-3,bh,bh*.21f,accent);
            float end=r.x+width;
            c.quad({end-72,top},{end+bh*.21f,top},{end,top+bh},{end-100,top+bh},ink.alpha(.058f));
        }else if(!numbered){
            c.slash(r.x+3,top,width-3,bh,bh*.21f,slate.alpha(.71f));
            c.horizontal(r.x+8,top+bh-1,width-16,1,ghost,none);
        }
        float textX=r.x+28;
        if(numbered){
            c.text(fmt("%02d",i+1),r.x+22,mid,14,Mono,focus?ink.alpha(.69f):muted.alpha(.8f));
            textX=r.x+63;
        }
        c.text(item.label,textX,mid,fontSize,CN,fg,Left,1.6f,.082f);
        if(item.choice){
            float right=r.x+width-30;
            c.chevron(right-151,mid,13,2.77f,fg.alpha(.78f),pi);
            c.chevron(right,mid,13,2.77f,fg.alpha(.78f));
            c.fitted(item.value,right-75,mid,19.5f,127,CN,focus?fg:sea,Center,.26f);
        }else if(!item.value.empty())c.text(item.value,r.x+width-29,mid,19.5f,CN,focus?fg:sea,Right);
        else if(focus){
            if(numbered&&i<int(std::size(eventTags)))c.text(eventTags[i],r.x+width-57,mid+1,15,Bold,ink.alpha(.81f),Right,1.f);
            c.chevron(r.x+width-23,mid,19,5.f,fg);
            c.chevron(r.x+width-32,mid,19,5.f,fg.alpha(.55f));
        }
        r.w+=11;add(r,item.action,0,i);
        if(item.choice){
            add({r.x+width-209,top,65,bh},item.action,-1,i);
            add({r.x+width-57,top,68,bh},item.action,1,i);
        }
        ++i;
    }
}
void Interface::star(float x,float y,float radius,Color tint){
    V2 p{x,y};
    for(int i=0;i<10;i++){
        auto at=[&](int k){return p+unit((k*.2f-.5f)*pi)*((k%2)?.48f:1.f)*radius;};
        c.tri(p,at(i),at(i+1),tint);
    }
}
void Interface::stars(float x,float y,int count,float r){
    for(int i=0;i<3;i++)star(x+i*r*2.4f,y,r,i<count?gold:muted.alpha(.29f));
}
void Interface::trackMap(const Track& track,Rect box,Color col,const Race* race,bool hero){
    auto& map=maps[track.id];float scale=std::min(box.w,box.h);V2 center{box.cx(),box.cy()};
    auto sample=[&](size_t i){return center+map[i]*scale;};
    for(int pass=0;pass<2;pass++)for(size_t j=0;j<map.size()-1;j++){
        V2 a=sample(j),b=sample(j+1);
        float thick=(hero?5.4f:3.5f)+(pass?0.f:4.f);
        Color road=pass?col:ink.alpha(.82f);
        c.stroke(a,b,thick,road);c.circle(a.x,a.y,.5f*thick,road,7);
    }
    V2 start=sample(0);
    c.diamond(start.x,start.y,hero?10.f:7.f,ink);c.diamond(start.x,start.y,hero?6.f:4.5f,hot);
    if(!race)return;
    auto centroid=track.bounds.mid().xz();
    float k=scale/std::max(track.bounds.span().x,track.bounds.span().z);
    for(int i=race->count()-1;i>=0;i--){
        auto& car=race->cars[i];if(car.cutAt>0)continue;auto f=track.at(car.s);
        auto p=center+(f.pos.xz()-centroid)*k;
        if(i){
            c.circle(p.x,p.y,4.8f,ink,14);
            c.circle(p.x,p.y,3.25f,Color(paints[car.paint].primary),14);
        }else{
            V2 front=norm(f.fwd.xz()),right={-front.y,front.x};
            c.circle(p.x,p.y,11.2f,ink.alpha(.94f),20);
            c.tri(p+front*10,p-front*6+right*6.3f,p-front*6-right*6.3f,sea);
        }
    }
}
void Interface::home(){
    auto& g=*game;float x=gutter;
    Color dark{0x03101d};
    c.horizontal(0,0,w*.34f,h,dark.alpha(.94f),dark.alpha(.676f));
    c.horizontal(w*.34f,0,w*.293f,h,dark.alpha(.676f),none);
    c.vertical(0,0,w,h*.18f,dark.alpha(.32f),none);
    c.vertical(0,h*.68f,w,h*.32f,none,dark.alpha(.96f));
    float top=vOffset+74.f;
    c.emblem(x+9,top-18,49,milk,hot);
    c.text("HYDRO   /   GRAND PRIX",x+79,top+1,15.5f,Bold,Color(0xdfeaf0),Left,2.3f);
    c.text("TIDELINE",x-1,top+102,108,Racer,milk,Left,-5.42f);
    c.text("潮汐线",x+8,top+183,43,CN,sea,Left,12.1f,.163f);
    c.flashLines(x+198,top+166,9.3f,34,hot,3);
    c.horizontal(x+260,top+182,174,1.5f,muted.alpha(.65f),none);
    rows(x,vOffset+303,427,48.2f,22.65f,true);
    // A small model plate is kept below the hero vehicle.
    auto &craft=hulls[g.profile.hull];
    float end=w-gutter;float y=h-154;
    c.text(fmt("%s  /  %s",craft.english,craft.number),end-4,y,30,Racer,milk,Right,-.6f);
    c.text(std::string(craft.title)+"   "+craft.className,end-5,y+36,17,CN,muted,Right,2);
    c.slash(end+12,y-13,4.5f,56,11,sea);
    add({end-281,y-40,314,102},Act::Hangar);
    hintBar(true,true,false);
}
void Interface::event(){
    auto& g=*game;auto& choice=g.choice;int i=choice.course;
    auto& level=courses[i];Color col=Color(level.color);
    c.horizontal(0,0,w*.39f,h,ink.alpha(.983f),ink.alpha(.805f));
    c.horizontal(w*.39f,0,w*.265f,h,ink.alpha(.805f),none);
    c.vertical(0,h*.55f,w,h*.45f,none,ink.alpha(.936f));
    float x=gutter,y=vOffset+89;
    pageTitle(modeName[int(choice.mode)],modeEn[int(choice.mode)],x,y);
    c.fitted(descriptions[int(choice.mode)],x+2,y+82,19,533,Regular,Color(0xd7e5ed));
    y+=159;
    if(choice.mode==Mode::Cup){
        auto& cup=g.profile.cup;
        for(int k=0;k<4;k++){
            float lx=x+(k%2)*242,ly=y+int(k/2)*47;bool cur=k==i;
            c.box(lx,ly,227,40,cur?col:slate.alpha(.88f));c.text(fmt("%02d",k+1),lx+12,ly+20,15,Mono,cur?ink:muted);
            c.text(courses[k].title,lx+47,ly+20,18,CN,cur?ink:milk);
            if(cup.active&&k<cup.stage)c.text(fmt("P%d",cup.results[k]),lx+209,ly+20,16,Bold,sea,Right);
        }
        c.text(g.cupInProgress()?fmt("当前总分  %d     排名  %d / 8",cup.points[0],cup.rank()):"冠军奖励   /   黑金限定涂装",x+2,y+117,17,CN,gold);
    }else{
        for(int j=0;j<4;j++){
            float lx=x+j*121;
            Rect box{lx,y,112,112};
            c.box(box,i==j?col:slate.alpha(.813f));
            trackMap(g.tracks[j],{lx+21,y+18,70,70},i==j?ink:milk);
            c.text(fmt("0%d",j+1),lx+12,y+96,13,Mono,i==j?ink:muted);
            add(box,Act::Course,0,-1,j);
        }
        if(choice.mode==Mode::Trial){
            auto& best=g.profile.records[i];
            c.text("单圈最佳   "+timerText(best.fastestLap),x+2,y+145,17,CN,milk);
            stars(x+382,y+143,best.trialMedal,9);
        }else if(choice.mode==Mode::Rush){
            auto& rec=g.profile.records[i];
            c.text(fmt("最佳成绩  %d 分     光环  %d / %d",rec.highScore,rec.rings,int(g.tracks[i].rings.size())),x+2,y+145,17,CN,milk);
            stars(x+382,y+143,rec.rushMedal,9);
        }
    }
    rows(x,vOffset+429,463,68,23);
    float right=w-gutter,by=h-153;
    c.text(level.title,right-3,by-43,46,CN,milk,Right,2.3f,.11f);
    c.text(level.english,right,by+2,17,Bold,col,Right,2.5f);
    c.text(fmt("%.2f KM   /   %s   /   %d 处增压带",g.tracks[i].length*.001f,level.weather,int(g.tracks[i].pads.size())),right,by+38,17,CN,milk,Right,.4f);
    hintBar(true);
}

void Interface::hangar(){
    auto& g=*game;auto& spec=hulls[g.hangarHull];auto& paint=paints[g.hangarPaint];
    float x=gutter,y=vOffset+94;
    c.horizontal(0,0,w*.53f,h,ink.alpha(.968f),none);
    c.vertical(0,0,w,200,ink.alpha(.61f),none);
    c.vertical(0,h-357,w,357,none,ink.alpha(.973f));
    pageTitle("竞速艇库","HANGAR  /  "+std::string(spec.number),x,y);
    c.text(fmt("%s",spec.english),x,vOffset+240,59,Racer,milk,Left,-1.9f);
    c.text(spec.title,x+3,vOffset+303,35,CN,milk,Left,3,.11f);
    c.slash(x+111,vOffset+286,112,34,7,sea);
    c.text(spec.className,x+170,vOffset+303,18,CN,ink,Center,1.6f);
    c.text(spec.story,x+4,vOffset+361,17,Regular,milk);
    auto gauge=[&](const char* label,float val,int j){
        float top=vOffset+424+j*39;
        c.text(label,x+3,top,17,CN,milk,Left,1.7);
        for(int k=0;k<13;k++){
            Color tint=k<val*13?sea:ghost;
            c.slash(x+86+k*16,top-5.5f,12.1f,11,3.5f,tint);
        }
        c.text(fmt("%02d",int(val*100)),x+340,top,16,Mono,milk,Right);
    };
    gauge("极速",.55f+(spec.speed-100.f)*.031f,0);
    gauge("提速",spec.accel*.805f,1);gauge("转向",spec.agility*.80f,2);gauge("增压",spec.overdrive*.788f,3);
    float bx=x,by=h-288;
    rows(bx,by,371,49.f,20.f);
    float px=w-gutter-597;
    c.text(paint.name,px+4,h-233,23,CN,milk,Left,1);
    c.text("LIVERY   /   "+fmt("%02d",g.hangarPaint+1),w-gutter,h-233,14,Mono,muted,Right,2);
    for(int j=0;j<palettes;j++){
        float left=px+j*46.f;
        auto p=paints[j];
        c.slash(left,h-193,36,40,8,Color(p.primary));
        c.slash(left,h-193+30,36,10,2,Color(p.secondary));
        if(j==g.hangarPaint){
            c.stroke({left-2,h-145},{left+36,h-145},3,sea);
            c.diamond(left+22,h-206,4.8f,sea);
        }
        if(!g.profile.unlocked(j)){
            c.circle(left+22,h-174,12,ink.alpha(.87f));
            c.ring({left+22,h-177},4.3f,2.1f,gold);c.box(left+16,h-176,12,9,gold);
        }
        add({left-1,h-197,45,50},Act::Paint,0,-1,j);
    }
    if(!g.profile.unlocked(g.hangarPaint))c.text(g.profile.condition(g.hangarPaint),w-gutter,h-113,16,CN,gold,Right);
    else c.text(g.controllerMode?"右摇杆旋转    /    肩键切换涂装":"鼠标拖动旋转    /    滚轮缩放",w-gutter,h-113,16,CN,muted,Right);
    hintBar(false);
}
void Interface::options(){
    auto& g=*game;
    shade(1.22f);float x=gutter;
    pageTitle("系统设置","SYSTEM  /  OPTIONS",x,vOffset+89);
    rows(x,vOffset+205,534,57.f,21.f);
    float rx=w*.53f,ty=vOffset+237;
    for(int j=0;j<2;j++){
        Rect a{rx+j*224,ty-48,209,48};bool active=g.optionPage==j;
        c.slash(a.x,a.y,a.w,a.h,9,active?sea:slate);
        c.text(j?"画面与声音":"驾驶与操作",a.cx()+4,a.cy(),18.7f,CN,active?ink:milk,Center,1.f);
        add(a,Act::OptionTab,0,-1,j);
    }
    auto selected=g.menu().at(g.selected);
    c.text(selected.label,rx,ty+96,36,CN,milk,Left,1.5f,.1f);
    c.fitted(g.help(selected.action),rx,ty+158,19,w-rx-gutter,Regular,muted);
    if(g.optionPage==0){
        c.text("驾驶提示",rx,ty+280,18,CN,sea,Left,1.6);
        c.text("过弯时先轻点方向键，再按住漂移。",rx,ty+326,17,Regular,milk);
        c.text("出弯前松开漂移键，将积蓄的能量转成推力。",rx,ty+360,17,Regular,milk);
    }else{
        c.text("图形设置",rx,ty+280,18,CN,sea,Left,1.6);
        c.text("精细画质适合拍照。帧率不稳时可调至均衡或流畅。",rx,ty+326,17,Regular,milk);
        c.text("F  切换全屏     M  静音",rx,ty+360,17,CN,muted);
    }
    hintBar(false);
}
void Interface::records(){
    auto& g=*game;auto& profile=g.profile;
    shade(1.32f);float x=gutter;
    pageTitle("车手档案","PILOT  /  CAREER",x,vOffset+90);
    auto stat=[&](int i,std::string label,std::string value,std::string unit){
        float k=x+(w-2*x)*i/6.f;float y=vOffset+226;
        c.text(label,k,y,17,CN,muted,Left,1.51f);
        float wid=c.text(value,k-2,y+62,51,Narrow,milk);
        c.text(unit,k+wid+9,y+73,16,Bold,sea);
    };
    stat(0,"完成场次",std::to_string(profile.starts),"");
    stat(1,"分站冠军",std::to_string(profile.victories),"");
    stat(2,"行驶里程",fmt("%.1f",profile.metres*.001f),"KM");
    stat(3,"最高速度",std::to_string(int(profile.topSpeed*(g.settings().unitsMPH?2.236936f:3.6f)+.5f)),g.settings().unitsMPH?"MPH":"KM/H");
    stat(4,"挑战星",std::to_string(profile.medals()),"/ 24");
    stat(5,"生涯星",std::to_string(profile.storyStars()),"/ 36");
    float y=vOffset+376;
    int id=g.choice.course;
    for(int i=0;i<4;i++){
        auto& rec=profile.records[i];auto& a=courses[i];
        bool active=i==id;
        float spacing=(w-2*x)/4,boxW=spacing-18,x0=x+spacing*i;
        Rect rect{x0,y,boxW,270};
        c.box(rect,slate.alpha(active?.93f:.56f));c.box(x0,y,boxW,4,active?sea:ghost);
        c.text(a.title,x0+22,y+40,22,CN,active?sea:milk,Left,1.2f);
        c.text(fmt("0%d",i+1),x0+boxW-23,y+40,19,Mono,muted,Right);
        auto line=[&](const char* key,std::string val,int j){
            c.text(key,x0+22,y+80+j*36,16,Regular,muted);
            c.text(val,x0+boxW-22,y+80+j*36,17,Mono,milk,Right);
        };
        line("竞速名次",rec.bestPlace?fmt("P%d",rec.bestPlace):"--",0);
        line("淘汰赛名次",profile.survivalBest[i]?fmt("P%d",profile.survivalBest[i]):"--",3);
        line("最快计时圈",timerText(rec.fastestLap),1);line("逐光得分",std::to_string(rec.highScore),2);
        c.text("计时",x0+22,y+233,15,CN,muted);stars(x0+71,y+232,rec.trialMedal,8.2f);
        c.text("逐光",x0+boxW*.54f,y+233,15,CN,muted);stars(x0+boxW*.54f+48,y+232,rec.rushMedal,8.2f);
        add(rect,Act::Course,0,-1,i);
    }
    rows(x,vOffset+664,386,43,19);
    c.text(profile.goldPaint()?"冠军黑金涂装已解锁":"黑金涂装  /  赢得锦标赛或累计获得 16 颗挑战星",w-gutter,h-157,19,CN,gold,Right);
    c.text(fmt("锦标赛冠军  %d    ·    完美起步  %d    ·    超车  %d",profile.trophies,profile.perfects,profile.passes),w-gutter,h-119,16,Regular,muted,Right);
    hintBar(false);
}
void Interface::manual(){
    auto& g=*game;int active=g.manualPage;bool pad=g.controllerMode;
    shade(1.37f);float x=gutter;pageTitle("驾驶指南","FLIGHT  /  HANDBOOK",x,vOffset+90);
    float top=vOffset+202;
    for(int i=0;i<4;i++){
        Rect box{x+i*187,top,172,46};
        c.slash(box.x,box.y,box.w,box.h,8,i==active?sea:slate);
        c.text(std::array<const char*,4>{"基础操作","弯道与增压","比赛规则","生涯与巡览"}[i],box.cx()+4,box.cy(),19,CN,i==active?ink:milk,Center,1);
        add(box,Act::Next,0,-1,i);
    }
    if(active==0){
        const char* key[]={"W / S","A / D","SPACE","SHIFT","Q","C","P","TAB","ESC","R"};
        const char* button[]={"RT / LT","L","X","A","LB","Y","VIEW","D-PAD","MENU","B"};
        const char* content[]={"加速 / 刹车","向左 / 向右","按住漂移，松开加速","持续增压","按住后视","切换视角","拍照模式","隐藏界面","暂停或继续","重新开始"};
        for(int i=0;i<10;i++){
            float k=x+(i/5)*(w-2*x)*.53f;
            float y=top+125+(i%5)*77;
            c.slash(k,y-22,141,44,9,Color(0x1b3b50));
            c.text(pad?button[i]:key[i],k+75,y,20,Bold,sea,Center,1);
            c.text(content[i],k+178,y,22,CN,milk);
            c.horizontal(k,y+39,(w-2*x)*.44f,1,ghost,none);
        }
        c.text(pad?"按下确认键可跳过赛前镜头。":"方向键同样可以驾驶。按下回车可跳过赛前镜头。",x,h-167,19,CN,muted);
    }else{
        const char* names[][4]={{"完美起步","漂移蓄能","尾流跟车","海上增压带"},{"单站竞速","巡回锦标赛","计时挑战","逐光试炼"},{"生涯航线","章节奖励","末位淘汰","赛道巡览"}};
        const char* body[][4]={{
            "倒计时最后 0.7 秒内按下加速并保持，绿灯亮起时可获得额外推力。",
            "入弯时朝弯心转向并按住漂移键。蓄能条过线后松开，蓄能越满，加速越久。",
            "在前艇正后方保持 5 至 60 米距离，借助尾流提升速度并补充能量。",
            "青色箭头提供短时推力，橙色箭头让艇跃起。腾空时仍能转向和增压。"
        },{
            "与七名对手同台竞速。冲线名次决定成绩，前 3 名可获得奖牌。",
            "四站各跑两圈。名次从高到低依次获得 15、12、10、8、6、4、2、1 分。",
            "以飞行速度出发，取最快单圈。平均时速达到 303、357、407 公里可获 1 至 3 星。",
            "一圈内命中 50%、70%、90% 的光环分别获得 1 至 3 星。连击和提早冲线还能加分。"
        },{
            "完成主目标即可开启下一场。重跑时再次达成主目标，就能补齐额外的生涯星。",
            "每章三场，通关后可在竞速艇库装备本章涂装。挑战星和生涯星分别统计。",
            "第 17 秒淘汰末位，此后每 12 秒淘汰一艘。坚持到第 89 秒，最后一艘获胜。",
            pad?"在主菜单按 X 进入巡览。肩键换赛道，Y 换镜头，按 A 开赛。":"主菜单按 V 进入巡览。Q 和 E 换赛道，C 换镜头，P 拍照，回车开赛。"
        }};
        for(int i=0;i<4;i++){
            float y=top+117+i*103;
            c.text(fmt("%02d",i+1),x,y,38,Narrow,sea);
            c.text(names[active-1][i],x+83,y,25,CN,milk,Left,1.33f,.07f);
            c.fitted(body[active-1][i],x+319,y,20,w-2*x-352,Regular,milk);
            c.horizontal(x,y+52,w-2*x,1.15f,ghost,ghost.alpha(.29f));
        }
        if(active==2)c.text("积分相同优先比较分站冠军数量，再比较最近一站的名次。",x,h-163,17,Regular,muted);
    }
    c.text(fmt("%d   /   4",active+1),w-gutter,h-132,22,Mono,sea,Right);
    hintBar(false,false,true);
    keycap(gutter,h-43,pad?"LB / RB":"A / D","切换页面");
}
void Interface::paused(){
    auto& g=*game;auto& r=*g.race;
    shade(.96f);float y=vOffset+109;
    pageTitle("比赛暂停","PAUSE  /  "+std::string(r.track.info().english),gutter,y);
    c.text(std::string(r.track.info().title)+"   /   "+modeName[int(r.config.mode)],gutter+2,y+92,21,CN,muted,Left,.81f);
    rows(gutter,vOffset+304,413,66,23);
    float right=w-gutter;
    if(r.config.duel()){
        float k=w-gutter-490;
        seating(k,vOffset+271,490,0);seating(k,vOffset+395,490,1);
    }else if(r.config.career()){
        float size=std::min(668.f,w-2*gutter-470.f);
        missionGoals(r,{right-size,vOffset+212,size,354},false);
    }
    c.text(timerText(r.clock()),right,h-212,47,Narrow,milk,Right,.27f);
    c.text(r.config.knockout()?fmt("剩余 %d 艘    ·    %.1f 秒后淘汰",r.activeCount(),r.timeLeft()):fmt("第 %d / %d 圈    ·    %.0f%%",r.lap(),r.config.laps,r.progress()*100),right,h-155,20,CN,sea,Right);
    hintBar(false);
}
void Interface::confirm(){
    auto& g=*game;
    c.box(0,0,w,h,ink.alpha(.79f));
    const char* titles[]={"退出游戏？","结束本场比赛？","从起点重来？","重新开始锦标赛？"};
    const char* messages[]={"已完成的成绩和设置已保存。","本场未完成的成绩将丢失。之前完成的分站仍然保留。","本场进度将被重置。已保存的最佳圈速不受影响。","当前锦标赛积分将清空。个人纪录和解锁内容会保留。"};
    float x=w*.5f-334,y=h*.5f-177;
    c.box(x,y,668,354,slate);c.box(x,y,668,4,hot);c.flashLines(x+51,y+41,8,24,hot);
    c.text(titles[int(g.prompt)],x+49,y+112,37,CN,milk,Left,1,.1f);
    c.fitted(messages[int(g.prompt)],x+49,y+172,19,568,Regular,muted);
    float k=x+46;
    for(int i=0;i<2;i++){
        Rect a{k+294*i,y+243,269,62};bool sel=g.selected==i;
        c.slash(a.x,a.y,a.w,a.h,11,sel?(i?hot:sea):ink);
        c.text(i?"确认":"取消",a.cx()+5,a.cy(),24,CN,sel?ink:milk,Center,1.6f);
        add(a,i?Act::Confirm:Act::Cancel,0,i);
    }
}
void Interface::toast(){
    if(game->noticeTime<=0||game->takePhoto)return;
    auto& str=game->notice;
    float span=c.measure(str,18,CN)+61,alpha=smooth(0,.23f,game->noticeTime);
    float y=h-111;float x=(w-span)*.5f;
    c.slash(x,y,span,43,9,ink.alpha(.94f*alpha));
    c.slash(x,y,4,43,9,sea.alpha(alpha));
    c.text(str,w*.5f+4,y+21,18,CN,milk.alpha(alpha),Center);
}
void Interface::render(Game& state,const Shot& shot,int width,int height,GLuint target){
    game=&state;
    c.begin(width,height);w=c.W;h=c.H;vOffset=(h-900)*.5f;gutter=clamp(w*.061f,64.f,138.f);hits.clear();
    anim=smooth(.0f,.22f,state.age);
    switch(game->page){
    case Page::Home:home();break;
    case Page::Career:career();break;
    case Page::Versus:matchup();break;
    case Page::Archive:archive();break;
    case Page::Export:exportClip();break;
    case Page::Tour:tour();break;
    case Page::Event:event();break;
    case Page::Hangar:hangar();break;
    case Page::Options:options();break;
    case Page::Records:records();break;
    case Page::Manual:manual();break;
    case Page::Paused:paused();break;
    case Page::Run:if(state.race->config.duel())duel();else racing(shot);break;
    case Page::Results:results(false);break;
    case Page::Standings:results(true);break;
    case Page::Replay:replay();break;
    case Page::Photo:photo();break;
    case Page::Confirm:confirm();break;
    }
    if(!game->hideUI&&game->settings().showFPS&&game->fps>0&&!game->takePhoto){
        c.box(4,h-27,93,24,ink.alpha(.76f));c.text(fmt("%4.0f FPS",game->fps),12,h-15,14,Mono,sea);
    }
    if(!game->hideUI)toast();
    if(game->age<.19f&&game->page!=Page::Run&&game->page!=Page::Photo&&game->page!=Page::Replay)
        c.box(0,0,w,h,ink.alpha(.24f*(1-anim)));
    c.draw(target);
}
} // namespace tide
