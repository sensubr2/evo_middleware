/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Cluster Buffer implementation

  !!!!! IMPORTANT !!!!
Currently ClusterBuffer component uses stream fat RAM buffer so 
it could be used only on init time.

  ===========================================================================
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
#endif /*__KERNEL__*/

/* project include files */
#include "xtvdisk.h"
#include "xtvhd.h"

#ifndef OWN_CLUSTER_BUFFER
#include "extmanager.h"
#include "extent.h"
#endif

#include "xtvfs_xdebug.h"

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("ClusterBuffer.c",XFS)


#define CLUSTERS_IN_BUFFER 6
typedef char CLUSTER[CLUSTER_SIZE];
#define BUFFER_SIZE (CLUSTER_SIZE * CLUSTERS_IN_BUFFER + BUFFER_ALIGNMENT - 1)
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
#ifdef OWN_CLUSTER_BUFFER
static char		s_Buffer[MAX_NUM_PHYS_PARTS][BUFFER_SIZE];
#else
static char		*s_Buffer[MAX_NUM_PHYS_PARTS] ;
#endif /*OWN_CLUSTER_BUFFER*/

static CLUSTER* s_ClusterBuffer[MAX_NUM_PHYS_PARTS] ; 
static char		s_BufferMask[MAX_NUM_PHYS_PARTS][CLUSTERS_IN_BUFFER] ;
static int	    s_BufferSize[MAX_NUM_PHYS_PARTS] ;
static int	    s_ClustersCount[MAX_NUM_PHYS_PARTS] ;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
void init_cluster_buffers(int ppartno)
{
	XDEBUG_DEFINE_FUNC(init_cluster_buffers);
	/* If (MAX_NUM_PHYS_PARTS == ppartno) init all p-part's data becuse it's FS initialization */
	if(MAX_NUM_PHYS_PARTS == ppartno){
		memset(s_Buffer,0,sizeof(s_Buffer));
		memset(s_ClusterBuffer,0,sizeof(s_ClusterBuffer));
		memset(s_BufferMask,0,sizeof(s_BufferMask));
		memset(s_BufferSize,0,sizeof(s_BufferSize));
		memset(s_ClustersCount,0,sizeof(s_ClustersCount));
	} else { 
		XERR_GO(IS_VALID_PPART_NUMBER(ppartno));
#ifdef OWN_CLUSTER_BUFFER
		memset(&s_Buffer[ppartno][0],0,BUFFER_SIZE);
#else
		s_Buffer[ppartno] = 0 ;
#endif /*OWN_CLUSTER_BUFFER*/
		s_ClusterBuffer[ppartno] = 0 ; 
		memset(&s_BufferMask[ppartno][0],0,CLUSTERS_IN_BUFFER) ;
		s_BufferSize[ppartno] = 0 ;
		s_ClustersCount[ppartno] = 0 ;
	}
XDEBUG_EXIT_POINT
	return;
}
XTVFSSTATUS XtvfsClusterBufferInit(int ppartno)
{
	XDEBUG_DEFINE_FUNC(XtvfsClusterBufferInit) /* automatically added */ 
#ifdef ENABLE_LP64_SUPPORT 
        intptr_t cluster_buffer_size, cluster_buffer_adress;
#else
	int cluster_buffer_size, cluster_buffer_adress;
#endif
	/* was buffer initialised (if it is not the first time ) */
	if(s_BufferSize[ppartno]) {
		return XTVFS_SUCCEED;	
	}
#ifdef OWN_CLUSTER_BUFFER
	s_BufferSize[ppartno] = BUFFER_SIZE;
#else
	/* Requested size*/
	s_BufferSize[ppartno] = CLUSTERS_IN_BUFFER*CLUSTER_SIZE;
    /*Ask for buffer to use- only stream area*/
	s_Buffer[ppartno] = (char*) GetFatCachePtrAndSize (ppartno,STREAM_PARTITION,&s_BufferSize[ppartno]); 
	if(s_Buffer[ppartno] == ((char*)WRONG_HANDLE)){
		XDEBUG_ERROR_0(0u," XtvfsClusterBufferInit: GetGeneralUseBuffer failed !!!!! ");
		return XTVFS_E_NO_MEM;
	}
#endif /*OWN_CLUSTER_BUFFER*/
	
#ifdef ENABLE_LP64_SUPPORT
        cluster_buffer_adress = ((intptr_t)s_Buffer[ppartno] + BUFFER_ALIGNMENT - 1) & ~(BUFFER_ALIGNMENT - 1);
        s_ClusterBuffer[ppartno] = (CLUSTER*)cluster_buffer_adress;
        cluster_buffer_size = s_BufferSize[ppartno] - (cluster_buffer_adress - (intptr_t)s_Buffer[ppartno]);
#else
	cluster_buffer_adress = ((int)s_Buffer[ppartno] + BUFFER_ALIGNMENT - 1) & ~(BUFFER_ALIGNMENT - 1);
	s_ClusterBuffer[ppartno] = (CLUSTER*)cluster_buffer_adress;
	cluster_buffer_size = s_BufferSize[ppartno] - (cluster_buffer_adress - (int)s_Buffer[ppartno]);
#endif    
	s_ClustersCount[ppartno] = cluster_buffer_size / CLUSTER_SIZE;
	if(s_ClustersCount[ppartno] > CLUSTERS_IN_BUFFER) {
		s_ClustersCount[ppartno] = CLUSTERS_IN_BUFFER;
	}
	if(s_ClustersCount[ppartno] < CLUSTERS_IN_BUFFER){
		XDEBUG_ERROR_2(0u," XtvfsClusterBufferInit: ppartno = %d ,s_ClustersCount = %d!!!!! ", ppartno,s_ClustersCount[ppartno]);
		assert(s_ClustersCount[ppartno] == CLUSTERS_IN_BUFFER);
		return XTVFS_E_NO_MEM;
	}
	memset(&s_BufferMask[ppartno][0], 0, CLUSTERS_IN_BUFFER/*sizeof(s_BufferMask)*/);
	return XTVFS_SUCCEED;
}

/*---------------------------------------------------------------------------*/
void* XtvfsGetClusterBuffer(int ppartno,int clustersCount)  
/*!<
  \Description: allocates buffer of size 32k * clustersCount, alligned for DMA IO
  \Parameters: 
        \- ppartno : Physical partition number
		\- clustersCount : Number of clusters to allocate
	    \Returns: pointer on allocated buffer on success
			0 on failure
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XtvfsGetClusterBuffer)
	int start_run, run_size, j;
	if(!s_ClusterBuffer[ppartno]){
		XDEBUG_ERROR_1(0u," XtvfsGetClusterBuffer: ppartno = %d, s_ClusterBuffer = 0 !!!!! ",ppartno);
		assert(s_ClusterBuffer[ppartno]);
		return 0;
	}
	if(clustersCount <= 0){
		XDEBUG_ERROR_1(0u," XtvfsGetClusterBuffer: clustersCount = %d !!!!! ", clustersCount);
		assert(clustersCount > 0);
		return 0;
	}
	for(start_run = 0; start_run <  s_ClustersCount[ppartno]; start_run+=run_size){
		run_size = 1;
		if(s_BufferMask[ppartno][start_run]) {
			continue;	/* not free - search next */
		}
		/* found free. Check existence of sufficient number of contigues free */
		for(run_size = 1; (run_size < clustersCount) && (!s_BufferMask[ppartno][start_run + run_size]); run_size++);		/* empty loop body */
		if(run_size == clustersCount){		/* found !!, mark clusters as buisy */
			for(j = 0; j < clustersCount; j++){
				s_BufferMask[ppartno][start_run + j] = 1;
			}
			return (void*) (s_ClusterBuffer[ppartno] + start_run);
		}
		run_size++;
	}
	return 0;  /* not found */
}


/*---------------------------------------------------------------------------*/
void XtvfsFreeClusterBuffer(int ppartno,void* buffer, int clustersCount)		 
/*!<
  \Description: frees buffer, allocated with XtvfsGetClusterBuffer 
  \Preconditions: 
	\ buffer was allocated by XtvfsGetClusterBuffer 
	\ clustersCount > 0
  \Parameters: 
      \- ppartno : Physical partition number
      \- buffer : buffer to free
	  \- clustersCount : number of clusters to free
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(XtvfsFreeClusterBuffer) /* automatically added */ 
	int offset, res, start_index, idx;
	/* check preconditions */
	if(!s_ClusterBuffer[ppartno]){
		XDEBUG_ERROR_1(0u," XtvfsFreeClusterBuffer: ppartno = %d ,s_ClusterBuffer = 0 !!!!! ",ppartno);
		assert(s_ClusterBuffer[ppartno]);
		return;
	}
	if(clustersCount <= 0){
		XDEBUG_ERROR_1(0u," XtvfsFreeClusterBuffer: clustersCount = %d !!!!! ", clustersCount);
		assert(clustersCount > 0);
		return;
	}

	offset = (char*)buffer - (char*)s_ClusterBuffer[ppartno];
	if(offset < 0){
		XDEBUG_ERROR_1(0u," XtvfsFreeClusterBuffer: offset = %d !!!!! ", offset);
		assert(offset >= 0);
		return;
	}

	res = offset % CLUSTER_SIZE;

	if(res){
		XDEBUG_ERROR_3(0u," XtvfsFreeClusterBuffer: buffer = %p, offset = 0x%x, res = 0x%x !!!!! ",
			buffer, offset, res);
		assert(!res);
		return;
	}

	start_index = offset/CLUSTER_SIZE;

	if(start_index + clustersCount > s_ClustersCount[ppartno]){
		XDEBUG_ERROR_4(0u," XtvfsFreeClusterBuffer: ppartno = %d,(start_index = %d) + (clustersCount = %d) > s_ClustersCount = %d!!!!! ",
			ppartno,start_index, clustersCount, s_ClustersCount[ppartno]);
		return;
	}
	/* free clusters */
	for(idx = start_index + clustersCount - 1; idx >= start_index; idx--){
		s_BufferMask[ppartno][idx] = 0;
	}
}

/*---------------------------------------------------------------------------*/
void XtvfsClusterBufferFreeAll(void)
/*!<
  \Description: Free all cluster buffers
\*---------------------------------------------------------------------------*/
{
	init_cluster_buffers(MAX_NUM_PHYS_PARTS);
}

