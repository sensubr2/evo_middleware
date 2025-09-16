/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: StreamIOTest.c $    $Revision: 13 $
  VSS last change:    $Author: Szak $    $Date: 1/07/04 17:42 $    $Modtime: 1/07/04 17:27 $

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
#include "xtvhd.h"
#include "TestXtvfs.h"
#include "xporting.h"

#ifdef FUSION

#define xoff_t loff_t
#include "xtvfs_ioctl.h"
#include <sys/ioctl.h>
#endif
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PosixStreamWrite2GbTest.c", XFS)


#define MAX_STREAM_NUM 3

#define outerCount  10
#define innerCount  3

#define BUFFER_SIZE 2048
#define BUFFER_SIZE2 (BUFFER_SIZE * 2)
#define MASK         (BUFFER_SIZE2 - 1)

/*#define XDEBUG_ASSERT assert*/
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int           buf1[770048 + BUFFER_SIZE];                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
static int           *buf;                  /*buffer size = 128 integers = 512 bytes = 1 sector size*/
static XI64          s_diskfreespace, s_diskfreespace0;
static unsigned long s_StreamAllocationUnit =0;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int PosixStreamWriteTest(int fileSizeLg2);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/**
 @brief  Test writing 2 GB of data to a stream file.
 @return  Always 1
 @ingroup General_Tests
*/
int PosixStreamWrite2GbTest (void)
{
	return PosixStreamWriteTest(31);
}
/**
 @brief  Test writing 4 MB of data to a stream file.
 @return  Always 1
 @ingroup General_Tests
*/
int PosixStreamWrite4MbTest(void)
{
	return PosixStreamWriteTest(22);
}



static int PosixStreamWriteTest(int fileSizeLg2)
{
	XDEBUG_DEFINE_FUNC(PosixStreamWriteTest)
	XTVFSSTATUS		stat;
	int				i, j,  res = 1;
	char			fileName[80] = "A.STR";
	XTVFSFileStatus info;
	xtvfsFile		handle;  
	XI64			xsize;
	unsigned long	offset, write_size, file_size_sectors, sector_offset, sectors2write, size, file_size, file_size_clusters;
	XTVFSSpaceInfo	diskInfo;
	XI64			freespace0, freespace1;
	long			high, delta;

	XDEBUG_LOW_REPORT_0(0U, "PosixStreamWrite2GbTest started ");
	
	i = (int)buf1;
	j = (i + MASK) & ~MASK;
	buf = (int*)j;

	stat = XTVFS_Delete(fileName);

	stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace("A:", &diskInfo);	
	freespace0 = diskInfo.diskfreespace;
	
	stat = XTVFS_Open(fileName, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);

	file_size_sectors = 1 << (fileSizeLg2 - 9);
	stat = XTVFS_stat(fileName, &info);
	XDEBUG_ASSERT(!stat);
#ifdef FUSION
	ioctl((int)handle, XTVFS_IOCTL_CLUSTER_SIZE, &s_StreamAllocationUnit);
	write_size = s_StreamAllocationUnit;
	s_StreamAllocationUnit = s_StreamAllocationUnit >> 9;
	sectors2write = s_StreamAllocationUnit;
#else
	write_size = info.st_blksize / 2;
	s_StreamAllocationUnit = info.st_blksize >> 9;
	sectors2write = s_StreamAllocationUnit / 2;
#endif
	file_size_clusters = (file_size_sectors + s_StreamAllocationUnit - 1) / s_StreamAllocationUnit;
	if(file_size_clusters % 2){
		file_size_sectors += s_StreamAllocationUnit;
		XDEBUG_WARNING_1(0U, "PosixStreamWriteTest: increase file size to %lu sectors, to make it even clusters \n ", file_size_sectors );
	}

	for(sector_offset = 0, *buf = 0; sector_offset < file_size_sectors; 
			(*buf)++, sector_offset += sectors2write){
		stat = XTVFS_Write (handle,(char *) buf, write_size, 0);
		XDEBUG_ASSERT(stat == write_size);
	}
	
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);

	i = (file_size_sectors + sectors2write - 1) / sectors2write;
	if(i != *buf){
		XDEBUG_ERROR_2(0U, "PosixStreamWriteTest: i = %d!= *buf = %d !!!!! \n ",  i, *buf);
		res = 0;
		XDEBUG_ASSERT(i == *buf);
	}
	i--;

	stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace("A:", &diskInfo);	
	freespace1 = diskInfo.diskfreespace;
	XI64Sub(&xsize, &freespace0, &freespace1);
	XI64GetLong(&xsize, &high, &size);
	file_size = file_size_sectors << 9;
	delta = (long)size - file_size;
	if((delta < 0) || (delta > 2* info.st_blksize)){
		XDEBUG_ERROR_4(0U, "PosixStreamWriteTest: size = %lu - file_size = %lu = delta = %ld, freespace1 = %s!!!!! \n ",
			size, file_size, delta, XI64ToChar(&freespace1));
		XDEBUG_ERROR_1(0U, "PosixStreamWriteTest: freespace0 = %s!!!!! \n ", XI64ToChar(&freespace0));
		XDEBUG_ASSERT(size == file_size);
	}
	
	*buf = 0;
	stat = XTVFS_Open(fileName, XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &handle);
	XDEBUG_ASSERT(!stat);
	offset = (((file_size - 1) / write_size ) * write_size);
	XI64SetLong(&xsize, 0, offset);
	XTVFS_Seek(handle, &xsize, XFS_SEEK_MODE_SET, 0);
	stat = XTVFS_Read (handle,(char *) buf, BUFFER_SIZE2);
	XDEBUG_ASSERT(stat == BUFFER_SIZE2);
	if(i != *buf){
		XDEBUG_ERROR_2(0U, "PosixStreamWrite2GbTest: i = %d!= *buf = %d !!!!! \n ",  i, *buf);
		res = 0;
		XDEBUG_ASSERT(i == *buf);
	}
	
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);
	
	stat = XTVFS_Delete(fileName);
	XDEBUG_ASSERT(!stat);
	
	stat = XITS_WaitFreeSpaceCompletionAndGetFreeSpace("A:", &diskInfo);	
	if(!XI64Equal(&freespace0, &diskInfo.diskfreespace)){
		XDEBUG_ERROR_1(0U, "PosixStreamWriteTest: freespace0 = %s != diskInfo.diskfreespace, !!!!! \n ",
			XI64ToChar(&freespace0));
		XDEBUG_ERROR_1(0U, "PosixStreamWriteTest: diskInfo.diskfreespace = %s!!!!! \n ", XI64ToChar(&diskInfo.diskfreespace));
		XDEBUG_ASSERT(XI64Equal(&freespace0, &diskInfo.diskfreespace));
	}
	return res;
}

