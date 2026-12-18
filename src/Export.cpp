#include "Interface.hpp"
#include <algorithm>
namespace tide {
using namespace palette;
int Game::clipFrames()const{
    if(!race||race->replay.empty())return 0;
    return std::max(0,std::min(clip.seconds()*clip.fps(),int(std::floor((race->replay.back().time-clip.begin)*clip.fps()/rates[playRate]+.0001f))));
}
std::vector<Item> Game::clipMenu()const{
    if(clip.rendering)return {{Act::StopClip,"取消导出"}};
    return {{Act::ClipGo,"开始导出"},
        {Act::ClipTime,"起点",clip.begin>.001f?timerText(clip.begin):"00:00.000",true},
        {Act::ClipLength,"片长上限",fmt("%d 秒",clip.seconds()),true},
        {Act::ClipSize,"分辨率",clip.high?"1080p":"720p",true},
        {Act::ClipRate,"每秒帧数",fmt("%d FPS",clip.fps()),true},
        {Act::ClipSound,"游戏声音",clip.sound&&settings().master?"开":"关",true},
        {Act::Back,"返回录像"}};
}
void Game::configureClip(Act code,int d){
    if(!race||race->replay.size()<2)return;
    auto& c=clip;
    if(c.rendering){
        if(code==Act::StopClip){
            c.rendering=false;c.index=0;replayTime=c.begin;selected=0;
            toast("已取消导出");tone(Blip::Return);
        }
        return;
    }
    float first=race->replay.front().time,last=race->replay.back().time,speed=rates[playRate];
    if(code==Act::Export&&page==Page::Replay){
        c.previousTime=replayTime;c.begin=replayTime;c.index=0;
        if(last-replayTime<speed*.5f)c.begin=std::max(first,last-c.seconds()*speed);
        replayRunning=false;hideUI=false;transition(Page::Export);
    }else if(page==Page::Export){
        switch(code){
        case Act::ClipTime:c.begin=clamp(c.begin+float(d),first,std::max(first,last-speed*.5f));break;
        case Act::ClipLength:c.duration=(c.duration+d+4)%4;break;
        case Act::ClipSize:c.high=!c.high;break;
        case Act::ClipRate:c.fast=!c.fast;break;
        case Act::ClipSound:
            if(!settings().master){toast("当前总音量为零，片段将保持静音");return;}
            c.sound=!c.sound;break;
        case Act::ClipGo:
            if(clipFrames()<1){toast("请把起点向前移动");return;}
            c.index=0;c.rendering=true;selected=0;noticeTime=0;age=.4f;
            tones.clear();sounds.clear();break;
        default:return;
        }
    }else return;
    replayTime=c.begin;
    if(!c.rendering)tone(Blip::Change);
}
void Game::clipFinished(bool ok){
    clip.rendering=false;clip.index=0;
    if(page!=Page::Export)return;
    replayTime=clip.begin;selected=0;
    if(ok){
        transition(Page::Replay);
        toast("已导出 MOV   /   按 ⌘O 查看影像",5);
        tone(Blip::Unlock);
    }else{
        toast("导出失败，请检查磁盘空间或尝试 720p",5.f);tone(Blip::Error);
    }
}
void Interface::exportClip(){
    auto& g=*game;auto& clip=g.clip;
    float x=gutter,top=vOffset+96;
    float total=std::max(1,g.clipFrames());
    if(clip.rendering){
        c.vertical(0,h-300,w,300,none,ink.alpha(.94f));
        c.text(!clip.index&&clip.sound&&g.settings().master?"准备声音":"正在导出",x,h-158,27,CN,milk,Left,1);
        c.text(fmt("%d%%",int(100*clip.index/total)),x+184,h-161,38,Narrow,sea);
        float span=w-2*gutter-235;
        c.box(x,h-97,span,6,ghost);c.box(x,h-97,span*clip.index/total,6,sea);
        c.text(clip.index<int(total)?fmt("%04d   /   %04d",clip.index,int(total)):"写入文件",x,h-54,17,Mono,milk);
        smallButton({w-x-177,h-134,169,57},"取消导出",Act::StopClip);
        return;
    }
    c.horizontal(0,0,w*.56f,h,ink.alpha(.98f),none);
    c.vertical(0,h-306,w,306,none,ink.alpha(.96f));
    pageTitle("导出片段","CLIP   /   QUICKTIME",x,top);
    rows(x,vOffset+216,446,70,22);
    float right=w-x;
    c.text(g.race->track.info().title,right,h-241,34,CN,milk,Right,1.28f,.12f);
    c.text(fmt("%d × %d   /   %d FPS   /   %.2f s",clip.width(),clip.height(),clip.fps(),total/clip.fps()),right,h-184,21,Mono,sea,Right);
    c.text(fmt("跟随 %s   ·   %.2f×   ·   %s",g.race->driver(g.follow),Game::rates[g.playRate],clip.sound&&g.settings().master?"立体声":"静音"),right,h-134,18,CN,milk,Right);
    c.fitted("采用当前镜头和回放速度，隐藏比赛界面。",x+3,vOffset+753,17,487,CN,milk);
    hintBar(false);
}
} // namespace tide
