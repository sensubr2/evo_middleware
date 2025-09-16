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


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
//#include <assert.h>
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
#include "xtvfs_test_support.h"
#include "xtvfstest.h"
#include "xtvfstask.h"
//#include "xtvdisk.h"
#include "TestXtvfs.h"
#include "xporting.h"
#ifdef FUSION
#include <unistd.h>
#include <pthread.h> 
#endif

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define RECORD_SIZE (21 * 47 * 512)
/*****************************************************************************\
  \Constants
\*****************************************************************************/
/*****************************************************************************\
  \Variables
\*****************************************************************************/
static	xtvfsFile s_Chandle;
static XI64       s_NextOffset, s_MaxOffset, s_MaxOffset2Cut;
/* Avoid stopping the thread in the middle of deletion task acceleration */
static int		  s_IsDelTaskAccelerationFinished;	
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
void WaitForDeletionTask(void);

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
static int Continue(void)
{
	return XI64GE(&s_MaxOffset, &s_NextOffset);
}

static void Sleep1(void)
{
#ifdef FUSION
	sleep(1);
#else
	X_NDS_OS_Time_Delay(X_NDS_OS_Time_Tick_Per_Sec());
#endif

}

static void* CutFunc(void* a)
{
	XI64 		offset, cluster_size, zero;
	XTVFSSTATUS status;
	int			deletionCount=0;
	
	XI64SetLong(&cluster_size, 0, 3008 * 512);
	XI64SetLong(&zero, 0, 0);
	offset=zero; 
	s_NextOffset=cluster_size;

	/* Avoid from main thread to finsh in the middle of deltion task acceleration */
	s_IsDelTaskAccelerationFinished = 0;	
	while(Continue()){
		if(XI64GE(&s_NextOffset, &s_MaxOffset2Cut)){
			Sleep1();
		} else {
			status = XTVFS_FreeRange(s_Chandle, &offset, &cluster_size, &zero, &s_NextOffset);
			deletionCount++;
			CU_ASSERT(XTVFS_SUCCEED == status); 
			printf("\n cut offset = 0x%s", XI64ToChar(&offset));
			offset=s_NextOffset;
			XI64Add(&s_NextOffset, &s_NextOffset, &cluster_size);
			if ((deletionCount % 100) == 0) {
				/* We want to avoid from overflow of deletion task's stack, 
					so we have to clean its stack */
				 WaitForDeletionTask();
			}
		}
	}
	
	/* Let the deletion task finish */	
	WaitForDeletionTask();
	s_IsDelTaskAccelerationFinished = 1;
	printf("CutFunc() End\n");
	return 0;
}

static void CreateProcess(void)
{
#ifdef FUSION
	int				res;
	pthread_t       thread;
	res = pthread_create(&thread, 0, CutFunc, 0);
	CU_ASSERT_FATAL(res == 0);
#else
	unsigned long  	cut_process_handle;
	X_NDS_OS_CreateProcess("Cutter", CutFunc,4, 6000, 1, 1, &cut_process_handle);
#endif
}
/**
 @brief Simulate Review Buffer.  Test has two threads, one writes to the file, the other one cuts
 	with XTVFS_FreeRange.  Make sure the write succeeds.
 @return  Always 1
 @ingroup General_Tests
*/
int RbTest(void)
{
	char filename[] = "A.STR";
	xtvfsFile 		whandle;
	char 			*buffer, buf[1024];
	int				written;
	XI64            write_offset, max_size, size, max_offset;
	XTVFSSTATUS		status;

	s_IsDelTaskAccelerationFinished = 0;
	XI64SetLong(&s_MaxOffset, 0, 1);
	XI64SetLong(&s_MaxOffset2Cut, 0, 0);
	XI64ShiftL(&s_MaxOffset, &s_MaxOffset, 30); //1 GB
	status = XFS_Open(filename,XFS_MODE_RDWR |  XFS_MODE_VFS | XFS_MODE_CREATE | XFS_MODE_TRUNCATE, 0,&whandle);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	status = XFS_Open(filename,XFS_MODE_RDWR |  XFS_MODE_VFS, 0,&s_Chandle);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	buffer = (char*)((((unsigned long)&buf[0] + 511) / 512) * 512 );
	XI64SetLong(&write_offset, 0, RECORD_SIZE - 512);
	XI64SetLong(&max_size, 0, 3008 * 512 * 10);
	CreateProcess();
	while(Continue()){
		XTVFS_Seek(whandle, &write_offset, XFS_SEEK_MODE_CUR, &max_offset);
		written = XTVFS_Write(whandle,buffer, 512, 0);
		s_MaxOffset2Cut = max_offset;
		CU_ASSERT_FATAL(written == 512);
		XI64Sub(&size, &s_MaxOffset2Cut, &s_NextOffset);
		if(XI64GE(&size, &max_size)){
			Sleep1();
		}
	}	

	/* Wait for deletion task acceleration to finish in the "cut" thread */
	while (!s_IsDelTaskAccelerationFinished){
		Sleep1();
	}		

	status = XTVFS_Close(whandle);
	CU_ASSERT(XTVFS_SUCCEED == status); 
	status = XTVFS_Close(s_Chandle);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	status = XTVFS_Delete(filename);
	CU_ASSERT(XTVFS_SUCCEED == status); 

	printf("RbTest() End\n");

	return 1; 	
}

void WaitForDeletionTask(void)
{
#ifdef FUSION
	WaitFreeSpaceTaskEnd("A:");
#else
	XTVFS_TASK_AccelerateDeletionTask();
#endif
}


