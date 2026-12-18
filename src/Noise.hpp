#pragma once
#include "Math.hpp"
namespace tide {
struct Noise {
    static constexpr int N=256;
    std::array<float,N*N> table;
    explicit Noise(uint32_t seed=8){Rand r(seed);for(float &v:table)v=r.f(-1,1);}
    float value(int x,int z)const{return table[((z&255)<<8)+(x&255)];}
    float at(float x,float z,int period=256)const{
        int ix=(int)std::floor(x),iz=(int)std::floor(z),mask=period-1;
        float u=cubic(x-ix),v=cubic(z-iz);
        return lerp(lerp(value(ix&mask,iz&mask),value((ix+1)&mask,iz&mask),u),
                    lerp(value(ix&mask,(iz+1)&mask),value((ix+1)&mask,(iz+1)&mask),u),v);
    }
    float at(V2 v)const{return at(v.x,v.y);}
    float at(V3 p)const{
        int ix=(int)std::floor(p.x),iy=(int)std::floor(p.y),iz=(int)std::floor(p.z);
        float q=cubic(p.x-ix),u=cubic(p.y-iy),v=cubic(p.z-iz);
        ix+=iy*37;iz+=iy*17;
        auto layer=[&](int x,int z){
            return lerp(lerp(value(x,z),value(x+1,z),q),lerp(value(x,z+1),value(x+1,z+1),q),v);
        };
        return lerp(layer(ix,iz),layer(ix+37,iz+17),u);
    }
    float fbm(V2 p,int oct=5,float fade=.5f)const{
        float a=.55f,sum=0;
        for(int i=0;i<oct;i++){sum+=a*at(p);p={1.61f*p.x+1.22f*p.y,-1.22f*p.x+1.61f*p.y};a*=fade;}
        return sum;
    }
    float fbm(V3 p,int oct=5,float fade=.5f)const{
        float a=.55f,sum=0;
        for(int i=0;i<oct;i++){sum+=a*at(p);p=p*2.058f+V3(5.6f,11.3f,-4.4f);a*=fade;}
        return sum;
    }
};
} // namespace tide
