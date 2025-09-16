/*
 * FragmentOrderTest.c
 *
 *  Created on: Jan 17, 2012
 *      Author: szak
 */

/* project include files */
#include "TestXtvfs.h"
#include "test_auxiliaries.h"
#include "xtvfsapi.h"
#include "xtvdisk.h"
#include "xtvfs_internal_test_support.h"
#include "FreeSpaceSortAux.h"

int FragmentOrderTest(void);

/**
 @brief   Checks Free Space Chunks Sort functionality. Does random fragment of the disk. 
          Allocates lots of clusters, checks free space list. At the end reformat the disk. Mor only.
 @return  Always 1
 @ingroup General_Tests
*/
/*---------------------------------------------------------------------------*/
int FragmentOrderTestInternal(void)
{
	RUN_FREE_SPACE_TEST_INTERNAL(FragmentOrderTest);
}
/**
 @brief   Checks Free Space Chunks Sort functionality. Does random fragment of the external disk. 
          Allocates lots of clusters, checks free space list. At the end reformat the disk. Mor only.
 @return  Always 1
 @ingroup General_Tests
*/
/*---------------------------------------------------------------------------*/
int FragmentOrderTestExternal(void)
{
	int res;
	RUN_FREE_SPACE_TEST_EXTERNAL(FragmentOrderTest);
	return res;
}
 
/*---------------------------------------------------------------------------*/
int FragmentOrderTest(void)
	/*!<
	  \Description: Checks Free Space Chunks Sort  functionality. User space only
	  1. Random Fragment the disc
	  2. Allocate 100 times 2 clusters, checking increasing order of allocated LBA
	  3. Reformat the disk at the end to leave it clean.
  \Returns: always 1
\*---------------------------------------------------------------------------*/
{
	XI64 		xnumbytes;
	XTVFSSTATUS status;
	int 		i;
	LBA 		start_lba, old_lba = 0;
	xtvfsFile	handle;
	char		file_name[20];

	WaitAceleratedDeletionTask();
/* 1. Fragment the disc */
	status = XITS_FillFragPartition(GetCurrentDriveLetter(), 10, 33, RANDOM);
	FreeSpaceCheck(0,0);

/*	  2. Allocate 100 times 2 clusters, checking increasing order of allocated LBA */
	XI64SetLong(&xnumbytes, 0, 3008 * 512 * 2);
	sprintf(file_name, "%s\\%s",GetCurrentDriveLetter(),"TEST1.STR");
	status = XFS_Open (file_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &handle);
	for(i = 0; i < 100; i++){
		status = XTVFS_GetFreeContiguousBlocks( handle, &xnumbytes, &start_lba, 0);
		XDEBUG_ASSERT(status == XTVFS_SUCCEED);
		XDEBUG_ASSERT(start_lba > old_lba);
		old_lba = start_lba;
	}
	XTVFS_Close(handle);
	CheckFreeChunksOrder();
	XTVFS_Delete(file_name);
	/* format in order to clean the fragmented disk */	
	status = XTVFS_Format(GetCurrentDriveLetter());	
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 
	return 1;
}

