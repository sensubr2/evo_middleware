/* project include files */
#include "TestXtvfs.h"
#include "test_auxiliaries.h"
#include "xtvfsapi.h"
#include "xtvdisk.h"
#include "xtvfs_test_support.h"
#include "FreeSpaceSortAux.h"

static xtvfsFile	handle;

int SpecificFreeTest(void);

//allocate specific cluster and check it
static void SpecificAllocateCheckingCluster(int clusterNumberToAllocate)
{
	LBA start_lba;
	XTVFSSTATUS status;
	CLUSTERTYPE clno, number_of_allocated_blocks;
	LPARTITION *plpart;
	long 		fat_cluster_number_to_allocate = clusterNumberToAllocate + 2;
	int			ppartno = GetCurrentPpartno();

	status = XTVFS_GetSpecificFreeContiguousBlocks(handle, fat_cluster_number_to_allocate, 1, &start_lba, &number_of_allocated_blocks);
	XDEBUG_ASSERT(status == XTVFS_SUCCEED);
	XTVFS_FinalizeDiskFragmentation(GetCurrentDriveLetter());
	plpart = pc_prtno2prt(ppartno, STREAM_PARTITION, 0);
	clno = pc_sec2cluster(plpart, start_lba);
	XDEBUG_ASSERT(clno == fat_cluster_number_to_allocate);
}


/*---------------------------------------------------------------------------*/
/**
 @brief   Checks Free Space Chunks Sort functionality on internal disk. For MOR/PC only. 
 @return  Always 1
 @ingroup General_Tests
*/
int SpecificFreeTestInternal(void)
{
	RUN_FREE_SPACE_TEST_INTERNAL(SpecificFreeTest);
}

/*---------------------------------------------------------------------------*/

/**
 @brief   Checks Free Space Chunks Sort functionality on external disk. For MOR/PC only. 
 @return  Always 1
 @ingroup General_Tests
*/
int SpecificFreeTestExternal(void)
{
	int res;
	RUN_FREE_SPACE_TEST_EXTERNAL(SpecificFreeTest);
	return res;
}

/*---------------------------------------------------------------------------*/
int SpecificFreeTest(void)
	/*!<
	  \Description: Checks Free Space Chunks Sort  functionality. User space only
	  	1. 	Create stream file and Allocate to it 2040 clusters
		2.	GC in the middle
		3.	GetSpecificFree(in the hole), check to allocated cluster == requested
		4.	GetSpecificFree(in the hole), check to allocated cluster == requested
		5.	GetSpecificFree(beginning of the hole), check to allocated cluster == first free

  \Returns: always 1
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status;
	XI64		xnumbytes;
	LBA 		start_lba;
	XI64 		curOffset, curNumbytes, totalOffset, totalNumbytes;
	int			ppartno = -1;
	char		file_name[20];

	FreeSpaceSortAuxInit();
	Cluster2bytes(2040, &xnumbytes);
	ppartno = GetCurrentPpartno();
//	1. create stream file and Allocate to it the whole disc space
	sprintf(file_name, "%s\\%s",GetCurrentDriveLetter(),"TEST.STR");
	status = XFS_Open (file_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &handle);
	status = XTVFS_GetFreeContiguousBlocks( handle, &xnumbytes, &start_lba, 0); 
	XDEBUG_ASSERT(status == XTVFS_SUCCEED);
//	2.	GC in the middle
	//calculate current GC range
	Cluster2bytes(1020, &curOffset);
	Cluster2bytes(10, &curNumbytes);
	totalOffset = curOffset;
	totalNumbytes = curNumbytes;
	status = XTVFS_FreeRange(handle, &curOffset, &curNumbytes, &totalOffset, &totalNumbytes);
	XDEBUG_ASSERT(status == XTVFS_SUCCEED);

	WaitAceleratedDeletionTask();

	CompareHashTableSlotValueWithFile(ppartno, 0, 1020 );

//	3.	GetSpecificFree(in the hole in page 1), check to allocated cluster == requested
	SpecificAllocateCheckingCluster(1023);
	CompareHashTableSlotValueWithFile(ppartno, 1, 1024);
//	4.	GetSpecificFree(in the hole in page 1), check to allocated cluster == requested
	SpecificAllocateCheckingCluster(1024);
	CompareHashTableSlotValueWithFile(ppartno, 1, 1025);
//	5.	GetSpecificFree(beginning the hole in page 0), check to allocated cluster == first free
	SpecificAllocateCheckingCluster(1020);
	CompareHashTableSlotValueWithFile(ppartno, 0, 1021 );

	CheckFreeChunksOrder();
	XTVFS_Close(handle);
	XTVFS_Delete(file_name);
	WaitAceleratedDeletionTask();
	return 1;
}


