/**********
 * File: SystematicPageBoundaryFreeSpaeSortTest.c
 * Module: XTVFS testing
 **/

/* project include files */
#include "TestXtvfs.h"
#include "test_auxiliaries.h"
#include "xtvfsapi.h"
#include "xtvdisk.h"
#include "xtvfstask.h"
#include "FreeSpaceSortAux.h"

extern void FreeSpaceCheck(int ppartno,int b_equal);
int SystematicPageBoundaryFreeSpaceSortTest(void);

/*---------------------------------------------------------------------------*/
/**
 @brief  Checks Free Space Chunks Sort functionality on page boundaries, 
 		on the internal hard drive.  For PC/MOR only (user space).
 @return  Always 1
 @ingroup General_Tests
*/
int SystematicPageBoundaryFreeSpaceSortTestInternal(void)
{
	RUN_FREE_SPACE_TEST_INTERNAL(SystematicPageBoundaryFreeSpaceSortTest);
}

/*---------------------------------------------------------------------------*/
/**
 @brief  Checks Free Space Chunks Sort functionality on page boundaries, 
 		 on the external hard drive.  For PC/MOR only (user space).
 @return  Always 1
 @ingroup General_Tests
*/
int SystematicPageBoundaryFreeSpaceSortTestExternal(void)
{
	int res;
	RUN_FREE_SPACE_TEST_EXTERNAL(SystematicPageBoundaryFreeSpaceSortTest);
	return res;
}

/*---------------------------------------------------------------------------*/
int SystematicPageBoundaryFreeSpaceSortTest(void)
		/*!<
		  \Description: Checks Free Space Chunks Sort  functionality. User space only
			0.	Create stream file and Allocate to it clusters for 5 FAT pages
			1.	Free on Page boundary (1 - 2). Check both pages.
			2.	Free Contacting on Left with one more page (0-1). Check all pages.
			3.	Free Contacting on Right with one more page (2-3). Check all pages.
			4.	Allocate 1 cluster. Check the page 0.
			5.	Allocate on Page boundary (0-1) Check both pages(0, 1) 
	  \Returns: always 1
	\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status;
	XI64		xnumbytes;
	LBA 		start_lba;
	xtvfsFile	handle;
	int 		ppartno = -1;
	char		file_name1[20], file_name2[20];
	
	FreeSpaceSortAuxInit();
	Cluster2bytes(5 * 1024, &xnumbytes);
	ppartno = GetCurrentPpartno();
	//	0. create stream file and Allocate to it the whole disc space
	
	sprintf(file_name1, "%s\\%s",GetCurrentDriveLetter(),"TEST.STR");
	status = XFS_Open (file_name1, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &handle);
	status = XTVFS_GetFreeContiguousBlocks( handle, &xnumbytes, &start_lba, 0);
	XDEBUG_ASSERT(status == XTVFS_SUCCEED);
	FreeSpaceCheck(0, 0);
	CheckFreeSpaceListVsFAT(GetCurrentDriveLetter());
//		1.	Free on Page boundary (1 - 2). Check both pages.
	FreeCheck(handle, 1, 500, 2, 500);
//		2.	Free Contacting on Left with one more page (0-1). Check all pages.
	FreeCheck(handle, 0, 400, 1, 499);
//		3.	Free Contacting on Right with one more page (2-3). Check all pages.
	FreeCheck(handle, 2, 501, 3, 500);
	XTVFS_Close(handle);	
	sprintf(file_name2, "%s\\%s",GetCurrentDriveLetter(),"TEST1.STR");
	status = XFS_Open (file_name2, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &handle);

//		4.	Allocate 1 cluster. Check the page 0.
	AllocateComparingClusterWithFile(handle,1, 400);
	CompareHashTableSlotValueWithFile(ppartno, 0,401 );

//		5.	Allocate on Page boundary (0-1) Check both pages(0, 1) 
	AllocateComparingClusterWithFile(handle,700, 401);
	CheckHashTableSlotValue(ppartno, 0, 0);
	CompareHashTableSlotValueWithFile(ppartno, 1, 1101);
	CheckFreeChunksOrder();
	XTVFS_Close(handle);	
	XTVFS_Delete(file_name1);
	XTVFS_Delete(file_name2);	
	WaitAceleratedDeletionTask();
	return 1;
}

