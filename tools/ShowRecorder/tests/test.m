#define main RecorderApplicationMain
#import "../src/main.m"
#undef main
#include <assert.h>
#include <poll.h>
static void ready(int fd){struct pollfd p={fd,POLLIN,0};assert(poll(&p,1,1000)==1);}
static NSData* message(NSString*a,NSString*t,NSData*payload){NSMutableData*d=[NSMutableData data];for(NSString*s in @[a,t]){NSData*b=[s dataUsingEncoding:NSUTF8StringEncoding];[d appendData:b];char zero=0;[d appendBytes:&zero length:1];while(d.length%4)[d appendBytes:&zero length:1];}[d appendData:payload];return d;}
static NSData* fmsg(NSString*a,float f){uint32_t u;memcpy(&u,&f,4);u=htonl(u);return message(a,@",f",[NSData dataWithBytes:&u length:4]);}
static NSDictionary* entry(NSString*a,float f,int frame){NSMutableDictionary*e=[OSCDecode(fmsg(a,f))[0]mutableCopy];e[@"frame"]=@(frame);e[@"kind"]=@"event";return e;}
static int boundSocket(struct sockaddr_in*a){int fd=socket(AF_INET,SOCK_DGRAM,0);assert(fd>=0);*a=(struct sockaddr_in){0};a->sin_family=AF_INET;a->sin_addr.s_addr=htonl(INADDR_LOOPBACK);assert(bind(fd,(struct sockaddr*)a,sizeof(*a))==0);socklen_t n=sizeof(*a);getsockname(fd,(struct sockaddr*)a,&n);fcntl(fd,F_SETFL,O_NONBLOCK);return fd;}
int main(void){@autoreleasepool{
 NSString*a=@"/composition/layers/2/clips/21/video/effects/personcopies/effect/copies";
 NSString*b=@"/composition/layers/2/clips/21/video/effects/personcopies/effect/spacing";
 NSString*trigger=@"/composition/layers/2/clips/21/connect";
 assert(OSCDecode(fmsg(a,.2)).count==1);
 assert(OSCDecode(message(@"/test",@",s",[NSData dataWithBytes:"hi\0\0" length:4])).count==1);
 assert(OSCDecode(message(@"/test",@",TFr",[NSData dataWithBytes:"\x11\x22\x33\x44" length:4])).count==1);
 assert(OSCDecode(message(@"/test",@",[if]",[NSMutableData dataWithLength:8])).count==1);
 assert(OSCDecode(message(@"/test",@",b",[NSData dataWithBytes:"\0\0\0\3abc\0" length:8])).count==1);
 assert(OSCDecode(message(@"/test",@",z",[NSData data]))==nil);
 NSData*valid=fmsg(a,.4);for(NSUInteger i=0;i<valid.length;i++)assert(OSCDecode([valid subdataWithRange:NSMakeRange(0,i)])==nil);
 NSMutableData*bundle=[NSMutableData dataWithBytes:"#bundle\0\0\0\0\0\0\0\0\1" length:16];for(NSData*d in @[fmsg(a,.2),fmsg(b,.1)]){uint32_t n=htonl((uint32_t)d.length);[bundle appendBytes:&n length:4];[bundle appendData:d];}assert(OSCDecode(bundle).count==2);
 NSMutableData*nested=[NSMutableData dataWithBytes:"#bundle\0\0\0\0\0\0\0\0\1" length:16];uint32_t n=htonl((uint32_t)bundle.length);[nested appendBytes:&n length:4];[nested appendData:bundle];assert(OSCDecode(nested).count==2);
 assert([OSCMode(trigger)isEqual:@"action"]);assert([OSCMode(@"/composition/selectedclip/video/opacity")isEqual:@"ignore"]);
 Session*s=[Session new];s.start=0;s.end=1000;s.baseline[a]=entry(a,0,0);[s.events addObjectsFromArray:@[entry(a,.2,300),entry(trigger,1,400),entry(trigger,0,401),entry(a,.4,600),entry(b,.1,700),entry(a,0,900)]];[s index];
 assert([s stateAt:299].count==1);assert([[s stateAt:450][0][@"packet"]isEqual:entry(a,.2,0)[@"packet"]]);assert([s stateAt:650].count==1);assert([s stateAt:750].count==2);assert([s eventsAfter:399 through:401].count==2);assert([s eventsAfter:401 through:401].count==0);
 struct sockaddr_in inAddr,outAddr;int receiver=boundSocket(&inAddr),out=boundSocket(&outAddr),sender=socket(AF_INET,SOCK_DGRAM,0);
 App*app=[App new];app.outputPort=ntohs(outAddr.sin_port);app.fd=sender;app.receiver=receiver;app.session=s;app.latest=[NSMutableDictionary new];app.routes=@[];app.running=YES;app.received=YES;app.frame=450;app.lastTime=CACurrentMediaTime();app.previousPlayback=-1;app.playing=YES;
 [app tick:nil];unsigned char buf[65536];ready(out);ssize_t got=recv(out,buf,sizeof(buf),0);assert(got>0);assert([OSCDecode([NSData dataWithBytes:buf length:got])[0][@"packet"]isEqual:entry(a,.2,0)[@"packet"]]);assert(recv(out,buf,sizeof(buf),0)<0);
 [app tick:nil];assert(recv(out,buf,sizeof(buf),0)<0); // frozen LTC does not retrigger
 app.frame=600;[app tick:nil];ready(out);assert(recv(out,buf,sizeof(buf),0)>0);assert(recv(out,buf,sizeof(buf),0)<0); // seek restores state only
 app.lastTime=CACurrentMediaTime()-1;[app tick:nil];assert(recv(out,buf,sizeof(buf),0)<0); // dropout sends nothing
 app.lastTime=CACurrentMediaTime();app.frame=301;[app tick:nil];ready(out);assert(recv(out,buf,sizeof(buf),0)>0);assert(recv(out,buf,sizeof(buf),0)<0); // backward chase
 app.frame=899;app.previousPlayback=898;[app tick:nil];assert(recv(out,buf,sizeof(buf),0)<0);app.session.end=900;app.frame=901;[app tick:nil];ready(out);assert(recv(out,buf,sizeof(buf),0)>0);assert(recv(out,buf,sizeof(buf),0)<0);
 sendto(sender,valid.bytes,valid.length,0,(struct sockaddr*)&inAddr,sizeof(inAddr));ready(receiver);[app drain];assert(app.latest.count==0); // replay echo not learned
 Session*song2=[Session new];song2.start=108000;song2.end=109000;song2.baseline[a]=entry(a,.8,108000);[song2 index];app.songs=@[s,song2];app.frame=108005;app.lastTime=CACurrentMediaTime();[app tick:nil];ready(out);got=recv(out,buf,sizeof(buf),0);assert(got>0);assert(app.session==song2);assert([OSCDecode([NSData dataWithBytes:buf length:got])[0][@"packet"]isEqual:entry(a,.8,0)[@"packet"]]);assert(recv(out,buf,sizeof(buf),0)<0);
 app.playing=NO;app.session=[Session new];app.session.start=0;app.latest=[NSMutableDictionary new];app.recording=YES;app.frame=10;app.lastTime=CACurrentMediaTime();
 NSString*path=[NSTemporaryDirectory()stringByAppendingPathComponent:[NSString stringWithFormat:@"recorder-%@.oscshow",NSUUID.UUID.UUIDString]];NSURL*url=[NSURL fileURLWithPath:path];[[NSData data]writeToURL:url atomically:YES];app.journal=[NSFileHandle fileHandleForWritingToURL:url error:nil];[app writeRow:@{@"kind":@"header",@"version":@1,@"fps":@30,@"start":@0}];
 sendto(sender,bundle.bytes,bundle.length,0,(struct sockaddr*)&inAddr,sizeof(inAddr));ready(receiver);[app drain];assert(app.session.events.count==2);assert(app.latest.count==2);assert([app.session.events[0][@"frame"]intValue]==10);
 app.frame=30;[app finishRecording];Session*loaded;NSString*error;assert(SessionLoad(url,&loaded,&error));assert(loaded.events.count==2&&loaded.end==30);assert([loaded stateAt:5].count==0);assert([loaded stateAt:20].count==2);
 NSFileHandle*h=[NSFileHandle fileHandleForWritingToURL:url error:nil];[h seekToEndOfFile];[h writeData:[@"{broken" dataUsingEncoding:NSUTF8StringEncoding]];[h closeFile];assert(SessionLoad(url,&loaded,&error)); // interrupted final write
 [@"{\"kind\":\"header\",\"version\":[],\"fps\":30,\"start\":0}\n" writeToURL:url atomically:YES encoding:NSUTF8StringEncoding error:nil];assert(!SessionLoad(url,&loaded,&error));
 close(receiver);close(out);close(sender);
 puts("PASS OSC types, malformed packets, nested bundles, timeline seek, action exclusion, frozen/dropout LTC, echo suppression, UDP record/playback on ephemeral ports, file save/load and interrupted-write recovery");
}return 0;}
