/*
 * FreeSpaceSortAux.c
 *
 *  Created on: Feb 1, 2012
 *      Author: szak
 */

/*****************************************************************************\
  \Include files
\*****************************************************************************/
#include <string.h>
/* project include files */
#include "xtvdisk.h"
#include "xtvfstask.h"
#include "FreeSpaceSortAux.h"
#include "TestXtvfs.h"

extern XTVFSSTATUS GetFreeListHashTableSlotValue(int ppartno, int pageNumber, unsigned long *pminFreeCluster);

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define CLUSTER_MASK_SIZE (1024*8)
#if defined(XTVSER_CONFIG_INTERNAL_DRIVE_DEVICE_NAME) && defined(MOR_TEST)
	char        	DeviceName1[] = "/dev/sda";
	char        	DeviceName2[] = "/dev/sdb";
#else
	char        	DeviceName1[] = "/dev/hda";
	char        	DeviceName2[] = "/dev/hdb";
#endif

/*****************************************************************************\
  \Variables
\*****************************************************************************/
/*
 allocated/free cluster mask byte maps: for the beginning (the first index = 0)
	and end (the first index = 1) of the disc space. In this case use
 ...Mask[1][s_DiscSizeClusters - clno]
 all allocation in the test should be done only in those areas
  */
//disc space mask (updated on recycling of GCed regions and used for the recycling check)
static unsigned char s_ClusterMask[2][CLUSTER_MASK_SIZE],
//File clusters mask, used for total GC regions calculation and is not updated on recycling of GCed regions
					s_FileMask[2][CLUSTER_MASK_SIZE];
static CLUSTERTYPE 	s_DiscSizeClusters; //The disc size in clusters
static XI64        	s_DiskFreeSpace;
static CLUSTERTYPE 	s_MinCluster[4];
static char 		*s_currentDriveLetter = NULL;
static char		  	*s_InternalDriveLetter = "A:";
static char		  	*s_ExternalDriveLetter = "B:";

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

int GetClusterMaskSize(void)
{
	return CLUSTER_MASK_SIZE;
}
CLUSTERTYPE GetDiscSizeClusters(void)
{
	return s_DiscSizeClusters;
}

// find the FAT number of cluster sitting on requested FAT page with requested offset
CLUSTERTYPE FatClusterNumber(unsigned long page, int offset)
{
	return AbsoluteClusterNumber(page, offset) + 2;
}


// find the number of cluster sitting on requested FAT page with requested offset
 CLUSTERTYPE AbsoluteClusterNumber(unsigned long page, int offset)
 {
	CLUSTERTYPE absolute_cluster_number = offset;
	if(page > 0){
		absolute_cluster_number += (FAT_ELEMENTS_IN_PAGE * page - 2UL); // on the first page only 1022 real clusters
	} else {
		XDEBUG_ASSERT(absolute_cluster_number <= 1021);
	}
	return absolute_cluster_number;
}

 //Translate cluster count to bytes count
 void Cluster2bytes(
 		CLUSTERTYPE clusterCount, 	// in
 		XI64* pbytesCount			//out
 		)
 {
	XSECTOR xsec_tmp;

	/* max cluster val is 2^28.
	 * When multiplying by 3008, need more than 32 bits, so use xsector var*/
	xsec_tmp = (XSECTOR)(clusterCount) * 3008;
	XI64SetXsector(pbytesCount, xsec_tmp);
 	XI64ShiftL(pbytesCount, pbytesCount,9);
 }

 static void ClusterMaskIndexSeparate(CLUSTERTYPE clno, int* pbspace_end, int* pindex)
 /*!<
   \Description:determine s_ClusterMask and s_FileMask indexes for given clno
   \Parameters:
 	  \- clno : in :  cluster number
 	  \- pbend: out : the first array index: 0 for beginning, 1 for end
 	  \- pindex: out : the second array index
 \*---------------------------------------------------------------------------*/
 {
 	if(clno < CLUSTER_MASK_SIZE){	//FAT beginning
 		*pbspace_end = 0;
 		*pindex = clno;
 	} else {
 		*pbspace_end = 1;
 		*pindex = s_DiscSizeClusters - clno;
 		XDEBUG_ASSERT(*pindex < CLUSTER_MASK_SIZE);
 	}
 }

 // check if the file cluster clno is freed or not
 unsigned char FileMaskGet(CLUSTERTYPE clno)
 {
 	int bspace_end, separate_index;
 	ClusterMaskIndexSeparate(clno, &bspace_end, &separate_index);
 	return s_FileMask[bspace_end][separate_index];
 }

 // check if the cluster clno is free or allocated
 unsigned char ClusterMaskGet(CLUSTERTYPE clno)
 {
 	int bspace_end, separate_index;
 	ClusterMaskIndexSeparate(clno, &bspace_end, &separate_index);
 	return s_ClusterMask[bspace_end][separate_index];
 }

 // mark in FileMask free/allocated cluster
 void FileMaskSet(
 		CLUSTERTYPE 	clno, //in: cluster number
 		unsigned char 	val //in: ALLOCATED or FREE
 		)
 {
 	int bspace_end, separate_index;
 	ClusterMaskIndexSeparate(clno, &bspace_end, &separate_index);
 	s_FileMask[bspace_end][separate_index] = val;
 }


 // mark in ClusterMask free/allocated cluster
 void ClusterMaskSet(
 		CLUSTERTYPE		clno, //in: cluster number
 		unsigned char 	val, //in: ALLOCATED or FREE
 		int 			count //in: clusters count to free or allocate
 		)
 {
 	int bspace_end, region_start, region_end;
 	ClusterMaskIndexSeparate(clno, &bspace_end, &region_start);
 	region_end = region_start + count;
 	for(; region_start < region_end; region_start++){
 		s_ClusterMask[bspace_end][region_start] = val;
 	}
 }

 // Calculate Total GC region and set FileMask and ClusterMask by current GC region
 // Use: We are going to GC current region. To do it we need total region
 void CalculateTotalGcRegion(
 		CLUSTERTYPE *pstartCluster, 	// in: the first cluster of current GC region
 										// out:the first cluster of total GC region
 		CLUSTERTYPE *pendCluster		// in: the last cluster of current GC region
 										// out:the last cluster of total GC region
 		)
 {
 	CLUSTERTYPE cluster, min, max;
 	// set ClusterMask according to current GC region
 	for(cluster = *pstartCluster; cluster <= *pendCluster; cluster++){
 		XDEBUG_ASSERT(FileMaskGet(cluster) == ALLOCATED);
 		FileMaskSet(cluster, FREE);
 		ClusterMaskSet(cluster, FREE, 1);
 	}
 	//calculate max boundaries for region where to search total GC region
 	if(*pstartCluster < CLUSTER_MASK_SIZE){	//we are at the beginning of the FAT
 		min = 1; max = CLUSTER_MASK_SIZE;
 	} else {								//we are at the end of the FAT
 		max = s_DiscSizeClusters + 1;
 		min = max - CLUSTER_MASK_SIZE;
 		XDEBUG_ASSERT(*pstartCluster >= min);
 	}
 	//extend *pstartCluster current to total by decreasing and checking it
 	for(; *pstartCluster > min; (*pstartCluster)--){
 		if(FileMaskGet(*pstartCluster - 1) == ALLOCATED){
 			break;
 		}
 	}
 	//extend *pendCluster current to total by increasing and checking it
 	for(; *pendCluster < max - 1; (*pendCluster)++){
 		if(FileMaskGet((*pendCluster) + 1) == ALLOCATED){
 			break;
 		}
 	}
 }

 void FreeSpaceSortAuxInit(void)
 {
		XTVFSSTATUS status;
		XTVFSSpaceInfo	disk_info;
		XI64		 	xdisc_size_sectors;
		XSECTOR		 	disc_size_sectors;

		memset(s_ClusterMask, ALLOCATED, sizeof(s_ClusterMask));
		memset(s_FileMask, ALLOCATED, sizeof(s_FileMask));
		status = XTVFS_DiskFreeSpace(s_currentDriveLetter, &disk_info);
		XI64ShiftR(&xdisc_size_sectors, &disk_info.diskfreespace, 9);
		/*intermediate value can be > 2^32, so use xsector*/
		XI64GetXsector(&xdisc_size_sectors, &disc_size_sectors);
		s_DiscSizeClusters = Sectors2NumberOfClusters(disc_size_sectors, CLUSTER_SIZE_SECTORS);
		s_DiskFreeSpace = disk_info.diskfreespace;
		s_MinCluster[0] = s_MinCluster[1]=s_MinCluster[2]=s_MinCluster[3] = 10250;

 }

 void FreeSpaceTestGet(XI64 *pfreeSpace)
 {
	 *pfreeSpace = s_DiskFreeSpace;
 }

 // file allocation with check
 // return first allocated cluster
 CLUSTERTYPE AllocateCheckingCluster(
 		xtvfsFile 	handle,				// in file handle
 		int 		clustersToAllocate,	// in :count of clusters To Allocate
 		CLUSTERTYPE clusterShouldBe		// in :the absolute number of the first allocated cluster
 		)
 {
 	XI64 xnumbytes, xnumbytes1;
 	LBA start_lba;
 	XTVFSSTATUS status;
 	CLUSTERTYPE clno;
 	LPARTITION *plpart;
 	XSECTOR xsec_tmp;
	int ppartno = 0;

	status = GetPpartNumberFromFileHandle(handle,&ppartno);
 	XDEBUG_ASSERT(status == XTVFS_SUCCEED);
 	/*cluster size in bytes = 3008 * 512 = 47 * (2^15)
 	 * use xsector because max_cluster = (2^28)*47 > 2^32*/
 	xsec_tmp = (XSECTOR)(clustersToAllocate) * 47;
 	XI64SetXsector(&xnumbytes, xsec_tmp);
	XI64ShiftL(&xnumbytes, &xnumbytes, 15);
	xnumbytes1 = xnumbytes;
 	status = XTVFS_GetFreeContiguousBlocks( handle, &xnumbytes, &start_lba, 0);
 	XDEBUG_ASSERT(status == XTVFS_SUCCEED);
	XDEBUG_ASSERT(XI64Equal(&xnumbytes, &xnumbytes1));
 	plpart = pc_prtno2prt(ppartno, STREAM_PARTITION, 0);
 	clno = pc_sec2cluster(plpart, start_lba);
 	XDEBUG_ASSERT(clno == clusterShouldBe);
 	return clno;
}

  // file allocation with check and set cluster mask. Differs from AllocateCheckingCluster by meaning
 // and value of the parameter clusterShouldBe. Here it is the cluster offset in the file,
 // so it is less then parameter in AllocateCheckingCluster(absolute cluster number) by 2
 void AllocateComparingClusterWithFile(
 		xtvfsFile	handle,				// in file handle
 		int 		clustersToAllocate,	// in :count of clusters To Allocate
 		CLUSTERTYPE clusterShouldBe		// in :the number of the first allocated file cluster
 		)
 {
	 	CLUSTERTYPE clno;
	 	clno = AllocateCheckingCluster(handle, clustersToAllocate, clusterShouldBe + 2);
		XDEBUG_ASSERT(ClusterMaskGet(clno - 2) == FREE);
		ClusterMaskSet(clno - 2, ALLOCATED, clustersToAllocate);
}

// Free range defined by start and end cluster numbers
void FreeClusterRange(
		xtvfsFile 	handle,
		CLUSTERTYPE *pstart, 	//in/out: in - current, out - total
		CLUSTERTYPE *pend 		//in/out: in - current, out - total
		)
{
 	XTVFSSTATUS status;
	XI64 curOffset, curNumbytes, totalOffset, totalNumbytes;
    //calculate current GC range
    Cluster2bytes(*pstart, &curOffset);
    Cluster2bytes(*pend - *pstart + 1, &curNumbytes);
    CalculateTotalGcRegion(pstart, pend);
    Cluster2bytes(*pstart, &totalOffset);
    Cluster2bytes(*pend - *pstart + 1, &totalNumbytes);

    status = XTVFS_FreeRange(handle, &curOffset, &curNumbytes, &totalOffset, &totalNumbytes);
    XDEBUG_ASSERT(status == XTVFS_SUCCEED);
}

// GC region and check the hash table
// calling test does number of GCs, which could change the hash table
 void FreeCheck(
		 xtvfsFile	handle,
		int			pageStart,		//the page of the first cluster to free
		CLUSTERTYPE clusterStart, 	// the offset on page  of the first cluster to free
		int 		pageEnd,		//the page of the last cluster to free
		CLUSTERTYPE clusterEnd		//the offset on page  of the last cluster to free
		)
 {
 	CLUSTERTYPE start, end;
	int			ppartno;

 	start 	= AbsoluteClusterNumber(pageStart, clusterStart);
 	end 	= AbsoluteClusterNumber(pageEnd, clusterEnd);
    FreeClusterRange(handle, &start, &end);
 	if((s_MinCluster[pageStart] > start) && (end - start > 0)){
 		s_MinCluster[pageStart] = start + 2;
 	}

 	WaitAceleratedDeletionTask();

	GetPpartNumberFromFileHandle(handle,&ppartno);

	CheckHashTableSlotValue(ppartno,pageStart, s_MinCluster[pageStart]);
 	if(pageEnd != pageStart){
 		s_MinCluster[pageEnd] = 0;	// correct only for test conditions
 		CheckHashTableSlotValue(ppartno, pageEnd, s_MinCluster[pageEnd]);
	}
 }

 // check that value on page pageNumber is valueShouldBe
 CLUSTERTYPE CheckHashTableSlotValue(int ppartno, int pageNumber, int valueShouldBe)
 {
 	CLUSTERTYPE min_free_cluster;
 	GetFreeListHashTableSlotValue(ppartno, pageNumber, &min_free_cluster);
 	XDEBUG_ASSERT(valueShouldBe == min_free_cluster);
 	return min_free_cluster;
 }

//check that Hash Table Slot value on page pageNumber corresponds to given file cluster number 
 CLUSTERTYPE CompareHashTableSlotValueWithFile(int ppartno, int pageNumber, int valueShouldBe)
 {
 	//real clusters numbers in FAT starts from 2, so offset 2
 	return CheckHashTableSlotValue(ppartno, pageNumber, valueShouldBe + 2);
 }
 void WaitAceleratedDeletionTask(void)
 {
     while(BackgroundFreeChainIsBuisy()){
         XTVFS_TASK_AccelerateDeletionTask();
     }
 }

 // Init test suite, create stream file and Allocate to it the whole disc space
 // The file should be deleted outside
 void AllocateWholeDisc(
 		 char* file_disk_name,	//in: The file name to use 
		 xtvfsFile	*phandle,	// out: opened file handle
		 XI64		*pxnumbytes	// out: disc size
		 )
 {
	 AllocatePartOfDisc(file_disk_name, 1, phandle, pxnumbytes);
 }

 // Init test suite, create stream file and Allocate to it part of the disc free space
 void AllocatePartOfDisc(
		 char*		fileName,		// in: stream file name
		 int		divisor,		// in:  which part of free space to allocate
		 xtvfsFile	*phandle,		// out: opened file handle
		 XI64		*pxnumbytes		// out: file size
		 )
 {
 	XTVFSSTATUS status;
 	LBA 		start_lba;
 	CLUSTERTYPE disc_size_clusters;
 	long 		high;
 	XI64		xnum_32k;
 	unsigned long num_32k, num_clusters;
     FreeSpaceSortAuxInit();
     WaitAceleratedDeletionTask();
     //	1. create stream file and Allocate to it the whole disc space
     status = XFS_Open (fileName, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_VFS,
 						0, phandle);
	 XDEBUG_ASSERT(status == XTVFS_SUCCEED);
	 FreeSpaceTestGet(pxnumbytes);
     if(divisor > 1){
    	 //be sure, that *pxnumbytes is multiple of cluster
    	 //num_clusters = *pxnumbytes / cluster_size
   		 XI64ShiftR(&xnum_32k, pxnumbytes, 15); //cluster size = 3008 * 512 = 47 * (2^15) = 47 * 32K
    	 XI64GetLong(&xnum_32k, &high, &num_32k);
    	 num_clusters = num_32k / 47;

    	 num_32k = (num_clusters / divisor) * 47;
    	 XI64SetLong(&xnum_32k, high, num_32k);
  		 XI64ShiftL(pxnumbytes, &xnum_32k, 15); //cluster size = 3008 * 512 = 47 * (2^15)
     }
     status = XTVFS_GetFreeContiguousBlocks(*phandle, pxnumbytes, &start_lba, 0);
     XDEBUG_ASSERT(status == XTVFS_SUCCEED);
     FreeSpaceCheck(0, 0);
     CheckFreeSpaceListVsFAT(s_currentDriveLetter);
 }

 //Check that Free space is sorted and is OK
 void CheckFreeChunksOrder(void)
 {
 	CheckFreeSpaceListVsFAT(s_currentDriveLetter);
 }

/* Set the static drive letter to used by free space tests */
 void SetCurrentDriveLetter(char* driveLetter)
 {
 	s_currentDriveLetter = driveLetter;
 }

const char* GetCurrentDriveLetter()
{
	return s_currentDriveLetter;
}

int GetCurrentPpartno(void)
{
	int ppartno;
	ppartno = FindLetterInPpartMap(s_currentDriveLetter[0]); 

	return ppartno;	
}

/* Function to use before specific free space test, for internal disk  */
void InternalDiskTestStart(void)
{
	SetCurrentDriveLetter(s_InternalDriveLetter);
}

/* Function to use before specific free space test, for external disk.
	The function bind and format the external disk*/
void ExternalDiskTestStart(void)
{
	XTVFSSTATUS status ; 

	SetCurrentDriveLetter(s_ExternalDriveLetter);
 	
	status = XTVFS_Bind(DeviceName2,DeviceName2,s_ExternalDriveLetter,-1); 
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 

	status = XTVFS_Format(s_ExternalDriveLetter);	
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 
}

/* Function to use after specific free space test, for external disk.
	The function unbind the external disk*/
void ExternalDiskTestEnd(void)
{
	XTVFSSTATUS status ; 

	status  = XTVFS_UnBind(s_ExternalDriveLetter);
	CU_ASSERT_FATAL(XTVFS_SUCCEED == status) ; 
}

