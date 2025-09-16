/*
 * SortedAllocationTest.c
 *
 *  Created on: Jan 18, 2012
 *      Author: szak
 */

/* project include files */
#include "TestXtvfs.h"
#include "test_auxiliaries.h"
#include "xtvfsapi.h"
#include "xtvdisk.h"
#include "FreeSpaceSortAux.h"

int SortedAllocationTest(void);


/*---------------------------------------------------------------------------*/
/**
 @brief  Checks Free Space Chunks Sort functionality on file allocation for
 		 internal disk. For MOR/PC only.  Assumes you start with an empty disk.
 @return  Always 1
 @ingroup General_Tests
*/
int SortedAllocationTestInternal(void)
{
	RUN_FREE_SPACE_TEST_INTERNAL(SortedAllocationTest);
}

/*---------------------------------------------------------------------------*/
/**
 @brief  Checks Free Space Chunks Sort functionality on file allocation for
 		 external disk. For MOR/PC only.  Assumes you start with an empty disk.
 @return  Always 1
 @ingroup General_Tests
*/
int SortedAllocationTestExternal(void)
{
	int res;
	RUN_FREE_SPACE_TEST_EXTERNAL(SortedAllocationTest);
	return res;
}

/*---------------------------------------------------------------------------*/
int SortedAllocationTest(void)
/*  Checks that new file allocation starts from free space start, existing file allocation continues
	  Contiguously or with cluster number bigger than the last one  of the file
	  1. Write 2 clusters to TEST1.STR and TEST2.STR
	  2. Delete TEST1.STR
	  3. Write 2 clusters to TEST2.STR. Check that it continue contiguous, not from free space start
	  4. Open and Write 2 clusters to TEST1.STR. Check that it from free space start
	  5. Write 1022 clusters to TEST1.STR. Check allocation over FAT page boundary
	  6. Write 2048 clusters to TEST1.STR. Check allocation over 2 FAT page boundaries
	  7. Open and Write 2 clusters to TEST3.STR. Check that it from free space start
	  8. Delete TEST1.STR
	  9. Write 2 clusters to TEST3.STR. Check that it continue contiguous, not from free space start
	  10. Open and Write 2 clusters to TEST2.STR. Check that it is contiguous continuation
	  11. Open and Write 2 clusters to TEST3.STR. Check that allocated cluster number bigger than the last one of the file.
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status;
	CLUSTERTYPE min_free_cluster, rest_of_free_space, old_min_free_cluster;
	xtvfsFile 	handle1, handle2, handle3; //every time only one handle is opened, but so simpler to know in what file we write
	int			ppartno = -1;	/* Assumption: All files are in the same partition */
	char		file_name1[20], file_name2[20], file_name3[20];
	FreeSpaceSortAuxInit();
	WaitAceleratedDeletionTask();
	handle1 = handle2 = handle3 = -1;
	sprintf(file_name1, "%s\\%s",GetCurrentDriveLetter(),"TEST1.STR");
	status = XFS_Open (file_name1, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &handle1);
	ppartno = GetCurrentPpartno();
	min_free_cluster = CheckHashTableSlotValue(ppartno, 0, 2);	//why 2?
	//free space: 2-
//1. Write 2 clusters to TEST1.STR and TEST2.STR
	AllocateCheckingCluster(handle1,2, min_free_cluster);
	//free space: 4-; TEST1.STR:2,3
	min_free_cluster = CheckHashTableSlotValue(ppartno, 0, 4);

	XTVFS_Close(handle1);
	handle1 = -1;
	sprintf(file_name2, "%s\\%s",GetCurrentDriveLetter(),"TEST2.STR");
	status = XFS_Open (file_name2, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &handle2);
	AllocateCheckingCluster(handle2,2, min_free_cluster);
	//free space: 6-; TEST1.STR:2,3; TEST2.STR:4,5

	min_free_cluster = CheckHashTableSlotValue(ppartno, 0, 6);
	rest_of_free_space = min_free_cluster;
//2. Delete TEST1.STR
	XTVFS_Delete(file_name1);
	WaitAceleratedDeletionTask();
	//free space: 2-3, 6-	; TEST2.STR:4,5
	CheckHashTableSlotValue(ppartno, 0, 2);

//3. Write 2 clusters to TEST2.STR. Check that it continue contiguous, not from free space start
	AllocateCheckingCluster(handle2,2, rest_of_free_space);
	//free space: 2-3, 8-	; TEST2.STR:4-7
	min_free_cluster = CheckHashTableSlotValue(ppartno, 0, 2);
	XTVFS_Close(handle2);
	handle2 = -1;
//4. Open and Write 2 clusters to TEST1.STR. Check that it from free space start
	status = XFS_Open (file_name1, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &handle1);
	AllocateCheckingCluster(handle1,2, min_free_cluster);
	//free space: 8-; TEST1.STR:2,3; TEST2.STR:4-7

	rest_of_free_space = CheckHashTableSlotValue(ppartno, 0, 8);

	AllocateCheckingCluster(handle1,2, rest_of_free_space);
	//free space: 10-; TEST1.STR:2,3,8,9; TEST2.STR:4-7
	rest_of_free_space = CheckHashTableSlotValue(ppartno, 0, 10);

//5. Write 1022 clusters to TEST1.STR. Check allocation over FAT page boundary
	AllocateCheckingCluster(handle1,1022, rest_of_free_space);
	//free space: 1032-; TEST1.STR:2,3, 8-1031; TEST2.STR:4-7
	CheckHashTableSlotValue(ppartno, 0, 0);
	min_free_cluster = CheckHashTableSlotValue(ppartno, 1, 1022 + rest_of_free_space);

//6. Write 2048 clusters to TEST1.STR. Check allocation over 2 FAT page boundaries
	AllocateCheckingCluster(handle1,2048, min_free_cluster);
	//free space: 3080-; TEST1.STR:2,3, 8-3079; TEST2.STR:4-7
	CheckHashTableSlotValue(ppartno, 0, 0);
	CheckHashTableSlotValue(ppartno, 1, 0);
	CheckHashTableSlotValue(ppartno, 2, 0);
	min_free_cluster = CheckHashTableSlotValue(ppartno, 3, 2048 + 1022 + rest_of_free_space);
	XTVFS_Close(handle1);
	handle1 = -1;

//7. Open and Write 2 clusters to TEST3.STR. Check that it from free space start
	sprintf(file_name3, "%s\\%s",GetCurrentDriveLetter(),"TEST3.STR");
status = XFS_Open (file_name3, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &handle3);
	AllocateCheckingCluster(handle3,2, min_free_cluster);
	//free space: 3082-; TEST1.STR:2,3, 8-3079; TEST2.STR:4-7; TEST3.STR: 3080, 3081
	min_free_cluster = CheckHashTableSlotValue(ppartno, 3, 3082);	//3082 = 2048 + 1022 + rest_of_free_space
	old_min_free_cluster = min_free_cluster;
//8. Delete TEST1.STR
	XTVFS_Delete(file_name1);
	WaitAceleratedDeletionTask();

//9. Write 2 clusters to TEST3.STR. Check that it continue contiguous, not from free space start
	AllocateCheckingCluster(handle3,2, old_min_free_cluster);
	//free space: 2,3, 8-3079, 3084-; ; TEST2.STR:4-7; TEST3.STR: 3080 - 3083
	CheckHashTableSlotValue(ppartno, 0, 2);
	CheckHashTableSlotValue(ppartno, 3, 3084);
	XTVFS_Close(handle3);
	handle3 = -1;

//10. Open and Write 2 clusters to TEST2.STR. Check that it is contiguous continuation
	status = XFS_Open (file_name2, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &handle2);
	AllocateCheckingCluster(handle2,2, 8);
	//free space:2,3, 10-3079, 3084-; TEST2.STR:4-9; TEST3.STR: 3080- 3083
	CheckHashTableSlotValue(ppartno, 3, 3084);
	XTVFS_Close(handle2);
	handle2 = -1;

//11. Create Open and Write 2 clusters to TEST1.STR. Check that allocated cluster from free space start
	status = XFS_Open (file_name1, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &handle1);
	min_free_cluster = CheckHashTableSlotValue(ppartno, 0, 2);
	AllocateCheckingCluster(handle1,2, min_free_cluster);
	//free space: 10-3079, 3086-; TEST1.STR:2,3; TEST2.STR:4-9, 3084, 3085; TEST3.STR: 3080- 3083
	CheckHashTableSlotValue(ppartno, 0, 10);

	XTVFS_Close(handle1);
	XTVFS_Delete(file_name3);
	XTVFS_Delete(file_name2);
	XTVFS_Delete(file_name1);	
	WaitAceleratedDeletionTask();
	return 1;
}
