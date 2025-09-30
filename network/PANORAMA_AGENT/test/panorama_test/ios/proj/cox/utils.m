#import "panmw.h"
#import "canaryEngine.h"

void MW_STUBS_Init(void);
void MW_STUBS_Term(void);
void MW_STUBS_GetPanSetPath(char *path, int size);

static CanaryEngine * s_theEngine;

id getCanaryEngine(void);
id getCanaryEngine(void)
{
		return (id)s_theEngine;
}

void MW_STUBS_Init(void)
{
	@autoreleasepool {
		s_theEngine = [[CanaryEngine alloc] init];
	}
}

void MW_STUBS_Term(void)
{
}

void MW_STUBS_GetPanSetPath(char *path, int size)
{
	@autoreleasepool {
		NSArray *paths = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask , YES);
		NSString *documentsDir = [paths objectAtIndex:0];
		char *fs_root = (char *)[documentsDir UTF8String];

		snprintf(path, size, "%s/pan/config/pan.set",fs_root); 
	}
}

