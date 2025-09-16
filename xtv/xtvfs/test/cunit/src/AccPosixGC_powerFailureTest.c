/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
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
XDEBUG_DEFINE_FILE("AccPosixGC_powerFailureTest.c", XFS)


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
static	xtvfsFile		chandle;
static	char			name[] = "0.STR";
static	unsigned long	write_size;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/
/* GC clustersCount starting startCluster */
static void Gc2(int startCluster, int clustersCount, int startClusterTotal, int clustersCountTotal)
{
	XTVFSSTATUS		stat;
	XI64			cur_numbytes, cur_offset;
	XI64			total_offset;
	XI64			total_numbytes;
 
	XI64SetLong(&cur_offset, 0, (startCluster - 1) * info.st_blksize);
	XI64SetLong(&cur_numbytes, 0, clustersCount * info.st_blksize);
	XI64SetLong(&total_offset, 0, (startClusterTotal - 1) * info.st_blksize);
	XI64SetLong(&total_numbytes, 0, clustersCountTotal * info.st_blksize);
	printf("Gc2: first free range \n");
	stat = XTVFS_FreeRange(chandle, &cur_offset, &cur_numbytes, &total_offset, &total_numbytes);
	if(stat){
		printf("stat = 0x%x != 0 !!!!!\n", stat);
		XDEBUG_ASSERT(!stat);
	}
	printf("Gc2: second free range \n");
	stat = XTVFS_FreeRange(chandle, &cur_offset, &cur_numbytes, &total_offset, &total_numbytes);
	if(!stat){
		printf("stat = 0x%x !!!!!\n", stat);
	XDEBUG_ASSERT(stat);
	}

}

/* Read and check the beginning of the cluster number clusterNumber (numbering starts from 1)*/
static void ReadCheck(int clusterNumber, int checkValue)
{
	XTVFSSTATUS		stat;
	xtvfsFile		rhandle;
	XI64			offset;	
	stat = XTVFS_Open(name, XFS_MODE_RD_ONLY | XFS_MODE_VFS , 0, &rhandle);
	XDEBUG_ASSERT(!stat);
	XI64SetLong(&offset, 0, (clusterNumber - 1) * info.st_blksize);
	stat = XTVFS_Seek(rhandle, &offset, XFS_SEEK_MODE_SET, 0);
	buf[0] = -1;
	stat = XTVFS_Read (rhandle,(char *) buf, 512);
	assert(stat == 512);
	if(buf[0] != checkValue){
		printf("\n ReadCheck: buf[0] = %d!= checkValue = %d\n ", buf[0], checkValue );
	assert(buf[0] == checkValue);
	}
	stat = XTVFS_Close(rhandle);
}
/* Append 4 clusters with values value, value+1, value+2 and value+3 at the beginning of each cluster */
static void Append( int value)
{
	XTVFSSTATUS		stat;
	xtvfsFile		whandle;
	int				i;
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_APPEND | XFS_MODE_VFS, 0, &whandle);
	XDEBUG_ASSERT(!stat);
	for(i = 0; i < 4; i++){
		buf[i * info.st_blksize / sizeof(int)] = i + value;
	}
	buf[info.st_blksize / sizeof(int)] = value + 1;
	stat = XTVFS_Write (whandle,(char *) buf, write_size, 0);
	assert(stat == write_size);
	stat = XTVFS_Close(whandle);
}
/*! 
  @brief Testing the GC in scenarios, possible after power cut.
  @return  Always 1
  @ingroup Garbage_Collection_Tests
*/
/*---------------------------------------------------------------------------*/
int AcceleratedPosixGC_powerFailureTest(void)
/*!<
  \Description: GCTestInit : Initialize the test :
   1. Open new (truncated) stream file named 0.STR 2 times : write, GC  
   2. Write  4 clusters
   3. 2 times GC 2nd cluster
   4. Read and check the beginning of the 3rd cluster
   5. 2 times GC 1st cluster
   6. Read and check the beginning of the 3rd cluster
   6.5. Read and check the beginning of the 4rd cluster
   7. 2 times GC 4th and 5th  clusters
   7.5. truncate 1 cluster
   8. Append 4 clusters
   9. truncate 1 cluster
   10. Read and check the beginning of the 4th cluster 
   11. 2 times GC 6th and 7th  clusters 
   11.5. truncate 1 cluster
   11.7  GC 5, 6th and 7th  clusters
   12. Append 4 clusters
   13. Read and check the beginning of the 6th cluster 

  \Parameters: None.
  \Returns: Always 1., in NWNP - 0 on memory allocation failure
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS		stat;
	unsigned long	i, clasters_in1gb;
	xtvfsFile		whandle;
	unsigned long	stream_allocation_unit =0;
	XI64			size, offset;	

	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &whandle);
	XDEBUG_ASSERT(!stat);
	
	stat = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &chandle);
	XDEBUG_ASSERT(!stat);
	//alignment
	XTVFS_stat(name, &info);
	write_size = info.st_blksize * 4;
	stream_allocation_unit = info.st_blksize >> 9;
	XI64SetLong(&size, 0, info.st_blksize);
	clasters_in1gb = (1 << 21) / stream_allocation_unit ; /* 21 = 30 - 9 */
	buf = XtvfsUnitGetSectorAllignedBuffer();
	for(i = 0; i < 4; i++){
		buf[i * info.st_blksize / sizeof(int)] = i;
	}
	/*    2. Write  4 clusters */
	stat = XTVFS_Write (whandle,(char *) buf, write_size, 0);	/* 1,2,3,4 */
	assert(stat == write_size);
	stat = XTVFS_Close(whandle);
	printf("AcceleratedPosixGC_powerFailureTest: 2 times GC 2nd cluster \n");								/* 1,x,3,4 */ 
	Gc2(2, 1, 2, 1);
	/* 4. Read and check the beginning of the 3rd cluster */
	ReadCheck(3, 2);
	printf(" 5. 2 times GC 1st cluster \n");
	Gc2(1, 1, 1, 2);											/* x,x,3,4 */
	/* 6. Read and check the beginning of the 3rd cluster */
	ReadCheck(3, 2);
	/* 6.5. Read and check the beginning of the 4rd cluster */
	ReadCheck(4, 3);
	printf(" 7. 2 times GC 4th and 5th  clusters \n");
//	Gc2(4, 1, 4, 1);											/* x,x,3,x */
	Gc2(4, 2, 4, 2);
	/* 7.5. truncate 1 cluster */
	XI64SetLong(&offset, 0, 3 * info.st_blksize);
	stat = XTVFS_SetMaxOffset(chandle, &offset);				/* x,x,3 */
	/* 8. Append 4 clusters */
	Append(4);													/* x,x,3,5,6,7,8 */
	/* 10. Read and check the beginning of the 4rd cluster */
	ReadCheck(4, 4);
	/* 9. truncate 1 cluster */
	XI64SetLong(&offset, 0, 6 * info.st_blksize);
	stat = XTVFS_SetMaxOffset(chandle, &offset);				/* x,x,3,5,6,7 */
	/* 10. Read and check the beginning of the 4rd cluster */
	ReadCheck(4, 4);
	/* 11. 2 times GC 6th and 7th  clusters */
//	Gc2(6, 1, 6, 1);											/* x,x,3,5,6,x */
	Gc2(6, 2, 6, 2);											/* x,x,3,5,6,x */
	/* 11.5. truncate 1 cluster */
	XI64SetLong(&offset, 0, 5 * info.st_blksize);
	stat = XTVFS_SetMaxOffset(chandle, &offset);				/* x,x,3,5,6 */
 	/* 11.7  GC 5, 6th and 7th  clusters */
	Gc2(5, 1, 5, 3);											/* x,x,3,5,x,x */
  /* 12. Append 4 clusters */
	Append(8);													/* x,x,3,5,x,9,10,11,12 */
   /* 13. Read and check the beginning of the 6th cluster */
	ReadCheck(6, 8);
	stat = XTVFS_Close(chandle);
	XTVFS_Delete(name);
	return 1;
}
