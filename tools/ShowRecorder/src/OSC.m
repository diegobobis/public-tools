#import "OSC.h"
#include <arpa/inet.h>
static NSString *readString(NSData*d,NSUInteger*p){
 const unsigned char*b=d.bytes;NSUInteger start=*p,end=start;while(end<d.length&&b[end])end++;if(end==d.length)return nil;
 NSString*s=[[NSString alloc]initWithBytes:b+start length:end-start encoding:NSUTF8StringEncoding];NSUInteger next=(end+4)&~3UL;if(next>d.length)return nil;
 for(NSUInteger i=end;i<next;i++)if(b[i])return nil;*p=next;return s;
}
static BOOL decode(NSData*d,NSMutableArray*out,int depth){
 if(depth>16||d.length<4||d.length>65507||d.length%4)return NO;const unsigned char*b=d.bytes;
 if(d.length>=8&&!memcmp(b,"#bundle\0",8)){
  if(d.length<16)return NO;NSUInteger p=16;
  while(p<d.length){if(p+4>d.length)return NO;uint32_t n;memcpy(&n,b+p,4);n=ntohl(n);p+=4;if(!n||n>d.length-p)return NO;
   if(!decode([d subdataWithRange:NSMakeRange(p,n)],out,depth+1))return NO;p+=n;
  }return YES;
 }
 NSUInteger p=0;NSString*a=readString(d,&p);NSString*t=readString(d,&p);
 if(![a hasPrefix:@"/"]||![t hasPrefix:@","]||a.length>4096)return NO;
 int arrays=0;
 for(NSUInteger i=1;i<t.length;i++){
  unichar c=[t characterAtIndex:i];NSUInteger n=0;
  switch(c){case 'i':case 'f':case 'r':case 'm':case 'c':n=4;break;
   case 'h':case 't':case 'd':n=8;break;
   case 's':case 'S':if(!readString(d,&p))return NO;break;
   case 'b':{if(p+4>d.length)return NO;uint32_t z;memcpy(&z,b+p,4);p+=4;z=ntohl(z);if(z>d.length-p)return NO;n=((NSUInteger)z+3)&~3UL;break;}
   case 'T':case 'F':case 'N':case 'I':break;
   case '[':arrays++;break;case ']':if(--arrays<0)return NO;break;default:return NO;
  }if(n>d.length-p)return NO;p+=n;
 }
 if(p!=d.length||arrays)return NO;
 [out addObject:@{@"address":a,@"packet":[d base64EncodedStringWithOptions:0]}];return YES;
}
NSArray *OSCDecode(NSData*d){NSMutableArray*out=[NSMutableArray new];return decode(d,out,0)?out:nil;}
NSString *OSCMode(NSString*a){
 // Preserve everything in the file; default replay omits aliases and telemetry.
 NSArray*parts=[a componentsSeparatedByString:@"/"];NSString*leaf=[parts.lastObject lowercaseString];
 for(NSString*p in parts)if([@[@"selectedclip",@"selectedlayer",@"selectedgroup",@"selectedcolumn"] containsObject:p])return @"ignore";
 if([a hasSuffix:@"/transport/position"]||[@[@"connected",@"name",@"thumbnail",@"width",@"height",@"duration",@"fps",@"isplaying"] containsObject:leaf])return @"ignore";
 if([leaf containsString:@"trigger"]||[leaf containsString:@"reset"]||[leaf containsString:@"random"]||[@[@"connect",@"disconnect",@"clear",@"connectnextclip",@"connectprevclip",@"tap",@"resync",@"beatpulse"] containsObject:leaf])return @"action";
 return @"state";
}
