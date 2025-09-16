/*
 * FreeSort2x2x2.c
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
#include "inout.h"

extern void FreeSpaceCheck(int ppartno,int b_equal);
int FreeSort2x2x2Test(void);

#define HOW_MORE_THAN_PAGE_SIZE (6)
#define MORE_THAN_PAGE_SIZE  (FAT_ELEMENTS_IN_PAGE + HOW_MORE_THAN_PAGE_SIZE)
//	 the central (planned) hole size could be only 1 or 2 !!!
//	  Every case uses its own page(s), so not interfering with other cases.
//	  It could have more than 1 page.
//	  The number of page where we are going to do hole is s_page_number
static	unsigned long s_PageNumber = 0;
static	xtvfsFile	s_Handle;

//Check that allocated size is equal to FAT chain length
#undef FNAME_
#define FNAME_ "CheckAllocSize"
#undef FTIME_
#define FTIME_ CheckAllocSize_Time_
static void CheckAllocSize(void)
{
	XTVFSSTATUS 	status ; 
	int 			file_is_ok;
	long 			high;
	unsigned long	aloced_clusters, last_cluster, eof = 0;
	PC_FILE 		*pfile 		= pc_fd2file(s_Handle, 0);
	DROBJ 			*pobj 		= pfile->pobj;
	FINODE 			*pinode 	= pobj->finode;
	CLUSTERTYPE 	start_cluster = pc_finode_cluster(pobj->plpart, pinode);
	XI64			aloced_size = pinode->alloced_size;
	unsigned long 	FTIME_;
	int     		ppartno;

	XI64ShiftR(&aloced_size, &aloced_size, 9);
	XI64GetLong(&aloced_size, &high, &aloced_clusters);
	aloced_clusters /= 3008;
	//Check that FAT chain has not less than aloced_clusters - 1 clusters
	ppartno = pobj->plpart->phpart->ppart_number;
	/* Semaphore should be taken before access to FAT*/
	In(ppartno);
	file_is_ok = FatSkip(pobj->plpart, start_cluster, aloced_clusters, &last_cluster);
	Out(ppartno, FNAME_,  FTIME_);
	XDEBUG_ASSERT(file_is_ok == 0);
	
}

//Calculate Absolute byte Offset by page number and cluster number on page
static void AbsoluteOffset(
		unsigned long 	page,
		CLUSTERTYPE 	clusterNumberOnPage,
		XI64 			*poffset,
		CLUSTERTYPE 	*pabsoluteStartCluster
		)
{
	*pabsoluteStartCluster = AbsoluteClusterNumber(page, clusterNumberOnPage);
    Cluster2bytes(*pabsoluteStartCluster, poffset);
}

//GC wrapper, translating page/claster offset/count to byte offset/count and calling XTVFS_FreeRange
// return absolute start cluster of GC total region start
static CLUSTERTYPE GC2(
		CLUSTERTYPE 	startClusterOnPage, 		//in: start of current GC region, expressed in cluster offset on current page
		CLUSTERTYPE 	clustersCount, 				//in: current GC size in clusters
		unsigned long 	page,						//in: current GC page number
		CLUSTERTYPE 	totalStartClusterOnPage,	//in: start of total GC region, expressed in cluster offset on total page
		CLUSTERTYPE 	totalClustersCount,			//in: total GC size in clusters
		unsigned long 	totalPage					//in: total GC page number
		)
{
	XTVFSSTATUS status;
	XI64 curOffset, curNumbytes, totalOffset, totalNumbytes;
	CLUSTERTYPE absolute_start_cluster;
    AbsoluteOffset(page, startClusterOnPage, &curOffset, &absolute_start_cluster);
	Cluster2bytes(clustersCount, &curNumbytes);
    AbsoluteOffset(totalPage, totalStartClusterOnPage,  &totalOffset, &absolute_start_cluster);
	Cluster2bytes(totalClustersCount, &totalNumbytes);
	status = XTVFS_FreeRange(s_Handle, &curOffset, &curNumbytes, &totalOffset, &totalNumbytes);
	XDEBUG_ASSERT(status == XTVFS_SUCCEED);
	CheckAllocSize();
	return absolute_start_cluster;
}

// GC left neighbor with size more than page
// GC should be finished on the next page
static void FreeLeftOverPage(
		CLUSTERTYPE plannedHoleClusterOnPage, 	//in: the planned hole cluster on page number
		CLUSTERTYPE *leftNeighborStartClusterOnPage,	//out: the left neighbor start cluster on page number
		CLUSTERTYPE *leftNeighborClustersCount	//out: the left neighbor size
		)
{
	CLUSTERTYPE gc_start_cluster;
	// left neighbor has the same offset on page as the planned hole minus HOW_MORE_THAN_PAGE_SIZE
	// but the planned hole is on next page.
    gc_start_cluster = plannedHoleClusterOnPage - HOW_MORE_THAN_PAGE_SIZE;
    *leftNeighborStartClusterOnPage = gc_start_cluster;
    //it is separate hole, so current = total
    GC2(gc_start_cluster, MORE_THAN_PAGE_SIZE, s_PageNumber,
		gc_start_cluster, MORE_THAN_PAGE_SIZE, s_PageNumber);
    s_PageNumber++; // other holes will be on the next page
    *leftNeighborClustersCount = MORE_THAN_PAGE_SIZE;
}

// GC left neighbor with size less than page
// GC should be finished with cluster_on_page - 1 offset
static void FreeLeft(
		CLUSTERTYPE plannedHoleClusterOnPage,				//in: the planned hole relative cluster on page number
		int 		*pabsoluteHoleStartClusterNumber,	//out: minimal absolute cluster number on page
		CLUSTERTYPE *pleftNeighborClustersCount,		//out: the left neighbor size
		CLUSTERTYPE *pleftNeighborStartClusterOnPage	//out: the left neighbor relative start cluster on page number
		)
{
    int hole_start_cluster_on_page = 0;
    // we do hole from page start till cluster_on_page - 1
    //it is separate hole, so current = total
    *pabsoluteHoleStartClusterNumber = GC2(	hole_start_cluster_on_page, plannedHoleClusterOnPage, s_PageNumber,
    										hole_start_cluster_on_page, plannedHoleClusterOnPage, s_PageNumber);
    *pleftNeighborClustersCount = plannedHoleClusterOnPage;
    *pleftNeighborStartClusterOnPage = hole_start_cluster_on_page;
}
// Prepare and GC right neighbor(if necessary)
//change name and names of in/out parameters
static void PrepareRight(
		int b_chunk, int b_end_of_page,	//in: see FreeCheck1Case
		CLUSTERTYPE 	plannedHoleClusterOnPage,				//in: the planned hole relative cluster on page number
		unsigned long 	*prightNeighborPage,				//out: the right neighbor start page
		CLUSTERTYPE 	*prightNeighborClusterStart	//out: absolute right neighbor start cluster
		)
{
	CLUSTERTYPE planned_hole_size = b_chunk + 1;
	if(b_end_of_page){
		*prightNeighborPage = s_PageNumber + 1;
		*prightNeighborClusterStart = planned_hole_size - 1;
	} else {
		*prightNeighborPage = s_PageNumber;
		*prightNeighborClusterStart = plannedHoleClusterOnPage + planned_hole_size;
	}
}

/*---------------------------------------------------------------------------*/
static void FreeCheck1Case(		// all parameters are in and mean the goal we want to achieve
		int b_chunk,			//chunk(more than 1 cluster) or single
		int b_changeHash,		//change or not Hash table on doing planned hole
		int b_overPage,			//over the page or not
		int b_leftContact,		//has or not left neighbor
		int b_rightContact,		//has or not right neighbor
		int b_end_of_page		//current chunk starts on the page end
		)
/*
	   Implement case using garbage collection to free clusters.
	   On every step calculate:
	   min_cluster = (hash table value should be for current page - 2): to compare
	   	   	   	   	   with real hash table value
	   	!!!! comment why - 2 ??????
	   total_cluster_on_page, total_page: total GC parameters used for next GCs

	  1. if b_leftContact, GC region contacting the planned hole from the left
	  2. if b_rightContact, GC region contacting the planned hole from the right
	  3. GC one more non-contacting region from the right of the right neighbor
	  4. GC the planned hole
	  5.  check the XTVFS behavior.
\*---------------------------------------------------------------------------*/
{
	CLUSTERTYPE planned_hole_start_cluster_on_page, // first current freed cluster offset on current page
			cluster, planned_hole_size, one_more_start_cluster, one_more_cluster,
				total_cluster_on_page, 	total_clusters_count = 0,//total GC parameters
				right_neighbor_cluster_start, right_neighbor_size = 0;
	unsigned long 	total_page,	//total GC parameters
					right_neighbor_page;
	int min_cluster_to_be = -2; 		// (hash table value should be for current page) - 2
	int ppartno = -1;

	FreeSpaceSortAuxInit();
	WaitAceleratedDeletionTask();	
	ppartno = GetCurrentPpartno();
	total_page = s_PageNumber;
	planned_hole_start_cluster_on_page = b_end_of_page ? (FAT_ELEMENTS_IN_PAGE - 1) : 10;
	total_cluster_on_page = planned_hole_start_cluster_on_page;
	printf("\n prepare left, b_chunk=%d, b_changeHash=%d, b_overPage=%d, b_leftContact=%d, b_rightContact=%d",
		b_chunk, b_changeHash, b_overPage, b_leftContact, b_rightContact);

//	  1. if b_leftContact, GC region contacting the planned hole from the left
// 		GC should be finished with planned_hole_start_cluster_on_page - 1 offset
//		if b_overPage GC should be finished on the next page
	if(b_leftContact){
		if(b_changeHash && (!b_rightContact)) return; //impossible
		if(b_overPage){
			FreeLeftOverPage(planned_hole_start_cluster_on_page, &total_cluster_on_page, &total_clusters_count);
		} else {
			// we do hole from page start till planned_hole_start_cluster_on_page - 1
			FreeLeft(planned_hole_start_cluster_on_page, &min_cluster_to_be, &total_clusters_count, &total_cluster_on_page);
		}
	} else if(!b_changeHash){
		//do hole at the beginning of page, so nothing will change Hash table value for this page
		//it is separate hole, so current = total
		min_cluster_to_be = GC2(	0, 2, s_PageNumber,
							0, 2, s_PageNumber);
	}

//	  2. if b_rightContact, GC region contacting the planned hole from the right
	PrepareRight(b_chunk,  b_end_of_page, planned_hole_start_cluster_on_page,
			&right_neighbor_page, &right_neighbor_cluster_start);
	if(b_rightContact){
		right_neighbor_size = 2 + (MORE_THAN_PAGE_SIZE *b_overPage);
		cluster = GC2(right_neighbor_cluster_start, right_neighbor_size, right_neighbor_page,
						right_neighbor_cluster_start, right_neighbor_size, right_neighbor_page);
		total_clusters_count += right_neighbor_size;
	}

//	  3. GC one more non-contacting region from the right of the right neighbor
	one_more_start_cluster = right_neighbor_cluster_start + right_neighbor_size + 4;
	//it is separate hole, so current = total
	one_more_cluster = GC2(	one_more_start_cluster, 2, right_neighbor_page,
							one_more_start_cluster, 2, right_neighbor_page);
	if( (	(!b_rightContact) && 		// if there is right contact, one more could not influence
			(!b_end_of_page)			// one more on other page could not influence
		) &&
		((b_changeHash && (!b_leftContact) && (!b_chunk))  // left contact or planed chunk determine min_cluster_to_be
					||(b_leftContact && b_overPage )		// if them on the same page 
		)
	){
		min_cluster_to_be = one_more_cluster;
	}

//	  4. GC the planned (main) hole
	planned_hole_size = 1 + b_chunk;
	cluster = GC2(planned_hole_start_cluster_on_page, planned_hole_size, s_PageNumber,
			total_cluster_on_page, planned_hole_size + total_clusters_count, total_page);
	if((!b_leftContact) && 	//left contact determine min_cluster_to_be
		b_changeHash &&
		(b_chunk || b_rightContact)	//planed should have 2 clusters or right neighbor to determine min_cluster_to_be
	){
		min_cluster_to_be = cluster;
	}

	WaitAceleratedDeletionTask();

//	  5.  check the XTVFS behavior.
	CompareHashTableSlotValueWithFile(ppartno, s_PageNumber, min_cluster_to_be);
}
/**
 @brief   Delete some part of a file.  Check XTVFS behavior after to make sure Garbage
          collection system works correctly.  Mor/PC only.
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
/*---------------------------------------------------------------------------*/
int FreeSort2x2x2TestInternal(void)
{
	RUN_FREE_SPACE_TEST_INTERNAL(FreeSort2x2x2Test);
}
/**
 @brief   Delete some part of a file.  Check XTVFS behavior after to make sure Garbage
          collection system works correctly.  Mor only.
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
/*---------------------------------------------------------------------------*/
/*
	The external version of the test should run on MOR only since it require lot of space and 
	emulation in file disk is not enough. (remember that even in real disk configuration the 
	second disk is a file disk).
*/
int FreeSort2x2x2TestExternal(void)
{
	int res;
	RUN_FREE_SPACE_TEST_EXTERNAL(FreeSort2x2x2Test);
	return res;
}

/*---------------------------------------------------------------------------*/
int FreeSort2x2x2Test(void)
	/*!<
	  \Pre: disc is empty
	  \Description: Checks Free Space Chunks Sort  functionality. User space only.
	  Checks behavior in permutations of next possibilities
	  Freeing 2: single or chunk x 2: change or not Hash table  x 2 over the page
	  	  	  x2 x2 : has or not left and right neighbor.
	  \Ideal Implementation.
	  1. Allocate the file on all disc free space
	  2. Loop on all permutations
	  2.1 Generate permutation
	  2.2. Implement case using garbage collection to free clusters
	  2.3  check the XTVFS behavior.

	  Because the disc is empty at the beginning, freed cluster offset in file is
	  equal to cluster number on disc - 2.
	  The disc FAT is divided on pages, each page has FAT_ELEMENTS_IN_PAGE = 1024 clusters
	  Every case uses its own free space page(s), so not interfering with other cases.
	  It's number for current page is s_PageNumber
	  \Real Implementation.
	  Problem. The test uses a lot of the disc space. The disc size in the Standard
	   	   	   configuration is not sufficient. More. We don't want the file take
	   	   	   the whole disc space.
	  Solution. We divide the test on 4 parts. At the beginning of the part
	   	   	    the file is written (not using the whole disk)
	   	   	   and at the end of the part it is closed and deleted.
  \Returns: always 1
  \Pre: The disc is empty.
  Note: This test should not run on PC as external disk test since we reduced the second disk file size
           in the configuration file to ~20G which left 13,344 clusters for stream partition and this test need 
           larger disk (65,536 clusters for stream partition).
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS status;
	XI64		xnumbytes;
	unsigned long max_cases_count,
					max_pages_count, max_clusters_count;
	LBA 		start_lba;
	int 		case_number = 0,
				b_chunk, 			//chunk(more than 1 cluster) or single
				b_change_hash, 		//change or not Hash table
				b_over_page, 		//over the page or not
				b_left_contact, 	//has or not left neighbor
				b_end_of_page,		//current chunk starts on the page end
				b_right_contact;	//has or not right neighbor
	char		file_name[20];	
	xtvfsFile	handle;

	WaitAceleratedDeletionTask();
	max_cases_count = 1 << 6;
	max_pages_count = max_cases_count;
	max_clusters_count = max_pages_count * FAT_ELEMENTS_IN_PAGE;
	XI64SetLong(&xnumbytes, 0, max_clusters_count * 3008);
	XI64ShiftL(&xnumbytes, &xnumbytes, 9);
	FreeSpaceCheck(0, 0);
	CheckFreeSpaceListVsFAT(GetCurrentDriveLetter());
	sprintf(file_name, "%s\\%s",GetCurrentDriveLetter(),"TEST.STR");
//	  Free & check x2: single or chunk x 2: change or not Hash table  x 2: over the page or not.
//  	  		x2 x2 : has or not left and right neighbor x2 :current chunk starts on the page end.
	for (b_chunk = 0; b_chunk < 2; b_chunk++){
		for (b_change_hash = 0; b_change_hash < 2; b_change_hash++){
			WaitAceleratedDeletionTask();
			//	1. create stream file and Allocate to it the necessary disc space
			status = XFS_Open (file_name, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
						0, &handle);			
			CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 
			status = XTVFS_GetFreeContiguousBlocks( handle, &xnumbytes, &start_lba, 0);
			XDEBUG_ASSERT(status == XTVFS_SUCCEED);
			s_PageNumber = 0;
			for (b_over_page = 0; b_over_page < 2; b_over_page++){
				for (b_left_contact = 0; b_left_contact < 2; b_left_contact++){
					for (b_right_contact = 0; b_right_contact < 2; b_right_contact++){
						for (b_end_of_page = 0; b_end_of_page < 2; b_end_of_page++){
							printf("\n case_number = %d", case_number);
							FreeCheck1Case(b_chunk, b_change_hash, b_over_page,
								b_left_contact, b_right_contact, b_end_of_page);
							s_PageNumber += 1 +  b_end_of_page + b_over_page * (b_left_contact + b_right_contact + b_end_of_page);
							case_number++;
						}
					}
				}

			}
			XTVFS_Close(handle);
			CheckFreeChunksOrder();
			XTVFS_Delete(file_name);
		}
	}
	WaitAceleratedDeletionTask();
	return 1;
}
