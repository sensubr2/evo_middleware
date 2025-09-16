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
#include <fcntl.h>
#include <sys/types.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

#include "TestXtvfs.h"
#include "test_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define STR_CLUSTER 1540096
#define DATA_CLUSTER 32768    /*32k - cluster in data file*/
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static char* s_buff;
static char	*s_buff_rw;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void fileCache(char *fileName, int open_flags, int cluster_size, int allocation_unit_in_clusters);
/* instead of write we allocate without write */
static void writeDataFile(xtvfsFile handle, int num_clusters);
static void allocStrFile(xtvfsFile handle, int num_clusters);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
/**
 @brief  Check that cache is invalidated after file truncate - bug fix.
 @return  Always 1
 @ingroup General_Tests
*/
/* 
	test: FileCacheAfterTruncate

	when reading/writing to a file, VFS ask XTVFS for the file offset LBA.
	for each file descriptor XTVFS holds cache which mapping file offset to LBA.
	the cache contain the mapping of the last allocation and assume it's 
	contiguous.
	
	when VFS ask for LBA, xtvfs first check the cache.
	in case truncate is called we should invalidate the cache.
	otherwise, we'll return address that isn't allocated, VFS will 
	be updated and so we'll get file size > allocated size.

	see MSCQ727896: CLONE of 164704:[ENGAGE#24108] Box will not go to PVR state, 
	                logs report corrupt PCAT.DB

	the test scenario:
	1. open file and write 2 allocation unit (2 clusters in data and 4 in str). 
	  (at this point the second unit is in the cache)
	2. truncate the second unit. (expect cache to be invalidated)
	3. write another sector and close file (expect not using the cache)
	4. remount - clean VFS cache so it will call us in read call
	5. open file and read the last sector

	the test checks both stream and data files
	the test is for all platforms.

*/
int FileCacheAfterTruncate(void)
{
	long		tmp;

	/* init buffer - stream cluster size */
	s_buff = malloc(DATA_CLUSTER + 512);
	memset(s_buff, '0',DATA_CLUSTER + 512);
	tmp = (long)s_buff;
	s_buff_rw = s_buff + (512-(tmp%512));

	fileCache("STREAM.STR", XFS_MODE_VFS, STR_CLUSTER, 2);
	fileCache("DATA", 0, DATA_CLUSTER, 1);
	return 1 ; 
}

/* 
    open_flags - for data file it 0 and for stream its XFS_MODE_VFS 
    allocation_unit_in_clusters - for data 1 cluster allocated at a time 
                                           and for stream its 2 clusters
 */
static void fileCache(char *fileName, int open_flags, int cluster_size, int allocation_unit_in_clusters)
{
	XTVFSSTATUS stat ; 
	xtvfsFile	handle ; 
	int			i,numbytes; 
	XI64		size , expected_size ,truncate_size ;

	/* open file and write two clusters */ 
	stat = XTVFS_Open(fileName, XFS_MODE_RDWR | XFS_MODE_TRUNCATE | XFS_MODE_CREATE | open_flags, 0 , &handle) ; 
	CU_ASSERT(stat == XTVFS_SUCCEED); 

	if (open_flags){
		allocStrFile(handle, 2*allocation_unit_in_clusters);
	}else{
		writeDataFile(handle, 2*allocation_unit_in_clusters);
	}

	/* check size */
	XI64SetLong(&expected_size, 0, 2*allocation_unit_in_clusters*cluster_size);
	stat = XTVFS_GetSize(handle, &size);
	CU_ASSERT (stat == XTVFS_SUCCEED);
	CU_ASSERT(XI64Equal(&size, &expected_size));

	/* at this point the second allocation unit is in the cache */
	/* truncate to one allocation unit size  - expect cache to be invalidated */ 
	XI64SetLong(&truncate_size, 0, allocation_unit_in_clusters*cluster_size);
	stat = XTVFS_SetSize(handle, &truncate_size); 
	CU_ASSERT(stat == XTVFS_SUCCEED); 
	
	/* 
	   write another sector.
	   here was the bug - we didnt invalidate the cache so we return the address 
	   from the cache and this address is part of the truncated cluster 
	*/ 
	stat = XTVFS_Seek(handle, 0, XFS_SEEK_MODE_END, 0);
    CU_ASSERT(stat == 0);
	memset(s_buff_rw, '1',512);
	stat = XTVFS_WriteEx(handle, s_buff_rw, 512, &numbytes); /* write one sector */
	CU_ASSERT(numbytes == 512);

	/* check size */
	XI64SetLong(&expected_size, 0,allocation_unit_in_clusters*cluster_size + 512);
	stat = XTVFS_GetSize(handle, &size);
	CU_ASSERT (stat == XTVFS_SUCCEED);
	CU_ASSERT(XI64Equal(&size, &expected_size));
	/* close the file  - free the cache */
	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ;

	/* clean VFS cache so it will call us in read call */
#ifdef FUSION 
	MountUmount("/NDS"); 
#else
	stat = XTVFS_UnMount("A:",0); 
	CU_ASSERT(stat == XTVFS_SUCCEED);	
	stat = XTVFS_Mount("A:");
	CU_ASSERT(stat == XTVFS_SUCCEED);	
#endif
	
	/* 
	   open file,check it size and read. (new cashe)
	   the bug result - file allocated size doent include the rewritten 
	   cluster and thus the rewritten cluster can't be read
	*/
	stat = XTVFS_Open(fileName, XFS_MODE_RD_ONLY, 0 , &handle) ; 
	CU_ASSERT(stat == XTVFS_SUCCEED); 
	stat = XTVFS_GetSize(handle, &size);
	CU_ASSERT (stat == XTVFS_SUCCEED);
	if(!XI64Equal(&size, &expected_size)){
		printf("\n size=%s != expected_size ", XI64ToChar( &size));
		printf(" expected_size=%s !!!\n", XI64ToChar(&expected_size));
		CU_ASSERT(XI64Equal(&size, &expected_size));
	}

	/* read last sector of the file */
	memset(s_buff_rw, '0',512);
	stat = XTVFS_Seek(handle, &truncate_size, XFS_SEEK_MODE_SET, 0);
    CU_ASSERT(stat == 0);
	stat = XTVFS_Read(handle, s_buff_rw, 512);
	CU_ASSERT(stat == 512);
	for (i = 0; i < stat; i++)
	{
		if (s_buff_rw[i] != '1')
		{
			CU_ASSERT(s_buff_rw[i] == '1');
			i = stat; /* exit */
		}
	}

	/* clean up */
	stat = XTVFS_Close(handle); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ;

	stat = XTVFS_Delete(fileName); 
	CU_ASSERT(XTVFS_SUCCEED == stat) ;

}

/* 
   in order to make the test faster
   instead of doing write we allocate without write 
*/
static void allocStrFile(xtvfsFile handle, int num_clusters)
{
	XI64		xoffset;
	XTVFSSTATUS stat ;
#ifdef FUSION 
	int			num_written;
#else	// FUSION 
	int			num_written;
	LBA 		lba = 0;
#endif

	/* in fusion  - do seek after EOF and write */
#ifdef FUSION 

	XI64SetLong(&xoffset, 0, STR_CLUSTER*num_clusters - 512);
	stat = XTVFS_Seek(handle, &xoffset, XFS_SEEK_MODE_END, 0);
    CU_ASSERT(stat == 0);
	memset(s_buff_rw, '0',512);
	stat = XTVFS_WriteEx(handle, s_buff_rw, 512, &num_written);
	CU_ASSERT(512 == num_written);

	/* 
	   not fusion  - we use XTVFS_GetFreeContiguousBlocks 
	   mark:
	   in order to use  XTVFS_GetFreeContiguousBlocks
	   requested size should be an even number of STR clusters
	 */
#else

	XI64SetLong(&xoffset, 0, STR_CLUSTER*num_clusters);
	stat = XTVFS_GetFreeContiguousBlocks(handle, &xoffset, &lba, 0); 
	CU_ASSERT(stat == XTVFS_SUCCEED);	
	
#endif

}

/* 
   data cluster is not big so we do use write. 
*/
static void writeDataFile(xtvfsFile handle, int num_clusters)
{
	int i = 0;
	int	num_written;
	XTVFSSTATUS stat ;

	memset(s_buff_rw, '0',DATA_CLUSTER);
	for (i = 0; i<num_clusters ; i++ )
	{
		stat = XTVFS_WriteEx(handle, s_buff_rw, DATA_CLUSTER, &num_written); 
		CU_ASSERT((0 == stat) && (num_written == DATA_CLUSTER));
	}

}
