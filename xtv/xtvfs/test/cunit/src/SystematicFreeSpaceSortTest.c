/*************
 * File: SystematicFreeSpaceSortTest.c
 * Module: XTVFS testing
 *
 *********/

#define VALUE_MASK 0xFFFFFFF

/* project include files */
#include "TestXtvfs.h"
#include "test_auxiliaries.h"
#include "xtvfsapi.h"
#include "xtvdisk.h"
#include "FreeSpaceSortAux.h"

int SystematicFreeSpaceSortTest(void);

extern int init_tests(void);

enum {
	HEAD = 0,
	TAIL = 1
};

static 	xtvfsFile	s_handle;

//free the cluster range on Page 0 and check hash table
static void FreeCheckPage0(
		CLUSTERTYPE start,	// the first cluster to free
		CLUSTERTYPE end		//the last cluster to free
		)
{
	FreeCheck(s_handle, 0, start,	0,end);
	FreeCheck(s_handle, 0, start + 500,	0,end + 500);
}


// Allocate cluster range from start to end in sequence of 2 clusters
static void AllocateSequinceComparingClusterWithFile(
		CLUSTERTYPE start, // the sequence first cluster
		CLUSTERTYPE end		// the sequence last cluster
		)
{
	CLUSTERTYPE cluster_number;
     for(cluster_number = start; cluster_number < end; cluster_number += 2){
        AllocateComparingClusterWithFile(s_handle, 2, cluster_number);
    }
}

/*---------------------------------------------------------------------------*/
/**
 @brief  Checks Free Space Chunks Sort functionality on the internal hard drive.
 		for	PC/MOR only (user space).
 @return  Always 1
 @ingroup General_Tests
*/
int SystematicFreeSpaceSortTestInternal(void)
{
	RUN_FREE_SPACE_TEST_INTERNAL(SystematicFreeSpaceSortTest);
}

/*---------------------------------------------------------------------------*/
/**
 @brief  Checks Free Space Chunks Sort functionality on the external hard drive.
 		for	PC/MOR only (user space).
 @return  Always 1
 @ingroup General_Tests
*/
int SystematicFreeSpaceSortTestExternal(void)
{
	int res;
	RUN_FREE_SPACE_TEST_EXTERNAL(SystematicFreeSpaceSortTest);
	return res;
}

/*---------------------------------------------------------------------------*/
int SystematicFreeSpaceSortTest(void)
/* Checks Free Space Chunks Sort  functionality. User space only
	  In this description and comments S means single, C means chunk with more than 1 cluster
	  old is freed before new
	  A + B means A should have cluster number less than B cluster number
	  address sequence | time sequence
	  left right       | (freed first) (freed second)
	  old freed first
	  new freed second
	  	1. 	Create stream file and Allocate to it the whole disc space	  
		2.	Freeing done twice: changing and not changing hash table (+200)
			2.1.	Separate chunks[400, 401]
			2.2.	Contacting chunks left[398, 399]  and right[402, 403]
			2.3.	Singles,
			2.3.A.	Separate | 395
			2.3.B.	Sold(395)+Snew(396) | 396 (395 exists)
			2.3.C.	Snew(394) + Cold([395, 396]) | 394 ([395, 396] exists)
			2.3.K.	Cold([394,396])+Snew(397)+Cold([398, 403]) | [398, 403], 397, ([394,396] exists)
			2.3.D.	Cold([394-403]) + Snew(404) | 404 ([394-403] exists)
			2.3.E.	Sold(390) + Cnew(391, 392) | 390, [391, 392]
			2.3.F.	Cnew([386,387]) + Sold(388) | 388, [386,387]
			2.3.H.	Sold(380)+Cnew([381, 382])+Sold(383) | 380, 383, [381, 382]
			2.3.I.	Cold([380,383])+Cnew([384, 385])+Cold([386, 388]) | [380,383], [384, 385] ([386, 388] exists)
			2.3.J.	Sold(376)+Snew(377)+Sold(378) | 376, 378, 377
			2.3.K.	Cold([376-378])+Snew(379)+Cold([380-388]) |  379, ([376-378], [380-388] exists)
			2.3.L.	Sold(374) + Snew(375) + Cold([376-388]) | 374, 375 ([376-388] exists)
			2.3.M.	Cold([367, 368]) + Snew(369) +Sold(370) | [367, 368], 369, 370


			Total used clusters: 367-370 374-388 390-392 394-403
		3.	Allocation (2 clusters and 1 clusters)
			3.1.	The whole chunk(4 clusters, check start from 367)
			3.2.	Rest - chunk (2 cluster, check start 374)
			3.3.	Rest - single (2 cluster, check start 375)
		4. Other file allocation	
			4.1.  Open new file
			4.2.  Allocate 2 clusters in  a loop
		5. Check XTVFS_E_NOSPC error in case when no space left
		6. Check that in no free space situation the free list consists only of HEAD(0) and TAIL(1)
  always returns 1
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status;
	CLUSTERTYPE  clno;
	XI64		xnumbytes;
	LBA 		start_lba;
	char		disk_file_name[20], file_name1[20], file_name2[20];
/*	CLUSTERTYPE cluster_number_array[] = {
			249, 251, 299,
			348,
			449, 451, 498,
			500, 502,
			602, 698, 700,
			750, 752, 754, 756};
*/
	LPARTITION *plpart;
	int ppartno = GetCurrentPpartno();
	
//1. 	Create stream file and Allocate to it the whole disc space
	sprintf(disk_file_name, "%s\\%s",GetCurrentDriveLetter(),"TEST.STR");
	sprintf(file_name1, "%s\\%s",GetCurrentDriveLetter(),"TEST2.STR");
	sprintf(file_name2, "%s\\%s",GetCurrentDriveLetter(),"TEST1.STR");
    AllocateWholeDisc( disk_file_name, &s_handle, &xnumbytes);
	
//	2.	Freeing
//		Later every even call should not change hash table
//		2.1.	Separate chunks[400, 401]
	FreeCheckPage0( 400, 401);
//		2.2.	Contacting chunks left[398, 399]
	FreeCheckPage0( 398, 399);
//				and right[402, 403]
	FreeCheckPage0(402, 403);
//		2.3.	Singles 
//		2.3.A.	Separate 250
	FreeCheckPage0( 395, 395);
//		2.3.B.	Sold(395)+Snew(396) | 396 (395 exists)
	FreeCheckPage0( 396, 396);
//		2.3.C.	Snew(394) + Cold([395, 396]) | 394 ([395, 396] exists)
	FreeCheckPage0( 394, 394);
//		2.3.K.	Cold([394,396])+Snew(397)+Cold([398, 403]) | , 397, ([398, 403],[394,396] exists)
	FreeCheckPage0( 397, 397);
//		2.3.D.	Cold([394-403]) + Snew(404) | 404 ([394-403] exists)
	FreeCheckPage0( 404, 404);
//		2.3.E.	Sold(390) + Cnew(391, 392) | 390, [391, 392]
	FreeCheckPage0( 390, 390);
	FreeCheckPage0( 391, 392);
//		2.3.F.	Cnew([386,387]) + Sold(388) | 388, [386,387]
	FreeCheckPage0( 388, 388);
	FreeCheckPage0( 386,387);
//	2.3.H.	Sold(380)+Cnew([381, 382])+Sold(383) | 380, 383, [381, 382]
	FreeCheckPage0( 380, 380);
	FreeCheckPage0( 383, 383);
	FreeCheckPage0( 381, 382);
//	2.3.I.	Cold([380,383])+Cnew([384, 385])+Cold([386, 388]) |  [384, 385] ([380,383], [386, 388] exists)
	FreeCheckPage0( 384, 385);
//	2.3.J.	Sold(376)+Snew(377)+Sold(378) | 376, 378, 377
	FreeCheckPage0( 376, 376);
	FreeCheckPage0( 378, 378);
	FreeCheckPage0( 377, 377);
//	2.3.K.	Cold([376-378])+Snew(379)+Cold([380-388]) |  379, ([376-378], [380-388] exists)
	FreeCheckPage0( 379, 379);
//	2.3.L.	Sold(374) + Snew(375) + Cold([376-388]) | 374, 375 ([376-388] exists)
	FreeCheckPage0( 374, 374);
	FreeCheckPage0( 375, 375);
//	2.3.M.	Cold([367, 368]) + Snew(369) +Sold(370) | [367, 368], 370, 369
	FreeCheckPage0( 367, 368);
	FreeCheckPage0( 370, 370);
	FreeCheckPage0( 369, 369);

	XTVFS_Close(s_handle);

	CheckFreeChunksOrder();
	status = XFS_Open (file_name1, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &s_handle);
//	3.	Allocation (2 clusters and 1 clusters)
//		3.1.	The whole chunk(4 clusters, check start from 367)
	AllocateComparingClusterWithFile(s_handle, 4, 367);
//		3.2.	Rest - chunk (2 clusters, check start 374)
	AllocateComparingClusterWithFile(s_handle, 2, 374);
//		3.3.	Rest - single (2 clusters, check start 376)
	AllocateComparingClusterWithFile(s_handle, 2, 376);
	XTVFS_Close(s_handle);
//	4. Other file allocation	
//		4.1.  Open new file
	status = XFS_Open (file_name2, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &s_handle);
//		4.2.  Allocate rest free clusters sequence of 2 clusters checking
    AllocateSequinceComparingClusterWithFile(378, 388);
	AllocateComparingClusterWithFile(s_handle, 3, 390);
    AllocateSequinceComparingClusterWithFile(394, 403);

    AllocateSequinceComparingClusterWithFile(867, 870);
    AllocateSequinceComparingClusterWithFile(874, 888);
	AllocateComparingClusterWithFile(s_handle, 3, 890);
    AllocateSequinceComparingClusterWithFile(894, 903);

//		5. Check XTVFS_E_NOSPC error in case when no space left
	status = XTVFS_GetFreeContiguousBlocks( s_handle, &xnumbytes, &start_lba, 0);
	XDEBUG_ASSERT(status == XTVFS_E_NOSPC);

	XTVFS_Close(s_handle);

	plpart = pc_prtno2prt(ppartno, STREAM_PARTITION, 0);
	CheckHashTableSlotValue(LPART_TO_PPART_NUMBER(plpart), 0, 0);

//	6. Check that in no free space situation the free list consists only of HEAD(0) and TAIL(1)
	pc_faxx(plpart, HEAD, &clno);
	XDEBUG_ASSERT(ClusterValue(clno) == TAIL);
	pc_faxx(plpart, TAIL, &clno);
	XDEBUG_ASSERT(ClusterValue(clno) == HEAD);
	
	XTVFS_Delete(disk_file_name);
	XTVFS_Delete(file_name2);
	XTVFS_Delete(file_name1);	
	WaitAceleratedDeletionTask();
	return 1;
}



