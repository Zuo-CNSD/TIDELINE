#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <numbers>
#include <string>
#include <string_view>
#include <vector>

namespace tide {
constexpr float pi=std::numbers::pi_v<float>, tau=pi*2.0f, deg=pi/180.f;
template<class T> constexpr T clamp(T a,T lo,T hi){return a<lo?lo:(a>hi?hi:a);}
constexpr float sat(float a){return clamp(a,0.f,1.f);}
constexpr float sq(float a){return a*a;}
constexpr float cube(float x){return x*x*x;}
constexpr float sign(float x){return (x>0)-(x<0);}
constexpr float lerp(float a,float b,float f){return a+(b-a)*f;}
constexpr float cubic(float t){return t*t*(3.f-2.f*t);}
constexpr float smooth(float lo,float hi,float t){return cubic(sat((t-lo)/(hi-lo)));}
inline float wrap(float x,float len){return x-std::floor(x/len)*len;}
inline float nearWrap(float x,float len){return x-std::round(x/len)*len;}
inline float ease(float rate,float dt){return -std::expm1(-rate*dt);}
inline float expTo(float a,float b,float rate,float dt){return lerp(a,b,ease(rate,dt));}
inline float approach(float x, float target,float amount){return x+clamp(target-x,-amount,amount);}
struct V2{
    float x=0,y=0;
    constexpr V2()=default;
    constexpr V2(float x,float y):x(x),y(y){}
    constexpr V2 operator+(V2 v)const{return {x+v.x,y+v.y};}
    constexpr V2 operator-(V2 v)const{return {x-v.x,y-v.y};}
    constexpr V2 operator-()const{return {-x,-y};}
    constexpr V2 operator*(float a)const{return {x*a,y*a};}
    constexpr V2 operator/(float a)const{return {x/a,y/a};}
    V2& operator+=(V2 v){x+=v.x;y+=v.y;return *this;}
    V2& operator-=(V2 v){x-=v.x;y-=v.y;return *this;}
    V2& operator*=(float a){x*=a;y*=a;return *this;}
};
constexpr V2 operator*(float a,V2 v){return v*a;}
constexpr float dot(V2 a,V2 b){return a.x*b.x+a.y*b.y;}
constexpr float cross(V2 a,V2 b){return a.x*b.y-a.y*b.x;}
inline float len(V2 v){return std::sqrt(dot(v,v));}
inline V2 norm(V2 v){return v/std::max(1.e-8f,len(v));}
inline V2 mix(V2 a,V2 b,float t){return a+(b-a)*t;}
inline V2 unit(float t){return {std::cos(t),std::sin(t)};}
struct V3 {
    float x=0,y=0,z=0;
    constexpr V3()=default;
    constexpr explicit V3(float a):x(a),y(a),z(a){}
    constexpr V3(float x,float y,float z):x(x),y(y),z(z){}
    constexpr V3(V2 xz,float y):x(xz.x),y(y),z(xz.y){}
    constexpr V2 xz()const{return {x,z};}
    constexpr V2 xy()const{return {x,y};}
    constexpr V3 operator+(V3 v)const{return {x+v.x,y+v.y,z+v.z};}
    constexpr V3 operator-(V3 v)const{return {x-v.x,y-v.y,z-v.z};}
    constexpr V3 operator-()const{return {-x,-y,-z};}
    constexpr V3 operator*(V3 v)const{return {x*v.x,y*v.y,z*v.z};}
    constexpr V3 operator*(float a)const{return {x*a,y*a,z*a};}
    constexpr V3 operator/(V3 v)const{return {x/v.x,y/v.y,z/v.z};}
    constexpr V3 operator/(float a)const{return {x/a,y/a,z/a};}
    V3& operator+=(V3 v){x+=v.x;y+=v.y;z+=v.z;return *this;}
    V3& operator-=(V3 v){x-=v.x;y-=v.y;z-=v.z;return *this;}
    V3& operator*=(float a){x*=a;y*=a;z*=a;return *this;}
    float& operator[](int i){return (&x)[i];}
    float operator[](int i)const{return (&x)[i];}
};
constexpr V3 operator*(float a,V3 v){return v*a;}
constexpr float dot(V3 a,V3 b){return a.x*b.x+a.y*b.y+a.z*b.z;}
constexpr V3 cross(V3 a,V3 b){return {a.y*b.z-a.z*b.y,a.z*b.x-a.x*b.z,a.x*b.y-a.y*b.x};}
constexpr float len2(V3 a){return dot(a,a);}
inline float len(V3 a){return std::sqrt(len2(a));}
inline V3 norm(V3 a){return a/std::sqrt(std::max(1.e-18f,dot(a,a)));}
inline V3 mix(V3 a,V3 b,float t){return a+(b-a)*t;}
inline V3 lerp(V3 a,V3 b,float t){return mix(a,b,t);}
inline V3 vmin(V3 a,V3 b){return {std::min(a.x,b.x),std::min(a.y,b.y),std::min(a.z,b.z)};}
inline V3 vmax(V3 a,V3 b){return {std::max(a.x,b.x),std::max(a.y,b.y),std::max(a.z,b.z)};}
inline V3 vpow(V3 a,float k){return {std::pow(a.x,k),std::pow(a.y,k),std::pow(a.z,k)};}
constexpr V3 X{1,0,0},Y{0,1,0},Z{0,0,1};
constexpr V3 rgb(uint32_t hex){return {float((hex>>16)&255)/255,float((hex>>8)&255)/255,float(hex&255)/255};}
inline V3 rotate(V3 p,V3 axis,float angle){
    float cs=std::cos(angle),sn=std::sin(angle);
    return p*cs+cross(axis,p)*sn+axis*(dot(axis,p)*(1-cs));
}
inline V3 horiz(float a){return {std::sin(a),0,-std::cos(a)};}
inline V3 polar(float a,float alt){return horiz(a)*std::cos(alt)+Y*std::sin(alt);}
struct V4{
    float x=0,y=0,z=0,w=0;
    constexpr V4()=default;
    constexpr V4(float x,float y,float z,float w):x(x),y(y),z(z),w(w){}
    constexpr V4(V3 p,float w):x(p.x),y(p.y),z(p.z),w(w){}
    constexpr V3 xyz()const{return {x,y,z};}
    constexpr V4 operator+(V4 v)const{return {x+v.x,y+v.y,z+v.z,w+v.w};}
    constexpr V4 operator*(float f)const{return {x*f,y*f,z*f,w*f};}
    constexpr V4 operator-(V4 v)const{return {x-v.x,y-v.y,z-v.z,w-v.w};}
    float& operator[](int i){return (&x)[i];}
    float operator[](int i)const{return (&x)[i];}
};
inline V4 mix(V4 a,V4 b,float t){return a+(b-a)*t;}
struct M4{
    V4 a{1,0,0,0},b{0,1,0,0},c{0,0,1,0},d{0,0,0,1};
    constexpr V4 operator*(V4 p)const{return a*p.x+b*p.y+c*p.z+d*p.w;}
    constexpr M4 operator*(const M4 &m)const{return {(*this)*m.a,(*this)*m.b,(*this)*m.c,(*this)*m.d};}
    V3 pt(V3 p)const{return ((*this)*V4(p,1)).xyz();}
    V3 dir(V3 p)const{return ((*this)*V4(p,0)).xyz();}
    const float *data()const{return &a.x;}
    static M4 linear(V3 x,V3 y,V3 z,V3 p={}){return {{x,0},{y,0},{z,0},{p,1}};}
    static M4 translate(V3 p){return linear(X,Y,Z,p);}
    static M4 scale(V3 v){return linear(X*v.x,Y*v.y,Z*v.z);}
    static M4 rot(V3 axis,float t){return linear(rotate(X,axis,t),rotate(Y,axis,t),rotate(Z,axis,t));}
    static M4 look(V3 eye,V3 fw,V3 up){
        V3 z=-norm(fw),x=norm(cross(up,z)),y=cross(z,x);
        return {{x.x,y.x,z.x,0},{x.y,y.y,z.y,0},{x.z,y.z,z.z,0},{-dot(x,eye),-dot(y,eye),-dot(z,eye),1}};
    }
    static M4 perspective(float fov,float aspect,float zn,float zf){
        float s=1/std::tan(fov*.5f),k=1/(zn-zf);
        return {{s/aspect,0,0,0},{0,s,0,0},{0,0,(zf+zn)*k,-1},{0,0,(2*zf*zn)*k,0}};
    }
    static M4 ortho(float w,float h,float zn,float zf){
        return {{2/w,0,0,0},{0,2/h,0,0},{0,0,2/(zn-zf),0},{0,0,(zn+zf)/(zn-zf),1}};
    }
};
struct Basis {
    V3 pos{},right=X,up=Y,fwd=-Z;
    V3 at(float x=0,float y=0,float z=0)const{return pos+right*x+up*y+fwd*z;}
    V3 at(V3 p)const{return at(p.x,p.y,p.z);}
    M4 matrix()const{return M4::linear(right,up,-fwd,pos);}
    void yaw(float angle){right=rotate(right,up,-angle);fwd=rotate(fwd,up,-angle);}
    void lean(float angle){right=rotate(right,fwd,angle);up=rotate(up,fwd,angle);}
    void pitch(float angle){up=rotate(up,right,angle);fwd=rotate(fwd,right,angle);}
};
struct Bounds {
    V3 lo{1e12f},hi{-1e12f};
    void add(V3 v){lo=vmin(lo,v);hi=vmax(hi,v);}
    V3 mid() const{return (lo+hi)*.5f;}
    V3 span() const{return hi-lo;}
};
struct Camera {
    V3 eye{},right=X,up=Y,fw=-Z;
    float fov=60*deg,aspect=16.f/9.f,zn=.25f,zf=11000;
    M4 view,proj,vp;
    void look(V3 pos,V3 aim,V3 above=Y){
        eye=pos;fw=norm(aim-pos);right=norm(cross(fw,above));up=cross(right,fw);
        view=M4::look(eye,fw,up);proj=M4::perspective(fov,aspect,zn,zf);vp=proj*view;
    }
    bool visible(V3 p,float r,float far=1e8f)const{
        V3 o=p-eye;float d=dot(o,fw);
        if(d<-r||d>far+r)return false;
        float dx=std::abs(dot(o,right)),dy=std::abs(dot(o,up));
        return dx*proj.a.x < d+r*std::sqrt(1+sq(proj.a.x)) && dy*proj.b.y < d+r*std::sqrt(1+sq(proj.b.y));
    }
};
inline uint32_t hash32(uint32_t a){
    a ^= a>>16; a*=0x7feb352du; a^=a>>15; a*=0x846ca68bu; return a^(a>>16);
}
struct Rand{
    uint32_t state;
    explicit Rand(uint32_t seed=42):state(seed?seed:42){}
    uint32_t next(){state^=state<<13;state^=state>>17;state^=state<<5;return state;}
    float f(){return float(next()>>8)/16777216.f;}
    float f(float lo,float hi){return lo+(hi-lo)*f();}
    int n(int count){return (int)(next()%uint32_t(count));}
    int side(){return n(2)?1:-1;}
    bool chance(float p){return f()<p;}
};
template<class... Args> std::string fmt(const char *str, Args ...args){
    char buf[512];std::snprintf(buf,sizeof(buf),str,args...);return buf;
}
inline std::string timerText(double sec,bool ms=true){
    if(sec<=.00001||sec>=6000)return ms?"--:--.---":"--:--";
    int t=(int)std::round(sec*1000);
    if(ms)return fmt("%02d:%02d.%03d",t/60000,(t/1000)%60,t%1000);
    return fmt("%02d:%02d",t/60000,(t/1000)%60);
}
} // namespace tide
