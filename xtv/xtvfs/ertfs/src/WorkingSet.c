/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
\*****************************************************************************/
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <assert.h>
#endif /*__KERNEL__*/

/* project include files */
#include "xtvfs.h"
#include "xbit.h"
#include "root_dir_cpy.h"
#include "xtvdisk.h"

#define STATIC 
/*#include "root_dir_cpy_private.h"*/
/*#include "RootDirCpyInit_private.h"*/
#include "WorkingSet.h"
#include "xtvfs_xdebug.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("WorkingSet.c", XFS)
#define BAD_CLUSTER (unsigned long) 0xFFFFFFFF

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/* WORKING_SET methods */
/*===========================================================================*/
ROOT_DIR_CPY_STATUS WorkingSetInit(int ppartno,WORKING_SET *pworkingSet)
/*!<
  \Description: Init WorkingSet: set EOF pointer to 0.
  \Parameters: 
      \- ppartno
      \- pworkingSet : 
  \Returns: 
  ROOT_DIR_CPY_STATUS_OK in success
  ROOT_DIR_CPY_STATUS_NO_RAM if allocation failed
\*===========================================================================*/
{
	ROOT_DIR_CPY_STATUS	stat = ROOT_DIR_CPY_STATUS_OK;
	XDEBUG_DEFINE_FUNC(WorkingSetInit);

	stat = FileStateInit(ppartno,&pworkingSet->RootState, pworkingSet);
	XERR_GO(ROOT_DIR_CPY_STATUS_OK == stat);
	stat = FileStateInit(ppartno,&pworkingSet->CopyState, pworkingSet);
	XERR_GO(ROOT_DIR_CPY_STATUS_OK == stat);
	pworkingSet->Position = -1;
	pworkingSet->FixRegionStart = 0;
	pworkingSet->FixRegionEnd = 0;	
	stat = ROOT_DIR_CPY_STATUS_OK;
XDEBUG_EXIT_POINT
	return stat;
}

/*===========================================================================*/
void WorkingSetFree(int ppartno,WORKING_SET *pworkingSet)
/*!<
  \Description: frees the WorkingSet resources
  \Parameters: 
  \Returns: 
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(WorkingSetFree) /* automatically added */ 
	ROOT_DIR_CPY_STATUS	stat;

	stat = FileStateFree(ppartno,&pworkingSet->RootState);
	if(stat){
		XDEBUG_ERROR_1(0u," XTVFS:WorkingSetFree: FileStateFree failed , ppartno = %d!!!!!",ppartno);
	}
	stat = FileStateFree(ppartno,&pworkingSet->CopyState);
	if(stat){
		XDEBUG_ERROR_1(0u," XTVFS:WorkingSetFree: FileStateFree failed , ppartno = %d!!!!!",ppartno);
	}
}

/*===========================================================================*/
ROOT_DIR_CPY_STATUS WorkingSetSize(int ppartno,WORKING_SET *pworkingSet, int clustersCount)
/*!<
  \Description: Set file size, allocate memory, set all OK
  \Parameters: 
	  \- ppartno       : in : Physical partition number
      \- clustersCount : in : file size.
  \Returns: 
  ROOT_DIR_CPY_STATUS_OK in success
  ROOT_DIR_CPY_STATUS_NO_RAM if allocation failed
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(WorkingSetSize) /* automatically added */ 
	ROOT_DIR_CPY_STATUS stat;
	if(clustersCount > MAX_ROOT_SIZE){
		XDEBUG_WARNING_2(0u," XTVFS:WorkingSetSize: clustersCount = %d > MAX_ROOT_SIZE = %d !!!",
					clustersCount, MAX_ROOT_SIZE);
		clustersCount = MAX_ROOT_SIZE;
	}
	stat = FileStateSetSize(ppartno,&pworkingSet->RootState, clustersCount);
	if(stat){
		XDEBUG_ERROR_0(0u," XTVFS:WorkingSetSize: FileStateInit failed!!!!!");
		return stat;
	}
	stat = FileStateSetSize(ppartno,&pworkingSet->CopyState, clustersCount);
	if(stat){
		XDEBUG_ERROR_0(0u," XTVFS:WorkingSetSize: FileStateInit failed!!!!!");
		FileStateFree(ppartno,&pworkingSet->RootState);
		return stat;
	}
	return ROOT_DIR_CPY_STATUS_OK;
}

/*===========================================================================*/
void WorkingSetInitClusterPosition(WORKING_SET *pworkingSet) /*x*/
/*!<
  \Description: Set current position to the first sector of the first cluster
  \Parameters: 
  \Returns: 
\*===========================================================================*/
{
	pworkingSet->Position = 0;
}

/*===========================================================================*/
XTVFSSTATUS WorkingSetNextClusterPosition(WORKING_SET *pworkingSet, int couldIncrease)
/*!<
  \Description: Advance current position by 1 cluster
  \Parameters: 
      \- pworkingSet : 
	  \- couldIncrease : in: if 1 - EOF pointer could be moved, if 0 - couldn't
  \Returns: 
	XTVFS_SUCCEED on success
	XTVFS_E_EOF no advance becouse of EOF.
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(WorkingSetNextClusterPosition) /* automatically added */ 
	/* add check !!!!! */
	if(pworkingSet->Position >= MAX_ROOT_SIZE - 1){
		XDEBUG_WARNING_2(0u," XTVFS:WorkingSetNextClusterPosition: Position = %d >= (MAX_ROOT_SIZE = %d) - 1 !!!",
					pworkingSet->Position, MAX_ROOT_SIZE);
		return XTVFS_E_EOF;
	}
	if(!couldIncrease && (pworkingSet->Position >= pworkingSet->RootState.ClustersCount - 1)){
		XDEBUG_WARNING_2(0u," XTVFS:WorkingSetNextClusterPosition: Position = %d >= (ClustersCount = %d) - 1 !!!",
					pworkingSet->Position, pworkingSet->RootState.ClustersCount);
		return XTVFS_E_EOF;
	}
	pworkingSet->Position++;
	return XTVFS_SUCCEED;
}

/*===========================================================================*/
void WorkingSetPreviousClusterPosition(WORKING_SET *pworkingSet)
/*!<
  \Description: move backward current position by 1 cluster
  \Parameters: 
      \- pworkingSet : 
  \Returns: 
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(WorkingSetPreviousClusterPosition) /* automatically added */ 
	if(pworkingSet->Position <= 0){
		XDEBUG_WARNING_1(0u," XTVFS:WorkingSetPreviousClusterPosition: Position = %d <= 0 !!!",
					pworkingSet->Position);
		pworkingSet->Position = 0;
	} else {
		pworkingSet->Position--;
	}
}
/*===========================================================================*/
XTVFSSTATUS WorkingSetSectorsAreOK(WORKING_SET *pworkingSet, int sector, int* prootOK, int* pcopyOK)
/*!<
  \Description: Check files sectors states in the current cluster. Current position is not changed.
  \Parameters: 
      \- pworkingSet : 
      \- sector : in :  sector (bitmap position) offset in the current cluster
      \- prootOK : out: root file sector state 1 - OK, 0 - bad  
      \- pcopyOK : out: copy file sector state 1 - OK, 0 - bad
  \Returns: 
	XTVFS_SUCCEED on success
	XTVFS_E_EOF if sector is more.than file size
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(WorkingSetSectorsAreOK) /* automatically added */ 
	XTVFSSTATUS statr, statc;
	int absolute_position = (pworkingSet->Position * ROOT_CLUSTER_SIZE) + sector; /* from the file start */
	statr = FileStateSectorGet(&pworkingSet->RootState, absolute_position, prootOK);
	statc = FileStateSectorGet(&pworkingSet->CopyState, absolute_position, pcopyOK);
	if(statr || statc){
		XDEBUG_WARNING_1(0u," XTVFS:WorkingSetSectorsAreOK: EOF on absolute_position = %d  !!!", absolute_position);
		return XTVFS_E_EOF;
	}
	return XTVFS_SUCCEED;
}

/*===========================================================================*/
void WorkingSetFilesAreOK(WORKING_SET *pworkingSet, int* prootOK, int* pcopyOK)
/*!<
  \Description: Check global files states. 
  \Parameters: 
      \- pworkingSet : 
      \- prootOK : out: root file  state 1 - OK, 0 - bad  
      \- pcopyOK : out: copy file  state 1 - OK, 0 - bad
\*===========================================================================*/
{
	*prootOK = pworkingSet->RootState.FileIsOK;
	*pcopyOK = pworkingSet->CopyState.FileIsOK;
}

/*===========================================================================*/
int WorkingSetGetClustersCount(WORKING_SET *pworkingSet)
/*!<
  \Description: 
  \Parameters: 
      \- pworkingSet : 
  \Returns: Count of clusters in the file
\*===========================================================================*/
{
	return pworkingSet->RootState.ClustersCount;
}

/*===========================================================================*/
XTVFSSTATUS WorkingSetGetMaxRun(WORKING_SET *pworkingSet, int startSector, int *maxFile, int *maxRun)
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
{
	int			max_run[2], max_file;
	XTVFSSTATUS statr, statc;
	statr = FileStateGetMaxRunOK(&pworkingSet->RootState, startSector, &max_run[0]);
	statc = FileStateGetMaxRunOK(&pworkingSet->CopyState, startSector, &max_run[1]);
	if(statr | statc){
		return XTVFS_ERROR;
	}
	max_file = (max_run[1] > max_run[0]);
	*maxFile = max_file;
	*maxRun = max_run[max_file];
	return XTVFS_SUCCEED;
}

/*===========================================================================*/
XTVFSSTATUS WorkingSetFixRegionCalculate(WORKING_SET *pworkingSet, int startOffset)
/*!<
  \Description: Calculate Fix region for working set
  \Algorithm:
  1. find pworkingSet->FixRegionStart - the first Single Bad sector from the beginning
  2. find the pworkingSet->FixRegionEnd - The last Single Bad sector before (claster end or double bad sector) + 1
  \Parameters: 
      \- pworkingSet : 
	  \- startOffset - sector offset, where from to start calculation
  \Returns: XTVFS_ERROR in case of bug, otherwise XTVFS_SUCCEED

\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(WorkingSetFixRegionCalculate) /* automatically added */ 
	int	single_bad,  /* next single bad cluster or ROOT_CLUSTER_SIZE, if no found; */	
		last_single = -1; /* the last found single bad cluster */
	XTVFSSTATUS	stat;
	/* set working state for case of no single bad sectors */
	pworkingSet->FixRegionEnd	= 0;
	/* find first single bad sector */
	stat = WorkingSetSingleBadSectorFind(pworkingSet, startOffset, 1, &single_bad);
	pworkingSet->FixRegionStart = single_bad;
	/* search for the last single bad sector in the cluster */
	while( !stat && (single_bad < ROOT_CLUSTER_SIZE)){
		last_single = single_bad;		/* remember for FixRegionEnd calculation */
		stat = WorkingSetSingleBadSectorFind(pworkingSet, last_single + 1, 0, &single_bad);
	}
	if(!stat){
		pworkingSet->FixRegionEnd = last_single + 1;
	}
	if(stat){
		XDEBUG_WARNING_3(0u,"  WorkingSetFixRegionCalculate: stat = 0x%x, Position = %u, startOffset = %d !!!", 
					stat, pworkingSet->Position, startOffset);
	}
	return stat;
}

/*---------------------------------------------------------------------------*/
XTVFSSTATUS WorkingSetSingleBadSectorFind(WORKING_SET *pworkingSet, int startOffset, int b_skipDouble, int *psingleBad)
/*!<
  \Description: Find single bad sector, starting from startOffset
  \Parameters: 
      \- pworkingSet : 
      \- startOffset : offset in cluster, where to start
      \- b_skipDouble : if 0 - stop search on double bad sector and return bad sector error, if 1 - skip double bad sector
      \- psingleBad : number of single bad cluster, if found. ROOT_CLUSTER_SIZE otherwise
  \Returns: 
	XTVFS_SUCCEED on success
	XTVFS_E_EOF in case of bug
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(WorkingSetSingleBadSectorFind) /* automatically added */ 
	int sector, rootOK = 1, copyOK = 1;
	XTVFSSTATUS stat = XTVFS_SUCCEED;
	*psingleBad = ROOT_CLUSTER_SIZE;
	for( sector = startOffset; 
		(!stat) && (sector < ROOT_CLUSTER_SIZE) && (b_skipDouble || rootOK || copyOK);
		sector++)
	{
		stat = WorkingSetSectorsAreOK(pworkingSet, sector, &rootOK, &copyOK);
		if(rootOK != copyOK){
			*psingleBad = sector;
			break;
		}
	}
	if(stat){
		XDEBUG_WARNING_3(0u,"  WorkingSetSingleBadSectorFind: stat = 0x%x, Position = %u, sector = %d !!!", 
					stat, pworkingSet->Position, sector);
	}
	return stat;
}



/* FILE_STATE methods */
/*===========================================================================*/
ROOT_DIR_CPY_STATUS FileStateInit(int ppartno,FILE_STATE *pfileState, WORKING_SET *pworkingSet)
/*!<
  \Description: Init FileState: allocate memory, set all OK
  \Parameters: 
      \- ppartno
      \- pfileState : 
  \Returns: 
  ROOT_DIR_CPY_STATUS_OK in success
  ROOT_DIR_CPY_STATUS_NO_RAM if allocation failed
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(FileStateInit) /* automatically added */ 
	ROOT_DIR_CPY_STATUS	stat;

	pfileState->XBitHandle		= BAD_XBIT_HANDLE;
	pfileState->ClustersCount	= -1;
	pfileState->FileIsOK		= 1;
	pfileState->MyWorkingSet	= pworkingSet;
	pfileState->AbsoluteClusterNumber	= BAD_CLUSTER;
	stat = ClusterBufferAllocate(ppartno,&pfileState->ClusterBuffer, 1);
	if(stat){
		XDEBUG_ERROR_0(0u," XTVFS:FileStateInit: ClusterBufferAllocate failed!!!!!");
	}
	return stat;
}

/*===========================================================================*/
ROOT_DIR_CPY_STATUS FileStateFree(int ppartno,FILE_STATE *pfileState)
/*!<
  \Description: frees the FileState resources
  \Parameters: 
      \- ppartno
      \- pfileState : 
  \Returns: 
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(FileStateFree) /* automatically added */ 
	ROOT_DIR_CPY_STATUS	stat = ROOT_DIR_CPY_STATUS_OK;
	XTVFSSTATUS			xstat = XTVFS_SUCCEED;

	ClusterBufferFree(ppartno,&pfileState->ClusterBuffer, 1);
	pfileState->ClusterBuffer = 0;
	if(pfileState->XBitHandle != BAD_XBIT_HANDLE){
		xstat = XBIT_Free(pfileState->XBitHandle);
		pfileState->XBitHandle = BAD_XBIT_HANDLE;
	}
	if(xstat != XTVFS_SUCCEED){
		XDEBUG_ERROR_0(0u," XTVFS:FileStateFree: XBIT_Free failed!!!!!");
		assert(0);
		return ROOT_DIR_CPY_STATUS_ERROR;
	}
	return stat;
}

/*===========================================================================*/
XTVFSSTATUS FileStateSectorSetOK(FILE_STATE *pfileState, int offset, int isOK)
/*!<
  \Description: Set file sector state
  \Parameters: 
      \- pfileState : 
      \- offset : in : sector number relative to cluster start
      \- isOK : 1 - is OK, 0 - is bad
  \Returns: 
	XTVFS_SUCCEED on success
	XTVFS_E_EOF if sector is more.than file size
\*===========================================================================*/
{
	XDEBUG_DEFINE_FUNC(FileStateSectorSetOK) /* automatically added */ 
	XTVFSSTATUS stat;
	int sector = (pfileState->MyWorkingSet->Position * ROOT_CLUSTER_SIZE) + offset;
	stat = XBIT_Set(pfileState->XBitHandle, sector, isOK);
	pfileState->FileIsOK = pfileState->FileIsOK && isOK;
	if(stat){
		XDEBUG_ERROR_1(0u," XTVFS:FileStateSectorSetOK:EOF  sector %d !!!!!", sector);
		assert(!stat);
		return XTVFS_E_EOF;
	}
	return XTVFS_SUCCEED;
}

/*===========================================================================*/
XTVFSSTATUS FileStateClusterSetOK(FILE_STATE *pfileState)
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
{
	XDEBUG_DEFINE_FUNC(FileStateClusterSetOK) /* automatically added */ 
	XTVFSSTATUS stat;
	int sector = (pfileState->MyWorkingSet->Position * ROOT_CLUSTER_SIZE);
	stat = XBIT_SetRun1(pfileState->XBitHandle, sector, ROOT_CLUSTER_SIZE);
	if(stat){
		XDEBUG_ERROR_1(0u," XTVFS:FileStateClusterSetOK:EOF  sector %d !!!!!", sector);
		assert(!stat);
		return XTVFS_E_EOF;
	}
	return XTVFS_SUCCEED;
}

/*===========================================================================*/
int FileStateOK(FILE_STATE *pfileState)
/*!<
  \Description: return current sector state
  \Parameters: 
      \- pfileState : 
  \Returns: 
	1 - OK
	0 - bad
\*===========================================================================*/
{
	return pfileState->FileIsOK;
}

/*===========================================================================*/
XTVFSSTATUS FileStateGetMaxRunOK(FILE_STATE *pfileState, int sector, int *pmaxRun)
/*!<
  \Description: Get max OK run lenght, starting from absolute offset sector 
  \Parameters: 
      \- pfileState : 
      \- sector : sector (offset) in cluster, to start from
	  \- pmaxRun : out : max OK run lenght
  \Returns: XTVFS_ERROR if handle, position or sector is not valid, otherwise XTVFS_SUCCEED
\*===========================================================================*/
{
	XTVFSSTATUS stat;
	int			cluster_start;
	cluster_start = pfileState->MyWorkingSet->Position * ROOT_CLUSTER_SIZE;
	stat = XBIT_GetContinuousRange(pfileState->XBitHandle, sector + cluster_start,
									1, cluster_start + ROOT_CLUSTER_SIZE, pmaxRun);
	return stat;
}

/*===========================================================================*/
void FileStateSetCluster(FILE_STATE *pfileState, unsigned long cluster)
/*!<
  \Description: Remember absolute number of the current cluster
  \Parameters: 
      \- pfileState : 
      \- cluster : absolute number of the current cluster
  \Returns: 
\*===========================================================================*/
{
	pfileState->AbsoluteClusterNumber = cluster;
}

/*===========================================================================*/
ROOT_DIR_CPY_STATUS FileStateSetSize(int ppartno,FILE_STATE *pfileState, int clustersCount)
/*!<
  \Description: Set file size, allocate memory, set all OK
  \Parameters: 
      \- ppartno : in : Physical partition number
      \- clustersCount : in : file size.
  \Returns: 
  ROOT_DIR_CPY_STATUS_OK in success
  ROOT_DIR_CPY_STATUS_NO_RAM if allocation failed
\*===========================================================================*/
{
	XTVFSSTATUS stat;
	pfileState->ClustersCount = clustersCount;
	stat = XBIT_InitBitMap(ppartno,clustersCount*ROOT_CLUSTER_SIZE, &pfileState->XBitHandle);
	if(stat){
		XDBG_Printf(" \n FileStateSetSize : XBIT_InitBitMap failed, stat = 0x%x", stat);
		assert(!stat);
		return ROOT_DIR_CPY_STATUS_NO_RAM;
	}
	return ROOT_DIR_CPY_STATUS_OK;
}
/*===========================================================================*/
XTVFSSTATUS FileStateSectorGet(FILE_STATE *pfileState, int sector, int* psectorOK)
/*!<
  \Description: Get file sector state
  \Parameters: 
      \- pfileState : 
      \- sector : in : absolute sector number
	  \- psectorOK : out : 1 if sector OK, 0 if bad
  \Returns: XTVFS_ERROR if handle or index not valid, otherwise XTVFS_SUCCEED
\*===========================================================================*/
{
	XTVFSSTATUS stat;
	stat = XBIT_Get(pfileState->XBitHandle, sector, psectorOK);
	return stat;
}

/*===========================================================================*/
unsigned long FileStateGetCurrentCluster(FILE_STATE *pfileState)
/*!<
  \Description: Get absolute number of the last file cluster
  \Parameters: 
      \- pfileState : 
  \Returns: absolute number of the last file cluster
\*===========================================================================*/
{
	assert(pfileState->AbsoluteClusterNumber != BAD_CLUSTER);
	return pfileState->AbsoluteClusterNumber;
}

