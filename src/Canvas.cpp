#include "Canvas.hpp"

namespace tide {
namespace {
int scalar(std::string_view str,size_t& at){
    if(at>=str.size())return 0;
    uint32_t c=(unsigned char)str[at++];
    if(c<128)return (int)c;
    int left=(c>>5)==6?1:(c>>4)==14?2:3;
    c&=(1u<<(6-left))-1;
    while(left--){if(at>=str.size())return '?';c=(c<<6)|((unsigned char)str[at++]&63);}
    return c>65535?'?':(int)c;
}
}
void Canvas::init(const std::string& root){
    const char *names[FaceCount]={"PingFangSC-Semibold","PingFangSC-Regular","AvenirNext-DemiBold",
        "AvenirNext-HeavyItalic","AvenirNextCondensed-HeavyItalic","Menlo-Bold","DINAlternate-Bold","AvenirNext-Medium"};
    for(int i=0;i<FaceCount;i++){
        auto name=CFStringCreateWithCString(nullptr,names[i],kCFStringEncodingUTF8);
        fonts[i]=CTFontCreateWithName(name,em[i],nullptr);CFRelease(name);
    }
    program.init(root+"/Shaders","ui.vert","ui.frag");
    program.use();program.set("atlas",0);
    glGenVertexArrays(1,&vao);glBindVertexArray(vao);glGenBuffers(1,&vbo);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    for(int i=0;i<3;++i){
        glEnableVertexAttribArray(i);
        glVertexAttribPointer(i,i==2?4:2,GL_FLOAT,GL_FALSE,sizeof(UiVertex),(void*)(uintptr_t(i)*sizeof(V2)));
    }
    std::vector<uint8_t> zeros(size_t(size)*size);
    for(int i=0;i<16;i++)std::fill_n(zeros.data()+i*size,16,255);
    atlas.init(size,size,GL_R8,GL_RED,GL_UNSIGNED_BYTE,zeros.data(),false,false);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAX_LEVEL,4);pending=true;
    verts.reserve(46000);
    cache.reserve(1360);
    for(Face f:{Mono,Number,Racer,CN,Bold,Narrow}){
        for(auto ch:std::string_view("0123456789-:. /"))glyph(f,ch);
    }
    checkGraphics("font atlas");
}
Canvas::~Canvas(){
    for(auto f:fonts)if(f)CFRelease(f);
    if(vao)glDeleteVertexArrays(1,&vao);
    if(vbo)glDeleteBuffers(1,&vbo);
}
const Glyph& Canvas::glyph(Face type,UniChar code){
    if(code>0x2ffe&&type!=CN&&type!=Regular)type=CN;
    int key=type*65536+code;
    if(auto found=cache.find(key);found!=cache.end())return found->second;
    CGGlyph g=0;
    auto font=fonts[type];
    struct Alternate {CTFontRef ref=nullptr;~Alternate(){if(ref)CFRelease(ref);}} alternate;
    if(!CTFontGetGlyphsForCharacters(font,&code,&g,1)||g==0){
        CFStringRef s=CFStringCreateWithCharacters(nullptr,&code,1);
        alternate.ref=CTFontCreateForString(font,s,CFRangeMake(0,1));CFRelease(s);
        font=alternate.ref;
        if(!font||!CTFontGetGlyphsForCharacters(font,&code,&g,1)||g==0){
            if(code!='?')return glyph(Mono,'?');
            return fallback;
        }
    }
    float e=em[type];Glyph data;
    CGSize advance;
    CTFontGetAdvancesForGlyphs(font,kCTFontOrientationHorizontal,&g,&advance,1);
    data.advance=advance.width/e;
    auto box=CTFontGetBoundingRectsForGlyphs(font,kCTFontOrientationHorizontal,&g,nullptr,1);
    if(box.size.width<=0||box.size.height<=0)return cache.emplace(key,data).first->second;
    constexpr int pad=7;
    int left=int(std::floor(box.origin.x))-pad,bottom=int(std::floor(box.origin.y))-pad;
    int w=int(std::ceil(box.origin.x+box.size.width))-left+pad;
    int h=int(std::ceil(box.origin.y+box.size.height))-bottom+pad;
    if(penX+w+4>=size){penY+=lineHeight+3;lineHeight=0;penX=0;}
    if(penY+h+4>=size)throw std::runtime_error("UI glyph texture full");
    lineHeight=std::max(lineHeight,h);
    std::vector<uint8_t> pixels(size_t(w)*h);
    auto gray=CGColorSpaceCreateDeviceGray();
    CGContextRef ctx=CGBitmapContextCreate(pixels.data(),w,h,8,w,gray,kCGImageAlphaNone);
    CGColorSpaceRelease(gray);
    if(!ctx)throw std::runtime_error("Unable to create glyph context");
    CGContextSetGrayFillColor(ctx,1.,1.);CGContextSetAllowsFontSmoothing(ctx,false);
    CGContextSetShouldSmoothFonts(ctx,false);CGContextSetShouldAntialias(ctx,true);
    CGPoint origin=CGPointMake(-left,-bottom);CTFontDrawGlyphs(font,&g,&origin,1,ctx);CGContextRelease(ctx);
    atlas.bind();glPixelStorei(GL_UNPACK_ALIGNMENT,1);
    glTexSubImage2D(GL_TEXTURE_2D,0,penX,penY,w,h,GL_RED,GL_UNSIGNED_BYTE,pixels.data());
    glPixelStorei(GL_UNPACK_ALIGNMENT,4);pending=true;
    float center=(type==CN||type==Regular)?.383f:float(CTFontGetCapHeight(font))*.5f/e;
    data.a={left/e,center-(h+bottom)/e};data.b={(left+w)/e,center-bottom/e};
    data.ua=V2(float(penX),float(penY))/size;data.ub=V2(float(penX+w),float(penY+h))/size;
    penX+=w+3;
    return cache.emplace(key,data).first->second;
}
void Canvas::begin(int width,int height){
    pxW=std::max(2,width);pxH=std::max(2,height);
    float scale=std::min(pxH/900.f,pxW/1330.f);
    W=pxW/scale;H=pxH/scale;globalAlpha=1;verts.clear();
}
void Canvas::draw(GLuint target){
    if(verts.empty())return;
    glBindFramebuffer(GL_FRAMEBUFFER,target);glViewport(0,0,pxW,pxH);
    glDisable(GL_DEPTH_TEST);glDisable(GL_CULL_FACE);glDisable(GL_SCISSOR_TEST);glEnable(GL_BLEND);
    glBlendFuncSeparate(GL_SRC_ALPHA,GL_ONE_MINUS_SRC_ALPHA,GL_ONE,GL_ONE_MINUS_SRC_ALPHA);
    program.use();program.set("view",V2(W,H));atlas.bind();
    if(pending){glGenerateMipmap(GL_TEXTURE_2D);pending=false;}
    glBindVertexArray(vao);glBindBuffer(GL_ARRAY_BUFFER,vbo);
    glBufferData(GL_ARRAY_BUFFER,verts.size()*sizeof(UiVertex),verts.data(),GL_STREAM_DRAW);
    glDrawArrays(GL_TRIANGLES,0,int(verts.size()));
    glDisable(GL_BLEND);glBindVertexArray(0);glUseProgram(0);
}
void Canvas::box(float x,float y,float w,float h,Color c){quad({x,y},{x+w,y},{x+w,y+h},{x,y+h},c);}
void Canvas::tri(V2 a,V2 b,V2 c,Color col){add(a,white,col);add(b,white,col);add(c,white,col);}
void Canvas::quad(V2 a,V2 b,V2 c,V2 d,Color col){tri(a,b,c,col);tri(a,c,d,col);}
void Canvas::gradient(V2 a,V2 b,V2 c,V2 d,Color ca,Color cb,Color cc,Color cd){
    add(a,white,ca);add(b,white,cb);add(c,white,cc);add(a,white,ca);add(c,white,cc);add(d,white,cd);
}
void Canvas::horizontal(float x,float y,float w,float h,Color from,Color to){gradient({x,y},{x+w,y},{x+w,y+h},{x,y+h},from,to,to,from);}
void Canvas::vertical(float x,float y,float w,float h,Color from,Color to){gradient({x,y},{x+w,y},{x+w,y+h},{x,y+h},from,from,to,to);}
void Canvas::slash(float x,float y,float w,float h,float skew,Color c){quad({x+skew,y},{x+w+skew,y},{x+w,y+h},{x,y+h},c);}
void Canvas::stroke(V2 a,V2 b,float w,Color ink){
    V2 u=norm(b-a),v=V2(-u.y,u.x)*(.5f*w);
    quad(a+v,b+v,b-v,a-v,ink);
}
void Canvas::circle(float x,float y,float r,Color ink,int n){
    V2 c{x,y};for(int i=0;i<n;i++)tri(c,c+unit(tau*i/n)*r,c+unit(tau*(i+1)/n)*r,ink);
}
void Canvas::arc(V2 center,float r,float w,float a,float b,Color ink,int steps){
    if(steps<=0||a==b)return;
    for(int i=0;i<steps;i++){
        V2 x=unit(lerp(a,b,float(i)/steps)),y=unit(lerp(a,b,float(i+1)/steps));
        quad(center+x*(r-w*.5f),center+x*(r+w*.5f),center+y*(r+w*.5f),center+y*(r-w*.5f),ink);
    }
}
void Canvas::edge(Rect r,float w,Color ink){
    box(r.x,r.y,r.w,w,ink);box(r.x,r.y+r.h-w,r.w,w,ink);
    box(r.x,r.y,w,r.h,ink);box(r.x+r.w-w,r.y,w,r.h,ink);
}
void Canvas::diamond(float x,float y,float w,Color c){quad({x,y-w},{x+w,y},{x,y+w},{x-w,y},c);}
void Canvas::chevron(float x,float y,float h,float w,Color ink,float rot){
    V2 forward=unit(rot),up{-forward.y,forward.x};V2 c{x,y};
    V2 mid=c+forward*h*.29f;
    V2 a=c-forward*h*.29f+up*h*.5f,b=c-forward*h*.29f-up*h*.5f;
    quad(a,mid,mid-forward*w,a-forward*w,ink);quad(mid,b,b-forward*w,mid-forward*w,ink);
}
float Canvas::textImpl(std::string_view s,Face type,float fontSize,float kern,bool draw,float x,float y,Color ink,float slant){
    float pen=0;
    for(size_t i=0;i<s.size();){
        auto code=scalar(s,i);const Glyph& c=glyph(type,(UniChar)code);
        if(draw&&c.ub.x!=c.ua.x){
            float x0=x+pen+c.a.x*fontSize,x1=x+pen+c.b.x*fontSize;
            float y0=y+c.a.y*fontSize,y1=y+c.b.y*fontSize;
            float upper=(y-y0)*slant,lower=(y-y1)*slant;
            V2 a{x0+upper,y0},b{x1+upper,y0},d{x0+lower,y1},e{x1+lower,y1};
            add(a,c.ua,ink);add(b,{c.ub.x,c.ua.y},ink);add(e,c.ub,ink);
            add(a,c.ua,ink);add(e,c.ub,ink);add(d,{c.ua.x,c.ub.y},ink);
        }
        pen+=c.advance*fontSize+(i<s.size()?kern:0);
    }
    return pen;
}
float Canvas::measure(std::string_view text,float sz,Face face,float kern){
    return textImpl(text,face,sz,kern,false,0,0,{},0);
}
float Canvas::text(std::string_view s,float x,float y,float sz,Face type,Color c,Align a,float kern,float slant){
    if(a!=Left)x-=measure(s,sz,type,kern)*(a==Right?1:.5f);
    return textImpl(s,type,sz,kern,true,x,y,c,slant);
}
float Canvas::fitted(std::string_view s,float x,float y,float sz,float maxW,Face type,Color c,Align a,float kern,float slant){
    float total=measure(s,sz,type,kern);float k=std::min(1.f,maxW/std::max(total,.01f));
    return text(s,x,y,sz*k,type,c,a,kern*k,slant);
}
void Canvas::emblem(float x,float y,float size,Color base,Color tip){
    auto v=[&](float a,float b){return V2{x+size*(a*.005f),y+size*((b-36)*.005f)};};
    quad(v(0,138),v(77,36),v(108,36),v(60,104),base);
    quad(v(0,138),v(60,104),v(150,104),v(125,138),base);
    quad(v(49,154),v(135,154),v(142,186),v(25,186),base);
    quad(v(135,154),v(200,64),v(200,109),v(142,186),base);
    quad(v(90,87),v(127,36),v(180,36),v(143,87),tip);
}
void Canvas::flashLines(float x,float y,float w,float h,Color ink,int n){
    for(int i=0;i<n;i++)slash(x+i*w*1.55f,y,w,h,h*.33f,ink.alpha(1.f-i*.49f/std::max(1,n-1)));
}
} // namespace tide
