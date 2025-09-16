/*****************************************************************************\
  Copyright (C) 2010  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.


\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"
#include "xtvhd.h"
#include "TestXtvfs.h"
#include "errsim.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CLUSTER_SIZE (3008*1024)
XDEBUG_DEFINE_FILE("Gc2Test.c", XFS)
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
	static char		buf1[CLUSTER_SIZE + 512]; 				 
	static char		*buf;
	static char		name[16] = "STREAM.STR";

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

static void Check(XI64 free_space, XI64 offset)
{
	xtvfsFile 		handle;
	XTVFSSTATUS		stat;
	XI64			new_ofset;
	XI64  			size;
	XTVFSSpaceInfo 	part_info;

	stat = XTVFS_DiskFreeSpace("A:", &part_info);
	assert(!stat);
	XI64Sub(&size, &part_info.diskfreespace, &free_space);
	assert(XI64Equal(&size, &offset));
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	XI64SetLong(&offset, 0, CLUSTER_SIZE - 512);
	stat = XTVFS_Read(handle,buf, 512);
	assert(stat == 512);
	assert(*buf == 0);
	XI64SetLong(&offset, 0, 6 * CLUSTER_SIZE);
	stat = XTVFS_Seek(handle, &offset, XFS_SEEK_MODE_SET, &new_ofset);
	stat = XTVFS_Read(handle,buf, CLUSTER_SIZE);
	assert(stat == CLUSTER_SIZE);
	assert(*buf == 6);
	stat = XTVFS_Close(handle);
	assert(!stat);
}

static void Gc15(XI64 *pfree_space, XI64 *poffset, XTVFSSTATUS	gcStat)
{
	xtvfsFile 		handle;
	XTVFSSTATUS		stat;
	XI64			cur_offset,	cur_numbytes, total_offset, total_numbytes;
	XI64  			size;
	XTVFSSpaceInfo 	part_info;
	stat = XTVFS_DiskFreeSpace("A:", &part_info);
	assert(!stat);
	*pfree_space = part_info.diskfreespace;
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	stat = XTVFS_GetSize(handle, &size);
	assert(!stat);
	assert(XI64Equal(&size, poffset));
	XI64SetLong(&total_offset, 0, CLUSTER_SIZE);
	XI64SetLong(&total_numbytes, 0, 5 * CLUSTER_SIZE);
	cur_offset 	 = total_offset;
	XI64SetLong(&cur_numbytes, 0, 0);
	stat = XTVFS_FreeRange(handle, &cur_offset, &cur_numbytes, 
							&total_offset, &total_numbytes);
	assert((!gcStat) == (!stat));
	stat = XTVFS_GetSize(handle, &size);
	assert(!stat);
	XI64SetLong(poffset, 0, 2 * CLUSTER_SIZE);
	assert(XI64Equal(&size, poffset));
	assert(!stat);
	stat = XTVFS_Close(handle);
	assert(!stat);
}

/*===========================================================================*/
/*!
  @brief Tests the Garbage Collection System.
  @return Always 1
  @ingroup Garbage_Collection_Tests
*/
/*  1. Create file of 7 clusters[0-6]  
	2. GC  clusters 1,3,5
	3. GC  clusters [1-5]
	4. check */
int Gc2Test(void)
{
	xtvfsFile 		handle;
	XTVFSSTATUS		stat;
	int				i;
	XI64			offset, free_space;
	XI64			cur_offset,	cur_numbytes, total_offset, total_numbytes;
	XDEBUG_DEFINE_FUNC(Gc2Test)

	XDEBUG_WARNING_0(0U, "1. Create file of 7 clusters");
	buf = (char*)((((int)buf1) + 511) & ~511);
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	for( i = 0; i < 7; i++){
		buf[0] = (i);
		stat = XTVFS_Write (handle, buf, CLUSTER_SIZE, 0);
		assert(stat == CLUSTER_SIZE);
	}
	
	stat = XTVFS_Close(handle);
	assert(!stat);
	
	XDEBUG_WARNING_0(0U, "2. GC clusters 1,3,5 ");
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	XI64SetLong(&cur_numbytes, 0, CLUSTER_SIZE);
	total_numbytes = cur_numbytes;
	for( i = 1; i < 7; i += 2){	
		XI64SetLong(&cur_offset, 0, i * CLUSTER_SIZE);
		total_offset = cur_offset;
		stat = XTVFS_FreeRange(handle, &cur_offset, &cur_numbytes, 
								&total_offset, &total_numbytes);
		assert(!stat);
	}
	stat = XTVFS_Close(handle);
	assert(!stat);
	
	XDEBUG_WARNING_0(0U, "3. GC clusters [1-5]");
	XI64SetLong(&offset, 0, 4 * CLUSTER_SIZE);
	Gc15(&free_space, &offset, XTVFS_SUCCEED);
	
	XDEBUG_WARNING_0(0U, " 4. check ");
	Check(free_space, offset);
	
	XDEBUG_WARNING_0(0U, " 5. GC nothing (GCed) ");
	Gc15(&free_space, &offset, XTVFS_E_ARGUMENT);
	
	XDEBUG_WARNING_0(0U, " 6. check after GC nothing (GCed)");
	XI64SetLong(&offset, 0, 0);
	Check(free_space, offset);
	return 1 ; 
}


