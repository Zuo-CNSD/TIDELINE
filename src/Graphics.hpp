#pragma once
#include "Image.hpp"
#include "Mesh.hpp"
#define GL_SILENCE_DEPRECATION 1
#include <OpenGL/gl3.h>
#include <OpenGL/gl3ext.h>
#include <unordered_map>
#include <stdexcept>
#include <utility>

namespace tide {
std::string shaderText(const std::string& path);
void checkGraphics(const char *at);
struct Program {
    GLuint handle=0;
    mutable std::unordered_map<std::string,GLint> uniforms;
    Program()=default;
    ~Program(){clear();}
    Program(const Program&)=delete;
    void init(const std::string& dir,const std::string& vert,const std::string& frag,const std::string& flags="");
    void use()const{glUseProgram(handle);}
    void clear(){if(handle)glDeleteProgram(handle);handle=0;uniforms.clear();}
    GLint loc(const char* name)const;
    void set(const char* name,float value)const{glUniform1f(loc(name),value);}
    void set(const char* name,int value)const{glUniform1i(loc(name),value);}
    void set(const char* name,V2 p)const{glUniform2f(loc(name),p.x,p.y);}
    void set(const char* name,V3 p)const{glUniform3f(loc(name),p.x,p.y,p.z);}
    void set(const char* name,V4 p)const{glUniform4f(loc(name),p.x,p.y,p.z,p.w);}
    void set(const char* name,const M4& m)const{glUniformMatrix4fv(loc(name),1,GL_FALSE,m.data());}
    void sceneBlock(const char *name="Scene")const;
};
struct Texture {
    GLuint handle=0;int w=0,h=0;
    Texture()=default;
    Texture(const Texture&)=delete;
    Texture(Texture&& v)noexcept:handle(std::exchange(v.handle,0)),w(v.w),h(v.h){}
    Texture& operator=(Texture&& v)noexcept{if(this!=&v){clear();handle=std::exchange(v.handle,0);w=v.w;h=v.h;}return *this;}
    ~Texture(){clear();}
    void clear(){if(handle)glDeleteTextures(1,&handle);handle=0;w=h=0;}
    void bind(int unit=0)const{glActiveTexture(GL_TEXTURE0+unit);glBindTexture(GL_TEXTURE_2D,handle);}
    void image(const Image& im,bool mip=true,bool tiles=true);
    void load(const std::string& path,bool mip=true,bool tiles=true);
    void init(int width,int height,GLint internal,GLenum fmt,GLenum type,const void* data=nullptr,bool mip=false,bool tiles=false,GLenum filter=GL_LINEAR);
};
struct Target {
    GLuint fbo=0;
    int w=0,h=0;
    Texture color,depth,extra;
    Target()=default;
    Target(const Target&)=delete;
    ~Target(){clear();}
    void init(int w,int h,bool depthBuffer=false,bool norm=false,bool hdr=true);
    void shadow(int size);
    void bind()const{glBindFramebuffer(GL_FRAMEBUFFER,fbo);glViewport(0,0,w,h);}
    void clear(){if(fbo)glDeleteFramebuffers(1,&fbo);fbo=0;color.clear();depth.clear();extra.clear();w=h=0;}
    void validate();
    Image read()const;
};
struct Geometry {
    GLuint vao=0,vbo=0,ibo=0;
    int count=0;
    size_t vcap=0,icap=0;
    std::vector<Chunk> parts;
    Geometry()=default;
    ~Geometry(){clear();}
    Geometry(const Geometry&)=delete;
    void clear();
    void upload(const Mesh& mesh,bool stream=false);
    void bind()const{glBindVertexArray(vao);}
    void draw()const{if(count){bind();glDrawElements(GL_TRIANGLES,count,GL_UNSIGNED_INT,nullptr);}}
    void part(const Chunk& ch)const{glDrawElements(GL_TRIANGLES,ch.count,GL_UNSIGNED_INT,(void*)(uintptr_t(ch.first)*4));}
};
struct Quad{
    GLuint vao=0;
    void init(){if(!vao)glGenVertexArrays(1,&vao);}
    void draw()const{glBindVertexArray(vao);glDrawArrays(GL_TRIANGLES,0,3);}
    ~Quad(){if(vao)glDeleteVertexArrays(1,&vao);}
};
class Offscreen {
    void* context=nullptr;
public:
    Offscreen();
    ~Offscreen();
    Offscreen(const Offscreen&)=delete;
};
} // namespace tide
