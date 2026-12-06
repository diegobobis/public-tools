#import <Cocoa/Cocoa.h>
#import <AVFoundation/AVFoundation.h>
#import <CoreAudio/CoreAudio.h>
#import <AudioUnit/AudioUnit.h>
#import <QuartzCore/QuartzCore.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "ltc.h"
#include "Timeline.h"

static NSData *packet(float value) {
    NSMutableData *d=[NSMutableData data];
    const char *s="/composition/layers/2/clips/21/video/effects/personcopies/effect/copies";
    [d appendBytes:s length:strlen(s)+1];
    while(d.length%4) {char z=0;[d appendBytes:&z length:1];}
    [d appendBytes:",f\0\0" length:4];
    uint32_t bits;memcpy(&bits,&value,4);bits=htonl(bits);[d appendBytes:&bits length:4];return d;
}
@interface Decoder : NSObject
@property(nonatomic,assign) LTCDecoder *decoder;
@property(nonatomic,assign) ltc_off_t offset;
@end
@implementation Decoder
-(void)dealloc {if(_decoder)ltc_decoder_free(_decoder);}
@end
@interface App : NSObject <NSApplicationDelegate>
@property NSWindow *window;
@property NSPopUpButton *devices;
@property NSButton *listen,*arm,*demo;
@property NSTextField *timeLabel,*status;
@property NSString *problem;
@property AVAudioEngine *engine;
@property NSTimer *timer;
@property BOOL running,simulating,received;
@property NSUInteger generation;
@property double lastTime,demoStart;
@property int frame,fd;
@end
@implementation App
-(NSTextField*)label:(NSString*)text y:(CGFloat)y size:(CGFloat)size {
    NSTextField *l=[NSTextField labelWithString:text]; l.frame=NSMakeRect(24,y,640,42);l.font=[NSFont systemFontOfSize:size];[self.window.contentView addSubview:l];return l;
}
-(NSButton*)button:(NSString*)title x:(CGFloat)x y:(CGFloat)y action:(SEL)action {
    NSButton *b=[NSButton buttonWithTitle:title target:self action:action];b.frame=NSMakeRect(x,y,200,34);[self.window.contentView addSubview:b];return b;
}
-(void)applicationDidFinishLaunching:(NSNotification*)note {
    self.fd=socket(AF_INET,SOCK_DGRAM,0);
    self.window=[[NSWindow alloc]initWithContentRect:NSMakeRect(0,0,690,440) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
    self.window.title=@"Copies Timecode · Prueba";[self.window center];
    [self label:@"PersonCopies · prueba a 30 fps" y:378 size:23];
    [self label:@"00–10 s: 0 copias   ·   10–20 s: 2   ·   20–30 s: 4   ·   después: 0" y:337 size:14];
    [self label:@"Entrada de audio · canal 1" y:297 size:14];
    self.devices=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(24,269,630,30) pullsDown:NO];[self.window.contentView addSubview:self.devices];[self loadDevices];
    self.listen=[self button:@"Escuchar Focusrite" x:24 y:218 action:@selector(toggleListen:)];
    self.demo=[self button:@"Simular 35 segundos" x:242 y:218 action:@selector(toggleDemo:)];
    self.arm=[NSButton checkboxWithTitle:@"Enviar a Resolume · 127.0.0.1:7000" target:self action:@selector(armChanged:)];self.arm.frame=NSMakeRect(24,176,630,32);[self.window.contentView addSubview:self.arm];
    self.timeLabel=[self label:@"00:00:00:00   →   0 copias" y:115 size:28];
    self.status=[self label:@"Preparado. Activa el envío cuando quieras hacer la prueba." y:66 size:13];
    [self label:@"Destino: capa 2 / clip 21. Mantén PersonCopies activado y el clip en reproducción." y:20 size:12];
    self.timer=[NSTimer scheduledTimerWithTimeInterval:1.0/30 target:self selector:@selector(tick:) userInfo:nil repeats:YES];
    [self.window makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];
}
-(void)loadDevices {
    AudioObjectPropertyAddress p={kAudioHardwarePropertyDevices,kAudioObjectPropertyScopeGlobal,kAudioObjectPropertyElementMain};UInt32 size=0;
    AudioObjectGetPropertyDataSize(kAudioObjectSystemObject,&p,0,NULL,&size);AudioDeviceID *ids=malloc(size);
    if(AudioObjectGetPropertyData(kAudioObjectSystemObject,&p,0,NULL,&size,ids)==noErr) for(int i=0;i<size/sizeof(AudioDeviceID);i++){
        AudioObjectPropertyAddress q={kAudioDevicePropertyStreamConfiguration,kAudioDevicePropertyScopeInput,kAudioObjectPropertyElementMain};UInt32 n=0;
        if(AudioObjectGetPropertyDataSize(ids[i],&q,0,NULL,&n)!=noErr)continue;
        AudioBufferList *list=malloc(n);int channels=0;
        if(AudioObjectGetPropertyData(ids[i],&q,0,NULL,&n,list)==noErr)for(int j=0;j<list->mNumberBuffers;j++)channels+=list->mBuffers[j].mNumberChannels;free(list);if(!channels)continue;
        q=(AudioObjectPropertyAddress){kAudioObjectPropertyName,kAudioObjectPropertyScopeGlobal,kAudioObjectPropertyElementMain};CFStringRef name=NULL;n=sizeof(name);
        if(AudioObjectGetPropertyData(ids[i],&q,0,NULL,&n,&name)!=noErr || !name)continue;
        NSString *title=CFBridgingRelease(name);[self.devices addItemWithTitle:title];self.devices.lastItem.representedObject=@(ids[i]);
        if([title localizedCaseInsensitiveContainsString:@"Focusrite"]||[title localizedCaseInsensitiveContainsString:@"Scarlett"]) [self.devices selectItem:self.devices.lastItem];
    }free(ids);
}
-(BOOL)send:(float)value {
    struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_port=htons(7000);inet_pton(AF_INET,"127.0.0.1",&a.sin_addr);NSData*d=packet(value);
    return sendto(self.fd,d.bytes,d.length,0,(struct sockaddr*)&a,sizeof(a))==(ssize_t)d.length;
}
-(void)stop {
    self.problem=nil;self.generation++;if(self.engine){[self.engine stop];[self.engine.inputNode removeTapOnBus:0];self.engine=nil;}
    self.running=NO;self.simulating=NO;self.received=NO;self.frame=0;
    self.devices.enabled=YES;self.listen.title=@"Escuchar Focusrite";self.demo.title=@"Simular 35 segundos";
    if(self.arm.state==NSControlStateValueOn)[self send:0];
}
-(void)toggleListen:(id)sender {
    if(self.running&&!self.simulating){[self stop];return;}
    [self stop];NSUInteger generation=self.generation;
    [AVCaptureDevice requestAccessForMediaType:AVMediaTypeAudio completionHandler:^(BOOL granted){dispatch_async(dispatch_get_main_queue(),^{
        if(generation!=self.generation)return;
        if(!granted){self.problem=@"Permite el micrófono en Ajustes del Sistema → Privacidad y seguridad.";return;}
        [self startAudio];
    });}];
}
-(void)startAudio {
    if(!self.devices.selectedItem){self.problem=@"No hay entrada de audio. Conecta la Focusrite y vuelve a abrir la app.";return;}
    @try {
        AVAudioEngine *engine=[AVAudioEngine new];AVAudioInputNode *input=engine.inputNode;
        AudioDeviceID device=[self.devices.selectedItem.representedObject unsignedIntValue];
        OSStatus result=AudioUnitSetProperty(input.audioUnit,kAudioOutputUnitProperty_CurrentDevice,kAudioUnitScope_Global,0,&device,sizeof(device));
        if(result!=noErr){self.problem=[NSString stringWithFormat:@"No se pudo abrir esa entrada (%d).",(int)result];return;}
        AVAudioFormat *fmt=[input outputFormatForBus:0];
        if(fmt.channelCount<1||fmt.sampleRate<8000){self.problem=@"La entrada no ofrece audio válido.";return;}
        Decoder *state=[Decoder new];state.decoder=ltc_decoder_create((int)(fmt.sampleRate/30),64);
        if(!state.decoder){self.problem=@"No se pudo iniciar el lector de timecode.";return;}
        NSUInteger generation=self.generation;
        [input installTapOnBus:0 bufferSize:1024 format:fmt block:^(AVAudioPCMBuffer *buffer,AVAudioTime *when){
            if(!buffer.floatChannelData)return;
            ltc_decoder_write_float(state.decoder,buffer.floatChannelData[0],buffer.frameLength,state.offset);state.offset+=buffer.frameLength;
            LTCFrameExt f;int latest=-1;BOOL invalid=NO;
            while(ltc_decoder_read(state.decoder,&f)==1){
                SMPTETimecode tc;ltc_frame_to_time(&tc,&f.ltc,0);
                invalid=f.ltc.dfbit||f.reverse||tc.frame>=30||tc.secs>=60||tc.mins>=60||tc.hours>=24;
                latest=invalid?-1:(((tc.hours*60+tc.mins)*60+tc.secs)*30+tc.frame);
            }
            if(latest>=0||invalid){double now=CACurrentMediaTime();dispatch_async(dispatch_get_main_queue(),^{
                if(generation!=self.generation)return;
                if(invalid){self.received=NO;self.problem=@"Timecode incompatible: usa 30 fps sin drop-frame, hacia delante.";return;}
                self.problem=nil;self.frame=latest;self.lastTime=now;self.received=YES;
            });}
        }];
        NSError *error=nil;self.engine=engine;
        if(![engine startAndReturnError:&error]){[self stop];self.problem=error.localizedDescription;return;}
        self.running=YES;self.devices.enabled=NO;self.listen.title=@"Detener entrada";
    }@catch(NSException *e){[self stop];self.problem=@"No se pudo iniciar el audio. Revisa la entrada y reinicia la app.";}
}
-(void)toggleDemo:(id)sender {
    BOOL was=self.simulating;[self stop];if(was)return;
    self.simulating=YES;self.running=YES;self.demoStart=CACurrentMediaTime();self.demo.title=@"Detener simulación";self.devices.enabled=NO;
}
-(void)armChanged:(id)sender {if(self.arm.state!=NSControlStateValueOn)[self send:0];}
-(void)tick:(id)sender {
    double now=CACurrentMediaTime();BOOL valid=NO;
    if(self.simulating){self.frame=(int)((now-self.demoStart)*30);valid=YES;if(self.frame>=1050){[self stop];valid=NO;}}
    else valid=self.running&&self.received&&(now-self.lastTime<0.5);
    float v=valid?copiesAtFrame(self.frame):0;
    int f=self.frame;self.timeLabel.stringValue=[NSString stringWithFormat:@"%02d:%02d:%02d:%02d   →   %.0f copias",f/108000,(f/1800)%60,(f/30)%60,f%30,v*10];
    BOOL armed=self.arm.state==NSControlStateValueOn;
    self.status.stringValue=self.simulating?@"SIMULACIÓN · reloj de prueba":valid?@"LTC recibido · siguiendo la posición de la canción":self.running?@"Sin LTC válido · 0 copias":@"Detenido · 0 copias";
    if(armed){if(![self send:v])self.status.stringValue=@"Error al enviar OSC. Detén la prueba y revisa la conexión.";}
    else self.status.stringValue=[self.status.stringValue stringByAppendingString:@" · envío desactivado"];
    if(self.problem)self.status.stringValue=self.problem;
}
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app{return YES;}
-(void)applicationWillTerminate:(NSNotification*)n{[self stop];close(self.fd);}
@end
int main(int argc,const char**argv){@autoreleasepool{
    if(argc==2&&!strcmp(argv[1],"--self-test")) {
        int frames[]={0,299,300,599,600,899,900,108000,450,1};float expected[]={0,0,.2,.2,.4,.4,0,0,.2,0};
        for(int i=0;i<10;i++)if(fabs(copiesAtFrame(frames[i])-expected[i])>1e-6)return 1;
        NSData*d=packet(.4);const unsigned char*b=d.bytes;if(d.length%4||b[d.length-4]!=0x3e||b[d.length-3]!=0xcc||b[d.length-2]!=0xcc||b[d.length-1]!=0xcd)return 2;
        puts("PASS: límites, saltos de posición y OSC float big-endian");return 0;
    }
    NSApplication *a=[NSApplication sharedApplication];[a setActivationPolicy:NSApplicationActivationPolicyRegular];App *delegate=[App new];a.delegate=delegate;[a run];
}return 0;}
