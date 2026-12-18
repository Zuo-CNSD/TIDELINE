#pragma once
#include "Canvas.hpp"
#include "Game.hpp"
namespace tide {
namespace palette {
constexpr Color milk{0xf3f8f8},ink{0x071322},sea{0x43f6d5},muted{0xb5c8d5},hot{0xff5936},gold{0xffcf66},
                slate{0x0f2236},blue{0x53c9ff},ghost{0xc6e0ee,.27f},dim{0x091623,.73f},pure{0xffffff},none{0x000000,0.f};
}
struct Hit {
    Rect box;
    Act action=Act::Back;
    int dir=0;
    int row=-1;
    int jump=-1;
};
class Interface {
    Canvas c;
    std::vector<Hit> hits;
    Game* game=nullptr;
    std::array<std::vector<V2>,circuits> maps;
    float w=1600,h=900,gutter=75,vOffset=0;
    float anim=1;
    const Hit* at(float x,float y)const;
    void add(Rect box,Act a,int d=0,int row=-1,int jump=-1){hits.push_back({box,a,d,row,jump});}
    void shade(float power=1.f);
    void logo(float x,float y,float size);
    void pageTitle(std::string_view title,std::string_view sub,float x,float y);
    void hintBar(bool allowHelp,bool accept=true,bool back=true);
    float keycap(float x,float y,std::string_view key,std::string_view action,Color tint=palette::milk);
    void smallButton(Rect box,std::string_view name,Act action,bool active=false,int d=0);
    void rows(float x,float y,float width,float spacing,float fontSize=25,bool numbered=false);
    void trackMap(const Track& track,Rect box,Color color,const Race* race=nullptr,bool hero=false);
    void star(float x,float y,float r,Color tint);
    void stars(float x,float y,int count,float r=9);
    void home();
    void tour();
    void career();
    void matchup();
    void duel();
    void duelBoard();
    void duelSide(Rect frame,int seat);
    void seating(float left,float top,float width,int seat);
    void missionResult();
    void missionGoals(const Race& r,Rect area,bool end);
    void event();
    void hangar();
    void options();
    void records();
    void manual();
    void paused();
    void confirm();
    void results(bool cup);
    void racing(const Shot& shot);
    void driving(const Shot& shot,const Race& race);
    void meters(const Race& race);
    void overlay(const Race& race);
    void prism(const Shot& shot,const Race& race);
    void replay();
    void archive();
    void exportClip();
    void photo();
    void toast();
public:
    void init(const std::string& root,const Game& g);
    void render(Game& state,const Shot& shot,int width,int height,GLuint target=0);
    bool mouse(Game& g,float nx,float ny,bool press);
    void loading(int width,int height,float progress,GLuint target=0);
    int hitCount()const{return int(hits.size());}
    const std::vector<Hit>& targets()const{return hits;}
};
} // namespace tide
