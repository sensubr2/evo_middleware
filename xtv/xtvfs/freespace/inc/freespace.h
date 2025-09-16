/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================

  Project:		XTV
  Module:		XTVFS
  File:			FreeSpace.h
  Author:		Semion Zak, Ofer Ben-Eliyahu

  Description:  FreeSpace management for stream virtual partition.
  
	In FAT 32, FAT entry is really 28-bit entry. The high 4 bits are not used (always 0).
	Free cluster is designated by entry = 0.
	We extend the designation of free clusters to get bi-directional list of non-singular 
	free contiguous blocks:

	Every entry with 4 high bits != 0 will designate free cluster.
	It could be presented as: 
		struct{
			unsigned int type  : 4;    Type of cluster (REGULAR,PREVIOUS,SIZE,NEXT - see later)
			unsigned int value : 28;    Cluster value - Interpret value according to cluster type
		}
    
    HEAD : List head. Written in cluster 0 in the VFAT (not used cluster). Cluster type = NEXT.
	TAIL : List tail. Written in cluster 1 in the VFAT (not used cluster). Cluster type = PREVIOUS.

    Clusters Types :
	1. REGULAR : The normal used of clusters.
	             Also : used for single free clusters, which are not managed in the free space list.
	2. PREVIOUS : Means that the value of the cluster is the last cluster of previous free chunk
	               in the list.
	3. NEXT : Means that the value of the cluster is the first cluster of next free chunk in the list.
	4. SIZE : Means that the value of the cluster is the chunk size (number of clusters).

     Free chunks size possibilities :
	 1. Size = 1 cluster  => single cluster - managed only in FAT (not in list) and by counter.
	 2. Size = 2 clusters => structure of chunk will be : (PREVIOUS, NEXT).
	 3. Size = 3 clusters => structure of chunk will be : (PREVIOUS, SIZE, NEXT).
	 4. Size = 4 clusters => structure of chunk will be : (PREVIOUS, SIZE, SIZE, NEXT).
	 5. Size > 4 clusters => structure of chunk will be : (PREVIOUS, SIZE,,,, SIZE, NEXT).

     The free space list is actually written in the VFAT.

  ===========================================================================
  VSS file:    $Workfile: FreeSpace.h $    $Revision: 12 $
  VSS last change:    $Author: Obeneliy $    $Date: 31/03/04 17:16 $    $Modtime: 31/03/04 17:16 $
  
\*****************************************************************************/

#ifndef H_FREE_SPACE
#define H_FREE_SPACE

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "xtvdisk.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef enum  {
	REGULAR = 0,		/* Classic FAT Entry*/
/*	SINGULAR,			Singular free cluster. next field devided on two 14 - bit subfields - shift to previous/next free clusters*/
	PREVIOUS,			/* The first cluster of free contiguous block, next is number of the beginning of previous free block */
	NEXT,				/* The last cluster of free contiguous block, next is number of the beginning of next free block */
	SIZE				/* number of clusters in the free block */
} FatEntryType ;

#define TYPE_MASK  0xF0000000
#define VALUE_MASK 0xFFFFFFF

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*===========================================================================*/
void FreeSpaceInit(int ppartno);
/*!<
  \Description: Free Space subsystem initialization.
                IF ppartno == MAX_NUM_PHYS_PARTS - general XTVFS initialization
				otherwise, initialization of given physical partition.
  \Parameters:  
    \-ppartno  : in, physical partition number
  \Returns: None.
\*===========================================================================*/
void LinkFreeSpace(int ppartno);	
/*!<
  \Description: Translates classic FAT to LinkedFreeFAT. 
                Done in system initialization.
  \Parameters:  
    \-ppartno  : in, physical partition number
  \Returns: None.
\*===========================================================================*/
void SinglesCountDecr(int ppartno);
/*!<
  \Description: Decrements the single free clusters counter.
  \Parameters:  
      \-ppartno  : in, physical partition number
  \Returns: None.
\*===========================================================================*/
unsigned long GetSinglesCount(int ppartno);
/*!<
  \Description: Gets the single free clusters counter value.
  \Parameters:  
    \-ppartno  : in, physical partition number
  \Returns: Value of single free clusters counter.
\*===========================================================================*/
void FreeSpaceCheck(int ppartno,int b_equal);
/*!<
  \Description: Passes through the free space list, and checks the validity of the list and
                 each element of the list.
				If b_equal is TRUE, it also compares the known_free_clusterrs, which is 
				in the Stream partition LPARTITION data structure to the total free space found
				in the list plus the single free clusters.
				Errors of FreeSpaceCheck are only in assert.
  \Parameters:  
    \- ppartno : In physical partition number
	\- b_equal : in, If != 0, additional check will be done : 
	               LPARTITION->known_free_clusters == total_free_space_in_list + single_free_clusters
  \Returns: None.
\*===========================================================================*/
XTVFSSTATUS FreeSpaceAdd(int ppartno, unsigned long firstCluster, unsigned long clustersCount);
/*!<
  \Description: Add free contiguous block to free space list.
  \Parameters:  
    \- ppartno       : in, physical partition number
	\- firstCluster  : in, The first cluster number of the block.
	\- clustersCount : in, The block size (in clusters). 
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*===========================================================================*/
XTVFSSTATUS FreeSpaceAddSectors(int ppartno,XSECTOR firstSector, unsigned long sectorCount);
/*!<
  \Description: Add free contiguous block to free space list.
  \Parameters:  
    \- ppartno     : in, physical partition number
	\- firstSector : in, The first sector number of the block.
	\- sectorCount : in, The block size (in sectors). 
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*===========================================================================*/
XTVFSSTATUS FreeSpaceGet(int ppartno,unsigned long* pclustersCount, unsigned long anchorCluster,
						 unsigned long* firstCluster, int method);
/*!<
  \Description: Allocate free space from the free space list.
  \Parameters:  
    \- ppartno       : in,  physical partition number
	\- pclustersCount : in, The needed block size (in cluster). 
						    Out, The allocated size (in cluster). 
	\- anchorCluster : in,  Number of cluster of which try to get free block next to it.
	                        (used to try to achieve continuity in clusters of a file).
	\- firstCluster  : out, Number of first cluster in the allocated free block.
  	\- method : in, Allocation method. 
  \Returns: XTVFS_SUCCEED if ok, other if error.
\*===========================================================================*/
int BackgroundFreeChainIsBuisy(void);
/*  \Returns: 0, if there is no free chaih tasks, otherwise not 0 
\*===========================================================================*/
int BackgroundFreeChainWasOverFlowed(void);
/*!<
  \Description: Gets the status of the deletion task queue overflow counter
  \Parameters:  None.
  \Returns: 0 if there was no overflow, otherwise not 0 
\*===========================================================================*/
void ZeroBackgroundFreeChainBuisyCount(int ppartno);

void FreeSpaceUnInit(void);

/*===========================================================================*/
void ForegroundFreeChain(LPARTITION *plpart, CLUSTERTYPE cluster, CLUSTERTYPE lastCluster); 
/*!<
\Description: Delete the cluster chunk in foreground.
\Parameters:
\- plpart      : in, Pointer to the LPARTITION structure.
\- cluster     : in, The first cluster to clear.
\- lastCluster : in, The last cluster to clear (not included)
\Returns: None.
\*===========================================================================*/


#endif  /* H_FREE_SPACE */



