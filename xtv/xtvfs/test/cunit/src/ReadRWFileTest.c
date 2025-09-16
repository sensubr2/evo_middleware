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

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("ReadRWFileTest.c", XFS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
/**
 @brief write to a stream file a buffer of 1024 * 3 bytes (this is 1.5 times the 
 		size of a sector).  Check that write succeeds and that file size is correct.
 @return  Always 1
 @ingroup General_Tests
*/
int ReadRWFileTest(void)
/*
  \Description: SetSizeStreamTest : 
   The testing procedure :
   1. Open new stream file 
   2. Write to it.
   3. Set Size not multiple of sector
   3. Close the handle to file. 
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	xtvfsFile 		handle;
	char			name[] = "NAME.STR";
	static int      buf1[2048];             /*buffer size = 128 integers = 512 bytes = 1 sector size*/
	static int      *buf;                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
	unsigned long	i, j, k, low, read_size;
	XI64			size;
	long			high;
	XTVFSFileStatus status;

	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	assert(!stat);

	/*
	\testcase - Precondition 
	Description: alignment
	*/
	i = (int)buf1;
	j = (i + 511) & ~511;
	buf = (int*)j;

	/*
	\testcase - step 0
	Description: write to file
	\trigger XTVFS_Write
	\result Status OK
	*/
	stat = XTVFS_Write (handle,(char *) buf, 4096, 0);
	assert(stat == 4096);

	/*
	\testcase - step 1
	Description: Get the size of file
	\trigger XTVFS_GetSize
	\result Status OK
	*/
	stat = XTVFS_GetSize(handle, &size);
	assert(!stat);
	XI64GetLong(&size, &high, &i);
	if(4096 != i){
		XDBG_Printf("\n i = %d != 4096 !!!!!\n", i);	
		assert(4096 == i);
	}
	
	/*
	\testcase - step 2
	Description: move to start of file and read
	\trigger XTVFS_Seek
	\result Status OK
	*/
	stat = XTVFS_Seek (handle, 0, XFS_SEEK_MODE_SET, 0);
	assert(!stat);
	stat = XTVFS_Read (handle,(char *) buf, 4096);
	assert(stat == 4096);
	stat = XTVFS_stat(name, &status);
	assert(!stat);
	XI64GetLong(&status.st_size, &high, &i);
	assert(4096 == i);

	/*
	\testcase - step 3
	Description: Write to disk in loop and check size
	\trigger XTVFS_Write
	\result Status OK
	*/
	read_size = 1024 * 3;
	j = status.st_blksize * 8 / read_size; 
	for(i = 0, k = 4096 + read_size; i <= j; i++, k += read_size ){
		buf[0] = (int)i;
		stat = XTVFS_Write (handle,(char *) buf, read_size, 0);
		assert(stat == read_size);
		stat = XTVFS_GetSize(handle, &size);
		assert(!stat);
		XI64GetLong(&size, &high, &low);
		if(k != low){
			XDBG_Printf("\n low = %u != k = %u !!!!!\n", low, k);	
			assert(k == low);
		}
	}

	/*
	\testcase - step 4
	Description: move to start of file and read
	\trigger XTVFS_Seek
	\result Status OK
	*/
	XI64SetLong( &size, 0L, k - 2 * read_size);
	stat = XTVFS_Seek (handle, &size, XFS_SEEK_MODE_SET, 0);
	assert(!stat);
	buf[0] = 0;
	stat = XTVFS_Read (handle,(char *) buf, read_size);
	assert(stat == read_size);
	stat = XTVFS_stat(name, &status);
	assert(!stat);
	XI64GetLong(&status.st_size, &high, &i);
	assert((k - read_size) == i);
	assert(buf[0] == j);
	
	/*
	\testcase - step 5
	Description: Close the file
	\trigger XTVFS_Close
	\result Status OK
	*/
	stat = XTVFS_Close(handle);
	assert(!stat);
	XTVFS_Delete(name);
	
	return 1;
}






