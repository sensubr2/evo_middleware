/*
 * File: FreeSpaceSort.c
 *
 *  
 */

 
/* project include files */
#include "TestXtvfs.h"
#include "test_auxiliaries.h"
#include "xtvfsapi.h"
#include "xtvdisk.h"
#include "FreeSpaceSortAux.h"

extern void FreeSpaceCheck(int ppartno,int b_equal);
int FreeSpaceSortTest(void);

#define MAX_ALLOCATE_CHECKING_LBA_CALLS 4

// GC parameters: in place of absolute cluster number use (page, cluster offset on page) pair
// to determine GC you need 2 pairs: GC start and end
//the first index determine is it start(0) / end(1)
//the second index determine is it page(0) / cluster(1)
//page_start[0][0];cluster_start [0][1];page_end[1][0];cluster_end [1][1];
enum {
	GC_PARAM_START 	= 0,
	GC_PARAM_END	= 1
};
enum {
	GC_PARAM_CLUSTER = 0,
	GC_PARAM_PAGE = 1
};
typedef int GC_PAGE_PARAM[2][2];

static int s_FreeClustersCount;
	
//calculate size of free chunk started from absoluteClusterNumber
//(it could be 0, if the current cluster is not free).
static int GetFreeChunkSize(
		int absoluteClusterNumber,	// in: free chunk start cluster
		int maxClustersCount		// in: upper boundary for chunk size
		)
{
	int 					free_chunk_size;
	ALLOCATION_MASK_TYPE 	cluster_state;

    cluster_state = ClusterMaskGet(absoluteClusterNumber);
    for(free_chunk_size = 0;(cluster_state == FREE) && (free_chunk_size < maxClustersCount);free_chunk_size++){
        cluster_state = ClusterMaskGet(absoluteClusterNumber + free_chunk_size + 1);
    }
    return free_chunk_size;
}

// Allocate clustersCount clusters, checking that they agree to ClusterMask.
// It is assumed that free clusters could be only at the first or last
// cluster_mask_size disc space clusters
static void AllocateCheckingLba(
		int clustersCount,	// if > 0 - count of clusters to allocate. if = 0 - allocate all free space.
		int blastCall		// 1 if it is the last call to the function.
		)
{
	XTVFSSTATUS status;
	int b_space_end, //0 - scan beginning of the disc space, 1 - end
		free_chunk_size, absolute_cluster_number,
		relative_free_chunk_start,
		cluster_number_of_scan_start; //cluster number of scan start
	xtvfsFile handle;
	int clusters_count = clustersCount ? clustersCount : s_FreeClustersCount;
	int cluster_mask_size = GetClusterMaskSize();
	static char s_file_name[] = "TEST0.STR";
	char file_name[20];
	s_FreeClustersCount-=clusters_count;

	s_file_name[4]++;
	sprintf(file_name, "%s\\%s",GetCurrentDriveLetter(),s_file_name);
	status = XFS_Open (file_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &handle);
	// scan the beginning of the disc space and after that - the end
	cluster_number_of_scan_start = 0;
	for(b_space_end = 0; b_space_end < 2; b_space_end++){
		// loop in the disc space beginning(b_space_end = 0) or end(b_space_end = 1)
		for(relative_free_chunk_start = 0;
			(relative_free_chunk_start < cluster_mask_size) && (clusters_count > 0);
			relative_free_chunk_start++){
				//loop on free chunks (including of size 0 and 1)
				absolute_cluster_number = relative_free_chunk_start + cluster_number_of_scan_start;
				free_chunk_size = GetFreeChunkSize(absolute_cluster_number, clusters_count); // free_chunk_size <= clusters_count
				if(free_chunk_size){
					AllocateComparingClusterWithFile(handle, free_chunk_size, absolute_cluster_number);
					relative_free_chunk_start += free_chunk_size;
					clusters_count -= free_chunk_size;
				}
				//here we know that relative_free_chunk_start cluster is not free or clusters_count == 0
		}
		// prepare to scan the end of the disc space
		cluster_number_of_scan_start = (GetDiscSizeClusters() - cluster_mask_size + 1);
	}
	//delay the file closing till the last function call.
	//than on deletion they will be moved to cemetery, holding theirs clusters
	//on the last call close the files, freeing all clusters.
	XTVFS_Close(handle);
	if(blastCall){
		for( ;s_file_name[4] > '0'; s_file_name[4]--){
			sprintf(file_name, "%s\\%s",GetCurrentDriveLetter(),s_file_name);
			XTVFS_Delete(file_name); // delete without closing to delay free to process end
		};
	}
}

/* add free space via garbage collection */
static void GC(
		xtvfsFile 	handle, //  handle of file spanning all FAT
		GC_PAGE_PARAM 		*pgcParam, // Gc1Page parameters
		int 		b_fromEnd	  // if 0 - starting from the FAT (file) start; if 1 - starting from the FAT (file) end
		)
{
	CLUSTERTYPE start_cluster, end_cluster, cluster;
	int relative_start 	= (*pgcParam)[GC_PARAM_START][GC_PARAM_CLUSTER];
	int page_start		= (*pgcParam)[GC_PARAM_START][GC_PARAM_PAGE];
	int relative_end 	= (*pgcParam)[GC_PARAM_END][GC_PARAM_CLUSTER];
	int page_end 		= (*pgcParam)[GC_PARAM_END][GC_PARAM_PAGE];

	printf("page_start = %d, relative_start = %d, page_end = %d, relative_end = %d \n", page_start, relative_start, page_end, relative_end);

	start_cluster 	= AbsoluteClusterNumber(page_start, relative_start);
	end_cluster 	= AbsoluteClusterNumber(page_end,  relative_end);
	if(b_fromEnd){
		cluster			= start_cluster;
		start_cluster 	= GetDiscSizeClusters() - 1 - end_cluster;
		end_cluster 	= GetDiscSizeClusters() - 1 - cluster;
	}
	s_FreeClustersCount += end_cluster - start_cluster + 1;
    FreeClusterRange(handle, &start_cluster, &end_cluster);
}

/* add free space via garbage collection on one FAT page */
static void Gc1Page(xtvfsFile handle, int page, int start, int end, int b_fromEnd)
{
	GC_PAGE_PARAM param;
	param[GC_PARAM_START][GC_PARAM_CLUSTER] = start ;
	param[GC_PARAM_START][GC_PARAM_PAGE] = page;
	param[GC_PARAM_END][GC_PARAM_CLUSTER] = end ;
	param[GC_PARAM_END][GC_PARAM_PAGE] = page;
	GC(handle, &param, b_fromEnd);
}

static void WaitAndCheck()
{
    WaitAceleratedDeletionTask();
    FreeSpaceCheck(0, 0);
    CheckFreeChunksOrder();
}
/**
 @brief   Checks Free Space Chunks Sort functionality. Assumes an empty disk to start
  		  with.  for Mor/PC only.
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
/*---------------------------------------------------------------------------*/
int FreeSpaceSortTestInternal(void)
{
	RUN_FREE_SPACE_TEST_INTERNAL(FreeSpaceSortTest);
}
/**
 @brief   Checks Free Space Chunks Sort functionality.   Assumes an empty disk to start
  		  with.  for Mor/PC only.
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
/*---------------------------------------------------------------------------*/
int FreeSpaceSortTestExternal(void)
{
	int res;
	RUN_FREE_SPACE_TEST_EXTERNAL(FreeSpaceSortTest);
	return res;
}

/*---------------------------------------------------------------------------*/
int FreeSpaceSortTest(void)
/*!<
  \Description: Checks Free Space Chunks Sort  functionality. User space only
  1. create stream file and Allocate to it the whole disc space
  2. check on the beginning and end of the disc space
  for(page = 0; page < 3; page++)
  2.1 GC separated cluster groups on page + [15-19], [3-5], (start/end of free space)[0,1], [8-11], Check s_FreeListIndex after each GC
  2.2 Symmetric near EOFree space
  2.3 check free chunks order.
  2.4.Check hash table
  3.Continue allocation of file for 1st page, checking LBA.
  4. On second page GC contacting from left:[2], 6, right[12,14], Check s_FreeListIndex after each GC 
  5. GC 2 pages: [(1000, p3), (2, P4)], 2 contacting pages more: [(3, P4), (2, P5)]
  6. GC connecting 2 free regions on 2 pages:[(1000, P6), (1001,P6)], (2, P7), [(1002, P6), (1,P7)]
  7.Check hash table
  8.Allocate and check LBA
 \Returns: always 1
  \Pre: The disc is empty.
\*---------------------------------------------------------------------------*/
{
	xtvfsFile	handle;
	int			ppartno = -1;
	CLUSTERTYPE should_be,	clno, should_not_be;
	XI64		xnumbytes;
	int         page, i, clusters_on_page0 = 0,
				gc_array[][2] = {{15, 19}, {3, 5}, {0, 1}, {8,11}},
				gc_array1[][2] = {{12, 14}, {6,6}, {2, 2}};
	GC_PAGE_PARAM		gc_array2[] = {{{1002,6}, {1, 7}}, {{3, 4}, {2,5}},
					{{2,7}, {2,7}}, {{1000, 6}, {1001, 6}}, {{1000, 3}, {2,4}}};
	char		disk_file_name[20];
	s_FreeClustersCount = 0;
	
//	1. create stream file and Allocate to it the whole disc space
	sprintf(disk_file_name, "%s\\%s",GetCurrentDriveLetter(),"TEST.STR");
    AllocateWholeDisc(disk_file_name, &handle, &xnumbytes);
	ppartno = GetCurrentPpartno();

	//  2. check on the beginning and end of the disc space
	for(page = 0; page < 3; page++ ){
		for(i = 0; i < sizeof(gc_array)/(2 * sizeof(int)); i++){
			//  2.1 GC separated cluster groups page + [15-19], [3-5], (start/end of free space)[0,1], [8-11], Check s_FreeListIndex after each GC
			Gc1Page(handle, page, gc_array[i][GC_PARAM_START], gc_array[i][GC_PARAM_END], 0);
			//  2.2 Symmetric near EOFree space
			Gc1Page(handle, page, gc_array[i][GC_PARAM_START], gc_array[i][GC_PARAM_END], 1);
			if(page == 0){
				clusters_on_page0 += gc_array[i][GC_PARAM_END] - gc_array[i][GC_PARAM_START] + 1;
			}
		}
	}
	WaitAndCheck();
	
	//	2.4.Check hash table
	for(page = 0; page < 3; page++ ){
		should_be = FatClusterNumber(page, 0);
		CheckHashTableSlotValue(ppartno, page, should_be);
	}
	//3.Continue allocation of file for 1 page, checking LBA.
	AllocateCheckingLba(clusters_on_page0, 0);
	//4. On second page GC [2], 6, [13,14], Check s_FreeListIndex after each GC 
	page = 1;
	FreeSpaceCheck(0, 0);
	CheckFreeChunksOrder();
	for(i = 0; i < sizeof(gc_array1)/(2 * sizeof(int)); i++){
		Gc1Page(handle, page, gc_array1[i][GC_PARAM_START], gc_array1[i][GC_PARAM_END], 0);
		WaitAndCheck();
	}
	//	4.1 Check hash table
	should_be = FatClusterNumber(page, 0);
	CheckHashTableSlotValue(ppartno, page, should_be);
	
	//  5. GC [(1000, p3), (2, P4)], [(3, P4), (2, P5)]
	//  6. GC [(1000, P6), (1001,P6)], (2, P7), [(1002, P6), (1,P7)]
	for(i = 0; i < sizeof(gc_array2)/(4 * sizeof(int)); i++){
		GC(handle, &gc_array2[i], 0);
		WaitAndCheck();
	}
	//	7.Check hash table
	
	for(page = 3; page < 8; page++ ){
		should_not_be = should_be = 99999999;
		for(i = 0; i < sizeof(gc_array2)/(4 * sizeof(int)); i++){
			if((gc_array2[i][GC_PARAM_START][GC_PARAM_PAGE] == page) &&
				(	(gc_array2[i][GC_PARAM_END][GC_PARAM_PAGE] > page) ||
					(gc_array2[i][GC_PARAM_END][GC_PARAM_CLUSTER] >
						gc_array2[i][GC_PARAM_START][GC_PARAM_CLUSTER])	)
			){
				clno = FatClusterNumber(page, gc_array2[i][GC_PARAM_START][GC_PARAM_CLUSTER]); 
				if(should_be > clno){
					should_be = clno;
				} 
			}
			if(gc_array2[i][GC_PARAM_END][GC_PARAM_PAGE] == page){
				should_not_be = FatClusterNumber(page, gc_array2[i][GC_PARAM_END][GC_PARAM_CLUSTER] + 1);
			}
		}
		if ((should_be == 99999999) || (should_be == should_not_be)){
			should_be = 0;
		}
		CheckHashTableSlotValue(ppartno, page, should_be);
	}
			
	//  8.Allocate and check LBA
	AllocateCheckingLba(0, 1);
	XTVFS_Close(handle);
	CheckFreeChunksOrder();
	XTVFS_Delete(disk_file_name);
	WaitAndCheck();
	return 1;
}

