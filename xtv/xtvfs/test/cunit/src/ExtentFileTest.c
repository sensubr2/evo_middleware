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
#include "xtvfs_test_support.h"
#include "format_auxiliaries.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
XDEBUG_DEFINE_FILE("ExtentFileTest.c",XFS)
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int ExtentFileTest();
static void ShortExtentFileTest();
static void LongExtentFileTest();
static void read_extent_and_validate(xtvfsFile ext_handle, int ext_index, unsigned long expected_offset_in_cluster, LBA expected_lba,int specific_cluster_to_allocate);
static void allocate_specific_cluster_and_check_extent_file(xtvfsFile stream_handle, char* pext_file_name, int specific_cluster_to_allocate,
		int ext_idx, int start_offset_in_clusters, int num_of_clusters_in_extent, int extent_file_fsize_in_bytes, int new_extent);

static int s_extentFileBase;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief   Check Extent file structure.  PC/MOR only (does bind & mount).
 		  Must run with empty disk so can't run in 3TB_fill test scenario -
 		  in that case just returns 1 with out doing anything.
 @return  Always 1
 @ingroup General_Tests
*/
int ExtentFileTest()
{
	XSTATUS 		status;
	char*			drive_letter = "A:";


    /* 
         Test can be run only with empty formated disk. 
         So , it can not be run with E_INIT_TYPE_PARTITION3TB_FILL but only with E_INIT_TYPE_PARTITION3TB configuration
       */
   	if (E_INIT_TYPE_PARTITION3TB_FILL == TSTAUX_get_init_tests_override_config()) 
	{
		return 1;
	}
	 
    status =TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	
	XDEBUG_ASSERT(!status);

	ShortExtentFileTest();
	LongExtentFileTest();

	/* clean up */
	
	status =TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	XDEBUG_ASSERT(!status);
	return 1;
}

/* Check Extent file structure.
 * Allocate 2 clusters and check extent file structure.
 * Allocate another 2 clusters contiguous to the previous allocation, and check extent file structure.
 * Allocate another 2 clusters, not contiguous to the previous allocation, and check extent file structure.
 * Allocate another 2 clusters contiguous to the previous allocation, and check extent file structure.
 */
static void ShortExtentFileTest()
{
	XSTATUS 		status;
	char*			drive_letter = "A:";
	char 			stream_file_name[] = "FILE1.STR";
	char 			ext_file_name[32];
	xtvfsFile		stream_handle ;
	int 			clusters_arr[] = {200, 202, 1000, 1002};
	xtvfsFile 		ext_handle;
	DROBJ           *pnode = 0;
	int             context;
	
	/* Open Stream file */
	status = XTVFS_Open( stream_file_name, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | XFS_MODE_VFS, 0 , &stream_handle) ;
	CU_ASSERT(status == XTVFS_SUCCEED);

	s_extentFileBase=TSTAUX_extent_type_by_config();
	status = BuildExtFileName(stream_file_name, ext_file_name, s_extentFileBase);
	CU_ASSERT(status == XTVFS_SUCCEED);
		
	/* Allocate 2 clusters. Check first and second (EOF) extents. First extent contains 2 clusters. Extent file size is 16 bytes.*/
	allocate_specific_cluster_and_check_extent_file(stream_handle, ext_file_name, clusters_arr[0], 0, 0, 2, 16, 1);
	/* Allocate another 2 clusters contiguous to the precious allocation. Check second extent (EOF).
	   First extent contains 4 clusters. Extent file size is 16 bytes.*/
	allocate_specific_cluster_and_check_extent_file(stream_handle, ext_file_name, clusters_arr[1], 0, 0, 4, 16, 0);
	/* Allocate another 2 clusters not contiguous to the previous allocation. Check second and third (EOF) extents.
	   Second extent contains 2 clusters. Extent file size is 24 bytes.*/
	allocate_specific_cluster_and_check_extent_file(stream_handle, ext_file_name, clusters_arr[2], 1, 4, 2, 24, 1);
	/* Allocate another 2 clusters contiguous to the previous allocation. Check third extent (EOF).
	   Second extent contains 4 clusters. Extent file size is 24 bytes.*/
	allocate_specific_cluster_and_check_extent_file(stream_handle, ext_file_name, clusters_arr[3], 1, 4, 4, 24, 0);

	/* Clean up */
	status = XTVFS_Close(stream_handle);
	CU_ASSERT(status == XTVFS_SUCCEED);

	status = XTVFS_FinalizeDiskFragmentation(drive_letter);
	CU_ASSERT(status == XTVFS_SUCCEED);
}

static void LongExtentFileTest()
{
	XSTATUS 		status;
	char*			drive_letter = "A:";
	char 			stream_file_name[] = "FILE2.STR";
	char* 			ext_file_name[32];
	xtvfsFile		stream_handle;
	int 			cluster_to_alllocate;
	int 			extent_index = 1;
	LBA 			lba ;
	unsigned long 	number_of_allocated_blocks;
	xtvfsFile 		ext_handle;
	DROBJ           *pnode = 0;
	int             context;

	/* Open Stream file */
	status = XTVFS_Open( stream_file_name, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | XFS_MODE_VFS, 0 , &stream_handle) ;
	CU_ASSERT(status == XTVFS_SUCCEED);


    /* check type of extent file used: *.EXT (old one , before 3TR change) OR *.EXC (cluster based, after 3TR change)*/
	s_extentFileBase=TSTAUX_extent_type_by_config();
	status = BuildExtFileName(stream_file_name, ext_file_name, s_extentFileBase);

	/* In a loop, allocate 2 clusters not contiguous to the previous allocation until we have full extent table
	 * (Extent table has 4095 extents + EOF extent*/
	/* We start from high cluster since we want to be sure that the disk is free in that area
	 * (for case that tests that run before didn't clean appropriately*/
	cluster_to_alllocate = 15000;
	while (extent_index < 4095){
		status = XTVFS_GetSpecificFreeContiguousBlocks(stream_handle, cluster_to_alllocate, 2, &lba, &number_of_allocated_blocks);
		CU_ASSERT(status == XTVFS_SUCCEED);
		cluster_to_alllocate+=4;	/* Next allocation should be not contiguous to previous allocation*/
		if (status == XTVFS_SUCCEED){
			/* We have new extent */
			extent_index++;
		}
	}

	/* The next allocation will fill the first extent table. Allocate and check the 2 last extents
	 * 4094 is the index of the last extent (except the EOF extent which is 4095 in our case).
	 * */
	allocate_specific_cluster_and_check_extent_file(stream_handle, ext_file_name, cluster_to_alllocate, 4094, 8188, 2, 32768, 1);
	/* The next non contiguous allocation will lead to new extent table.
	 * The last extent on the first extent table (index 4095) is copied to the first extent of the second extent table (index 4096).
	 * So we want to allocate and check the 2 first extents in the second extent table*/
	cluster_to_alllocate+=4;
	allocate_specific_cluster_and_check_extent_file(stream_handle, ext_file_name, cluster_to_alllocate, 4096, 8190, 2, 32784, 1);

	/* Now allocate more 2 clusters but in contiguous to the previous allocation*/
	cluster_to_alllocate+=2;
	allocate_specific_cluster_and_check_extent_file(stream_handle, ext_file_name, cluster_to_alllocate, 4096, 8190, 4, 32784, 0);
	/* Now allocate another 2 clusters but not contiguous to the previous allocation. Check the extent*/
	cluster_to_alllocate+=4;
	allocate_specific_cluster_and_check_extent_file(stream_handle, ext_file_name, cluster_to_alllocate, 4097, 8194, 2, 32792, 1);

	/* Clean up */
	status = XTVFS_Close(stream_handle);
	CU_ASSERT(status == XTVFS_SUCCEED);

	status = XTVFS_FinalizeDiskFragmentation(drive_letter);
	CU_ASSERT(status == XTVFS_SUCCEED);

}

static void allocate_specific_cluster_and_check_extent_file(xtvfsFile stream_handle, char* pext_file_name, int specific_cluster_to_allocate,
		int ext_idx, int start_offset_in_clusters, int num_of_clusters_in_extent, int extent_file_fsize_in_bytes, int new_extent)
{
	XSTATUS 		status;
	LBA 			lba ;
	unsigned long 	number_of_allocated_blocks;
	int 			two_clusters_in_sectors = 2*3008;
	XI64 			xexpected_fsize_in_bytes;
	XI64 			xreal_file_size_in_bytes;
	xtvfsFile 		ext_handle;

	/* Allocate specific clusters */
	status = XTVFS_GetSpecificFreeContiguousBlocks(stream_handle,specific_cluster_to_allocate,2,&lba, &number_of_allocated_blocks);
	CU_ASSERT(status == XTVFS_SUCCEED);

	/* Open the extent file in order to read the updated data */
	status = XTVFS_Open( pext_file_name, XFS_MODE_RD_ONLY | XFS_MODE_DFS, 0 , &ext_handle) ;
	CU_ASSERT(status == XTVFS_SUCCEED);


	if (new_extent){
		/* Check the new extent*/
		read_extent_and_validate(ext_handle, ext_idx, start_offset_in_clusters, lba,specific_cluster_to_allocate);
	}
	/* Check the EOF extent*/
	read_extent_and_validate(ext_handle, ext_idx+1, start_offset_in_clusters+num_of_clusters_in_extent, lba+two_clusters_in_sectors,specific_cluster_to_allocate+2);

	/* Validate extent file size*/
	status = XTVFS_GetSize(ext_handle, &xreal_file_size_in_bytes);
	CU_ASSERT(XTVFS_SUCCEED == status);
	XI64SetLong(&xexpected_fsize_in_bytes,0,extent_file_fsize_in_bytes);
	CU_ASSERT(XI64Equal(&xexpected_fsize_in_bytes, &xreal_file_size_in_bytes));

	/* Close the extent file */
	status = XTVFS_Close(ext_handle);
	CU_ASSERT(status == XTVFS_SUCCEED);
}

static void read_extent_and_validate(xtvfsFile ext_handle, int ext_index, 
		unsigned long expected_offset_in_cluster, LBA expected_lba,int start_cluster)
{
	XSTATUS 		status;
	XI64			offset;
	unsigned long 	extent[2], lba;
	int 			num_read;
	LPARTITION 		*plpart;

	XI64SetLong(&offset,0,ext_index*8);	/* 8 is the size of one extent */
	status = XTVFS_Seek(ext_handle, &offset, PSEEK_SET, 0);
	CU_ASSERT(XTVFS_SUCCEED == status);
	status = XTVFS_ReadEx(ext_handle,  (byte *)extent, 8, &num_read);
	CU_ASSERT(XTVFS_SUCCEED == status);
	CU_ASSERT(num_read == 8);

	switch(s_extentFileBase){			
		case EXTENT_FILE_BASED_DISC:
			
			/* Validate the offset*/
			if (extent[0] != expected_offset_in_cluster*3008){	
				printf("read_extent_and_validate(), extent[%d][0]=%lu != (expected_offset_in_cluster*3008= )%lu \n",ext_index,extent[0],expected_offset_in_cluster*3008);
				CU_ASSERT(extent[0] == expected_offset_in_cluster*3008);
			}
			
			/* Validate the lba*/
			if (extent[1] != expected_lba){
				printf("read_extent_and_validate(), extent[%d][1]=%lu != (expected_lba=)" XSECTOR_FORMAT_STRING "\n",ext_index,extent[1],expected_lba);
				CU_ASSERT(extent[1] == expected_lba);
			}

			break;
		case EXTENT_FILE_BASED_CLUSTER:
			
			/* validate cl_offset */
			if (extent[0] != expected_offset_in_cluster){
				printf("read_extent_and_validate()validate cl_offset, extent[%d][0]=%lu != (expected_offset_in_cluster= )%lu \n",ext_index,extent[0],expected_offset_in_cluster);
				CU_ASSERT(extent[0] == expected_offset_in_cluster);
			}
			
			/* validate cl_start*/
			if (extent[1] != start_cluster){
				printf("read_extent_and_validate() validate cl_start, extent[%d][1]=%lu != (expected_cluster start+2=)%lu \n",ext_index,extent[1],start_cluster);
				CU_ASSERT(extent[1] == start_cluster);
			}
			
			break;
		default:
			break;
			
	}


}

