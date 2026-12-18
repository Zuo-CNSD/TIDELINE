#pragma once
#include "Interface.hpp"
namespace tide {
// The window and the headless renderer deliberately share the same game client.
class Client {
    int active=-1;
    Page drawnPage=Page::Home;
    bool interactive=false;
    std::string root;
public:
    Game game;
    Interface ui;
    Renderer renderer;
    Director director;
    Shot shot,guestShot;
    Client(const std::filesystem::path& saveDir,std::string resources):
        root(std::move(resources)),game(saveDir){}
    bool pending()const{return active!=game.visualCourse();}
    void initUI(){ui.init(root,game);}
    void initWorld(){renderer.init(root);}
    void install();
    void drawScene(int w,int h,GLuint target=0);
    void drawUI(int w,int h,GLuint target=0);
    bool mouse(float x,float y,bool click);
};
Image captureFrame(int w,int h,GLuint target=0);
int snapshot(int argc,const char*const* argv,const std::string& resources);
} // namespace tide
