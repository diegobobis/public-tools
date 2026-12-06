#import <Foundation/Foundation.h>
@interface Session : NSObject
@property NSMutableArray<NSDictionary*> *events;
@property NSMutableDictionary<NSString*,NSDictionary*> *baseline;
@property NSMutableDictionary<NSString*,NSString*> *overrides;
@property NSMutableDictionary<NSString*,NSMutableArray*> *tracks;
@property int start,end;
@property NSURL *sourceURL;
-(NSString*)mode:(NSString*)address;
-(void)index;
-(NSArray*)stateAt:(int)frame;
-(NSArray*)eventsAfter:(NSInteger)previous through:(int)frame;
@end
BOOL SessionLoad(NSURL *url, Session **out, NSString **error);
