/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Simulation of simultaneus :
  1.Revue buffer recording (with cuts) and 
  2.Regular  recording/deletion.

  Every task has it's own process. Busy time calculated

  ===========================================================================
  VSS file:    $Workfile: MultyStreamSimulTest.c $    $Revision: 4 $
  VSS last change:    $Author: Obeneliy $    $Date: 18/03/04 12:49 $    $Modtime: 18/03/04 12:37 $
  
\*****************************************************************************/


/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h> 
#include <time.h>
#include <malloc.h>
#include <pthread.h> 
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/times.h>
#include <sys/time.h>
#include <string.h>

/* project include files */
#include "xtvfsapi.h"
#include "xtvfstest.h"
#include "TestXtvfs.h"
#include "multi_threads_auxiliaries.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#ifndef TRUE
#define TRUE  1
#define FALSE 0
#endif

#define X_FIRST_PROCESS_HANDLE           100
#define X_NDS_OS_STATUS_OK               0
#define X_NDS_OS_STATUS_FAIL             1
#define TEST_TIME				600000
#define XtvfsRecordPeriod		 300
#define XtvfsRbRecordPeriod		 300
#define XtvfsCutPeriod			 300	
#define MAX_CUT_SECTORS			 (512 * 3008)	
#define MAX_CUT_SIZE			 (MAX_CUT_SECTORS * 512)	
#define LOOP_COUNT				10
#define MAX_FILES				4

typedef void (*TASK)(void* ); 
/*static const unsigned long	TaskName##Period = 2000;								\*/
/*		if(0){											\*/


/* common task, request semaphore, message, calls specific task sends report message and waits forever to keep it message loop */
#define COMMON_TASK(TaskName, Number)													\
static unsigned long		TaskName##Number##TotalTime = 0, TaskName##Number##Count = 0;		\
static void TaskName##Number(void * dummy)										\
{																				\
	unsigned long task_start_time, start_time, current_time = 0, delta;					\
	int				i, b_end;													\
	XDBG_Printf("\n +++++ %s started ", #TaskName#Number);								\
	task_start_time = 0;											\
	current_time			= task_start_time;											\
	for(i = 0; i < LOOP_COUNT; i++){											\
		start_time = 0;											\
		b_end = TaskName##Body(i == (LOOP_COUNT - 1), Number);							\
		if(b_end)																\
			break;																\
		current_time = 1;												\
		if(current_time >= start_time)													\
			delta = current_time - start_time;											\
		else																	\
			delta = (0xFFFFFFFF - start_time) + current_time +1;						\
		TaskName##Number##TotalTime += delta;											\
		TaskName##Number##Count++;														\
	}																			\
	MTTSTAUX_ReleaseSemaphore(EndSemaphore);										\
	XDBG_Printf("\n +++++ %s%d finished ", #TaskName, Number);							\
}


/*																				\
		if(delta < TaskName##Period){											\
			X_NDS_OS_Time_Delay(1);												\
			time = 2;											\
		}																		\
static void TaskName##Report(void)												\
{																				\
	if(TaskName##Count > 0){													\
		XDBG_Printf("\n " #TaskName" av. time = ");								\
		XDBG_Printf("%d ", TaskName##TotalTime / TaskName##Count);				\
	}																			\
}
*/
#define DebugOut printf
#define ErrorOut printf
/*****************************************************************************\
  \Constants
\*****************************************************************************/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static void			*EndSemaphore = 0;										
static void			*PlaySemaphore[MAX_FILES];
static xtvfsFile	srhandle[MAX_FILES], swhandle[MAX_FILES];
static XI64			s_WriteSize, s_PlayOffset[MAX_FILES];
static unsigned long	RecordtaskHandle[MAX_FILES], PlayTaskHandle[MAX_FILES];
static char s_buf_orig[1024*3008+512] ;
static char * s_buf ; 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int RecBody(int b_last, int i);
static int PlayBody(int b_last, int i);
static void WriteFile(xtvfsFile handle);
static void StreamTestFinish(int i);
static int Stream2Test(int i);

/*****************************************************************************\
  \STUBS Functions !!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!!
\*****************************************************************************/
static p_sema_t* PSemaphoreCreate(int val)
{
	p_sema_t* sem;
	pthread_mutexattr_t attr;
	pthread_condattr_t  wait_attr;

	sem = (p_sema_t*) malloc(sizeof(p_sema_t));
	if(!sem) return NULL;

	/* Create mutex */
	pthread_mutexattr_init(&attr);
	if(pthread_mutex_init(&(sem->mutex), &attr) != 0)
	{
		pthread_mutexattr_destroy(&attr);
		free(sem);
		return NULL;
	}

	/* Create conditional variable for waiting */
	pthread_condattr_init(&wait_attr);
	if(pthread_cond_init(&(sem->wait), &wait_attr) != 0)
	{
		pthread_mutexattr_destroy(&attr);
		pthread_condattr_destroy(&wait_attr);
		free(sem);
		return NULL;
	}

	/* Set semaphore value */
	sem->semval = val;

	/* Clean up */
	pthread_mutexattr_destroy(&attr);
	pthread_condattr_destroy(&wait_attr);

	return sem;
}

/**************************************************
 *   X_NDS_OS_CreateSemaphore
 **************************************************
 * Is called to create semaphore required by used OS.
 * Stores data in format allows access to semaphore using sem_handle
 **************************************************
 * Parameters: sem_handle - pointer to created semaphore.
 *             init_val   - value of semaphore ??counter?? in init time.
 *                            0 - create semaphore as locked.
 **************************************************

 *  Return values:
 *  X_NDS_OS_STATUS_OK    - if semaphore was successfully created
 *  X_NDS_OS_STATUS_FAIL  - if semaphore was not created for any reason.
 */

static int X_NDS_OS_CreateSemaphore (void **sem_handle, int  init_val)
{
	DebugOut("X_NDS_OS_CreateSemaphore(%p, %i)\n", sem_handle, init_val);

	*sem_handle = PSemaphoreCreate(init_val);
	if(!(*sem_handle)) return X_NDS_OS_STATUS_FAIL;
	DebugOut("X_NDS_OS_CreateSemaphore(%p, %i) -> %lu\n", sem_handle, init_val, *((unsigned long*)sem_handle));
	return X_NDS_OS_STATUS_OK;
}

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
COMMON_TASK(Rec, 0)
COMMON_TASK(Rec, 1)
COMMON_TASK(Rec, 2)
COMMON_TASK(Rec, 3)


COMMON_TASK(Play, 0)
COMMON_TASK(Play, 1)
COMMON_TASK(Play, 2)
COMMON_TASK(Play, 3)


static TASK XtvfsRecordTask[MAX_FILES]	= {Rec0, Rec1, Rec2, Rec3}; 
static TASK XtvfsPlayTask[MAX_FILES]	= {Play0, Play1, Play2, Play3}; 
static int  first_init[MAX_FILES] = {1}; 
static int  init_flags = 1;

/**
 @brief  Simulates a number of Play Tasks and Record Tasks running at the same time.
 		 For fusion only.
 @return  Always 1
 @ingroup General_Tests
*/
int MultyStreamSimulationTest(void)
{
	XTVFSSTATUS			stat;
	int					res = 0, i, n_streams;
	
	stat = XTVFS_setCWD("A:");
	assert(!stat);

	if(init_flags){
		init_flags = 0;
		for(i = 0 ; i < MAX_FILES; i++){
			first_init[i] = 1;
		}
   
	}

	n_streams = MAX_FILES / 2;
	XI64SetLong(&s_WriteSize, 0, 3008);
	XI64ShiftL(&s_WriteSize, &s_WriteSize, 10);
	s_buf = (char *)((( ((int) s_buf_orig)/512)+1)*512) ; 
	if(!EndSemaphore){
		res = X_NDS_OS_CreateSemaphore (&EndSemaphore, 0);
		assert(!res);
	}
	
	for(i = 0; (i < n_streams) && !res; i++){
		res = Stream2Test(i);
	}

	/* wait for tests end */

	DebugOut("Waiting for tests to end...\n");
	for(i = n_streams * 2; i > 0; i--)
		MTTSTAUX_RequestSemaphore(EndSemaphore);

	DebugOut("Cleanup! \n");
	for(i = 0; (i < n_streams) && !res; i++)
		StreamTestFinish(i);

	DebugOut("Wait for free space task to end\n");
	res = WaitFreeSpaceTaskEnd("A:");
	assert(res);

	XDBG_Printf("\n +++++ StreamSimulationTest finished\n ");	
	return 1;
}

/*---------------------------------------------------------------------------*/
static void StreamTestFinish(int i)
/*
  \Description: close and delete files
  \Parameters: 
      \- i : file number
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	XTVFSSTATUS	stat;
	char		buf[16];

	stat = XTVFS_Close(swhandle[i]);
	assert(!stat);
	stat = XTVFS_Close(srhandle[i]);
	assert(!stat);
	sprintf(buf, "%s\\%d\\%d.STR","A:", i, i);
	XTVFS_Delete(buf);
	sprintf(buf, "%s\\%d", "A:",i);
	XTVFS_RmDir(buf);
}
/*---------------------------------------------------------------------------*/
static int Stream2Test(int i)
/*
  \Description: Start Record/play test 
  \Parameters: 
      \- i : test number
  \Returns: 
\*---------------------------------------------------------------------------*/
{
	char			        buf[16];
	int				        res;
	XTVFSSTATUS		        stat;

	XI64SetLong(&s_PlayOffset[i], 0, 0);
	sprintf(buf, "%s\\%d", "A:",i);
	stat = XTVFS_MkDir(buf);
        assert(!stat);
	sprintf(buf, "%s%d\\%d.STR", "A:",i, i);
	stat = XTVFS_Open(buf, XFS_MODE_RDWR | XFS_MODE_CREATE | XFS_MODE_TRUNCATE | XFS_MODE_VFS,0,&swhandle[i]);
	assert(!stat);
	stat = XTVFS_Open(buf, XFS_MODE_RD_ONLY | XFS_MODE_VFS, 0, &srhandle[i]);
	assert(!stat);
	if(first_init[i]){
		res = X_NDS_OS_CreateSemaphore (&PlaySemaphore[i], 0);
		assert(!res);
		sprintf(buf, "Rec%d", i);
		res = MTTSTAUX_CreateProcess(buf, XtvfsRecordTask[i], 4, 6000, 1, 1, &RecordtaskHandle[i]);
		assert(!res);
		sprintf(buf, "Play%d", i);
		res = MTTSTAUX_CreateProcess(buf, XtvfsPlayTask[i], 4, 6000, 1, 1, &PlayTaskHandle[i]);
		assert(!res);
		first_init[i] = 0;
	}
	return 0;
}


static int PlayBody(int b_last, int i)
{
	XI64			size = s_WriteSize, delta;

	int bytesRead;
	long high; 
	unsigned long low ; 
	XTVFSSTATUS			stat;

	XI64GetLong(&s_WriteSize,&high,&low); 
	stat = XTVFS_setCWD("A:");
	assert(!stat);
	DebugOut("Before request Semaphore in play\n") ; 
	MTTSTAUX_RequestSemaphore(PlaySemaphore[i]) ;
	DebugOut("After request Semaphore in play\n") ; 
	stat = XTVFS_Seek(srhandle[i],&s_PlayOffset[i],XFS_SEEK_MODE_SET, &delta) ; 
	stat = XTVFS_ReadEx(srhandle[i], s_buf , low, &bytesRead);
	assert(!stat || (stat == XTVFS_E_EOF));
	XI64Add(&s_PlayOffset[i], &s_PlayOffset[i], &size);
	return 0;
}

static int RecBody(int b_last, int i)
{
	int stat = XTVFS_setCWD("A:");
	assert(!stat);

	WriteFile(swhandle[i]);
	DebugOut("Before request Semaphore in rec\n") ;
	MTTSTAUX_ReleaseSemaphore(PlaySemaphore[i]);	 
	DebugOut("After request Semaphore in rec\n") ; 

	if(b_last) {
		MTTSTAUX_ReleaseSemaphore(PlaySemaphore[i]);	
	}
	return 0;
}

static void WriteFile(xtvfsFile handle)
{
	XTVFSSTATUS	stat;
	int		written ;
	unsigned long  low ; 
	long           high ; 

	XI64GetLong(&s_WriteSize, &high, &low); 
	stat = XTVFS_WriteEx(handle, s_buf,(int) low , &written);
	assert(!stat);
}




