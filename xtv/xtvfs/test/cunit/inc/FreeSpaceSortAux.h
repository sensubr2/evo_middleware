/*
 * FreeSpaceSortAux.h
 *
 *  Created on: Feb 1, 2012
 *      Author: szak
 */

#ifndef FREESPACESORTAUX_H_
#define FREESPACESORTAUX_H_

#define CLUSTER_SIZE_SECTORS 3008
#ifndef _XTVFS_INTERNAL_TEST_SUPPORT_H_	//conflict with xtvfs_internal_test_support.h
typedef enum {
	ALLOCATED   = 0,
	FREE		= 1
}ALLOCATION_MASK_TYPE;
#endif

#define RUN_FREE_SPACE_TEST_INTERNAL(func) \
	do { \
		InternalDiskTestStart(); \
		return func(); \
	} while(0)


 	
#define RUN_FREE_SPACE_TEST_EXTERNAL(func) \
	do { \
		ExternalDiskTestStart();	\
		res = func();	\
		ExternalDiskTestEnd();	\
	} while(0)


/*****************************************************************************\
  \Variables
\*****************************************************************************/
extern char *s_curretDriveLetter;

CLUSTERTYPE AbsoluteClusterNumber(unsigned long page, int offset);
CLUSTERTYPE FatClusterNumber(unsigned long page, int offset);

void Cluster2bytes(CLUSTERTYPE cluster, XI64* bytes);
void ClusterMaskSet(
		CLUSTERTYPE		clno, //in: cluster number
		unsigned char 	val, //in: ALLOCATED or FREE
		int 			count //in: clusters count to free or allocate
		);
void FileMaskSet(
		CLUSTERTYPE		clno, //in: cluster number
		unsigned char 	val //in: ALLOCATED or FREE
		);

unsigned char ClusterMaskGet(CLUSTERTYPE clno);
unsigned char FileMaskGet(CLUSTERTYPE clno);
CLUSTERTYPE GetDiscSizeClusters(void);
void CalculateTotalGcRegion(
		CLUSTERTYPE *pstartCluster, 	// in: the first cluster of current GC region
										// out:the first cluster of total GC region
		CLUSTERTYPE *pendCluster		// in: the last cluster of current GC region
										// out:the last cluster of total GC region
		);
int GetClusterMaskSize(void);
void FreeSpaceTestGet(XI64 *pfreeSpace);
void FreeSpaceSortAuxInit(void);
CLUSTERTYPE AllocateCheckingCluster(
		xtvfsFile 	handle,				// in file handle
		int 		clustersToAllocate,	// in :count of clusters To Allocate
		CLUSTERTYPE clusterShouldBe		// in :the number of the first allocated cluster
		);

void AllocateComparingClusterWithFile(
		xtvfsFile	handle,				// in file handle
		int 		clustersToAllocate,	// in :count of clusters To Allocate
		CLUSTERTYPE clusterShouldBe		// in :the number of the first allocated file cluster
		);

void FreeCheck(
		 xtvfsFile	handle,
		int			pageStart,		//the page of the first cluster to free
		CLUSTERTYPE clusterStart, 	// the offset on page  of the first cluster to free
		int 		pageEnd,		//the page of the last cluster to free
		CLUSTERTYPE clusterEnd		//the offset on page  of the last cluster to free
		);

CLUSTERTYPE CheckHashTableSlotValue(int ppartno, int pageNumber, int valueShouldBe);
void WaitAceleratedDeletionTask(void);
void FreeClusterRange(
		xtvfsFile 	handle,
		CLUSTERTYPE *pstart, 	//in/out: in - current, out - total
		CLUSTERTYPE *pend 		//in/out: in - current, out - total
		);
void AllocatePartOfDisc(
		 char*		fileName,		// in: stream file name
		 int		divisor,		// in:  which part of disc space to allocate
		 xtvfsFile	*phandle,		// out: opened file handle
		 XI64		*pxnumbytes		// out: file size
		 );
void AllocateWholeDisc( char* file_disk_name, xtvfsFile *handle, XI64 *pxnumbytes);
CLUSTERTYPE CompareHashTableSlotValueWithFile(int ppartno, int pageNumber, int valueShouldBe);
void CheckFreeChunksOrder(void);
void SetCurrentDriveLetter(char* driveLetter);
const char* GetCurrentDriveLetter();
int GetCurrentPpartno(void);
void InternalDiskTestStart(void);
void ExternalDiskTestStart(void);
void ExternalDiskTestEnd(void);


#endif /* FREESPACESORTAUX_H_ */
