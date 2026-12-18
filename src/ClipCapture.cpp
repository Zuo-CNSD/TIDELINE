#include "ClipCapture.hpp"
namespace tide {
ClipCapture::ClipCapture(const std::filesystem::path& file,const Game& g):
    movie(file,g.clip.width(),g.clip.height(),g.clip.fps(),(g.clip.high?16000000:8500000)*(g.clip.fast?3:2)/2),
    pcm(size_t(soundHz/g.clip.fps())*2*g.clipFrames()),total(g.clipFrames()){
    mix.prepare("");
    output.init(g.clip.width(),g.clip.height(),false,false,false);
    output.bind();glClearColor(.01f,.03f,.05f,1);glClear(GL_COLOR_BUFFER_BIT);
}
bool ClipCapture::advance(Client& c){
    auto& g=c.game;auto& v=g.clip;
    if(!v.rendering||g.page!=Page::Export||!g.race)throw std::runtime_error("No replay selected");
    if(mixedFrames<total){
        // Finish the short uncompressed track first. AVAssetWriter can
        // then drain the long-GOP stream without waiting for more audio.
        if(!mixedFrames){
            g.replayTime=v.begin;
            c.drawScene(output.w,output.h,output.fbo);
        }
        int frames=soundHz/v.fps(),end=std::min(total,mixedFrames+40);
        if(v.sound&&g.settings().master)for(int i=mixedFrames;i<end;i++){
            g.replayTime=v.begin+float(i)*Game::rates[g.playRate]/v.fps();
            auto state=AudioScene::read(g);state.hitCount=0;mix.push(state);
            float* dest=pcm.data()+size_t(i)*frames*2;
            mix.render(dest,frames);
            for(int k=0;k<frames;k++){
                float t=(i+k/float(frames))/v.fps();
                float fade=smooth(0,.035f,t)*smooth(0,.22f,total/float(v.fps())-t);
                dest[k*2]*=fade;dest[k*2+1]*=fade;
            }
        }
        g.replayTime=v.begin;mixedFrames=end;
        if(end==total){movie.soundtrack(pcm);std::vector<float>{}.swap(pcm);}
        return false;
    }
    if(movie.finished())return true;
    if(++stalled>2400)throw std::runtime_error("Video writer stalled");
    if(!movie.ready())return false;
    stalled=0;
    int i=movie.frames();
    g.replayTime=v.begin+float(i)*Game::rates[g.playRate]/v.fps();
    if(i)c.drawScene(output.w,output.h,output.fbo);
    movie.append(output.fbo);v.index=movie.frames();
    if(v.index>=total)movie.close();
    return false;
}
void ClipCapture::preview(int width,int height,GLuint drawable)const{
    float scale=std::min(float(width)/output.w,float(height)/output.h);
    int w=int(scale*output.w),h=int(scale*output.h),x=(width-w)/2,y=(height-h)/2;
    glBindFramebuffer(GL_READ_FRAMEBUFFER,output.fbo);
    glBindFramebuffer(GL_DRAW_FRAMEBUFFER,drawable);
    glDisable(GL_SCISSOR_TEST);
    glClearColor(.003f,.009f,.018f,1);glClear(GL_COLOR_BUFFER_BIT);
    glBlitFramebuffer(0,0,output.w,output.h,x,y,x+w,y+h,GL_COLOR_BUFFER_BIT,GL_LINEAR);
}
} // namespace tide
