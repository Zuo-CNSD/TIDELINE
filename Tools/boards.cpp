#include "Image.hpp"
#include <CoreText/CoreText.h>
using namespace tide;
namespace {
struct Canvas {
    Image image;
    CGContextRef g;
    Canvas(int w,int h):image(w,h,Pixel{0,0,0,0}){
        auto rgb=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        g=CGBitmapContextCreate(image.pixels.data(),w,h,8,w*4,rgb,(uint32_t)kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
        CGColorSpaceRelease(rgb);
        CGContextSetShouldAntialias(g,true);CGContextSetAllowsFontSmoothing(g,false);
    }
    ~Canvas(){CGContextRelease(g);}
    void fill(unsigned c,float a=1){
        auto v=rgb(c);CGContextSetRGBFillColor(g,v.x,v.y,v.z,a);CGContextSetRGBStrokeColor(g,v.x,v.y,v.z,a);
    }
    void rect(float x,float y,float w,float h,unsigned c,float a=1){
        fill(c,a);CGContextFillRect(g,CGRectMake(x,y,w,h));
    }
    void disk(float x,float y,float r,unsigned c,float a=1){
        fill(c,a);CGContextFillEllipseInRect(g,CGRectMake(x-r,y-r,r*2,r*2));
    }
    void ring(float x,float y,float r,float size,unsigned c,float a=1){
        fill(c,a);CGContextSetLineWidth(g,size);CGContextStrokeEllipseInRect(g,CGRectMake(x-r,y-r,r*2,r*2));
    }
    void poly(std::initializer_list<V2> pts,unsigned c,float a=1){
        fill(c,a);bool first=true;CGContextBeginPath(g);
        for(auto p:pts){if(first)CGContextMoveToPoint(g,p.x,p.y);else CGContextAddLineToPoint(g,p.x,p.y);first=false;}
        CGContextClosePath(g);CGContextFillPath(g);
    }
    void line(V2 a,V2 b,float w,unsigned c,float alpha=1){
        fill(c,alpha);CGContextBeginPath(g);CGContextMoveToPoint(g,a.x,a.y);
        CGContextAddLineToPoint(g,b.x,b.y);CGContextSetLineWidth(g,w);CGContextStrokePath(g);
    }
    void label(std::string s,float x,float y,float w,float h,unsigned c,const char* font="AvenirNextCondensed-HeavyItalic",float ls=0,float lean=0){
        auto cf=[](const std::string& str){return CFStringCreateWithCString(nullptr,str.c_str(),kCFStringEncodingUTF8);};
        auto fname=cf(font);CTFontRef f=CTFontCreateWithName(fname,128,nullptr);
        auto text=cf(s);auto kerning=CFNumberCreate(nullptr,kCFNumberFloat32Type,&ls);
        const void* keys[]={kCTFontAttributeName,kCTForegroundColorFromContextAttributeName,kCTKernAttributeName};
        const void* values[]={f,kCFBooleanTrue,kerning};
        auto attrs=CFDictionaryCreate(nullptr,keys,values,3,&kCFTypeDictionaryKeyCallBacks,&kCFTypeDictionaryValueCallBacks);
        auto att=CFAttributedStringCreate(nullptr,text,attrs);auto line=CTLineCreateWithAttributedString(att);
        auto b=CTLineGetBoundsWithOptions(line,kCTLineBoundsUseGlyphPathBounds);
        CGContextSaveGState(g);fill(c);
        CGContextTranslateCTM(g,x,y+h);
        CGContextScaleCTM(g,w/b.size.width,-h/b.size.height);
        CGContextSetTextMatrix(g,CGAffineTransformMake(1,0,lean,1,0,0));
        CGContextSetTextPosition(g,-b.origin.x,-b.origin.y);
        CTLineDraw(line,g);
        CGContextRestoreGState(g);
        CFRelease(line);CFRelease(att);CFRelease(attrs);CFRelease(text);CFRelease(kerning);CFRelease(f);CFRelease(fname);
    }
    void mark(float x,float y,float size,unsigned ink,unsigned tip){
        CGContextSaveGState(g);CGContextTranslateCTM(g,x,y);CGContextScaleCTM(g,size/200,size/200);
        poly({{0,138},{77,36},{108,36},{60,104},{150,104},{125,138}},ink);
        poly({{49,154},{135,154},{200,64},{200,109},{142,186},{25,186}},ink);
        poly({{90,87},{127,36},{180,36},{143,87}},tip);
        CGContextRestoreGState(g);
    }
    void stripes(float x,float y,float w,float h,unsigned c,float alpha=1,int count=3){
        for(int i=0;i<count;i++){
            float p=x+w*1.45f*i;
            poly({{p,y+h},{p+h*.38f,y},{p+w+h*.38f,y},{p+w,y+h}},c,alpha);
        }
    }
};
constexpr unsigned white=0xf7ffff,red=0xff4321,teal=0x20edd4,night=0x0d1928;
constexpr auto condensed="DINCondensed-Bold",wide="AvenirNext-HeavyItalic",cn="PingFangSC-Semibold";
void plate(Canvas& p,int i){
    unsigned bg=night,fg=white,tip=red;
    if(i>=4&&i<8)bg=std::array<unsigned,4>{0x08746d,0xc94a17,0x742073,0x244f92}[i-4];
    if(i==1)bg=red;
    if(i==8)bg=0x00586e,tip=0x62ffe1;
    if(i==9)bg=0xedf4fd,fg=0x183177,tip=red;
    if(i==10)bg=0x5925c3,tip=0x94f9ff;
    if(i==11)bg=0xf7bf34,fg=night,tip=night;
    if(i==12)bg=0x152638,tip=0xbbff4a;
    if(i==13)bg=0xca1c44,tip=0xffb2c5;
    if(i>=16&&i<24)bg=0,tip=white;
    if(i>=24&&i<=26)bg=i==24?0xff5423:night;
    p.rect(0,0,1024,256,bg);
    if(i<16){
        p.stripes(565,-96,139,432,fg,.046,5);
        p.rect(0,0,1024,5,fg,.36);p.rect(0,251,1024,5,fg,.36);
    }
    switch(i){
    case 0:case 1:
        p.mark(35,15,203,white,i?night:tip);
        p.label(i?"HYDRO GP":"TIDELINE",257,49,696,119,fg,wide,-4);
        p.label(i?"海 上 飞 行 联 赛":"A N T I - G R A V I T Y    L E A G U E",264,188,598,28,fg,i?cn:condensed,4);
        p.stripes(894,186,11,28,i?night:teal);
        break;
    case 2:case 3:
        p.stripes(-45,29,45,203,tip,1,4);p.label(i==2?"PIT LANE":"BOOST",343,52,546,156,fg);
        break;
    case 4:case 5:case 6:case 7:{
        auto text=std::array<const char*,4>{"岚屿海湾","余晖港","霓雨环城","极光裂湾"}[i-4];
        p.label(fmt("0%d",i-3),40,39,203,175,fg);
        p.rect(296,33,5,190,fg);
        p.label(text,358,46,592,156,fg,cn,6,.125);break;}
    case 8:
        for(int j=0;j<3;j++)p.poly({{50.f,169.f+j*25},{139.f,37.f+j*25},{233.f,169.f+j*25},{139.f,89.f+j*25}},j?fg:tip);
        p.label("STELLA",271,47,660,128,fg,wide,-4);p.label("ENGINEERING",275,192,586,21,tip,condensed,12);break;
    case 9:
        p.ring(149,128,74,24,fg);p.disk(149,128,39,tip);
        p.line({29,186},{265,70},16,fg);
        p.label("ORBIT / 9",308,52,647,148,fg,wide,-2);break;
    case 10:
        p.disk(152,128,89,tip);p.disk(192,93,73,bg);
        for(int j=0;j<4;j++)p.rect(41,157+j*19,221,6,bg);
        p.label("LUNAR",295,58,632,137,fg,"AvenirNext-UltraLight",8);break;
    case 11:
        p.stripes(33,40,27,174,fg,1,4);p.label("JETSTREAM",277,48,694,157,fg,wide,-6);break;
    case 12:
        p.mark(40,11,215,tip,fg);p.label("NORTHWIND",292,54,658,134,fg,wide);break;
    case 13:
        p.label("红 凰",45,43,356,160,fg,cn,0,.16);p.label("KOU",480,41,459,171,tip,wide,-8);break;
    case 14:case 15:
        p.label("SECTOR",45,43,563,164,fg);p.stripes(617,43,18,164,red,1,2);
        p.label(i==14?"02":"03",748,34,216,184,teal);break;
    case 16:case 17:case 18:case 19:
        p.label(std::array<const char*,4>{"07","23","55","91"}[i-16],52,16,912,224,fg,wide,-7);break;
    case 20:case 21:case 22:case 23:
        p.mark(17,-4,236,fg,fg);p.label(std::array<const char*,4>{"FALCON","SWIFT","ORCA","MANTA"}[i-20],264,45,716,162,fg,wide,-3);break;
    case 24:case 25:case 26:
        p.label(std::array<const char*,3>{"50","100","150"}[i-24],115,37,796,182,fg,"DINAlternate-Bold",4);break;
    case 27:case 28:
        p.stripes(14,-18,89,302,i==27?red:teal,1,8);break;
    case 29:p.mark(28,0,242,fg,red);p.label("TIDELINE",308,43,673,179,fg,wide,-3);break;
    default:p.label(i==30?"START":"FINISH",82,39,855,185,white,wide);break;
    }
}
void icon(const std::string& path){
    Canvas c(1024,1024);
    auto box=CGPathCreateWithRoundedRect(CGRectMake(102,102,820,820),190,190,nullptr);
    CGContextAddPath(c.g,box);CGContextClip(c.g);
    for(int i=0;i<1024;i++){
        float k=i/1024.f;V3 tint=mix(rgb(0x11344c),rgb(0x071321),smooth(.08,.77,k));
        CGContextSetRGBFillColor(c.g,tint.x,tint.y,tint.z,1.);
        CGContextFillRect(c.g,CGRectMake(0,i,1024,1));
    }
    c.disk(693,268,384,0x4084b5,.11);c.ring(693,268,340,3,0xabd2ef,.18);
    c.ring(693,268,255,2,0xabd2ef,.16);c.ring(693,268,471,3,0xabd2ef,.13);
    c.stripes(-376,59,58,932,0xffffff,.022,14);
    c.poly({{80,804},{867,804},{1033,632},{1033,980},{73,980}},0x18d6bd);
    c.poly({{87,867},{554,867},{618,804},{820,804},{622,1011},{98,1011}},0x107f88);
    c.mark(206,154,614,0xe2ffff,0xff603d);
    c.stripes(179,775,16,51,night,1,4);
    CGContextAddPath(c.g,box);c.fill(0xb0e7ff,.31);CGContextSetLineWidth(c.g,9);CGContextStrokePath(c.g);CGPathRelease(box);
    for(auto& a:c.image.pixels)if(a.a>0&&a.a<255){a.r=byte(float(a.r)/a.a);a.g=byte(float(a.g)/a.a);a.b=byte(float(a.b)/a.a);}
    c.image.flip();if(!c.image.save(path))throw std::runtime_error("icon");
}
}
int main(){
    Canvas p(4096,2048);
    for(int i=0;i<32;i++){
        CGContextSaveGState(p.g);CGContextTranslateCTM(p.g,(i%4)*1024,(i/4)*256);
        CGContextClipToRect(p.g,CGRectMake(0,0,1024,256));
        plate(p,i);CGContextRestoreGState(p.g);
    }
    p.image.flip();if(!p.image.save("Resources/Maps/boards.png"))return 1;
    icon("Resources/Icon.png");
}
