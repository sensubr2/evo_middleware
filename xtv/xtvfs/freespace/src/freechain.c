/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Extent In/Out utilities (Requests and Releases Extent semaphore).
      Make sure to uese them always before using the extent data.

   Project:		XTV
   Module:		XTVFS
   File:		FreeChain.c

  ===========================================================================
  VSS file:    $Workfile: FreeChain.c $    $Revision: 33 $
  VSS last change:    $Author: Szak $    $Date: 8/04/04 17:48 $    $Modtime: 8/04/04 12:34 $

\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <assert.h>
#include <string.h>
#else
#include <linux/string.h>
#endif /* __KERNEL__*/

/* project include files */
#include "xtvdisk.h"
#include "freespace.h"
#include "xporting.h"
#include "inout.h"
#include "xtvfspower.h"
#include "xtvfstask.h"
#include "xtvfsdeltask.h"
#include "xtvfsfreespace.h"
#include "xtvfstask.h"
#include "xtvfs_xdebug.h"
#include "XtvfsMessageMultiContainer.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("freechain.c",XFS)


#ifdef DEBUG
#define DEL_TASK_QUEUE_COUNTER_MOD  5
#endif

typedef struct _FREE_CHAIN_STEP_PARAMETERS {
	LPARTITION *plpart ; 
	CLUSTERTYPE cluster ;
	CLUSTERTYPE lastCluster ;
	XULONG		msd_device_id;
	unsigned long	mount_count;  /* the counter of mount operation on phpart */
	int			ppartno ;  /* ppartno is sent in the message, in order to make sure we do not dereference a NULL point
								if plpart->phpart is NULL'ed between the sending of the message and the handling of the 
								message, we have problems calculating the correct ppartno. Therefore, we send it in 
								the message to avoid troubles. 
						   */
} FREE_CHAIN_STEP_PARAMETERS; 


/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const int g_StreamAllocationUnit;

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int s_BackgroundFreeChainBuisyCount[MAX_NUM_PHYS_PARTS];		/* Count of free chain tasks in the queue */
static int s_BackgroundFreeChainBuisyCountOverflow = 0;     /* Number of lost messages because queue overflow */
static unsigned long s_ExpectedAdditionalSpace[MAX_NUM_PHYS_PARTS];     /* Count of disk space in the queue */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
void HandleFreeChain(void* data)  ; 
XTVFSSTATUS XtvfsFreeChainStep(LPARTITION *plpart ,CLUSTERTYPE cluster, CLUSTERTYPE lastCluster); 

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void init_freechain_data(int ppartno)
/*!<
  \Description: Init the data of freechain.
  \Parameters:  In : ppartno. physical partition number
  \Returns: 
\*===========================================================================*/

{
	XDEBUG_DEFINE_FUNC(init_freechain_data) /* automatically added */ 
#ifdef XTVFS_TASK
	XDEBUG_ASSERT (TRUE == XTVFS_TASK_isDataSizeInBytesValid(sizeof(FREE_CHAIN_STEP_PARAMETERS))); 
#endif /*XTVFS_TASK */
	/* If (MAX_NUM_PHYS_PARTS == ppartno) init all p-part's data becuse it's FS initialization */
	if(MAX_NUM_PHYS_PARTS == ppartno){
	   memset(s_BackgroundFreeChainBuisyCount,0,sizeof(s_BackgroundFreeChainBuisyCount));  
	   s_BackgroundFreeChainBuisyCountOverflow = 0; 
	   memset(s_ExpectedAdditionalSpace,0,sizeof(s_ExpectedAdditionalSpace));  
   }
   else if(IS_VALID_PPART_NUMBER(ppartno)){
       s_ExpectedAdditionalSpace[ppartno] = 0;
	   /*s_BackgroundFreeChainBuisyCount[ppartno] should not be reset here since we arrive here
	   	 when called from unmount and unbind and in these cases we might have messages in the 
	   	 deletion task container and we want the deletion task to get these messages and decide to 
	   	 not handle it (and not leave them in the container).
	   */
   }
   else{
		/*ppartno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS:init_freechain_data Given ppartno(= %d) is out of range. !!!!! ", ppartno);
	}

}
/*===========================================================================*/
void ZeroBackgroundFreeChainBuisyCount(int ppartno)
/*!<
  \Description: Zero s_BackgroundFreeChainBuisyCount.
	s_BackgroundFreeChainBuisyCount could get non-decreasing non zero value
	on deletion task queue overflow. It should forced to be 0 on reinit or to
	prevent too much warnings in debug output.
\*---------------------------------------------------------------------------*/
{
  s_BackgroundFreeChainBuisyCount[ppartno] = 0;
}
/*===========================================================================*/
int BackgroundFreeChainIsBuisy(void)
/*!<
  \Description: Gets the status of the deletion task queue.
  \Parameters:  None.
  \Returns: 0 if there is no delete message in the task queue, otherwise not 0
\*===========================================================================*/
{	
	int sumOfChains = 0;
	int i = 0;

	for (i = 0; i < MAX_NUM_PHYS_PARTS; i++){
		sumOfChains += s_BackgroundFreeChainBuisyCount[i];
	}

	return sumOfChains;
}
/*===========================================================================*/
int BackgroundFreeChainWasOverFlowed(void)
/*!<
  \Description: Gets the status of the deletion task queue overflow counter
  \Parameters:  None.
  \Returns: 0 if there was no overflow, otherwise not 0
\*===========================================================================*/
{
	return s_BackgroundFreeChainBuisyCountOverflow;
}
#ifdef XTVFS_TASK
/*===========================================================================*/
static void BackgroundFreeChain(LPARTITION *plpart, CLUSTERTYPE cluster, CLUSTERTYPE lastCluster)
/*!<
  \Description: Prepare delete message to delete the specified clusters chunk, and send it
                 to the deletion task.
  \Parameters:
	\- plpart      : in, Pointer to the LPARTITION structure.
	\- cluster     : in, The first cluster to clear.
	\- lastCluster : in, The last cluster to clear (not included)
  \Returns: None.
\*===========================================================================*/
{
	FREE_CHAIN_STEP_PARAMETERS free_chain_step_params; 
	XSTATUS      status = X_ERROR;
	int			counterUpdated = 0; 
	XDEBUG_DEFINE_FUNC(BackgroundFreeChain);
	
	XDEBUG_LOW_REPORT_3(0u, "ENTER: plpart=%p, cluster=%lu, lastCluster=%lu",
		plpart,
		cluster,
		lastCluster
		);

	/* check clusters are valid */
	XERR_GO (0 != cluster); 
	XERR_GO (cluster <= plpart->maxfindex);
	XERR_GO (lastCluster <= plpart->maxfindex); 

	free_chain_step_params.plpart = plpart; 
	free_chain_step_params.cluster = cluster ; 
	free_chain_step_params.lastCluster = lastCluster ; 
	free_chain_step_params.msd_device_id = plpart->phpart->msd_dev_id ; 
	free_chain_step_params.mount_count = plpart->phpart->mount_count ; 
	free_chain_step_params.ppartno = plpart->phpart->ppart_number ; 

	XDEBUG_LOW_REPORT_3(0u,"free chain step params:msd_dev_id=%lu, mount_count=%lu, ppartno=%d",
		free_chain_step_params.msd_device_id,
		free_chain_step_params.mount_count,
		free_chain_step_params.ppartno
		); 

	X_NDS_OS_Enter_Critical();
	s_BackgroundFreeChainBuisyCount[free_chain_step_params.ppartno]++;
	X_NDS_OS_Exit_Critical();
	counterUpdated = 1 ; 
	
	status = XTVFS_TASK_CallMe(HandleFreeChain,  (void*) &free_chain_step_params, 
								sizeof(FREE_CHAIN_STEP_PARAMETERS), free_chain_step_params.ppartno); 
	if(GetMessageQueueOverflowIsError()){			/* to avoid noise in tests log */
		XERR_GO(X_OK == status); 
	} else {
		XJMP_GO(X_OK == status);
	}


	status = X_OK ; 
XDEBUG_EXIT_POINT
	if ((X_OK != status) && (1 == counterUpdated)) {
		X_NDS_OS_Enter_Critical();
		s_BackgroundFreeChainBuisyCount[plpart->phpart->ppart_number]--;
		X_NDS_OS_Exit_Critical();	
	}
	XDEBUG_LOW_REPORT_1(0u, "EXIT: status=0x%x", status) ;
}
/*===========================================================================*/
XTVFSSTATUS XtvfsFreeChainStep(LPARTITION *plpart ,CLUSTERTYPE cluster, CLUSTERTYPE lastCluster)
/*!<
  \Description: Delete a cluster chunk in background, within a defined working time.
  \Parameters:
	\- pmessage : in, Pointer to the delete message.
  \Returns: XTVFS_SUCCEED on success, other on error.
\*===========================================================================*/
{
	FREE_CHAIN_STEP_PARAMETERS free_chain_step_params; 
	CLUSTERTYPE    nextcluster, firstCluster;
	CLUSTERTYPE  clusters_count = 0;
	XTVFSSTATUS    status = XTVFS_ERROR;
	int		       xstatus;
	unsigned long  refTime, passedTime=0;
	unsigned long  clusCount = 0;
	unsigned long  expectedSpace = 0;
    int            ppartno = MAX_NUM_PHYS_PARTS;

	XDEBUG_DEFINE_FUNC(XtvfsFreeChainStep); 


	XDEBUG_LOW_REPORT_3(0u, "XtvfsFreeChainStep start: cluster = %lu, lastCluster = %lu, plpart = 0x%p",
				cluster, lastCluster, plpart);

	/* Extract the data from the message */
	firstCluster = cluster;
	nextcluster  = lastCluster;

    ppartno = LPART_TO_PPART_NUMBER(plpart);

    /* If first cluster to clear is 0, exit with error */
	if( 0 == cluster){
		X_NDS_OS_Enter_Critical();
		s_BackgroundFreeChainBuisyCount[ppartno]--;
		X_NDS_OS_Exit_Critical();	
		XERR_RAISE(status, XTVFS_ERROR); 
	}
	/* Request for the XTVFS semaphores */
	OS_CLAIM_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
    /* We have the semaphores. Take the current time as a refference time */
	refTime = XtvCurrentTime();

	XDEBUG_LOW_REPORT_2(0u, "XtvfsFreeChainStep :ppartno = %d, refTime = %lu",ppartno,refTime);
    /* Start to clear the chain */
	while(cluster != lastCluster) {
        /* Before deleting the current entry in FAT, get the number of the next cluster in
		   the chain */
		nextcluster = pc_clnext(plpart , cluster);
		/* Clear the current cluster */
		pc_clrelease(plpart , cluster);
/*		XDEBUG_HIGH_REPORT_1(0u, "XtvfsFreeChainStep : cluster %lu released",cluster); */
		/* Increase the number of clusters released so far */
        clusCount ++;
#ifdef LOW_FREE_SPACE
		if(STREAM_PARTITION == LPART_TYPE(plpart)) {
			clusters_count++;
			/* Freed a whole chunk ? */
			if(nextcluster - cluster != 1) {
				/* Yes, Add the chunk to the free space list */
				FreeSpaceAdd(ppartno,firstCluster,	clusters_count);
				firstCluster = nextcluster;
				clusters_count = 0;
				/* Check if it is time to exit */
				if ( timePassed (refTime, DelTaskGetWorkTime(), &passedTime) )
					break;
			}
			else
				/* Not yet freed a whole chunk. Check if freed enough clusters before needs to
					check the time */
				if ( clusCount>= DelTaskGetMinClusters() ) {
					if ( (timePassed (refTime, DelTaskGetWorkTime(), &passedTime))  ||  (clusCount >= DelTaskGetMaxClustersInOneTime())  ) {
						FreeSpaceAdd(ppartno,firstCluster,	clusters_count);
						firstCluster = nextcluster;
						clusters_count = 0;
						break;
					}
				}
		}
#else
		if ( clusCount >= DelTaskGetMinClusters() ) {
			if ( timePassed (refTime, DelTaskGetWorkTime(), &passedTime) ) {
				firstCluster = nextcluster;
				break;
			}
		}
#endif
		cluster = nextcluster;
	} /* while */


	/* If there is last chunk that wasn't add to the free space list, add it now */
#ifdef LOW_FREE_SPACE
	if(clusters_count > 0)
		FreeSpaceAdd(ppartno,firstCluster,	clusters_count);		/* Add contiguous block to  free space */
#endif
	/* Reduce the number of clusters that were freed in this cycle from the total expected clusters waiting
	    to be freed */
	ReduceExpectedSpace (ppartno,clusCount);
    /* Release the XTVFS semaphores */
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
	/* If the acutal work time is too much, print an error message */
	if ( passedTime > (2*DelTaskGetWorkTime()) ) {
		XDEBUG_WARNING_3(0u, "XtvfsFreeChainStep : ppartno = %d, Elapsed time = %lu mSec, clusters cleared = %lu ",ppartno,passedTime,clusCount);
	}
	else {
		XDEBUG_LOW_REPORT_3(0u, "XtvfsFreeChainStep : ppartno = %d,Elapsed time = %lu mSec, clusters cleared = %lu",ppartno,passedTime,clusCount);
	}
	/* Check if we managed to free all the clusters in the chain */
	if(nextcluster != lastCluster) {
		/* No, so prepare and send message to the deletion task to continue from were we stopped */
#ifdef XTVFS_FULL_DEBUG
		if(STREAM_PARTITION == LPART_TYPE(plpart))
			XDEBUG_LOW_REPORT_3(0u, "XtvfsFreeChainStep end: ppartno = %d,nextcluster = %d, lastCluster = %d", ppartno,cluster, lastCluster);
#endif
		/* Check if number of cleared clusters in this work period is above the threshold */
		if ( clusCount < DelTaskGetMinClusters() ){
			XDEBUG_WARNING_3(0u," ppartno = %d,cleared %lu clusters < min required %lu !!!",
				ppartno,clusCount, DelTaskGetMinClusters());
			ARGSUSED_PVOID((PFVOID)plpart);/*avoid warning of empty body in an if-statement in release version*/
		}
		free_chain_step_params.plpart = plpart; 
		free_chain_step_params.cluster = nextcluster ; 
		free_chain_step_params.lastCluster = lastCluster ; 
		free_chain_step_params.msd_device_id = plpart->phpart->msd_dev_id ;
		free_chain_step_params.ppartno = plpart->phpart->ppart_number; 
		free_chain_step_params.mount_count = plpart->phpart->mount_count ;
		
		XDEBUG_LOW_REPORT_6(0u,"FreeChain Step: plpart=%p, cluster=%lu, lastCluster=%lu, msd_device_id=%lu, mount_count=%lu, ppartno=%d",
			free_chain_step_params.plpart, 
			free_chain_step_params.cluster, 
			free_chain_step_params.lastCluster,
			free_chain_step_params.msd_device_id, 
			free_chain_step_params.mount_count, 
			free_chain_step_params.ppartno
			); 

		xstatus = XTVFS_TASK_CallMe(HandleFreeChain,  (void*) &free_chain_step_params, 
									sizeof(FREE_CHAIN_STEP_PARAMETERS), free_chain_step_params.ppartno); 
		XERR_GO (X_OK == xstatus);
	}
	else {
		/* Yes, decrease the number of jobs waiting in the deletion task message queue */
		if(s_BackgroundFreeChainBuisyCount[ppartno] > 0) {
			X_NDS_OS_Enter_Critical();
			s_BackgroundFreeChainBuisyCount[ppartno]--;
			if ( s_BackgroundFreeChainBuisyCount[ppartno] == 0 ) {
				if ( s_ExpectedAdditionalSpace[ppartno] != 0 ) {
					/* Save its value for later printing (outside the semaphore) */
					expectedSpace = s_ExpectedAdditionalSpace[ppartno];
					s_ExpectedAdditionalSpace[ppartno] = 0;
				}
			}
			X_NDS_OS_Exit_Critical();
			if ( expectedSpace ) {
				XDEBUG_WARNING_2(0U, "XtvfsFreeChainStep : ppartno = %d,deletion counter = 0 but s_ExpectedAdditionalSpace = %lu",
					ppartno,expectedSpace);
			}
#ifdef DEBUG
			if ( !(s_BackgroundFreeChainBuisyCount[ppartno]%DEL_TASK_QUEUE_COUNTER_MOD) )
				XDEBUG_LOW_REPORT_2 (0u,"XtvfsFreeChainStep : ppartno = %d,Background task queue counter = %d",
					ppartno,s_BackgroundFreeChainBuisyCount[ppartno]);
#endif
		}
		else {
			assert(s_BackgroundFreeChainBuisyCount[ppartno] > 0);
		}
	}
	status = XTVFS_SUCCEED; 
	/* we want to know when the step takes too much time(200 msec) and hope that it will not be too often */
	if ( timePassed (refTime, 200, &passedTime) ){
		XDEBUG_WARNING_5(0u," ppartno = %d,cleared %lu clusters, "
				"min required %lu, passedTime = %lu, max work time = %lu",
			ppartno,clusCount, DelTaskGetMinClusters(), passedTime, DelTaskGetWorkTime());
		passedTime = passedTime; /* to avoid warning */
	}

XDEBUG_EXIT_POINT

	XDEBUG_LOW_REPORT_1(0u,"XtvfsFreeChainStep ended, status = 0x%x", status); 
	return status ;
}
#endif /*  XTVFS_TASK */

/*===========================================================================*/
void ForegroundFreeChain(LPARTITION *plpart, CLUSTERTYPE cluster, CLUSTERTYPE lastCluster)
/*!<
  \Description: Delete the cluster chunk in foreground.
  \Parameters:
	\- plpart      			: in, Pointer to the LPARTITION structure.
	\- cluster     			: in, The first cluster to clear.
	\- lastCluster 			: in, The last cluster to clear (not included)
  \Returns: None.
\*===========================================================================*/
{
	CLUSTERTYPE nextcluster, firstCluster = cluster;
	CLUSTERTYPE clusters_count = 0;
    int         ppartno;
	XDEBUG_DEFINE_FUNC(ForegroundFreeChain);
	
	/* check clusters are valid */
	XERR_GO (0 != cluster); 
	XERR_GO (cluster <= plpart->maxfindex);
	XERR_GO (lastCluster <= plpart->maxfindex);

	ppartno = LPART_TO_PPART_NUMBER(plpart);

	while(cluster != lastCluster) {
		nextcluster = pc_clnext(plpart , cluster);
		pc_clrelease(plpart , cluster);
#ifdef LOW_FREE_SPACE

		if(STREAM_PARTITION == LPART_TYPE(plpart)) {
			clusters_count++;
			if(nextcluster - cluster != 1) {
				FreeSpaceAdd(ppartno,firstCluster,clusters_count);		/* Add contiguous block to  free space */
				firstCluster = nextcluster;
				clusters_count = 0;
			}
		}
#endif
		cluster = nextcluster;
	}
#ifdef LOW_FREE_SPACE
	if(clusters_count > 0) {
		FreeSpaceAdd(ppartno,firstCluster,	clusters_count);		/* Add contiguous block to  free space */
	}
#endif

XDEBUG_EXIT_POINT
	return;
}
/*===========================================================================*/
void FreeChain(LPARTITION *plpart, CLUSTERTYPE cluster, CLUSTERTYPE lastCluster, XI64 *xChainSize)
/*!<
  \Description: Free stream clusters chain in foreground or background (according to
                 pre-compiled definitions).
  \Parameters:
	\- plpart      : in, Pointer to the LPARTITION structure.
	\- cluster     : in, The first cluster to clear.
	\- lastCluster : in, The last cluster to clear (not included)
	\- xChainSize  : in, The size (in bytes) of the chain.
  \Returns: None.
\*===========================================================================*/
{
#ifdef XTVFS_TASK
	int ppartno;
		
#endif
	XDEBUG_DEFINE_FUNC(FreeChain) /* automatically added */ 
	
	/* check clusters are valid */
	XERR_GO (0 != cluster); 
	XERR_GO (cluster <= plpart->maxfindex);
	XERR_GO (lastCluster <= plpart->maxfindex);

#ifdef XTVFS_TASK
	ppartno = LPART_TO_PPART_NUMBER(plpart);

	/* background deletion only for stream partition and only if deletion task exist */
	if(STREAM_PARTITION == LPART_TYPE(plpart)) {
		/* Stream file. Add its size to expected additional disk free space */
		if ( !XI64Negative (xChainSize) ) {
			AddExpectedSpace (ppartno,xChainSize);
		}
#ifdef DEBUG
		else {
			XDEBUG_ERROR_4(0u,"OB@NDS : FreeChain :ppartno = %d, Got negative chain size = %s, cluster = %lu, lastCluster = %lu !!!!!",
				ppartno,XI64ToChar (xChainSize), cluster, lastCluster);
		}
#endif
		BackgroundFreeChain(plpart, cluster, lastCluster);
	}
	else { /* Data partition */
		ForegroundFreeChain(plpart, cluster, lastCluster);
	}
#else  
		ARGSUSED_PVOID((PFVOID)xChainSize);
		ForegroundFreeChain(plpart, cluster, lastCluster);
#endif /*XTVFS_TASK */

XDEBUG_EXIT_POINT
	return;
}

/*===========================================================================*/


/**********************************************************************************************/
/* Functions to handle the expected disk free space (Expect to be freed by the deletion task) */
/**********************************************************************************************/

/*===========================================================================*/
void AddExpectedSpace (int ppartno,XI64 *xSize)
{
	XDEBUG_DEFINE_FUNC(AddExpectedSpace)

    XI64          xSizeRounded, xBytesPerCluster;
	long          high;
	unsigned long sizeInClusters;
	
        /* Convert the size in bytes to size in clusters, rounded up to an integer number of clusters */
	XI64SetLong (&xBytesPerCluster, 0L, (((XULONG)g_StreamAllocationUnit)*512));
#ifdef USE_64DIV
	/* Convert the size in bytes to size in clusters, rounded up to an integer number of clusters */
	XI64Div (&xSizeRounded, xSize, &xBytesPerCluster);
	XI64GetLong (&xSizeRounded, &high, &sizeInClusters);
#else
	XI64ShiftR (&xSizeRounded, xSize, 9);
	XI64GetLong (&xSizeRounded, &high, &sizeInClusters);
	assert(high == 0);
	sizeInClusters /= g_StreamAllocationUnit;
	XI64SetLong (&xSizeRounded, high, sizeInClusters);
#endif /* def USE_64DIV */

    if (high) {
		XDEBUG_ERROR_2(0u, "ppartno (= %d),high (= %ld) != 0 !!!!!",ppartno,high);
		assert (!high);
	}
	/* Chek if needs to round up */
	XI64Mul (&xSizeRounded, &xSizeRounded, &xBytesPerCluster);
	if ( !XI64Equal(xSize, &xSizeRounded) ) {
		/* The real size is bigger than the rounded down size, so add 1 more cluster */
		sizeInClusters ++;
	}
#ifdef DEBUG
	XDBG_Printf ("OB@NDS : AddExpectedSpace :ppartno = %d , s_ExpectedAdditionalSpace = %u, sizeInClusters = %u\n",
		ppartno,s_ExpectedAdditionalSpace[ppartno], sizeInClusters);
#endif
	/* Add the size to the total expected additional disk space */
	X_NDS_OS_Enter_Critical();
	s_ExpectedAdditionalSpace[ppartno] += sizeInClusters;
	X_NDS_OS_Exit_Critical();
}
/*===========================================================================*/
void ReduceExpectedSpace (int ppartno,unsigned long clustersCount)
{
	XDEBUG_DEFINE_FUNC(ReduceExpectedSpace) /* automatically added */ 
	unsigned long expectedSpace = 0;

#ifdef DEBUG
	XDBG_Printf ("OB@NDS : ReduceExpectedSpace :ppartno = %d, s_ExpectedAdditionalSpace = %u, clustersCount = %u\n",
		ppartno,s_ExpectedAdditionalSpace[ppartno], clustersCount);
#endif
	/* Check if from some reason the expected additional disk free space is less than the number
	    of clusters that were freed */
	X_NDS_OS_Enter_Critical();
	if ( s_ExpectedAdditionalSpace[ppartno] < clustersCount ) {
		/* Save the number for later printing */
	    expectedSpace = s_ExpectedAdditionalSpace[ppartno];
		s_ExpectedAdditionalSpace[ppartno] = 0;
	}
	else {
		s_ExpectedAdditionalSpace[ppartno] -= clustersCount;
	}
	X_NDS_OS_Exit_Critical();
	/* Check if an error was occured, and print it (outside the semaphores) */
	if ( expectedSpace ) {
		XDEBUG_ERROR_3(0u,"OB@NDS : ReduceExpectedSpace :ppartno = %d, s_ExpectedAdditionalSpace (=%lu) < clustersCount (=%lu) !!!!!",
			ppartno,expectedSpace, clustersCount);
		ASSERT_OR_PRINT_NO_DISK (expectedSpace >= clustersCount );
	}
	return;
}
/*===========================================================================*/
unsigned long GetExpectedSpace (int ppartno,unsigned long totalClusters, unsigned long freeClusters)
/*!<
  \Description: Gets the number of expected additional disk free space.
                If the sum of the expected additional disk free space and the free clusters is
				 bigger than the total clusters, print an error message and update the expected
				 additional disk free space.
				 If totalClusters == 0 - just returns the expected additional clusters
				  w/o checking the values.
  \Parameters:
        \- ppartno       : in, physical partition number
		\- totalClusters : in, Total clusters in the partition.
		                       If 0 - no values check is done.
		\- freeClusters  : in, Total number of free clusters in the partition.
  \Returns: Number of expected additional disk free space (in clusters).
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(GetExpectedSpace) /* automatically added */ 
	unsigned long expectedSpace;
    
	/*Check that physical partition number is at valid range*/
	if(!IS_VALID_PPART_NUMBER(ppartno)){
		/*ppartno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS:GetExpectedSpace Given ppartno(= %d) is out of range. !!!!! ", ppartno);
		assert(0);
		/*Must return something...*/
		return(0);
	}

	expectedSpace = s_ExpectedAdditionalSpace[ppartno];
#ifdef DEBUG
	XDBG_Printf ("OB@NDS : GetExpectedSpace : ppartno = %d, s_ExpectedAdditionalSpace = %u, freeClusters = %u, totalClusters = %u\n",
		ppartno,expectedSpace, freeClusters, totalClusters);
#endif
	/* If totalClusters = 0, just return the expected space */
	if ( totalClusters == 0 ) {
		return s_ExpectedAdditionalSpace[ppartno]; 
	}
	/* Validate that the sum of expected free space and real free space is not more than the total size */
	if((expectedSpace + freeClusters) > totalClusters) {
		XDEBUG_ERROR_4(0u,"OB@NDS : GetExpectedSpace :ppartno (= %d), s_ExpectedAdditionalSpace (= %lu) + freeClusters (= %lu) > totalClusters (= %lu) !!!!!",
		              ppartno,expectedSpace, freeClusters, totalClusters);
		assert ( (expectedSpace + freeClusters) <= totalClusters);
		X_NDS_OS_Enter_Critical();
        s_ExpectedAdditionalSpace[ppartno] = 0;
		X_NDS_OS_Exit_Critical();
	}
	return s_ExpectedAdditionalSpace[ppartno]; 
}

#undef FNAME_
#define FNAME_ "FreeChainStepWithLock"
#undef FTIME_
#define FTIME_ FreeChainStepWithLock_Time_

#ifdef XTVFS_TASK
static XTVFSSTATUS FreeChainStepWithLock(int ppartno, FREE_CHAIN_STEP_PARAMETERS *freeChainStepParams)
{
	unsigned long  	FTIME_;
	XTVFSSTATUS 	status = XTVFS_ERROR; 
	XDEBUG_DEFINE_FUNC(FreeChainStepWithLock); 
	/* No operations can be done on the partition while deleting.*/
	In_NoPowerCheck(PPARTNO_TO_DISKNO(ppartno));
	/* 
	   If a partition was unmounted and connected again, we need to know about it. 
	   msd_dev_id is growing after rebind.
	   mount_count is growing after remount/format.
	   So if msd_dev_id/mount_count of the message is different from the current 
	   physical partition, we must not free the chain and we need to reduce the 
	   busy counter, as the task ends. 
	   In addition we must make sure the partition is mounted. If XTVFS_Unmount
	   was called but XTVFS_Unbind was not the lpartition and phparitition are still
	   allocated but we cannot delete so we must check the parition is indeed mounted.
	*/

	if (	(NULL != freeChainStepParams->plpart->phpart) 
		&&  (freeChainStepParams->plpart->phpart->msd_dev_id == freeChainStepParams->msd_device_id)
		&&  (freeChainStepParams->plpart->phpart->mount_count == freeChainStepParams->mount_count)
		&&  (IS_OPEN_PPART(LPART_TO_PPART_NUMBER(freeChainStepParams->plpart)))
	) 
	{
		status = XtvfsFreeChainStep(
			freeChainStepParams->plpart,
			freeChainStepParams->cluster,
			freeChainStepParams->lastCluster);
	} else {
		XDEBUG_WARNING_2(0u,"unmount has occurred. freeChainStepParams: msd device id = %lu, mount count = %lu",
						 freeChainStepParams->msd_device_id,
						 freeChainStepParams->mount_count); 
		if (NULL != freeChainStepParams->plpart->phpart)
		{
			XDEBUG_WARNING_2(0u,"phpartParams: msd device id = %lu, mount count = %lu",
						 freeChainStepParams->plpart->phpart->msd_dev_id,
						 freeChainStepParams->plpart->phpart->mount_count); 
		}
		X_NDS_OS_Enter_Critical();
		s_BackgroundFreeChainBuisyCount[ppartno]--; 
		X_NDS_OS_Exit_Critical();
	}
	Out(ppartno,FNAME_,  FTIME_);
#ifdef __KERNEL__
	if(XTVFS_SUCCEED == status){
		XtvfsFlushPageCache(ppartno);
	}
#endif
	return status;
}

/*===========================================================================*/
void HandleFreeChain(void* data)  
/*!<
  \Description: Handles the event a free chain message was in the queue
  \Parameters:  
  \- message		in , the message as read from the queue
  \Returns: the status of the opertion. 
\*---------------------------------------------------------------------------*/

{
	FREE_CHAIN_STEP_PARAMETERS free_chain_step_params; 
	XTVFSSTATUS status = XTVFS_ERROR; 
	XDEBUG_DEFINE_FUNC(HandleFreeChain); 

	ARGSUSED_INT(status);
	XDEBUG_LOW_REPORT_1(0u, "Enter: 0x%p", data);
	memcpy(&free_chain_step_params, data, sizeof(FREE_CHAIN_STEP_PARAMETERS)); 
	XDEBUG_LOW_REPORT_3(0u,"plpart=0x%p, cluster=%lu, lastCluster=%lu",free_chain_step_params.plpart, free_chain_step_params.cluster, free_chain_step_params.lastCluster); 

	status = FreeChainStepWithLock(free_chain_step_params.ppartno, &free_chain_step_params);

	XDEBUG_LOW_REPORT_1(0u, "Exit: status=0x%x",status);
}
#endif /*XTVFS_TASK*/

