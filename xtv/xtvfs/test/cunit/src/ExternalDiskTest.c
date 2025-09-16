/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: StreamFileTest.c $    $Revision: 9 $
  VSS last change:    $Author: Obeneliy $    $Date: 24/09/03 14:36 $    $Modtime: 24/09/03 14:36 $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "CUnit.h"
#include "test_auxiliaries.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("ExternalDiskTest.c", XFS)

/*#define CHECK( name ) if(XTVFS_SUCCEED == stat) XDEBUG_WARNING_2(0u,"XTVFS_TestApp : +++ %s suceeded ", #name); else {XDEBUG_WARNING_2(0u," XTVFS_TestApp : --- %s failed !!! ", #name); return 0;}*/

#ifdef FUSION
#define IS_OPEN_PPART(a) 1
#define IS_BOUND_PPART(a) 1
#define dir(a,b)
#else
#include "xtvdisk.h"
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int StreamFileTest1(char* fileName);
int StreamTest(char FILENAME[]);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*
	function to bind and mount the external disk 
	Disk is always B:
	The function allready check if disk is open
	returns
		XTVFS_SUCCEED for success 
		else if failed
*/

/**
 @brief   Checking the creation and openning of an empty stream file on the external disk.
   		PC/MOR only.
 @return  Always 1
 @ingroup External_Disk_Tests
*/
int StreamTest1(void)
{
    XTVFSSTATUS			stat;
	char				FILENAME[]=	"B:\\DIR2\\Name.STR";
	char *		DeviceName2;

	XDBG_Printf("\nXTVFS_TestApp : StreamTest1 started ");

/*
	\testcase - Precondition 
	bind and mount B:
*/
	DeviceName2 = TSTAUX_GetSecondaryDeviceName_by_config();

	stat = XTVFS_Bind(DeviceName2,DeviceName2,"B:",-1);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_Mount("B:");
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Format("B:"); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat) ; 

	XDBG_Printf("\nXTVFS_TestApp : StreamTest1 started ");
	stat = XTVFS_MkDir("B:\\DIR2");
	CU_ASSERT_FATAL(XTVFS_SUCCEED == stat) ;
	XDBG_Printf("\n A directory\n " );
	dir("A:\\","*");
	XDBG_Printf("\n B directory\n " );
	dir("B:\\","*");
	/*
	\testcase - step 0
	Description: Open files in various flags (over the External disk)
	\trigger XTVFS_Open and XTVFS_Close
	\result status OK
	*/
	stat = StreamTest(FILENAME);
	XDBG_Printf("\n A directory\n " );
	dir("A:\\","*");
	XDBG_Printf("\n B directory\n " );
	dir("B:\\","*");

	WaitFreeSpaceTaskEnd("B:");
	stat = XTVFS_UnMount ("B:",1);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	stat = XTVFS_UnBind("B:");
	CU_ASSERT(stat == XTVFS_SUCCEED);

	XDBG_Printf("\nXTVFS_TestApp : StreamTest1 finished ");
	return 1;
}
/**
 @brief   Write to the external disk after the disk has been unmounted.
   		Check that files which are written to the internal dist are not damaged.  
   		PC/MOR only.
 @return  Always 1
 @ingroup External_Disk_Tests
*/
int Write_after_unbind(void)
{
	XTVFSSTATUS stat = 0;
	char	fileName[20] = "B:\\test.STR";
	int		bytesWritten, bytesToWrite, idx;
	int		handle_external, handle_internal;
	char	buffer[72192+512];
	char	*buf = buffer;
	char *		DeviceName2;
	DeviceName2 = TSTAUX_GetSecondaryDeviceName_by_config();

	stat = XTVFS_Bind(DeviceName2,DeviceName2,"B:",-1);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_Mount("B:");
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	XDBG_Printf("\nXTVFS_TestApp : Write_after_unbind started ");

	for (idx=0; idx<(72192+512); idx++)
	{
		buffer[idx] = 'a';
	}

	buf = (char *)((((int)buf/512) + 1)*512);
	
	/*
	\testcase - step 0
	Description: Open 2 files one over the internal ans second over external
	\trigger XTVFS_Open
	\result status OK
	*/
	stat = XTVFS_Open(fileName,  XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0,&handle_external);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	fileName[0] = 'A';
	stat |= XTVFS_Open(fileName,  XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0,&handle_internal);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	if (stat != XTVFS_SUCCEED)
	{
		XDBG_Printf("\nXTVFS_TestApp : Write_after_unbind failed open files ");
	}
	
	bytesToWrite = 72192;

	/*
	\testcase - step 1
	Description: UnMount and UnBind the external disk
	\trigger XTVFS_UnMount XTVFS_UnBind
	\result status OK
	*/
	WaitFreeSpaceTaskEnd("B:");
	stat = XTVFS_UnMount ("B:",1);
	CU_ASSERT(stat == XTVFS_SUCCEED);
	if (stat != XTVFS_SUCCEED)
	{
		XDBG_Printf("\nXTVFS_TestApp : Write_after_unbind failed unmount drive ");
	}
	stat = XTVFS_UnBind("B:");
	CU_ASSERT(stat == XTVFS_SUCCEED);
	if (stat != XTVFS_SUCCEED)
	{
		XDBG_Printf("\nXTVFS_TestApp : Write_after_unbind failed unbound drive ");
	}


	/*
	\testcase - step 2
	Description: write to the 2 files 
	\trigger XTVFS_WriteEx
	\result in the internal - status OK in the External status Fail
	*/

	stat = XTVFS_WriteEx(handle_internal,(char*)buf,bytesToWrite,&bytesWritten);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_WriteEx(handle_external,(char*)buf,bytesToWrite,&bytesWritten);
	CU_ASSERT(XTVFS_SUCCEED != stat) ; 

	stat = XTVFS_Close(handle_external); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ;
		
	stat = XTVFS_Close(handle_internal); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ;
	
	return 1;
}





