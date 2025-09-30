/*Copyright (c) NDS Limited 2009

P R O P R I E T A R Y & C O N F I D E N T I A L

The copyright of this code and related documentation together with
any other associated intellectual property rights are vested in
NDS Limited and may not be used except in accordance with the terms
of the licence that you have entered into with NDS Limited.
Use of this material without an express licence from NDS Limited
shall be an infringement of copyright and any other intellectual
property rights that may be incorporated with this material.
*/

#import <stdio.h>
#import <stdlib.h>
#import <string.h>
#import <assert.h>
#import <stdbool.h>
#import <sys/stat.h>
#import <libgen.h>

#import <Foundation/Foundation.h>

char * SYSTEMITC_GetRootFs() {
	NSAutoreleasePool * pool = [[NSAutoreleasePool alloc] init];
	NSFileManager *fm = [[NSFileManager  alloc] init];
	NSArray *paths = NSSearchPathForDirectoriesInDomains(NSDocumentDirectory, NSUserDomainMask , YES);
	NSString *documentsDir = [paths objectAtIndex:0];
	char *fs_root = (char *)[documentsDir UTF8String];
	static char nds_storage_dir[256];
	
	snprintf(nds_storage_dir, sizeof(nds_storage_dir), "%s",fs_root); 
	
	[fm createDirectoryAtPath:[NSString stringWithFormat:@"%s/nds/fifo", fs_root] withIntermediateDirectories:YES attributes:nil error:nil];

	[fm release];
	[pool drain];
	return nds_storage_dir;
}

