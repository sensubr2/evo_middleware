/* File: stat_test.c
 * Module: XTVFS testing
 */

#include <assert.h>
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "profile.h"

XDEBUG_DEFINE_FILE("stat_test.c", XFS)

/**
 @brief  Check the stat of file and directory
 @return  Always 1
 @ingroup General_Tests
*/
int stat_test(void)
{
	XTVFSSTATUS		stat;
	xtvfsFile		handle;
	XTVFSFileStatus info;
	long mask = S_IFDIR	| S_IFREG | XFS_S_IWRITE;
	PROFILE_DEFINE(open)
	PROFILE_DEFINE(Close)
	PROFILE_DEFINE(MkDir)
	PROFILE_DEFINE(stat_write)
	PROFILE_DEFINE(stat_write2)

	/* Step 0: Open file */
	PROFILE_START(open)
	stat = XFS_Open("write", XFS_MODE_RDWR | XFS_MODE_CREATE, 0, &handle);	
	PROFILE_FINISH(open)
	assert(!stat);

	/* step 1: Close the file*/
	PROFILE_START(Close)
	XTVFS_Close(handle);
	PROFILE_FINISH(Close)

	/* step 2: Create new dir */
	PROFILE_START(MkDir)
	stat = XTVFS_MkDir("dir");
	PROFILE_FINISH(MkDir)
	assert(!stat);

	/* step 3: Check the stat of file and directory
		result: file info = S_IFREG | XFS_S_IWRITE and dir info S_IFDIR */
	PROFILE_START(stat_write)
	stat = XTVFS_stat("write", &info);
	PROFILE_FINISH(stat_write)
	assert((info.st_mode & mask) == (S_IFREG | XFS_S_IWRITE));
	PROFILE_START(stat_write2)
	stat = XTVFS_stat("dir", &info);
	PROFILE_FINISH(stat_write)
	assert((info.st_mode & S_IFDIR) == S_IFDIR);
	return 1;
}
