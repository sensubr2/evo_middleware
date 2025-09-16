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

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("StreamTest0.c", XFS)


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int StreamFileTest1(char* fileName);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/* Checking the creation and openning of empty stream file */
int StreamTest(char FILENAME[])
{
    XTVFSSTATUS			stat;
	xtvfsFile 			handle;

	XDBG_Printf("\nXTVFS_TestApp : StreamTest0 started, FILENAME = %s", FILENAME);

	stat = StreamFileTest1(FILENAME);
	stat = XTVFS_Open(FILENAME, XFS_MODE_RDWR | XFS_MODE_APPEND | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	stat = XTVFS_Close(handle);
	assert(!stat);
	stat = XTVFS_Open(FILENAME, XFS_MODE_WR_ONLY | XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
	assert(!stat);
	stat = XTVFS_Close(handle);
	assert(!stat);
	XTVFS_Delete(FILENAME);

	XDBG_Printf("\nXTVFS_TestApp : StreamFileTest finished ");

	return (!stat);
}

/**
 @brief  Test the creation and openning of empty stream file.
 @return  Always 1
 @ingroup General_Tests
*/
int StreamTest0(void)
{
    XTVFSSTATUS			stat;
	char				FILENAME[]=	"DIR\\Name.STR";

	XDBG_Printf("\nXTVFS_TestApp : StreamTest0 started ");
	XTVFS_MkDir("DIR");

	stat = StreamTest(FILENAME);
	XTVFS_RmDir("DIR");
	XDBG_Printf("\nXTVFS_TestApp : StreamTest0 finished ");

	return (stat);
}

