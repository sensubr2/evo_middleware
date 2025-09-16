/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Purpose: Coding standards H file template

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/


#ifndef _WORKING_SET_H_
#define _WORKING_SET_H_
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/* 
	Fix Region is  from the first sector(inclusive), good only in one file(after the beginning of cluster
	 or bad sector in both files) till the last sector, good only in one file(exclusive) 
	 (before end of cluster or bad sector in both files).
	 There could be 0 or more Fix Regions in the cluster.
	 Fix region should not include double bad sectors.
	 it means, that if there are bad sectors, FixRegionEnd points to double bad sector or it is equal to ROOT_CLUSTER_SIZE.
	 If there is no bad sectors in the cluster, FixRegionStart >= FixRegionEnd

  Data In Danger(DID) region for file is from the first bad sector(including) till the last bad sector in current cluster(excluding)
*/

typedef struct _file_state {
	unsigned char*			ClusterBuffer;			/* buffer of cluster size for IO */
	int						XBitHandle;				/* good sectors bitmap handle */  
	int						ClustersCount;			/* file Clusters Count */
	int						FileIsOK;				/* 0, if file has bad sectors, 1 otherwise */
	struct _working_set*	MyWorkingSet;			/* pointer to including WORKING_SET */ 
	unsigned long			AbsoluteClusterNumber;	/* Absolute Number of current Cluster */
} FILE_STATE;

typedef struct _working_set {
	FILE_STATE			RootState;
	FILE_STATE			CopyState;
	int					FixRegionStart;	/* current Fix Region Start(including) */		
	int					FixRegionEnd;	/* current Fix Region end (excluding)*/
	int					Position;		/* current cluster number (relative to files) */
} WORKING_SET;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/* WORKING_SET methods */
/*===========================================================================*/
ROOT_DIR_CPY_STATUS WorkingSetInit(int ppartno,WORKING_SET *pworkingSet);
/*!<
  \Description: Init WorkingSet: set EOF pointer to 0.
  \Parameters: 
      \- ppartno
      \- pworkingSet : 
  \Returns: 
  ROOT_DIR_CPY_STATUS_OK in success
  ROOT_DIR_CPY_STATUS_NO_RAM if allocation failed
\*===========================================================================*/
/*===========================================================================*/
ROOT_DIR_CPY_STATUS WorkingSetSize(int ppartno,WORKING_SET *pworkingSet, int clustersCount);
/*!<
  \Description: Set file size, allocate memory, set all OK
  \Parameters: 
	  \- ppartno       : in : Physical partition number
      \- clustersCount : in : file size.
  \Returns: 
  ROOT_DIR_CPY_STATUS_OK in success
  ROOT_DIR_CPY_STATUS_NO_RAM if allocation failed
\*===========================================================================*/
/*===========================================================================*/
void WorkingSetFree(int ppartno,WORKING_SET *pworkingSet);
/*!<
  \Description: frees the WorkingSet resources
  \Parameters: 
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
void WorkingSetInitClusterPosition(WORKING_SET *pworkingSet); 
/*!<
  \Description: Set current position to the first sector of the first cluster
  \Parameters: 
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XTVFSSTATUS WorkingSetNextClusterPosition(WORKING_SET *pworkingSet, int couldIncrease); 
/*!<
  \Description: Advance current position by 1 cluster
  \Parameters: 
      \- pworkingSet : 
	  \- couldIncrease : in: if 1 - EOF pointer could be moved, if 0 - couldn't
  \Returns: 
	XTVFS_SUCCEED on success
	XTVFS_E_EOF no advance becouse of EOF.
\*===========================================================================*/
/*===========================================================================*/
void WorkingSetPreviousClusterPosition(WORKING_SET *pworkingSet);
/*!<
  \Description: move backward current position by 1 cluster
  \Parameters: 
      \- pworkingSet : 
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
XTVFSSTATUS WorkingSetSectorsAreOK(WORKING_SET *pworkingSet, int sector, int* prootOK, int* pcopyOK); 
/*!<
  \Description: Check files sectors states. Current position is not changed.
  \Parameters: 
      \- pworkingSet : 
      \- sector : in :  sector (bitmap position) offset to current position
      \- prootOK : out: root file sector state 1 - OK, 0 - bad  
      \- pcopyOK : out: copy file sector state 1 - OK, 0 - bad
  \Returns: 
	XTVFS_SUCCEED on success
	XTVFS_E_EOF if sector is more.than file size
\*===========================================================================*/
/*===========================================================================*/
void WorkingSetFilesAreOK(WORKING_SET *pworkingSet, int* prootOK, int* pcopyOK); 
/*!<
  \Description: Check global files states. 
  \Parameters: 
      \- pworkingSet : 
      \- prootOK : out: root file  state 1 - OK, 0 - bad  
      \- pcopyOK : out: copy file  state 1 - OK, 0 - bad
\*===========================================================================*/

/*===========================================================================*/
int WorkingSetGetClustersCount(WORKING_SET *pworkingSet); 
/*!<
  \Description: 
  \Parameters: 
      \- pworkingSet : 
  \Returns: Count of clusters in the file
\*===========================================================================*/

/*===========================================================================*/
XTVFSSTATUS WorkingSetGetMaxRun(WORKING_SET *pworkingSet, int startSector, int *maxFile, int *maxRun);
/*!<
  \Description: Calculate max run of both files(number of contiguous good sectors)
  \Parameters: 
      \- pworkingSet : in: 
      \- start_Sector : in: relative sector number (in cluster) where from to start count.
      \- maxFile : out : 1, if copy has bigger run, than root , 0 - otherwise 
	  \- maxRun : out :Maximum of two files number of contiguous good sectors
  \Returns: 
	XTVFS_SUCCEED on success
	XTVFS_ERROR   in case of bug
\*===========================================================================*/

/*===========================================================================*/
XTVFSSTATUS WorkingSetFixRegionCalculate(WORKING_SET *pworkingSet, int startOffset);
/*!<
  \Description: Calculate Fix region for working set
  \Parameters: 
      \- pworkingSet : 
	  \- startOffset : cluster sector, from which to start calculation
\*===========================================================================*/
/*---------------------------------------------------------------------------*/
XTVFSSTATUS WorkingSetSingleBadSectorFind(WORKING_SET *pworkingSet, int startOffset, int b_skipDouble, int *psingleBad);
/*!<
  \Description: Find single bad sector, starting from startOffset
  \Parameters: 
      \- pworkingSet : 
      \- startOffset : offset in cluster, where to start
      \- b_skipDouble : if 0 - stop search on double bad sector and return bad sector error, if 1 - skip double bad sector
      \- psingleBad : number of singhle bad cluster, if found. Not changed otherwise
  \Returns: 
	XTVFS_SUCCEED on success
	XTVFS_E_EOF in case of bug
\*---------------------------------------------------------------------------*/

/* FILE_STATE methods */
/*===========================================================================*/
ROOT_DIR_CPY_STATUS FileStateInit(int ppartno,FILE_STATE *pfileState, WORKING_SET *pworkingSet);
/*!<
  \Description: Init FileState: allocate memory, set all OK
  \Parameters: 
      \- ppartno
      \- pfileState : 
  \Returns: 
  ROOT_DIR_CPY_STATUS_OK in success
  ROOT_DIR_CPY_STATUS_NO_RAM if allocation failed
\*===========================================================================*/
/*===========================================================================*/
ROOT_DIR_CPY_STATUS FileStateFree(int partno,FILE_STATE *pfileState);
/*!<
  \Description: frees the FileState resources
  \Parameters: 
      \- ppartno
      \- pfileState : 
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
ROOT_DIR_CPY_STATUS FileStateSetSize(int ppartno,FILE_STATE *pfileState, int clustersCount);
/*!<
  \Description: Set file size, allocate memory, set all OK
  \Parameters: 
      \- ppartno : in : Physical partition number
      \- clustersCount : in : file size.
  \Returns: 
  ROOT_DIR_CPY_STATUS_OK in success
  ROOT_DIR_CPY_STATUS_NO_RAM if allocation failed
\*===========================================================================*/
/*===========================================================================*/
XTVFSSTATUS FileStateSectorSetOK(FILE_STATE *pfileState, int sector, int isOK);
/*!<
  \Description: Set file sector state
  \Parameters: 
      \- pfileState : 
      \- sector : in : sector number
      \- isOK : 1 - is OK, 0 - is bad
  \Returns: 
	XTVFS_SUCCEED on success
	XTVFS_E_EOF if sector is more.than file size
\*===========================================================================*/

/*===========================================================================*/
XTVFSSTATUS FileStateSectorGet(FILE_STATE *pfileState, int sector, int* psectorOK);
/*!<
  \Description: Get file sector state
  \Parameters: 
      \- pfileState : 
      \- sector : in : absolute sector number
	  \- psectorOK : out : 1 if sector OK, 0 if bad
  \Returns: XTVFS_ERROR if handle or index not valid, otherwise XTVFS_SUCCEED
\*===========================================================================*/

/*===========================================================================*/
int FileStateOK(FILE_STATE *pfileState);
/*!<
  \Description: return current sector state
  \Parameters: 
      \- pfileState : 
  \Returns: 
	1 - OK
	0 - bad
\*===========================================================================*/

/*===========================================================================*/
/*!<
  \Description: Get max OK run lenght, starting from absolute offset sector 
  \Parameters: 
      \- pfileState : 
      \- sector : sector (offset) in cluster, to start from
	  \- pmaxRun : out : max OK run lenght
  \Returns: XTVFS_ERROR if handle, position or sector is not valid, otherwise XTVFS_SUCCEED
\*===========================================================================*/

/*===========================================================================*/
void FileStateSetCluster(FILE_STATE *pfileState, unsigned long cluster);
/*!<
  \Description: Remember absolute number of the current cluster
  \Parameters: 
      \- pfileState : 
      \- cluster : absolute number of the current cluster
  \Returns: 
\*===========================================================================*/
/*===========================================================================*/
unsigned long FileStateGetCurrentCluster(FILE_STATE *pfileState);
/*!<
  \Description: Get absolute number of the last file cluster
  \Parameters: 
      \- pfileState : 
  \Returns: absolute number of the last file cluster
\*===========================================================================*/

/*===========================================================================*/
XTVFSSTATUS FileStateGetMaxRunOK(FILE_STATE *pfileState, int sector, int *pmaxRun);
/*!<
  \Description: Get max OK run lenght, starting from absolute offset sector 
  \Parameters: 
      \- pfileState : 
      \- sector : sector (offset) in cluster, to start from
	  \- pmaxRun : out : max OK run lenght
  \Returns: XTVFS_ERROR if handle, position or sector is not valid, otherwise XTVFS_SUCCEED
\*===========================================================================*/
/*===========================================================================*/
XTVFSSTATUS FileStateClusterSetOK(FILE_STATE *pfileState);
/*!<
  \Description: Set file cluster state to be OK
  \Parameters: 
      \- pfileState : 
      \- sector : in : sector number
      \- isOK : 1 - is OK, 0 - is bad
  \Returns: 
	XTVFS_SUCCEED on success
	XTVFS_E_EOF if sector is more.than file size
\*===========================================================================*/

#endif  /* _WORKING_SET_H_ */
