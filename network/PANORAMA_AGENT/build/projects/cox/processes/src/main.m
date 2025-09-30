#import "inc/panmw.h"
#import <unistd.h>

extern PANMW_ATTRIB_T attr[];

int main(int argc, char *argv[])
{
    int retVal = 0;
	
    @autoreleasepool {
        PANMW_M2P_PanInit(attr, sizeof(attr)/sizeof(PANMW_ATTRIB_T));
		while (1) {
			sleep(2);
		}
    }
    return retVal;
}


