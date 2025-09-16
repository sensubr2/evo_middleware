/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  File: CommonTestAux.c
  Module: XTVFS testing - All environments
  Description: functions used by various tests, some related to Bad Sector or Fragmentation:

	  XITS_WaitFreeSpaceCompletionAndGetFreeSpace
	  XITS_FillFragPartition
	  
	  	XITS_CreateBadSector
	  	XITS_ReadVerifyBadSector
	  	XITS_GetStart
	NOTE: last 3 functions above are not currently available for Fusion.
       
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <assert.h>
#include <stdlib.h>
#include "test_auxiliaries.h"
#include "CUnit.h"
#include "xtvfstest.h"
#include "TestXtvfs.h"
#include "UnitTestUtil.h"
#include "xi64api.h"
#include "xtvfs_xdebug.h"
#include "../../test_support/xtvfs_internal_test_support.h"

extern void WaitAceleratedDeletionTask(void);

/*****************************************************************************\
\Definitions
\*****************************************************************************/
#define ONE_CLUSTER (3008 * 512)
#define TWO_CLUSTERS (ONE_CLUSTER * 2)
#define THREE_CLUSTERS (ONE_CLUSTER * 3)
#define QUEUE_SIZE		200

XDEBUG_DEFINE_FILE("CommonTestAux.c",XFS)
static int       *s_buf;


int WaitFreeSpaceTaskEndByHandle(xtvfsFile handle);


/*****************************************************************************\
  \Static Functions Declarations
\*****************************************************************************/
static void calculateChunkSizeAndCount(XI64 *pLastOffset, 
									   XI64 *pStartOffset,
									   int percentFilledInFragPart, 
									   unsigned long *pChunksCount, 
									   int *pChunkSizeInClusters);

static void GenerateOrderToDelete(unsigned long size, ALLOCATION_ORDER allocOrder);

static void calculateCurrOffset(int percentFilledInFragPart,
								  int bufIndex,
								  int chunkSizeInClusters,
								  XI64 *pStartOffset,
								  XI64 *pCurOffset) ;

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/



XTVFSSTATUS XITS_WaitFreeSpaceCompletionAndGetFreeSpace(char* PpartStr, XTVFSSpaceInfo *ppartInfo )
{
	int res;

	res = WaitFreeSpaceTaskEnd(PpartStr);
	assert(res == 1);

	return XTVFS_DiskFreeSpace(PpartStr, ppartInfo);
}

static XTVFSSTATUS XtvfsFillStreamPartition(xtvfsFile handle, XI64* offset, XI64* last_offset)
{
	XI64 sector, res_offset;
	int  bytesWritten;
	XTVFSSTATUS status;
	XDEBUG_DEFINE_FUNC(XtvfsFillStreamPartition);
	XDBG_Printf("Filling XTVFS partition\n"); 
	XI64SetLong(&sector, 0, 512);
	XI64Sub(offset, offset, &sector);
	status = XTVFS_Seek(handle, offset, XFS_SEEK_MODE_END, &res_offset); 
	if(status == XTVFS_SUCCEED){
		bytesWritten = XTVFS_Write(handle, (char*)s_buf, 512, 0);
		if(512 == bytesWritten){
			XI64Add(last_offset, &res_offset, &sector);
		} else {
			CU_ASSERT(512 == bytesWritten); 
			XDBG_Printf("ERR! XTVFS_Write failed with bytesWritten=%d. Set status to XTVFS_ERROR\n", bytesWritten);
			status=XTVFS_ERROR;
		}
	}
	 else {	 	
		CU_ASSERT(XTVFS_SUCCEED == status); 
		XDBG_Printf("ERR! XTVFS_Seek failed with status=0x%x. Set status to XTVFS_ERROR\n", status);
		status=XTVFS_ERROR;
	}
	return status;
}

static XTVFSSTATUS XfsFillStreamPartition(xtvfsFile handle, XI64* offset, XI64* last_offset)
{
	XI64       zero, xnum_clusters;
	const int  four_clusters = TWO_CLUSTERS + TWO_CLUSTERS;
	int        bytes_written = four_clusters;
	XLONG		high;
	XULONG		num_clusters, i, num_chunks;
	XTVFSSTATUS status;
printf("offset = %s \n",XI64ToChar(offset));
	XDBG_Printf("Filling XFS partition\n"); 
	XI64SetLong(&zero, 0, 0);
	XI64SetLong(&xnum_clusters, 0, ONE_CLUSTER);
	XI64Div(&xnum_clusters, offset, &xnum_clusters);
	XI64GetLong(&xnum_clusters, &high, &num_clusters);
	/* 
	    write in chunks of 4 cluster.
	     note: offset is aligned to 2 cluster size.
	*/
printf("num_clusters = %lu \n",num_clusters);
	num_chunks = num_clusters/4;
	for (i = 0; i < num_chunks; i++){
		bytes_written = XTVFS_Write(handle, (char*)s_buf, four_clusters, 0);
		if(four_clusters != bytes_written){
			CU_ASSERT(four_clusters == bytes_written); 
			XDBG_Printf("ERR! XTVFS_Write failed with bytes_written=%d. Set status to XTVFS_ERROR\n", bytes_written);
			status=XTVFS_ERROR;
			break;
		}	
	}
printf("after loop\n");
	/* if 2 more cluster are needed - write them */
	if (num_chunks*4 < num_clusters){
		bytes_written = XTVFS_Write(handle, (char*)s_buf, TWO_CLUSTERS, 0);

	}
	status = XTVFS_Seek(handle, &zero, XFS_SEEK_MODE_END, last_offset); 
	if(status == XTVFS_SUCCEED){
		CU_ASSERT(XTVFS_SUCCEED == status); 
		XDBG_Printf("ERR! XTVFS_Seek failed with status=0x%x. Set status to XTVFS_ERROR\n", status);
		status=XTVFS_ERROR;
	}
	if(!XI64Equal(offset, last_offset)){
		XDBG_Printf("ERR! offset = %s ", XI64ToChar(offset));
		XDBG_Printf("!= last_offset = %s. Set status to XTVFS_ERROR\n", 
					 XI64ToChar(last_offset),status);
		status=XTVFS_ERROR;
	}
	return status;
}

static XTVFSSTATUS FillStreamPartition(char *PpartPath, xtvfsFile handle, XI64* offset, XI64* last_offset)
{
	XTVFSSTATUS status;
	int         b_dir;
	char		*pFileName;
	
	pFileName = (char*)s_buf;

	strcpy(pFileName, PpartPath);
	strcat(pFileName+strlen(PpartPath), "\\ROOT_DIR.CP0");
	status = XFS_IsDir(pFileName, &b_dir);
	if(XTVFS_SUCCEED == status){
		status = XtvfsFillStreamPartition(handle, offset, last_offset);
	} else {
		status = XfsFillStreamPartition(handle, offset, last_offset);
	}
	return status;
}

/**************************************************************************************/
XTVFSSTATUS XITS_FillFragPartition(char *PpartPath, 
									 int percentFilled, 
									 int percentFilledInFragPart, 
									 ALLOCATION_ORDER allocOrder)
{
	XTVFSSTATUS 				status;
	xtvfsFile 					handle;
	XI64						offset, last_offset, start_offset, tmp64, tmp64_2, tmp64_3;
	XTVFSSpaceInfo  			partitionInfo;
	XI64					    two_clusters;
	int 						res, chunk_size_in_clusters=0;
	unsigned long   			i, chunks_count, low;
	XI64 						curOffset;
	XI64 						curNumBytes;
	XI64 						totalOffset;
	XI64 						totalNumBytes;
	long						high;
	char					   *pFileName;
#if FUSION
    char 						waitFreeFileName[50];
	xtvfsFile					waitFreeFileHandle=-1;
#endif

	XDEBUG_DEFINE_FUNC(XITS_FillFragPartition);

	XI64SetLong(&two_clusters, 0, TWO_CLUSTERS);
	XI64SetLong(&last_offset, 0 ,0);

	XDBG_Printf("XITS_FillFragPartition. PpartPath=%s percentFilled=%d"
				"percentFilledInFragPart=%d allocOrder=%d\n",
				PpartPath, percentFilled, percentFilledInFragPart, allocOrder);

	/* 6160384 bytes are allocated */
	s_buf = XtvfsUnitGetSectorAllignedBuffer();
	pFileName = (char*)s_buf;

	strcpy(pFileName, PpartPath);
	strcat(pFileName+strlen(PpartPath), "\\HUGEFILE.STR");

	status = XTVFS_Open(pFileName, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &handle);
	if (XTVFS_SUCCEED != status) {
		CU_ASSERT(XTVFS_SUCCEED == status); 
		XDBG_Printf("XTVFS_Open failed with status=0x%x. Set status to XTVFS_ERROR\n", status);
		status=XTVFS_ERROR;
	}

	/* 
	    As the file is opened in truncate mode we want to accelarate the deletion
	    (if the file already exists)
	 */
#if FUSION
	/* This call is for running the fragmenter in fusion, when the given mount point is not /NDS */
	sprintf(waitFreeFileName,"%s\\%s",PpartPath,"WAITFREE.END");
	status = XTVFS_Open(waitFreeFileName, XFS_MODE_CREATE | XFS_MODE_WR_ONLY, 0, &waitFreeFileHandle);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	res = WaitFreeSpaceTaskEndByHandle(waitFreeFileHandle);
	status = XTVFS_Close(waitFreeFileHandle);
	CU_ASSERT(XTVFS_SUCCEED == status); 
#else
		res = 1;
		WaitAceleratedDeletionTask();
#endif

	/* getting the partition size, maxfindex includes  */
	status = XTVFS_DiskFreeSpace(PpartPath, &partitionInfo);
	if (XTVFS_SUCCEED != status) {
		CU_ASSERT(XTVFS_SUCCEED == status); 
		XDBG_Printf("XTVFS_DiskFreeSpace failed with status=0x%x. Set status to XTVFS_ERROR\n", status);
		status=XTVFS_ERROR;
	}
	printf("Before filling the disk: partitionInfo.diskfreespace=%s\n",
			XI64ToChar(&partitionInfo.diskfreespace));

	/* default - fill the whole disk */	
	XI64SetLong(&tmp64, 0, 0);
	XI64Add(&offset, &partitionInfo.diskfreespace, &tmp64);
	/* if no frag is needed - fill only the requested precent to fill */
	if (!percentFilledInFragPart){
	    /* offset  = (free space size) * percentFilled/100 */								 
		XI64SetLong(&tmp64, 0, 100);
		XI64Div(&offset, &offset, &tmp64);
		XI64SetLong(&tmp64, 0, percentFilled);
		XI64Mul(&offset, &offset, &tmp64);
	}
	/* round down offset to two clusters */
	XI64Div(&offset, &offset, &two_clusters);
	XI64Mul(&offset, &offset, &two_clusters);
	printf("Before filling the disk: offset to fill =%s\n", XI64ToChar(&offset));
	
	/* fill the stream partition */
	status = FillStreamPartition(PpartPath, handle, &offset, &last_offset);

	/* 
	   start_offset = last_offset * percentFilled/100 
	   default value of percentFilled is 0.
	*/
	XI64SetLong(&tmp64, 0, 100);
	XI64Div(&start_offset, &last_offset, &tmp64);
	XI64SetLong(&tmp64, 0, percentFilled);
	XI64Mul(&start_offset, &start_offset, &tmp64);

	/* round start_offset and last_offset to cluster size */
	XI64SetLong(&tmp64, 0, ONE_CLUSTER);
	XI64Div(&start_offset, &start_offset, &tmp64);
	XI64Mul(&start_offset, &start_offset, &tmp64);
	XI64Div(&last_offset, &last_offset, &tmp64);
	XI64Mul(&last_offset, &last_offset, &tmp64);

	XDBG_Printf("bytes written %s ", XI64ToChar(&last_offset));
	XDBG_Printf("start offset %s\n", XI64ToChar(&start_offset));

	status = XTVFS_DiskFreeSpace(PpartPath, &partitionInfo);
	if (XTVFS_SUCCEED != status) {
		CU_ASSERT(XTVFS_SUCCEED == status); 
		XDBG_Printf("XTVFS_DiskFreeSpace failed with status=0x%x. Set status to XTVFS_ERROR\n", status);
		status=XTVFS_ERROR;
	}
	XDBG_Printf("Disk fill end. &partitionInfo.diskfreespace=%s\n", XI64ToChar(&partitionInfo.diskfreespace));

	/* prag the file (till the end of the function) */
	if (percentFilledInFragPart) {

		calculateChunkSizeAndCount(&last_offset, &start_offset, percentFilledInFragPart, 
										  &chunks_count, &chunk_size_in_clusters);
		GenerateOrderToDelete(chunks_count, allocOrder);

		/* make holes */
		XI64Set(&curNumBytes, &two_clusters); /*  Number of bytes to delete. */
		/* It is assumed that there are no adjacent holes so totalNumbytes = curNumBytes */
		XI64Set(&totalNumBytes, &two_clusters);

		XDBG_Printf("start deletion chunks_count %lu\n", chunks_count);

		for(i = 0; i < chunks_count; i++){
			calculateCurrOffset(percentFilledInFragPart, i, 
								chunk_size_in_clusters, &start_offset, &curOffset);
			
			XI64Set(&totalOffset, &curOffset);
			XI64Add(&tmp64, &curOffset, &two_clusters);
			XI64SetLong(&tmp64_3, 0, ONE_CLUSTER);
			XI64Div(&tmp64_2, &curOffset, &tmp64_3);
			XI64GetLong(&tmp64_2, &high, &low);
			low += 2; /* cluster 0 and 1 are not used */
			status = XTVFS_FreeRange(handle, &curOffset, &curNumBytes, &totalOffset, &totalNumBytes);
			if (XTVFS_SUCCEED != status) {
				CU_ASSERT(XTVFS_SUCCEED == status); 
				XDBG_Printf("XTVFS_FreeRange failed with status=0x%x. Set status to XTVFS_ERROR\n", status);
				status=XTVFS_ERROR;
			}

			/* 
			    In order to prevent message queue overflow in the XTVFS task 
			    WaitFreeSpaceTaskEnd is called when there are enough requests to delete
			 */
			if (((i % QUEUE_SIZE)==0) && (i>0)) {
				XDBG_Printf("Waiting for free space task every %d clusters\n", QUEUE_SIZE);
#if FUSION
				/* This call is for running the fragmenter in fusion, when the given mount point is not /NDS */
				sprintf(waitFreeFileName,"%s\\%s",PpartPath,"WAITFREE.END");
				status = XTVFS_Open(waitFreeFileName, XFS_MODE_CREATE | XFS_MODE_WR_ONLY, 0, &waitFreeFileHandle);
				CU_ASSERT(XTVFS_SUCCEED == status); 
				res = WaitFreeSpaceTaskEndByHandle(waitFreeFileHandle);
				status = XTVFS_Close(waitFreeFileHandle);
				CU_ASSERT(XTVFS_SUCCEED == status); 
#else
				res = 1;
				WaitAceleratedDeletionTask();
#endif
				if (1 != res) {
					CU_ASSERT(XTVFS_SUCCEED == status); 
					XDBG_Printf("WaitFreeSpaceTaskEnd failed with res=%d. Set status to XTVFS_ERROR\n", res);
					status=XTVFS_ERROR;
				}
			}
		}
		
#if FUSION
		/* This call is for running the fragmenter in fusion, when the given mount point is not /NDS */
		sprintf(waitFreeFileName,"%s\\%s",PpartPath,"WAITFREE.END");
		status = XTVFS_Open(waitFreeFileName, XFS_MODE_CREATE | XFS_MODE_WR_ONLY, 0, &waitFreeFileHandle);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		res = WaitFreeSpaceTaskEndByHandle(waitFreeFileHandle);
		status = XTVFS_Close(waitFreeFileHandle);
		CU_ASSERT(XTVFS_SUCCEED == status); 
#else
		res = 1;
		WaitAceleratedDeletionTask();
#endif
		if (1 != res) {
			CU_ASSERT(XTVFS_SUCCEED == status); 
			XDBG_Printf("WaitFreeSpaceTaskEnd failed with res=%d. Set status to XTVFS_ERROR\n", res);
			status=XTVFS_ERROR;
		}

		status = XTVFS_Close(handle);
		if (XTVFS_SUCCEED != status) {
			CU_ASSERT(XTVFS_SUCCEED == status); 
			XDBG_Printf("XTVFS_Close failed with status=0x%x. Set status to XTVFS_ERROR\n", status);
			status=XTVFS_ERROR;
		}

		status = XTVFS_DiskFreeSpace(PpartPath, &partitionInfo);
		if (XTVFS_SUCCEED != status) {
			CU_ASSERT(XTVFS_SUCCEED == status); 
			XDBG_Printf("XTVFS_DiskFreeSpace failed with status=0x%x. Set status to XTVFS_ERROR\n", status);
			status=XTVFS_ERROR;
		}
		XDBG_Printf("Fragmenter finished. &partitionInfo.diskfreespace=%s.\n", XI64ToChar(&partitionInfo.diskfreespace));
	}
	return status;
}

/**************************************************************************************/
/*
For 33% (default), we look at chunks of 3 clusters for which the first cluster is kept and the other two are freed.
For 40%, we look at chunks of 10 clusters for which clusters 6 clusters are freed (cluster numbers 2-3, 5-6, 9-10) and the rest are kept.
For 50%, we look at chunks of 4 clusters for which the first 2 clusters are kept and the other two are freed.
For 60%, we look at chunks of 5 clusters for which the first 3 clusters are kept and the other two are freed.
For 66%, we look at chunks of 6 clusters for which the first 4 clusters are kept and the other two are freed.
For 70%, we look at chunks of 20 clusters for which clusters 6 clusters are freed (cluster numbers 3-4, 9-10, 15-16) and the rest are kept.
For 80%, we look at chunks of 10 clusters for which the first 8 are kept and the other two are freed.
For 90%, we look at chunks of 20 clusters for which the first 18 are kept and the other two are freed.

40 and 70 are not implemented!!!!

*/
static void calculateChunkSizeAndCount(XI64 *pLastOffset, 
											  XI64 *pStartOffset,
											  int percentFilledInFragPart, 
											  unsigned long *pChunksCount, 
											  int *pChunkSizeInClusters)
{
	XI64	tmp64, chunk_size_in_bytes;
	long	tmp;

	XDEBUG_DEFINE_FUNC(calculateChunkSizeAndCount);

	switch (percentFilledInFragPart) {
		case 33:
			*pChunkSizeInClusters = 3;
			break;
		case 40:
			/* NOT IMPLEMENTED */
			assert(0);
			break;
		case 50:
			*pChunkSizeInClusters = 4;
			break;
		case 60:
			*pChunkSizeInClusters = 5;
			break;
		case 66:
			*pChunkSizeInClusters = 6;
			break;
		case 70:
			/* NOT IMPLEMENTED */
			assert(0);
			break;
		case 80:
			*pChunkSizeInClusters = 10;
			break;
		case 90:
			*pChunkSizeInClusters = 20;
			break;
		default:
			XDBG_Printf("Wrong percent %d\n", percentFilledInFragPart);
			assert(0);
	}


	XI64SetLong(&chunk_size_in_bytes, 0, ONE_CLUSTER * (*pChunkSizeInClusters));
	XI64Sub(&tmp64, pLastOffset, pStartOffset);
	XI64Div(&tmp64, &tmp64, &chunk_size_in_bytes);
	XI64GetLong(&tmp64, &tmp, pChunksCount);
	assert(0 == tmp);
	/* making sure the allocated buffer (s_buf) is enough, it should be enough for 7TB HDD */
	assert((*pChunksCount) < (6160384/sizeof(int)));
	XDBG_Printf("chunks count %lu chunk size in clusters %d\n", 
			    *pChunksCount, *pChunkSizeInClusters);
}

/**************************************************************************************/
static void GenerateOrderToDelete(unsigned long size, ALLOCATION_ORDER allocOrder)
{
	unsigned long i, j, k;

	XDEBUG_DEFINE_FUNC(GenerateOrderToDelete); 

	if (allocOrder == RANDOM) {
		for(i = 0; i < size; i++){
			s_buf[i] = i;
		}
		/* 
		   There is no check for repititions in rand as it is assumed it is not
		   important to the result 
		  */
		for(i = 0; i < size; i++){
			/* 
			   rand() generates a number between 0 to RAND_MAX
			   so dividing by RAND_MAX + 1.0 is a fraction by multiplying by size
			   we get and interger value in the range 0 to (size - 1)
			*/
			j =  (unsigned long)(size * (rand()/(RAND_MAX + 1.0)));
			k = s_buf[i];
			s_buf[i] = s_buf[j];
			s_buf[j] = k;
		}
	}
	/* 
	   Currenty the free list in XTVFS is built in the reverse order e.g. the last
	   deleted is added to the beginning of the list, so in order for the allocation
	   to be increasing the deletion should be decreasing.
	  */
	else if (allocOrder == INCREASE) {
		for(i = 0; i < size; i++){
			s_buf[i] = size-i-1;
		}
	}
	/* 
	   Currenty the free list in XTVFS is built in the reverse order e.g. the last
	   deleted is added to the beginning of the list, so in order for the allocation
	   to be decreasing the deletion should be increasing.
	  */
	else if (allocOrder == DECREASE) {
		for(i = 0; i < size; i++){
			s_buf[i] = i;
		}
	}
	else {
		XDBG_Printf("Wrong allocation order %d\n", allocOrder);
		assert(0);
	}
}

/**************************************************************************************/
/*
For 33% (default), we look at chunks of 3 clusters for which the first cluster is kept and the other two are freed.
For 40%, we look at chunks of 10 clusters for which clusters 6 clusters are freed (cluster numbers 2-3, 5-6, 9-10) and the rest are kept.
For 50%, we look at chunks of 4 clusters for which the first 2 clusters are kept and the other two are freed.
For 60%, we look at chunks of 5 clusters for which the first 3 clusters are kept and the other two are freed.
For 66%, we look at chunks of 6 clusters for which the first 4 clusters are kept and the other two are freed.
For 70%, we look at chunks of 20 clusters for which clusters 6 clusters are freed (cluster numbers 3-4, 9-10, 15-16) and the rest are kept.
For 80%, we look at chunks of 10 clusters for which the first 8 are kept and the other two are freed.
For 90%, we look at chunks of 20 clusters for which the first 18 are kept and the other two are freed.

40 and 70 are not implemented!!!!

*/
static void calculateCurrOffset(int percentFilledInFragPart,
								  int bufIndex,
								  int chunkSizeInClusters,
								  XI64 *pStartOffset,
								  XI64 *pCurOffset) 
{
	XI64	  tmp64;

	XDEBUG_DEFINE_FUNC(calculateChunkSizeAndCount);

	/* Getting to the beginning of the right chunk */
	XI64SetLong(&tmp64, 0, s_buf[bufIndex]);
	XI64SetLong(pCurOffset, 0, ONE_CLUSTER * chunkSizeInClusters);				
	XI64Mul(pCurOffset, pCurOffset, &tmp64);

	switch (percentFilledInFragPart) {
		case 33:
			/* curOffset = start_offset + ONE_CLUSTER + THREE_CLUSTERS * s_buf[bufIndex] */
			XI64SetLong(&tmp64, 0, ONE_CLUSTER);			
			break;
		case 40:
			/* NOT IMPLEMENTED */
			assert(0);
			break;
		case 50:
			/* curOffset = start_offset + TWO_CLUSTERS + FOUR_CLUSTERS * s_buf[bufIndex] */
			XI64SetLong(&tmp64, 0, ONE_CLUSTER * 2);			
			break;
		case 60:
			/* curOffset = start_offset + THREE_CLUSTERS + FIVE_CLUSTERS * s_buf[bufIndex] */
			XI64SetLong(&tmp64, 0, ONE_CLUSTER * 3);			
			break;
		case 66:
			/* curOffset = start_offset + FOUR_CLUSTERS + SIX_CLUSTERS * s_buf[bufIndex] */
			XI64SetLong(&tmp64, 0, ONE_CLUSTER * 4);			
			break;
		case 70:
			/* NOT IMPLEMENTED */
			assert(0);
			break;
		case 80:
			/* curOffset = start_offset + EIGHT_CLUSTERS + TEN_CLUSTERS * s_buf[bufIndex] */
			XI64SetLong(&tmp64, 0, ONE_CLUSTER * 8);
			break;
		case 90:
			/* curOffset = start_offset + EIGHTEEN_CLUSTERS + TWENTY_CLUSTERS * s_buf[bufIndex] */
			XI64SetLong(&tmp64, 0, ONE_CLUSTER * 18);
			break;
		default:
			XDBG_Printf("Wrong percent %d\n", percentFilledInFragPart);
			assert(0);
	}

	/* adding the offset in the chunk */
	XI64Add(pCurOffset, pCurOffset, &tmp64);

	/* adding the start offset in order to get absolute offset */
	XI64Add(pCurOffset, pCurOffset, pStartOffset);
}

/* below can be used for FUSION, but onlyy after implementation of function calls used */ 
#ifndef FUSION


/**************************************************************************************/
XSTATUS XITS_CreateBadSector(MSD_DEVICE_ID msdDevId, XSECTOR	lba)
{
	XI64			xlba;
	XTVFSSTATUS 	status;
	XSTATUS 		res;

	XDEBUG_DEFINE_FUNC(XITS_CreateBadSector); 
    XDEBUG_LOW_REPORT_1(0u,"lba = " XSECTOR_FORMAT_STRING ,lba );
	XI64SetXsector(&xlba, lba);

	/* create bad sector */
	status = NAW_CreateBadSector(msdDevId, &xlba);
	CU_ASSERT_FATAL(status == XSTATUS_OK);

	/*check that BadSector was indeed created */ 
	status = XITS_ReadVerifyBadSector(msdDevId,lba);
	CU_ASSERT(status == XSTATUS_OK);	/* give indication about the failure */
	return (status);
	
}

/**************************************************************************************/
XSTATUS XITS_ReadVerifyBadSector(MSD_DEVICE_ID msdDevId, XSECTOR	lba)
{
	XI64			xlba,bad_sector_lba;
	XSTATUS 		status;
	int was_bad_sector_found = 1;

	XDEBUG_DEFINE_FUNC(XITS_ReadVerifyBadSector); 
	XI64SetXsector(&xlba, lba);
	
	/* check if bad sector exist in given*/
	
	status = NAW_ReadVerify(msdDevId, &xlba, 1, &bad_sector_lba, &was_bad_sector_found);
	CU_ASSERT_FATAL(status == XSTATUS_OK);
	if (!was_bad_sector_found) {
		XDEBUG_LOW_REPORT_1(0u,"no bad sector in lba ="XSECTOR_FORMAT_STRING , lba);
		status = XSTATUS_ERROR;
	}
		
	else {
			XDEBUG_LOW_REPORT_1(0u,"bad sector in lba =" XSECTOR_FORMAT_STRING , lba);
			status = XSTATUS_OK;		
	}
    return (status);
}

/**************************************************************************************/
XSECTOR XITS_GetStart(char* drive_letter, XTVFS_DISK_REGION_TYPE regionType)
{
	XSTATUS 		stat;
	int 			ppartno ;
	PHPARTITION*	phpart ;
	XSECTOR		 	Regionsize, region_start;
	unsigned long	next_chunk_start_cluster;
	int				chunk_start_cluster = 0;

	/* Get region lba */
	
	XDEBUG_DEFINE_FUNC(XITS_GetStart);
	stat =	XITS_GetContiguousPartitionRegionRange(drive_letter, regionType, NULL, chunk_start_cluster,
								&region_start, &Regionsize, &next_chunk_start_cluster);
	CU_ASSERT_FATAL(stat == XSTATUS_OK);
	/* Add the partition start in order to make it absolute */
	if (NULL == pc_parseppart(&ppartno,drive_letter,ILLEGAL_CONTEXT)) {
		XDEBUG_ASSERT_ZERO("Partition is not bound");
	}
	phpart = pc_getpprt(ppartno,TRUE);
	XDEBUG_ASSERT(NULL != phpart);
	XDEBUG_LOW_REPORT_2(0u,"region start=+= phpart->physical_partition_base( region start= "XSECTOR_FORMAT_STRING " physical_partition_base = " XSECTOR_FORMAT_STRING , 
		region_start,phpart->physical_partition_base);

	region_start += phpart->physical_partition_base;
	return region_start;
}

#endif
