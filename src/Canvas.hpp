#pragma once
#include "Graphics.hpp"
#include <CoreText/CoreText.h>
namespace tide {
struct Color {
    float r,g,b,a;
    constexpr Color():r(1),g(1),b(1),a(1){}
    constexpr Color(uint32_t c,float a=1):Color(rgb(c),a){}
    constexpr Color(V3 c,float a):r(c.x),g(c.y),b(c.z),a(a){}
    constexpr Color alpha(float k)const{return {{r,g,b},a*k};}
    constexpr V3 rgbValue()const{return {r,g,b};}
};
inline Color mix(Color a,Color b,float t){return {mix(a.rgbValue(),b.rgbValue(),t),lerp(a.a,b.a,t)};}
struct Rect{
    float x=0,y=0,w=0,h=0;
    bool has(float px,float py)const{return px>=x&&py>=y&&px<=x+w&&py<=y+h;}
    float cx()const{return x+w*.5f;}
    float cy()const{return y+h*.5f;}
};
enum Face:int {CN,Regular,Bold,Racer,Narrow,Mono,Number,Book,FaceCount};
enum Align:int {Left,Center,Right};
struct Glyph {
    V2 a{},b{},ua{},ub{};
    float advance=0;
};
struct UiVertex{
    V2 p;V2 t;Color color;
};
class Canvas{
    static constexpr int size=4096;
    std::array<CTFontRef,FaceCount> fonts{};
    std::array<float,FaceCount> em{84,76,94,147,153,81,128,89};
    std::unordered_map<int,Glyph> cache;
    Glyph fallback;
    Texture atlas;
    Program program;
    GLuint vao=0,vbo=0;
    int penX=32,penY=0,lineHeight=1;
    V2 white{8.f/size,8.f/size};
    bool pending=false;
    std::vector<UiVertex> verts;
    float globalAlpha=1;
    const Glyph& glyph(Face type,UniChar code);
    void add(V2 a,V2 uv,Color c){verts.push_back({a,uv,c.alpha(globalAlpha)});}
    float textImpl(std::string_view text,Face type,float fontSize,float kern,bool draw,float x,float y,Color ink,float slant);
public:
    float W=1600,H=900;
    int pxW=1600,pxH=900;
    void init(const std::string& root);
    ~Canvas();
    void begin(int width,int height);
    void draw(GLuint target=0);
    void opacity(float k){globalAlpha=sat(k);}
    float opacity()const{return globalAlpha;}
    void box(float x,float y,float w,float h,Color c);
    void box(Rect r,Color c){box(r.x,r.y,r.w,r.h,c);}
    void tri(V2 a,V2 b,V2 c,Color ink);
    void quad(V2 a,V2 b,V2 c,V2 d,Color ink);
    void gradient(V2 a,V2 b,V2 c,V2 d,Color c1,Color c2,Color c3,Color c4);
    void horizontal(float x,float y,float w,float h,Color from,Color to);
    void vertical(float x,float y,float w,float h,Color from,Color to);
    void slash(float x,float y,float w,float h,float skew,Color ink);
    void stroke(V2 a,V2 b,float w,Color ink);
    void circle(float x,float y,float r,Color ink,int n=28);
    void arc(V2 center,float r,float width,float a,float b,Color ink,int steps=64);
    void ring(V2 c,float radius,float width,Color ink,int steps=64){arc(c,radius,width,0,tau,ink,steps);}
    void edge(Rect r,float w,Color ink);
    void diamond(float x,float y,float w,Color ink);
    void chevron(float x,float y,float h,float w,Color ink,float rot=0);
    float measure(std::string_view text,float sz,Face face=CN,float kern=0);
    float text(std::string_view str,float x,float y,float sz,Face face=CN,Color ink={},Align a=Left,float kern=0,float slant=0);
    float fitted(std::string_view str,float x,float y,float sz,float maxWidth,Face face=CN,Color ink={},Align a=Left,float kern=0,float slant=0);
    void emblem(float x,float y,float size,Color base,Color accent);
    void flashLines(float x,float y,float w,float h,Color ink,int n=3);
};
} // namespace tide
