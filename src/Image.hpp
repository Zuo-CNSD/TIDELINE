#pragma once
#include "Math.hpp"
#include <CoreGraphics/CoreGraphics.h>
#include <ImageIO/ImageIO.h>
#include <filesystem>

namespace tide {
// Pixels are stored left to right in scanline order. GPU callers decide
// whether the first row represents high or low V.
struct Pixel{uint8_t r=0,g=0,b=0,a=255;};
inline uint8_t byte(float f){return static_cast<uint8_t>(sat(f)*255.f+.5f);}
inline Pixel toPixel(V3 c){return {byte(c.x),byte(c.y),byte(c.z),255};}
struct Image {
    int w=0,h=0;
    std::vector<Pixel> pixels;
    Image()=default;
    Image(int width,int height,Pixel color={}):w(width),h(height),pixels(size_t(w*h),color){}
    Pixel &at(int x,int y){return pixels[size_t(y*w+x)];}
    bool empty()const{return pixels.empty();}
    void flip(){for(int y=0;y<h/2;y++)for(int x=0;x<w;x++)std::swap(at(x,y),at(x,h-y-1));}
    static CFURLRef url(const std::string& path){
        return CFURLCreateFromFileSystemRepresentation(nullptr,(const UInt8*)path.c_str(),path.size(),false);
    }
    bool save(const std::string& path)const{
        if(empty())return false;
        auto u=url(path);
        auto dest=CGImageDestinationCreateWithURL(u,CFSTR("public.png"),1,nullptr);
        CFRelease(u);if(!dest)return false;
        CGColorSpaceRef colors=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        auto provider=CGDataProviderCreateWithData(nullptr,pixels.data(),w*h*4,nullptr);
        CGImageRef image=CGImageCreate(w,h,8,32,w*4,colors,(uint32_t)kCGImageAlphaLast|kCGBitmapByteOrder32Big,provider,nullptr,false,kCGRenderingIntentDefault);
        bool ok=false;
        if(image){CGImageDestinationAddImage(dest,image,nullptr);ok=CGImageDestinationFinalize(dest);CGImageRelease(image);}
        CGDataProviderRelease(provider);CGColorSpaceRelease(colors);CFRelease(dest);
        return ok;
    }
    bool load(const std::string& path){
        auto u=url(path);auto src=CGImageSourceCreateWithURL(u,nullptr);CFRelease(u);
        if(!src)return false;
        auto image=CGImageSourceCreateImageAtIndex(src,0,nullptr);CFRelease(src);
        if(!image)return false;
        w=int(CGImageGetWidth(image));h=int(CGImageGetHeight(image));
        if(w<1||h<1||w>16384||h>16384){CGImageRelease(image);return false;}
        pixels.resize(size_t(w*h));
        auto colors=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CGContextRef ctx=CGBitmapContextCreate(pixels.data(),w,h,8,w*4,colors,(uint32_t)kCGImageAlphaPremultipliedLast|kCGBitmapByteOrder32Big);
        CGColorSpaceRelease(colors);
        if(ctx){CGContextDrawImage(ctx,CGRectMake(0,0,w,h),image);CGContextRelease(ctx);}
        CGImageRelease(image);return ctx!=nullptr;
    }
};
} // namespace tide
