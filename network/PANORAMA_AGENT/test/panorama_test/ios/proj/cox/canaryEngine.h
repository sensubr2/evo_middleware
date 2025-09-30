#ifndef __CANARYENGINE_H__
#define __CANARYENGINE_H__

#import <Foundation/NSDictionary.h>

#import "CanaryStatisticsProvider.h"

@interface CanaryEngine : NSObject <CanaryStatisticsProvider>
{
}

+(id)alloc;

-(id)init;

-(void)lock;
-(void)unlock;
-(NSDictionary *)getAllStatistics;

@end

#endif /* __CANARYENGINE_H__ */
