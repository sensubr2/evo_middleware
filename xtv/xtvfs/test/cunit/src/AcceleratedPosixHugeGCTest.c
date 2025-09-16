/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: GCTest.c $    $Revision: 8 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:29 $

\*****************************************************************************/

/*!
  feature Xtvfs_tests
  testtopic Garbage_Collection
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include <stdio.h>
#ifdef _MSC_VER 
#include "windows.h"
#endif
/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "UnitTestUtil.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("AcceleratedPosixHugeGCTest.c", XFS)

#define FILES_COUNT  4


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static XI64			    size;
static int              *buf;                  //buffer size = 128 integers = 512 bytes = 1 sector size
static 	XTVFSFileStatus info;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int AcceleratedGCTest(void);
static int GCTestInit(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/*!
  @brief Testing the GC of More then 4 GB.
  @return Always returns 1
  @ingroup Garbage_Collection_Tests
*/
/*---------------------------------------------------------------------------*/
int AcceleratedPosixHugeGCTest(void)
/*!<
  Description: AcceleratedPosixHugeGCTest 
   1. Open new (truncated) stream file named 0.STR 3 times : write, GC and read 
   2. Write  4GB + 2 clusters
   3. LOOP 3 times
   3.1 Cut(using GC)  4GB - 1 cluster, 1 cluster, 1 cluster 
   3.2 Write 1 cluster
   3.3 Read and check the written 
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	unsigned long	i, l, k, clasters_in1gb,write_size;
	int				j, etalon;
	char			name[] = "0.STR";
	xtvfsFile		whandle, rhandle,chandle;
	unsigned long	stream_allocation_unit =0;
	XI64			cur_offset, size, offset;	
	XI64			cur_numbytes;
	XI64			total_offset;
	XI64			total_numbytes;

	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &whandle);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &chandle);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &rhandle);
	XDEBUG_ASSERT(!stat);
	//alignment
	XTVFS_stat(name, &info);
	write_size = info.st_blksize * 4;
	stream_allocation_unit = info.st_blksize >> 9;
	XI64SetLong(&size, 0, info.st_blksize);
	clasters_in1gb = (1 << 21) / stream_allocation_unit ; /* 21 = 30 - 9 */
	buf = XtvfsUnitGetSectorAllignedBuffer();
	/*    2. Write  4GB + 2 clusters */
	for(j = 0; j < (clasters_in1gb + 1); j++){
		buf[0] = j;
			/* write 4 clusters */
		stat = XTVFS_Write (whandle,(char *) buf, write_size, 0);
		assert(stat == write_size);
	}
	XI64SetLong(&offset, 0, clasters_in1gb * write_size);	
	XI64SetLong(&cur_offset, 0, 0);	
	XI64SetLong(&cur_numbytes, 1,	0);	
	total_offset = cur_offset;
	total_numbytes = cur_numbytes;
	stat = XTVFS_Seek(rhandle, &offset, XFS_SEEK_MODE_SET, 0);
	etalon = clasters_in1gb;
	 /*  3. LOOP 3 times */
	for(j = 1; j <= 3; j++){
		/* 3.1 Cut(using GC)  4GB - 1 cluster, 1 cluster, 1 cluster */
		stat = XTVFS_FreeRange(chandle, &cur_offset, &cur_numbytes, &total_offset, &total_numbytes);
		XDEBUG_ASSERT(!stat);
		/* 3.2 Write 1 cluster */
		buf[0] = -j;
		stat = XTVFS_Write (whandle,(char *) buf, info.st_blksize, 0);
		assert(stat == info.st_blksize);
		/* 3.3 Read and check the written  */
		buf[0] = 0;
		stat = XTVFS_Read (rhandle,(char *) buf, info.st_blksize);
		assert(stat == info.st_blksize);
		if(buf[0] != etalon){
			XDBG_Printf("\n buf[0] = %d != etalon = %d !!!!!", buf[0],  etalon);
			assert(buf[0] == etalon);
		}
		etalon = -j;
		if(1 == j){
			stat = XTVFS_Read (rhandle,(char *) buf, 3 * info.st_blksize);
			assert(stat == 3 * info.st_blksize);
		}
		cur_offset = total_numbytes;
		cur_numbytes = size;
		XI64Add( &total_numbytes,  &total_numbytes, &size);
	}
	stat = XTVFS_Close(whandle);
	stat = XTVFS_Close(rhandle);
	stat = XTVFS_Close(chandle);
	XTVFS_Delete(name);
	return 1;
}
