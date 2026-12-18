#include "Audio.hpp"
#include "Mixer.hpp"
#include <AudioToolbox/AudioToolbox.h>
namespace tide {
class Speaker::Device{
    static constexpr int frames=384;
    Mixer mixer;
    AudioQueueRef queue=nullptr;
    std::atomic<bool> closing{false};
    static void fill(void* ptr,AudioQueueRef q,AudioQueueBufferRef buf){
        auto& dev=*static_cast<Device*>(ptr);
        if(dev.closing.load(std::memory_order_acquire))return;
        dev.mixer.render(static_cast<float*>(buf->mAudioData),frames);
        buf->mAudioDataByteSize=frames*2*sizeof(float);
        if(!dev.closing.load(std::memory_order_acquire))AudioQueueEnqueueBuffer(q,buf,0,nullptr);
    }
public:
    bool start(const std::string& root){
        mixer.prepare(root);
        AudioStreamBasicDescription fmt{};
        fmt.mSampleRate=soundHz;fmt.mFormatID=kAudioFormatLinearPCM;
        fmt.mFormatFlags=kAudioFormatFlagsNativeFloatPacked;
        fmt.mFramesPerPacket=1;fmt.mBytesPerPacket=fmt.mBytesPerFrame=8;
        fmt.mChannelsPerFrame=2;fmt.mBitsPerChannel=32;
        auto status=AudioQueueNewOutput(&fmt,fill,this,nullptr,nullptr,0,&queue);
        if(status!=noErr||!queue)return false;
        for(int i=0;i<3;i++){
            AudioQueueBufferRef buffer;
            if(AudioQueueAllocateBuffer(queue,frames*8,&buffer)!=noErr)return false;
            fill(this,queue,buffer);
        }
        return AudioQueueStart(queue,nullptr)==noErr;
    }
    void feed(const Game& g,bool active){mixer.push(AudioScene::read(g,active));}
    ~Device(){
        closing.store(true,std::memory_order_release);
        if(queue){AudioQueueStop(queue,true);AudioQueueDispose(queue,true);}
    }
};
Speaker::Speaker()=default;
Speaker::~Speaker()=default;
bool Speaker::start(const std::string& root){
    device=std::make_unique<Device>();
    if(!device->start(root)){stop();return false;}
    return true;
}
void Speaker::stop(){device.reset();}
void Speaker::feed(const Game& g,bool active){if(device)device->feed(g,active);}
} // namespace tide
