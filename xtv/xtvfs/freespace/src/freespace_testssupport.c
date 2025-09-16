/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Wait for background deletion task finish

  ===========================================================================
  VSS file:    $Workfile: FreeSpace_TestsSupport.c $    $Revision: 16 $
  VSS last change:    $Author: Obeneliy $    $Date: 15/04/04 15:06 $    $Modtime: 15/04/04 15:06 $

\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <assert.h>
#include <stdio.h>
#endif /* __KERNEL__*/

/* project include files */
#include "xtvfsapi.h"
#include "xporting.h"
#include "freespace.h"
#include "xtvfstest.h"
#include "xtvdisk.h"
#include "xtvfsdeltask.h"
#include "xtvfstask.h"
#include "xtvfs_xdebug.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("freespace_testssupport.c",XFS)

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static XTVFSSTATUS GetChunkFromVFAT (char *PpartStr,CLUSTERTYPE *currentCluster, unsigned long *VFATchunkSize);
static XTVFSSTATUS ValidateChunkInList (char *PpartStr,CLUSTERTYPE currentCluster, unsigned long VFATchunkSize);
static XTVFSSTATUS GetListFreeSpace (char *PpartStr,unsigned long numberOfFreeChunks, unsigned long *totalSpaceList);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
int DelTaskQueueFull(void)
/*!<
  \Description: Get the status of the Deletion task queue :
  \Returns:
		\- 1 : If queue occupation is equal or above 90% from its full capacity.
		\- 0 : Otherwise,
\*---------------------------------------------------------------------------*/
{
	return 0;
}
/*===========================================================================*/
int WaitFreeSpaceTaskEnd(char *PpartStr)
/*!<
  \Description: Wait for background deletion task finish.
  \Parameters: 
	\- PpartStr        : in, physical partition name

  \Returns: 1 on success, 0 on fail

  MSCQ714586:
  we change the function operation so we won't sleep for whole seconds.
  instead we sleep in loop for 10 ms and each time check if deletion task end.
  this way we recognize faster when deletion task end and reduce the time we 
  have to wait for it.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS			        stat;
	XTVFSDetailedSpaceInfo		ppart_info;
	XI64				        xExpectedAdditionalFreeSpace;
    unsigned long               start_time, check_time, wait_between_check;
	int ret = 0;

    XDEBUG_DEFINE_FUNC(WaitFreeSpaceTaskEnd);

   /* do nothing for fat32 physical partition */
   if(!XtvfsIsXtvfsType(ILLEGAL_CONTEXT,PpartStr)) {
      return 1;
   	}
	/* Snapshot the current detailed disk free space */
	stat = XTVFS_DetailedDiskFreeSpace(				
			PpartStr,		/* in, The name of the physical partition to be checked for free disk space, i.e "A:" */
			&ppart_info		/* out, free disk space information */
			);
	XERR_AB(!stat);
	/* Save it */
	XI64Set(&xExpectedAdditionalFreeSpace, &ppart_info.PpartExpectedFreeSpace);
	

	/* Assuming the queue of the deletion task is not empty, we need to let
	    deletion task to work before checking the change in free space. 
		The waiting time between additional samples of the disk free space 
		is the maximum between 1 second and 2 times the deletion task 
		sleep between deletions */
	wait_between_check = 2*DelTaskGetSleepTimeBetweenDel();
	if (wait_between_check < 1000) {
		wait_between_check = 1000;
	}
	/* While the deletion task queue is not empty */
	while(BackgroundFreeChainIsBuisy()){

		start_time = XtvCurrentTime();
		check_time = start_time + wait_between_check; /* the time to check the free space */
		while(BackgroundFreeChainIsBuisy() && (XtvCurrentTime() < check_time)){
			X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()/100); /* 10 ms */
		}
		if (BackgroundFreeChainIsBuisy()) /* we got out of the loop cause of check_time */
		{
			/* Snapshot the physical partition free space & free singles clusters */
			stat = XTVFS_DetailedDiskFreeSpace(PpartStr,&ppart_info);
			assert(!stat);
			/* 
			    If the expected additional free space decreased or is zero , 
			    continue waiting, otherwise there is a problem.
			    note: if (buisy count > 0) && (ExpectedFreeSpace == 0) its assume to be the case
			    of deletion task running after unmount has occurred. in this case buisy count will 
			    be reduced by FreeChainStepWithLock
			 */
			if( XI64GE (&ppart_info.PpartExpectedFreeSpace, &xExpectedAdditionalFreeSpace)
				&&(!XI64Equal0(&ppart_info.PpartExpectedFreeSpace))) {
				/* Disk free space didn't increase. Exit with error */
				XDEBUG_ERROR_1(0u," WaitFreeSpaceTaskEnd : PpartStr =  %s,The queue is not empty, but free space is not increasing ",PpartStr);
				XDEBUG_ERROR_1(0u," PpartExpectedFreeSpace:  in the last check = %s", XI64ToChar(&xExpectedAdditionalFreeSpace));
				XDEBUG_ERROR_1(0u," PpartExpectedFreeSpace: now = %s", XI64ToChar(&ppart_info.PpartExpectedFreeSpace));
				XDEBUG_ERROR_4(0u," check_time = %lu, start_time = %lu, wait_between_check = %lu , DelTaskGetSleepTimeBetweenDel = %lu",
					   check_time, start_time, wait_between_check , DelTaskGetSleepTimeBetweenDel());
				return !BackgroundFreeChainIsBuisy();
			}
			/* Save the current snapshot of expected additional free space */
			XI64Set(&xExpectedAdditionalFreeSpace, &ppart_info.PpartExpectedFreeSpace);	
		}
	}
	/* If the queue was overflowed, return an error */
	XERR_GO(!BackgroundFreeChainWasOverFlowed());
	XDEBUG_LOW_REPORT_1(0u," WaitFreeSpaceTaskEnd : PpartStr = %s,The queue is empty. Disk space is available",PpartStr);
	ret = 1;
XDEBUG_EXIT_POINT
	return ret;
}
/*===========================================================================*/
int CheckFreeSpaceListVsFAT (char *PpartStr)
/*!<
  \Description: Checks the free space list vs. the FAT :
                1. Validate that the free space list structure is correct.
                2. Validate that the free clusters in VFAT are marked free also in the list.
				3. Validate that the number of single clusters in the FAT is identical
				    to the single free clusters counter of free space manager.
				4. Validate the total space in free space manager is identical to the LPARTITION
				   data.

                DON'T USE THIS FUNCTION WHILE GETTING OR ADDING SPACE !!!!!
  \Parameters: 
	\- PpartStr        : in, physical partition name

  \Returns: 1 on success, 0 on fail
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CheckFreeSpaceListVsFAT) /* automatically added */ 
	int            ret;
	CLUSTERTYPE    currentCluster;
	LPARTITION     *plpart_stream = 0;
	unsigned long  totalSpaceVFAT=0 , totalSinglesVFAT=0, numberOfFreeChunks =0;
	unsigned long  totalSpaceList=0;
	unsigned long  VFATchunkSize = 0;
    int            ppartno = MAX_NUM_PHYS_PARTS;

   if (!pc_parseppart( &ppartno, PpartStr, ILLEGAL_CONTEXT)){
	   XDBG_Printf("CheckFreeSpaceListVsFAT Wrong Parameter - PpartStr = %s \n",PpartStr );
	   return XTVFS_E_ARGUMENT;
   }

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf ("OB@NDS : CheckFreeSpaceListVsFAT of PpartStr = %s started\n",PpartStr);
#endif

   /* Get pointer to stream partition's structure */
   plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
   if(!plpart_stream)
   {
      XDBG_Printf ("OB@NDS : CheckFreeSpaceListVsFAT, PpartStr = %s, null partition\n",PpartStr);
      return XTVFS_ERROR;
   }
    /* Wait until the free space list will be stabilize */
    ret =  WaitFreeSpaceTaskEnd(PpartStr);
	if (!ret) {
		XDEBUG_ERROR_1(0u,"OB@NDS : CheckFreeSpaceListVsFAT : PpartStr = %s, background deletion failed !!!!!",PpartStr);
		assert (ret);
		return 0;
	}
	/* Request for LOG_LPART (XFAT) semaphore */
	OS_CLAIM_LOG_LPART (SEM_INDEX(ppartno,STREAM_PARTITION));
	/* Validate Free Space List is correct (no error from this function, just assert & debug
	   printings) */
	FreeSpaceCheck (ppartno,1);
	/* Prepare for comparison loop, starting from cluster 2 */
	currentCluster = 2;
	/* Pass through the VFAT */
	while (currentCluster <= plpart_stream->maxfindex) {
		/* Search for the next chunk */
		ret = GetChunkFromVFAT (PpartStr,&currentCluster, &VFATchunkSize);
		if (ret) {
			XDEBUG_ERROR_2(0u,"OB@NDS : CheckFreeSpaceListVsFAT :PpartStr = %s, GetChunkFromVFAT failed, currentCluster = %lu !!!!!",
				          PpartStr,currentCluster);
			assert (!ret);
			/* Release the LOG_LPART (XFAT) semaphore */
			OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
			return 0;
		}
		/* Are we reached end of VFAT table ? */
		if ( currentCluster > plpart_stream->maxfindex ) {
			/* Yes, exit from the while loop */
			break;
		}
#ifdef XTVFS_FULL_DEBUG
		XDBG_Printf ("OB@NDS : CheckFreeSpaceListVsFAT : PpartStr = %s,next free chunk in VFAT : cluster = %u, chunkSize= %u \n",
			          PpartStr,currentCluster,VFATchunkSize);
#endif
		if (VFATchunkSize == 1) {
			/* Chunk size = 1, add it to singles counter */
			totalSinglesVFAT ++;
		} else {
			/* Chunk size > 1, check that the chunk is in the list */
			ret = ValidateChunkInList (PpartStr,currentCluster,VFATchunkSize);
			if (ret) {
				XDEBUG_ERROR_3(0u,"OB@NDS : CheckFreeSpaceListVsFAT : PpartStr = %s ValidateChunkInList failed, currentCluster = %lu, VFATchunkSize = %lu !!!!!",
					          PpartStr,currentCluster, VFATchunkSize);
				assert (!ret);
				/* Release the LOG_LPART (XFAT) semaphore */
				OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
				return 0;
			}
			/* Increase number of chunks more than 1 cluster (to use later) */
			numberOfFreeChunks ++;
		}
		/* Accumulate the total space in VFAT */
		totalSpaceVFAT += VFATchunkSize;
		/* Go the the first cluster after the found chunk, in order to find the next chunk */
		currentCluster += VFATchunkSize;
	}
	/* Compare the number of single free clusters that we have to the number that Free Space
	   Manager have */
	if (totalSinglesVFAT != GetSinglesCount(ppartno)) {
		XDBG_Printf ("OB@NDS : CheckFreeSpaceListVsFAT :PpartStr = %s, totalSinglesVFAT (=%u) != GetSinglesCount (=%u) !!!!!\n",
			          PpartStr,totalSinglesVFAT, GetSinglesCount(ppartno)); 
		assert (totalSinglesVFAT == GetSinglesCount(ppartno));
		/* Release the LOG_LPART (XFAT) semaphore */
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
		return 0;
	}
	/* Compare the total space to the LPARTITION  total space */
	if (totalSpaceVFAT != (unsigned long)plpart_stream->known_free_clusters) {
		XDBG_Printf ("OB@NDS : CheckFreeSpaceListVsFAT : PpartStr = %s,totalSpaceVFAT (=%u) != LPARTITION  total space (=%u)!!!!!\n",
			          PpartStr,totalSpaceVFAT, plpart_stream->known_free_clusters); 
		assert (totalSpaceVFAT == (unsigned long)plpart_stream->known_free_clusters);
		/* Release the LOG_LPART (XFAT) semaphore */
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
		return 0;
	}
	/* Pass through the Free Space list chain, and calculate the availbale free space
	   according to it */
	ret = GetListFreeSpace (PpartStr,numberOfFreeChunks, &totalSpaceList);
	if (ret) {
		XDEBUG_ERROR_2(0u,"OB@NDS : CheckFreeSpaceListVsFAT : GetListFreeSpace failed,PpartStr = %s, numberOfFreeChunks = %lu !!!!!",
			PpartStr,numberOfFreeChunks); 
		assert (!ret);
		/* Release the LOG_LPART (XFAT) semaphore */
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
		return 0;
	}
	/* Compare the total space to the total space according to the list */
	if (totalSpaceVFAT != (totalSpaceList + totalSinglesVFAT)) {
		XDBG_Printf ("OB@NDS : CheckFreeSpaceListVsFAT : PpartStr = %s, totalSpaceVFAT (=%u) != totalSpaceList (=%u) + totalSinglesVFAT (=%u)!!!!!\n",
			          PpartStr,totalSpaceVFAT, totalSpaceList, totalSinglesVFAT); 
		assert (totalSpaceVFAT == (totalSpaceList + totalSinglesVFAT));
		/* Release the LOG_LPART (XFAT) semaphore */
		OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
		return 0;
	}
	/* Release the LOG_LPART (XFAT) semaphore */
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf ("OB@NDS : CheckFreeSpaceListVsFAT of PpartStr = %s finished succeesfully\n",PpartStr);
#endif
	/* Comparison succeeded */
	return 1;
}
/*===========================================================================*/

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS GetChunkFromVFAT (char *PpartStr,CLUSTERTYPE *currentCluster, unsigned long *VFATchunkSize)
/*!<
  \Description: Pass through the FAT, locate the closest free chunk, and measure its size.
  \Parameters:
	\- PpartStr       : in, physical partition name
	\- currentCluster : in/out, in  = number of cluster to start search from.
	                            out = number of first cluster of found chunk.
	\- VFATchunkSize  : out   , Chunk size (in clusters)
  \Returns: XTVFS_SUCCEED if ok, other if fail.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetChunkFromVFAT) /* automatically added */ 
	int           ret = TRUE;
	CLUSTERTYPE   next,value;
	unsigned long chunkSize =0;
	LPARTITION    *plpart_stream = 0;
    int           ppartno = MAX_NUM_PHYS_PARTS;

   if (!pc_parseppart( &ppartno, PpartStr, ILLEGAL_CONTEXT))
   {
		XDBG_Printf("GetChunkFromVFAT Wrong Parameter - PpartStr = %s \n",PpartStr );
      return XTVFS_E_ARGUMENT;
   }
   
   /* Get pointer to stream partition's structure */
   plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
   if(!plpart_stream){
	   XDBG_Printf ("OB@NDS : PpartStr = %s ,GetChunkFromVFAT null partition\n",PpartStr);
	   return XTVFS_ERROR;
   }

	/* Init the chunk size */
	(*VFATchunkSize) = 0;

	/* The the value content of the FAT for the currentCluster */
	ret = pc_faxx(plpart_stream,*currentCluster,&value);
	if (!ret) {
		XDEBUG_ERROR_2(0u,"OB@NDS : GetChunkFromVFAT : PpartStr = %s ,failed to read from FAT, cluster=%lu !!!!!",
			          PpartStr,*currentCluster);
		assert (ret);
		return XTVFS_ERROR;
	}
	while ( (*currentCluster <= plpart_stream->maxfindex) && (!IsFree(value)) ) {
		(*currentCluster) ++;
		ret = pc_faxx(plpart_stream,*currentCluster,&value);
		if (!ret) {
			XDEBUG_ERROR_2(0u,"OB@NDS : GetChunkFromVFAT : PpartStr = %s ,failed to read from FAT, cluster=%lu !!!!!",
				          PpartStr,*currentCluster);
			assert (ret);
			return XTVFS_ERROR;
		}
	}
	/* check if end of FAT */
	if (*currentCluster > plpart_stream->maxfindex) {
		/* Yes, end of VFAT, exit */
		return XTVFS_SUCCEED;
	}
	/* Count the size of the chunk */
	next = *currentCluster;
	ret = pc_faxx(plpart_stream,next,&value);
	if (!ret) {
		XDEBUG_ERROR_2(0u,"OB@NDS : GetChunkFromVFAT : PpartStr = %s, failed to read from FAT, cluster=%lu !!!!!",
			          PpartStr,next);
		assert (ret);
		return XTVFS_ERROR;
	}
	while ( IsFree(value) && (next <= plpart_stream->maxfindex) ) {
		chunkSize ++;
		next ++;
		ret = pc_faxx(plpart_stream,next,&value);
		if (!ret) {
			XDEBUG_ERROR_2(0u,"OB@NDS : GetChunkFromVFAT :PpartStr = %s , failed to read from FAT, cluster=%lu !!!!!",
				          PpartStr,next);
			assert (ret);
			return XTVFS_ERROR;
		}
	}
	*VFATchunkSize = chunkSize;
	return XTVFS_SUCCEED;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS ValidateChunkInList (char *PpartStr,CLUSTERTYPE currentCluster, unsigned long VFATchunkSize)
/*!<
  \Description: Validate that the specified chunk is an entry in the Free Space list
  \Parameters:
	\- PpartStr      : in, physical partition name
	\- currentCluster : in, Number of first cluster of the chunk.
	\- VFATchunkSize  : in, Chunk size (in clusters)
  \Returns: XTVFS_SUCCEED if ok, other if fail.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(ValidateChunkInList) /* automatically added */ 
	int            ret = TRUE;
	int            type,i;
	CLUSTERTYPE    value, link;
	LPARTITION     *plpart_stream = 0;
	int            ppartno = MAX_NUM_PHYS_PARTS;
	
	if (!pc_parseppart( &ppartno, PpartStr, ILLEGAL_CONTEXT)){
		XDBG_Printf("ValidateChunkInList Wrong Parameter - PpartStr = %s \n",PpartStr );
		return XTVFS_E_ARGUMENT;
	}
	/* Get pointer to stream partition's  structure */
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	if(!plpart_stream){
		XDBG_Printf ("OB@NDS :ValidateChunkInList PpartStr = %s , null partition\n",PpartStr);
		return XTVFS_ERROR;
	}
	if (VFATchunkSize <= 1) {
		XDEBUG_ERROR_2(0u,"OB@NDS : ValidateChunkInList :PpartStr = %s VFATchunkSize too small = %lu!!!!!",
			PpartStr,VFATchunkSize);
		assert (0);
		return XTVFS_ERROR;
	}
	/* 1. Get the value of the first cluster, should be a PREVIOUS type cluster */
	ret = pc_faxx (plpart_stream,currentCluster,&value);
	if (!ret) {
		XDEBUG_ERROR_2(0u,"OB@NDS : ValidateChunkInList :PpartStr = %s, failed to read from VFAT, cluster = %lu !!!!!",
			          PpartStr,currentCluster);
		assert (ret);
		return XTVFS_ERROR;
	}
	type = ClusterType(value);
	if (type != PREVIOUS) {
		XDBG_Printf ("OB@NDS : ValidateChunkInList :PpartStr = %s, type (=%d) != PREVIOUS !!!!!\n",
			           PpartStr,type);
		assert (type == PREVIOUS);
		return XTVFS_ERROR;
	}
	/* Validate link to valid chunk */
	link = ClusterValue (value);
	ret = pc_faxx (plpart_stream,link,&value);
	if (!ret) {
		XDEBUG_ERROR_2(0u,"OB@NDS : ValidateChunkInList :PpartStr = %s , failed to read from VFAT, cluster = %lu !!!!!",
			          PpartStr,currentCluster);
		assert (ret);
		return XTVFS_ERROR;
	}
	type = ClusterType (value);
	if (type != NEXT) {
		XDEBUG_ERROR_2(0u,"OB@NDS : ValidateChunkInList :PpartStr = %s, PREVIOUS is not linked to NEXT (=%d) !!!!!",
			          PpartStr,type);
		assert (type == NEXT);
		return XTVFS_ERROR;
	}
	/* 2. According to chunk size, check the SIZE type clusters */
	if (VFATchunkSize > 2) {
		currentCluster ++;
		for (i=0; i<2; i++) {
			/* Check the 2 SIZE cluster */
			ret = pc_faxx (plpart_stream,currentCluster,&value);
			if (!ret) {
				XDEBUG_ERROR_2(0u,"OB@NDS : ValidateChunkInList :PpartStr = %s, failed to read from VFAT, cluster = %lu !!!!!",
					          PpartStr,currentCluster);
				assert (ret);
				return XTVFS_ERROR;
			}
			type = ClusterType(value);
			if (type != SIZE) {
				XDBG_Printf ("OB@NDS : ValidateChunkInList :PpartStr = %s, type (=%d) != SIZE !!!!!\n",
					          PpartStr,type);
				assert (type == SIZE);
				return XTVFS_ERROR;
			}
			/* Validate size == VFATchunkSize */
			value = ClusterValue (value);
			if (value != VFATchunkSize) {
				XDBG_Printf ("OB@NDS : ValidateChunkInList :PpartStr =  %s, size (=%u) != VFATchunkSize (=%u) !!!!!\n",
					          PpartStr,value, VFATchunkSize);
				assert (value != VFATchunkSize);
				return XTVFS_ERROR;
			}
			currentCluster += VFATchunkSize-3;
		}
		currentCluster -= VFATchunkSize-3;
	}
	/* 3. Check the last cluster of the chunk, should be a NEXT type cluster */
	currentCluster ++;
	ret = pc_faxx (plpart_stream,currentCluster,&value);
	if (!ret) {
		XDEBUG_ERROR_2(0u,"OB@NDS : ValidateChunkInList :PpartStr = %s, failed to read from VFAT, cluster = %lu !!!!!",
			          PpartStr,currentCluster);
		assert (ret);
		return XTVFS_ERROR;
	}
	type = ClusterType(value);
	if (type != NEXT) {
		XDBG_Printf ("OB@NDS : ValidateChunkInList :PpartStr = %s, type (=%d) != NEXT !!!!!\n",
			          PpartStr,type);
		assert (type == NEXT);
		return XTVFS_ERROR;
	}
	/* Validate link to valid chunk */
	link = ClusterValue (value);
	ret = pc_faxx (plpart_stream,link,&value);
	if (!ret) {
		XDEBUG_ERROR_2(0u,"OB@NDS : ValidateChunkInList :PpartStr = %s, failed to read from VFAT, cluster = %lu !!!!!",
			          PpartStr,currentCluster);
		assert (ret);
		return XTVFS_ERROR;
	}
	type = ClusterType (value);
	if (type != PREVIOUS) {
		XDEBUG_ERROR_2(0u,"OB@NDS : ValidateChunkInList :PpartStr = %s , NEXT is not linked to PREVIOUS (=%d) !!!!!",
			          PpartStr,type);
		assert (type == PREVIOUS);
		return XTVFS_ERROR;
	}
	return XTVFS_SUCCEED;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS GetListFreeSpace (char *PpartStr,unsigned long numberOfFreeChunks, unsigned long *totalSpaceList)
/*!<
  \Description: Get the total free space from the list, by passing through the list, and
                add the size of all of the entries in the list.
    \Parameters:  
	\- PpartStr           : in, physical partition name
	\- numberOfFreeChunks : in,  Number of known free chunks (from the VFAT passing)
	\- totalSpaceList     : out, Total space according to the list
  \Returns: XTVFS_SUCCEED if ok, other if fail.
\*---------------------------------------------------------------------------*/
#define FREE_SPACE_LIST_HEAD  0
#define FREE_SPACE_LIST_TAIL  1
{
	XDEBUG_DEFINE_FUNC(GetListFreeSpace) /* automatically added */ 
	int           ret = TRUE;
	CLUSTERTYPE   cluster, value;
	int           type;
	unsigned long i=0, chunkSize, totalSize=0;
	LPARTITION    *plpart_stream = 0;
	int           ppartno = MAX_NUM_PHYS_PARTS;
	
	if (!pc_parseppart( &ppartno, PpartStr, ILLEGAL_CONTEXT)){
		XDBG_Printf("GetListFreeSpace Wrong Parameter - PpartStr = %s \n",PpartStr );
		return XTVFS_E_ARGUMENT;
	}

	/* Get pointer to stream partition's structure */
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	if(!plpart_stream){
		XDBG_Printf ("OB@NDS :GetListFreeSpace PpartStr = %s , null partition\n",PpartStr);
		return XTVFS_ERROR;
	}

	/* Init the total space */
	*totalSpaceList=0;
	/* Start from the HEAD of the list */
	cluster = FREE_SPACE_LIST_HEAD;
	/* Get the value of FAT - this is the pointer to first chunk */
	ret = pc_faxx (plpart_stream,cluster,&value);
	if (!ret) {
		XDEBUG_ERROR_2(0u,"OB@NDS : GetListFreeSpace :PpartStr = %s , reading from VFAT failed, cluster = %lu !!!!!",PpartStr, cluster);
		assert (ret);
		return XTVFS_ERROR;
	}
	while ( (ClusterValue (value) != FREE_SPACE_LIST_TAIL) && (cluster <= plpart_stream->maxfindex) &&
		(i<numberOfFreeChunks) ) {
		/* Validate type = NEXT */
		type = ClusterType (value);
		if (type != NEXT) {
			XDBG_Printf ("OB@NDS : GetListFreeSpace :PpartStr = %s , type (=%d) != NEXT, cluster = %u !!!!!\n", 
	         			  PpartStr,type,cluster);
			assert (type==NEXT);
			return XTVFS_ERROR;
		}
		/* The the cluster number of the first cluster in chunk */
		ret = pc_faxx (plpart_stream, cluster, &cluster);
		if (!ret) {
			XDEBUG_ERROR_2(0u,"OB@NDS : GetListFreeSpace :PpartStr = %s , reading from VFAT failed, cluster = %lu !!!!!", PpartStr,cluster);
			assert (ret);
			return XTVFS_ERROR;
		}
		/* Check if reached to end of list */
		if (ClusterValue(cluster) == FREE_SPACE_LIST_TAIL) {
			/* End of list */
			break;
		}
		/* Go to next cluster (the SIZE cluster) */
		cluster = ClusterValue(cluster);
		cluster ++;
		/* Read its context from the FAT */
		ret = pc_faxx (plpart_stream,cluster,&value);
		if (!ret) {
			XDEBUG_ERROR_2(0u,"OB@NDS : GetListFreeSpace :PpartStr = %s , reading from VFAT failed, cluster = %lu !!!!!", PpartStr,cluster);
			assert (ret);
			return XTVFS_ERROR;
		}
		/* Check its type */
		type = ClusterType (value);
		switch (type) {
		case NEXT :
			/* Chunk is 2 clusters size */
			chunkSize = 2;
			break;
		case SIZE :
			/* Get the chunk size */
			chunkSize = ClusterValue (value);
			break;
		default :
			XDEBUG_ERROR_2(0u,"OB@NDS : GetListFreeSpace :PpartStr = %s , Invalid type of cluster, cluster = %lu !!!!!", PpartStr,cluster);
			assert ((type==NEXT) || (type==SIZE));
			return XTVFS_ERROR;
		}
		totalSize += chunkSize;
		i++;
		/* Prepare the pointer to next chunk */
		cluster += chunkSize-2;
		ret = pc_faxx (plpart_stream,cluster,&value);
		if (!ret) {
			XDEBUG_ERROR_2(0u,"OB@NDS : GetListFreeSpace :PpartStr = %s , reading from VFAT failed, cluster = %lu !!!!!", PpartStr,cluster);
			assert (ret);
			return XTVFS_ERROR;
		}
	}
	/* Check that we passed exactly numberOfFreeChunks, and reached to end of list */
	ret = pc_faxx (plpart_stream,cluster,&value);
	if (!ret) {
		XDEBUG_ERROR_2(0u,"OB@NDS : GetListFreeSpace :PpartStr = %s , reading from VFAT failed, cluster = %lu !!!!!", PpartStr,cluster);
		assert (ret);
		return XTVFS_ERROR;
	}
	if ( (i==numberOfFreeChunks) && (ClusterValue(value)==FREE_SPACE_LIST_TAIL) ) {
		/* Everything is ok, exit with the result */
		*totalSpaceList = totalSize;
		return XTVFS_SUCCEED;
	}
	else {
		XDEBUG_ERROR_4(0u,"OB@NDS : GetListFreeSpace :PpartStr = %s , Loop failed, i=%lu, numberOfFreeChunks=%lu,last cluster=%lu !!!!!",
		     	      PpartStr,i,numberOfFreeChunks,cluster);
		assert ((i==(numberOfFreeChunks-1)) && (ClusterValue(cluster)==FREE_SPACE_LIST_TAIL));
		return XTVFS_ERROR;
	}
}
/*---------------------------------------------------------------------------*/







