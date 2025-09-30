#import <NSString.h>

#if 0
#import <Foundation/NSObject.h>
#import <Foundation/NSEnumerator.h>
#import <Foundation/NSDictionary.h>
#import <Foundation/NSPathUtilities.h>
#import <CoreFoundation/CFBase.h>
#endif

#import "inc/panmw.h"

PANMW_STAT PANMW_P2M_GetFsRoot(char **fs_root)
{
	if (NULL == fs_root) {
		printf("Invalid root\n");
		return -1;
	}

	@autoreleasepool {
		NSArray *paths = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask , YES);
		NSString *documentsDir = [paths objectAtIndex:0];

		*fs_root = (char *)[documentsDir UTF8String];
	}
	return 0;
}


