
/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details: Coding standards C file template

  ===========================================================================
  VSS file:    $Workfile: DevelopmentTest.c $    $Revision: 1 $
  VSS last change:    $Author: Anonymous $    $Date: 1/01/01 17:42 $    

\*****************************************************************************/

/*!
\feature Xtvfs_tests
\testtopic General
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "test_auxiliaries.h"
#include "xtvfsapi.h"
#include "xtvdisk.h"
#include "xtvhd.h"
#include "TestXtvfs.h"
#include "errsim.h"
#include "xtvfstask.h"
#include "inout.h"
#include "PFR_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("PFR_auxiliaries.c",XFS)
static char* s_base_orchid_file_name = "ORCHIDA.STR";

/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char s_ExtentFileName[16] = {0};
static EXTENT_FILE_BASE s_ExtentFileBase = EXTENT_FILE_BASED_DISC;;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void PFRAUX_BuildExtentFileName(char * streamFileName) ;


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/



/*
	Create Orchid files, i.e. files that its last extent offset represent the file size (aligned to sector)
	and not as the new format which the last extent offset represent the allocated size (aligned to cluster).
	We create here X files, which X is more then the size of the list of "files to recover after PFR".
*/
XTVFSSTATUS PFRAUX_CreateOrchidFiles(void)
{
	int i=0, sizeOfFiles2RecoverList=0;
	char filename[16];
	XTVFSSTATUS status ; 

	sizeOfFiles2RecoverList = CHKDSK_GetMaxNumberOfFilesToRecover();
	strncpy(filename, s_base_orchid_file_name, sizeof(filename));
	for (i=0; i<=sizeOfFiles2RecoverList; i++){
		filename[6] += 1;
		status = PFRAUX_CreateXtvfsTestFileVarSize(filename, 3); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = PFRAUX_ChangeLastExtentAlignment(filename, 5);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}	

	return status;
}

/* Delete the created Orchid files (by CreateOrchidFiles()) */
XTVFSSTATUS PFRAUX_DeleteOrchidFiles(void)
{
	int i=0, sizeOfFiles2RecoverList=0;
	char filename[16];
	XTVFSSTATUS status ; 

	sizeOfFiles2RecoverList = CHKDSK_GetMaxNumberOfFilesToRecover();
	strncpy(filename, s_base_orchid_file_name, sizeof(filename));
	for (i=0; i<=sizeOfFiles2RecoverList; i++) {
		filename[6] += 1;
		status = XTVFS_Delete(filename); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}	

	return status;
}


/* @brief  Format as partition based (if asPartitionBased==1) or disk based. (simulate Fusion) */
XTVFSSTATUS PFRAUX_Rebind(EXTENT_FILE_BASE extentFileBase, int bFormat)
{
	XTVFSSTATUS status ; 
	static int partInfoBagHandle;
	char		device_name_buffer[DEVICE_NAME_BUFFER_SIZE]; 

	s_ExtentFileBase = extentFileBase;	
	MSD_HIGH_GetInternalDeviceName(device_name_buffer, DEVICE_NAME_BUFFER_SIZE); 

	status = XTVFS_UnMount("A:",0); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 

	status = XTVFS_UnBind ("A:");
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 

	status = XTVFS_CreatePpartInfoBag("A:", &partInfoBagHandle);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 
	switch(extentFileBase){
		case EXTENT_FILE_BASED_DISC:
			status = XTVFS_BindInfoSetManageVolumeAsDisc(partInfoBagHandle);
			break;
		case EXTENT_FILE_BASED_PARTITION:
			status = XTVFS_BindInfoSetManageVolumeAsPartition(partInfoBagHandle);
			break;
		case EXTENT_FILE_BASED_CLUSTER:
			status = XTVFS_BindInfoSetManageVolumeAsPartitionClusterBased(partInfoBagHandle);
			break;
		default:	
			CU_ASSERT_FATAL(0); 
	}
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 

	status = XTVFS_Bind (device_name_buffer, device_name_buffer, "A:", partInfoBagHandle);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 
	if(bFormat){
		status = XTVFS_FormatEx("A:",partInfoBagHandle);
	} else {
		status = XTVFS_Mount("A:");
	}
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 

	status = XTVFS_DestroyPpartInfoBag(partInfoBagHandle);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 


	return status;

}



/* 
	Create fragmented stream file in size of numOfClusters clusters
*/
XTVFSSTATUS PFRAUX_CreateXtvfsTestFileVarSizeFragmented(char * filename, unsigned long numOfClusters)  
{
	return PFRAUX_CreateFragmentedFile(filename,numOfClusters, 0);
}

/* 
	Create fragmented stream file in size of numOfClusters clusters
	numOfUnusedSectors is the diff between the used size AND the allocated size.
	Note: This function creates 2 files and they should be deleted later.
*/
XTVFSSTATUS PFRAUX_CreateFragmentedFile(char * filename, unsigned long numOfClusters, int numOfUnusedSectors)	
{

	XTVFSSTATUS 	status ; 
	xtvfsFile 		file_handle ;
	xtvfsFile 		file_handle_fragmented ;  
	XSECTOR		 	lba ;
	unsigned long 	unused_size, idx ;
	char 			fragmentedFileName[16] = {0};
	XI64		 	sizeInBytes;
	XTVFSFileStatus f_info;

	PFRAUX_BuildFragmentedFileName(filename, fragmentedFileName);
	status = XTVFS_Open(filename,XFS_MODE_VFS|XFS_MODE_CREATE|XFS_MODE_RDWR,NULL,&file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	if (XTVFS_SUCCEED == status) {
		status = XTVFS_Open(fragmentedFileName,XFS_MODE_VFS|XFS_MODE_CREATE|XFS_MODE_RDWR,NULL,&file_handle_fragmented); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}

	if (XTVFS_SUCCEED == status) {
		for (idx = 0; idx < numOfClusters; idx += 2 ) {
			status = TSTAUX_GetFreeBlocksUL(file_handle,2,E_SIZE_UNIT_CLUSTERS,&lba,&unused_size);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			if (XTVFS_SUCCEED != status) {
				break ; 
			}
			status = TSTAUX_GetFreeBlocksUL(file_handle_fragmented,2,E_SIZE_UNIT_CLUSTERS,&lba,&unused_size);
			CU_ASSERT(XTVFS_SUCCEED == status); 
			if (XTVFS_SUCCEED != status) {
				break ; 
			}
		}
	}

	if (XTVFS_SUCCEED == status) {	
		status = XTVFS_stat(filename, &f_info); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
		XI64SetLong(&sizeInBytes, 0, ((numOfClusters*(f_info.st_blksize/512))-numOfUnusedSectors));
		XI64ShiftL(&sizeInBytes, &sizeInBytes, 9);
		XTVFS_SetMaxOffset(file_handle, &sizeInBytes);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}

	status = XTVFS_Close(file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	status = XTVFS_Close(file_handle_fragmented);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	return status ; 
}


/*
	Create stream file with numOfClusters clusters allocated.
	numOfSectorsToTruncate is the diff between the used size AND the allocated size.
*/
XTVFSSTATUS PFRAUX_CreateXtvfsTestFileVarSize(char * filename, unsigned long numOfClusters)  
{
	return PFRAUX_CreateSequenceFile(filename, numOfClusters, 0);
}

/*
	Create stream file with numOfClusters clusters allocated.
	numOfUnusedSectors is the diff between the used size to the allocated size.
*/

XTVFSSTATUS PFRAUX_CreateSequenceFile(char * filename, unsigned long numOfClusters, int numOfUnusedSectors)  
{
	XTVFSSTATUS status ; 
	xtvfsFile file_handle ; 
	XSECTOR	  lba ;
	unsigned long allocated_size_in_sectors ; 	
	XI64		  usedSizeInBytes;

	status = XTVFS_Open(filename,XFS_MODE_VFS|XFS_MODE_CREATE|XFS_MODE_RDWR,NULL,&file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	if (XTVFS_SUCCEED == status) {
		status = TSTAUX_GetFreeBlocksUL(file_handle,numOfClusters,E_SIZE_UNIT_CLUSTERS,&lba,&allocated_size_in_sectors);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}

	if (XTVFS_SUCCEED == status) {	
		XI64SetLong(&usedSizeInBytes, 0, (allocated_size_in_sectors-numOfUnusedSectors));
		XI64ShiftL(&usedSizeInBytes, &usedSizeInBytes, 9);
		status = XTVFS_SetMaxOffset(file_handle, &usedSizeInBytes);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}

	status = XTVFS_Close(file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	return status ; 
}

XTVFSSTATUS PFRAUX_CreateXtvfsTestFile(char * filename) 
{
	return PFRAUX_CreateXtvfsTestFileVarSize(filename, 1000); 
}

XTVFSSTATUS PFRAUX_CheckXtvfsTestFileValidity(char * filename)
{
	return PFRAUX_CheckXtvfsTestFileValidityAndSize(filename, -1);
}

/**  @brief Check that a given stream file is valid
	  Stages:
		Open the file
		Append 10 clusters to the file
		Close the file
	  @param[in] filename 
	  @param[in] expected_fsize_in_clusters - If >=0, validate that fsize (in bytes) of the file is expected_fsize_in_clusters. 

	  @return XTVFSSTATUS 
*/
XTVFSSTATUS PFRAUX_CheckXtvfsTestFileValidityAndSize(char * filename, int expected_fsize_in_clusters)
{
	XTVFSSTATUS status;
	XTVFSFileStatus f_info;

	status = XTVFS_stat(filename, &f_info); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	return PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(filename, expected_fsize_in_clusters*(f_info.st_blksize/512));
}

/**  @brief Check that a given stream file is valid
	  Stages:
		Open the file
		Append 10 clusters to the file
		Close the file
	  @param[in] filename 
	  @param[in] expected_fsize_in_sectors - If >=0, validate that fsize (in bytes) of the file is expected_fsize_in_sectors. 

	  @return XTVFSSTATUS 
*/
XTVFSSTATUS PFRAUX_CheckXtvfsTestFileValidityAndSizeInSectors(char * filename, unsigned long expected_fsize_in_sectors)
{
	XTVFSSTATUS status, status1 ; 
	xtvfsFile file_handle ; 
	XSECTOR   lba ;
	unsigned long size ; 

	status = XTVFS_Open(filename,XFS_MODE_VFS|XFS_MODE_CREATE|XFS_MODE_RDWR,NULL,&file_handle); 
	status1 = status;
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status); 
	
	if (XTVFS_SUCCEED == status && (expected_fsize_in_sectors >= 0)) {	
		status = PFRAUX_CheckFileFSizeInSectors(file_handle, expected_fsize_in_sectors); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status1 |= status;
	}
	
	if (XTVFS_SUCCEED == status) {
		status = TSTAUX_GetFreeBlocksUL(file_handle,10,E_SIZE_UNIT_CLUSTERS,&lba,&size); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status1 |= status;
	}

	status = XTVFS_Close(file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	status1 |= status;

	return status1; 
}

/* Ensure the fsize of the file is expected_fsize_in_sectors (in bytes) */
XTVFSSTATUS PFRAUX_CheckFileFSizeInSectors(xtvfsFile file_handle, unsigned long expected_fsize_in_sectors)
{
	XTVFSSTATUS status;
	XI64 expected_fsize_in_bytes;
	XI64 real_file_size_in_bytes;

	status = XTVFS_GetSize(file_handle, &real_file_size_in_bytes);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	XI64SetLong(&expected_fsize_in_bytes,0,expected_fsize_in_sectors); 
	XI64ShiftL(&expected_fsize_in_bytes,&expected_fsize_in_bytes,9); /* sectors --> bytes */

	
	if (!XI64Equal(&expected_fsize_in_bytes, &real_file_size_in_bytes)){
		status = XTVFS_ERROR;
		printf("**** PFRAUX_CheckFileFSizeInSectors(), File size is=%s, expected_fsize_in_bytes=%s ****\n", 
			XI64ToChar(&real_file_size_in_bytes), XI64ToChar2(&expected_fsize_in_bytes));
	}
	CU_ASSERT(XTVFS_SUCCEED == status); 

	return status;
}


XTVFSSTATUS PFRAUX_FreeRangeInFile(char * filename ,unsigned long start_sector, unsigned long sectors2Free)
{
	XTVFSSTATUS status ; 
	xtvfsFile file_handle ; 
	XI64 curOffset ; 
	XI64 curNumbytes; 
	XI64 totalOffset ; 
	XI64 totalNumBytes ; 

	status = XTVFS_Open(filename,XFS_MODE_VFS|XFS_MODE_CREATE|XFS_MODE_RDWR,NULL,&file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	if (XTVFS_SUCCEED == status) {
		XI64SetLong(&curOffset,0,start_sector*512); 
		XI64SetLong(&curNumbytes,0,sectors2Free*512); 
		XI64SetLong(&totalOffset,0,start_sector*512); 
		XI64SetLong(&totalNumBytes,0,sectors2Free*512); 
		status = XTVFS_FreeRange(file_handle,&curOffset,&curNumbytes,&totalOffset,&totalNumBytes);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}

	/* Extent file close (if the file is a data file, nothing will be done) */
	status = XTVFS_Close(file_handle);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	return status; 

}

/*
	Add more num_of_cluster_to_add clusters to the FAT chain and update the fsize. The extent file is not updated.
	This simulate scenario when the FAT and fsize been modified and the extent file wasn't.
*/
#undef FNAME_
#define FNAME_ "PFRAUX_AddChainToFile"
#undef FTIME_
#define FTIME_ PFRAUX_AddChainToFile_Time_
XTVFSSTATUS PFRAUX_AddChainToFile(char *filename,unsigned long num_of_cluster_to_add)
{
	XTVFSSTATUS 	status ; 
	xtvfsFile 		file_handle ;
	XI64 			possibleExtention ; 
	XI64 			bytesToAdd ; 
	XTVFSFileStatus f_info;
    int           	ppartno;
	unsigned long 	FTIME_;
	
	CU_ASSERT(pc_parseppart( &ppartno, filename, ILLEGAL_CONTEXT) != NULL);

	status = XTVFS_Open(filename,XFS_MODE_VFS|XFS_MODE_CREATE|XFS_MODE_RDWR,NULL,&file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	if (XTVFS_SUCCEED == status) {
		status = XTVFS_stat(filename, &f_info); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
		
		XI64SetLong(&bytesToAdd,0,num_of_cluster_to_add*f_info.st_blksize); 
		/* since po_extend_file is internal function it does not acquire semaphore, so we should do it by ourself */ 
		In(ppartno)
		status = po_extend_file(file_handle, &bytesToAdd, 0, PC_FIRST_FIT, 0, &possibleExtention);
		Out(ppartno,FNAME_,  FTIME_);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}

	/* Extent file close (if the file is a data file, nothing will be done) */
	status = XTVFS_Close(file_handle);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	return status; 
}

/*
	Cut num_of_cluster_to_cut clusters from the FAT chain and fsize. The extent file is not updated.
	This simulate scenario when the FAT and fsize wasn't modified and only the extent file was modified.
*/
XTVFSSTATUS PFRAUX_RemoveChainFromFile(char *filename,unsigned long num_of_cluster_to_cut)
{
	XTVFSSTATUS status ; 
	xtvfsFile file_handle ;
	PC_FILE *		pfile;
	unsigned long cur_cluster;
	unsigned long cur_cluster_index; 
	unsigned long index_of_last_clusters; 
	unsigned long next_cluster ; 
	unsigned long prev_cluster ; 
	XTVFSFileStatus f_info;
	XI64 SizeToSub ; 

	status = XTVFS_Open(filename,XFS_MODE_VFS|XFS_MODE_CREATE|XFS_MODE_RDWR,NULL,&file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	if (XTVFS_SUCCEED == status) {
		pfile = pc_fd2file(file_handle,0);
		status = XTVFS_stat(filename, &f_info); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
		
		XI64SetLong(&SizeToSub,0,num_of_cluster_to_cut*f_info.st_blksize); 
		XI64Sub(&pfile->pobj->finode->fsize,&pfile->pobj->finode->fsize,&SizeToSub); 

		status = pc_update_inode(pfile->pobj,0,0); 
		CU_ASSERT(XTVFS_SUCCEED == status); 

		index_of_last_clusters = 0; 
		for (cur_cluster = pc_finode_cluster(pfile->pobj->plpart,pfile->pobj->finode); cur_cluster != 0; cur_cluster= pc_clnext(pfile->pobj->plpart,cur_cluster) ){
			++index_of_last_clusters; 
		}
	
		cur_cluster = pc_finode_cluster(pfile->pobj->plpart,pfile->pobj->finode); 
		cur_cluster_index = 0 ; 
		while (index_of_last_clusters - cur_cluster_index > num_of_cluster_to_cut)	{
			prev_cluster = cur_cluster ; 
			cur_cluster = pc_clnext(pfile->pobj->plpart,cur_cluster); 
			++cur_cluster_index; 
		}
		pc_pfaxxterm(pfile->pobj->plpart, prev_cluster);

		while (cur_cluster != 0) {
			next_cluster = pc_clnext(pfile->pobj->plpart,cur_cluster);
			pc_clrelease(pfile->pobj->plpart , cur_cluster);
			cur_cluster = next_cluster; 
			++cur_cluster_index; 
		}
		CU_ASSERT(cur_cluster_index == index_of_last_clusters); 
		status = XTVFS_Close(file_handle);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}

	return status; 
}

/*
Add delta to fsize. 
*/
XTVFSSTATUS PFRAUX_ChangeFsize(char *filename, XI64 *delta)
{
	XTVFSSTATUS status ; 
	xtvfsFile file_handle ;
	PC_FILE *	pfile;
	
	status = XTVFS_Open(filename,XFS_MODE_VFS|XFS_MODE_CREATE|XFS_MODE_RDWR,NULL,&file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	if (XTVFS_SUCCEED == status) {
		pfile = pc_fd2file(file_handle,0);
		CU_ASSERT(NULL != pfile); 
		XI64Add(&pfile->pobj->finode->fsize, &pfile->pobj->finode->fsize, delta); 
		status = pc_update_inode(pfile->pobj,0,0); 
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_Close(file_handle);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}
	return status; 
}


/* Truncate numOfExt2Truncate extents from the extent file and set EOF in the new last extent
*/
XTVFSSTATUS PFRAUX_TruncateExtentFileAndSetEOF(char * filename, int numOfExt2Truncate) 
{
	XTVFSSTATUS status ; 

	/* First truncate numOfExt2Truncate from the extent file */
	status = PFRAUX_TruncateExtentFile_EX(filename, numOfExt2Truncate);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	/* Now read the current 2 last extents  and modify the lba of the last extent suxh as it will be EOF*/
	status = PFRAUX_SetEOFInLastExtent(filename);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	return status;
}

/* Add New Extent and set it as EOF.
    Change the lba of previous last extent (which was the EOF till now) to jump in 2 clusters.
    The size of the new last extent (the difference between the pre new last extent
    and the new last extent) is numOfclustersInLastExt clusters.
    If b_copypreviousExtent is 1, write the modifies previous last extent twice (to simulate the boundary of 2 extent tables)
*/
XTVFSSTATUS PFRAUX_AddExtentAndSetItEOF(char * filename, int numOfclustersInLastExt, int b_copypreviousExtent) 
{
	XTVFSSTATUS status ; 
	xtvfsFile	file_handle ;
	XI64		offset, zero;
	unsigned long extent[2];
	int 		numRead;
	XTVFSFileStatus f_info;

	PFRAUX_BuildExtentFileName(filename);
	status = XTVFS_Open(s_ExtentFileName,XFS_MODE_RDWR,NULL,&file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	if (XTVFS_SUCCEED == status) {
		/* read the current last extent */
		XI64SetLong(&zero,0,0);
		XI64SetLong(&offset,0,8);
		XI64Sub(&offset, &zero, &offset);
		status = XTVFS_Seek(file_handle, &offset, PSEEK_END, 0);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_ReadEx(file_handle,  (byte *)extent, 8, &numRead);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		/* modify the lba of the current last extent */
		status = XTVFS_stat(filename, &f_info); 
		CU_ASSERT(XTVFS_SUCCEED == status); 	

		extent[1] += (2*(f_info.st_blksize/512));
		/*write the updated current last extent */
		status = XTVFS_Seek(file_handle, &offset, PSEEK_END, 0);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_WriteEx(file_handle,	(byte *)extent, 8, &numRead);
		CU_ASSERT(XTVFS_SUCCEED == status); 	

		if (b_copypreviousExtent){
			/*write copy of the updated current last extent */
			status = XTVFS_WriteEx(file_handle, (byte *)extent, 8, &numRead);
			CU_ASSERT(XTVFS_SUCCEED == status); 	
		}

		/* set in extent the offset and lba of the new extent */
		extent[0] += (numOfclustersInLastExt*(f_info.st_blksize/512));		
		extent[1] += (numOfclustersInLastExt*(f_info.st_blksize/512));
		/* write the new extent*/
		status = XTVFS_WriteEx(file_handle,	(byte *)extent, 8, &numRead);
		CU_ASSERT(XTVFS_SUCCEED == status); 	
		
		status = XTVFS_Close(file_handle);
		CU_ASSERT(XTVFS_SUCCEED == status); 	
	}
	return status; 
}

/* Truncate the last extent (8 bytes) from the extent file
*/
XTVFSSTATUS PFRAUX_TruncateExtentFile(char * filename) 
{
	return PFRAUX_TruncateExtentFile_EX(filename, 1);
}

	
/* Truncate numOfExt2Truncate extents from the extent file
*/
XTVFSSTATUS PFRAUX_TruncateExtentFile_EX(char * filename, int numOfExt2Truncate) 
{	
	XTVFSSTATUS status ; 
	xtvfsFile 	file_handle ;
	PC_FILE *	pfile;
	XI64  		size_to_truncate_in_bytes, new_size_in_bytes;

	PFRAUX_BuildExtentFileName(filename);
	status = XTVFS_Open(s_ExtentFileName,XFS_MODE_RDWR,NULL,&file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	if (XTVFS_SUCCEED == status) {
		pfile = pc_fd2file(file_handle,0);
		CU_ASSERT(NULL != pfile); 
		XI64SetLong(&size_to_truncate_in_bytes,0,numOfExt2Truncate*8);
		XI64Sub(&new_size_in_bytes, &pfile->pobj->finode->fsize, &size_to_truncate_in_bytes);
		status = XTVFS_SetSize(file_handle, &new_size_in_bytes);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_Close(file_handle);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}
	return status; 
}

XTVFSSTATUS PFRAUX_SpoilExtentFileByAppend(char * filename) 
{
	return PFRAUX_AppendExtentFile1BadExtent(filename, 0);
}

/* Add new extent after the last extent.
    The offsset in the new extent is bigger in 3008 sectors from the previous one 
    and the lba is bigger in 2*3008 sectors from the previous lba.
    Note1: the previous extent still represent EOF.
*/
XTVFSSTATUS PFRAUX_AppendExtentFile1BadExtent(char * filename, int b_copyLastExtent) 
{
	XTVFSSTATUS status ; 
	xtvfsFile	file_handle ;
	XI64		offset, zero;
	unsigned long extent[2];
	int 		numRead;

	PFRAUX_BuildExtentFileName(filename);
	status = XTVFS_Open(s_ExtentFileName,XFS_MODE_RDWR,NULL,&file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	if (XTVFS_SUCCEED == status) {
		XI64SetLong(&zero,0,0);
		XI64SetLong(&offset,0,8);
		XI64Sub(&offset, &zero, &offset);
		status = XTVFS_Seek(file_handle, &offset, PSEEK_END, 0);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_ReadEx(file_handle,  (byte *)extent, 8, &numRead);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		if(b_copyLastExtent){
			status = XTVFS_WriteEx(file_handle,	(byte *)extent, 8, &numRead);
			CU_ASSERT(XTVFS_SUCCEED == status); 
		}
		/* Set garbage in the new extent */
		extent[0] = 12345;
		extent[1] = 9876543;
		status = XTVFS_WriteEx(file_handle,	(byte *)extent, 8, &numRead);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_Close(file_handle);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}
	return status; 
}

/* Spoil the last extent such as the offset decreased in 3008 sectors and the lba increased in 3008 sectors.
*/
XTVFSSTATUS PFRAUX_SpoilExtentFile(char * filename, int clustersCount, int bIncreaseLBA) 
{
	int lba_change_direction = bIncreaseLBA ? 1 : -1;
	int delta = (s_ExtentFileBase == EXTENT_FILE_BASED_CLUSTER)? 1 : 3008;
	delta *= clustersCount;
	return PFRAUX_ChangeLastExtent(filename, -delta, delta * lba_change_direction);
}

/* Change the last extent offset such as the alignment will be for sector and not for cluster.
    Do it by reducing sectors2Reduce sectors from the last extent.
    In addition, modify fsize of the stream file to be synchronized with extent file in order to have valid file.
*/
XTVFSSTATUS PFRAUX_ChangeLastExtentAlignment(char * filename, int sectors2Reduce)
{
	XTVFSSTATUS status ; 
	int sec2add2offset, sec2add2lba;
	XI64 delta_in_bytes, zero, delta_to_reduce_in_bytes;

	/* Change Fsize */
	XI64SetLong(&delta_in_bytes,0, 512*sectors2Reduce);
	XI64SetLong(&zero,0, 0);
	XI64Sub(&delta_to_reduce_in_bytes, &zero, &delta_in_bytes);
	status = PFRAUX_ChangeFsize(filename, &delta_to_reduce_in_bytes);	
	CU_ASSERT(XTVFS_SUCCEED == status); 

	/*Change last extent */
	sec2add2offset = (-1)*sectors2Reduce;
	sec2add2lba = (-1)*sectors2Reduce;
	return PFRAUX_ChangeLastExtent(filename, sec2add2offset, sec2add2lba);
}

static int PFRAUX_IsExtentClusterBased(char * filename)
{
	int ret = 0;
	char* ext = strrchr(filename, '.');
	if(ext){
		ret = !(strncmp(ext,".EXC",4) && strncmp(ext,".exc",4));
	}
	return ret;
}

/* Change the last extent offset and lba according the given sectors to add*/
XTVFSSTATUS PFRAUX_ChangeLastExtent(char * filename, int sec2add2offset, int sec2add2lba)
{
	XTVFSSTATUS status ; 
	xtvfsFile	file_handle ;
	XI64		offset, zero, rezult;
	unsigned long num_bytes[2], divider;
	int 		numRead;

	PFRAUX_BuildExtentFileName(filename);

	status = XTVFS_Open(s_ExtentFileName,XFS_MODE_RDWR,NULL,&file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	if (XTVFS_SUCCEED == status) {
		XI64SetLong(&zero,0,0);
		XI64SetLong(&offset,0,8);
		XI64Sub(&offset, &zero, &offset);
		status = XTVFS_Seek(file_handle, &offset, PSEEK_END, &rezult);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_ReadEx(file_handle,  (byte *)num_bytes, 8, &numRead);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		divider = PFRAUX_IsExtentClusterBased(filename) ? 3008 : 1;
		num_bytes[0] += sec2add2offset / divider;
		num_bytes[1] += sec2add2lba / divider;
		status = XTVFS_Seek(file_handle, &offset, PSEEK_END, &rezult);		
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_WriteEx(file_handle,  (byte *)num_bytes, 8, &numRead);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_Close(file_handle);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}
	return status; 
}

// zero out two last extents
XTVFSSTATUS PFRAUX_LastExtent0(char * filename)
{
	XTVFSSTATUS status ; 
	xtvfsFile	file_handle ;
	XI64		offset, zero, rezult;
	unsigned long lba[4] = {0};
	int 		numRead;

	PFRAUX_BuildExtentFileName(filename);
	status = XTVFS_Open(s_ExtentFileName,XFS_MODE_RDWR,NULL,&file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	if (XTVFS_SUCCEED == status) {
		XI64SetLong(&zero,0,0);
		XI64SetLong(&offset,0,16);
		XI64Sub(&offset, &zero, &offset);
		status = XTVFS_Seek(file_handle, &offset, PSEEK_END, &rezult);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_WriteEx(file_handle,  (byte *)lba, 16, &numRead);		
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_Close(file_handle);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}
	return status; 
}


/* Change the last extent lba to represent EOF extent*/
XTVFSSTATUS PFRAUX_SetEOFInLastExtent(char * filename)
{
	XTVFSSTATUS status ; 
	xtvfsFile	file_handle ;
	XI64		offset1, offset2, zero, rezult;
	EXTENT	 	lastExtents[2];
	int 		numRead;

	PFRAUX_BuildExtentFileName(filename);
	status = XTVFS_Open(s_ExtentFileName,XFS_MODE_RDWR,NULL,&file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 
	if (XTVFS_SUCCEED == status) {
		XI64SetLong(&zero,0,0);
		XI64SetLong(&offset1,0,8);
		XI64SetLong(&offset2,0,8*2);
		XI64Sub(&offset1, &zero, &offset1);
		XI64Sub(&offset2, &zero, &offset2);
		status = XTVFS_Seek(file_handle, &offset2, PSEEK_END, &rezult);
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_ReadEx(file_handle,  (byte*)lastExtents, 8*2, &numRead);		
		CU_ASSERT(XTVFS_SUCCEED == status); 

		/* Modify last lba */
		lastExtents[1].cl_start = lastExtents[0].cl_start+lastExtents[1].cl_offset-lastExtents[0].cl_offset;		
		status = XTVFS_Seek(file_handle, &offset1, PSEEK_END, &rezult);		
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_WriteEx(file_handle,  (byte *)&(lastExtents[1]), 8, &numRead);		
		CU_ASSERT(XTVFS_SUCCEED == status); 
		status = XTVFS_Close(file_handle);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}
	return status; 
}

void PFRAUX_SetExtentTypeName(EXTENT_FILE_BASE ExtentfileBase) 
{
 printf ("current ExtentFileBase type = %d  \n",ExtentfileBase);
  s_ExtentFileBase = ExtentfileBase;
}	
	
static void PFRAUX_BuildExtentFileName(char * streamFileName) 
{
		char *pext;
		strncpy(s_ExtentFileName, streamFileName, sizeof(s_ExtentFileName) - 1);
		pext = strrchr(s_ExtentFileName, '.') + 1;
		if(pext){
			switch(s_ExtentFileBase){
			case EXTENT_FILE_BASED_DISC: 
				strcpy(pext, "EXT");
				break;
			case EXTENT_FILE_BASED_PARTITION: 
				strcpy(pext, "EXN");
				break;
			case EXTENT_FILE_BASED_CLUSTER: 
				strcpy(pext, "EXC");
				break;
			default:
				CU_ASSERT_FATAL(0);
			}
		}
	}


/*
Add 'FRG' to the filename before the '.', to asign this is the secod file which fragment the  streamFileName
Note: We assum here that streamFileName length is <=5 (without the suffix).
*/
void PFRAUX_BuildFragmentedFileName(char * streamFileName, char* fragmentedFileName) 
{
	char* pextention;

	strncpy(fragmentedFileName, streamFileName, strlen(streamFileName));
	pextention = strrchr(fragmentedFileName, '.');
	if(pextention){
		CU_ASSERT((pextention-fragmentedFileName)<=5); 
		strcpy(pextention, "FRG.STR");
	}
}


/* Set 0 in the FAT in the clIndex cluster of the stream file
*/
XTVFSSTATUS PFRAUX_ZeroFatCluster(char *filename, int clIndex)
{
	return PFRAUX_SetZeroOrEOFInFatCluster(filename, clIndex, 1);
}

/* Set EOF in the FAT in the clIndex cluster of the stream file
*/
XTVFSSTATUS PFRAUX_SetEOFInFatCluster(char *filename, int clIndex)
{
	return PFRAUX_SetZeroOrEOFInFatCluster(filename, clIndex, 0);
}

/* Set 0 or EOF in the FAT in the clIndex cluster of the stream file
    If setZero==1, set 0. Otherwise, set EOF.
*/
XTVFSSTATUS PFRAUX_SetZeroOrEOFInFatCluster(char *filename, int clIndex, int setZero)
{
	xtvfsFile 		file_handle ;
	PC_FILE			*pfile;
	XTVFSSTATUS 	status ; 
	int 			i;
	unsigned long	cluster;
	
	status = XTVFS_Open(filename, XFS_MODE_VFS | XFS_MODE_RDWR,NULL,&file_handle); 
	CU_ASSERT(XTVFS_SUCCEED == status); 

	if (XTVFS_SUCCEED == status) {
		pfile = pc_fd2file(file_handle,0);
		CU_ASSERT(NULL != pfile); 
		cluster = pc_finode_cluster(pfile->pobj->plpart, pfile->pobj->finode);
		for(i = 1; i < clIndex; i++){
			CU_ASSERT(cluster != 0);
			cluster = pc_clnext(pfile->pobj->plpart, cluster);
		}
		if (setZero){
			pc_pfaxx(pfile->pobj->plpart, cluster, 0);			
		}
		else  /* Set EOF */
		{
			pc_pfaxxterm(pfile->pobj->plpart, cluster); 			/*__fn__*/
		}

		status = XTVFS_Close(file_handle);
		CU_ASSERT(XTVFS_SUCCEED == status); 
	}	

	return status;
}

/* Run XTVFS_TASK_AccelerateDeletionTask in a loop untill it finish to delete all the files*/
XTVFSSTATUS PFRAUX_AccelerateDeletionTaskTillTheEnd(void)
{
	XTVFSSTATUS stat = XTVFS_ERROR;
	int counter = 0;
	XDEBUG_DEFINE_FUNC(PFRAUX_AccelerateDeletionTaskTillTheEnd); 

	while(stat != XTVFS_SUCCEED && (counter < 10))
	{
		stat = XTVFS_TASK_AccelerateDeletionTask();
		counter++;
	}

	if (stat == XTVFS_SUCCEED) {
		XDEBUG_LOW_REPORT_1(0u,"Deletion task finished. XTVFS_TASK_AccelerateDeletionTask() run %d time", counter);
	} else {
		XDEBUG_ERROR_1(0u,"XTVFS_TASK_AccelerateDeletionTask() run %d time, but didn't finish!!!", counter);
		CU_ASSERT(stat == XTVFS_SUCCEED);
	}
	return stat;
}


