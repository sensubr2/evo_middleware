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
#ifdef _MSC_VER 
#include "windows.h"
#endif

/* project include files */
#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("gctruncatewritetest.c", XFS)


/*****************************************************************************\
  \Variables
\*****************************************************************************/
#ifdef _MSC_VER
static int              buf1[1];                  /*in't use*/
#else
static int              buf1[3009 * 512];                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
/*static int              buf1[6160384+512];                  buffer size = 128 integers = 512 bytes = 1 sector size*/
#endif
static int	s_magic = -1;
static int  *buf;                  
static xtvfsFile 	handlew, handler, handlef;
static XTVFSFileStatus info;
static char			name[] = "NAME.STR";

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*---------------------------------------------------------------------------*/
static int Read(void)
{
	XI64	curOffset, totalOffset;
	XDEBUG_DEFINE_FUNC(Read)
	XTVFSSTATUS		stat;

	XI64SetLong(&curOffset, 0, info.st_blksize);
	stat = XTVFS_Seek(handler, &curOffset, XFS_SEEK_MODE_SET, &totalOffset);
	assert(!stat);
	buf[0] = -1;
	stat = XTVFS_Read(handler,(char *) buf, 512);
	assert(512 == stat);
	assert(s_magic == buf[0]);
	return (512 == stat) && (s_magic == buf[0]);
}

static int Free(int nclusters)
{
	XI64			curOffset, curNumbytes, totalOffset, totalNumbytes;
	XDEBUG_DEFINE_FUNC(Free)
	XTVFSSTATUS		stat;
	XI64SetLong(&curOffset, 0, info.st_blksize);
	XI64SetLong(&curNumbytes, 0, info.st_blksize * nclusters);
	totalOffset = curOffset;
	totalNumbytes = curNumbytes;
	stat = XTVFS_FreeRange(handlef, &curOffset, &curNumbytes, &totalOffset, &totalNumbytes);
	assert(!stat);
	XTVFS_SetMaxOffset(handlef, &curOffset);
	assert(!stat);
	return !stat;
}
static int Write(int nclusters)
{
	int i;
	XDEBUG_DEFINE_FUNC(Write)
	XTVFSSTATUS		stat;
	buf[0] = s_magic;
	for(i = 0; i <= nclusters; i++){
		stat = XTVFS_Write (handlew,(char *) buf, info.st_blksize, 0);
		buf[0]++;
		if(stat != info.st_blksize){
			XDEBUG_ERROR_2(0U, " GcTruncateWriteTest: stat = %d != info.st_blksize = %d ",
				stat, info.st_blksize);
			assert(stat == info.st_blksize);
				return 0;
		}
	}
	return 1;
}

static int Write1Free1Read1(int maxNclusters)
{
	int nclusters, ret;
	XDEBUG_DEFINE_FUNC(Write1Free1Read1)
	XTVFSSTATUS		stat;
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handlew);
	stat = XTVFS_Write (handlew,(char *) buf, info.st_blksize, 0);
	stat = XTVFS_Write (handlew,(char *) buf, info.st_blksize, 0);
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &handler);
	assert(!stat);
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS, 0, &handlef);
	assert(!stat);
	stat = XTVFS_Write (handlew,(char *) buf, info.st_blksize, 0);
	for(nclusters = 1; nclusters < maxNclusters; nclusters++){
		ret = Free(nclusters);
		if(!ret)break;
		ret = Write(nclusters);
		if(!ret)break;
		ret = Read();
		if(!ret)break;
		s_magic += nclusters;
	}
	assert(ret);
	stat = XTVFS_Close(handlew);
	assert(!stat);
	stat = XTVFS_Close(handler);
	assert(!stat);
	stat = XTVFS_Close(handlef);
	assert(!stat);
	return ret;
}

static int Write1FreeNRead1(int maxNclusters)
{
	int nclusters, ret;
	XDEBUG_DEFINE_FUNC(Write1FreeNRead1)
	XTVFSSTATUS		stat;
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handlew);
	stat = XTVFS_Write (handlew,(char *) buf, info.st_blksize, 0);
	stat = XTVFS_Write (handlew,(char *) buf, info.st_blksize, 0);
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &handler);
	assert(!stat);
	for(nclusters = 1; nclusters < maxNclusters; nclusters++){
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS, 0, &handlef);
		assert(!stat);
		ret = Free(nclusters);
		if(!ret)break;
		stat = XTVFS_Close(handlef);
		assert(!stat);
		ret = Write(nclusters);
		if(!ret)break;
		ret = Read();
		if(!ret)break;
		s_magic += nclusters;
	}
	assert(ret);
	stat = XTVFS_Close(handlew);
	assert(!stat);
	stat = XTVFS_Close(handler);
	assert(!stat);
	return ret;
}

static int WriteNFreeNRead1(int maxNclusters)
{
	int nclusters, ret;
	XDEBUG_DEFINE_FUNC(WriteNFreeNRead1)
	XTVFSSTATUS		stat;
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handlew);
	stat = XTVFS_Write (handlew,(char *) buf, info.st_blksize, 0);
	stat = XTVFS_Write (handlew,(char *) buf, info.st_blksize, 0);
	stat = XTVFS_Close(handlew);
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &handler);
	assert(!stat);
	for(nclusters = 1; nclusters < maxNclusters; nclusters++){
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS, 0, &handlef);
		assert(!stat);
		ret = Free(nclusters);
		if(!ret)break;
		stat = XTVFS_Close(handlef);
		assert(!stat);
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS | XFS_MODE_APPEND, 0, &handlew);
		assert(!stat);
		ret = Write(nclusters);
		assert(ret);
		stat = XTVFS_Close(handlew);
		if(!ret)break;
		ret = Read();
		if(!ret)break;
		s_magic += nclusters;
	}
	assert(!stat);
	stat = XTVFS_Close(handler);
	assert(!stat);
	return ret;
}

static int WriteNFreeNReadN(int maxNclusters)
{
	int nclusters, ret;
	XDEBUG_DEFINE_FUNC(WriteNFreeNReadN)
	XTVFSSTATUS		stat;
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handlew);
	stat = XTVFS_Write (handlew,(char *) buf, info.st_blksize, 0);
	stat = XTVFS_Write (handlew,(char *) buf, info.st_blksize, 0);
	stat = XTVFS_Close(handlew);
	for(nclusters = 1; nclusters < maxNclusters; nclusters++){
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS, 0, &handlef);
		assert(!stat);
		ret = Free(nclusters);
		if(!ret)break;
		stat = XTVFS_Close(handlef);
		assert(!stat);
		stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS | XFS_MODE_APPEND, 0, &handlew);
		assert(!stat);
		ret = Write(nclusters);
		assert(ret);
		stat = XTVFS_Close(handlew);
		if(!ret)break;
		stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &handler);
		assert(!stat);
		ret = Read();
		stat = XTVFS_Close(handler);
		assert(!stat);
		if(!ret)break;
		s_magic += nclusters;
	}
	assert(!stat);
	return ret;
}
/*!
  @brief Test garbage collection. Various scenarios of write to a file, call
         XTVFS_FreeRange, then read from the file.
  @return Always 1
  @ingroup Garbage_Collection_Tests
*/

int GcTruncateWriteTest(void)
/*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GcTruncateWriteTest)
	XTVFSSTATUS		stat;
	int				numbytes, ret;
	const int		maxNclusters = 4;


	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handlew);
	assert(!stat);
	XTVFS_stat(name, &info);
	numbytes = info.st_blksize;
	stat = XTVFS_Close(handlew);
	assert(!stat);

#ifdef _MSC_VER
	buf = VirtualAlloc( NULL, numbytes, MEM_COMMIT, PAGE_READWRITE);
	if(!buf){
		XDEBUG_ASSERT((int)buf);
		return 0;
	}
#else
	{
		unsigned long	i, j;
		i = (int)buf1;
		j = (i + 511) & ~511;
		buf = (int*)j;
	}
#endif


	ret = WriteNFreeNRead1(maxNclusters);
	assert(ret);

	ret = WriteNFreeNReadN(maxNclusters);
	assert(ret);
	XTVFS_Delete(name);

	return 1;
}

