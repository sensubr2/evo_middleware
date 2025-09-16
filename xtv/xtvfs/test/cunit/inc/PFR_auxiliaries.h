
/*****************************************************************************\
  Copyright (C) 2009  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Header file for test auxiliaries. Test auxiliaries are functions
  intended to be used by test software on top of XTVFS APIs. 

  ===========================================================================
  VSS file:    $Workfile: xtvfs_test_support.h $    $Revision: 1 $
  VSS last change:    $Author: edinur $    $Date: 17/12/2008 17:43 $   
  
\*****************************************************************************/

#ifndef H_PFR_AUXILIARIES
#define H_PFR_AUXILIARIES

/*****************************************************************************\
\Include files
\*****************************************************************************/
#include "xtvfsapi.h"


/**********************************************\
DEFINITIONS
\**********************************************/
#define DEVICE_NAME_BUFFER_SIZE 20   
static int s_isFusionEmulation = 0;

/**********************************************\
Function Prototypes
\**********************************************/

/* @brief Create stream file. */
XTVFSSTATUS PFRAUX_CreateXtvfsTestFileVarSize(char * filename, unsigned long size) ;  

/* @brief Create stream file with numOfClusters clusters allocated.
		numOfUnusedSectors is the diff between the used size to the allocated size.*/
XTVFSSTATUS PFRAUX_CreateSequenceFile(char * filename, unsigned long numOfClusters, int numOfUnusedSectors);

/* @brief Create stream file with 1000 clusters. */
XTVFSSTATUS PFRAUX_CreateXtvfsTestFile(char * filename) ;

/* @brief Create fragmented stream file in size of numOfClusters clusters */
XTVFSSTATUS PFRAUX_CreateXtvfsTestFileVarSizeFragmented(char * filename, unsigned long numOfClusters);  

/* @brief Create fragmented stream file in size of numOfClusters clusters 
		 numOfUnusedSectors is the diff between the used size AND the allocated size.*/
XTVFSSTATUS PFRAUX_CreateFragmentedFile(char * filename, unsigned long numOfClusters, int numOfUnusedSectors);

/*  @brief Truncate numOfExt2Truncate extents from the extent file and set EOF in the new last extent */
XTVFSSTATUS PFRAUX_TruncateExtentFileAndSetEOF(char * filename, int numOfExt2Truncate);

/* @brief Add New Extent and set it as EOF.
*/
XTVFSSTATUS PFRAUX_AddExtentAndSetItEOF(char * filename, int numOfclustersInLastExt, int b_copypreviousExtent);

/* @brief  Truncate the last extent (8 bytes) from the extent file. */
XTVFSSTATUS PFRAUX_TruncateExtentFile(char * filename) ;

/*  @brief Truncate numOfExt2Truncate extents from the extent file */
XTVFSSTATUS PFRAUX_TruncateExtentFile_EX(char * filename, int numOfExt2Truncate);

/* @brief Add new extent after the last extent. */
XTVFSSTATUS PFRAUX_SpoilExtentFileByAppend(char * filename) ;

/* @brief Add new extent after the last extent. Can also copy the last extent before adding new extent. */
XTVFSSTATUS PFRAUX_AppendExtentFile1BadExtent(char * filename, int b_copyLastExtent); 

/* @brief Check that a given stream file is valid by appending 10 clusters in the end. */
XTVFSSTATUS PFRAUX_CheckXtvfsTestFileValidity(char * filename); 

/* @brief  Check that a given stream file is valid by appending 10 clusters in the end and compare is fsize to the given size in clusters  */
XTVFSSTATUS PFRAUX_CheckXtvfsTestFileValidityAndSize(char * filename, int expected_fsize_in_clusters);

/* @brief  Check that a given stream file is valid by appending 10 clusters in the end and compare is fsize to the given size in sectors */
XTVFSSTATUS PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(char * filename, unsigned long expected_fsize_in_sectors);

/* @brief Free range in file (GC). */

XTVFSSTATUS PFRAUX_FreeRangeInFile(char * filename ,unsigned long start_sector, unsigned long sectors2Free); 

/* @brief Add clusters to the FAT chain and update the fsize. The extent file s not updated. */
XTVFSSTATUS PFRAUX_AddChainToFile(char *filename,unsigned long num_of_cluster_to_add); 

/* @brief Cut clusters from the FAT chain and fsize . The extent file s not updated. */
XTVFSSTATUS PFRAUX_RemoveChainFromFile(char *filename,unsigned long num_of_cluster_to_cut); 

/* @brief IncrPFRAUX_ease / Decrease fsize. */
XTVFSSTATUS PFRAUX_ChangeFsize(char *filename, XI64 *delta);

/* @brief  Spoil the last extent such as the offset decreased in 3008 sectors and the lba increased in 3008 sectors. */
XTVFSSTATUS PFRAUX_SpoilExtentFile(char * filename, int clustersCount, int bIncreaseLBA); 

/* @brief Change the last extent offset and lba */
XTVFSSTATUS PFRAUX_ChangeLastExtent(char * filename,int sec2add2offset,int sec2add2lba);

/* @brief  Change the last extent lba to represent EOF extent*/
XTVFSSTATUS PFRAUX_SetEOFInLastExtent(char * filename);

/* @brief Change the last extent offset such as the alignment will be for sector and not for cluster */
XTVFSSTATUS PFRAUX_ChangeLastExtentAlignment(char * filename, int sectors2Reduce);

/* @brief  Set 0 or EOF in the FAT in the clIndex cluster of the stream file
    If setZero==1, set 0. Otherwise, set EOF.
*/
XTVFSSTATUS PFRAUX_SetZeroOrEOFInFatCluster(char *filename, int clIndex, int setZero);

/* @brief Set 0 in the FAT in the clIndex cluster of the stream file */
XTVFSSTATUS PFRAUX_ZeroFatCluster(char *filename, int clIndex);

/* @brief  Set EOF in the FAT in the clIndex cluster of the stream file */
XTVFSSTATUS PFRAUX_SetEOFInFatCluster(char *filename, int clIndex);


/* @brief Check the fszie of the file  */
XTVFSSTATUS PFRAUX_CheckFileFSizeInSectors(xtvfsFile file_handle, unsigned long expected_fsize_in_sectors);

/* @brief  Format as partition based (if asPartitionBased==1) or disk based. (simulate Fusion) */
XTVFSSTATUS PFRAUX_Rebind(EXTENT_FILE_BASE extentFileBase, int bFormat);

/* @brief Create Orchid files, i.e. files that its last extent offset represent the file size (aligned to sector)
	and not as the new format which the last extent offset represent the allocated size (aligned to cluster).*/
XTVFSSTATUS PFRAUX_CreateOrchidFiles(void);

/* @brief Delete the created Orchid files (by CreateOrchidFiles())*/
XTVFSSTATUS PFRAUX_DeleteOrchidFiles(void);

/* @brief Set in fragmentedFileName a variation name of streamFileName*/
void PFRAUX_BuildFragmentedFileName(char * streamFileName, char* fragmentedFileName);

/* @brief Run XTVFS_TASK_AccelerateDeletionTask in a loop untill it finish to delete all the files*/
XTVFSSTATUS PFRAUX_AccelerateDeletionTaskTillTheEnd(void);

/* @brief set ExtentBase type */
void PFRAUX_SetExtentTypeName(EXTENT_FILE_BASE ExtentfileBase) ;

/* @ zero out two last extents */
XTVFSSTATUS PFRAUX_LastExtent0(char * filename);

#endif /* H_PFR_AUXILIARIES*/
