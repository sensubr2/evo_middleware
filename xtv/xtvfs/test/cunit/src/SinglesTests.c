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

/*!
\feature Xtvfs_tests
\testtopic General
*/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */

#include "xtvtypes.h"
#include "xtvfsapi.h"
#include "TestXtvfs.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#ifdef CUNIT_INSTALLED
#include <CUnit/CUnit.h> 
#include <CUnit/Automated.h>
#else
#include "CUnit.h"
#include "Automated.h"
#endif

/* project include files */
#include "xtvfsapi.h"
/* #include "Xtvfs_test_support.h" */
#include "xtvfsport.h"
#include "format_auxiliaries.h"
#include <assert.h>

/*****************************************************************************\
  \Variables
\*****************************************************************************/
char					write_buf[2*512*3008 + 512 /* for alignment*/]; /* 2 clusters*/
static char 			*s_aligned_buffer;
static char				s_buf[1024];
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
int SinglesDiskNoSpace(void);
int SinglesInGcOf2SR(void);
int SinglesInReallocAndClose(void);
void checkDataAfterRemount( XI64* disk_free_space, int num_singles);
XSECTOR diskFreeSectors();
int WaitTaskEnd();
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/


/*
	SinglesTests

Introduction to single:

	XTVFS allocatiton unit for a stream file is two continuous clusters.
	Therefore, we expect to have external fragmentation of single clusters.
	That's mean that after some recordings and deletions we will have a little 
	free holes of single clusters that can't be used. Single cluster is defined 
	as a free cluster that it's neighbor clusters are allocated.
	notice: single cluster can be reused again - when one of it neighbor clusters
	will be freed.

	We need to recognize and handle single clusters so that:
	1. singles won't be in the free list.  
	2. we will set them as non-single when one of the neighbor clusters will be 
	   freed.

List of some of cases of single:

	1. allocation - 
		a. when allocate some groups of contiguous clusters with gap of single 
		   cluster between each two groups (not practical in the box).
		b. when freeing continuous clusters and then allocate those cluster 
		   except for one.
		c. when freeing cluster that join to continuous free clusters and then 
		   allocate those cluster except for one.
	2. free -
		a. when freeing non contiguous clusters which become singles (like 
		   clusters in 2SR).

		   2SR:

		FAT     |   2   |  3  |  4   |  5    |   6  |   7  |   8  |   9  |...

		ALLOC  |   Y   |  Y  |  Y   |  Y   |   Y  |   Y  |   Y  |   Y  |...    

		FILE     |    file_1    |    file_2    |    file_1    |    file_2     |...


	   after freeing clustes 3 and 6 in file_1 we will have 2 singles :

	   	FAT     |   2   |  3  |  4   |  5    |   6  |   7  |   8  |   9  |...

		ALLOC  |   Y   |  N  |  Y   |  Y   |   N  |   Y  |   Y  |   Y  |...    

		FILE     |file_1 |      |    file_2    |       |file_1|    file_2    |...


	3. closing - 
		a. when closing a file which it's last allocated cluster was not in use
		   and the following cluster is not free.
	4. stability -
		a. testing the singles after umount-remount								
		   CQ: 713090 singles may not be taken into account when 
		       XTVFS_DiskFreeSpace is called.

   notice: 
   in general, cases 1.b-c ,2.a can call free with 3 differend function - 
   cut/freeRange/setMaxOffset - and call with byte offset which is aligned to
   cluster size or not. 
   we checked cases: 
	   1.b with function	XTVFS_CutFromHead		and aligned		byte offset.
	   1.c with function	freeRange				and not aligned byte offset.
	   2.a with functions	freeRange/setMaxOffset	and not aligned byte offset.

  <<<<<<<<< platforms: not for fusion >>>>>>>>>

  see MSCQ713090: singles may not be taken into account when XTVFS_DiskFreeSpace is called

*/



/*
	SinglesDiskNoSpace test:  check case 1.a   

	test recognition of singles in the case of allocating all the disk 
	except for some singles clusters, and trying to write to a new file
	which should fail.
	for creating the singles we allocate continuous clusters in loop.
	after each allocation we skip the next cluster so it become single.
	steps:
	1. allocate all the disk and create singles
	2. assert that the disk is full and the num of single clusters
	3. open new file and try to write --> expect failure
	4. unmout-remount --> expect no change in disk free space and num singles

*/
/**
 @brief  test how FS handles "singles" in the case of allocating all the disk 
	except for some singles clusters.  For MOR/PC only.
 @return  Always 1
 @ingroup General_Tests
*/
int SinglesDiskNoSpace(void)
{
	XSTATUS			stat;
	xtvfsMode 		mode;
	char*			buf = (char*)(((((int)s_buf) + 511)/512)*512);
	unsigned long	sectors_per_cluster;
	unsigned long	num_clusters;
	int				num_singles,num_read;
	char			file_name_1[] = {"FILE1.STR"}; 
	char			file_name_2[] = {"FILE2.STR"}; 
	xtvfsFile		handle;
	long			start_cluster;
	long			clusters_to_allocate;
	LBA				lba;
	unsigned long	number_of_allocated_blocks;
	XTVFSSTATUS     xstat;
	XTVFSSpaceInfo  disk_info;
	int				ppartno;
	XTVFSFileStatus info;
	int				max_start_cluster; /* define a limit to the loop of clusters
									   allocation and create singles */
	
	/* preparation */
	
 	stat =TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	XDEBUG_ASSERT(!stat);

	mode = XFS_MODE_CREATE | XFS_MODE_RDWR| XFS_MODE_VFS;
	stat = XTVFS_Open(file_name_1, mode, 0, &handle);
	XDEBUG_ASSERT(!stat);

	/* get information about the file and disk */
	XTVFS_stat(file_name_1, &info);
	sectors_per_cluster = info.st_blksize >> 9;
	num_clusters = (unsigned long)(diskFreeSectors()/sectors_per_cluster);

	/* definition for the loop */
	clusters_to_allocate = 10;
	start_cluster = 2;
	max_start_cluster = 50;
	num_singles = 0;

	/* loop: allocate continuous clusters and skip the following cluster
			 to be single
	*/
	while( start_cluster < max_start_cluster)
	{
		stat = XTVFS_GetSpecificFreeContiguousBlocks(handle,start_cluster,
					clusters_to_allocate,&lba, &number_of_allocated_blocks);
		XDEBUG_ASSERT(!stat);
		start_cluster += clusters_to_allocate + 1;
		num_singles++;
	}

	/* allocate the rest free space on the disk (after skiping a single cluster)
	   start_cluster -cluster number of the last cluster we reached in the loop
	   start_cluster - 2 = the number of clusters that were allocated/singles
	   (cluster number start form 2)
	 */
	clusters_to_allocate = num_clusters - (start_cluster - 2);
	stat = XTVFS_GetSpecificFreeContiguousBlocks(handle,start_cluster,
				clusters_to_allocate,&lba, &number_of_allocated_blocks);
	XDEBUG_ASSERT(!stat);
	XDEBUG_ASSERT(clusters_to_allocate*sectors_per_cluster == 
					number_of_allocated_blocks);

	/* call finalize after using XTVFS_GetSpecificFreeContiguousBlocks */
	stat = XTVFS_FinalizeDiskFragmentation("a:");
	XDEBUG_ASSERT(!stat);

	/* no space in the disk */
	xstat = XTVFS_DiskFreeSpace("a:", &disk_info);
	XDEBUG_ASSERT(!xstat);
	XDEBUG_ASSERT(XI64Equal0(&disk_info.diskfreespace));

	/* there are num_singles singles*/
	pc_parseppart( &ppartno, "a:", ILLEGAL_CONTEXT);
	XDEBUG_ASSERT(GetSinglesCount(ppartno) == num_singles);
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);

	/* try write to a new file */
	stat = XTVFS_Open(file_name_2, mode, 0, &handle);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_WriteEx(handle, buf, 512, &num_read);
	XDEBUG_ASSERT(stat == XTVFS_E_NOSPC); /* no space on the disk */
	stat = XTVFS_Close(handle);
	XDEBUG_ASSERT(!stat);

	/*  assert data stability */
	checkDataAfterRemount(&disk_info.diskfreespace , num_singles); 

	/* clean up */
  	stat =TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	
	XDEBUG_ASSERT(!stat);

	return 1 ; 
}

/* calculate disk free sectors */
XSECTOR diskFreeSectors()
{
	XSECTOR			num_sectors;
	XTVFSSpaceInfo  disk_info;
	XTVFSSTATUS     xstat;

	xstat = XTVFS_DiskFreeSpace("a:", &disk_info);
	XI64ShiftR(&disk_info.diskfreespace, &disk_info.diskfreespace, 9);
	XI64GetXsector(&disk_info.diskfreespace, &num_sectors);

	return num_sectors;
}

/**
 @brief  Test how FS handles "singles" - unused space of size one cluster.
 		 For MOR/PC only.
 @return  Always 1
 @ingroup General_Tests
*/
/* SinglesTests test: check all cases except 1.a */ 
int SinglesTests(void)
{
	XSTATUS			stat;
	XTVFSSTATUS     xstat;
	int				ppartno;
	XTVFSSpaceInfo	disk_info;
	XULONG			saved_del_task_sleep_in_ms, 
					saved_del_task_work_in_ms;

	/* preparation */
 	stat =TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	
	XDEBUG_ASSERT(!stat);
	/* save deletion task parameters */
	saved_del_task_sleep_in_ms = DelTaskGetSleepTimeBetweenDel();
	saved_del_task_work_in_ms = DelTaskGetWorkTime();
	/* change deletion task paramters to let it run enough
	   so the single counter will be updated. (if we what to know if singles 
	   were created ,we must let the deletion task end ) */
	DelTaskSetSleepTimeBetweenDel(0); 
	DelTaskSetWorkTime(3000);
	/* in case the deletion task is now sleeping, we may call delete and 
	   check the single counter before it wakes up and start running with
	   the new updated paramenters. to avoid this, we wait till deletion task
	   end it work */	
	WaitTaskEnd();
	/* cases 1.b-c , 3.a */
	SinglesInReallocAndClose();  
	/* cases 2.a */
	SinglesInGcOf2SR();		

	xstat = XTVFS_DiskFreeSpace("a:", &disk_info);
	XDEBUG_ASSERT(!xstat);
	pc_parseppart(&ppartno, "a:", ILLEGAL_CONTEXT);
	/*  assert data stability */
	checkDataAfterRemount(&disk_info.diskfreespace ,GetSinglesCount(ppartno));

	/* clean up */

	/* restore deletion task params */
	DelTaskSetSleepTimeBetweenDel(saved_del_task_sleep_in_ms);
	DelTaskSetWorkTime(saved_del_task_work_in_ms);

 	stat =TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	XDEBUG_ASSERT(!stat);
	return 1;
}


/*
	check case 2.a
	The test check recognition of singles when freeing non contiguous 
	clusters which become singles.
	steps:
	1. open two files and allocate for each 6 cluster in 2SR.
	2. free two non contiguous clusters in one of the files
	3. check creation of  two signals
	4. free one cluster in the end of file and check creation of another signals

*/

int SinglesInGcOf2SR(void)
{
	XSTATUS			stat;
	int				ppartno,i;
	char			file_name_1[] = {"2SR_1.STR"}; 
	char			file_name_2[] = {"2SR_2.STR"}; 
	xtvfsFile		handle_1,handle_2;
	LBA				lba;
	XI64			numbytes;
	xtvfsMode 		mode;
	XI64			cur_offset;	
	XI64			cur_numbytes;
	XI64			total_offset;
	XI64			total_numbytes;
	int				pre_num_singles;
	XTVFSSTATUS     xstat;
	XTVFSSpaceInfo  disk_info_pre,disk_info_after;
	XTVFSFileStatus info;
			
	mode = XFS_MODE_CREATE | XFS_MODE_RDWR| XFS_MODE_VFS;
	pc_parseppart(&ppartno, "a:", ILLEGAL_CONTEXT);
	pre_num_singles = GetSinglesCount(ppartno);

	/* open files for 2SR  */
	stat = XTVFS_Open(file_name_1, mode, 0, &handle_1);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Open(file_name_2, mode, 0, &handle_2);
	XDEBUG_ASSERT(!stat);
	
	XTVFS_stat(file_name_1, &info);
	XI64SetLong(&numbytes, 0, 2*info.st_blksize);
	/* 2SR emulation */ 
	for(i = 1; i<6; i+=2)
	{
		/* allocation for file1 */
		stat = XTVFS_GetFreeContiguousBlocks(handle_1, &numbytes, &lba, 0);  
		XDEBUG_ASSERT(!stat);
		/* allocation for file2 */
		stat = XTVFS_GetFreeContiguousBlocks(handle_2, &numbytes, &lba, 0);
		XDEBUG_ASSERT(!stat);
	}

	/* check free space before GC */
	xstat = XTVFS_DiskFreeSpace("a:", &disk_info_pre);
	XDEBUG_ASSERT(!xstat);// xstat==0

	/* free two non contiguous clusters in file1  (clusters 2 and 3 of the file)
	   and expect them to be singles - see drawing at the top. 
	   the requested size is not aligned  */
	XI64SetLong(&cur_offset, 0, info.st_blksize - 20);
	/* size of 2 clusters + 20 bytes */
	XI64SetLong(&cur_numbytes, 0, 2*info.st_blksize + 20);
	total_offset = cur_offset;
	total_numbytes = cur_numbytes;

	/*  after calling GC - deletion task will run till it end so
		the single counter will be updated */
	stat = XTVFS_FreeRange(handle_1, &cur_offset, &cur_numbytes, 
						&total_offset, &total_numbytes);
	XDEBUG_ASSERT(!stat);

	WaitTaskEnd();
	
	/* check creation of two singles */
	xstat = XTVFS_DiskFreeSpace("a:", &disk_info_after); 
	XDEBUG_ASSERT(!xstat);
	XDEBUG_ASSERT( XI64Equal (&disk_info_pre.diskfreespace,
			&disk_info_after.diskfreespace));/* no change in the free space */
	/* there are 2 singles */
	XDEBUG_ASSERT(GetSinglesCount(ppartno) == pre_num_singles + 2); 

	/* free last cluster of file1 - expect it to be singles
	   set max offset to be almost 5 clusters 
	   the requested size is not aligned */
	XI64SetLong(&numbytes, 0, 5 * info.st_blksize - 1024);
	stat = XTVFS_SetMaxOffset(handle_1, &numbytes);
	XDEBUG_ASSERT(!stat);

	/*	after calling GC - deletion task will run till it end so
		the single counter will be updated */
	WaitTaskEnd();

	stat = XTVFS_Close(handle_1);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Close(handle_2);
	XDEBUG_ASSERT(!stat);

	/* check creation of another single */
	xstat = XTVFS_DiskFreeSpace("a:", &disk_info_after); 
	XDEBUG_ASSERT(!xstat);
	XDEBUG_ASSERT( XI64Equal (&disk_info_pre.diskfreespace,
			&disk_info_after.diskfreespace));/* no change in the free space */
	/* there are 3 singles */
	XDEBUG_ASSERT(GetSinglesCount(ppartno)== pre_num_singles + 3);
	return 1 ;
}


/*
	check cases 1.b-c , 3.a  .
  (1.b)when freeing continuous clusters and then allocate those cluster 
       except for one:
		a. allocate 10 clusters to file_1
		b. free 5 cluster in the middle (freeRange)
		c. allocate 4 clusters to file_2 --> expect a single
  (1.c)when freeing cluster that join to continuous free clusters and 
       then allocate those cluster except for one:
		d. free 3 cluster in file_1 and 2 in file 2 - at the beginning of each
		e. allocate 4 clusters to file_3 --> expect a single
  (3.a)when closing a file which it last allocated cluster was not in used and
	   the 
	   following cluster is not free.
		f. free the third cluster in file_2 - to get two continuous clusters when 
		   the following cluster is not free.
		g. write one cluster to file_3 and close it --> expect a single

	note: assume the disk was formated
*/

int SinglesInReallocAndClose(void)
{

	XSTATUS			stat;
	int				num_read,i;
	char			file_name_1[] = {"FILE1.STR"}; 
	char			file_name_2[] = {"FILE2.STR"}; 
	char			file_name_3[] = {"FILE3.STR"};
	xtvfsFile		handle_1,handle_2,handle_3;
	xtvfsMode 		mode;
	int				i_aligned_buf;
	int				ppartno;
	XI64			cur_offset, cur_numbytes, total_offset, total_numbytes;
	XTVFSFileStatus info;
	int				sector_per_clustr;
	XULONG			numbytes;

	i_aligned_buf = (int)(write_buf + 511);
	i_aligned_buf = (i_aligned_buf / 512) * 512;
	s_aligned_buffer = (char *)i_aligned_buf;
	
	mode = XFS_MODE_CREATE | XFS_MODE_RDWR| XFS_MODE_VFS;
	pc_parseppart(&ppartno, "a:", ILLEGAL_CONTEXT);

	/* case 1: 
	   when freeing continuous clusters and then allocate those cluster 
	   except for one. we do GC in the middle
	*/

	stat = XTVFS_Open(file_name_1, mode, 0, &handle_1);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Open(file_name_2, mode, 0, &handle_2);
	XDEBUG_ASSERT(!stat);
	XTVFS_stat(file_name_1, &info);

	/* write 10 clusters to file_1 - allocate clusters 2-11 */
	for (i = 0; i<5; i++)
	{
		stat = XTVFS_WriteEx(handle_1, s_aligned_buffer, info.st_blksize*2, 
							&num_read);
		XDEBUG_ASSERT(!stat); 
	}

	/* set parameters */
	XI64SetLong(&cur_offset, 0, info.st_blksize*3 - 1024);	
	XI64SetLong(&cur_numbytes, 0, info.st_blksize*5 + 1024);
	total_offset = cur_offset;
	total_numbytes = cur_numbytes;

	/* free 5 clusters in the middle of file_1 - clusters 5-9.
	    after calling GC - deletion task will run till it end so
	    the free list will be updated */
	stat = XTVFS_FreeRange(handle_1, &cur_offset, &cur_numbytes, &total_offset, 
							&total_numbytes);	
	XDEBUG_ASSERT(!stat);
	while (XTVFS_TASK_AccelerateDeletionTask() == XTVFS_ERROR);

	/* write 4 clusters to the file_2 - clusters 5-8 */
	for (i = 0; i<2; i++)
	{
		stat = XTVFS_WriteEx(handle_2, s_aligned_buffer, info.st_blksize*2, 
							&num_read);
		XDEBUG_ASSERT(!stat); 
	}

	stat = XTVFS_Close(handle_1);
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Close(handle_2);
	XDEBUG_ASSERT(!stat);

	XDEBUG_ASSERT(GetSinglesCount(ppartno) == 1); /* cluster 9 */


	/* clusters 2-4, 10-11 are allocated by file_name_1 */
	/* clusters 5-8 are allocated by file_name_2 */
	/* clusters 9 a single */

	/* case 2: 
	   when freeing cluster that join to continuous free clusters and then 
	   allocate those cluster except for one. we do GC in the beginning.
	*/

	stat = XTVFS_Open(file_name_1, mode, 0, &handle_1);
	XDEBUG_ASSERT(!stat);
	sector_per_clustr = info.st_blksize >> 9;
	numbytes = sector_per_clustr*3; 

	/* free 3 clusters in the beginning of file_name_1 - clusters 2-4  */
//	stat = XTVFS_CutFromHead(handle_1,numbytes);
	XI64SetLong(&cur_offset, 0, 0);	
	XI64SetLong(&cur_numbytes, 0, info.st_blksize*3);
	XI64SetLong(&total_numbytes, 0, info.st_blksize*8);
	total_offset = cur_offset;
	stat = XTVFS_FreeRange(handle_1, &cur_offset, &cur_numbytes, &total_offset, 
							&total_numbytes);	
	XDEBUG_ASSERT(!stat);
	stat = XTVFS_Close(handle_1);
	XDEBUG_ASSERT(!stat);	

	/* clusters 10-11 are allocated by file_name_1 */
	/* clusters 5-8 are allocated by file_name_2 */
	/* clusters 2-4 are freed */
	/* clusters 9 a single */

	stat = XTVFS_Open(file_name_2, mode, 0, &handle_2);
	XDEBUG_ASSERT(!stat);
	numbytes = sector_per_clustr*2; 

	/* free 2 clusters in the beginning of file_name_2 - clusters 5-6 */
	stat = XTVFS_CutFromHead(handle_2, numbytes);
	XDEBUG_ASSERT(!stat);

    /* wait deletion task end so the free list will be updated */
	WaitTaskEnd();

	/* clusters 10-11 are allocated by file_name_1 */
	/* clusters 7-8 are allocated by file_name_2 */
	/* clusters 2-6 are freed */
	/* clusters 9 a single */

	stat = XTVFS_Open(file_name_3, mode, 0, &handle_3);
	XDEBUG_ASSERT(!stat);

	/* write 4 clusters to the file_3 - clusters 2-5 */
	for (i = 0; i<2; i++)
	{
		stat = XTVFS_WriteEx(handle_3, s_aligned_buffer, info.st_blksize*2, 
							&num_read);
		XDEBUG_ASSERT(!stat); 
	}

	/* clusters 10-11 are allocated by file_name_1 */
	/* clusters 7-8 are allocated by file_name_2 */
	/* clusters 2-5 are allocated by file_name_3 */
	/* clusters 6,9 a single */

	XDEBUG_ASSERT(GetSinglesCount(ppartno) == 2); /* clusters 6,9 */

	/* case 3: 
	   when closing a file which it last allocated cluster was not in used and
	   the following cluster is not free.
	*/

	/* free the third cluster of file_name_2 -  clusters 7  
	   so we will have two continuous cluster that has allocated neighbor */
	numbytes = sector_per_clustr*3; 

	stat = XTVFS_CutFromHead(handle_2, numbytes);
	XDEBUG_ASSERT(!stat);

	/* wait deletion task end so that singles and 
	   free list will be updated */
	WaitTaskEnd();

	stat = XTVFS_Close(handle_2);
	XDEBUG_ASSERT(!stat);

	/* clusters 10-11 are allocated by file_name_1 */
	/* clusters 8 are allocated by file_name_2 */
	/* clusters 2-5 are allocated by file_name_3 */
	/* clusters 6-7 are free */
	/* clusters 9 is a single */

	XDEBUG_ASSERT(GetSinglesCount(ppartno) == 1); /* clusters 9 */

	/* clusters 6-7 are alocated - but write only one cluster */
	stat = XTVFS_WriteEx(handle_3, s_aligned_buffer, info.st_blksize, &num_read);

	XDEBUG_ASSERT(GetSinglesCount(ppartno) == 1); /* clusters 9 */

	/* after close - wait deletion task free the last cluster */
	stat = XTVFS_Close(handle_3);
	XDEBUG_ASSERT(!stat);
	
	WaitTaskEnd();

	/* clusters 10-11 are allocated by file_name_1 */
	/* clusters 8 are allocated by file_name_2 */
	/* clusters 2-6 are allocated by file_name_3 */
	/* clusters 7, 9 are single */

	XDEBUG_ASSERT(GetSinglesCount(ppartno) == 2); /* clusters 7,9 */
	return 1 ; 
}


/* assert ther is no change in disk free space and num singles */
void checkDataAfterRemount( XI64* disk_free_space, int num_singles)
{
	XSTATUS			stat;
	XTVFSSpaceInfo	disk_info;
	int				ppartno;

	pc_parseppart(&ppartno, "a:", ILLEGAL_CONTEXT);
	/* unmount-unbind and rebind-remount */
	stat = XTVFS_UnMount("a:", 0);
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	stat = XTVFS_Mount("a:");
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);

	/* get space in the disk */
	stat = XTVFS_DiskFreeSpace("a:", &disk_info);
	XDEBUG_ASSERT(!stat);
	/* assert no change in the data */
	XDEBUG_ASSERT( XI64Equal(&disk_info.diskfreespace, disk_free_space));
	XDEBUG_ASSERT(GetSinglesCount(ppartno) == num_singles);

	/* Checks the free space list. 
	    gets to - if(b_equal) - in function FreeSpaceCheckWithoutLock 
	    which include the equation: 
	   Total_free_space_in_list + SinglesCount == known_free_cluster 
	   <<<< can be checked in the log >>>>
	*/
	XDEBUG_ASSERT(CheckFreeSpaceListVsFAT("a:"));
	
}

/* use it so deletion task will run and update the single counter.
   note: its not enough to change deletion task parameters
   we can't be sure that right after we send message to deletion task
   it will immediately receive it and start run.
   this way we assure that deletion task will run.
   */
int WaitTaskEnd()
{
	WaitFreeSpaceTaskEnd("A:");
}

