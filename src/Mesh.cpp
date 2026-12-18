#include "Mesh.hpp"

namespace tide {
void Mesh::close(float far,bool shadow,bool reflect,int tag){
    if(indices.size()<=beginI)return;
    Bounds b;
    for(size_t i=beginV;i<vertices.size();i++)b.add(vertices[i].p);
    parts.push_back({uint32_t(beginI),uint32_t(indices.size()-beginI),b.mid(),len(b.span())*.5f,far,shadow,reflect,tag});
    beginV=vertices.size();beginI=indices.size();
}
uint32_t Mesh::point(V3 p,V3 n,Material mat,V2 uv){
    uint32_t id=(uint32_t)vertices.size();
    vertices.emplace_back(matrix.pt(p),matrix.dir(n),mat,uv);
    return id;
}
void Mesh::tri(uint32_t a,uint32_t b,uint32_t c){indices.push_back(a);indices.push_back(b);indices.push_back(c);}
void Mesh::face(uint32_t a,uint32_t b,uint32_t c,uint32_t d){tri(a,b,c);tri(c,d,a);}
void Mesh::tri(V3 a,V3 b,V3 c,Material m,V3 n){
    if(len2(n)<1.e-9f)n=norm(cross(b-a,c-a));
    uint32_t k=point(a,n,m,{0,0});point(b,n,m,{1,0});point(c,n,m,{.5,1});
    tri(k,k+1,k+2);
}
void Mesh::quadUV(V3 a,V3 b,V3 c,V3 d,Material m,V3 n,V2 ca,V2 cb,V2 cc,V2 cd){
    if(len2(n)<1.e-9f)n=norm(cross(b-a,d-a));
    uint32_t k=point(a,n,m,ca);point(b,n,m,cb);point(c,n,m,cc);point(d,n,m,cd);
    face(k,k+1,k+2,k+3);
}
void Mesh::quad(V3 a,V3 b,V3 c,V3 d,Material m,V3 n,V2 repeat,V2 origin){
    quadUV(a,b,c,d,m,n,origin,origin+V2(repeat.x,0),origin+repeat,origin+V2(0,repeat.y));
}
void Mesh::block(V3 p,V3 x,V3 y,V3 z,Material m){
    V3 nx=norm(x),ny=norm(y),nz=norm(z);
    V3 a=p-x-y-z,b=p+x-y-z,c=p+x+y-z,d=p-x+y-z;
    V3 e=p-x-y+z,f=p+x-y+z,g=p+x+y+z,h=p-x+y+z;
    quad(b,a,d,c,m,-nz);quad(e,f,g,h,m,nz);
    quad(a,e,h,d,m,-nx);quad(f,b,c,g,m,nx);
    quad(d,h,g,c,m,ny);quad(e,a,b,f,m,-ny);
}
void Mesh::bar(V3 a,V3 b,float width,float height,Material m,V3 up){
    V3 axis=norm(b-a);V3 right=otherAxis(axis,up);V3 top=cross(right,axis);
    block((a+b)*.5f,right*(width*.5f),top*(height*.5f),(a-b)*.5f,m);
}
void Mesh::cylinder(V3 a,V3 b,float r0,float r1,Material m,int steps,bool caps,V3 bias){
    V3 n=norm(b-a);V3 u=otherAxis(n,bias);V3 v=cross(n,u);
    float slope=(r0-r1)/std::max(.0001f,len(b-a));
    uint32_t begin=(uint32_t)vertices.size();
    for(int i=0;i<=steps;++i){
        float t=float(i)/steps;V3 r=u*std::cos(t*tau)+v*std::sin(t*tau);
        V3 normal=norm(r+n*slope);
        uint32_t k=point(a+r*r0,normal,m,{t,0});point(b+r*r1,normal,m,{t,1});
        if(i)face(k-2,k,k+1,k-1);
    }
    if(caps){
        if(r0>0)disk(a,u*r0,-v*r0,m,steps);
        if(r1>0)disk(b,u*r1,v*r1,m,steps);
    }
    (void)begin;
}
void Mesh::disk(V3 p,V3 right,V3 top,Material mat,int steps){
    V3 n=norm(cross(right,top));
    uint32_t center=point(p,n,mat,{.5f,.5f});
    for(int i=0;i<=steps;++i){
        V2 off=unit(tau*i/steps);uint32_t k=point(p+right*off.x+top*off.y,n,mat,V2(.5f,.5f)+off*.5f);
        if(i)tri(center,k-1,k);
    }
}
void Mesh::ring(V3 p,V3 right,V3 top,float radius,float width,float depth,Material m,int steps,float start,float end){
    V3 n=norm(cross(right,top));
    V3 deep=n*(depth*.5f);
    float inner=radius-width*.5f,outer=radius+width*.5f;
    for(int i=0;i<=steps;i++){
        float pct=float(i)/steps;V2 uv=unit(lerp(start,end,pct));
        V3 dir=right*uv.x+top*uv.y;
        V3 in=p+dir*inner,out=p+dir*outer;V3 radial=norm(dir);
        uint32_t k=point(in+deep,n,m,{pct,0});point(out+deep,n,m,{pct,1});
        point(in-deep,-n,m,{pct,0});point(out-deep,-n,m,{pct,1});
        point(in+deep,-radial,m,{pct,0});point(in-deep,-radial,m,{pct,1});
        point(out+deep,radial,m,{pct,0});point(out-deep,radial,m,{pct,1});
        if(i){
            face(k-8,k-7,k+1,k);face(k-5,k-6,k+2,k+3);
            face(k-4,k+4,k+5,k-3);face(k-1,k+7,k+6,k-2);
        }
    }
}
void Mesh::orb(V3 p,V3 radii,Material m,int segments,int lat,float low,float high){
    for(int j=0;j<=lat;++j){
        for(int i=0;i<=segments;++i){
            V2 uv{float(i)/segments,float(j)/lat};
            V3 d=polar(uv.x*tau,lerp(low,high,uv.y));
            uint32_t k=point(p+d*radii,norm(d/radii),m,uv);
            if(i&&j)face(k-segments-2,k-segments-1,k,k-1);
        }
    }
}
void Mesh::strip(V3 a,V3 b,V3 axis,Material m){quad(a-axis,a+axis,b+axis,b-axis,m);}
void Mesh::billboard(V3 p,V3 x,V3 y,Material m,V2 repeat,V2 origin){
    quad(p-x-y,p+x-y,p+x+y,p-x+y,m,norm(cross(x,y)),repeat,origin);
}
void Mesh::append(const Mesh& src,const M4& transform){
    uint32_t offset=uint32_t(vertices.size());
    M4 total=matrix*transform;
    for(auto v:src.vertices){v.p=total.pt(v.p);v.n=norm(total.dir(v.n));vertices.push_back(v);}
    for(uint32_t i:src.indices)indices.push_back(offset+i);
}
} // namespace tide
