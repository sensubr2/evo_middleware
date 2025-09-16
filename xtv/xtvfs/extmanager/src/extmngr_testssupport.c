/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Tests support functions for Extent Manager.

  ===========================================================================
  VSS file:    $Workfile: ExtMngr_TestsSupport.c $    $Revision: 3 $
  VSS last change:    $Author: Szak $    $Date: 8/04/04 17:44 $    $Modtime: 7/29/04 14:00 $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <assert.h>
#endif/* __KERNEL__*/

/* project include files */
#include "xtvfs.h"
#include "extent.h"
#include "extmanager.h"
#include "freespace.h"
#include "xtvdisk.h"
#include "xtvfstest.h"
#include "xtvfs_xdebug.h"
#include "ExtentClusterApi.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE("extmngr_testsupport.c",XFS)

#define EOF_MARK   (unsigned long)0x0fffffff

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
static XTVFSSTATUS GetFATContiguousBlock (LPARTITION *plpart_stream,CLUSTERTYPE currentCluster, unsigned long *FATContinguousBlockSize, 
										  CLUSTERTYPE *nextCluster);
/* compare extent file with FAT chain */
static XTVFSSTATUS CompareLoop(
					LPARTITION* 	plpartStream,
					PC_FILE 		*pfile, 
					unsigned long 	strFileSize, 
					int 			ExtFileMemHandle,
		 	 	 	CLUSTERTYPE 			fileOffset, 		//in, file offset to start comparison
		 	 	 	int 			context
		 	 	 	)
{
	unsigned long 	i = 0;
	XTVFSSTATUS 	extent_get_ret = 0, ret=XTVFS_ERROR;
	CLUSTERTYPE 	current_cluster;
	CLUSTERTYPE 	ext_size;
	int 			current_extent;
	CLUSTERTYPE 	next_ext_cluster;
	CLUSTERTYPE 	ext_cluster;
	unsigned long 	FAT_continguous_block_size;
	CLUSTERTYPE 	next_FAT_cluster;
	XDEBUG_DEFINE_FUNC(CompareLoop)

	current_cluster = pc_finode_cluster(plpartStream, pfile->pobj->finode);

	/* Start the comparison : compare extent, one by one */
	while ((current_cluster != EOF_MARK ) && (i <= strFileSize)
			&& (extent_get_ret != XTVFS_E_EOF)) {
		/* Get information from extent tables */
		ExtentClGet(ExtFileMemHandle, fileOffset, &ext_size, &current_extent,
					&ext_cluster, &next_ext_cluster, context);
		XERR_CHECK_RAISE((XTVFS_SUCCEED == extent_get_ret) || 
						(XTVFS_E_EOF == extent_get_ret), ret, extent_get_ret);
		XERR_GO(ext_cluster);
		/* Get information about the contiguous block from FAT */
		ret = GetFATContiguousBlock(plpartStream, current_cluster,
				&FAT_continguous_block_size, &next_FAT_cluster);
		XERR_GO(XTVFS_SUCCEED == ret);
		/* Compare the extent and FAT information */
		/* Compare cluster number of the start of the contiguous block */
		XERR_GO(current_cluster == ext_cluster);
		/* Compare block (extent) size */
		XERR_GO(FAT_continguous_block_size == ext_size);
		/* Validate that no end of file according to FAT/Ext,and not end of file according
		 to Ext/FAT */
		/* Case 1 : EOF by FAT, but not by extent */
		if ((next_FAT_cluster == EOF_MARK ) && (extent_get_ret != XTVFS_E_EOF)) {
			/* Try to get the next extent from the extent file. Should get EOF error */
			fileOffset += ext_size;
			extent_get_ret = ExtentClGet(ExtFileMemHandle, fileOffset, &ext_size, &current_extent,
							&ext_cluster, &next_ext_cluster, context);
			XERR_GO(XTVFS_E_EOF == extent_get_ret);
			/* Good. The Extent file also reached to EOF. Exit the while loop, and 
			 continue checking */
			break;
		}
		/* Case 2 : EOF by extent, but not by FAT */
		XERR_GO((next_FAT_cluster == EOF_MARK ) || (extent_get_ret != XTVFS_E_EOF));
		/* Advanced to next extent element in extent file */
		fileOffset += ext_size;
		/* Update accumoltaion of number of clusters from the begining of the file */
		i += FAT_continguous_block_size;
		/* Prepare the next block in FAT */
		current_cluster = next_FAT_cluster;
	}
XDEBUG_EXIT_POINT
	return ret;
}

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
XTVFSSTATUS CompareExtFileWithFAT (char *PpartStr,char * StrFileName, int context)
/*!<
  \Description: Compares between the extent file (related to the specified stream
                file name), and the VFAT clusters' chain of the file.

                NOTE : THIS COMPARISON IS NOT ALLOWED WHILE RECORDING !!!!!
  \Parameters:
      \- PpartStr    : in,  physical partition name.
      \- StrFileName : in,  Stream file name.
	  \- context     : in,  Context handle.
  \Returns: XTVFS_SUCCEED if everthing ok and FAT and extent identical, other if error.
\*---------------------------------------------------------------------------*/
{
	XDEBUG_DEFINE_FUNC(CompareExtFileWithFAT)
	XTVFSSTATUS   ret=XTVFS_ERROR;
	xtvfsFile     handle;
	XI64          null64;
	XULONG        minOffset, file_offset = 0;
	int           ExtFileMemHandle;
	PC_FILE *     pfile;     
	unsigned long strFileSize=0,strFileSizeExt=0;
	long 			high ; 
	XI64          xstrFileSize, xstrFileSizeExt;
    LPARTITION    *plpart_stream = 0;
	int           ppartno;
	int			  is_file_opened = 0;

	XERR_CHECK_RAISE(pc_parseppart( &ppartno, PpartStr, ILLEGAL_CONTEXT), ret, XTVFS_E_ARGUMENT);
	/*Get logical partition,validity of partitions' number is done*/
	plpart_stream = pc_prtno2prt(ppartno,STREAM_PARTITION,TRUE);
	XERR_CHECK_RAISE(plpart_stream, ret, XTVFS_E_DEVICE);
	XERR_CHECK_RAISE(IsExtInitialized(), ret, XTVFS_E_INIT);
 	/* Open the file in read only mode */
	ret = XFS_Open (StrFileName, XFS_MODE_READ + XFS_MODE_VFS + XFS_MODE_RD_ONLY,&null64,&handle);
	XERR_GO(!ret);
	is_file_opened = 1;	
    /* Get handle of extent file */
	ret = GetExtHandle (handle, &ExtFileMemHandle);
	XERR_GO(!ret);
	/* Prepre for the comparison */
	/* 1. Get File minimum offset */
	minOffset = ExtentGetMinOffset (ExtFileMemHandle);
	file_offset = minOffset;
	/* 2. Get the first cluster in VFAT of the file */
    pfile = pc_fd2file(handle, PO_RDONLY);

	/* Get file size, in clusters (rounded up) */
	XI64ShiftR (&xstrFileSize,&pfile->pobj->finode->fsize,9);
	XI64GetLong (&xstrFileSize, &high, &strFileSize);
	if (strFileSize % g_StreamAllocationUnit) { 
		strFileSize = (unsigned long)(strFileSize/g_StreamAllocationUnit) + 1;
	} else {
		strFileSize = (unsigned long)(strFileSize/g_StreamAllocationUnit);
	}

	/* Start the comparison : compare extent, one by one */
	ret = CompareLoop(plpart_stream, pfile, strFileSize, ExtFileMemHandle,
						file_offset, context);
	XERR_GO(XTVFS_SUCCEED == ret);
	/* Validate file size according to FAT and according to extent are identical */
	ret = GetSizeFromExtentFile(StrFileName,&xstrFileSizeExt, context);
	XERR_GO(XTVFS_SUCCEED == ret);
	/* Translate size from bytes to sectors */
	XI64ShiftR (&xstrFileSizeExt, &xstrFileSizeExt,9);
	XI64GetLong (&xstrFileSizeExt, &high, &strFileSizeExt);
	/* Calculate the real size of the file */
	strFileSizeExt -= minOffset;
	/* Get size of the file from FAT (in sectors) */
	XI64GetLong (&xstrFileSize, &high, &strFileSize);
	XERR_GO ( strFileSize == strFileSizeExt ); 

XDEBUG_EXIT_POINT
	/* Close the file */
	if(is_file_opened){
		ret = XTVFS_Close (handle);
		assert (!ret);
	}
	SetContextErr (context,ret);
	return ret;
}

/*===========================================================================*/


/*---------------------------------------------------------------------------*/
static XTVFSSTATUS GetFATContiguousBlock (LPARTITION *plpart_stream,CLUSTERTYPE currentCluster, 
								CLUSTERTYPE *FATContinguousBlockSize, CLUSTERTYPE *nextCluster)
/*!<
  \Description: Get contiguous block information from the VFAT. 
  \Parameters:
      \- plpart_stream           : in,  Pointer to logical stream partition.
      \- currentCluster          : in,  The first cluster number of the current contiguous block in VFAT.
	  \- FATContinguousBlockSize : out, Size of contiguous block in FAT (in clusters)
      \- nextCluster             : out, The first cluster number of the next block.
	                                    If end of file : EOF.
  \Returns: XTVFS_SUCCEED if ok, other if error
\*---------------------------------------------------------------------------*/
{
	CLUSTERTYPE   value, next;
	CLUSTERTYPE   size,i;
	XTVFSSTATUS   stat = XTVFS_ERROR;
	XDEBUG_DEFINE_FUNC(GetFATContiguousBlock);
	
    /* Init outputs */
	*FATContinguousBlockSize = 0;
	*nextCluster = 0;
	/* Init size = 1 (current cluster) */
	size = 1;
	/* Get FAT value for currentCluster */
	pc_faxx (plpart_stream,currentCluster,&value);
	next = ClusterValue(value);
	/* Loop counter to avoid infinite loop */
	i=0;
	while ( ((next-currentCluster) == 1) && (i<plpart_stream->maxfindex) ) {
		size ++;
		currentCluster = next;
		pc_faxx (plpart_stream,currentCluster,&value);
		next = ClusterValue(value);
		i++;
	}
	XERR_AB(i != plpart_stream->maxfindex);
	/* Set outputs */
	*FATContinguousBlockSize = size;
	*nextCluster = next;
	stat = XTVFS_SUCCEED;
XDEBUG_EXIT_POINT
	return stat;
}	
/*---------------------------------------------------------------------------*/



	
		
	



