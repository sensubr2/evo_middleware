/*****************************************************************************\
  Copyright (C) 2009  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: xtvfs_fragmentation_util.c $    $Revision: 1 $
  VSS last change:    $Author: eDinur $    $Date: 18/11/08 14:33 $    
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include "test_auxiliaries.h"
#include "CUnit.h"
#include "xtvdisk.h"
#include "xdebug.h"
#include "xtvfstest.h"
#include "xtvfs_ATA_Wrapper_low.h"
#include "format_auxiliaries.h"
#include "xtvfs_internal_test_support.h"

#ifndef FUSION
#include "FreeSpaceSortAux.h"
#endif

/*****************************************************************************\
\Definitions
\*****************************************************************************/
/* @brief Test condition, and if it fails calls CU_ASSERT and set res to false 
indicating failure. */
#define ASSERT_AND_FAIL_RES(cond, res) if(!(cond)) {CU_ASSERT(cond); res = 0; }

#define CLUSTER_SIZE_BYTES (3008*512)
#define FILE_847GB_SIZE_IN_CLUSTERS (550000)

XDEBUG_DEFINE_FILE("test_auxiliaries.c",XFS)
/* Stream Cluster size in bytes */
static XI64 XStreamClusterSizeInBytes;

/* Stream Cluster Size in blocks */
static unsigned long StreamClusterSizeInBlocks = 0;

static int is_tstaux_initialized = 0;
static int is_init_tests_run = 0;
static INIT_TYPE s_init_tests_config = E_INIT_TYPE_UNDEF;


#if defined(XTVSER_CONFIG_INTERNAL_DRIVE_DEVICE_NAME) && defined(MOR_TEST)
static char	s_part_name1[] = "/dev/sda1"; 
static char	s_part_name2[] = "/dev/sdb1";
static char s_device_name1[] = "/dev/sda";
static char s_device_name2[] = "/dev/sdb";

#else
static char	s_part_name1[] = "/dev/hda1";
static char	s_part_name2[] = "/dev/hdb1";
static char s_device_name1[] = "/dev/hda";
static char s_device_name2[] = "/dev/hdb";
#endif


/*****************************************************************************\
  \Static Functions Declarations
\*****************************************************************************/

/* Receives number of blocks. Returns number of blocks rounded up to full stream cluster */
static unsigned long RoundBlocksToFullStreamClusters(unsigned long blocks_before_rounding);

/* Internal function that initalizes this module */
static void TSTAUX_Init(void);

/* Converts unsigned long to XI64 in bytes */
static void UlongToXbytes(unsigned long orig, SIZE_UNIT	unit, XI64 *pBytes);

XTVFSSTATUS XTVFS_cunit_start(INIT_TYPE init_type);

/*****************************************************************************\
  \Public Functions bodies
\*****************************************************************************/

unsigned long TSTAUX_GetNumBytesInCluster(char *fileName)
{
	XTVFSFileStatus info;
	XTVFSSTATUS stat;

	TSTAUX_Init();

	stat = XTVFS_stat(fileName, &info);
	CU_ASSERT(stat == XTVFS_SUCCEED);

	return (unsigned long)info.st_blksize;

}

unsigned long TSTAUX_GetNumSectorsInCluster(char *filename)
{
	TSTAUX_Init();
	return TSTAUX_GetNumBytesInCluster(filename) / 512;
}


unsigned long TSTAUX_GetNumSectorsInStreamCluster(void)
{
	TSTAUX_Init();
	return StreamClusterSizeInBlocks;
}

XTVFSSTATUS TSTAUX_GetFreeBlocksUL(
								  xtvfsFile			handle,
								  unsigned long		size,
								  SIZE_UNIT			unit,
								  LBA*				pLba,
								  unsigned long		*pSize)
{
	XI64			xsize;
	XTVFSSTATUS		stat;
	XLONG			high;

	TSTAUX_Init();

	UlongToXbytes(size, unit, &xsize);

	stat = XTVFS_GetFreeContiguousBlocks(handle, &xsize, pLba, 0);

	XI64ShiftR(&xsize, &xsize, 9);
	XI64GetLong(&xsize, &high, pSize);
	CU_ASSERT(high == 0);

	return stat;

}


XTVFSSTATUS TSTAUX_GetAllocatedBlocksUL(
									   xtvfsFile		handle,
									   unsigned long	offset,
									   unsigned long	*pSize,
									   SIZE_UNIT		unit,
									   LBA*			lba)
{

	XI64		xoffset, xsize;
	XTVFSSTATUS		stat;
	XLONG			high;

	TSTAUX_Init();

	UlongToXbytes(*pSize, unit, &xsize);
	UlongToXbytes(offset, unit, &xoffset);

	stat = XTVFS_GetContiguousAllocatedBlocks(handle, &xoffset, &xsize, lba, 0);

	XI64ShiftR(&xsize, &xsize, 9);
	XI64GetLong(&xsize, &high, pSize);
	CU_ASSERT(high == 0);

	return stat;
}


int TSTAUX_VerifyStreamFileSizeInformation(xtvfsFile						handle,
										   char								*fileName,
										   TSTAUX_STREAM_FILE_SIZE_INFO		*pSizeInfo,
										   int								byNameOnly)
{
	
	int res = 1;
	XI64				val64;
	XTVFSSTATUS			stat;
	XTVFSFileStatus		fileStat;
	xtvfsStatusObject	statobj;
	unsigned long		high;

	XI64				fileSize; /* File Size as defined in XT-T042, i.e. 'Total Bytes Written' 
								  less size in bytes of deleted clusters. */

	unsigned long		allocatedSize; /* Allocated Size as defined in XT-T042. I.e. FileSize in blocks */

	XI64				safeOffset; /* Safe Offset as denifed in XT-T042. I.e. Total Written Bytes less 2 clusters. */

	XI64				expectedDeletedClustersInBytes;

	XI64				twoClustersInBytes;

	PC_FILE				*pFile;
    
	XDEBUG_DEFINE_FUNC(TSTAUX_VerifyStreamFileSizeInformation); 

	TSTAUX_Init();

	/* calculate expected deleted clusters in bytes */
	XI64SetLong(&expectedDeletedClustersInBytes, 0, pSizeInfo->DeletedClusters);
	XI64Mul(&expectedDeletedClustersInBytes, &expectedDeletedClustersInBytes, &XStreamClusterSizeInBytes);


	/* calculate file size*/
	XI64Sub(&fileSize, &(pSizeInfo->TotalWrittenBytes), &expectedDeletedClustersInBytes );

	/* calculate allocated size (in blocks) */
	XI64Set(&val64, &fileSize);
	XI64ShiftR(&val64, &val64, 9);
	XI64GetLong(&val64, &high, &allocatedSize);
	allocatedSize = RoundBlocksToFullStreamClusters(allocatedSize);

	/* calculate Safe Offset */
	XI64ShiftL(&twoClustersInBytes, &XStreamClusterSizeInBytes, 1);

	if (	XI64GE(&pSizeInfo->TotalWrittenBytes, &twoClustersInBytes ) )
	{
		XI64Sub(&safeOffset, &pSizeInfo->TotalWrittenBytes, &twoClustersInBytes);
	}
	else
	{
		XI64SetLong(&safeOffset, 0, 0);
	}

	/* verify that fsize field of xtvfsStatusObject equals 'File Size' */
	stat = XTVFS_GFirst(&statobj, fileName);
	XERR_OK_GO(stat);
	ASSERT_AND_FAIL_RES(TRUE == XI64Equal(&(statobj.fsize), &fileSize) , res);
	stat = XTVFS_GDone(&statobj) ;	
	XERR_OK_GO(stat);

	/* verify that st_size equals 'Total Written Bytes' and st_blocks equals 'Allocated Size' */
	stat = XTVFS_stat(fileName, &fileStat);
	XERR_OK_GO(stat);
	ASSERT_AND_FAIL_RES(TRUE == XI64Equal(&(fileStat.st_size), &(pSizeInfo->TotalWrittenBytes)) , res);
	/* ASSERT_AND_FAIL_RES(fileStat.st_blocks == allocatedSize, res); */

	/* verify Get Safe Offset */
	stat = XTVFS_GetSafeOffset(fileName, &val64);
	if (!XI64Equal0(&safeOffset) )
	{
		XERR_OK_GO(stat);
		ASSERT_AND_FAIL_RES(TRUE == XI64Equal(&val64, &safeOffset) , res);
	}
	else /* if safe offset equals 0, then GetSafeOffset returns BOF. */
	{
		ASSERT_AND_FAIL_RES(stat == XTVFS_E_BOF, res);
	}

	/* byNameOnly means that no checks should be made on the 'handle'. If set to 'false', we perform also these tests. */	
	if (byNameOnly == 0)
	{
		/* Verify that GetSize returns 'File Size' */
		stat = XTVFS_GetSize(handle, &val64);
		XERR_OK_GO(stat);
		ASSERT_AND_FAIL_RES(TRUE == XI64Equal(&val64, &fileSize) ,res);

		/* Verify that max offset is 'Total Written Bytes' */
		stat = XTVFS_GetMaxOffset(handle, &val64);
		XERR_OK_GO(stat);
		ASSERT_AND_FAIL_RES(TRUE == XI64Equal(&val64, &(pSizeInfo->TotalWrittenBytes)) , res);		

		/* Verify Min Offset */
		stat = XTVFS_GetMinOffset(handle, &val64);
		XERR_OK_GO(stat);
		ASSERT_AND_FAIL_RES(TRUE == XI64Equal(&val64, &(pSizeInfo->MinOffset)) , res);


		/* get deleted clusters from file */
		pFile = pc_fd2file(handle, 0);
		ASSERT_AND_FAIL_RES(pFile->pobj->finode->DeletedClusters == pSizeInfo->DeletedClusters , res);
	}

	XDEBUG_EXIT_POINT

		return res; 
}



XTVFSSTATUS TSTAUX_SetSizeUL(
							xtvfsFile		handle,
							unsigned long	size,
							SIZE_UNIT		unit)
{
	XI64		xsize;

	TSTAUX_Init();

	UlongToXbytes(size, unit, &xsize);

	return XTVFS_SetSize(handle, &xsize);
}

XTVFSSTATUS TSTAUX_SetMaxOffsetUL(
								 xtvfsFile		handle,
								 unsigned long	size,
								 SIZE_UNIT		unit)
{
	XI64		xsize;

	TSTAUX_Init();

	UlongToXbytes(size, unit, &xsize);
	
	return XTVFS_SetMaxOffset(handle, &xsize);
}

XTVFSSTATUS TSTAUX_CutFromHeadUL(
								 xtvfsFile		handle,
								 unsigned long	size,
								 SIZE_UNIT		unit)
{
	unsigned long updated_size = size;

	TSTAUX_Init();

	switch(unit)
	{
	case E_SIZE_UNIT_BLOCKS: /* nothing to do */
		break;
	case E_SIZE_UNIT_CLUSTERS:
		updated_size *= StreamClusterSizeInBlocks;
		break;
	case E_SIZE_UNIT_BYTES:
		updated_size /= 512;
		break;
	default:
		CU_ASSERT_FATAL("UNKNOWN UNIT" == 0);
		break;
	}

	return XTVFS_CutFromHead(handle, updated_size);
}

void TSTAUX_SetStreamFileSizeInfo(SIZE_UNIT						size_unit,
								  unsigned long					TotalWrittenBytes,
								  unsigned long					DeletedClusters,
								  unsigned long					MinOffset,
								  TSTAUX_STREAM_FILE_SIZE_INFO	*pSizeInfo)
{

	TSTAUX_Init();

	UlongToXbytes(TotalWrittenBytes, size_unit, &(pSizeInfo->TotalWrittenBytes));
	UlongToXbytes(MinOffset, size_unit, &pSizeInfo->MinOffset);
	pSizeInfo->DeletedClusters = DeletedClusters;
}


/*****************************************************************************\
  \Private Functions bodies
\*****************************************************************************/

static unsigned long RoundBlocksToFullStreamClusters(unsigned long blocks_before_rounding)
{
	return ((blocks_before_rounding + StreamClusterSizeInBlocks - 1) 
		/ StreamClusterSizeInBlocks) 
		* StreamClusterSizeInBlocks;
}


void TSTAUX_Init()
{
	
	if ( !is_tstaux_initialized)
	{
		StreamClusterSizeInBlocks = (pc_prtno2prt(0, STREAM_PARTITION, 1))->secpalloc;
		XI64SetLong(&XStreamClusterSizeInBytes, 0, StreamClusterSizeInBlocks);
		XI64ShiftL(&XStreamClusterSizeInBytes, &XStreamClusterSizeInBytes, 9); /* TO BYTES */
	}
	
	is_tstaux_initialized = 1;
	
}


static void UlongToXbytes(unsigned long orig, SIZE_UNIT	unit, XI64 *pBytes)
{
	
	XI64SetLong(pBytes, 0, orig);
	
	switch(unit)
	{
	case E_SIZE_UNIT_BLOCKS:
		XI64ShiftL(pBytes, pBytes, 9);
		break;
	case E_SIZE_UNIT_CLUSTERS:
		XI64Mul(pBytes, pBytes, &XStreamClusterSizeInBytes);
		break;
	case E_SIZE_UNIT_BYTES:
		break;
	default:
		CU_ASSERT_FATAL("UNKNOWN UNIT" == 0);
		break;
	}
}

XTVFSSTATUS UnmountInternalDisc(char *PpartPath, int b_DiskExtracted)
{
	int 		ret;
	XTVFSSTATUS stat;
	ret = WaitFreeSpaceTaskEnd(PpartPath);
	stat = XTVFS_UnMount(PpartPath, b_DiskExtracted);
	return stat;
}

int TSTAUX_IsDeviceMounted(char * drive_letter) 
{
	int ppartno ;
	XDEBUG_DEFINE_FUNC(TSTAUX_IsDeviceMounted); 

	if (NULL == pc_parseppart(&ppartno,drive_letter,ILLEGAL_CONTEXT)) {
		return 0; 
	}
	return IS_OPEN_PPART(ppartno); 
}

int TSTAUX_IsDeviceBound (char * drive_letter) 
{
	int ppartno ;
	XDEBUG_DEFINE_FUNC(TSTAUX_IsDeviceBound); 

	if (NULL == pc_parseppart(&ppartno,drive_letter,ILLEGAL_CONTEXT)) {
		return 0; 
	}
	return IS_BOUND_PPART(ppartno); 
	
}
int TSTAUX_allocate_big_file(char * name, long size_in_clusters)
{
	XSECTOR	lba;
	XI64 size64, tmp64;
	XTVFSSTATUS 	status;
	xtvfsFile		write_handle;

	status = XTVFS_Open(name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS, 0, &write_handle);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	XI64SetLong(&size64, 0, size_in_clusters );  // set number of clusters
	XI64SetLong(&tmp64, 0, CLUSTER_SIZE_BYTES );  // set size of cluster
	XI64Mul(&size64, &size64, &tmp64); 
	status = XTVFS_GetFreeContiguousBlocks (write_handle, &size64, &lba, 0);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	status = XTVFS_Close(write_handle);
	CU_ASSERT_FATAL(status == XTVFS_SUCCEED);
	return status;
}

int TSTAUX_fill_2TB()
{
	XTVFSSTATUS 	status;
	status = TSTAUX_allocate_big_file("TSTAUX1.STR", FILE_847GB_SIZE_IN_CLUSTERS); // = 847,052,800,000 buytes
	CU_ASSERT(status == XTVFS_SUCCEED);
	status = TSTAUX_allocate_big_file("TSTAUX2.STR", FILE_847GB_SIZE_IN_CLUSTERS); // = 847,052,800,000 buytes
	CU_ASSERT(status == XTVFS_SUCCEED);
	status = TSTAUX_allocate_big_file("TSTAUX3.STR", FILE_847GB_SIZE_IN_CLUSTERS); // = 847,052,800,000 buytes
	CU_ASSERT(status == XTVFS_SUCCEED);
	return status;
}


XTVFSSTATUS TSTAUX_init_tests(INIT_TYPE init_type)
{
	XTVFSSTATUS status ;
#ifndef FUSION
	if(XtvFsInitialised()){
	 	WaitAceleratedDeletionTask();
	}
#endif
	/* Initialize UCOS layer if compiling for cunit on a Linux MOR STB*/
	#ifdef MOR_TEST 
	if (!is_init_tests_run) {
		printf("initializing UCOS\n"); 
		OSInit();
		is_init_tests_run = 1;
	}
	#endif
	status = XTVFS_cunit_start(init_type);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 
#ifndef XTVFS_NO_IMPLEMENTATION_CONNECTION_MANAGER_AND_DRIVERS_STUBS
	if (!is_init_tests_run) {
		status = XMW_CONMGR_Init(); 
		CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 
		is_init_tests_run = 1;
	}
#endif
	return status ; 
}




INIT_TYPE TSTAUX_get_init_tests_override_config()
{
	return s_init_tests_config;
}

XTVFSSTATUS TSTAUX_init_tests_override_config(INIT_TYPE init_type)
{
	XTVFSSTATUS status = XSTATUS_OK;
	s_init_tests_config = init_type;
	return status;
}


#define DRIVE_LETTER "A:"

char * TSTAUX_GetDeviceName_by_config(void)
{
	if ( E_INIT_TYPE_PARTITION == TSTAUX_get_init_tests_override_config() ||
		E_INIT_TYPE_PARTITION4K == TSTAUX_get_init_tests_override_config() ||
		E_INIT_TYPE_PARTITION3TB == TSTAUX_get_init_tests_override_config() ||
		E_INIT_TYPE_PARTITION3TB_FILL == TSTAUX_get_init_tests_override_config()) 
	{
		return((char *)(&s_part_name1));
	}
	return((char *)(&s_device_name1));
}

char * TSTAUX_GetSecondaryDeviceName_by_config(void)
{
	if ( E_INIT_TYPE_PARTITION == TSTAUX_get_init_tests_override_config() ||
		E_INIT_TYPE_PARTITION4K == TSTAUX_get_init_tests_override_config() ||
		E_INIT_TYPE_PARTITION3TB == TSTAUX_get_init_tests_override_config() ||
		E_INIT_TYPE_PARTITION3TB_FILL == TSTAUX_get_init_tests_override_config()) 
	{
		return((char *)(&s_part_name2));
	}
	return((char *)(&s_device_name2));
}


XTVFSSTATUS XTVFS_cunit_start_override( int format_spec)
{
	XTVFSSTATUS status = XTVFS_ERROR;

	if ( !XtvFsInitialised() ) {
		status = XTVFS_InitOnly();
		CU_ASSERT_FATAL(XTVFS_SUCCEED == status);
	}
	if (format_spec & LAYOUT_PART) {
		status = TSTAUX_bind_format(s_part_name1, DRIVE_LETTER, format_spec);
	}
	else {
		status = TSTAUX_bind_format(s_device_name1, DRIVE_LETTER, format_spec);
	}
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status);
	return status;
}
/* Used by PowerFailure test */
int TSTAUX_extent_type_by_config(void)
{
    int  s_ExtentFileBase;
	switch(s_init_tests_config)
	{
		case E_INIT_TYPE_FULL:
			s_ExtentFileBase = EXTENT_FILE_BASED_DISC;
			break;
		case E_INIT_TYPE_FULL4K:
			s_ExtentFileBase = EXTENT_FILE_BASED_DISC;
			break;
		case E_INIT_TYPE_PARTITION:
			s_ExtentFileBase = EXTENT_FILE_BASED_PARTITION;
			break;
		case E_INIT_TYPE_PARTITION4K:
			s_ExtentFileBase = EXTENT_FILE_BASED_PARTITION;
			break;
		case E_INIT_TYPE_PARTITION3TB:
			s_ExtentFileBase = EXTENT_FILE_BASED_CLUSTER;
			break;
		case E_INIT_TYPE_PARTITION3TB_FILL:
			s_ExtentFileBase = EXTENT_FILE_BASED_CLUSTER;			
			break;
		default:
			s_ExtentFileBase = EXTENT_FILE_BASED_DISC;
			break;
	}
 return s_ExtentFileBase;

}
XTVFSSTATUS TSTAUX_bind_format_by_config(int additional_format_spec)
{
	XTVFSSTATUS status = XTVFS_ERROR;


	/* call this function only for overide config */
	CU_ASSERT_FATAL(s_init_tests_config != E_INIT_TYPE_UNDEF);
	/* allow to specify no format only */
	CU_ASSERT_FATAL(additional_format_spec == LAYOUT_NO_FORMAT || additional_format_spec == 0);

	/* validates that the drive letter is not already in use. Since we run init_tests several times unmount/unbind may be needed */
	if (TSTAUX_IsDeviceMounted(DRIVE_LETTER))
	{
		/* unmount and unbind. No error checking as the function can be called even if the device is not in use */
		status = XTVFS_UnMount(DRIVE_LETTER,0); 
		status = XTVFS_UnBind (DRIVE_LETTER);
	}

	if (TSTAUX_IsDeviceBound(DRIVE_LETTER))
	{
		/* unbind. No error checking as the function can be called even if the device is not in use */
		status = XTVFS_UnBind (DRIVE_LETTER);
	}

	switch(s_init_tests_config)
	{
		case E_INIT_TYPE_FULL:
			if (additional_format_spec == LAYOUT_NO_FORMAT) {
				status = XTVFS_cunit_start_override(LAYOUT_512 | LAYOUT_NO_FORMAT);
			}
			else {
				status = XTVFS_Format(DRIVE_LETTER);
			}
			break;
		case E_INIT_TYPE_FULL4K:
			status = XTVFS_cunit_start_override(LAYOUT_4K | additional_format_spec);
			break;
		case E_INIT_TYPE_PARTITION:
			status = XTVFS_cunit_start_override(LAYOUT_PART | additional_format_spec);
			break;
		case E_INIT_TYPE_PARTITION4K:
			status = XTVFS_cunit_start_override(LAYOUT_4K_P | additional_format_spec);
			break;
		case E_INIT_TYPE_PARTITION3TB:
			status = XTVFS_cunit_start_override(LAYOUT_3TB | additional_format_spec);
			break;
		case E_INIT_TYPE_PARTITION3TB_FILL:
			status = XTVFS_cunit_start_override(LAYOUT_3TB | additional_format_spec);
			CU_ASSERT_FATAL(XTVFS_SUCCEED == status);
			if (additional_format_spec != LAYOUT_NO_FORMAT) {
				status = TSTAUX_fill_2TB();
			}
			break;
		default:
			break;
	}
	CU_ASSERT(XTVFS_SUCCEED == status);
	if (additional_format_spec == LAYOUT_NO_FORMAT) {
		status = XTVFS_Mount(DRIVE_LETTER);		
		/* 
		   CU_ASSERT_FATAL(status == XSTATUS_OK)	 removed 
		   reason: there are tests like InitErrorCodeForFormatTest that DO expect to get failure from MOUNT try 
		   this the only place we do not check that status, the status checked in all places there is a call to TSTAUX_bind_format_by_config */
	}
	return status;
}

XTVFSSTATUS TSTAUX_Rebind_format_by_config(int bFormat)
{
	XTVFSSTATUS status ; 

	if (bFormat= WITH_FORMAT) {
		status = TSTAUX_bind_format_by_config(LAYOUT_512);
	}
	else if (bFormat= WITH_NO_FORMAT){
		status = TSTAUX_bind_format_by_config(LAYOUT_NO_FORMAT);
	}
	/*  allow to pass only those two values */
	CU_ASSERT_FATAL ((bFormat == WITH_FORMAT )||(bFormat == WITH_NO_FORMAT));
	CU_ASSERT(XTVFS_SUCCEED == status);
	return status;
}

XTVFSSTATUS TSTAUX_XTVFS_init()
{
	XTVFSSTATUS status = XTVFS_ERROR;

	if ( !XtvFsInitialised() ) {
		status = XTVFS_InitOnly();
		CU_ASSERT_FATAL(XTVFS_SUCCEED == status);
	}
	status = TSTAUX_bind_format_by_config(LAYOUT_NO_FORMAT);
	CU_ASSERT(XTVFS_SUCCEED == status);

	return status;
}


XTVFSSTATUS XTVFS_cunit_start(INIT_TYPE init_type)
{
	XTVFSSTATUS status = XTVFS_ERROR;

	if (s_init_tests_config == E_INIT_TYPE_UNDEF && init_type == E_INIT_TYPE_FULL) {
		/* regular disc based init, set config */
		TSTAUX_init_tests_override_config(init_type);
	}
	if (s_init_tests_config != E_INIT_TYPE_UNDEF) {
		/* extra configuration exist, useit */
		status = TSTAUX_bind_format_by_config(0);
	}
	else {

		switch(init_type)
		{
		case E_INIT_TYPE_NO_FORMAT:
			if ( !XtvFsInitialised() ) {
				status = XTVFS_InitOnly();
				CU_ASSERT_FATAL(XTVFS_SUCCEED == status);
			}
			status = BindAndMountInternalDisk(FALSE); 
			break;
		case E_INIT_TYPE_NO_FORMAT_NO_MOUNT:
			if ( !XtvFsInitialised() ) {
				status = XTVFS_InitOnly();
			}
			break;
		default:
			break;
		}
	}
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status);
	return status;
}


XTVFSSTATUS TSTAUX_RemoveBlockFromXTVFSCache(int ppartno, XSECTOR blockno)
{
	XSTATUS 	  	status;
	BLKBUFF		  	*pblk;
	int			  	found_buffer;
	LPARTITION 		*plpart;

	plpart = pc_prtno2prt(ppartno,DATA_PARTITION,FALSE);
	XDEBUG_ASSERT(NULL != plpart); 

	/* Found the block in the cache (or read it... ) */
	status = pc_alloc_blk(&pblk, plpart , blockno, &found_buffer);
	CU_ASSERT(status == XSTATUS_OK);
	/* free the block and erase it  */
	pc_free_buf(pblk,1);

	return status;
}



