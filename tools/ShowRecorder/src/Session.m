#import "Session.h"
#import "OSC.h"
@implementation Session
-(instancetype)init{if(self=[super init]){_events=[NSMutableArray new];_baseline=[NSMutableDictionary new];_overrides=[NSMutableDictionary new];_tracks=[NSMutableDictionary new];}return self;}
-(NSString*)mode:(NSString*)a{return self.overrides[a]?:OSCMode(a);}
-(void)index{
 [self.tracks removeAllObjects];for(NSString*a in self.baseline)self.tracks[a]=[NSMutableArray arrayWithObject:self.baseline[a]];
 for(NSDictionary*e in self.events){NSString*a=e[@"address"];if(!self.tracks[a])self.tracks[a]=[NSMutableArray new];[self.tracks[a] addObject:e];}
}
-(NSArray*)stateAt:(int)frame{
 NSMutableArray*out=[NSMutableArray new];
 for(NSString*a in [[self.tracks allKeys] sortedArrayUsingSelector:@selector(compare:)]){
  if(![[self mode:a]isEqual:@"state"])continue;NSArray*t=self.tracks[a];NSUInteger lo=0,hi=t.count;
  while(lo<hi){NSUInteger m=(lo+hi)/2;if([t[m][@"frame"]intValue]<=frame)lo=m+1;else hi=m;}if(lo)[out addObject:t[lo-1]];
 }return out;
}
-(NSArray*)eventsAfter:(NSInteger)previous through:(int)frame{
 NSUInteger lo=0,hi=self.events.count;while(lo<hi){NSUInteger m=(lo+hi)/2;if([self.events[m][@"frame"]integerValue]<=previous)lo=m+1;else hi=m;}
 NSMutableArray*out=[NSMutableArray new];for(NSUInteger i=lo;i<self.events.count;i++){NSDictionary*e=self.events[i];if([e[@"frame"]intValue]>frame)break;if(![[self mode:e[@"address"]]isEqual:@"ignore"])[out addObject:e];}return out;
}
@end
static BOOL validEntry(NSDictionary*e){
 if(![e isKindOfClass:NSDictionary.class]||![e[@"frame"]isKindOfClass:NSNumber.class]||![e[@"packet"]isKindOfClass:NSString.class]||![e[@"address"]isKindOfClass:NSString.class])return NO;
 double f=[e[@"frame"]doubleValue];if(f<0||f>=2592000||floor(f)!=f)return NO;
 NSData*d=[[NSData alloc]initWithBase64EncodedString:e[@"packet"] options:0];NSArray*a=OSCDecode(d);return a.count==1&&[a[0][@"address"]isEqual:e[@"address"]];
}
BOOL SessionLoad(NSURL*url,Session**out,NSString**error){
 NSNumber*size;[url getResourceValue:&size forKey:NSURLFileSizeKey error:nil];if(size.unsignedLongLongValue>256*1024*1024){*error=@"Archivo demasiado grande (máximo 256 MB).";return NO;}
 NSString*text=[NSString stringWithContentsOfURL:url encoding:NSUTF8StringEncoding error:nil];if(!text){*error=@"No se pudo leer la grabación.";return NO;}
 NSArray*lines=[text componentsSeparatedByString:@"\n"];Session*s=[Session new];BOOL header=NO;int last=-1;NSUInteger count=0;
 for(NSUInteger i=0;i<lines.count;i++){
  NSString*l=lines[i];if(!l.length)continue;id obj=[NSJSONSerialization JSONObjectWithData:[l dataUsingEncoding:NSUTF8StringEncoding] options:0 error:nil];
  if(![obj isKindOfClass:NSDictionary.class]){if(i==lines.count-1&&header)break;*error=@"Grabación dañada: línea inválida.";return NO;}NSDictionary*e=obj;NSString*kind=e[@"kind"];
  if(!header){if(![kind isEqual:@"header"]||![e[@"version"]isKindOfClass:NSNumber.class]||![e[@"fps"]isKindOfClass:NSNumber.class]||[e[@"version"]intValue]!=1||[e[@"fps"]intValue]!=30||![e[@"start"]isKindOfClass:NSNumber.class]||[e[@"start"]intValue]<0||[e[@"start"]intValue]>=2592000){*error=@"No es una grabación Show Recorder de 30 fps.";return NO;}s.start=s.end=[e[@"start"]intValue];header=YES;continue;}
  if([kind isEqual:@"baseline"]||[kind isEqual:@"event"]){
   if(++count>500000||!validEntry(e)){*error=@"Grabación inválida o demasiado larga.";return NO;}int f=[e[@"frame"]intValue];
   if([kind isEqual:@"baseline"]){if(f!=s.start){*error=@"Estado inicial inválido.";return NO;}s.baseline[e[@"address"]]=e;}
   else {if(f<s.start||f<last){*error=@"Los tiempos no están ordenados.";return NO;}[s.events addObject:e];last=f;s.end=MAX(s.end,f);}
  }else if([kind isEqual:@"end"]){if(![e[@"frame"]isKindOfClass:NSNumber.class]||[e[@"frame"]intValue]<s.end||[e[@"frame"]intValue]>=2592000){*error=@"Final inválido.";return NO;}s.end=[e[@"frame"]intValue];}
  else if([kind isEqual:@"modes"]){NSDictionary*m=e[@"values"];if(![m isKindOfClass:NSDictionary.class]){*error=@"Modos inválidos.";return NO;}for(NSString*a in m){if(![@[@"state",@"action",@"ignore"]containsObject:m[a]]){*error=@"Modo inválido.";return NO;}s.overrides[a]=m[a];}}
  else {*error=@"Registro desconocido.";return NO;}
 }
 if(!header){*error=@"La grabación está vacía.";return NO;}s.sourceURL=url;[s index];*out=s;return YES;
}
