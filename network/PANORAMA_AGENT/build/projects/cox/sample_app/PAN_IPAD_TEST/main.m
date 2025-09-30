//

//  main.m
//  PAN_IPAD_TEST
//
//  Created by Eric Bentura on 11/28/11.
//  Copyright 2011 __MyCompanyName__. All rights reserved.
//

#import <UIKit/UIKit.h>

#import "PAN_IPAD_TESTAppDelegate.h"

/*=======================================DEFINITIONS=====================================================*/

/*=====================================FORWARD FUNCTION DEFINTIONS=======================================*/

extern int PAN_XMLRPC_COMMON_StartAbyssServer(int ref_port);

void MW_STUBS_GetPanSetPath(char *path, int size);

/*======================================PRIVATE ATTRIBUTES==============================================*/


/*======================================PRIVATE FUNCTIONS===============================================*/


	

/*======================================PUBLIC FUNCTIONS====================================*/

int main(int argc, char *argv[])
{
    int retVal = 0;
	@autoreleasepool {
        (void)PAN_XMLRPC_COMMON_StartAbyssServer(4444);
		retVal = UIApplicationMain(argc, argv, nil, NSStringFromClass([PAN_IPAD_TESTAppDelegate class]));
		
	}
    return retVal;
}


