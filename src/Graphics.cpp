#include "Graphics.hpp"
#include <OpenGL/OpenGL.h>
#include <sstream>
#include <fstream>

namespace tide {
Offscreen::Offscreen(){
    CGLPixelFormatAttribute attrs[]={kCGLPFAOpenGLProfile,(CGLPixelFormatAttribute)0x4100,kCGLPFAAllowOfflineRenderers,(CGLPixelFormatAttribute)0};
    CGLPixelFormatObj pix=nullptr;GLint count=0;
    if(CGLChoosePixelFormat(attrs,&pix,&count)!=kCGLNoError||!pix)throw std::runtime_error("CGL: missing core profile");
    CGLContextObj ctx=nullptr;CGLError e=CGLCreateContext(pix,nullptr,&ctx);CGLDestroyPixelFormat(pix);
    if(e!=kCGLNoError||!ctx)throw std::runtime_error("CGL: creation failed");
    CGLSetCurrentContext(ctx);context=ctx;
    std::fprintf(stderr,"%s | %s\n",glGetString(GL_RENDERER),glGetString(GL_VERSION));
}
Offscreen::~Offscreen(){if(context){CGLSetCurrentContext(nullptr);CGLDestroyContext((CGLContextObj)context);}}
void checkGraphics(const char* at){
    GLenum e=glGetError();
    if(e!=GL_NO_ERROR)throw std::runtime_error(fmt("GL error 0x%x during %s",e,at));
}
std::string shaderText(const std::string& path){
    std::ifstream file(path);
    if(!file)throw std::runtime_error("Missing shader: "+path);
    std::string out,line;
    while(std::getline(file,line)){
        if(line.rfind("#include ",0)==0){
            auto name=line.substr(10);name.resize(name.find('"'));
            out+=shaderText(std::filesystem::path(path).parent_path().string()+"/"+name);
        }else out+=line+"\n";
    }
    return out;
}
namespace {
GLuint compile(GLenum kind,const std::string& file,const std::string& flags){
    std::string text="#version 410 core\n"+flags+"\n"+shaderText(file);
    auto source=text.c_str();GLuint sh=glCreateShader(kind);glShaderSource(sh,1,&source,nullptr);glCompileShader(sh);
    GLint ok=0;glGetShaderiv(sh,GL_COMPILE_STATUS,&ok);
    if(!ok){
        char log[8192]={0};glGetShaderInfoLog(sh,sizeof(log)-1,nullptr,log);glDeleteShader(sh);
        throw std::runtime_error(file+"\n"+log);
    }
    return sh;
}
}
void Program::init(const std::string& dir,const std::string &vert,const std::string &frag,const std::string& flags){
    clear();GLuint vs=compile(GL_VERTEX_SHADER,dir+"/"+vert,flags),fs=compile(GL_FRAGMENT_SHADER,dir+"/"+frag,flags);
    handle=glCreateProgram();glAttachShader(handle,vs);glAttachShader(handle,fs);glLinkProgram(handle);
    glDeleteShader(vs);glDeleteShader(fs);
    GLint ok=0;glGetProgramiv(handle,GL_LINK_STATUS,&ok);
    if(!ok){char log[8192]={0};glGetProgramInfoLog(handle,sizeof(log)-1,nullptr,log);throw std::runtime_error(vert+" + "+frag+"\n"+log);}
    sceneBlock();
}
GLint Program::loc(const char* name)const{
    auto it=uniforms.find(name);
    if(it!=uniforms.end())return it->second;
    GLint location=glGetUniformLocation(handle,name);uniforms[name]=location;return location;
}
void Program::sceneBlock(const char *name)const{
    GLuint index=glGetUniformBlockIndex(handle,name);
    if(index!=GL_INVALID_INDEX)glUniformBlockBinding(handle,index,0);
}
void Texture::init(int width,int height,GLint internal,GLenum format,GLenum type,const void* data,bool mip,bool tiles,GLenum filter){
    if(!handle)glGenTextures(1,&handle);
    bind();w=width;h=height;
    glTexImage2D(GL_TEXTURE_2D,0,internal,w,h,0,format,type,data);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MIN_FILTER,mip?GL_LINEAR_MIPMAP_LINEAR:filter);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_MAG_FILTER,filter);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_S,tiles?GL_REPEAT:GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_WRAP_T,tiles?GL_REPEAT:GL_CLAMP_TO_EDGE);
    if(mip)glGenerateMipmap(GL_TEXTURE_2D);
}
void Texture::image(const Image& im,bool mip,bool tiles){init(im.w,im.h,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE,im.pixels.data(),mip,tiles);}
void Texture::load(const std::string& path,bool mip,bool tiles){
    Image im;if(!im.load(path))throw std::runtime_error("Cannot decode "+path);
    image(im,mip,tiles);
}
void Target::validate(){
    GLenum status=glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if(status!=GL_FRAMEBUFFER_COMPLETE)throw std::runtime_error(fmt("Framebuffer %dx%d incomplete 0x%x",w,h,status));
    glBindFramebuffer(GL_FRAMEBUFFER,0);
}
void Target::init(int width,int height,bool depthBuffer,bool normals,bool hdr){
    clear();w=std::max(1,width);h=std::max(1,height);
    glGenFramebuffers(1,&fbo);bind();
    color.init(w,h,hdr?GL_RGBA16F:GL_RGBA8,GL_RGBA,hdr?GL_HALF_FLOAT:GL_UNSIGNED_BYTE);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT0,GL_TEXTURE_2D,color.handle,0);
    if(normals){
        extra.init(w,h,GL_RGBA8,GL_RGBA,GL_UNSIGNED_BYTE);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_COLOR_ATTACHMENT1,GL_TEXTURE_2D,extra.handle,0);
        GLenum targets[]={GL_COLOR_ATTACHMENT0,GL_COLOR_ATTACHMENT1};glDrawBuffers(2,targets);
    }
    if(depthBuffer){
        depth.init(w,h,GL_DEPTH_COMPONENT24,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT,nullptr,false,false,GL_NEAREST);
        glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth.handle,0);
    }
    validate();
}
void Target::shadow(int size){
    clear();w=h=size;glGenFramebuffers(1,&fbo);bind();
    depth.init(w,h,GL_DEPTH_COMPONENT24,GL_DEPTH_COMPONENT,GL_UNSIGNED_INT);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_MODE,GL_COMPARE_REF_TO_TEXTURE);
    glTexParameteri(GL_TEXTURE_2D,GL_TEXTURE_COMPARE_FUNC,GL_LEQUAL);
    glFramebufferTexture2D(GL_FRAMEBUFFER,GL_DEPTH_ATTACHMENT,GL_TEXTURE_2D,depth.handle,0);
    glDrawBuffer(GL_NONE);glReadBuffer(GL_NONE);validate();
}
Image Target::read()const{
    bind();glReadBuffer(GL_COLOR_ATTACHMENT0);Image pixels(w,h);
    glReadPixels(0,0,w,h,GL_RGBA,GL_UNSIGNED_BYTE,pixels.pixels.data());pixels.flip();return pixels;
}
void Geometry::clear(){
    if(vao)glDeleteVertexArrays(1,&vao);
    if(vbo)glDeleteBuffers(1,&vbo);
    if(ibo)glDeleteBuffers(1,&ibo);
    vao=vbo=ibo=0;count=0;vcap=icap=0;parts.clear();
}
void Geometry::upload(const Mesh& mesh,bool stream){
    count=int(mesh.indices.size());parts=mesh.parts;
    if(count==0)return;
    if(!vao){
        glGenVertexArrays(1,&vao);glGenBuffers(1,&vbo);glGenBuffers(1,&ibo);bind();
        glBindBuffer(GL_ARRAY_BUFFER,vbo);glBindBuffer(GL_ELEMENT_ARRAY_BUFFER,ibo);
        int sizes[]={3,3,4,2,4};
        size_t offsets[]={offsetof(Vertex,p),offsetof(Vertex,n),offsetof(Vertex,color),offsetof(Vertex,uv),offsetof(Vertex,params)};
        for(int i=0;i<5;i++){
            glEnableVertexAttribArray(i);glVertexAttribPointer(i,sizes[i],GL_FLOAT,GL_FALSE,sizeof(Vertex),(void*)offsets[i]);
        }
    }else{bind();glBindBuffer(GL_ARRAY_BUFFER,vbo);}
    auto store=[&](GLenum type,const void *buf,size_t length,size_t& cap){
        if(stream){
            if(cap<length)cap=length+length/2;
            glBufferData(type,cap,nullptr,GL_STREAM_DRAW);glBufferSubData(type,0,length,buf);
        }else{glBufferData(type,length,buf,GL_STATIC_DRAW);cap=length;}
    };
    store(GL_ARRAY_BUFFER,mesh.vertices.data(),mesh.vertices.size()*sizeof(Vertex),vcap);
    store(GL_ELEMENT_ARRAY_BUFFER,mesh.indices.data(),mesh.indices.size()*sizeof(uint32_t),icap);
    glBindVertexArray(0);
}
} // namespace tide
