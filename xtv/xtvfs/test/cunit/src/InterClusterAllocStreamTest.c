/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <assert.h>
#ifdef _MSC_VER 
#include "windows.h"
#endif

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"
#include "UnitTestUtil.h"

/*---------------------------------------------------------------------------*/
/**
 @brief  Check XTVFS_GetContiguousAllocatedBlocks after XTVFS_GetFreeContiguousBlocks
 		 on stream files. Not for Fusion.  failed pre-3TB project so 
 		 no in use.
 @return  Always 1
 @ingroup General_Tests
*/
int InterClusterAllocStreamTest(void)
/*  The testing procedure :
   1. Open new stream file 
   2. Write 1 sector.
   2. Write 1 sector.
   3. check max offset
   3. Close the handle to file. 
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	xtvfsFile 		handle;
	char			name[] = "NAME.STR";
	XI64			size, xnumbytes;
	XTVFSFileStatus info;
	LBA				lba, lba1;
	int             *buf;                  
	unsigned long	i, j;
	XI64			offset, numbytes;
	XTVFSDMACB		pdmacompletecb;

	pdmacompletecb = (XTVFSDMACB)&lba;
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
	XTVFS_stat(name, &info);
	XI64SetLong(&numbytes, 0, info.st_blksize);
	XI64SetLong(&xnumbytes, 0, 2 * info.st_blksize);
	offset = numbytes;
#if 0
	buf = XtvfsUnitGetSectorAllignedBuffer();
	stat = XTVFS_Write (handle,(char *) buf, 512, 0);
	assert(stat == 512);
	stat = XTVFS_Close(handle);
	assert(!stat);
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_APPEND | XFS_MODE_VFS, 0, &handle);
	assert(!stat);
#else
	stat = XTVFS_GetFreeContiguousBlocks(handle, &xnumbytes, &lba, pdmacompletecb);
	assert(!stat);
	XI64SetLong(&size, 0, 512);
//	stat = XTVFS_SetSize(handle, &size);
	stat = XTVFS_SetMaxOffset(handle, &size);
#endif
	stat = XTVFS_GetFreeContiguousBlocks(handle, &xnumbytes, &lba, pdmacompletecb);
//	stat = XTVFS_Write (handle,(char *) buf, 512, 0);
	XI64SetLong(&offset, 0, 512);
	stat = XTVFS_GetContiguousAllocatedBlocks(handle, &offset, &numbytes, &lba1, pdmacompletecb);
	assert(!stat);
	XI64SetLong(&offset, 0, info.st_blksize);
	stat = XTVFS_GetContiguousAllocatedBlocks(handle, &offset, &numbytes, &lba, pdmacompletecb);
	assert(stat || (lba != lba1));
	stat = XTVFS_Close(handle);
	assert(!stat);
	XTVFS_Delete(name);
	return 1;
}






