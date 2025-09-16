/**********
 * File: MultipleTasksTest.c
 * Module: XTVFS testing
 *
 ************************/

#include <stdio.h>
#include <errno.h>
#include <assert.h>
#include <sys/stat.h>
#include <sys/types.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

#include "xtvfsapi.h"
#include "xtvdisk.h"
#include "xporting.h"
#include "TestXtvfs.h"
#include "xtvfsconf.h"

#ifndef XTVFS_MAX_TASKS_COUNT
#define XTVFS_MAX_TASKS_COUNT 20
#endif


static void CheckFile(const int shouldSucceed)
{
	XTVFSSTATUS	status;
	int context;
	char * filename = "\\ROOT_DIR.CP0";
	XTVFSFileStatus  info;
	status = XTVFS_stat(filename, &info);
	assert(shouldSucceed == !status);
	context = GetUserContext();
	assert(context);
}

static void ShouldSucceed(void)
{
	CheckFile(1);
}

static void ShouldFail(void)
{
	CheckFile(0);
}
/**
 @brief  Check the createProcess function, that it can only create
 		the defined number of tasks.  XTVFS_MAX_TASKS_COUNT is the
	 Maximum # of tasks that may use the file system at the same time,
	 defined in xtvfs/inc/xtvfsconf.h as 20 currently.
 @return  Always 1
 @ingroup General_Tests
*/
/*	Test steps:
	1. assert XTVFS_MAX_TASKS_COUNT > 0
	2. create XTVFS_MAX_TASKS_COUNT-1 tasks, each checking file ROOT_DIR.CP0, should succeed.
	3. Create one more task, should fail
*/
int MultipleTasksTest(void)
{
	int 			ret, i;
	unsigned long	process_handle;
	char process_name[] = "0";
	assert(XTVFS_MAX_TASKS_COUNT);
	for(i = 0; i < XTVFS_MAX_TASKS_COUNT; i++){ 
		ret = X_NDS_OS_CreateProcess (&process_name[0], &ShouldSucceed, i+1, 4096, 1, 1, &process_handle);
		assert(!ret);
		process_name[0]++;
	}
	X_NDS_OS_Time_Delay(5 * X_NDS_OS_Time_Tick_Per_Sec());
	ret = X_NDS_OS_CreateProcess (&process_name[0], &ShouldFail, i+1, 4096, 1, 1, &process_handle);
	X_NDS_OS_Time_Delay( X_NDS_OS_Time_Tick_Per_Sec());
	assert(!ret);
	return 1;
}
