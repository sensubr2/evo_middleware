/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  	Project:		XTV
	Module:			XTVFS
	File:           FreeSpace.c
  
  ===========================================================================
  \Implementation details: 
Free space management for stream virtual partition.
 
In FAT 32 FAT entry is really 28-bit entry. The high 4 bits are not used and always are 0.
Free cluster is designated by entry = 0.
 
We extend designation of free cluster to get bidirectional list of free contiguous blocks: 
every entry with 4 high bits != 0 will designate free cluster.
It could be presented as:
struct{
	unsigned int type : 4;
	unsigned int next : 28;
}
 
Used cluster is always of REGULAR type.
We will add to list only contiguous blocks of two or more clusters.
There are two reasons for it:
1. Sky+ always allocates 2 clusters for record.
2. For double linked list entry we need minimum 2 32 bit numbers: (PREVIOUS, NEXT).
 
The singular (one cluster) entry could be generated on truncating file at the end of the recording. 
It could be added to other contacting it free block. The resulting block, will be of size two or bigger
and will be added to the list.  
The singular free cluster is of REGULAR type and is not in the list.
Two cluster block looks like (PREVIOUS, NEXT)
3 cluster block looks like (PREVIOUS, SIZE, NEXT)
bigger block looks like (PREVIOUS, SIZE, [REGULAR], SIZE, NEXT)
where [] means  0 or more clusters.

To enable increasing order of the free list we transform it to hash by addition of 
hash table s_FreeListHashTable with index FAT page number. There are 3 functions to
work with the hash:
HashTableUpdateOnValueAdd,
HashTableUpdateOnValueDelete,
HashTableUpdateOnValueIncrease,

The sequence of calling the functions is:
File deletion / GC :
FreeSpaceAddWithoutLock
	Add2Left 	// Try to join to left existing chunk
Add2Right	// Try to join to right existing chunk
	If contact
		HashTableUpdateOnValueDelete	//delete the right neighbor from hash table, if it is there
HashTableUpdateOnValueAdd 		//	Add the new/joined entry to hash table, if it minimal on the page
WriteEntry	/ / Write/Update the new/joined entry in the free space list


File allocation:
FreeSpaceTake
	If after allocation left in chunk less than 2 free cluster
		HashTableUpdateOnValueDelete	// Remove the chunk from the hash table
		Connect	// Remove the chunk from the free space list
	Else
		HashTableUpdateOnValueIncrease	// Update the hash table  according  to the remaining chunk
		Connect	// Update the links between the remaining chunk to the chunk's previous chunk
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#else 
#include <linux/kernel.h>
#include <linux/string.h>
#endif /*ndef __KERNEL__*/

/* project include files */
#include "xtvdisk.h"
#include "freespace.h"
#include "xtvfssem.h"
#include "extent.h"
#include "xtvfstest.h"
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("freespace.c",XFS)

#define HEAD            0							/* The head of free blocks list */
#define TAIL            1                           /* the last block in the chain points to TAIL. Don't forget to check, that it is in the FAT area */

#define WRONG_CLUSTER	((unsigned long)(-1))
#define START_CLUSTER   2                           /* First available cluster */

#define LEFT_CONTACT        0x1                     /* New free space chunk is contacts with exisitng left (previous) chunk */              
#define NO_LEFT_CONTACT     0
#define RIGHT_CONTACT       0x2                     /* New free space chunk is contacts with exisitng right (next) chunk */              
#define NO_RIGHT_CONTACT    0
#define NO_CONTACTS         (NO_LEFT_CONTACT+NO_RIGHT_CONTACT)
#define LEFT_RIGHT_CONTACTS (LEFT_CONTACT+RIGHT_CONTACT)
#define DISTANCE(a, b)		( a > b ? (a - b) : (b - a))
#define SINGLES_COUNT_INCREASE {s_SinglesCount[ppartno]++;}
#define FAT_INDEX_ARRAY_SIZE 11200
		/* 11200 -> 16 TB (max. under Linux 32); 1400 = 2 TB */
#define FREE_LIST_HASH_FUNCTION(clusterToFind) (clusterToFind / FAT_ELEMENTS_IN_PAGE)
#define NO_FREE_CHUNK_START_ON_PAGE 0
typedef struct
{
	CLUSTERTYPE		size;			/* free entry size */
	CLUSTERTYPE		first;			/* free entry start cluster */
	CLUSTERTYPE		previous;		/* previous entry last cluster */
	CLUSTERTYPE		next;			/* the first cluster of the next entry */
}
EntryConfiguration;

#ifndef FUSION 
#define STATIC
#else
#define STATIC static
#endif
/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
extern const char *freespc_ver_version_str; 

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int           s_FreeSpaceSemInitialized[MAX_NUM_PHYS_PARTS] ;
static unsigned long s_SinglesCount[MAX_NUM_PHYS_PARTS]; /* Counter of single free clusters */
static unsigned long s_PreorderSize[MAX_NUM_PHYS_PARTS] ;  /* 256 clusters are about 1/3 GB */
static unsigned long s_FreeListHashTable[MAX_NUM_PHYS_PARTS][FAT_INDEX_ARRAY_SIZE]; /* the min. free cluster on the FAT page (1024 entries = 4K) */

XtvfsSemDefine(Free,MAX_NUM_PHYS_PARTS);                    /* Define FreeSpace semaphore      */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void        Connect(int ppartno,CLUSTERTYPE	previous,CLUSTERTYPE next);
static XTVFSSTATUS WriteEntry(int ppartno,unsigned long firstCluster, unsigned long clustersCount,
					   unsigned long previous, unsigned long next);
static XTVFSSTATUS FreeSpaceTake(EntryConfiguration* pentry, unsigned long	clustersCount,
						  LPARTITION *plpart_stream);
static XTVFSSTATUS Add2Left(int ppartno,CLUSTERTYPE* pfirstCluster, CLUSTERTYPE* pclustersCount,
							CLUSTERTYPE* pprevious, CLUSTERTYPE* pnext);
static XTVFSSTATUS Add2Right(int ppartno,CLUSTERTYPE firstCluster, CLUSTERTYPE*	pclustersCount,
							 CLUSTERTYPE* pprevious, CLUSTERTYPE* pnext);
static XTVFSSTATUS FreeSpaceGetClusters(int ppartno,unsigned long* pclustersCount, unsigned long	anchorCluster,
										unsigned long first,unsigned long* pfirstCluster,
										EntryConfiguration*	preorderedEntry, int method);
static void        SinglesCountDecrWithoutLock(int ppartno);
static XTVFSSTATUS FreeSpaceAddWithoutLock(int ppartno,unsigned long firstCluster, unsigned long clustersCount, int b_order);
static void        FreeSpaceCheckWithoutLock(int ppartno,int b_equal);
static XTVFSSTATUS FreeFind(
	LPARTITION  *plpart_stream, /* in: stream partition */
	CLUSTERTYPE clusterToFind, 		/* in: cluster to find in free list*/
	int 		b_allocation,	/* 1 - allocation (get from free space), 0 - freeing (add to free space) */
	CLUSTERTYPE *prev, 			/* out: the cluster place start */
	CLUSTERTYPE *next			/* out: the cluster place end */
	);

static XTVFSSTATUS FreeChunkFind(LPARTITION  *plpart_stream, CLUSTERTYPE clusterToFind,
									CLUSTERTYPE *pnextFreeCluster);
static XTVFSSTATUS HashTableUpdateOnValueDelete(LPARTITION *plpart_stream, CLUSTERTYPE cluster);
static XTVFSSTATUS HashTableUpdateOnValueIncrease(int ppartno, CLUSTERTYPE oldCluster, CLUSTERTYPE newCluster);
static XTVFSSTATUS HashTableUpdateOnValueAdd(int ppartno, CLUSTERTYPE cluster);
static XTVFSSTATUS NextFreeChunkStart(LPARTITION  *plpart_stream, CLUSTERTYPE current,
										CLUSTERTYPE *next);
static XTVFSSTATUS SetFreeListHashTableSlotValue(int ppartno, unsigned long pageNumber, unsigned long minFreeCluster);
STATIC XTVFSSTATUS GetFreeListHashTableSlotValue(int ppartno, unsigned long pageNumber, unsigned long *pminFreeCluster);
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void FreeSpaceInit(int ppartno)
/*!<
  \Description: Initialize Free Space Manager :
   ppartno == MAX_NUM_PHYS_PARTS means general XTVFS init and other valid
   value means init of a certain physical partition.
   If it's XTVFS intialization reset all data arrays to zeroes.
       1.Single Counter.
	   2.s_PreorderSize.
	   3.FreeSpaceManager semaphore
	   4.FreeSpaceManager semaphore creation flag.
   If it's initialization of one physical partition
       1. Create FreeSpaceManager semaphore if needed.
       2. Initialize physical partition's single clusters counter.
	   3. Initialize physical partition's s_PreorderSize
  \Parameters: 
    \-ppartno  : in, physical partition number.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	int i = 0;
	XDEBUG_DEFINE_FUNC(FreeSpaceInit);

	/*If it's XTVFS intialization reset all data arrays to zeroes*/
	if(MAX_NUM_PHYS_PARTS == ppartno){
		XDBG_Printf("XTVFS:  %s \n", freespc_ver_version_str);
		memset(s_FreeListHashTable, 0, sizeof(s_FreeListHashTable));
		memset(s_SinglesCount,0,sizeof(s_SinglesCount));	
		memset(s_PreorderSize,0,sizeof(s_PreorderSize));	
		memset(s_FreeSpaceSemInitialized,0,sizeof(s_FreeSpaceSemInitialized));	
		for(i = 0 ; i < MAX_NUM_PHYS_PARTS;++i){
			if ( !s_FreeSpaceSemInitialized [i]) {
				/*reset semaphore entrance to 0*/
				XtvfsSemReset(Free,i);
			}
       	}
	}
	else if(IS_VALID_PPART_NUMBER(ppartno)){
		/*Initialize one specific physical partition for working*/
		if ( !s_FreeSpaceSemInitialized [ppartno]) {
			XtvfsSemInit(Free,ppartno);
			s_FreeSpaceSemInitialized[ppartno] = 1;
		}
		s_SinglesCount[ppartno] = 0;
		s_PreorderSize[ppartno] = 0;		
		memset(s_FreeListHashTable[ppartno], 0, sizeof(s_FreeListHashTable[ppartno]));
	}
	else{
		/*ppartno is not valid - out of range*/
		XDEBUG_ERROR_1(0u, "XTVFS:FreeSpaceInit Given ppartno(= %d) is out of range. ", ppartno);
	}
}
/*===========================================================================*/
void FreeSpaceUnInit(void)
{
	memset(s_FreeSpaceSemInitialized,0,sizeof(s_FreeSpaceSemInitialized));	
}
/*===========================================================================*/
void LinkFreeSpace(int ppartno)
/*!<
  \Description: Translates classic FAT to LinkedFreeFAT.
                Done when initialize Free Space Manager.
                
  \Parameters: 
    \-ppartno  : in, physical partition number
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(LinkFreeSpace) /* automatically added */ 
	LPARTITION  *plpart_stream = 0;
	PHPARTITION*	phpart = 0; 
	CLUSTERTYPE next = START_CLUSTER, clno = START_CLUSTER, old_next = START_CLUSTER;
	CLUSTERTYPE value, last;
	int res = FALSE;
	XULONG block_size_in_sec = 1;

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS LinkFreeSpace of ppartno(= %d) started\n",ppartno);
#endif  /* DEBUG */
	
	/* Get pointer to stream partition's structure */
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE); 
	if (! plpart_stream ) {
		XDEBUG_ERROR_1(0u,"XTVFS::LinkFreeSpace,ppartno = %d,XFAT Not supported on this HDD!!!!!",ppartno);
		return;
	}
	phpart = pc_getpprt(ppartno,TRUE); 
	XDEBUG_ASSERT(NULL != phpart); 
	if (phpart->isFourKLayout) {
		block_size_in_sec = 8;
	}

	memset(s_FreeListHashTable[ppartno], 0, sizeof(s_FreeListHashTable[ppartno]));
	/* Request for LOG_LPART (XFAT) semaphore */
	OS_CLAIM_LOG_LPART (SEM_INDEX(ppartno,STREAM_PARTITION));
	/* Request for Free Space Manager semaphore */
	XtvfsSemLock(Free,ppartno);
	/* Get last cluster number */
	last = plpart_stream->maxfindex + 1;
	/* Create empty list : */
	/* 1. HEAD : NEXT type cluster, pointed to TAIL */
	pc_pfaxx(plpart_stream, HEAD, MakeEntry(NEXT, TAIL));	
	/* 2. TAIL : PREVIOUS type cluster, pointed to HEAD */
	pc_pfaxx(plpart_stream, TAIL, MakeEntry(PREVIOUS, HEAD));	

    /* Get the first free cluster from the FAT */
	clno = pc_find_free_cluster(plpart_stream, next, last);
	/* Do loop on all free clusters */
	while(clno) {
		value = 0;
		/* Pass through all the contiguous free clusters in the FAT, in order to find the
		    last cluster in this chunk */
		next = clno;
		do{	
			next++;
			/* Get the value from the FAT in <next> position */
			res = pc_faxx(plpart_stream, next, &value); 
		}while(IsFree(value) && (next < last) && (res == TRUE));
		/* Calculate the free clusters chunk length */
		value = (next) - clno;
		if(value){
			/* 
			Add the chunk to the free clusters list 
			No need in ordering because we add them in increasing order
			*/
			FreeSpaceAddWithoutLock(ppartno,clno, value, 0);
		}
		/* Get the first free cluster in next chunk */
		if (res == FALSE) {
			/* One of the reason for failure in pc_faxx is bad sector in FAT1 & FAT2 in the same sector 
			(for 512 formatted disk) or in the same 8 sectors (for 4k formatted disk). 
			Thus, we want to increase "next" to cluster number in the next FAT sector (or 8 sectors).
			Each FAT sector represents 128 clusters*/
			old_next = next;
			old_next = old_next; /* self assign to avoid warning of unused varaible in release version */
			next = ((next + block_size_in_sec*128) / (block_size_in_sec*128)) * (block_size_in_sec*128);
			XDEBUG_ERROR_2(0u,"pc_faxx failed for next = %lu. Setting next to %lu", old_next, next);
		}
		clno = pc_find_free_cluster(plpart_stream, next, last);
	}
	/* Flush the VFAT to disk */
	pc_flushfat(ppartno,LPART_TYPE(plpart_stream));
    /* Release Free Space Manager semaphore */
	XtvfsSemUnlock(Free,ppartno);
	/* Release the LOG_LPART (XFAT) semaphore */
	OS_RELEASE_LOG_LPART(SEM_INDEX(ppartno,STREAM_PARTITION));
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS LinkFreeSpace of ppartno (= %d) finished\n",ppartno);
#endif  /* DEBUG */

}
/*===========================================================================*/
unsigned long GetSinglesCount(int ppartno)
/*!<
  \Description: Returns the number of single free clusters on disk.
  \Parameters: 
    \-ppartno  : in, physical partition number
  \Returns: Number of single free clusters on disk.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(GetSinglesCount) /* automatically added */ 
	if(!IS_VALID_PPART_NUMBER(ppartno)){
		/*ppartno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS:GetSinglesCount Given ppartno (= %d) is out of range. !!!!! ", ppartno);
		assert(0);
		/*Must return something...*/
		return 0;
	}
	return s_SinglesCount[ppartno];
}
/*===========================================================================*/
void FreeSpaceCheck(int ppartno,int b_equal)
/*!<
  \Description: Checks the Free Space Blocks (Clusters) List.
  \Parameters: 
    \- ppartno : in, physical partition number
	\- b_equal : in, Flag. If != 0, the following additional check will be done :
	             Total_free_space_in_list + SinglesCount =? LPART_known_free_cluster	

  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FreeSpaceCheck) /* automatically added */ 

#ifdef DEBUG
	XDBG_Printf("SZ@NDS FreeSpaceCheck started,ppartno = %d,b_equal = %d\n",ppartno,b_equal);
#endif  /* DEBUG */

    /*Check that physical partition number is at valid range*/
	if(!IS_VALID_PPART_NUMBER(ppartno)){
		/*ppartno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS:FreeSpaceCheck Given ppartno(= %d) is out of range. !!!!! ", ppartno);
		assert(0);
		return;
	}

    /* Request for the FreeSpaceManager semaphore. */
	XtvfsSemLock(Free,ppartno);
	/* Check the FreeSoace list */
    FreeSpaceCheckWithoutLock(ppartno,b_equal);
	/* Release the Free Space Manager semaphore */
	XtvfsSemUnlock(Free,ppartno);
#ifdef DEBUG
	XDBG_Printf("SZ@NDS FreeSpaceCheck(ppartno = %d) finished\n",ppartno);
#endif  /* DEBUG */
}
/*===========================================================================*/
XTVFSSTATUS FreeSpaceAdd(int ppartno,unsigned long firstCluster, unsigned long clustersCount)
/*!<
  \Description: Add contiguous blocks to  free space 
  \Parameters: 
    \- ppartno     : in, physical partition number
	\- firstSector : in, First sector lba of the free sectors.
	\- sectorCount : in, Number of contiguous free sectors.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FreeSpaceAdd) /* automatically added */ 
	XTVFSSTATUS  ret;

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS FreeSpaceAdd started,ppartno = %d , firstCluster = %u, clustersCount = %u \n",
		        ppartno,firstCluster, clustersCount);
#endif  /* DEBUG */
	/* Check function arguments */
	if (!firstCluster || !clustersCount) {
		XDEBUG_ERROR_3(0u,"OB@NDS : FreeSpaceAdd : bad arguments : ppartno = %d ,firstCluster = %lu, clustersCount = %lu !!!!!",
			ppartno,firstCluster, clustersCount);
		ASSERT_OR_PRINT_NO_DISK (firstCluster && clustersCount);
		return XTVFS_E_ARGUMENT;
	}
	/* Request for the FreeSpace Manager semaphore */
	XtvfsSemLock(Free,ppartno);
	/* Add the new free block to list */
	ret = FreeSpaceAddWithoutLock(ppartno,firstCluster,clustersCount, 1);
    /* Release FreeSpace Manager semaphore */
	XtvfsSemUnlock(Free,ppartno);
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS FreeSpaceAdd finished,ppartno = %d ret status = %d\n",ppartno,ret);
#endif  /* DEBUG */
    return ret;
}
/*===========================================================================*/
XTVFSSTATUS FreeSpaceAddSectors(int ppartno,XSECTOR firstSector, unsigned long sectorCount)
/*!<
  \Description: Add contiguous blocks to  free space 
  \Parameters: 
    \- ppartno     : in, physical partition number  
	\- firstSector : in, First sector lba of the free sectors.
	\- sectorCount : in, Number of contiguous free sectors.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FreeSpaceAddSectors) /* automatically added */ 
	LPARTITION      *plpart_stream = 0;
	unsigned long	firstCluster;
	unsigned long	clustersCount;
	XTVFSSTATUS     ret;

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS FreeSpaceAddSectors of ppartno = %d started, firstSector = "XSECTOR_FORMAT_STRING", sectorsCount = %u \n",
		ppartno,firstSector, sectorCount);
#endif  /* DEBUG */
    /* Check function arguments */
	if (!firstSector || !sectorCount) {
		XDEBUG_ERROR_3(0u,"OB@NDS : FreeSpaceAddSectors of ppartno = %d: bad arguments : firstSector = "XSECTOR_FORMAT_STRING", sectorCount = %lu !!!!!",
			ppartno , firstSector, sectorCount);
		assert (firstSector && sectorCount);
		return XTVFS_E_ARGUMENT;
	}
	/* Get pointer to stream partition's structure */
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE); 
	if (!plpart_stream ) {
		XDEBUG_ERROR_1(0u,"XTVFS::FreeSpaceAddSectors, ppartno = %d,XFAT is not supported on this HDD!!!!!",ppartno);
		return XTVFS_E_DEVICE;
	}
	/* Translate the firstSector lba to cluster number */
	firstCluster = pc_sec2cluster(plpart_stream, firstSector);
	/* Translate number of contiguous sectors to number of contiguous clusters */
	clustersCount = sectorCount / plpart_stream->secpalloc;
	assert(sectorCount == clustersCount * plpart_stream->secpalloc);
	/* Add the contiguous block to free space list */
	ret = FreeSpaceAdd(ppartno,firstCluster, clustersCount);		
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS FreeSpaceAddSectors of ppartno = %d finished, ret status = %d\n",ppartno,ret);
#endif  /* DEBUG */

	return ret;
}
/*===========================================================================*/
XTVFSSTATUS FreeSpaceGet(int ppartno ,unsigned long* pclustersCount, unsigned long	anchorCluster, 
						 unsigned long*	pfirstCluster, int method)
/*!<
  \Description: Get the first matched contiguous block from Free space list
				When method = PC_ALWAYS_TAKE_FIRST, take the first free chunk, even if it smaller then pclustersCount.
  \Parameters: 
    \- ppartno       : in, physical partition number  
	\- pclustersCount   : in,  Requested number of free contiguouses clusters
	                      out, actual number of contiguous clusters allocated.  
	\- anchorCluster : in,  Try to get free block near this cluster
	\- pfirstCluster : out, Cluster number of first cluster in the reserved free chunk.
	\- method : in, Allocation method.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FreeSpaceGet) /* automatically added */ 
	EntryConfiguration	preordered_entry = {0,0,0,0};
	CLUSTERTYPE         free_chunk_start = HEAD,  value = WRONG_CLUSTER, previous_free_chunk_end;
	LPARTITION          *plpart_stream;
	XTVFSSTATUS         ret = XTVFS_SUCCEED;

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS FreeSpaceGet started, ppartno = %d, clustersCount = %u, anchorCluster = %u \n",
		ppartno,*pclustersCount, anchorCluster);
#endif  /* DEBUG */
	/* Check function arguments */
	if (!*pclustersCount || !pfirstCluster ) {
		XDEBUG_ERROR_3(0u,"OB@NDS : FreeSpaceGet : bad arguments : ppartno = %d,clustersCount = %lu, pfirstCluster = %p !!!!!",
			ppartno,*pclustersCount, pfirstCluster);
		assert (*pclustersCount && pfirstCluster);
		return XTVFS_E_ARGUMENT;
	}

	/* Init output first free cluster number */
	*pfirstCluster = 0;
	/* Get pointer to Stream partition's structure */
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	if (!plpart_stream ) {
		XDEBUG_ERROR_1(0u,"XTVFS::FreeSpaceGet, ppartno = %d,XFAT is not supported on this HDD!!!!!",ppartno);
		return XTVFS_E_DEVICE;
	}
	/* If there are not enough free clusters, exit with error */
	if(plpart_stream->known_free_clusters < (long)*pclustersCount) {
		XDEBUG_ERROR_3(0u,"SZ@NDS !!!!! FreeSpaceGet:No free space, ppartno = %d,clustersCount = %lu, free = %ld !!!!! ",
					ppartno,*pclustersCount, plpart_stream->known_free_clusters);
		return XTVFS_E_NOSPC;
	}
	/* Check the FreeSpace list */ 
#ifdef XTVFS_FSM_CONFIG_FREE_SPACE_CHECK
	FreeSpaceCheck(ppartno,1);
#endif
	/* Request for the FreeSpace Manager semaphore */
	XtvfsSemLock(Free,ppartno);
	/* Check if anchorCluster specified, and within the limits */
	if( (anchorCluster > 1) && (anchorCluster < plpart_stream->maxfindex) ) {
		/* Yes, check if we have free space right next to this cluster */
		free_chunk_start = anchorCluster + 1;
		pc_faxx(plpart_stream, free_chunk_start, &value);
		      /* If we reached to valid free chunk. Try to allocate space from it */  
		      if(ClusterType(value) == PREVIOUS) {
		      	      ret = FreeSpaceGetClusters(ppartno, pclustersCount, anchorCluster, free_chunk_start, pfirstCluster, &preordered_entry, method);
			      if (ret != XTVFS_SUCCEED) { 
				      XDEBUG_ERROR_2(0u,"OB@NDS : FreeSpaceGet : Error while trying to allocate space next to anchorCluster,ppartno = %d, ret = %d !!!!!",ppartno,ret);
				      ASSERT_OR_PRINT_NO_DISK(ret == XTVFS_SUCCEED); 
				      XtvfsSemUnlock(Free,ppartno);
				      return ret;
			      }
		      }
               }
	/* If no chunk next to anchorCluster, or chunk is to small, try to find free space from the list */
	if(!*pfirstCluster) {
		ret = FreeFind(plpart_stream, anchorCluster, 1, &previous_free_chunk_end, &free_chunk_start);
		if ((TAIL == free_chunk_start ) || (ret != XTVFS_SUCCEED)){
			XDEBUG_ERROR_2(01u, " No free space: free_chunk_start = %lu, ret = 0x%x",
							free_chunk_start, ret);		 
			XtvfsSemUnlock(Free,ppartno);
			return XTVFS_E_NOSPC;
		}
		if (free_chunk_start > plpart_stream->maxfindex ) {
			XDEBUG_ERROR_3(0u,"OB@NDS : FreeSpaceGet :ppartno = %d, free_chunk_start (=%lu) > maxfindex = (%lu) !!!!!",
				ppartno, free_chunk_start, plpart_stream->maxfindex);
			assert(free_chunk_start <= plpart_stream->maxfindex);
			XtvfsSemUnlock(Free,ppartno);
			return XTVFS_ERROR;
		}
		/* allocate the required clustersCount from found free chunk */
		ret = FreeSpaceGetClusters(ppartno, pclustersCount, anchorCluster, free_chunk_start, pfirstCluster, &preordered_entry, method);
		if (XTVFS_SUCCEED != ret) {
			XDEBUG_ERROR_2(0u,"OB@NDS : FreeSpaceGet :ppartno = %d, Error while trying to allocate space from HEAD, ret = %x !!!!!",ppartno,ret);
			XtvfsSemUnlock(Free,ppartno);
			return ret;
		}
		/* If still didn't succeed with allocating the requested space, check if kept
		    a chunk that can be used now */
		if(!*pfirstCluster) {
			if(preordered_entry.first) {
				/* Set output : first cluster of requested chunk. */				   
				*pfirstCluster = preordered_entry.first;	
				/* Allocate the space */
				ret = FreeSpaceTake(&preordered_entry, *pclustersCount, plpart_stream);
				if (XTVFS_SUCCEED != ret ) {
					XDEBUG_ERROR_2(0u,"OB@NDS : FreeSpaceGet : ppartno = %d, Failed to allocate space from preordered_entry, ret = %d !!!!!",ppartno,ret);
					assert ( XTVFS_SUCCEED == ret);
					XtvfsSemUnlock(Free,ppartno);
					return ret;
				}

			} else {
				XDEBUG_ERROR_3(0u,"SZ@NDS !!!!! FreeSpaceGet:ppartno = %d, No free space, clustersCount = %lu, singles = %lu !!!!! ", ppartno, *pclustersCount, s_SinglesCount[ppartno]);
				XtvfsSemUnlock(Free,ppartno);
				return XTVFS_E_NOSPC;
			}
		}
	}
/*FreeSpaceCheckWithoutLock(0); */

#ifdef DEBUG
	assert(*pfirstCluster < plpart_stream->maxfindex);
	XDBG_Printf("SZ@NDS FreeSpaceGet finished: ppartno = %d, *pfirstCluster = %d, clustersCount = %d\n",ppartno,*pfirstCluster, *pclustersCount);
	XDBG_Printf("SZ@NDS FreeSpaceGet: ppartno = %d,  FreeSpace  = %d clusters, singles = %d \n",ppartno,plpart_stream->known_free_clusters, s_SinglesCount[ppartno]);
#endif /* DEBUG */
    XtvfsSemUnlock(Free,ppartno);
	return ret;
}
/*===========================================================================*/
void SinglesCountDecr(int ppartno)
/*!<
  \Description: Decrement Single free clusters number
  \Parameters: 
    \- ppartno     : in, physical partition number  
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SinglesCountDecr) /* automatically added */ 
    /*Check that physical partition number is at valid range*/
	if(!IS_VALID_PPART_NUMBER(ppartno)){
		/*ppartno is not valid - out of range*/
		XDEBUG_ERROR_1(0u,"XTVFS:SinglesCountDecr Given ppartno(= %d) is out of range. !!!!! ", ppartno);
		assert(0);
		return;
	}

    /* Request for the FreeSpaceManager semaphore. */
	XtvfsSemLock(Free,ppartno);
	SinglesCountDecrWithoutLock(ppartno);
    /* Release the FreeSpaceManager semaphore. */
	XtvfsSemUnlock(Free,ppartno);
}
/*===========================================================================*/
void FreeSpaceManager_Set_Preorder_size (int ppartno,unsigned long new_preorder_size)
/*!<
  \Description: Sets new_preorder_size for Free Space Manager of given p-part.
                (how many disk space it tries to leave between 2 recordings).
				ONLY FOR TESTING PURPOSES !!!!!
  \Parameters: 
    \- ppartno           : in, physical partition number  
	\- new_preorder_size : in, The new preorder size (in clusters).
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FreeSpaceManager_Set_Preorder_size) /* automatically added */ 
    XDEBUG_ERROR_2(0u,"OB@NDS : FreeSpaceManager : Setting new_preorder_size (= %lu) to ppartno (= %d) !!!!!",
		new_preorder_size,ppartno);
	/* Request for the FreeSpaceManager semaphore. */
	XtvfsSemLock(Free,ppartno);
	s_PreorderSize[ppartno] = new_preorder_size;
    /* Release the FreeSpaceManager semaphore. */
	XtvfsSemUnlock(Free,ppartno);
}
/*===========================================================================*/
unsigned long FreeSpaceManager_Get_Preorder_size (int ppartno)
/*!<
  \Description: Get the s_PreorderSize currently used by the Free Space Manager for the given p_part.
                (how many disk space it tries to leave between 2 recordings).
				ONLY FOR TESTING PURPOSES !!!!!
  \Parameters: 
    \- ppartno           : in, physical partition number  
  \Returns: Value of s_PreorderSize of given physical partition.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FreeSpaceManager_Get_Preorder_size) /* automatically added */ 
	XDEBUG_ERROR_2(0u,"OB@NDS : FreeSpaceManager : Getting preorder_size (= %lu) of ppartno (= %d)!!!!!",
		s_PreorderSize[ppartno],ppartno);
	return s_PreorderSize[ppartno];
}
/*===========================================================================*/


/*---------------------------------------------------------------------------*/
static void SinglesCountDecrWithoutLock(int ppartno)
/*!<
  \Description: Decrement Single free clusters number, without lockink the FreeSpace 
                 semaphore
  \Parameters: 
    \- ppartno           : in, physical partition number  
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(SinglesCountDecrWithoutLock) /* automatically added */ 

	/* Validate the single free clusters number > 0, and if so, decrement this number */
	ASSERT_OR_PRINT_NO_DISK(s_SinglesCount[ppartno] > 0);
	if(s_SinglesCount[ppartno] > 0) {
		s_SinglesCount[ppartno]--;
	}
}
/*---------------------------------------------------------------------------*/
static void FreeSpaceCheckWithoutLock(int ppartno,int b_equal)
/*!<
  \Description: Checks the Free Space Blocks (Clusters) List, without locking the FreeSpace.
                Validates that the list is exactly in the defined structure : 
				1. HEAD points to first cluster of first chunk.
				2. This cluster is PREVIOUS, and pointes back to HEAD or to last cluster
				   in previous chunk.
				3. If chunk size = 2, the next cluster must be from NEXT type.
				4. If chunk size > 2, the next cluster is SIZE cluster.
				5. Validate the size is correct.
				6. If needed, check all other clusters within the chunk are 0 in the FAT.
				7. If needed (b_equal), check that the sum of free clusters from the chunks
				   and the free single clusters is equal to known_free_cluster field in 
				   the stream partition LPARTITION  structure.
  \Parameters: 
    \- ppartno : in, physical partition number  
	\- b_equal : in, Flag. If != 0, the following additional check will be done :
	             Total_free_space_in_list + SinglesCount =? LPART_known_free_cluster	

  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	CLUSTERTYPE next = HEAD,	/* entry encompasses number of the next */
				previous,		/* the number of the previous */
				value, size = 0, 
				first,			/* the number of the first free cluster in the contuguous block */ 
				second,			/* the number of the second free cluster in the contuguous block */ 
				sizeNext,       /* the number of the cluster before the last cluster of the contiguous block */
				old_first,		/* previous first, to check sort */
				total = 0;      /* the total number of free clusters (except single free clusters) */
	LPARTITION  *plpart_stream = 0;
	int			type ;
	XDEBUG_DEFINE_FUNC(FreeSpaceCheckWithoutLock);

	XDEBUG_LOW_REPORT_2(0u, "started for ppartno = %d , b_equal = %d",ppartno,b_equal);
	/* Get Pointer to the structure of Stream partition */
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE); 
	XERR_GO(plpart_stream ) ;
	/* Get the value store in the FAT at HEAD position (head of the free blocks list) */
	pc_faxx(plpart_stream, next, &value);
	/* Get the type of the cluster, see EntryType enumeration */
	type = ClusterType(value);
	/* The type must be NEXT - pointer to actual first chunk of free blocks */
	ASSERT_OR_XERR_GO_NO_DISK(type == NEXT);
	/* Init cluster number loop variable */
	first = ClusterValue(value);
	/* Span the whole list */
	while(first != TAIL) {			
		old_first = first;
		/* Get the value store in the FAT at <first> position */
		pc_faxx(plpart_stream, first, &value);
		/* Get the type of the cluster */
		type = ClusterType(value);
	    /* The type must be PREVIOUS, because pointed by NEXT */
		ASSERT_OR_XERR_GO_NO_DISK(type == PREVIOUS);
		/* Get the previous cluster number */
		previous = ClusterValue(value);
		/* Validate previous cluster NEXT pointer is equal to current cluster PREVIOUS pointer */
		XERR_AB(previous == next);
		/* Calculate second cluster number in chunk (could be the NEXT type cluster if chunk
		   is 2 clusters size, or the SIZE cluster type if chunk size is bigger */
		second = first + 1;
		/* Get the value store in the FAT at <second> position */
		pc_faxx(plpart_stream, second, &value);
		/* Get the type of the cluster */
		type = ClusterType(value);
		size = 0;
		/* Is cluster type is SIZE ? */
		if(type == SIZE) {
			/* Yes, the value of the cluster is the size of the chunk */
			size = ClusterValue(value);
		} else if(type == NEXT) {
			/* No, this chunk is 2 clusters size */
			size = 2;
		}
		/* If type != SIZE && type !=NEXT, it is an error situation */
		ASSERT_OR_XERR_GO_NO_DISK(size);
        /* If size > 3, we have additional size information one cluster before the last
		   cluster of the chunk. Validate that its value is equal to the previous size */
		if ( size > 3) {
			/* There are more than 3 clusters in chunk */
			sizeNext = first + size - 2;
			/* Get the value store in the FAT at <second> position */
			pc_faxx(plpart_stream, sizeNext, &value);
		    /* Get the type of the cluster */
		    type = ClusterType(value);
			/* Validate cluster type is SIZE */
			if (type != SIZE ) {
				ASSERT_OR_XERR_GO_NO_DISK (type == SIZE);
				XDEBUG_ERROR_1(0u, " ppartno = %d Should be second SIZE cluster",
					ppartno);
			}
			else {
				/* Validate both sizes are equal */
				if ( ClusterValue(value) != size ) {
					ASSERT_OR_XERR_GO_NO_DISK (ClusterValue(value) == size );
					XDEBUG_ERROR_3(0u, ": ppartno = %d ,second SIZE (=%lu) != first size (=%lu) ",
						ppartno,ClusterValue(value), size);
				}
			}
		}
		/* Add this chunk size to the total free space size */
		total += size;
		/* Validate that this number is less or equal to LPARTITION known_free_clusters field */
		if(plpart_stream->known_free_clusters != -1) {
			ASSERT_OR_XERR_GO_NO_DISK((long)total <= plpart_stream->known_free_clusters);
		}
		/* Calcualte the cluster number of the NEXT type cluster in the current chunk (the 
		   last cluster in the chunk) */
		next = first + size - 1;
		/* Validate the cluster number is not after the last cluster of disk */
		ASSERT_OR_XERR_GO_NO_DISK(next <= plpart_stream->maxfindex);
		/* Get the value store in the FAT at <next> position */
		pc_faxx(plpart_stream, next, &value);
		/* Get the type of this cluster */
		type = ClusterType(value);
		/* The type should be NEXT */
		ASSERT_OR_XERR_GO_NO_DISK(type == NEXT);

		/* Is need to check the whole chunk ? */
#ifdef XTVFS_FSM_CONFIG_FREE_SPACE_CHECK
		/* Yes, pass through all the clusters from one cluster before the last cluster
		   in chunk, to the second cluster in chunk */
		for(second = next - 1; second > first; second--) {
			CLUSTERTYPE tmp;
			/* Get the value store in the FAT at <tmp> position */
			pc_faxx(plpart_stream, second, &tmp);
			/* Is cluster marked free ? */
			if(!IsFree(tmp))
				/* No, there is an error */
				XDEBUG_ERROR_5(0u, " ppartno = %d ,!IsFree(%u), first = %u, second = %u, next = %u ",
							ppartno,tmp, first, second, next);
			ASSERT_OR_XERR_GO_NO_DISK(IsFree(tmp));
		}
#endif /* XTVFS_FSM_CONFIG_FREE_SPACE_CHECK */
		/* Set loop variable to the cluster number of the next chunk's first cluster */
		first = ClusterValue(value);
		if(!((first > old_first) || (first == TAIL))){
			XDEBUG_ERROR_2(0u, "first = %lu, old_first=%lu",first, old_first);
			ASSERT_OR_XERR_GO_NO_DISK((first > old_first) || (first == TAIL));
		}
	}
	if(plpart_stream->known_free_clusters == -1){
		SET_KNOWN_FREE_CLUSTERS(plpart_stream,(long)(total + s_SinglesCount[plpart_stream->phpart->ppart_number]));
	} else if(b_equal) {/* The comparison to LPARTITION_known_free_clusters needed ? */
		XERR_GO_P((int)(total + s_SinglesCount[plpart_stream->phpart->ppart_number]), plpart_stream->known_free_clusters);
	} else {
		ASSERT_OR_XERR_GO_NO_DISK((int)total <= plpart_stream->known_free_clusters);
	}
	XDEBUG_LOW_REPORT_1(0u, "finished for ppartno = %d ",ppartno);
XDEBUG_EXIT_POINT
		return;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS FreeSpaceAddWithoutLock(int ppartno,unsigned long firstCluster, 
					unsigned long clustersCount, int b_order)
/*!<
  \Description: Add new contiguous block entry to free space list.
                There are 3 possible cases :
				1. The new entry doesn't contact with the other entries on the list :
					a. If entry is one single cluster, just add it to single free clusters counter.					
					b. Otherwise, add it between the HEAD to first free chunk in the list.
					   The list is currently not ordered, to achieve minimum time.
				2. The new entry is contact with one other entry in the list (could be
				   left entry or right entry). We join them (links to previous and next chunks
				    in the list remain the same as they were in the original chunk).
				3. The new entry is contact with 2 other entries in the list (which don't have to 
				    one after the other). 
					If the left and right chunks are one after the second :
					(1) Joined them to one big chunk.
					If they are not one after the second, we have 2 possible ways to join them :
					(2) Join the left chunk and new chunk to the right chunk 
						Links needs to be updated :
						a. Previous chunk of right chunk.
						b. Previous chunk and next chunk of removed left chunk.
					(3) Join the right chunk and new chunk to the left chunk 					   
						Links needs to be updated :
						a. Next chunk of left chunk.
						b. Previous chunk and next chunk of removed right chunk.
					We choose according to the rule of getting minimum difference between
					connected chunks, to increase the order of the list.

                 
                 FreeSpace list, before adding new chunk :

                 H - C1 - C2 - C3 - T

                 H  = HEAD
				 T  = TAIL
				 C1 = Chunk 1 : First Cluster = C1F
				                Last Cluster  = C1L
				 C2 = Chunk 2 : First Cluster = C2F
				                Last Cluster  = C2L
				 C3 = Chunk 3 : First Cluster = C3F
				                Last Cluster  = C3L
                 C(x,y) = Joined chunk Chunk x & Chunk y.

                1. Add new entry C4 :
				   H - C4 - C1 - C2 - C3 - T
			   2a. Add new entry C4 - Contacts Left with C2 :
				   H - C1 - C(2,4) - C3 - T
			   2b. Add new entry C4 - Contacts Right with C2 :
				   H - C1 - (C4,2) - C3 - T
                3. Add new entry C4 - Contacts Left with C1 and Right with C2 :
				   H - C(1,4,2) - C3 - T
				3. Add new entry C4 - Contacts Left with C1, contacts Right with C3 :
             3(2). H - C2 - C(1,4,3) - T 
			 3(3). H - C(1,4,3) - C2 - T

  \Parameters: 
    \- ppartno       : in, physical partition number  
	\- firstCluster  : in, First cluster number of the contiguiopus free clusters.
	\- clustersCount : in, Number of contiguous free clusters.
	\- b_order		 : in,  1 - find place in free list, to keep LBA sorted
							0 - add to end of the free list (LBA should be bigger, 
								than all in the list 
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FreeSpaceAddWithoutLock) /* automatically added */ 
	LPARTITION      *plpart_stream;
	CLUSTERTYPE		previousLeft = 0, previousRight = 0, nextLeft = 0, nextRight = 0;
	CLUSTERTYPE     previous, next;
	CLUSTERTYPE		last, tmp,
					f2;					/* the next cluster after the new chunk */
	XTVFSSTATUS		ret = XTVFS_SUCCEED;
	unsigned long	i;
	int             contacts_state = 0;

	/* Get Pointer to the structure of Stream partition */
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE); 
	if (!plpart_stream ) {
		XDEBUG_ERROR_1(0u,"XTVFS::FreeSpaceAddWithoutLock,ppartno = %d,XFAT is not supported on this HDD!!!!!",ppartno);
		return XTVFS_E_DEVICE;
	}

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS FreeSpaceAddWithoutLock started: ppartno = %d firstCluster = %d, clustersCount = %d\n",ppartno,firstCluster, clustersCount);
	XDBG_Printf("SZ@NDS FreeSpaceAddWithoutLock: FreeSpace  = %d, singles = %d \n",plpart_stream->known_free_clusters, s_SinglesCount[ppartno]);
#endif  /* DEBUG */
	/* Check function arguments */
	if (!firstCluster || !clustersCount) {
		XDEBUG_ERROR_3(0u,"OB@NDS : FreeSpaceAddWithoutLock : bad arguments :ppartno = %d, firstCluster = %lu, clustersCount = %lu !!!!!",
			ppartno,firstCluster, clustersCount);
		assert (firstCluster && clustersCount);
		return XTVFS_E_ARGUMENT;
	}
    /* Validate new entry clusters are in disk boundaries */
	/* 1. Validate first cluster is in boundaries */
	if ( firstCluster < START_CLUSTER ) {
		XDBG_Printf ("OB@NDS : FreeSpaceAddWithoutLock : firstCluster (= %u) < min (= %d)\n",
			firstCluster,(int)START_CLUSTER);
		assert (firstCluster >= START_CLUSTER);
		return XTVFS_ERROR;
	}
	/* 2. Validate last cluster is in boundaries */
	if ( (firstCluster+clustersCount-1) > plpart_stream->maxfindex ) {
		XDEBUG_ERROR_2(0u,"OB@NDS : FreeSpaceAddWithoutLock : last cluster (= %lu) >= Max (= %lu)!!!!!",
			firstCluster+clustersCount, plpart_stream->maxfindex);
		/* It is possible, if the disk was initially formated with wrong disk size (DTV R15 Philips Format bug) */
		/* Reject only the bad part of the chunk */
		if ( firstCluster > plpart_stream->maxfindex ) {
		     return XTVFS_ERROR;
	    }
		XDEBUG_ERROR_1(0u,"OB@NDS : FreeSpaceAddWithoutLock : clustersCount = %lu exceeds FAT limitation !!!!!", clustersCount);
		clustersCount = plpart_stream->maxfindex - firstCluster + 1;
		XDBG_Printf ("OB@NDS : FreeSpaceAddWithoutLock : fixed clustersCount = %u \n", clustersCount);
	}
	/* Check the new free chunk of clusters */
	for(i = 0; i < clustersCount; i++) {
		if (!pc_faxx(plpart_stream, firstCluster + i, &tmp)) {
			ASSERT_OR_PRINT_NO_DISK(pc_faxx(plpart_stream, firstCluster + i, &tmp));
			return XTVFS_ERROR;
		}
		if (!IsFree(tmp)) {
			assert(IsFree(tmp));
			return XTVFS_ERROR;
		}
	}
	/* Calculate the last cluster number of the new chunk + 1 (for later use) */
	f2 = firstCluster + clustersCount;  
	/* Check adjustent to other entries in the free space list */
	/* Try to join to left existing chunk */
	ret = Add2Left(ppartno,&firstCluster, &clustersCount, &previousLeft, &nextLeft);
	if(ret)  {
		return ret;
	}
	/* Try to join to right existing chunk */
 	ret = Add2Right(ppartno,firstCluster, &clustersCount, &previousRight, &nextRight);
	if(ret) { 
		return ret;
	}
	/* Calculate the last cluster number of the new chunk */
	last = firstCluster + clustersCount - 1;
	/* We got to here with the following possible cases :
	   1. The new entry is not contact with any other entry. Entry size can be 1 or more.
	   2. The new entry is contact with Left entry.
	   3. The new entry is contact with Right entry.
	   4. The new entry is contact with both Left and Right entries. */
	if(clustersCount == 1) {
		/* No contacts. New chunk size is 1 cluster. Mark the cluster as regular free cluster  */
		assert (!nextLeft || !nextRight || !previousLeft || !previousRight);
		pc_pfaxx(plpart_stream, firstCluster, 0);
		/* Increment Signle free clusters counter */
		SINGLES_COUNT_INCREASE;
	} else {
		/* Size of new/joined chunk is more than 1 cluster */
#ifdef XTVFS_FULL_DEBUG
		XDBG_Printf("SZ@NDS FreeSpaceAddWithoutLock: nextLeft = %d, nextRight = %d, previousLeft = %d, previousRight = %d\n",
					nextLeft, nextRight, previousLeft, previousRight);
#endif
		/* Determine the contacts situation */
		if (nextLeft) {
			/* There is left contact */
			contacts_state += LEFT_CONTACT;
		} else {
			/* No left contact */
			contacts_state += NO_LEFT_CONTACT;
		}
		if (nextRight) {
			/* There is right contact */
			contacts_state += RIGHT_CONTACT;
		} else {
			/* No right contact */
			contacts_state += NO_RIGHT_CONTACT;
		}
		/* Prepare the chunk / joined chunks parameters to update in free space list */
		switch (contacts_state) {

		case NO_CONTACTS :
			next = 0;
	 		if(b_order){			
					/* No contacts. put it in order */
				ret = FreeFind(plpart_stream, firstCluster, 0, &previous, &next);
				ASSERT_OR_PRINT_NO_DISK(ret == XTVFS_SUCCEED); 
	 		} 
			if((next == 0) || (ret != XTVFS_SUCCEED)){				
                                /* No contacts. To link the new chnuk fast, we link it betwen 
                                    the TAIL and last exisitng chunk */
				pc_faxx(plpart_stream, TAIL, &previous);
				next = TAIL;
	 		}			
			break;

		case LEFT_CONTACT :
			/* Needs to update the exisitng left chunk. The firstCluster and clustersCount 
			   already updated (by Add2Left). The new chunk needs to be remain linked to previousLeft 
			   and to nextLeft */
			previous = previousLeft;
			next     = nextLeft;
			break;

		case RIGHT_CONTACT :
  			/* Needs to update the exisitng right chunk. The firstCluster and clustersCount 
			   already updated (by Add2Right). The new chunk needs to be remain linked to previousRight 
			   and to nextRight */
			previous = previousRight;
			next     = nextRight;
			break;

		case LEFT_RIGHT_CONTACTS :
			/* First we check if left chunk and right chunk are linked in the 
			   free space list 
			   2 possible cases : */
			/* Possibility 1 : 

			      Chunk             Left|                     |Chunk       Right
				  firstCluster      NEXT|       <---------->  |PREVIOUS

				  The check is :
				  a. Right_Previous cluster number = f2 (calculated before).
				  b. Check if nextLeft == f2 */
			if (nextLeft == f2) {
				/* Yes */
				previous = previousLeft;
				next     = nextRight;
			}
			/* Possibility 2 : 

			      Chunk            Right|                     |Chunk         Left
				  PREVIOUS          NEXT|       <---------->  |firstCluster   

				  The check is : check if nextRight == firstCluster . */
			else if (nextRight == firstCluster) {
				/* Yes, we in case 2 */
				previous = previousRight;
				next     = nextLeft;
			}
			else {
				/* The Left and Right chunks are not linked together in the list.
				   We have 2 possible cases, as mentioned before :
				   1. Join the Left chunk and new chunk to Right chunk.
				   2. Join the Right chunk and new chunk to Left chunk. 
				   Decide which way to join : */
				int s1, s2;
				s1 = (int)(DISTANCE(previousLeft, firstCluster) + DISTANCE(last, nextLeft) + DISTANCE(previousRight, nextRight));
				s2 = (int)(DISTANCE(previousRight, firstCluster) + DISTANCE(last, nextRight) + DISTANCE(previousLeft, nextLeft));
				if(s1 < s2) {
					/* Join the Right chunk and new chunk to the Left chunk : */
					/* 1. Remove the Right chunk by linking between the Right chunk's Previous 
					   and Next chunks */
					Connect(ppartno,previousRight,nextRight);
					/* 2. The previous and next chunks will remain as they were for the Left chunk */
					previous = previousLeft;
					next     = nextLeft;
				} else {
					/* Join the Left chunk and new chunk to the Right chunk : */
					/* 1. Remove the Left chunk by linking between the Left chunk's Previous 
					   and Next chunks */
					Connect(ppartno,previousLeft, nextLeft);
					/* 2. The previous and next chunks will remain as they were for the Right chunk */
					previous = previousRight;
					next     = nextRight;
				}
			}
			break;
		default :
			/* Error situation */
			assert (0);
			return XTVFS_ERROR;
		} /*End of switch */
		/* Write/Update the new/joined entry in the free space list */
#ifdef XTVFS_FULL_DEBUG
		XDBG_Printf("SZ@NDS FreeSpaceAddWithoutLock : Write/UpdateEntry : ppartno = %d,firstCluster = %u, clustersCount = %u, previous = %u, next = %u\n",
			ppartno,firstCluster,clustersCount, previous,next);
#endif /* DEBUG */
		HashTableUpdateOnValueAdd(ppartno, firstCluster);
		ret = WriteEntry(ppartno,firstCluster, clustersCount, previous, next);
		if (XTVFS_SUCCEED != ret) {
			XDBG_Printf ("OB@NDS : FreeSpaceAddWithoutLock : Error while writing the new/joind entry\n");
			XDBG_Printf ("ppartno = %d ,firstCluster = %u, clustersCount = %u, previous = %u, next = %u, ret = %d\n",
				ppartno,firstCluster,clustersCount, previous,next,ret);
			return ret;
		}
	/* Run check on the FreeSpace list after adding new space */
#ifdef XTVFS_FSM_CONFIG_FREE_SPACE_CHECK
	FreeSpaceCheckWithoutLock(ppartno,0);
#endif
	} /* End of else - chunk size is more than 1 cluster */

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("SZ@NDS FreeSpaceAddWithoutLock finished:ppartno = %d FreeSpace  = %d clusters, singles = %d \n",ppartno,plpart_stream->known_free_clusters, s_SinglesCount[ppartno]);
#endif /* DEBUG */

	return XTVFS_SUCCEED;

}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS Add2Left(int ppartno,CLUSTERTYPE* pfirstCluster, CLUSTERTYPE* pclustersCount,
							CLUSTERTYPE* pprevious, CLUSTERTYPE* pnext)
/*!<
  \Description: Extend the Left entry with new one (concentrate current entry to left).
                (Actually add to previous chunk).
  \Parameters: 
    \- ppartno        : in, physical partition number  
	\- pfirstCluster  : in/out, in  - Pointer to the first cluster of new entry.
	                            out - Pointer to the first cluster of resulted unified entry 
	\- pclustersCount : in/out, in  - Pointer to the new entry size
	                            out - Pointer to the the resulted entry size.
	\- pprevious      :	out, Pointer to the PREVIOUS cluster of the previous chunk (left) in the list, 
	                         0 if NO. Note that 0 is also a HEAD number 
	\- pnext          :	out, Pointer to the NEXT cluster of the previous chunk (left) in the list, 
	                         0 if NO 
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{	
	XDEBUG_DEFINE_FUNC(Add2Left) /* automatically added */ 
	CLUSTERTYPE size = 0, value;
	LPARTITION  *plpart_stream;

    /* Get Pointer to the structure of Stream partition */
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE); 
	if ( ! plpart_stream ) {
		XDEBUG_ERROR_1(0u,"XTVFS::Add2Left, ppartno = %d,XFAT is not supported on this HDD!!!!!",ppartno);
		return XTVFS_E_DEVICE;
	}

	/* Init answer pointers*/
	*pprevious = 0;
	*pnext = 0;
	/* Check that not the first entry */
	if ( *pfirstCluster == START_CLUSTER ) {
		/* First entry, exit */
		return XTVFS_SUCCEED;
	}
	/* Check if there is an end of previous chunk right before the new chunk */ 
	pc_faxx(plpart_stream, *pfirstCluster - 1, &value);
	if(!IsFree(value)) {
		/* No previous chunk, exit */
		return XTVFS_SUCCEED;
	}
	/* There is previous chunk. Check its cluster's type */
	switch (ClusterType(value)) {
	case REGULAR	:
		/* The previous free chunk is a single free cluster. We going to join it with the new 
		   chunk,so decrement the counter of single free clusters counter */
			size = 1;
			SinglesCountDecrWithoutLock(ppartno);
		break;
	case NEXT	:
	   /* The previous free chunk is a valid chunk. Get its size, previous and next pointers */
       /* Set output : cluster number of NEXT type cluster of previous chunk */
		if(*pfirstCluster < START_CLUSTER + 2){
			ASSERT_OR_XERR_GO_NO_DISK (*pfirstCluster >= START_CLUSTER + 2);
			return XTVFS_ERROR;
		}
       *pnext = ClusterValue(value);
	   /* Find the previous chunk's size. Try to get it from the SIZE cluster which should
	      be before the NEXT cluster of the chunk (the cluster could be SIZE, or
	      PREVIOUS in case chunk size = 2 */
		pc_faxx(plpart_stream, *pfirstCluster - 2, &value);					
		if(ClusterType(value) == SIZE) {
			/* The cluster type is SIZE. Use its value to know the chunk size */
			size = ClusterValue(value);
			if(*pfirstCluster < START_CLUSTER + size){
				ASSERT_OR_XERR_GO_NO_DISK (*pfirstCluster >= START_CLUSTER + size);
				return XTVFS_ERROR;
			}
			/* Get the first cluster of chunk. Validate this cluster type is PREVIOUS */
			pc_faxx(plpart_stream, *pfirstCluster - size, &value);
			if (ClusterType(value) != PREVIOUS) {
				ASSERT_OR_XERR_GO_NO_DISK (ClusterType(value) == PREVIOUS);
				return XTVFS_ERROR;
			}
		} else if(ClusterType(value) == PREVIOUS) {
			/* Cluster type is PREVIOUS. Chunk is 2 clusters size */
			size = 2;
		} else {
			/* Not valid cluster type. Exit with error */
			XDEBUG_ERROR_2(0u,"SZ@NDS !!!!! Add2Left: ppartno = %d ,previous cluster of NEXT TYPE, but before him %lu Fix it !!!!! ",ppartno, value);
			ASSERT_OR_XERR_GO_NO_DISK (0);
			return XTVFS_ERROR;
		}
		/* Set output : cluster number of PREVIOUS type cluster of previous chunk */
		*pprevious = ClusterValue(value);
		break;
	default:
		/* Not valid cluster type. Exit with error */
		XDEBUG_ERROR_2(0u,"SZ@NDS !!!!! Add2Left:ppartno = %d, previous cluster %lu. Fix it !!!!! ",ppartno,value);
		ASSERT_OR_XERR_GO_NO_DISK (0);
		return XTVFS_ERROR;
	}
	/* Set output : Size of the joined chunks */
	*pclustersCount += size;
	/* Set output : First cluster number of joined chunks */
	*pfirstCluster  -= size;
#if defined (XTVSER_FEATURE_HDD_EXTENDER)|| defined (XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT)
XDEBUG_EXIT_POINT
#endif
	return XTVFS_SUCCEED;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS Add2Right(int ppartno,CLUSTERTYPE firstCluster, CLUSTERTYPE* pclustersCount,
							 CLUSTERTYPE* pprevious, CLUSTERTYPE* pnext)
/*!<
  \Description: Extend the Right entry with new one (concentrate current entry to right).
                (Actually add to next chunk).
  \Parameters: 
    \- ppartno        : in, physical partition number  
	\- firstCluster   : in,  The first cluster of new entry.
	\- pclustersCount : in/out - in, The new entry size.
	                             out,The resulted entry size.
	\- pprevious      :	out, Pointer to the PREVIOUS cluster of the next chunk (right) in the list, 
	                         0 if NO. Note that 0 is also a HEAD number 
	\- pnext          :	out, Pointer to the NEXT cluster of the next chunk (right) in the list, 
	                         0 if NO 
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Add2Right) /* automatically added */ 
	CLUSTERTYPE	 v2, v21, vnext;
	CLUSTERTYPE  size=0, last, f2;
	LPARTITION   *plpart_stream;
	XTVFSSTATUS  status = XTVFS_SUCCEED;

    /* Get Pointer to the structure of Stream partition */
	plpart_stream =  pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE); 
	if (!plpart_stream ) {
		XDEBUG_ERROR_1(0u,"XTVFS::Add2Right,ppartno = %d,XFAT is not supported on this HDD!!!!!",ppartno);
		return XTVFS_E_DEVICE;
	}

	/* Init answers pointers */
	*pprevious = 0;
	*pnext = 0;
    /* Calculate the number of the first cluster after the new free chunk :
	    = firstCluster+chunkSize = last_cluster_in_new_chunk + 1 */
	f2 = firstCluster + *pclustersCount;  
	/* Validate this is not the last possible chunk */
	if (f2 > plpart_stream->maxfindex){
		/* Yes, this is the last possible chunk, exit */
		return XTVFS_SUCCEED;
	}
	/* Check if there is a start of next chunk right after the new chunk */ 
	pc_faxx(plpart_stream, f2, &v2);
	if(!IsFree(v2)) {
		/* No next chunk */
		return XTVFS_SUCCEED;
	}
	/* There is next chunk. Get its size, previous and next pointers */
	switch (ClusterType(v2)) {
	case REGULAR	:
		/* The previous free chunk is a single free cluster. We going to join it with the new 
		   chunk, so decrement the counter of single free clusters counter */
		size = 1;
	    SinglesCountDecrWithoutLock(ppartno);
		break;
	case PREVIOUS:
		/* The next free chunk is a valid chunk, with size > 1 */
			if (f2 >= plpart_stream->maxfindex){
				/* error, we are out of possible chunk range, exit */
				ASSERT_OR_XERR_GO_NO_DISK(f2 < plpart_stream->maxfindex);
				return XTVFS_ERROR;
			}
        /* Set output : the cluster number of PREVIOUS cluster type of next chunk */
		*pprevious = ClusterValue(v2);
		/* Try to get the SIZE cluster (which should be after the PREVIOUS cluster) */
		pc_faxx(plpart_stream, f2 + 1, &v21);					
		if(ClusterType(v21) == SIZE) {
			/* The cluster type is SIZE. Use its value to know the chunk size */
			size = ClusterValue(v21);
			/* Get the last cluster of chunk. Validate this cluster type is NEXT.*/
			last = f2 + size - 1;
			if (last > plpart_stream->maxfindex){
				/* error, we are out of possible chunk range, exit */
				ASSERT_OR_XERR_GO_NO_DISK (last <= plpart_stream->maxfindex);
				return XTVFS_ERROR;
			}
			pc_faxx(plpart_stream, last, &vnext);
				if (ClusterType(vnext) != NEXT) {
				ASSERT_OR_XERR_GO_NO_DISK(ClusterType(vnext) == NEXT);
				return XTVFS_ERROR;
			}
		} else if(ClusterType(v21) == NEXT) {
			/* Cluster type is NEXT. Chunk is 2 clusters size. */
			vnext = v21;
			size = 2;
		}	else {
			/* Not valid cluster type. Exit with error */
			XDEBUG_ERROR_2(0u,"SZ@NDS !!!!! Add2Right: ppartno = %d, previous cluster of PREVIOUS TYPE, but after him %lu Fix it !!!!! ",ppartno,v21);
			ASSERT_OR_XERR_GO_NO_DISK (0);
			return XTVFS_ERROR;
		}
		/* Delete the old free chunk start from the hash table only
			we'll add united chunk later, in FreeSpaceAddWithoutLock function end */
		status = HashTableUpdateOnValueDelete(plpart_stream, f2); 
		/* Set output : the cluster number of NEXT cluster type of next chunk */
		*pnext = ClusterValue(vnext);
		XERR_GO_P(status, XTVFS_SUCCEED); 
		break;
	default:
		/* Not valid cluster type. Exit with error */
		XDEBUG_ERROR_2(0u,"SZ@NDS !!!!! Add2Right: ppartno = %d ,previous cluster %lu. Fix it !!!!! ",ppartno,v2);
		ASSERT_OR_PRINT_NO_DISK(0);
		return XTVFS_ERROR;
	}
XDEBUG_EXIT_POINT
    /* Set output : Size of the joined chunks */
	*pclustersCount += size;
	return status;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS WriteEntry(int ppartno,unsigned long firstCluster, unsigned long clustersCount,
					   unsigned long previous, unsigned long next)
/*!<
  \Description: Writes ENTRY to FAT and connect with previous and next cluster into list
                (Entries with 1 cluster size and more).
  \Parameters: 
    \- ppartno      : in, physical partition number  
	\- firstCluster : in, The first cluster of new entry
	\- clustersCount: in, The new entry size (number of clusters)
	\- previous     : in, Number of previous cluster in the list (of NEXT type cluster in previous chunk)
	                      Note that 0 is also a HEAD number
	\- next         : in, Number of next cluster in the list (of PREVIOUS type cluster in next chunk)
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(WriteEntry) /* automatically added */ 
	CLUSTERTYPE  last = firstCluster + clustersCount - 1;
	LPARTITION   *plpart_stream;
 
	/* Get Pointer to the structure of Stream partition */
	plpart_stream =  pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	if (!plpart_stream ) {
		XDEBUG_ERROR_1(0u,"XTVFS::WriteEntry, ppartno = %d,XFAT is not supported on this HDD!!!!!",ppartno);
		return XTVFS_E_DEVICE;
	}


	/* Build the entry */
	if(clustersCount == 1) {
		/* New entry size is 1 cluster. Mark the cluster as regular free cluster */
		pc_pfaxx(plpart_stream, firstCluster, 0);
		/* Connect previous cluster on list to next cluster on list (without the new single
		   cluster entry) */
		Connect(ppartno,previous, next);  
		/* Increment single free clusters counter */
		SINGLES_COUNT_INCREASE;
		return XTVFS_SUCCEED;
	}
	/* New entry size is bigger than 1 cluster */
	if(clustersCount > 2) {
		/* If new entry size is bigger than 2 clusters, we need to write the SIZE cluster.
		   We write the 2 SIZE clusters. If entry size is 3 clusters, the last written SIZE
		   will be re-write as NEXT cluster later */
		pc_pfaxx(plpart_stream, firstCluster + 1, MakeEntry(SIZE, clustersCount));
		pc_pfaxx(plpart_stream, firstCluster + clustersCount - 2, MakeEntry(SIZE, clustersCount));
	}
	/* Connect first cluster of new entry (PREVIOUS type) to previous cluster on list (NEXT 
	   cluster of previous chunk) */
	Connect(ppartno,previous, firstCluster);
	/* Connect last cluster of new entry (NEXT type) to next cluster on list (PREVIOUS
	   cluster of next chunk) */
	Connect(ppartno,last, next);
	return XTVFS_SUCCEED;
}
/*---------------------------------------------------------------------------*/
static void Connect(int ppartno,CLUSTERTYPE	previous,CLUSTERTYPE next)
/*!<
  \Description: connects 2 clusters in the list : previous to next, and next to previous.
  \Parameters: 
    \- ppartno      : in, physical partition number  
	\- previous     : in, Number of previous cluster in the list. Note that 0 is a HEAD number
	\- next         : in, Number of next cluster in the list
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(Connect) /* automatically added */ 
	LPARTITION *plpart_stream;

	/* Get Pointer to the structure of Stream partition */
	plpart_stream =  pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE); 
	if (!plpart_stream ) {
		XDEBUG_ERROR_1(0u,"XTVFS::Connect,ppartno = %d,XFAT is not supported on this HDD!!!!!",ppartno);
		return ;
	}

	/* Mask only the relevant bits of cluster number */
	previous	= ClusterValue(previous);
	next		= ClusterValue(next);
#ifdef DEBUG
	ClusterCheck(plpart_stream, previous, 1, -1);
#endif
    /* Link previous cluster to next cluster */
	pc_pfaxx(plpart_stream, previous, MakeEntry(NEXT, next));
	/* Link next cluster to previous cluster */
	pc_pfaxx(plpart_stream, next, MakeEntry(PREVIOUS, previous));
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS FreeSpaceGetClusters(int ppartno,unsigned long *pclustersCount, unsigned long	anchorCluster,
										unsigned long first, unsigned long* pfirstCluster, 
										EntryConfiguration* preorderedEntry, int method)
/*!<
  \Description: Find the required free space in the free space list, and returns the first cluster number
                 of the allocated free space :
				 1. Try to find free chunk with minimum size of clustersCount right next to the anchorCluster.
				    If found - use this space (and by that achieve continuity).
				    If method == PC_ALWAYS_TAKE_FIRST, take the first free chunk, even if it smaller then pclustersCount.
				 2. If not enought space (or no space) next to anchorCluster : find the first chunk in list
				     with minimum size of clustersCount.
					 a. If the first cluster of this chunk is touching an active opened Stream file (not our
					     Stream file which represented by the anchorCluster), we want to leave s_PreorderSize of
						 free clusters space to that file. So :
						 1) If the chunk is big enough (size >= s_PreorderSize[ppartno]+clustersCount), we divide it, so
						    the first part is sized s_PreorderSize, and stay in the free space list, and the second
							part size is whats left, and from it we allocate the required clustersCount of free clusters.
						 2) If the chunk is not big enough. We keep this chunk in mind, but try to find other more 
						     suiatable chunk. If will not find, we will use the kept chunk later (in FreeSpaceGet function),
							 without reserving the s_PreorderSize.
					 b. The first cluster of this chunk is not touching an active opened Stream file, So we can use
					    this chunk.
  \Parameters: 
    \- ppartno         : in, physical partition number  
	\- pclustersCount   : in,  Requested number of free contiguouses clusters
	                            out, actual number of contiguous clusters allocated.  
	\- anchorCluster   : in,  Try to get free block near this cluster
	\- first           : in,  First cluster to search from 
	\- pfirstCluster   : out, Pointer to the first cluster of free space found
	\- preorderedEntry : out, Pointer to preorderedEntry data structure of free space found.
	\- method : in, Allocation method.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FreeSpaceGetClusters) /* automatically added */ 
	EntryConfiguration	entry;
	CLUSTERTYPE         value = WRONG_CLUSTER, left = WRONG_CLUSTER, next;
	LPARTITION          *plpart_stream;
	int			        type ;
	XTVFSSTATUS         status = XTVFS_SUCCEED;
	int 				ret;

    /* Get pointer to the Stream partition structure */
	plpart_stream =  pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	if (!plpart_stream ) {
		XDEBUG_ERROR_1(0u,"FreeSpaceGetClusters: ppartno = %d,XFAT is not supported on this HDD",ppartno);
		return XTVFS_E_DEVICE;
	}

	/* Init preorderedEntry data structure */
	entry.size		= 0;              /* Size of free space found  */
	entry.first		= first;          /* First cluster of free space found */
	entry.previous	= WRONG_CLUSTER;  /* Previous chunk in list */
	entry.next		= WRONG_CLUSTER;  /* Next chunk in list */
	/* Loop on all entries in free list, starting from the specified first cluster */
	while(entry.first && (!*pfirstCluster) && (entry.first != TAIL )) {
        /* Get value from VFAT for <first> position */
		ret = pc_faxx(plpart_stream, entry.first, &value);
		if (!ret){
			return XTVFS_ERROR;
		}
		if (ClusterValue(value) > plpart_stream->maxfindex) {
			XDEBUG_ERROR_3(0u,"FreeSpaceGetClusters :ppartno = %d, Cluster value (=%lu) > Max Cluster number (=%lu) ",
				ppartno,ClusterValue(value), plpart_stream->maxfindex);
			assert(ClusterValue(value) <= plpart_stream->maxfindex);
			return XTVFS_ERROR;
		}
		/* If cluster not free, exit with error */
		if(!IsFree(value)) {
			XDEBUG_ERROR_2(0u,"FreeSpaceGetClusters:ppartno = %d, value(first) = %lu, Not Free ", ppartno,value);
			assert(IsFree(value));
			return XTVFS_ERROR;
		}
		/* If cluster type is not PREVIOUS, this is invalid chunk ! */
		if(ClusterType(value) != PREVIOUS) {
			XDEBUG_ERROR_2(0u,"FreeSpaceGetClusters: ppartno = %d,value(first) = %lu, Not PREVIOUS  ", ppartno,value);
			assert(ClusterType(value) == PREVIOUS);
			return XTVFS_ERROR;
		}
		/* The current chunk in the free space list we looked at, is valid */
		/* Save the PREVIOUS link of the chunk */
		entry.previous = ClusterValue(value);
        /* Check the second cluster in chunk */
		pc_faxx(plpart_stream, entry.first + 1, &value);
		if (ClusterValue(value) > plpart_stream->maxfindex) {
			XDEBUG_ERROR_3(0u,"FreeSpaceGetClusters: ppartno = %d,entry.size (=%lu) > maxfindex (=%lu) ",
				ppartno,ClusterValue(value), plpart_stream->maxfindex);
			assert(ClusterValue(value) <= plpart_stream->maxfindex);
			return XTVFS_ERROR;
		}
		/* Get the cluster type, and according to it analize the chunk */
		type = ClusterType(value);
		if(type == SIZE) {
			/* Chunk size is bigger than 2 clusters */
			/* Get size of chunk */
			entry.size = ClusterValue(value);
			/* Get the NEXT link of chunk */
			next = entry.first + entry.size - 1;
			if (next > plpart_stream->maxfindex) {
				assert(next <= plpart_stream->maxfindex);
				return XTVFS_ERROR;
			}
			ret = pc_faxx(plpart_stream, next, &entry.next);
			if (!ret){
				return XTVFS_ERROR;
			}
			if (ClusterType(entry.next) != NEXT) {
				XDEBUG_ERROR_3(0u, " FreeSpaceGetClusters:ppartno = %d, chunk NEXT != NEXT, cluster = %lu, type = %u",
					ppartno,entry.next, ClusterType(entry.next));
				assert(ClusterType(entry.next) == NEXT);
				return XTVFS_ERROR;
			}
			if (ClusterValue(entry.next) > plpart_stream->maxfindex) {
				XDEBUG_ERROR_3(0u," FreeSpaceGetClusters: ppartno = %d, entry.next (=%lu) > maxfindex (=%lu) ",
				ppartno,ClusterValue(entry.next), plpart_stream->maxfindex);
				assert(ClusterValue(entry.next) <= plpart_stream->maxfindex);
				return XTVFS_ERROR;
			}
		} else if(type == NEXT) {
			/* Chunk size is equal to 2 clusters */
			entry.next = value;
			entry.size = 2;
		}
		/* Validate valid chunk */
		if (!entry.size) {
			XDEBUG_ERROR_2(0u," FreeSpaceGetClusters : ppartno = %d,Invalid chunk, firstCluster = %lu ",
				ppartno,entry.first);
			assert(entry.size);
			return XTVFS_ERROR;
		}
		/* Check if the chunk we currently found in the list is big enough */
		if((*pclustersCount > entry.size)
			&& (method != PC_ALWAYS_TAKE_FIRST)){
			/* No sufficient size, search more */
			XDEBUG_LOW_REPORT_3(0u, "FreeSpaceGetClusters: ask %lu, have %lu, start %lu try once more", 
				*pclustersCount, entry.size, entry.first);
			/* Try the next chunk */
			entry.first = ClusterValue(entry.next);
			continue;
		}
		/* Sufficient size in entry (in chunk) for the requested space. */
		/* Get the cluster number before the chunk */
		left = entry.first - 1;
		/* If left = anchorCluster - we found the requested chunk. Use it. 
		   If left != anchorCluster - there is no (or not enough) free space next to the anchorCluster. Check if the first 
		     cluster of the chunk is right beside an opened Stream file. If yes, we will keep reserved 
			 s_PreorderSize of clusters to that file, before allocating the requested space. If the chunk is not 
		     big enough, we will remember it, but try to find other */
		if((anchorCluster != left) && ExtentActive( left+1) && s_PreorderSize[ppartno]) {
			/* No free space (or not enough free space) next to the anchorCluster, but it is contact with
			   other opened file. Check if we can leave s_PreorderSize of clusters to this file */
			if(   (    (entry.size < s_PreorderSize[ppartno] + *pclustersCount)
					&& (method != PC_ALWAYS_TAKE_FIRST))
				|| (   (entry.size < s_PreorderSize[ppartno] + 2) /* even 2 clusters are enough for PC_ALWAYS_TAKE_FIRST method*/
					&& (method == PC_ALWAYS_TAKE_FIRST)) 
				) 
			{
				/* No, chunk is not big enough. Keep it in mind and try find other chunk */
				*preorderedEntry = entry;
				XDEBUG_LOW_REPORT_2(0u, "FreeSpaceGetClusters: ask %lu, have %lu, but preordered, try once more", *pclustersCount, entry.size);
				/* Try the next chunk */
				entry.first = ClusterValue(entry.next);
				continue;
			}
			/* The found chunk is big enough. Save s_PreorderSize number of clusters from the chunk to the other
			    opened Stream file */
			/* The first part of the chunk will be with size = s_PreorderSize */
			pc_pfaxx(plpart_stream, entry.first + 1, MakeEntry(SIZE, s_PreorderSize[ppartno]));
			pc_pfaxx(plpart_stream, entry.first + s_PreorderSize[ppartno] - 2, MakeEntry(SIZE, s_PreorderSize[ppartno]));
			/* The NEXT cluster type of the first part of chunk will be set in FreeSpaceTake function later */
			/* The second part of the chunk will be with the rest space */
			entry.first += s_PreorderSize[ppartno];
			entry.previous = entry.first - 1;
			entry.size -= s_PreorderSize[ppartno];
		}
		/* Set output : first cluster of allocated free space */
		*pfirstCluster = entry.first;	
		/* Allocates the requested space */
		if (method == PC_ALWAYS_TAKE_FIRST) {
			if (entry.size < *pclustersCount){
				/* Print before modifying *pclustersCount */
				XDEBUG_LOW_REPORT_2(0u, "FreeSpaceGetClusters: ask %lu, have %lu, method is PC_ALWAYS_TAKE_FIRST, allocate what we have", *pclustersCount, entry.size);
				/* In this method, the chunk can be smaller than the origin pclustersCount that been asked*/
	      		*pclustersCount= entry.size;  
			}
			else {
				XDEBUG_LOW_REPORT_2(0u, "FreeSpaceGetClusters: ask %lu, have %lu", *pclustersCount, entry.size);
			}
      	} 
		
		status = FreeSpaceTake(&entry, *pclustersCount, plpart_stream);
	}
	return status;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS FreeSpaceTake(EntryConfiguration* pentry, unsigned long clustersCount, LPARTITION *plpart_stream)
/*!<
  \Description: Allocates the requested contiguous block size (clustersCount) from the 
                 given Free space entry (chunk).
  \Parameters: 
	\- pentry         : in, Pointer to EntryConfiguration data structure of found entry in free space list
	\- clustersCount  : in, Number of clusters to take.
	\- plpart_stream  : in, Pointer to Stream partition LPARTITION's structure.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status = XTVFS_SUCCEED;
	XDEBUG_DEFINE_FUNC(FreeSpaceTake) /* automatically added */ 
	int ppartno = LPART_TO_PPART_NUMBER(plpart_stream);
	unsigned long first_cluster = ClusterValue(pentry->first);

	/* Validate found entry values */
	if ( ClusterValue(pentry->size) > plpart_stream->maxfindex ) {
        XDEBUG_ERROR_3(0u,"OB@NDS : FreeSpaceTake :ppartno = %d, Value (pentry->size) (=%lu) > maxfindex (=%lu) !!!!!",
			ppartno,ClusterValue(pentry->size), plpart_stream->maxfindex);
		assert(ClusterValue(pentry->size) <= plpart_stream->maxfindex);
		return XTVFS_ERROR;
	}
	if (ClusterValue(pentry->first) > plpart_stream->maxfindex ) {
        XDEBUG_ERROR_3(0u,"OB@NDS : FreeSpaceTake :ppartno = %d, Value (pentry->first) (=%lu) > maxfindex (=%lu) !!!!!",
			ppartno,ClusterValue(pentry->first), plpart_stream->maxfindex);
		assert(ClusterValue(pentry->first) <= plpart_stream->maxfindex);
		return XTVFS_ERROR;
	}
	if (ClusterValue(pentry->previous) > plpart_stream->maxfindex) {
        XDEBUG_ERROR_3(0u,"OB@NDS : FreeSpaceTake : ppartno = %d, Value (pentry->previous) (=%lu) > maxfindex (=%lu) !!!!!",
			ppartno,ClusterValue(pentry->previous), plpart_stream->maxfindex);
		assert(ClusterValue(pentry->previous) <= plpart_stream->maxfindex);
		return XTVFS_ERROR;
	}
	/* Allocate the requested clusterCounts number of clusters */
	/* Calculate size of the rest of free chunk */
	pentry->size -= clustersCount;		
	/* Calculate the first cluster number of free chunk after reducing the allocated clusters */
	pentry->first += clustersCount;
	/* Left more than 1 free cluster in chunk ? */
	if(pentry->size <= 1) {	
		/* No */
		status = HashTableUpdateOnValueDelete(plpart_stream, first_cluster);
		/* The chunk is empty or 1 cluster left. Remove the chunk from the free space list by
		   connect between the chunk's previous chunk and the chunk's next chunk */
		Connect(ppartno,pentry->previous, ClusterValue(pentry->next));
		/* If one cluster left, add it the single free clusters counter */
		if(pentry->size == 1) {	
			/* Mark the cluster as regular empty in FAT */
			pc_pfaxx(plpart_stream, pentry->first , 0);
            /* Increment number of free single clusters */
			SINGLES_COUNT_INCREASE;
			/* Size of current chunk is 0 */
			pentry->size = 0;
		}
		XERR_GO_P(status, XTVFS_SUCCEED);
	} else {	
		/* Yes, left more than 1 cluster */
		assert(pentry->first <= plpart_stream->maxfindex);
		status = HashTableUpdateOnValueIncrease(ppartno, first_cluster, pentry->first);
		/* Update the links between the remaining chunk to the chunk's previous chunk */
		Connect(ppartno,pentry->previous, pentry->first);
		/* If left more than 2 clusters in chunk, add the 2 SIZE type clusters.
		   Note that if chunk size = 3, the 2 SIZE clusters will be written in the same cluster */
		if(pentry->size > 2) {
			pc_pfaxx(plpart_stream, pentry->first + 1, MakeEntry(SIZE, pentry->size));
			pc_pfaxx(plpart_stream, pentry->first + pentry->size - 2, MakeEntry(SIZE, pentry->size));
		}
	}
XDEBUG_EXIT_POINT
	return status;
}


/*---------------------------------------------------------------------------*/
static XTVFSSTATUS GetValueCheckingType(LPARTITION  *plpartStream, CLUSTERTYPE cluster,
							FatEntryType expectedEntryType, CLUSTERTYPE* pvalue)
/*!<
  \Description: returns value of FAT element and check its type
  \Parameters:
  	  \- plpartStream : in : stream partition
	  \- cluster : in : number of the element
	  \- expectedEntryType : in : expected type of FAT element
	  \- pvalue : out : value of FAT element
\*---------------------------------------------------------------------------*/
{
	CLUSTERTYPE value;
	XTVFSSTATUS status = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(GetValueCheckingType)  
	pc_faxx(plpartStream, cluster, &value);
	*pvalue = ClusterValue(value);	
        ASSERT_OR_PRINT_NO_DISK((int)expectedEntryType == ClusterType(value));
	XERR_GO_P((int)expectedEntryType, ClusterType(value));
	status = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return status;
}


/*---------------------------------------------------------------------------*/
static XTVFSSTATUS FreeFind(LPARTITION *plpartStream, CLUSTERTYPE clusterToFind, 
						int b_allocation, CLUSTERTYPE *pprev, CLUSTERTYPE *pnext)
	/*!<
	  \Description:	Find the place of clusterToFind in the free space list.
	  If free clusters bigger than clusterToFind exist, it should included into 
	  the list before them, otherwice on allocation it should be in the beginning
	  of the free list and on freeing it should be at the end of the free list 
	\Parameters:
		\- *plpartStream,: in : stream partition 
		\- clusterToFind,: in : cluster to find in free list
		\- b_allocation,: in : 1 - allocation (get from free space), 0 - freeing (add to free space) 
		\- *pprev, 	: out: 	- the last free cluster less then clusterToFind, 
								if there are free chunks after clusterToFind 
							- HEAD otherwice, if b_allocation = 1,
							- pc_faxx(TAIL) otherwice
		\- *pnext	: out: 	- the start of the first free chunk, bigger then the clusterToFind,
								if it exists
							- pc_faxx(HEAD)otherwice, if b_allocation = 1
							- TAIL otherwice
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS     status;
	XDEBUG_DEFINE_FUNC(FreeFind)  
	status = FreeChunkFind(plpartStream, clusterToFind, pnext);
	XERR_GO_P(status, XTVFS_SUCCEED);
	// if no free space with bigger LBA, start allocation from the beginning
	if((*pnext == TAIL) &&  b_allocation){  
		*pprev = HEAD;
		status = GetValueCheckingType(plpartStream, HEAD, NEXT, pnext);
	} else {
		status = GetValueCheckingType(plpartStream, *pnext, PREVIOUS, pprev);
	}	
XDEBUG_EXIT_POINT
	return status;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS NextFreeChunkStart(LPARTITION  *plpartStream, CLUSTERTYPE current,
										CLUSTERTYPE *pnext)
/*!<
  \Description: return start of the next free chunk
  \Parameters:
  	  \- plpartStream : in : stream partition
	  \- current : in : number of the first cluster of the current free chunk
	  \-pnext : out : start of the next free chunk
\*---------------------------------------------------------------------------*/
{	
	XDEBUG_DEFINE_FUNC(NextFreeChunkStart) 
	XTVFSSTATUS status = XTVFS_ERROR;
	CLUSTERTYPE size, last_free;
	int cluster_type;
	pc_faxx(plpartStream, current + 1, &size);
	cluster_type = ClusterType(size);
	if(cluster_type == SIZE){
		last_free = current + ClusterValue(size) - 1;
	} else {
		XERR_GO_P(cluster_type, NEXT);
		last_free = current + 1;
	}
	status = GetValueCheckingType(plpartStream, last_free, NEXT, pnext);
	XERR_GO_P(status, XTVFS_SUCCEED);
XDEBUG_EXIT_POINT
	ASSERT_OR_PRINT_NO_DISK(status == XTVFS_SUCCEED);
	return status;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS FreeChunkFind(LPARTITION  *plpartStream, CLUSTERTYPE clusterToFind,
									CLUSTERTYPE *pnextFreeCluster)
/*!<
	  \Description: Find minimal free cluster chunk bigger than clusterToFind
	  \Parameters:
 	  	  \- plpartStream : in : stream partition
		  \- clusterToFind : in : cluster number, we are looking
		  	for free cluster after it
	  \pnextFreeCluster: out : minimal free cluster bigger than clusterToFind, 
	  			TAIL, if not found
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(FreeChunkFind) 
	CLUSTERTYPE 	next_free_cluster_page, last;	
	XTVFSSTATUS 	status;
	  
	*pnextFreeCluster = TAIL;
	status = GetValueCheckingType(plpartStream, TAIL, PREVIOUS, &last);
	XERR_GO_P(status, XTVFS_SUCCEED);
	if(last > clusterToFind){	// next loops are bounded
		next_free_cluster_page = FREE_LIST_HASH_FUNCTION(clusterToFind);
		status = GetFreeListHashTableSlotValue(LPART_TO_PPART_NUMBER(plpartStream), 
								next_free_cluster_page, pnextFreeCluster);
		if(*pnextFreeCluster != 0){
			while((*pnextFreeCluster < clusterToFind) && (status == XTVFS_SUCCEED)){
				status = NextFreeChunkStart(plpartStream, *pnextFreeCluster, 
												pnextFreeCluster);
			}
		} else {
			while((*pnextFreeCluster == 0) && (status == XTVFS_SUCCEED)){
				next_free_cluster_page++;
				status = GetFreeListHashTableSlotValue(LPART_TO_PPART_NUMBER(plpartStream), 
								next_free_cluster_page, pnextFreeCluster);
			}
		}
	}
XDEBUG_EXIT_POINT
	XDEBUG_ASSERT(status == XTVFS_SUCCEED);
	return status;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS HashTableUpdateOnValueAdd(int ppartno, CLUSTERTYPE cluster)
/*!<
  \Description:Update s_FreeListHashTable with addition of free chunk, if necessary
				(free list in FAT) is updated by calling function after this call 
  \Parameters:
	  \- cluster : in : new free cluster number 
  \Use: Call the function on file deletion or GC and on returning excessive part of
  		the free chunk on allocation.	  
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status;
	XDEBUG_DEFINE_FUNC(HashTableUpdateOnValueAdd)  
	CLUSTERTYPE cluster_page, min_free_cluster_on_page;
	
	cluster_page= FREE_LIST_HASH_FUNCTION(cluster); 	/* FAT page number of the first and the last chunk clusters */
	status = GetFreeListHashTableSlotValue(ppartno, cluster_page, &min_free_cluster_on_page);
	XERR_GO_P(status, XTVFS_SUCCEED);
	/* write cluster in s_FreeListHashTable[cluster_page] if necessary */
	if((min_free_cluster_on_page == NO_FREE_CHUNK_START_ON_PAGE) || 
		(min_free_cluster_on_page > cluster)){
		status = SetFreeListHashTableSlotValue(ppartno, cluster_page, cluster); 	/* should succeed */
		XERR_GO_P(status, XTVFS_SUCCEED);
	}
XDEBUG_EXIT_POINT
	XDEBUG_ASSERT(status == XTVFS_SUCCEED);
	return status;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS HashTableUpdateOnValueDelete(LPARTITION *plpartStream, CLUSTERTYPE cluster)
/*!<
  \Description: Update s_FreeListHashTable with deletion of free chunk, if necessary
				(free list in FAT) is updated by calling function after this call
\Parameters:
  	  \- plpartStream : in : stream partition 
	  \- cluster : in : number of the first cluster of the deleted chunk
  \Pre: The function should be called before the free chunk use (FAT update)
  \Use: 1.Call the function on allocation. If you don't need the whole chunk, 
  		return the rest using HashTableUpdateOnValueAdd. 
  		2.Call the function on file deletion or GC, to delete the existing free
  		chunk from s_FreeListHashTable, if the new one contacts it from left
  		(the old first chunk cluster now will be not the first)
\*---------------------------------------------------------------------------*/
{
	CLUSTERTYPE next, cluster_page, next_cluster_page, min_free_cluster_on_page;
	XTVFSSTATUS status;
	XDEBUG_DEFINE_FUNC(HashTableUpdateOnValueDelete)  
	// FAT page number of the first chunk cluster
	cluster_page = FREE_LIST_HASH_FUNCTION(cluster);
	status = GetFreeListHashTableSlotValue(LPART_TO_PPART_NUMBER(plpartStream), 
							cluster_page, &min_free_cluster_on_page);
	XERR_GO_P(status, XTVFS_SUCCEED);
	// nothing to do if it is not the first in the page 
	if(min_free_cluster_on_page == cluster){
		status = NextFreeChunkStart(plpartStream, cluster, &next);
		XERR_GO_P(status, XTVFS_SUCCEED);
		next_cluster_page = FREE_LIST_HASH_FUNCTION(next);
		if((TAIL == next) || (cluster_page != next_cluster_page)){
			status = SetFreeListHashTableSlotValue(LPART_TO_PPART_NUMBER(plpartStream), 
				cluster_page, NO_FREE_CHUNK_START_ON_PAGE);
		} else {
			status = SetFreeListHashTableSlotValue(LPART_TO_PPART_NUMBER(plpartStream), cluster_page, next);
		}
	}
XDEBUG_EXIT_POINT
	XDEBUG_ASSERT(status == XTVFS_SUCCEED);
	return status;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS HashTableUpdateOnValueIncrease(int ppartno, CLUSTERTYPE oldCluster, CLUSTERTYPE newCluster)
/*!<
  \Description: Update s_FreeListHashTable on Increase of value of one element in Free List hash 
  It is called to Update s_FreeListHashTable on deletion of the part of free chunk
  (it is going to be allocated).FAT is updated by calling function after this call.
  \Parameters:
	  \- oldCluster : in : the value of the hash element to be changed
	  \- newCluster: in :  the new value of the element (should be bigger than oldCluster)
  \Use:	the function is called to Update s_FreeListHashTable on deletion of the part of free chunk
  (it is going to be allocated)	  
	\- oldCluster : in : it is the first cluster to be allocated (deleted from the free space)
	\- newCluster: in :  it is the first cluster of free chunk not to bee allocated,
						  (last allocated cluster + 1)
	\- example: Allocation of 2 clusters from free cluster chunk [1000, 1003]:	
				oldCluster = 1000, newCluster - 1002					  
\*---------------------------------------------------------------------------*/
{
	// FAT page number of old and new first chunk clusters
	CLUSTERTYPE old_cluster_page = FREE_LIST_HASH_FUNCTION(oldCluster), 
				new_cluster_page = FREE_LIST_HASH_FUNCTION(newCluster),
				min_free_cluster_on_old_page;
	int 		b_clusters_on_different_pages, b_old_cluster_is_min ;
	XTVFSSTATUS status = XTVFS_SUCCEED;
	XDEBUG_DEFINE_FUNC(HashTableUpdateOnValueIncrease)  
	status = GetFreeListHashTableSlotValue(ppartno, old_cluster_page, &min_free_cluster_on_old_page);
	XERR_GO_P(status, XTVFS_SUCCEED);
	b_clusters_on_different_pages = (old_cluster_page != new_cluster_page); 
	b_old_cluster_is_min = (oldCluster == min_free_cluster_on_old_page);
	if(b_clusters_on_different_pages && b_old_cluster_is_min){ 
	  	SetFreeListHashTableSlotValue(ppartno, old_cluster_page, NO_FREE_CHUNK_START_ON_PAGE); /* always succeed */
	} 
	if(b_clusters_on_different_pages || b_old_cluster_is_min){
	  	status = SetFreeListHashTableSlotValue(ppartno,new_cluster_page, newCluster);
		XERR_GO_P(status, XTVFS_SUCCEED);
	}
XDEBUG_EXIT_POINT
	XDEBUG_ASSERT(status == XTVFS_SUCCEED);
	return status;
}

/*---------------------------------------------------------------------------*/
static XTVFSSTATUS SetFreeListHashTableSlotValue(int ppartno, unsigned long pageNumber, unsigned long minFreeCluster)
{
	XTVFSSTATUS status = XTVFS_SUCCEED;
	XDEBUG_DEFINE_FUNC(SetFreeListHashTableSlotValue);
	if(pageNumber < FAT_INDEX_ARRAY_SIZE){
		s_FreeListHashTable[ppartno][pageNumber] = minFreeCluster;
	} else {
		XDEBUG_ERROR_3(01U,"ppartno = %d, pageNumber = %lu, FAT_INDEX_ARRAY_SIZE = %d",ppartno, pageNumber, FAT_INDEX_ARRAY_SIZE);
		XDEBUG_ASSERT(pageNumber < FAT_INDEX_ARRAY_SIZE);
		status = XTVFS_ERROR;
	}
	return status;
}

/* for Windows STATIC defined as not static, to enable its use in tests */
STATIC XTVFSSTATUS GetFreeListHashTableSlotValue(int ppartno, unsigned long pageNumber, unsigned long *pminFreeCluster)
{
	XTVFSSTATUS status = XTVFS_SUCCEED;
	XDEBUG_DEFINE_FUNC(GetFreeListHashTableSlotValue);
	if (pageNumber < FAT_INDEX_ARRAY_SIZE){
		*pminFreeCluster = s_FreeListHashTable[ppartno][pageNumber];
	} else {
		XDEBUG_ERROR_2(01U,"pageNumber = %lu, FAT_INDEX_ARRAY_SIZE = %d",pageNumber, FAT_INDEX_ARRAY_SIZE);
		XDEBUG_ASSERT(pageNumber < FAT_INDEX_ARRAY_SIZE);
		status = XTVFS_ERROR;
	}
	return status;
}


