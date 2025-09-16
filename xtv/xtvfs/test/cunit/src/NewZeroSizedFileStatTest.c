/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: A test for the creation of a new file stat

  ===========================================================================
  VSS file:    $Workfile: NewZeroSizedFileStatTest$    $Revision: 1 $
  VSS last change:    $Author: edinur $    $Date: 9/11/2008 17:42 $    
  
  \*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <assert.h>
#include <string.h>

/* project include files */

#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "xtvdisk.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("NewZeroSizedFileStatTest.c", XFS)

#define TWO_CLUSTERS_SIZE_IN_BYTES 3080192
/*****************************************************************************\
  \Variables
\*****************************************************************************/
	
static char s_buf[TWO_CLUSTERS_SIZE_IN_BYTES+511] ;




/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/


/*===========================================================================*/
/**
 @brief  Check the XTVFS_stat() function on new stream file, and after write to file.
 		validate that the size reported is correct.
 @return  Always 1
 @ingroup General_Tests
*/
int ZeroSizedStreamFileStatTest(void)
/*
  \Description: Tests the case of wrong size of newly created stream file.
\*---------------------------------------------------------------------------*/
{

	XTVFSSTATUS stat ; 
	xtvfsFile handle ; 
	XTVFSFileStatus info ; 
	long high;
	unsigned long low ; 
	int bytesWritten ; 
	int idx ; 
	char *aligned_buf = 0;

	/* Step 1: Create file and check stat */
	stat = XTVFS_Open("REC.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_stat("REC.STR", &info);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	XI64GetLong(&info.st_size,&high,&low) ; 
	CU_ASSERT(0 == high) ; 
	CU_ASSERT(0 == low) ; 

	aligned_buf = (((int)s_buf+511)/512)*512;
	
	/* Step 2: Check that XTVFS_WriteEx does not fail on the created file. */
	stat = XTVFS_Open("REC.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	
	stat = XTVFS_WriteEx(handle, aligned_buf, TWO_CLUSTERS_SIZE_IN_BYTES, &bytesWritten) ; 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_stat("REC.STR", &info);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	XI64GetLong(&info.st_size,&high,&low) ; 
	CU_ASSERT(0 == high) ; 
	CU_ASSERT(TWO_CLUSTERS_SIZE_IN_BYTES == low) ; 

	/* Step 2: Check that XTVFS_WriteEx does not fail on a new created file,
			 to validate that XTVFS_stat after XTVFS_Open, XTVFS_Close has no
			 influence on the extent file. */

	stat = XTVFS_Open("RECA.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Open("RECA.STR", XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS, 0, &handle);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	
	stat = XTVFS_WriteEx(handle, aligned_buf, TWO_CLUSTERS_SIZE_IN_BYTES, &bytesWritten) ; 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	stat = XTVFS_stat("RECA.STR", &info);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 

	XI64GetLong(&info.st_size,&high,&low) ; 
	CU_ASSERT(0 == high) ; 
	CU_ASSERT(TWO_CLUSTERS_SIZE_IN_BYTES == low) ; 
	return 1 ; 

}


