#include "Client.hpp"
#include "ClipCapture.hpp"
#include "Controls.hpp"
#include "Audio.hpp"
#import <Cocoa/Cocoa.h>
#import <QuartzCore/QuartzCore.h>
#import <GameController/GameController.h>
#import <CoreHaptics/CoreHaptics.h>

using namespace tide;
namespace fs=std::filesystem;
namespace {
NSString* const appTitle=@"潮汐线  ·  TIDELINE";
std::string resources(){
    NSString* directory=NSBundle.mainBundle.resourcePath;
    if(directory&&fs::exists(fs::path(directory.fileSystemRepresentation)/"Shaders"))return directory.fileSystemRepresentation;
    return (fs::current_path()/"Resources").string();
}
NSURL* dataURL(){
    NSFileManager *files=NSFileManager.defaultManager;
    NSURL *lib=[files URLsForDirectory:NSApplicationSupportDirectory inDomains:NSUserDomainMask].firstObject;
    return [lib URLByAppendingPathComponent:@"Tideline" isDirectory:YES];
}
NSURL* photoFolder(){return [dataURL() URLByAppendingPathComponent:@"Photos" isDirectory:YES];}
bool ensurePhotos(){
    return [NSFileManager.defaultManager createDirectoryAtURL:photoFolder() withIntermediateDirectories:YES attributes:nil error:nil];
}
void failure(NSString* message){
    NSAlert *alert=[NSAlert new];
    alert.messageText=@"潮汐线无法启动渲染";
    alert.informativeText=message;
    [alert addButtonWithTitle:@"退出"];
    [alert runModal];[NSApp terminate:nil];
}
NSOpenGLPixelFormat* makeFormat(){
    NSOpenGLPixelFormatAttribute attrs[]={
        NSOpenGLPFAOpenGLProfile,NSOpenGLProfileVersion4_1Core,
        NSOpenGLPFAColorSize,24,NSOpenGLPFAAlphaSize,8,
        NSOpenGLPFADepthSize,24,NSOpenGLPFADoubleBuffer,
        NSOpenGLPFAAccelerated,0
    };
    auto* format=[[NSOpenGLPixelFormat alloc]initWithAttributes:attrs];
    if(!format){attrs[9]=0;format=[[NSOpenGLPixelFormat alloc]initWithAttributes:attrs];}
    return format;
}
PadInput readPad(GCExtendedGamepad* p){
    PadInput c;if(!p)return c;
    c.x=p.leftThumbstick.xAxis.value;c.y=p.leftThumbstick.yAxis.value;
    c.pan=p.rightThumbstick.xAxis.value;c.tilt=p.rightThumbstick.yAxis.value;
    c.a=p.buttonA.pressed;c.b=p.buttonB.pressed;
    c.xButton=p.buttonX.pressed;c.yButton=p.buttonY.pressed;
    c.menu=p.buttonMenu.pressed;c.view=p.buttonOptions.pressed;
    c.l=p.leftShoulder.pressed;c.r=p.rightShoulder.pressed;
    c.left=p.dpad.left.pressed;c.right=p.dpad.right.pressed;
    c.up=p.dpad.up.pressed;c.down=p.dpad.down.pressed;
    c.rt=p.rightTrigger.value;c.lt=p.leftTrigger.value;
    c.leftClick=p.leftThumbstickButton.pressed;c.rightClick=p.rightThumbstickButton.pressed;
    return c;
}
struct Rumbler {
    CHHapticEngine* _motor=nil;
    id<CHHapticPatternPlayer> _pulse=nil;
    bool _padReady=false;
    double _vibrateAt=0;
    void attach(GCController* controller){
        [_motor stopWithCompletionHandler:nil];_pulse=nil;_motor=nil;_padReady=false;
        if(controller.haptics){
            _motor=[controller.haptics createEngineWithLocality:GCHapticsLocalityDefault];
            _motor.playsHapticsOnly=YES;
            if(_motor)_padReady=[_motor startAndReturnError:nil];
        }
    }
    void play(const Game& g,double now,int seat){
        if(!_motor||!g.settings().rumble||(!g.controllerMode&&!g.splitScreen())||now<_vibrateAt||g.sounds.empty())return;
        float amount=0,duration=.071f,sharpness=.45f;
        for(const auto& cue:g.sounds){
            if(g.splitScreen()&&cue.pilot>=0&&cue.pilot!=seat)continue;
            switch(cue.event){
                case tide::Event::Impact:amount=.97f;duration=.17f;sharpness=.79f;break;
                case tide::Event::Land:amount=.68f;duration=.117f;sharpness=.27f;break;
                case tide::Event::Boost:case tide::Event::Pad:case tide::Event::Perfect:amount=.42f;duration=.15f;sharpness=.31f;break;
                case tide::Event::Bump:case tide::Event::Brush:amount=.35f;sharpness=.75f;break;
                case tide::Event::Ring:amount=.21f;duration=.052f;sharpness=.59f;break;
                default:break;
            }
        }
        if(amount<=0)return;
        if(!_padReady)_padReady=[_motor startAndReturnError:nil];
        if(!_padReady)return;
        CHHapticEvent* contact=[[CHHapticEvent alloc]initWithEventType:CHHapticEventTypeHapticContinuous
            parameters:@[
                [[CHHapticEventParameter alloc]initWithParameterID:CHHapticEventParameterIDHapticIntensity value:amount],
                [[CHHapticEventParameter alloc]initWithParameterID:CHHapticEventParameterIDHapticSharpness value:sharpness]
            ] relativeTime:0 duration:duration];
        auto* pattern=[[CHHapticPattern alloc]initWithEvents:@[contact] parameters:@[] error:nil];
        if(pattern)_pulse=[_motor createPlayerWithPattern:pattern error:nil];
        _padReady=[_pulse startAtTime:CHHapticTimeImmediate error:nil];
        _vibrateAt=now+.042;
    }
    
};

}

@interface TideView : NSOpenGLView <NSWindowDelegate>
- (void)start;
- (void)stop;
- (void)openPhotos:(id)sender;
- (void)helpGame:(id)sender;
- (void)fullscreen:(id)sender;
- (void)mute:(id)sender;
- (void)lost;
@end

@implementation TideView {
    std::unique_ptr<Client> _client;
    std::unique_ptr<ClipCapture> _clip;
    Controls _controls;
    Speaker _audio;
    NSTimer* _timer;
    GCController* _controller;
    GCController* _secondController;
    Rumbler _haptics[2];
    double _last,_pollAt,_lastDraw,_startTime;
    bool _stopped,_drawing,_ready,_drag,_switching,_foreground;
}
- (BOOL)acceptsFirstResponder{return YES;}
- (BOOL)isOpaque{return YES;}
- (BOOL)acceptsFirstMouse:(NSEvent*)event{return NO;}
- (void)start{
    self.window.delegate=self;
    self.window.acceptsMouseMovedEvents=YES;
    [self.window makeFirstResponder:self];
    self.wantsBestResolutionOpenGLSurface=YES;
    _foreground=true;_startTime=CACurrentMediaTime();
    _timer=[NSTimer timerWithTimeInterval:1./144. target:self selector:@selector(loop:) userInfo:nil repeats:YES];
    [NSRunLoop.mainRunLoop addTimer:_timer forMode:NSRunLoopCommonModes];
}
- (void)stop{
    if(_stopped)return;
    _stopped=true;[_timer invalidate];_timer=nil;
    _haptics[0].attach(nil);_haptics[1].attach(nil);
    _audio.stop();
    if(_client){_client->game.flushProfile();[self.openGLContext makeCurrentContext];_clip.reset();_client.reset();}
}
- (void)setupWidth:(int)w height:(int)h{
    if(!self.openGLContext)throw std::runtime_error("OpenGL 4.1 context unavailable");
    GLint interval=1;
    [self.openGLContext setValues:&interval forParameter:NSOpenGLContextParameterSwapInterval];
    auto root=resources();_client=std::make_unique<Client>(dataURL().fileSystemRepresentation,root);
    _client->initUI();
    auto screen=[&](float v){self->_client->ui.loading(w,h,v);[self.openGLContext flushBuffer];};
    screen(.12f);
    _client->initWorld();screen(.55f);_client->install();screen(.93f);
    if(!_audio.start(root))_client->game.toast("暂时没有可用的音频设备",3.f);
    _ready=true;
    auto& g=_client->game;
    if(g.settings().fullscreen)g.needsFullscreen=true;
    _last=CACurrentMediaTime();
}
- (void)pollController:(double)now{
    if(_pollAt>now)return;
    _pollAt=now+.5;
    NSArray<GCController*>* available=GCController.controllers;
    GCController* choice=(_controller&&[available containsObject:_controller])?_controller:nil;
    if(!choice)for(GCController* item in available)if(item.extendedGamepad){choice=item;break;}
    GCController* second=(_secondController&&_secondController!=choice&&[available containsObject:_secondController])?_secondController:nil;
    if(!second)for(GCController* item in available)if(item!=choice&&item.extendedGamepad){second=item;break;}
    if(choice==_controller&&second==_secondController)return;
    Game& g=_client->game;
    bool pairChange=g.choice.duel()&&g.running();
    if(pairChange){g.pause();_controls.clear();}
    if(_secondController!=second)_haptics[1].attach(second);
    _secondController=second;g.secondController=second!=nil;
    if(choice==_controller){
        g.toast(second?"第二只手柄已连接   /   双人分屏":"第二只手柄已断开");
        return;
    }
    if(_controller){
        if(g.controllerMode&&g.running())g.pause();
        g.controllerMode=false;
    }
    _controller=choice;g.hasController=choice!=nil;
    g.toast(choice?("手柄已连接   /   "+std::string(choice.vendorName.UTF8String?:"Controller")):"手柄已断开");
    _haptics[0].attach(choice);
}
- (void)captureWidth:(int)w height:(int)h{
    auto& g=_client->game;
    g.takePhoto=false;
    if(g.page!=Page::Photo)return;
    NSDateFormatter* fmtDate=[NSDateFormatter new];
    fmtDate.locale=[NSLocale localeWithLocaleIdentifier:@"en_US_POSIX"];
    fmtDate.dateFormat=@"yyyyMMdd-HHmmss-SSS";
    NSString* name=[NSString stringWithFormat:@"Tideline-%@.png",[fmtDate stringFromDate:NSDate.date]];
    NSURL* url=[photoFolder() URLByAppendingPathComponent:name];
    if(ensurePhotos()&&captureFrame(w,h).save(url.fileSystemRepresentation)){
        g.toast("照片已保存    ·    ⌘ O 打开相册",2.6f);
    }else g.toast("无法保存照片，请检查存储空间",3.5f);
    _last=CACurrentMediaTime();
}
- (BOOL)exportWidth:(int)w height:(int)h{
    auto& g=_client->game;
    if(!g.clip.rendering||g.page!=Page::Export){_clip.reset();return NO;}
    try{
        if(!_clip){
            if(!ensurePhotos())throw std::runtime_error("Clip folder unavailable");
            NSDateFormatter* stamp=[NSDateFormatter new];
            stamp.locale=[NSLocale localeWithLocaleIdentifier:@"en_US_POSIX"];
            stamp.dateFormat=@"yyyyMMdd-HHmmss-SSS";
            NSString* filename=[NSString stringWithFormat:@"TIDELINE-%@.mov",[stamp stringFromDate:NSDate.date]];
            auto location=[photoFolder() URLByAppendingPathComponent:filename];
            _clip=std::make_unique<ClipCapture>(fs::path(location.fileSystemRepresentation),g);
        }
        if(!_clip->advance(*_client)){
            _clip->preview(w,h);
            return YES;
        }
        _clip.reset();g.clipFinished(true);
    }catch(const std::exception& e){
        NSLog(@"Clip export: %s",e.what());
        _clip.reset();g.clipFinished(false);
    }
    return NO;
}
- (void)drawRect:(NSRect)dirtyRect{[self loop:nil];}
- (void)loop:(NSTimer*)sender{
    if(_stopped||_drawing||!self.window||self.window.miniaturized)return;
    const double now=CACurrentMediaTime();
    if(sender&&!(self.window.occlusionState&NSWindowOcclusionStateVisible)&&_ready)return;
    if(sender&&_ready&&!_foreground&&!_client->game.clip.rendering&&now-_lastDraw<.25)return;
    NSRect r=[self convertRectToBacking:self.bounds];
    int w=int(std::round(r.size.width)),h=int(std::round(r.size.height));
    if(w<64||h<64)return;
    _drawing=true;
    try{
        [self.openGLContext makeCurrentContext];
        if(!_ready)[self setupWidth:w height:h];
        Game& g=_client->game;
        if(_foreground)[self pollController:now];
        double delta=std::clamp(now-_last,0.,.149);
        _last=now;_lastDraw=now;
        if(delta>.001&&delta<.1)g.fps=g.fps<=0?1.f/delta:lerp(g.fps,float(1./delta),ease(2.75f,delta));
        if(g.quit){_drawing=false;[NSApp terminate:nil];return;}
        if(g.needsFullscreen&&!_switching){
            g.needsFullscreen=false;
            bool current=(self.window.styleMask&NSWindowStyleMaskFullScreen)!=0;
            if(current!=g.settings().fullscreen)[self.window toggleFullScreen:self];
        }
        ControlState input;
        if(_foreground)input=_controls.poll(g,readPad(_controller.extendedGamepad),float(now-_startTime),readPad(_secondController.extendedGamepad));
        if(_client->pending()){
            _client->ui.loading(w,h,.57f);[self.openGLContext flushBuffer];
            _client->install();delta=0;_last=CACurrentMediaTime();
        }
        if(_foreground)g.timeStep(delta,input);
        _haptics[0].play(g,now,g.splitScreen()&&!g.secondController?1:0);
        if(g.splitScreen()&&g.secondController)_haptics[1].play(g,now,1);
        _audio.feed(g,_foreground&&!g.clip.rendering);
        g.tones.clear();g.sounds.clear();
        if(![self exportWidth:w height:h])_client->drawScene(w,h);
        if(g.takePhoto)[self captureWidth:w height:h];
        _client->drawUI(w,h);
        [self.openGLContext flushBuffer];
    }catch(const std::exception& e){
        NSString *reason=[NSString stringWithUTF8String:e.what()];
        [self stop];failure(reason?:@"请确认游戏资源完整。");
    }
    _drawing=false;
}
- (void)keyDown:(NSEvent*)e{
    if(!_ready||_stopped)return;
    if((e.modifierFlags&NSEventModifierFlagCommand)!=0){[super keyDown:e];return;}
    _controls.key(_client->game,e.keyCode,true,e.isARepeat);
}
- (void)keyUp:(NSEvent*)e{if(_ready&&!_stopped)_controls.key(_client->game,e.keyCode,false);}
- (void)flagsChanged:(NSEvent*)e{
    _controls.shift=(e.modifierFlags&NSEventModifierFlagShift)!=0;
    if(_controls.shift&&_client)_client->game.controllerMode=false;
}
- (BOOL)pointer:(NSEvent*)e press:(BOOL)click{
    if(!_client||_stopped||!_foreground||!_ready)return NO;
    NSPoint p=[self convertPoint:e.locationInWindow fromView:nil];
    _client->game.controllerMode=false;
    return _client->mouse(p.x/std::max(CGFloat(1),self.bounds.size.width),1.-p.y/std::max(CGFloat(1),self.bounds.size.height),click);
}
- (void)mouseMoved:(NSEvent*)e{[self pointer:e press:NO];}
- (void)mouseDown:(NSEvent*)e{_drag=![self pointer:e press:YES];}
- (void)mouseUp:(NSEvent*)e{_drag=false;}
- (void)mouseDragged:(NSEvent*)e{
    if(_client&&_drag)_client->game.pointerDrag(e.deltaX,e.deltaY);
}
- (void)rightMouseDown:(NSEvent*)e{if(_client)_client->game.navigate(Key::Cancel);}
- (void)scrollWheel:(NSEvent*)e{if(_client)_client->game.scroll(e.scrollingDeltaY*(e.hasPreciseScrollingDeltas?1:19));}
- (void)mouseExited:(NSEvent*)e{if(_client)_client->mouse(-1,-1,false);}
- (void)lost{
    _controls.clear();_foreground=false;_drag=false;
    if(_client){_client->game.focusLost();_audio.feed(_client->game,false);}
}
- (void)windowDidBecomeKey:(NSNotification*)n{
    _last=CACurrentMediaTime();_foreground=true;
}
- (void)windowDidResignKey:(NSNotification*)n{[self lost];}
- (void)windowWillClose:(NSNotification*)n{[self stop];}
- (void)windowWillEnterFullScreen:(NSNotification*)n{_switching=true;}
- (void)windowWillExitFullScreen:(NSNotification*)n{_switching=true;}
- (void)setFull:(BOOL)b{
    _switching=false;_last=CACurrentMediaTime();
    if(_client){Game& g=_client->game;g.settings().fullscreen=b;g.needsFullscreen=false;g.saveChanged();}
    [self.window makeFirstResponder:self];
}
- (void)windowDidEnterFullScreen:(NSNotification*)n{[self setFull:YES];}
- (void)windowDidExitFullScreen:(NSNotification*)n{[self setFull:NO];}
- (void)windowDidFailToEnterFullScreen:(NSWindow*)w{[self setFull:NO];}
- (void)windowDidFailToExitFullScreen:(NSWindow*)w{[self setFull:YES];}
- (NSSize)windowWillResize:(NSWindow*)sender toSize:(NSSize)size{
    if(_switching||(sender.styleMask&NSWindowStyleMaskFullScreen))return size;
    NSRect content=[sender contentRectForFrameRect:NSMakeRect(0,0,size.width,size.height)];
    content.size.height=std::clamp(content.size.height,content.size.width/2.45,content.size.width*.75);
    return [sender frameRectForContentRect:content].size;
}
- (void)openPhotos:(id)sender{if(ensurePhotos())[NSWorkspace.sharedWorkspace openURL:photoFolder()];}
- (void)helpGame:(id)sender{if(_client)_client->game.navigate(Key::Help);}
- (void)fullscreen:(id)sender{if(_client)_client->game.navigate(Key::Full);}
- (void)mute:(id)sender{if(_client)_client->game.navigate(Key::Sound);}
@end

@interface TideApp : NSObject <NSApplicationDelegate>
@property(nonatomic,strong) NSWindow* window;
@property(nonatomic,strong) TideView* view;
@end
@implementation TideApp
- (void)makeMenu{
    NSMenu* root=[NSMenu new];
    NSMenu* main=[[NSMenu alloc]initWithTitle:appTitle];
    NSMenuItem* head=[root addItemWithTitle:appTitle action:nil keyEquivalent:@""];
    head.submenu=main;
    [main addItemWithTitle:@"关于潮汐线" action:@selector(orderFrontStandardAboutPanel:) keyEquivalent:@""];
    [main addItem:NSMenuItem.separatorItem];
    [main addItemWithTitle:@"隐藏潮汐线" action:@selector(hide:) keyEquivalent:@"h"];
    [main addItemWithTitle:@"退出潮汐线" action:@selector(terminate:) keyEquivalent:@"q"];
    NSMenu* play=[[NSMenu alloc]initWithTitle:@"游戏"];
    [root addItemWithTitle:@"游戏" action:nil keyEquivalent:@""].submenu=play;
    [play addItemWithTitle:@"驾驶指南" action:@selector(helpGame:) keyEquivalent:@"/"].target=self.view;
    [play addItemWithTitle:@"打开影像文件夹" action:@selector(openPhotos:) keyEquivalent:@"o"].target=self.view;
    [play addItemWithTitle:@"静音或恢复声音" action:@selector(mute:) keyEquivalent:@""].target=self.view;
    NSMenu* win=[[NSMenu alloc]initWithTitle:@"窗口"];
    [root addItemWithTitle:@"窗口" action:nil keyEquivalent:@""].submenu=win;
    NSMenuItem* full=[win addItemWithTitle:@"切换全屏" action:@selector(fullscreen:) keyEquivalent:@"f"];
    full.keyEquivalentModifierMask=NSEventModifierFlagControl|NSEventModifierFlagCommand;full.target=self.view;
    [win addItemWithTitle:@"最小化" action:@selector(performMiniaturize:) keyEquivalent:@"m"];
    [win addItemWithTitle:@"关闭" action:@selector(performClose:) keyEquivalent:@"w"];
    NSApp.windowsMenu=win;NSApp.mainMenu=root;
}
- (void)applicationDidFinishLaunching:(NSNotification*)n{
    NSOpenGLPixelFormat* pixelFormat=makeFormat();
    if(!pixelFormat){failure(@"需要支持 OpenGL 4.1 的显示设备。");return;}
    NSRect frame=NSScreen.mainScreen.visibleFrame;
    CGFloat w=std::floor(std::min({CGFloat(1536),frame.size.width*.91,(frame.size.height-56)*1.77777778}));
    CGFloat h=std::floor(w*9/16);
    NSRect size=NSMakeRect(0,0,w,h);
    auto style=NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable|NSWindowStyleMaskResizable;
    self.window=[[NSWindow alloc]initWithContentRect:size styleMask:style backing:NSBackingStoreBuffered defer:NO];
    self.window.releasedWhenClosed=NO;
    self.window.title=appTitle;
    self.window.backgroundColor=[NSColor colorWithSRGBRed:.019 green:.05 blue:.09 alpha:1];
    self.window.colorSpace=NSColorSpace.sRGBColorSpace;
    self.window.appearance=[NSAppearance appearanceNamed:NSAppearanceNameDarkAqua];
    self.window.contentMinSize=NSMakeSize(std::min(CGFloat(832),w),std::min(CGFloat(468),h));
    self.window.collectionBehavior=NSWindowCollectionBehaviorFullScreenPrimary;
    self.view=[[TideView alloc]initWithFrame:size pixelFormat:pixelFormat];
    if(!self.view){failure(@"无法创建游戏窗口。");return;}
    self.view.autoresizingMask=NSViewWidthSizable|NSViewHeightSizable;
    self.window.contentView=self.view;
    [self makeMenu];[self.window center];[self.window makeKeyAndOrderFront:nil];
    [self.view start];[NSApp activateIgnoringOtherApps:YES];
}
- (void)applicationDidResignActive:(NSNotification*)n{[self.view lost];}
- (BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app{return YES;}
- (void)applicationWillTerminate:(NSNotification*)n{[self.view stop];}
@end

int main(int argc,const char*const* argv){
    @autoreleasepool {
        if(argc>=2&&!std::strcmp(argv[1],"--snapshot"))return snapshot(argc,argv,resources());
        NSApplication* app=NSApplication.sharedApplication;
        [app setActivationPolicy:NSApplicationActivationPolicyRegular];
        __attribute__((objc_precise_lifetime)) TideApp* delegate=[TideApp new];
        app.delegate=delegate;
        [app run];
    }
    return 0;
}
