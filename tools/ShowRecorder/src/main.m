#import <Cocoa/Cocoa.h>
#import <AVFoundation/AVFoundation.h>
#import <CoreAudio/CoreAudio.h>
#import <AudioUnit/AudioUnit.h>
#import <QuartzCore/QuartzCore.h>
#include <sys/socket.h>
#include <arpa/inet.h>
#include <unistd.h>
#include "ltc.h"
#import "OSC.h"
#import "Session.h"
#include <fcntl.h>
#include <errno.h>

@interface Decoder : NSObject
@property(nonatomic,assign) LTCDecoder *decoder;
@property(nonatomic,assign) ltc_off_t offset;
@end
@implementation Decoder
-(void)dealloc {if(_decoder)ltc_decoder_free(_decoder);}
@end

@interface App : NSObject <NSApplicationDelegate,NSTableViewDataSource,NSTableViewDelegate>
@property NSWindow *window;
@property NSPopUpButton *devices;
@property NSButton *listen,*demo,*record,*play;
@property NSTextField *timeLabel,*status,*counts,*fileLabel;
@property NSTableView *table;
@property NSArray<NSString*> *routes;
@property AVAudioEngine *engine;
@property NSTimer *timer;
@property NSString *problem;
@property BOOL running,simulating,received,recording,playing,dirtyTable;
@property NSUInteger generation,rxCount,badCount,unclocked;
@property double lastTime,demoStart,lastRefresh;
@property int frame,fd,receiver,lastClockFrame;
@property int outputPort;
@property NSInteger previousPlayback;
@property Session *session;
@property NSArray<Session*> *songs;
@property NSMutableDictionary *latest;
@property NSFileHandle *journal;
@property NSURL *fileURL;
@end
@implementation App
-(NSTextField*)label:(NSString*)s y:(CGFloat)y size:(CGFloat)size {
 NSTextField*l=[NSTextField labelWithString:s];l.frame=NSMakeRect(24,y,860,35);l.font=[NSFont systemFontOfSize:size];[self.window.contentView addSubview:l];return l;
}
-(NSButton*)button:(NSString*)s x:(CGFloat)x y:(CGFloat)y action:(SEL)a {
 NSButton*b=[NSButton buttonWithTitle:s target:self action:a];b.frame=NSMakeRect(x,y,200,32);[self.window.contentView addSubview:b];return b;
}
-(void)applicationDidFinishLaunching:(NSNotification*)n {
 self.outputPort=7000;self.fd=socket(AF_INET,SOCK_DGRAM,0);self.receiver=socket(AF_INET,SOCK_DGRAM,0);
 self.latest=[NSMutableDictionary new];self.session=[Session new];self.routes=@[];self.previousPlayback=-1;self.lastClockFrame=-1;
 struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_port=htons(7001);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
 int capacity=4*1024*1024;setsockopt(self.receiver,SOL_SOCKET,SO_RCVBUF,&capacity,sizeof(capacity));
 if(bind(self.receiver,(struct sockaddr*)&a,sizeof(a))!=0){close(self.receiver);self.receiver=-1;self.problem=@"Puerto 7001 ocupado. Cierra la otra grabadora y vuelve a abrir esta app.";}
 else fcntl(self.receiver,F_SETFL,O_NONBLOCK);
 self.window=[[NSWindow alloc]initWithContentRect:NSMakeRect(0,0,910,690) styleMask:NSWindowStyleMaskTitled|NSWindowStyleMaskClosable|NSWindowStyleMaskMiniaturizable backing:NSBackingStoreBuffered defer:NO];
 self.window.title=@"Show Recorder · OSC + Timecode";[self.window center];
 [self label:@"Graba tu ensayo · repite tus controles con timecode" y:635 size:23];
 [self label:@"Resolume: OSC Input 7000 · OSC Output 127.0.0.1:7001 · Output All OSC Messages" y:600 size:14];
 self.devices=[[NSPopUpButton alloc]initWithFrame:NSMakeRect(24,561,434,30) pullsDown:NO];[self.window.contentView addSubview:self.devices];[self loadDevices];
 self.listen=[self button:@"Escuchar LTC · canal 1" x:470 y:560 action:@selector(toggleListen:)];
 self.demo=[self button:@"Reloj de prueba" x:680 y:560 action:@selector(toggleDemo:)];
 self.timeLabel=[self label:@"00:00:00:00 · 30 fps" y:510 size:28];
 self.record=[self button:@"Grabar ensayo…" x:24 y:463 action:@selector(beginRecord:)];
 self.play=[self button:@"Reproducir por LTC" x:240 y:463 action:@selector(beginPlay:)];
 [self button:@"Parar / Manual" x:455 y:463 action:@selector(manual:)];
 [self button:@"Abrir grabación…" x:670 y:463 action:@selector(openSession:)];
 self.fileLabel=[self label:@"Sin grabación. Escucha OSC y prepara tus valores iniciales antes de grabar." y:422 size:13];
 self.status=[self label:@"Preparado · envío a Resolume detenido" y:384 size:14];
 self.counts=[self label:@"0 mensajes OSC recibidos" y:350 size:13];
 NSScrollView*scroll=[[NSScrollView alloc]initWithFrame:NSMakeRect(24,94,862,250)];scroll.hasVerticalScroller=YES;scroll.hasHorizontalScroller=YES;
 self.table=[[NSTableView alloc]initWithFrame:scroll.bounds];self.table.delegate=self;self.table.dataSource=self;
 NSArray*ids=@[@"address",@"mode",@"initial"];NSArray*titles=@[@"Control detectado",@"Al reproducir",@"Estado inicial"];
 CGFloat widths[]={625,115,110};for(int i=0;i<3;i++){NSTableColumn*c=[[NSTableColumn alloc]initWithIdentifier:ids[i]];c.title=titles[i];c.width=widths[i];[self.table addTableColumn:c];}
 scroll.documentView=self.table;[self.window.contentView addSubview:scroll];
 [self button:@"Cambiar modo del control" x:24 y:52 action:@selector(changeMode:)];
 [self label:@"Estado: restaura al saltar · Acción: solo al pasar por su tiempo · Omitir: se conserva en el archivo" y:12 size:12];
 self.timer=[NSTimer scheduledTimerWithTimeInterval:1.0/60 target:self selector:@selector(tick:) userInfo:nil repeats:YES];
 [self.window makeKeyAndOrderFront:nil];[NSApp activateIgnoringOtherApps:YES];
}
-(BOOL)clockValid{return self.running&&(self.simulating||(self.received&&CACurrentMediaTime()-self.lastTime<0.5));}
-(void)clockFrame:(int)f at:(double)now {
 if(self.recording&&self.lastClockFrame>=0&&(f<self.lastClockFrame||f-self.lastClockFrame>15)){
  [self finishRecording];self.problem=@"Grabación detenida por un salto de timecode. La toma anterior está guardada.";
 }
 self.frame=f;self.lastClockFrame=f;self.lastTime=now;self.received=YES;
}
-(void)stopClock {
 [self manual:nil];self.generation++;if(self.engine){[self.engine stop];[self.engine.inputNode removeTapOnBus:0];self.engine=nil;}
 self.running=NO;self.simulating=NO;self.received=NO;self.lastClockFrame=-1;self.devices.enabled=YES;
 self.listen.title=@"Escuchar LTC · canal 1";self.demo.title=@"Reloj de prueba";
}
-(void)toggleDemo:(id)sender {
 BOOL was=self.simulating;[self stopClock];if(was)return;self.problem=nil;
 self.simulating=YES;self.running=YES;self.demoStart=CACurrentMediaTime();self.frame=0;self.demo.title=@"Detener reloj";self.devices.enabled=NO;
}
-(void)writeRow:(NSDictionary*)row {
 if(!self.journal)return;NSError*error=nil;NSMutableData*d=[[NSJSONSerialization dataWithJSONObject:row options:0 error:&error]mutableCopy];[d appendBytes:"\n" length:1];
 if(!d||![self.journal writeData:d error:&error]){self.recording=NO;self.problem=@"No se pudo guardar la toma: revisa el espacio en disco.";[self.journal closeAndReturnError:nil];self.journal=nil;}
}
-(void)finishRecording {
 if(!self.recording)return;
 self.session.end=MAX(self.session.end,self.frame);[self writeRow:@{@"kind":@"end",@"frame":@(self.session.end)}];
 [self.journal synchronizeAndReturnError:nil];[self.journal closeAndReturnError:nil];self.journal=nil;self.recording=NO;[self.session index];self.dirtyTable=YES;
}
-(void)manual:(id)sender {
 [self finishRecording];self.playing=NO;self.previousPlayback=-1;
 // Leave current values alone: arbitrary controls cannot safely all be set to zero.
}
-(void)beginRecord:(id)sender {
 if(self.recording){[self finishRecording];return;}
 [self manual:nil];if(self.receiver<0)return;
 if(![self clockValid]){self.problem=@"Activa el LTC o el reloj de prueba antes de grabar.";return;}
 NSSavePanel*p=[NSSavePanel savePanel];p.title=@"Guardar nueva toma del ensayo";p.nameFieldStringValue=@"Ensayo.oscshow";p.allowedFileTypes=@[@"oscshow"];
 if([p runModal]!=NSModalResponseOK)return;
 if(self.simulating)[self clockFrame:(int)((CACurrentMediaTime()-self.demoStart)*30) at:CACurrentMediaTime()];
 if(![self clockValid]){self.problem=@"No llega LTC. Vuelve a iniciar la grabación cuando llegue.";return;}
 // Discard buffered datagrams from before the chosen start, but retain the monitored baseline.
 [self drain];
 if(![[NSData data]writeToURL:p.URL options:NSDataWritingAtomic error:nil]){self.problem=@"No se puede crear ese archivo.";return;}
 self.journal=[NSFileHandle fileHandleForWritingToURL:p.URL error:nil];if(!self.journal){self.problem=@"No se puede abrir el archivo.";return;}
 self.fileURL=p.URL;NSMutableDictionary*savedModes=self.session.overrides;self.session=[Session new];self.session.overrides=[savedModes mutableCopy];self.session.sourceURL=self.fileURL;self.songs=@[];self.session.start=self.session.end=self.frame;self.recording=YES;self.problem=nil;self.unclocked=0;
 [self writeRow:@{@"kind":@"header",@"version":@1,@"fps":@30,@"start":@(self.frame),@"clock":self.simulating?@"simulation":@"LTC"}];
 for(NSString*a in [[self.latest allKeys]sortedArrayUsingSelector:@selector(compare:)]){
  NSMutableDictionary*e=[self.latest[a]mutableCopy];e[@"kind"]=@"baseline";e[@"frame"]=@(self.frame);self.session.baseline[a]=e;[self writeRow:e];
 }
 [self writeRow:@{@"kind":@"modes",@"values":self.session.overrides}];self.dirtyTable=YES;self.fileLabel.stringValue=[@"Guardando: " stringByAppendingString:p.URL.lastPathComponent];
}
-(void)openSession:(id)sender {
 [self manual:nil];NSOpenPanel*p=[NSOpenPanel openPanel];p.allowedFileTypes=@[@"oscshow"];p.allowsMultipleSelection=YES;
 if([p runModal]!=NSModalResponseOK)return;NSMutableArray*loaded=[NSMutableArray new];
 for(NSURL*url in p.URLs){Session*s;NSString*error;if(!SessionLoad(url,&s,&error)){self.problem=error;return;}[loaded addObject:s];}
 [loaded sortUsingComparator:^NSComparisonResult(Session*a,Session*b){return a.start<b.start?NSOrderedAscending:a.start>b.start?NSOrderedDescending:NSOrderedSame;}];
 for(NSUInteger i=1;i<loaded.count;i++)if(((Session*)loaded[i]).start<=((Session*)loaded[i-1]).end){self.problem=@"Dos tomas ocupan el mismo timecode. Selecciona solo una toma por rango.";return;}
 self.songs=loaded;self.session=loaded.firstObject;self.fileURL=self.session.sourceURL;self.dirtyTable=YES;self.problem=nil;
 self.fileLabel.stringValue=[NSString stringWithFormat:@"%lu tomas cargadas · selección automática por timecode",(unsigned long)loaded.count];
}
-(void)beginPlay:(id)sender {
 if(self.playing){[self manual:nil];return;}[self finishRecording];
 if(!self.session.events.count){self.problem=@"Graba o abre una toma con movimientos antes de reproducir.";return;}
 [self drain];if(!self.songs.count)self.songs=@[self.session];for(Session*s in self.songs)[s index];self.playing=YES;self.previousPlayback=-1;self.problem=nil;
}
-(void)sendEntry:(NSDictionary*)entry {
 NSData*d=[[NSData alloc]initWithBase64EncodedString:entry[@"packet"] options:0];
 struct sockaddr_in a={0};a.sin_family=AF_INET;a.sin_port=htons(self.outputPort);a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
 if(sendto(self.fd,d.bytes,d.length,0,(struct sockaddr*)&a,sizeof(a))!=(ssize_t)d.length){self.problem=@"Error OSC: reproducción detenida.";self.playing=NO;}
}
-(void)drain {
 if(self.receiver<0)return;unsigned char buffer[65536];int n=0;
 for(int i=0;i<4096;i++){
  ssize_t length=recv(self.receiver,buffer,sizeof(buffer),0);if(length<0){if(errno!=EAGAIN&&errno!=EWOULDBLOCK)self.problem=@"Error al recibir OSC.";break;}
  NSArray*messages=OSCDecode([NSData dataWithBytes:buffer length:length]);if(!messages){self.badCount++;continue;}
  for(NSDictionary*m in messages){self.rxCount++;n++;NSString*a=m[@"address"];
   // No feedback is learned or recorded while replaying.
   if(self.playing)continue;
   if(!self.latest[a])self.dirtyTable=YES;
   if(self.latest.count>=20000&&!self.latest[a]){[self manual:nil];self.problem=@"Límite de 20.000 controles alcanzado. Divide la composición o la toma.";continue;}
   self.latest[a]=m;
   if(!self.recording)continue;
   if(![self clockValid]){self.unclocked++;continue;}
   if(self.session.events.count>=480000){[self finishRecording];self.problem=@"Toma guardada al alcanzar 480.000 mensajes. Inicia otra toma.";break;}
   NSMutableDictionary*e=[m mutableCopy];e[@"kind"]=@"event";e[@"frame"]=@(self.frame);[self.session.events addObject:e];self.session.end=self.frame;[self writeRow:e];
  }
 }
}
-(NSInteger)numberOfRowsInTableView:(NSTableView*)t{return self.routes.count;}
-(id)tableView:(NSTableView*)t objectValueForTableColumn:(NSTableColumn*)c row:(NSInteger)row {
 NSString*a=self.routes[row];if([c.identifier isEqual:@"address"])return a;
 if([c.identifier isEqual:@"initial"])return self.session.baseline[a]?@"Registrado":@"Sin registrar";
 NSString*m=[self.session mode:a];return [m isEqual:@"state"]?@"Estado":[m isEqual:@"action"]?@"Acción":@"Omitir";
}
-(void)changeMode:(id)sender {
 if(self.recording||self.playing){self.problem=@"Pulsa Parar / Manual antes de cambiar el modo de un control.";return;}
 NSInteger row=self.table.selectedRow;if(row<0)return;NSString*a=self.routes[row];NSString*m=[self.session mode:a];
 self.session.overrides[a]=[m isEqual:@"state"]?@"action":[m isEqual:@"action"]?@"ignore":@"state";
 if(self.fileURL){NSFileHandle*h=[NSFileHandle fileHandleForWritingToURL:self.fileURL error:nil];if(h){[h seekToEndOfFile];self.journal=h;[self writeRow:@{@"kind":@"modes",@"values":self.session.overrides}];[h closeAndReturnError:nil];self.journal=nil;}else self.problem=@"El modo se cambió en memoria, pero no se pudo guardar.";}
 [self.table reloadData];
}
-(void)tick:(id)sender {
 double now=CACurrentMediaTime();if(self.simulating){int f=(int)((now-self.demoStart)*30);if(f>=2592000)[self stopClock];else [self clockFrame:f at:now];}
 BOOL valid=[self clockValid];
 if(self.recording&&!valid){[self finishRecording];self.problem=@"Se perdió el LTC: toma guardada hasta la última posición recibida.";}
 [self drain];
 if(self.playing){
  if(valid)for(Session*s in self.songs)if(self.frame>=s.start&&self.frame<=s.end){
   if(s!=self.session){self.session=s;self.fileURL=s.sourceURL;self.previousPlayback=-1;self.dirtyTable=YES;}break;
  }
  BOOL inside=valid&&self.frame>=self.session.start&&self.frame<=self.session.end;
  if(!inside){
   // Deliver the final recorded frame when normal LTC progression crosses the end.
   if(valid&&self.previousPlayback>=self.session.start&&self.previousPlayback<=self.session.end&&self.frame>self.session.end&&self.frame-self.previousPlayback<=15){
    for(NSDictionary*e in [self.session eventsAfter:self.previousPlayback through:self.session.end]){if(!self.playing)break;[self sendEntry:e];}
   }
   self.previousPlayback=-1;
  }
  else if(self.previousPlayback<0||self.frame<self.previousPlayback||self.frame-self.previousPlayback>15){
   for(NSDictionary*e in [self.session stateAt:self.frame]){if(!self.playing)break;[self sendEntry:e];}
   // Historical actions are never fired on a chase. Exact-frame actions can run once.
   for(NSDictionary*e in [self.session eventsAfter:self.frame-1 through:self.frame])if([[self.session mode:e[@"address"]]isEqual:@"action"]&&self.playing)[self sendEntry:e];
   self.previousPlayback=self.frame;
  }else if(self.frame>self.previousPlayback){
   for(NSDictionary*e in [self.session eventsAfter:self.previousPlayback through:self.frame]){if(!self.playing)break;[self sendEntry:e];}self.previousPlayback=self.frame;
  }
 }
 int f=self.frame;self.timeLabel.stringValue=[NSString stringWithFormat:@"%02d:%02d:%02d:%02d · %@",f/108000,(f/1800)%60,(f/30)%60,f%30,self.simulating?@"RELOJ DE PRUEBA":valid?@"LTC · 30 fps":@"SIN LTC"];
 self.status.stringValue=self.problem?:self.recording?@"GRABANDO todos los mensajes recibidos · sin enviar a Resolume":self.playing?(valid?@"REPRODUCCIÓN armada · sigue el rango de la toma":@"REPRODUCCIÓN en espera de LTC · no se envían cambios"):@"MANUAL · recepción activa · no se envían cambios";
 self.record.title=self.recording?@"Parar y guardar":@"Grabar ensayo…";self.play.title=self.playing?@"Detener reproducción":@"Reproducir por LTC";
 if(now-self.lastRefresh>1){self.lastRefresh=now;
  self.counts.stringValue=[NSString stringWithFormat:@"OSC recibidos: %lu · Toma: %lu mensajes · Controles: %lu · Paquetes inválidos: %lu",(unsigned long)self.rxCount,(unsigned long)self.session.events.count,(unsigned long)self.routes.count,(unsigned long)self.badCount];
  if(self.dirtyTable){NSMutableSet*s=[NSMutableSet setWithArray:self.latest.allKeys];[s addObjectsFromArray:self.session.baseline.allKeys];for(NSDictionary*e in self.session.events)[s addObject:e[@"address"]];self.routes=[[s allObjects]sortedArrayUsingSelector:@selector(compare:)];[self.table reloadData];self.dirtyTable=NO;}
 }
}
-(NSApplicationTerminateReply)applicationShouldTerminate:(NSApplication*)app{[self manual:nil];return NSTerminateNow;}
-(BOOL)applicationShouldTerminateAfterLastWindowClosed:(NSApplication*)app{return YES;}
-(void)applicationWillTerminate:(NSNotification*)n{[self stopClock];close(self.fd);if(self.receiver>=0)close(self.receiver);}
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
-(void)toggleListen:(id)sender {
    if(self.running&&!self.simulating){[self stopClock];return;}
    [self stopClock];NSUInteger generation=self.generation;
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
                self.problem=nil;[self clockFrame:latest at:now];
            });}
        }];
        NSError *error=nil;self.engine=engine;
        if(![engine startAndReturnError:&error]){[self stopClock];self.problem=error.localizedDescription;return;}
        self.running=YES;self.devices.enabled=NO;self.listen.title=@"Detener entrada";
    }@catch(NSException *e){[self stopClock];self.problem=@"No se pudo iniciar el audio. Revisa la entrada y reinicia la app.";}
}

@end
int main(void){@autoreleasepool{NSApplication*a=[NSApplication sharedApplication];[a setActivationPolicy:NSApplicationActivationPolicyRegular];App*d=[App new];a.delegate=d;[a run];}return 0;}
