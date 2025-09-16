/*****************************************************************************\
   Copyright (c) Cisco Systems, Inc. 2014- 
  P R O P R I E T A R Y & C O N F I D E N T I A L
  The copyright of this code and related documentation together with
  any other associated intellectual property rights are vested in
  Cisco and may not be used except in accordance with the terms
  of the licence that you have entered into with Cisco.
  Use of this material without an express licence from Cisco
  shall be an infringement of copyright and any other intellectual
  property rights that may be incorporated with this material.
  ===========================================================================
  File: DeleteAfterUnmountTest.c
  Author: Y Reshef
  Module: XTVFS Testing
  Description: Check that deletion of files is handled correctly by the background file
    deleting task in the case of unmount/mount, unbind/bind, and format of disk.
    
    Not suitable for Fusion environment, nor 3TBfill case.
    This test works by putting the background deletion task to sleep for some time 
    (see - TASK_WAIT_TO_UNMOUNT_IN_MS currently=10 seconds), the time we assume it takes for 
    the unmount/mount. If it takes longer - the test will fail.  Therefore this test should 
    not be run for the 3TBfill case, remount takes too long.
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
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
#include "xporting.h"
#include "xtvfsapi.h"
#include "xtvfs.h"
#include "xtvfsport.h"
#include "format_auxiliaries.h"



/*****************************************************************************\
  \Definitions
\*****************************************************************************/
typedef enum UNMOUNT_TYPE_
{
	REMOUNT = 0,
	UNMOUNT,
	REBIND,
	UNBIND,
	FORMAT,
}UNMOUNT_TYPE;

#define DEVICE_NAME_BUFFER_SIZE 20  
#define TASK_WAIT_TO_UNMOUNT_IN_MS 10000  /* format in Mor takes 9 sec */


/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
/* use for calculate passed time from last  delete msg */
static unsigned long s_task_time_end = 0 ;  
/* deivce name of external disk */
static char* 		 s_device_name_B = NULL; 

static char*		 s_file_name_A = "A:\\0.STR";
static char*		 s_file_name_B = "B:\\0.STR";

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static void DeleteAfter(UNMOUNT_TYPE type, char* p_part_unmount, char* p_part_file_delete);
static void CreateFile(char* file_name);
static void DeleteFile(char* file_name);
static void UnBind(char* pPartPath);
static void UnMount(char* pPartPath);
static void Format(char* pPartPath);
static void BindAndMount(char* pPartPath);
static void CheckExpectedFree(char* pPartPath);

static void Mount(char* pPartPath);
static void SetAndWaitTask();
static void SetSleepTask();
/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

/**
 @brief  Check that deletion of files is handled correctly by the background file
    deleting task in the case of unmount/mount, unbind/bind, and format of disk.      
    Not suitable for Fusion environment, nor 3TBfill case.
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
/*
	test DeleteAfterUnMountTest

	Description: 
	XTVFS task tries to delete after the partition was unmounted. 
	It can be in different ways : 
	1.remount: unmount --> mount
	2.rebind: unmount --> unbind --> bind --> mount
	3.format: unmount (if mounted) --> format --> mount
	4.unmount:  unmount
	5.unbind: unmount --> unbind 

	In those cases the request for deletion should be ignored.
    Pls note that during mount lost clusters are handled, i.e. they
    are deleted, so no need for XTVFS task to delete again.
	
	the ways deletion task recognize the unmount:
	1. unmount/unbind - by checking if the partition is mounted
	2. rebind - by checking if msd_device_id was changed
	3. remount/format - by checking if mount_count was changed

	note: 1 is not enough for 2 because the partition is mounted
		  2 is not enough for 3 because the msd_device_id wasn't changed
		    (it is changed only if we call unbind...)


	as we said, after a partition was unmounted, request for deletion are 
	being ignored.that means that XTVFS task dosent continue to delete, 
	but it doesn't initialize it parameters (include s_ExpectedAdditionalSpace).
	therefore, when calling unmount we have to initialize freechain 
	data (call init_freechain_data).

	the test steps for each unmout case:
	1. open file and write 4 clusters
	2. change deletion task parameters so it will sleep
	3. delete file
	4. do unmount according to the UNMOUNT_TYPE (assuming task is sleeping)
	5. change deletion task parameters and wait deletion task will end it run
	6. do mount if needed
	7. check that expected space and disk free space were updated

!!!!!!!!!!! CURRENTLY CODE CORRECTNESS CAN ONLY BE VERIFIED IN THE LOG !!!!!!!!!!!!!
			!!!!!!!!!!! look for "unmount has occurred" !!!!!!!!!!!!!

	see MSCQ714586: deletion task continues to run after format/remount
	see MSCQ714951: freechain parameters aren't initialized after unmount
	
	doesn't run in fusion

*/

int DeleteAfterUnMountTest(void)
{
	XULONG			saved_del_task_cl_number, saved_del_task_work_time, 
					saved_del_task_sleep_time;
	
	/* pre operation - wait deletion task end */

	/* save deletion task parameters */
	saved_del_task_sleep_time = DelTaskGetSleepTimeBetweenDel();
	saved_del_task_work_time = DelTaskGetWorkTime();
	saved_del_task_cl_number = DelTaskGetMinClusters();

	SetAndWaitTask();
	
	DeleteAfter(FORMAT, "A:", "A:");
	DeleteAfter(REBIND, "A:", "A:");
	DeleteAfter(UNMOUNT, "A:", "A:");
	DeleteAfter(UNBIND, "A:", "A:");
	DeleteAfter(REMOUNT, "A:", "A:");

	/* restore deletion task parameters */
	DelTaskSetSleepTimeBetweenDel(saved_del_task_sleep_time);
	DelTaskSetWorkTime(saved_del_task_work_time);
	DelTaskSetMinClusters(saved_del_task_cl_number);

	return 1;
}
/**
 @brief  Same test like DeleteAfterUnMountTest but test it in case of 
	deletion in internal and external disk.      
    Not suitable for Fusion environment, nor 3TBfill case.
 @return  Always 1
 @ingroup Garbage_Collection_Tests
*/
/*  test DeleteAfterUnMountMultiDisksTest

	Description: 

	run the same test like DeleteAfterUnMountTest but test it in case of 
	deletion in internal and external disk.

	for now, deletions in external disk are handled in the ForegroundFreeChain.
	This test will be relevant when it will run in the BackgroundFreeChain
	like internal disk and then we will have to check that deletion task
	handle their msg correctly after one of the partitions was unmounted.

!!!!!!!!!!! CURRENTLY CODE CORRECTNESS CAN ONLY BE VERIFIED IN THE LOG !!!!!!!!!!!!!
		!!!!!!!!!!! look for "unmount has occurred" !!!!!!!!!!!!!

	we assume this test doen't run in mor
	in case we call DeleteAfter with both partition to be unmounted the time 
	deletion task is sleeping won't be enough.
	(now its 3 sec - assuming there is onlu one partiton unmounted)

*/
int DeleteAfterUnMountMultiDisksTest(void)
{
	XULONG			saved_del_task_cl_number, saved_del_task_work_time, 
					saved_del_task_sleep_time;
	char	device_name_A[DEVICE_NAME_BUFFER_SIZE];
	
	/* pre operation - wait deletion task end */

	/* save deletion task parameters */
	saved_del_task_sleep_time = DelTaskGetSleepTimeBetweenDel();
	saved_del_task_work_time = DelTaskGetWorkTime();
	saved_del_task_cl_number = DelTaskGetMinClusters();

	/* bind and mount external disk */
	
	/* get external device name */
	MSD_HIGH_GetInternalDeviceName(device_name_A, DEVICE_NAME_BUFFER_SIZE); 
	s_device_name_B = device_name_A;
	s_device_name_B[strlen(s_device_name_B)-1] = 'b';
	BindAndMount("B:");

	SetAndWaitTask();
	
	/* in case deletion in external disk run in BackgroundFreeChain -
	     the second parameter can be also "B:" 
	*/
	DeleteAfter(FORMAT, "A:", NULL);
	DeleteAfter(REBIND, "B:", NULL);
	DeleteAfter(UNMOUNT, "A:", NULL);
	DeleteAfter(UNBIND, "B:", "B:");
	DeleteAfter(REMOUNT, NULL, NULL); 


	/* unbind and unmount external disk */
	UnMount("B:");
	UnBind("B:");

	/* restore deletion task parameters */
	DelTaskSetSleepTimeBetweenDel(saved_del_task_sleep_time);
	DelTaskSetWorkTime(saved_del_task_work_time);
	DelTaskSetMinClusters(saved_del_task_cl_number);

	return 1;
}

/*
	in parameters: 
	type  - unmount type
	p_part_unmount - the pPartPath to be unmounted. in case of NULL - unmount both A & B	
	p_part_file_delete - the pPartPath to has its file deleted. in case of NULL - delete file in both A & B		
	
	steps:
	1. open file and write 4 clusters
	2. change deletion task parameters so it will not run
	3. delete file
	4. do unmount according to the UNMOUNT_TYPE (assuming task is sleeping)
	5. change deletion task parameters and wait deletion task will end it run
	6. do mount if needed
	7. check expected space and disk free space were updated
	note: need to check in the log if the deletion task stop running
	
*/

static void DeleteAfter(UNMOUNT_TYPE type, char* p_part_unmount, char* p_part_file_delete)
{
	XTVFSSTATUS 	stat;
	int				num_delete_msg = 0;
	int temp;

	/* create file and write to it 4 clusters */
	
	if (!p_part_file_delete){
		CreateFile(s_file_name_A);
		CreateFile(s_file_name_B);
	}else if (strcmp(p_part_file_delete,"A:") == 0){
		CreateFile(s_file_name_A);
	}else{
		CreateFile(s_file_name_B);
	}
	
	/* 
	   set paramters to delay deletion task running (sleep at least 
	   TASK_WAIT_TO_UNMOUNT_IN_MS )
	   so it won't run in the middle of the unmount operation
	   note: 2500 mSec is the time it takes to do remount in MOR 
	*/
	SetSleepTask();


	/* delete file */
	if (!p_part_file_delete){
		DeleteFile(s_file_name_A);
		num_delete_msg++;
		DeleteFile(s_file_name_B);
		num_delete_msg++; 
	}else if (strcmp(p_part_file_delete,"A:") == 0){
		DeleteFile(s_file_name_A);
		num_delete_msg++;
	}else{
		DeleteFile(s_file_name_B);
		num_delete_msg++; 
	}

	/* 
	  wait 50 ms. 
	  in case its the first message that the task gets it wont go to sleep and
	  will start to delete.because we set deletion task paramters to not work - 
	  it wiil stop after deletion of one cluster. 
	  see HandleFreeChain (that it not sleep) 
	        XtvfsFreeChainStep (that it delete only one cluster) 
	*/
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()/20);

	/* now deletion task is sleeping */
	 
	/* do the unmount according to the type */
	switch(type)
	{
	case REMOUNT:

		printf (" REMOUNT test case\n");

		UnMount(p_part_unmount);
		Mount(p_part_unmount);
		break;

	case REBIND:

		printf (" REBIND test case \n");
		stat = TSTAUX_Rebind_format_by_config(WITH_NO_FORMAT);		
		CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);		
		
		break;

	case FORMAT: /* if mounted call unmout before format */
		printf (" FORMAT test case \n");

		Format(p_part_unmount);
		break;

	case UNMOUNT:
		printf (" UNMOUNT test case \n");

		UnMount(p_part_unmount);
		break;

	case UNBIND:
		printf (" UNBIND test case \n");

		UnMount(p_part_unmount);
		UnBind(p_part_unmount);
		break;

	default:
		CU_ASSERT_FATAL(0); /* error */
	}

	/* assert if delete messages in delete task queue bigger or equals to number of deleted files.
	    Means that deletion task didn't wake up on time*/
	temp=BackgroundFreeChainIsBuisy();
	printf ("1: number of deletion messages in deletion queue = %d, num_delete_msg= %d \n", temp,num_delete_msg);
	CU_ASSERT_FATAL(BackgroundFreeChainIsBuisy() >= num_delete_msg);

	SetAndWaitTask();

	/* below 2 lines added debuging purpose */
	temp=BackgroundFreeChainIsBuisy();
	printf ("2: number of deletion messages in deletion queue = %d, num_delete_msg= %d \n", temp,num_delete_msg);

	switch(type) /* do mount if needed */
	{
	case UNMOUNT:

		printf (" test case clean up : perform MOUNT \n");

		Mount(p_part_unmount);
		break;

	case UNBIND:
		printf (" test case clean up : perform REBIND and MOUNT \n");
		stat = TSTAUX_Rebind_format_by_config(WITH_NO_FORMAT);	
		break;

	default:
		break;
	}

	/* assert that expected free cluster was set to zero */
	if (!p_part_unmount){
		CheckExpectedFree("A:");
		CheckExpectedFree("B:");
	}else {
		CheckExpectedFree(p_part_unmount);
	}
}

/* 
   write 4 cluster to the file
*/
static void CreateFile(char* file_name){

	XTVFSSTATUS 	stat;
	xtvfsFile     	handle;
	int				i;
	XI64	       	size;
	LBA				lba;
	XTVFSFileStatus info;

	stat = XTVFS_Open(file_name, XFS_MODE_CREATE | XFS_MODE_RDWR |  
						XFS_MODE_VFS | XFS_MODE_LOOPING, 0, &handle);
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);

	/* Get cluster size (in sectors) */
	XTVFS_stat(file_name, &info);

	/* Writing 2 clusters in each iteration  - sum of 4 clusters */
	XI64SetLong(&size, 0, info.st_blksize * 2);
	for (i=0; i<2; ++i)
	{
		stat = XTVFS_GetFreeContiguousBlocks(handle, &size, &lba, 0);
		CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);		
	}

	stat = XTVFS_Close(handle);
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
}

static void DeleteFile(char* file_name){

	XTVFSSTATUS 	stat;
	
	stat = XTVFS_Delete(file_name);
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
}

/* if pPartPath == NULL do the operation to both "A:" and "B:" */
static void UnBind(char* pPartPath){

	XTVFSSTATUS 	stat;
	char*	pPartB = "B:";

	if (!pPartPath){
		
		pPartPath = pPartB;
		stat = XTVFS_UnBind("A:");
		CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	}
	stat = XTVFS_UnBind(pPartPath);
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
}

/* if pPartPath == NULL do the operation to both "A:" and "B:" */
static void UnMount(char* pPartPath){

	int disk_extracted;
	XTVFSSTATUS 	stat;
	char*	pPartB = "B:";

	if (!pPartPath){
		
		pPartPath = pPartB;
		stat = XTVFS_UnMount("A:", 0);
		CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	}
	if (strcmp(pPartPath,"A:") == 0){
		disk_extracted = 0;
	}else{
		disk_extracted = 1;
	}
	stat = XTVFS_UnMount(pPartPath, disk_extracted);
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
}

/* if pPartPath == NULL do the operation to both "A:" and "B:" */
static void BindAndMount(char* pPartPath){

	XTVFSSTATUS 	stat;
	char*	pPartB = "B:";
	
	if (!pPartPath){
		
		pPartPath = pPartB;
		stat = BindAndMountInternalDisk(TRUE);
		CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	}
	
	if (strcmp(pPartPath,"A:") == 0)
	{
		stat = BindAndMountInternalDisk(TRUE);
		CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
	}else
	{
		stat = XTVFS_Bind(s_device_name_B,s_device_name_B,pPartPath,-1);
		CU_ASSERT(XTVFS_SUCCEED == stat) ; 
		stat = XTVFS_Mount(pPartPath);
		CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	}
}

/* if pPartPath == NULL do the operation to both "A:" and "B:" */
static void Mount(char* pPartPath){

	XTVFSSTATUS 	stat;
	char*	pPartB = "B:";
	
	if (!pPartPath){	
		pPartPath = pPartB;
		stat = XTVFS_Mount("A:");
		CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	}
	stat = XTVFS_Mount(pPartPath);
	CU_ASSERT(XTVFS_SUCCEED == stat) ; 
}

/* if pPartPath == NULL do the operation to both "A:" and "B:" */
static void Format(char* pPartPath){

	XTVFSSTATUS 	stat;
	char*	pPartB = "B:";
	
	if (!pPartPath){
		
		pPartPath = pPartB;
		stat=TSTAUX_Rebind_format_by_config(WITH_FORMAT);
		CU_ASSERT(XTVFS_SUCCEED == stat) ; 
	}
	stat=TSTAUX_Rebind_format_by_config(WITH_FORMAT);
	CU_ASSERT_FATAL(stat == XTVFS_SUCCEED);
}

/* assert that expected free cluster was set to zero after unmount */
static void CheckExpectedFree(char* pPartPath){

	XTVFSSTATUS 	stat;
	int 			ppartno;
	XTVFSSpaceInfo	disk_info;
	
	/* assert that expected free cluster was set to zero */
	pc_parseppart(&ppartno, pPartPath, ILLEGAL_CONTEXT);
	CU_ASSERT_FATAL( GetExpectedSpace(ppartno,0,0) == 0);
	/* include check of expectedSpace + freeClusters <= totalClusters */
	stat = XTVFS_DiskFreeSpace(pPartPath, &disk_info);
	CU_ASSERT_FATAL(!stat);
}

/* 
   wait deletion task end 
   set parameters to delettion task so it wont stop running
   and wait till it ens work
*/
static void SetAndWaitTask(){

	/* change paramters so deletion task will keep running */
	DelTaskSetSleepTimeBetweenDel(0); 
	DelTaskSetWorkTime(2000);
	DelTaskSetMinClusters(10);

	/* wait deletion task end */

	/* we could use WaitFreeSpaceTaskEnd but it assume the partition is mounted
	   and in some of the cases in this test - we are in state unmount */
	while(BackgroundFreeChainIsBuisy()){
		X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec()/100); /* 10 ms */
	}

	/* get time task end */
	s_task_time_end = XtvCurrentTime();
}
/* 
   change paramters so deletion task will sleep at least 
   TASK_WAIT_TO_UNMOUNT_IN_MS.
   in HandleFreeChain the time task go to sleep =
   DelTaskSetSleepTimeBetweenDel - passed_time_from_last_delete_msg 
   so if we want it to sleep TASK_WAIT_TO_UNMOUNT_IN_MS
   we need to add to DelTaskSetSleepTimeBetweenDel the passed time 
   from the last delete massage. in practical our calculation is not necessarily 
   fully correct cause of threads timing. 
   why its importent? in our test, in case of unmount/unbind, at the end of each
   case we do mount ( after deletion task end it work ). so in the next time we 
   will call SetSleepTask delete task will sleep less:
   sleep time = DelTaskSetSleepTimeBetweenDel - time_to_do_mount.
   and the time_to_do_mount is significant.
   in order to fully control the sleep time we add the passed time.
*/
static void SetSleepTask(){

	unsigned long passed_time_from_last_delete_msg = XtvCurrentTime()- s_task_time_end;

	DelTaskSetSleepTimeBetweenDel(TASK_WAIT_TO_UNMOUNT_IN_MS + passed_time_from_last_delete_msg); 
	DelTaskSetWorkTime(0);
	DelTaskSetMinClusters(0);
}
