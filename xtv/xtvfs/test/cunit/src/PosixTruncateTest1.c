/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: TruncateTest.c $    $Revision: 8 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:29 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include <stdio.h>

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "xtvhd.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PosixTruncateTest1.c", XFS)

#define OVERHEAD	2

#define LOOPS_COUNT (MAX_EXTENTS_COUNT + OVERHEAD)
#define FILES_COUNT  2


/*===========================================================================*/
/**
 @brief  Testing the Truncate action on a stream file.
 @return  Always 1
 @ingroup General_Tests
*/
int PosixTruncateTest1(void)
{
	XDEBUG_DEFINE_FUNC(PosixTruncateTest1)
	XTVFSSTATUS		stat;
	long			i, j, m;
	char			name[16] = "STR.STR";
	int				ret = 0;
	unsigned long	s_StreamAllocationUnit =0;
	int              buf1[2048];                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
	int              *buf;                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
	xtvfsFile		handle;
	XI64			numbytes, x512, max_offset;
	XTVFSFileStatus info;

    XDEBUG_LOW_REPORT_0(0U, " : PosixTruncateTest1 started ");
	/* Precondition: Alignment the buffers	*/
	XI64SetLong(&x512, 0, 512);
/*alignment*/
	i = (int)buf1;
	j = (i + 511) & ~511;
	buf = (int*)j;
	memset(buf, 0, 4096);
/* Step 0: Write cluster + 8 sectors with specific values */
	stat = XTVFS_Open(name, XFS_MODE_WR_ONLY | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	XTVFS_stat(name, &info);
	s_StreamAllocationUnit = info.st_blksize >> 9;
	/* initial write */
	/* Write cluster + 8 sectors with specific values */
	for(m = 0; m <= s_StreamAllocationUnit; m+=8){
		for( i = 0; i < 8; i++){
			buf[i * 128] = m + i ;
		}
		stat = XTVFS_Write(handle, (char *)buf, 4096, 0);
		XDEBUG_ASSERT(4096 == stat);
	}
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);


	XI64SetLong(&numbytes, 0, info.st_blksize + 512);
	for (j = 1; j > -2; j--){  
		/* Step 1:  Truncate till 1 cluster		*/		
		stat = XTVFS_Open(name, XFS_MODE_WR_ONLY | XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_SetMaxOffset (handle, &numbytes);	
		assert(!stat);
		stat = XTVFS_GetMaxOffset (handle, &max_offset);	
		assert(!stat && XI64Equal(&numbytes, &max_offset));
		stat = XTVFS_Close(handle);
		XDEBUG_ASSERT(!stat);

		/* Step 2: Append 8 sectors to the file with different values	*/
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_APPEND | XFS_MODE_VFS, 0, &handle);
		XDEBUG_ASSERT(!stat);
		for( i = 0; i < 8; i++){
			buf[i * 128] = j - i - 2 ;
		}
		m = XTVFS_Write(handle, (char *) buf , 4096, 0);
		if( m < 4096){/* on cluster size boundary possibly need 2 writes */
			stat = XTVFS_Write(handle, ((char *) buf) + m, 4096 - m, 0);
			XDEBUG_ASSERT(4096 == (stat + m));
		}
		stat = XTVFS_Close(handle);
		XDEBUG_ASSERT(!stat);

		/* Step 3: Read and check file content for offsets before and at 3 cluster size		*/
		stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &handle);
		XDEBUG_ASSERT(!stat);
		buf[0] = buf[1] = buf[2] = 0;
		XI64Sub(&numbytes, &numbytes, &x512);
		stat = XTVFS_Seek (handle, &numbytes, XFS_SEEK_MODE_SET, 0);
		XDEBUG_ASSERT(!stat);
		stat = XTVFS_Read (handle,(char *) buf, 512); /* result is not defined. check only no exception */
		XDEBUG_ASSERT(512 == stat);
		assert(buf[0] == (s_StreamAllocationUnit + j - 1));
		for( i = 0; i < 8; i++){
			buf[i * 128] = 0 ;
		}
		stat = XTVFS_Read (handle,(char *) buf, 4096); /* result is not defined. check only no exception */
		XDEBUG_ASSERT(4096 == stat);
		for( i = 0; i < 8; i++){
			if(buf[i * 128] != j - i - 2){
				XDEBUG_ERROR_4(0U, " PosixTruncateTest1 i = %ld, j = %ld, buf[i * 128] = %d != j - i - 2 = %d ", i, j, buf[i * 128], j - i - 2);
				assert(buf[i * 128] == j - i - 2) ;
			}
		}
		stat = XTVFS_Close(handle);

		/* Step 4: Return to step 1 for X times	*/
	}
	XDEBUG_LOW_REPORT_0(0U, " PosixTruncateTest1 finished ");

	return 1;
}

