/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: XTVMA Tests APIs

  ===========================================================================
  VSS file:    $Workfile: XTVMA_Test.c $    $Revision: 4 $
  VSS last change:    $Author: Obeneliy $    $Date: 31/08/04 9:57a $    $Modtime: 31/08/04 9:44a $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>

/* project include files */
#include "xtvfsapi.h"
#include "xtvma_common.h"
#include "xtvmaapi.h"
#include "xtvfs.h"

#ifndef NEW_DEBUG
#include "newdebugstub.h"
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
/* Definitions for debug printouts - File name */
#ifdef NEW_DEBUG
XDEBUG_DEFINE_FILE_INFO(E_XDEBUG_XTVMA_TEST_ID, "XTVMA_TST");
#endif

#define CLUSTER_ALLOCATING_UNIT  2   /* The record driver request each time for 2 contiguous clusters */

/*****************************************************************************\
  \Constants
\*****************************************************************************/
extern const int g_StreamAllocationUnit;

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static XULONG enoughDiskFreeSpace (char *driveName, XULONG numRecordings, XULONG oneRecordSize);
static XULONG thereIsDiskSpace (char *driveName);
static XULONG Bytes2Clusters (XI64 *xnumBytes);
static XULONG MBytes2Clusters (XULONG numMBytes);
static XULONG Bytes2MBytes (XI64 *xnumBytes);
static void MBytes2Bytes (XULONG numMbytes, XI64 *xnumBytes);
static XSTATUS createRec (char *recName, xtvfsFile *handle);
static XTVFSSTATUS build_stream_file (xtvfsFile handle, xtvfsFile handle2, XULONG one_record_size, XULONG *actual_size);
static XSTATUS CreateCoupleRec (XULONG recIndex, char *rec_name_prefix, XULONG one_record_size, 
								XULONG fragmentation, XULONG *actualSize);
static XSTATUS CreateSingleRec (XULONG recIndex, char *rec_name_prefix, XULONG one_record_size, 
								XULONG *actualSize);
static XSTATUS deleteRecording (XULONG recIndex, char *rec_name_prefix);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
XSTATUS XTVMA_CreateTestRecordings (XULONG *num_records, XULONG *one_record_size, char *rec_name_prefix,
									XULONG fragmentation)
{
#ifdef NEW_DEBUG
	/* Definitions for debug printouts - Function name */
	XDEBUG_DEFINE_FUNC_INFO("XTVMA_CreateTestRecordings");
#endif
	XSTATUS stat = X_OK;
	XULONG  recIndex = 0;
	XULONG  actualSize;

	XDEBUG_TRACE2_4 ("Started : num_records = %u, one_record_size = %u, rec_name_prefix = %s, fragmentation = %u \n",
		*num_records, *one_record_size, rec_name_prefix, fragmentation);

	/* Check function parameters */
	if ( (fragmentation != FRAGMENTATION_NORMAL) && (fragmentation != FRAGMENTATION_REQUIRED) ) {
		XDEBUG_ERR2_0 ("Unknown fragmentation value !!!!!\n");
		*num_records = 0;
		*one_record_size = 0;
		return X_ERROR;
	}

	/* Create couples of recordings (the same code for all fragmentation levels) */
	while ( recIndex < ((XULONG)(*num_records/2))*2 ) {
		if ( enoughDiskFreeSpace ("a:", 2, *one_record_size) ) {
			/* Enough disk space to create both of the recordings */
			stat = CreateCoupleRec (recIndex, rec_name_prefix, *one_record_size, fragmentation, &actualSize);
			if (X_OK != stat) {
				XDEBUG_ERR2_1 ("CreateCoupleRec failed, recIndex = %u !!!!!\n", recIndex);
				*num_records = recIndex;
				if ( !recIndex) 
					*one_record_size = 0;
				else
					*one_record_size = actualSize;
				return X_ERROR;
			}
			recIndex = recIndex +2;
		}
		else {
			/* No space for 2 recordings. Check if enough space for one full size recording */
			if (enoughDiskFreeSpace ("a:", 1, *one_record_size) ) {
				/* Enough disk space to create one full size recording */
				stat = CreateSingleRec (recIndex, rec_name_prefix, *one_record_size, &actualSize);
				if (X_OK != stat) {
					XDEBUG_ERR2_1 ("CreateSingleRec failed, recIndex = %u !!!!!\n", recIndex);
					*num_records = recIndex;
					if ( !recIndex) 
						*one_record_size = 0;
					else
						*one_record_size = actualSize;
					return X_ERROR;
				}
				recIndex ++;
			}
			/* Create the last recording with the left space */
			if (thereIsDiskSpace ("a:") ) {
				stat = CreateSingleRec (recIndex, rec_name_prefix, *one_record_size, &actualSize);
				if (X_OK != stat) {
					XDEBUG_ERR2_1 ("CreateSingleRec failed, recIndex = %u !!!!!\n", recIndex);
					*num_records = recIndex;
					if ( !recIndex) 
						*one_record_size = 0;
					else
						*one_record_size = actualSize;
					return X_ERROR;
				}
				recIndex ++;
			}
			/* Now should be no disk space. Set the output parameters and exit */
			*num_records = recIndex;
			*one_record_size = actualSize;
			XDEBUG_TRACE2_4 ("Finished : actual num_records = %u, last record_size = %u, rec_name_prefix = %s, fragmentation = %u, \n",
				*num_records, *one_record_size, rec_name_prefix, fragmentation);
			return X_OK;
		}
	} /* while */
	
	/* We have enough disk space. Handle the last odd recording.
	   (code is different for the different levels of fragmentation) */
	/* Check if there were left recordings to create */
	if ( recIndex < (*num_records) ) {
		/* Yes, one more left */
		XULONG fregButNoSpace = 0;

		/* Check the fragmentation level to decide the amount of disk space needed */
		if ( fragmentation == FRAGMENTATION_REQUIRED ) {
			/* Dummy recording needed */
			/* Check if we have enough disk space */
			if ( enoughDiskFreeSpace ("a:", 2, *one_record_size) ) {
				/* Yes, enough free space */
				/* Create couple of recordings, but delete the last one afterwards */
				stat = CreateCoupleRec (recIndex, rec_name_prefix, *one_record_size, fragmentation, &actualSize);
				if (X_OK != stat) {
					XDEBUG_ERR2_1 ("CreateCoupleRec failed (last one), recIndex = %u !!!!!\n", recIndex);
					*num_records = recIndex;
					if ( !recIndex) 
						*one_record_size = 0;
					else
						*one_record_size = actualSize;
					return X_ERROR;
				}
				/* The index of the last recording (without the dummy one) */
				recIndex ++;
				/* Delete the last recording */
				stat = deleteRecording (recIndex, rec_name_prefix);
				if (X_OK != stat) {
					XDEBUG_ERR2_1 ("deleteRecording failed (dummy recording), recIndex = %u!!!!!\n",recIndex);
					*num_records = recIndex;
					if ( !recIndex) 
						*one_record_size = 0;
					else
						*one_record_size = actualSize;
					return X_ERROR;
				}
				/* Set the output parameters and exit */
				*num_records = recIndex;
				*one_record_size = actualSize;
				XDEBUG_TRACE2_4 ("Finished : actual num_records = %u, last record_size = %u, rec_name_prefix = %s, fragmentation = %u, \n",
					*num_records, *one_record_size, rec_name_prefix, fragmentation);
				return X_OK;
			}
			else {
				fregButNoSpace = 1;
			}
		}
		if ( (fragmentation == FRAGMENTATION_NORMAL) || fregButNoSpace) {
			/* Use the normal fragmentation, but check first that there is any disk space */
			if (thereIsDiskSpace ("a:") ) {
				stat = CreateSingleRec (recIndex, rec_name_prefix, *one_record_size, &actualSize);
				if (X_OK != stat) {
					XDEBUG_ERR2_1 ("CreateSingleRec failed (last one), recIndex = %u !!!!!\n", recIndex);
					*num_records = recIndex;
					if ( !recIndex) 
						*one_record_size = 0;
					else
						*one_record_size = actualSize;
					return X_ERROR;
				}
				recIndex ++;
			}
			/* Set the output parameters and exit */
			*num_records = recIndex;
			*one_record_size = actualSize;
			XDEBUG_TRACE2_4 ("Finished : actual num_records = %u, last record_size = %u, rec_name_prefix = %s, fragmentation = %u, \n",
				*num_records, *one_record_size, rec_name_prefix, fragmentation);
			return X_OK;
		}

	} /* If of the last recording */

	XDEBUG_TRACE2_5 ("Finished : actual num_records = %u, last record_size = %u, rec_name_prefix = %s, fragmentation = %u, stat = %d \n",
		*num_records, *one_record_size, rec_name_prefix, fragmentation, stat);
	return stat;
}
/*===========================================================================*/


/*---------------------------------------------------------------------------*/
static XSTATUS CreateCoupleRec (XULONG recIndex, char *rec_name_prefix, XULONG one_record_size, 
								XULONG fragmentation, XULONG *actualSize)
/*!<
  \Description: Create couple of recordings. 
                No disk space problems should occur.
  \Parameters:  
		\- recIndex        : in,  The index of the recording.
		\- rec_name_prefix : in,  The prefix of the recording name.
		\- one_record_size : in,  The size of each recording (MByte)
		\- fragmentation   : in,  Required fragmentation level.
		\- actualSize      : out, Actual size of the recordings.
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
#ifdef NEW_DEBUG
	/* Definitions for debug printouts - Function name */
	XDEBUG_DEFINE_FUNC_INFO("CreateCoupleRec");
#endif
	XSTATUS     stat;
	char      recName1[FILENAMESIZE], recName2[FILENAMESIZE];
	xtvfsFile   handle1, handle2;
	XTVFSSTATUS xstat, xstat2;

	/* Create the first recording */
	sprintf (recName1,"%s%d",rec_name_prefix,(int)recIndex);
	stat = createRec (recName1, &handle1);
	if (X_OK != stat) {
		XDEBUG_ERR2_1 ("createRec failed, recName1 = %s !!!!!\n", recName1);
		*actualSize = 0;
		return X_ERROR;
	}

	/* Create the second recording */
	sprintf (recName2,"%s%d",rec_name_prefix,(int)(recIndex+1));
	stat = createRec (recName2, &handle2);
	if (X_OK != stat) {
		XDEBUG_ERR2_1 ("createRec failed, recName2 = %s !!!!!\n", recName2);
		*actualSize = 0;
		return X_ERROR;
	}

	/* Build the stream files of the recordings, depending on the fragmentation level */
	if (fragmentation == FRAGMENTATION_NORMAL) {
		/* Build the stream files, one at a time */
		xstat = build_stream_file (handle1, (xtvfsFile)(-1), one_record_size, actualSize);
		if (XTVFS_SUCCEED != xstat) {
			XDEBUG_ERR2_3 ("build_stream_file failed, handle1 = %d, one_record_size = %u, xstat = %d !!!!!\n", 
			handle1, one_record_size, xstat);
			return X_ERROR;
		}
		xstat = build_stream_file (handle2, (xtvfsFile)(-1), one_record_size, actualSize);
		if (XTVFS_SUCCEED != xstat) {
			XDEBUG_ERR2_3 ("build_stream_file failed, handle2 = %d, one_record_size = %u, xstat = %d !!!!!\n", 
			handle2, one_record_size, xstat);
			return X_ERROR;
		}
	}
	else {
		/* Build the 2 stream files at the same time */
		xstat = build_stream_file (handle1, handle2, one_record_size, actualSize);
		if (XTVFS_SUCCEED != xstat) {
			XDEBUG_ERR2_4 ("build_stream_file failed, handle1 = %d, handle 2 = %d, one_record_size = %u, xstat = %d !!!!!\n", 
			handle1, handle2, one_record_size, xstat);
			return X_ERROR;
		}
	}
	xstat2 = XTVFS_Close (handle2);
	if (XTVFS_SUCCEED != xstat2) {
		XDEBUG_ERR2_1 ("XTVFS_Close failed, handle2 = %d !!!!!\n", handle2);
		return X_ERROR;
	}
	xstat2 = XTVFS_Close (handle1);
	if (XTVFS_SUCCEED != xstat) {
		XDEBUG_ERR2_1 ("XTVFS_Close failed, handle1 = %d !!!!!\n", handle1);
		return X_ERROR;
	}
	return X_OK;
}
/*---------------------------------------------------------------------------*/	              
static XSTATUS CreateSingleRec (XULONG recIndex, char *rec_name_prefix, XULONG one_record_size, 
								XULONG *actualSize)
/*!<
  \Description: Create one recording. 
                Disk space problems could occur.
  \Parameters:  
		\- recIndex        : in,  The index of the recording.
		\- rec_name_prefix : in,  The prefix of the recording name.
		\- one_record_size : in,  The size of each recording (MByte)
		\- actualSize      : out, Actual size of the recordings.
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
#ifdef NEW_DEBUG
	/* Definitions for debug printouts - Function name */
	XDEBUG_DEFINE_FUNC_INFO("CreateSingleRec");
#endif
	XSTATUS     stat;
	char      recName[FILENAMESIZE]; 
	xtvfsFile   handle;
	XTVFSSTATUS xstat, xstat2;

	/* Create the recording */
	sprintf (recName,"%s%d",rec_name_prefix,(int)recIndex);
	stat = createRec (recName, &handle);
	if (X_OK != stat) {
		XDEBUG_ERR2_1 ("createRec failed, recName = %s !!!!!\n", recName);
		*actualSize = 0;
		return X_ERROR;
	}

	/* Build the stream files of the recording */
	xstat = build_stream_file (handle, (xtvfsFile)(-1), one_record_size, actualSize);
	/* Close the file before checking the errors (because XTVFS_E_NOSPC is valid error to get */
	xstat2 = XTVFS_Close (handle);
	if (XTVFS_SUCCEED != xstat2) {
		XDEBUG_ERR2_1 ("XTVFS_Close failed, handle = %d !!!!!\n", handle);
		return X_ERROR;
	}
	if (XTVFS_SUCCEED != xstat) {
		/* Check if XTVFS_E_NOSPC error */
		if (XTVFS_E_NOSPC == xstat) {
			/* Yes, no space error */
			XDEBUG_TRACE2_1 ("build_stream_file : out of disk space, handle = %d\n",handle);				
			return X_OK;
		}
		else {
			/* No, other error */
			XDEBUG_ERR2_3 ("build_stream_file failed, handle = %d, one_record_size = %u, xstat = %d !!!!!\n", 
			handle, one_record_size, xstat);
			return X_ERROR;
		}
	}

	return X_OK;
}
/*---------------------------------------------------------------------------*/
static XSTATUS createRec (char *recName, xtvfsFile *handle)
/*!<
  \Description: Create the recording, and opens the stream file.
  \Parameters:  
		\- recName : in,  The recording name.
		\- handle  : out, Handle to the stream file.
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
#ifdef NEW_DEBUG
	/* Definitions for debug printouts - Function name */
	XDEBUG_DEFINE_FUNC_INFO("create_rec");
#endif
	XSTATUS     stat = X_OK;
	char       strFileName[FILENAMESIZE];
	XTVFSSTATUS xstat;

	stat = XTVMA_CreateRec (recName);
	if (X_OK != stat) {
		XDEBUG_ERR2_1 ("XTVMA_CreateRec failed, recName = %s !!!!!\n", recName);
		XTVMA_DeleteRec (recName);
		return (X_ERROR);
	}
	/* Get stream file name */
	stat = XTVMA_GetDrvRecID (recName, strFileName);  
	if (X_OK != stat) {
		XDEBUG_ERR2_1 ("XTVMA_GetDrvRecID failed, recName = %s !!!!!\n", recName);
		XTVMA_DeleteRec (recName);
		return (X_ERROR);
	}
	/* Create the stream file */
	xstat = XFS_Open (strFileName, XFS_MODE_TRUNCATE + XFS_MODE_CREATE + XFS_MODE_RDWR + XFS_MODE_VFS + XFS_MODE_WRITE,
		0, handle);
	if (XTVFS_SUCCEED != xstat) {
		XDEBUG_ERR2_2 ("XFS_Open failed, strFileName = %s, xstat = %d !!!!!\n", strFileName, xstat);
		XTVMA_DeleteRec (recName);
		return (X_ERROR);
	}
	return X_OK;
}
/*---------------------------------------------------------------------------*/
static XTVFSSTATUS build_stream_file (xtvfsFile handle, xtvfsFile handle2, XULONG one_record_size, XULONG *actual_size)
/*!<
  \Description: Allocates disk space for the stream files.
  \Parameters:  
		\- handle          : in,  Handle to the first stream file.
		\- handle2         : in,  Handle to the second stream file.
		\- one_record_size : in,  The required disk space for each file (Mbytes)
		\- actual_size     : out, The actual size (Mbytes)
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
#ifdef NEW_DEBUG
	/* Definitions for debug printouts - Function name */
	XDEBUG_DEFINE_FUNC_INFO("create_rec");
#endif
	XTVFSSTATUS xstat;
	XULONG      lba;
	XULONG      numAllocations;
	XI64        xAllocatedBytes, xsize;

	/* Calculate the number of allocations needed for each recording */
	numAllocations = MBytes2Clusters(one_record_size);
	/* Since the Record driver requests each time for allocation of 2 clusters, calculate the number
	    of couples that needed to be allocated. */
	/* Is odd number of clusters ? */
	if (numAllocations%2) {
		/* Yes, we need one more allocation (for the last single cluster) */
		numAllocations = numAllocations/2 + 1;
	}
	else {
		/* No */
		numAllocations = numAllocations/2;
	}

	/* Set the number of bytes to allocate each time */
	XI64SetLong (&xAllocatedBytes, 0, CLUSTER_ALLOCATING_UNIT*512*g_StreamAllocationUnit);

	/* Do loop to allocate the space */
	while (numAllocations) {
		xstat = XTVFS_GetFreeContiguousBlocks (handle, &xAllocatedBytes, (LBA *)&lba, 0);
		if (XTVFS_SUCCEED != xstat) {
			/* Check if no space */
			if (XTVFS_E_NOSPC == xstat) {
				/* Yes */
				XTVFS_GetSize (handle, &xsize);
				*actual_size = Bytes2MBytes (&xsize);
				return xstat;
			}
			else {
				/* No */
				XDEBUG_ERR2_2 ("XTVFS_GetFreeContiguousBlocks failed, handle = %d, lba = %u !!!!!\n",
					handle, lba);
				XTVFS_GetSize (handle, &xsize);
				*actual_size = Bytes2MBytes (&xsize);
				return xstat;
			}
		}
		/* check if need to allocate clusters to the second file */
		if ((xtvfsFile)(-1) != handle2) {
			/* Yes */
			xstat = XTVFS_GetFreeContiguousBlocks (handle2, &xAllocatedBytes, (LBA *)&lba, 0);
			if (XTVFS_SUCCEED != xstat) {
				/* Check if no space */
				if (XTVFS_E_NOSPC == xstat) {
					/* Yes */
					XTVFS_GetSize (handle2, &xsize);
					*actual_size = Bytes2MBytes (&xsize);
					return xstat;
				}
				else {
					/* No */
					XDEBUG_ERR2_2 ("XTVFS_GetFreeContiguousBlocks failed, handle2 = %d, lba = %u !!!!!\n",
						handle2, lba);
					XTVFS_GetSize (handle2, &xsize);
					*actual_size = Bytes2MBytes (&xsize);
					return xstat;
				}
			}

		} 
		numAllocations --;
	} /* while */

	/* The disk space was enough. The recording size is equal to the required size */
	*actual_size = one_record_size;
	/* Set the exact size of the files */
	MBytes2Bytes (*actual_size, &xsize);
	xstat = XTVFS_SetSize (handle,&xsize);
	if (XTVFS_SUCCEED != xstat) {
		XDEBUG_ERR2_2 ("XTVFS_SetSize failed, handle = %d, xsize = %s !!!!!\n",
			handle, XI64ToChar (&xsize));
		return xstat;					
	}
	/* Check if need to set size for the second file also */
	if ((xtvfsFile)(-1) != handle2) {
		/* Yes */
		xstat = XTVFS_SetSize (handle2,&xsize);
		if (XTVFS_SUCCEED != xstat) {
			XDEBUG_ERR2_2 ("XTVFS_SetSize failed, handle2 = %d, xsize = %s !!!!!\n",
						handle2, XI64ToChar (&xsize));
			return xstat;					
		}
	}
	return XTVFS_SUCCEED;
} 
/*---------------------------------------------------------------------------*/
static XSTATUS deleteRecording (XULONG recIndex, char *rec_name_prefix)
/*!<
  \Description: Deletes a recording
  \Parameters:  
		\- recIndex        : in, Index of the recording.
		\- rec_name_prefix : in, The recording name prefix.
  \Returns: XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{
#ifdef NEW_DEBUG
	/* Definitions for debug printouts - Function name */
	XDEBUG_DEFINE_FUNC_INFO("deleteRecording");
#endif
	XSTATUS     stat = X_OK;
	char       recName[FILENAMESIZE];

	sprintf (recName, "%s%d", rec_name_prefix, (int)recIndex);

	stat = XTVMA_DeleteRec (recName);
	return (stat);
}
/*---------------------------------------------------------------------------*/
static XULONG enoughDiskFreeSpace (char *driveName, XULONG numRecordings, XULONG oneRecordSize) 
/*!<
  \Description: Check if there is enough disk space.
  \Parameters:  
		\- driveName     : in, Drive name
		\- numRecordings : in, Number of recordings to be created.
		\- oneRecordSize : in, Size of each recording (MByte)
  \Returns: 1 if enough space, 0 if not
\*---------------------------------------------------------------------------*/
{
#ifdef NEW_DEBUG
	/* Definitions for debug printouts - Function name */
	XDEBUG_DEFINE_FUNC_INFO("enoughDiskFreeSpace");
#endif
	XTVFSSTATUS     xstat;
	XTVFSSpaceInfo  diskInfo;
	XULONG          freeSpaceClus, recSizeClus;

	xstat = XTVFS_DiskFreeSpace (driveName, &diskInfo);
	if (XTVFS_SUCCEED != xstat) {
		XDEBUG_ERR2_1 ("XTVFS_DiskFreeSpace failed, xstat = %d !!!!!\n", xstat);
		return 0;
	}

	/* Convert sizes in bytes and Mbytes to number of clusters */
	freeSpaceClus = Bytes2Clusters (&(diskInfo.diskfreespace));
	recSizeClus = MBytes2Clusters (oneRecordSize);
	
	/* Check if enough free space */
	if ( freeSpaceClus >= (numRecordings*recSizeClus))
		return 1;
	else
		return 0;
}
/*---------------------------------------------------------------------------*/
static XULONG thereIsDiskSpace (char *driveName)
/*!<
  \Description: Check if there is any disk space.
  \Parameters:  
		\- driveName     : in, Drive name
  \Returns: 1 if there is any disk space, 0 if not
\*---------------------------------------------------------------------------*/
{
#ifdef NEW_DEBUG
	/* Definitions for debug printouts - Function name */
	XDEBUG_DEFINE_FUNC_INFO("thereIsDiskSpace");
#endif
	XTVFSSTATUS     xstat;
	XTVFSSpaceInfo  diskInfo;
	XI64            xminAllocationUnit;

	xstat = XTVFS_DiskFreeSpace (driveName, &diskInfo);
	if (XTVFS_SUCCEED != xstat) {
		XDEBUG_ERR2_1 ("XTVFS_DiskFreeSpace failed, xstat = %d !!!!!\n", xstat);
		return 0;
	}
	XI64SetLong (&xminAllocationUnit, 0, CLUSTER_ALLOCATING_UNIT*512*g_StreamAllocationUnit);
	/* Check if enough free space */
	if ( XI64GE (&diskInfo.diskfreespace, &xminAllocationUnit) )
		return 1;
	else
		return 0;
}
/*---------------------------------------------------------------------------*/
static XULONG Bytes2Clusters (XI64 *xnumBytes)
/*!<
  \Description: Convert XI64 number in bytes to number of stream clusters (rounded up)
  \Parameters:  
		\- xnumBytes : in, Number of bytes.
  \Returns: Number of stream clusters.
\*---------------------------------------------------------------------------*/
{
#ifdef NEW_DEBUG
	/* Definitions for debug printouts - Function name */
	XDEBUG_DEFINE_FUNC_INFO("Bytes2Clusters");
#endif
	XI64    xoneClusterSize, xnumOfClusters, xnumBytesTruncated;
	XULONG  numOfClusters;
	XLONG   high;

	XI64SetLong (&xoneClusterSize, 0, 512*g_StreamAllocationUnit);
	XI64Div (&xnumOfClusters, xnumBytes, &xoneClusterSize);
	XI64GetLong (&xnumOfClusters, &high, &numOfClusters);
	XI64Mul (&xnumBytesTruncated, &xnumOfClusters, &xoneClusterSize);
	if ( !XI64Equal (xnumBytes, &xnumBytesTruncated) )
		numOfClusters ++;

	return numOfClusters;
}
/*---------------------------------------------------------------------------*/
static XULONG MBytes2Clusters (XULONG numMBytes)
/*!<
  \Description: Convert number in Mbytes (=1024^2) to number of stream clusters (rounded up)
  \Parameters:  
		\- numMBytes : in, Number of Mbytes.
  \Returns: Number of stream clusters.
\*---------------------------------------------------------------------------*/
{
#ifdef NEW_DEBUG
	/* Definitions for debug printouts - Function name */
	XDEBUG_DEFINE_FUNC_INFO("MBytes2Clusters");
#endif
	XI64    xnumBytes, xMByte;

	XI64SetLong (&xMByte,0, 1024*1024);
	XI64SetLong (&xnumBytes, 0, numMBytes);
	XI64Mul (&xnumBytes, &xnumBytes, &xMByte);

	return (Bytes2Clusters (&xnumBytes));
}
/*---------------------------------------------------------------------------*/
static XULONG Bytes2MBytes (XI64 *xnumBytes)
/*!<
  \Description: Convert number of bytes to number of MBytes (1M = 1024*1024)
  \Parameters:  
		\- xnumBytes : in, Number of bytes.
  \Returns: Number of MBytes
\*---------------------------------------------------------------------------*/
{
#ifdef NEW_DEBUG
	/* Definitions for debug printouts - Function name */
	XDEBUG_DEFINE_FUNC_INFO("Bytes2MBytes");
#endif

	XI64    xMByte, xnumOfMBytes; 
	XULONG  numOfMBytes;
	XLONG   high;

	XI64SetLong (&xMByte, 0, 1024*1024);
	XI64Div (&xnumOfMBytes, xnumBytes, &xMByte);
	XI64GetLong (&xnumOfMBytes, &high, &numOfMBytes);

	return numOfMBytes;
}
/*---------------------------------------------------------------------------*/
static void MBytes2Bytes (XULONG numMbytes, XI64 *xnumBytes)
/*!<
  \Description: Convert number in MBytes to number in bytes (1M = 1024*1024)
  \Parameters:  
		\- numMbytes : in,  Number of MBytes.
		\- xnumBytes : out, Number of bytes.
  \Returns: None.
\*---------------------------------------------------------------------------*/
{
#ifdef NEW_DEBUG
	/* Definitions for debug printouts - Function name */
	XDEBUG_DEFINE_FUNC_INFO("MBytes2Bytes");
#endif

	XI64    xnumOfMBytes, xMByte; 

	XI64SetLong (&xMByte, 0, 1024*1024);
	XI64SetLong (&xnumOfMBytes, 0, numMbytes);
	XI64Mul (xnumBytes, &xnumOfMBytes, &xMByte);

	return;
}



















