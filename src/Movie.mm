#include "Movie.hpp"
#include "Mixer.hpp"
#import <AVFoundation/AVFoundation.h>
#import <CoreMedia/CoreMedia.h>
#import <CoreVideo/CoreVideo.h>

namespace tide {
namespace {
void require(bool ok,NSString* reason){
    if(!ok)throw std::runtime_error(reason.UTF8String?:"Movie export failed");
}
void osCheck(OSStatus err,const char* name){
    if(err!=noErr)throw std::runtime_error(fmt("Movie %s error %d",name,int(err)));
}
template<class T>struct CFItem {
    T value=nullptr;
    ~CFItem(){if(value)CFRelease(value);}
    CFItem()=default;
    CFItem(const CFItem&)=delete;
};
}
class MovieWriter::Impl {
public:
    int width=0,height=0,rate=0,index=0;
    bool closing=false,complete=false;
    int64_t sent=0;
    AVAssetWriter* writer=nil;
    AVAssetWriterInput* video=nil;
    AVAssetWriterInput* audio=nil;
    AVAssetWriterInputPixelBufferAdaptor* pixels=nil;
    NSURL* staging=nil;
    NSURL* output=nil;
    CFItem<CMAudioFormatDescriptionRef> format;
    CFItem<CMVideoFormatDescriptionRef> fallback;
    std::vector<uint32_t> rows;
    void open(const std::filesystem::path& path,int w,int h,int fps,int bitrate,bool useJPEG=false){
        if(fps<1||soundHz%fps||w<64||h<64||w%2||h%2||w>4096||h>4096)throw std::invalid_argument("Movie dimensions or cadence");
        width=w;height=h;rate=fps;
        rows.resize(size_t(w)*h);
        std::filesystem::create_directories(path.parent_path());
        output=[NSURL fileURLWithFileSystemRepresentation:path.c_str() isDirectory:NO relativeToURL:nil];
        auto* name=[NSString stringWithFormat:@".tideline-%@.mov",NSUUID.UUID.UUIDString];
        staging=[output.URLByDeletingLastPathComponent URLByAppendingPathComponent:name];
        require(![NSFileManager.defaultManager fileExistsAtPath:output.path],@"Movie already exists");
        NSError* error=nil;
        writer=[[AVAssetWriter alloc]initWithURL:staging fileType:AVFileTypeQuickTimeMovie error:&error];
        require(writer!=nil,error.localizedDescription);
        writer.shouldOptimizeForNetworkUse=YES;
        NSDictionary* color=@{
            AVVideoColorPrimariesKey:AVVideoColorPrimaries_ITU_R_709_2,
            AVVideoTransferFunctionKey:AVVideoTransferFunction_ITU_R_709_2,
            AVVideoYCbCrMatrixKey:AVVideoYCbCrMatrix_ITU_R_709_2
        };
        NSDictionary* settings=@{
            AVVideoCodecKey:AVVideoCodecTypeH264,AVVideoWidthKey:@(w),AVVideoHeightKey:@(h),
            AVVideoColorPropertiesKey:color,
            AVVideoCompressionPropertiesKey:@{
                AVVideoAverageBitRateKey:@(bitrate),AVVideoExpectedSourceFrameRateKey:@(fps),
                AVVideoMaxKeyFrameIntervalKey:@(fps),AVVideoProfileLevelKey:AVVideoProfileLevelH264HighAutoLevel,
                AVVideoAllowFrameReorderingKey:@NO
            }
        };
        if(useJPEG){
            osCheck(CMVideoFormatDescriptionCreate(kCFAllocatorDefault,kCMVideoCodecType_JPEG,w,h,nullptr,&fallback.value),"JPEG format");
            video=[AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeVideo outputSettings:nil sourceFormatHint:fallback.value];
        }else video=[AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeVideo outputSettings:settings];
        video.expectsMediaDataInRealTime=YES;
        NSDictionary* attributes=@{
            (NSString*)kCVPixelBufferPixelFormatTypeKey:@(kCVPixelFormatType_32BGRA),
            (NSString*)kCVPixelBufferWidthKey:@(w),(NSString*)kCVPixelBufferHeightKey:@(h),
            (NSString*)kCVPixelBufferIOSurfacePropertiesKey:@{}
        };
        if(!useJPEG)pixels=[AVAssetWriterInputPixelBufferAdaptor assetWriterInputPixelBufferAdaptorWithAssetWriterInput:video sourcePixelBufferAttributes:attributes];
        require([writer canAddInput:video],@"Unable to add H.264 video");
        [writer addInput:video];
        AudioStreamBasicDescription asbd{};
        asbd.mSampleRate=soundHz;asbd.mFormatID=kAudioFormatLinearPCM;
        asbd.mFormatFlags=kAudioFormatFlagIsFloat|kAudioFormatFlagIsPacked|kAudioFormatFlagsNativeEndian;
        asbd.mFramesPerPacket=1;asbd.mBytesPerPacket=asbd.mBytesPerFrame=8;
        asbd.mChannelsPerFrame=2;asbd.mBitsPerChannel=32;
        osCheck(CMAudioFormatDescriptionCreate(kCFAllocatorDefault,&asbd,0,nullptr,0,nullptr,nullptr,&format.value),"audio format");
        // Keep the 48 kHz game mix lossless in the QuickTime file.
        audio=[AVAssetWriterInput assetWriterInputWithMediaType:AVMediaTypeAudio outputSettings:nil sourceFormatHint:format.value];
        audio.expectsMediaDataInRealTime=NO;
        require([writer canAddInput:audio],@"Unable to add PCM audio");
        [writer addInput:audio];
        if(![writer startWriting])require(false,writer.error.description);
        [writer startSessionAtSourceTime:kCMTimeZero];
    }
    void check()const{
        if(writer.status==AVAssetWriterStatusFailed||writer.status==AVAssetWriterStatusCancelled)
            require(false,writer.error.description);
    }
    // A QuickTime JPEG track also works on machines without a registered H.264 encoder.
    void sendJPEG(){
        for(int i=0;i<height/2;i++){
            auto begin=rows.begin()+i*width;
            std::swap_ranges(begin,begin+width,rows.begin()+(height-i-1)*width);
        }
        CFItem<CGColorSpaceRef> space;space.value=CGColorSpaceCreateWithName(kCGColorSpaceSRGB);
        CFItem<CGDataProviderRef> source;source.value=CGDataProviderCreateWithData(nullptr,rows.data(),rows.size()*4,nullptr);
        CFItem<CGImageRef> image;
        image.value=CGImageCreate(width,height,8,32,width*4,space.value,uint32_t(kCGImageAlphaNoneSkipFirst)|kCGBitmapByteOrder32Little,
            source.value,nullptr,false,kCGRenderingIntentDefault);
        require(image.value!=nullptr,@"Invalid movie image");
        NSMutableData* data=[NSMutableData data];
        CFItem<CGImageDestinationRef> encoder;
        encoder.value=CGImageDestinationCreateWithData((__bridge CFMutableDataRef)data,CFSTR("public.jpeg"),1,nullptr);
        require(encoder.value!=nullptr,@"Missing JPEG encoder");
        NSDictionary* properties=@{(NSString*)kCGImageDestinationLossyCompressionQuality:@(.88)};
        CGImageDestinationAddImage(encoder.value,image.value,(__bridge CFDictionaryRef)properties);
        require(CGImageDestinationFinalize(encoder.value),@"JPEG encoding failed");
        CFItem<CMBlockBufferRef> block;
        size_t size=data.length;
        osCheck(CMBlockBufferCreateWithMemoryBlock(kCFAllocatorDefault,nullptr,size,kCFAllocatorDefault,nullptr,0,size,0,&block.value),"JPEG buffer");
        osCheck(CMBlockBufferReplaceDataBytes(data.bytes,block.value,0,size),"JPEG copy");
        CFItem<CMSampleBufferRef> sample;
        CMSampleTimingInfo timing{CMTimeMake(1,rate),CMTimeMake(index,rate),kCMTimeInvalid};
        osCheck(CMSampleBufferCreateReady(kCFAllocatorDefault,block.value,fallback.value,1,1,&timing,1,&size,&sample.value),"JPEG sample");
        if(![video appendSampleBuffer:sample.value])require(false,writer.error.description);
    }
    void sendVideo(GLuint target){
        glBindFramebuffer(GL_READ_FRAMEBUFFER,target);
        glReadBuffer(target?GL_COLOR_ATTACHMENT0:GL_BACK);
        glPixelStorei(GL_PACK_ALIGNMENT,4);
        glReadPixels(0,0,width,height,GL_BGRA,GL_UNSIGNED_BYTE,rows.data());
        checkGraphics("video readback");
        if(fallback.value){sendJPEG();return;}
        CFItem<CVPixelBufferRef> buffer;
        auto* pool=pixels.pixelBufferPool;require(pool!=nullptr,@"Encoder has no pixel buffer pool");
        osCheck(CVPixelBufferPoolCreatePixelBuffer(kCFAllocatorDefault,pool,&buffer.value),"pixel buffer");
        osCheck(CVPixelBufferLockBaseAddress(buffer.value,0),"lock");
        auto* bytes=static_cast<uint8_t*>(CVPixelBufferGetBaseAddress(buffer.value));
        size_t stride=CVPixelBufferGetBytesPerRow(buffer.value);
        for(int y=0;y<height;++y)std::memcpy(bytes+size_t(y)*stride,&rows[size_t(height-y-1)*width],width*4);
        osCheck(CVPixelBufferUnlockBaseAddress(buffer.value,0),"unlock");
        if(![pixels appendPixelBuffer:buffer.value withPresentationTime:CMTimeMake(index,rate)])
            require(false,writer.error.description);
    }
    void sendAudio(std::span<const float> mix){
        CFItem<CMBlockBufferRef> block;
        auto size=mix.size_bytes();
        osCheck(CMBlockBufferCreateWithMemoryBlock(kCFAllocatorDefault,nullptr,size,kCFAllocatorDefault,nullptr,0,size,0,&block.value),"audio buffer");
        osCheck(CMBlockBufferReplaceDataBytes(mix.data(),block.value,0,size),"audio copy");
        CFItem<CMSampleBufferRef> sample;
        CMSampleTimingInfo timing{CMTimeMake(1,soundHz),CMTimeMake(sent,soundHz),kCMTimeInvalid};
        size_t packet=sizeof(float)*2;
        osCheck(CMSampleBufferCreateReady(kCFAllocatorDefault,block.value,format.value,mix.size()/2,1,&timing,1,&packet,&sample.value),"audio sample");
        if(![audio appendSampleBuffer:sample.value])require(false,writer.error.description);
    }
    ~Impl(){
        if(complete||!staging)return;
        if(writer.status==AVAssetWriterStatusWriting)[writer cancelWriting];
        [NSFileManager.defaultManager removeItemAtURL:staging error:nil];
    }
};
MovieWriter::MovieWriter(const std::filesystem::path& path,int w,int h,int fps,int bitrate):state(std::make_unique<Impl>()){
    try{state->open(path,w,h,fps,bitrate);}
    catch(const std::runtime_error&){
        state=std::make_unique<Impl>();
        state->open(path,w,h,fps,bitrate,true);
    }
}
MovieWriter::~MovieWriter()=default;
bool MovieWriter::ready()const{
    auto& s=*state;s.check();
    return !s.closing&&s.index*(int64_t(soundHz)/s.rate)<s.sent&&s.video.readyForMoreMediaData;
}
void MovieWriter::soundtrack(std::span<const float> mixed){
    auto& s=*state;s.check();
    if(s.closing||s.sent||mixed.empty()||mixed.size()%(2*soundHz/s.rate))throw std::invalid_argument("Invalid stereo mix");
    s.sendAudio(mixed);s.sent=int64_t(mixed.size()/2);
    [s.audio markAsFinished];
}
void MovieWriter::append(GLuint target){
    auto& s=*state;
    if(s.closing||int64_t(s.index)*(soundHz/s.rate)>=s.sent)throw std::invalid_argument("Missing audio or too many video frames");
    @autoreleasepool{s.sendVideo(target);++s.index;}
}
int MovieWriter::frames()const{return state->index;}
void MovieWriter::close(){
    auto& s=*state;if(s.closing)return;
    s.check();
    if(!s.index||s.sent!=int64_t(s.index)*(soundHz/s.rate))throw std::runtime_error("Movie audio/video duration mismatch");
    s.closing=true;
    [s.video markAsFinished];
    [s.writer endSessionAtSourceTime:CMTimeMake(s.index,s.rate)];
    [s.writer finishWritingWithCompletionHandler:^{}];
}
bool MovieWriter::finished(){
    auto& s=*state;
    if(s.complete)return true;
    s.check();
    if(!s.closing||s.writer.status!=AVAssetWriterStatusCompleted)return false;
    NSError* error=nil;
    if(![NSFileManager.defaultManager moveItemAtURL:s.staging toURL:s.output error:&error])require(false,error.localizedDescription);
    s.complete=true;return true;
}
} // namespace tide
