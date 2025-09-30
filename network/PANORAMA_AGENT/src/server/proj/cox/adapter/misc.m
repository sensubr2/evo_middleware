#import <UIKit/UIDevice.h>

void  PANMW_MISC_GetUID(char *buf, unsigned int size);

void  PANMW_MISC_GetUID(char *buf, unsigned int size)
{
	@autoreleasepool {
		NSString *UID = [[UIDevice currentDevice] uniqueIdentifier];
		[UID getCString:buf maxLength:size encoding:NSASCIIStringEncoding];
	}
}

