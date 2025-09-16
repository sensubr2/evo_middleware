/*****************************************************************************\
  Copyright (C) 2004  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Extent In/Out utilities (Requests and Releases Extent semaphore).
      Make sure to uese them always before using the extent data.   
	  
   Project:		XTV
   Module:		XTVFS
   File:		PushSem.c

  ===========================================================================
  VSS file:    $Workfile: PushSem.c $    $Revision: 14 $
  VSS last change:    $Author: Obeneliy $    $Date: 15/04/04 15:38 $    $Modtime: 15/04/04 15:38 $
  
\*****************************************************************************/
typedef int THIS_DEFINE_IS_ONLY_TO_AVOID_A_WARNING_ABOUT_AN_EMPTY_FILE;
#ifdef XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE
/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <string.h>

/* project include files */
#include "xtvdisk.h"
#include "pushsem.h"
#include "xtvporting.h"
#include "xporting.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define PUSH_SEMAPHORES_MAX_COUNT 10 +MAX_NUM_PHYS_PARTS
/* Ofer : The code must be reviewed before using more than one Push semaphore !!!!! */

typedef struct push_semaphore
{
	void*			Semaphore;    /* Pointer (handle) to the OS semaphore */
	unsigned long	UsingTask;    /* Current task that uses the semaphore */
	PSYSTEM_USER	WaitingTask;  /* Highest priority Waiting Task */
}
PUSH_SEMAPHORE;

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/*****************************************************************************\
  \Variables
\*****************************************************************************/
static int    s_SemCount  = 0;    /* Number of defined push semaphores */
static PUSH_SEMAPHORE s_PushSemaphore[PUSH_SEMAPHORES_MAX_COUNT];
static void*  s_Semaphore = 0;	  /* psem->UsingTask protection semaphore */

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/
/*===========================================================================*/


/*===========================================================================*/
int PushSemCreate(PushSem *psemHandle)
/*!<
  \Description: Creates a new Push semaphore.
  \Parameters:  
		\- psemHandle : out, Pointer (handle) to the Push semaphore.
  \Returns: 1 if semaphore was successfully created, 0 if not.
\*===========================================================================*/
{
	int res;
	/* If the internal semaphore (which protects the Push code) was not created yet, create it */
	if(!s_Semaphore) {
		res = X_NDS_OS_CreateSemaphore(&s_Semaphore, 1);
		if(res != X_NDS_OS_STATUS_OK) {
			XDBG_Printf(" SZ@NDS  PushSemCreate: X_NDS_OS_CreateSemaphore failed res = %u\n", res);
			return 0;
		}
	}
    /* If there are too many push semaphores, exit with error */
	if(s_SemCount >= PUSH_SEMAPHORES_MAX_COUNT)
		return 0;
	/* Create a regular semaphore through the RTOS, and update all the Push semaphores fields
	   in the Push semaphore structure */
	res = X_NDS_OS_CreateSemaphore(&s_PushSemaphore[s_SemCount].Semaphore, 1);
	if(res != X_NDS_OS_STATUS_OK)
		return 0;
	s_PushSemaphore[s_SemCount].UsingTask = 0;
	s_PushSemaphore[s_SemCount].WaitingTask = 0;
	/* Return pointer (handle) to the Push semaphore to the caller */
	*psemHandle = (PushSem)&(s_PushSemaphore[s_SemCount]);
	/* Update number of created Push semaphores */
	s_SemCount++;
	return 1;
}
/*===========================================================================*/
int PushSemRelease (PushSem sem_handle)
/*!<
  \Description: Releases the Push semaphore (and therefore allows another task to continue executing)
  \Parameters:  
		\- psemHandle : in, Pointer (handle) to the Push semaphore to be released.
  \Returns: 1 if semaphore was successfully released, 0 on error.
\*===========================================================================*/
{
	PUSH_SEMAPHORE* psem = (PUSH_SEMAPHORE*)sem_handle;
	unsigned long task = psem->UsingTask;
	int res ;
	PSYSTEM_USER puser = get_system_user();

#ifdef DEBUG_SEMA
		XDBG_Printf("SZ@NDS  PushSemRelease using: %u, priority %d \n", task, puser->priority);
#endif

    /* Request for the internal semaphore, to exclusive lock the execution of the following 
		commands */
	res = X_NDS_OS_RequestSemaphore(s_Semaphore);
	/* Release the Push semaphore : */
	/* 1. Clear using task filed */   
	psem->UsingTask = 0;
	/* 2. Release the Push RTOS semaphore */
	res = X_NDS_OS_ReleaseSemaphore(psem->Semaphore);
	/* Release the internal semaphore */
	res = X_NDS_OS_ReleaseSemaphore(s_Semaphore);
    /* 3. If the task was priority boosted, restore it original priority now */
	if(puser->priority != ORIGINAL_PRIORITY)
		PrioritySet(task, puser->priority);
	return X_NDS_OS_STATUS_OK == res;
}
/*===========================================================================*/
int PushSemRequest (PushSem sem_handle)
/*!<
  \Description: Requests the Push semaphore, for exclusive execution of the task. 
    If the semaphore is not available, the task is suspended until the semaphore released by
	other task.
  \Parameters:  
		\- psemHandle : in, Pointer (handle) to the requested Push semaphore.
  \Returns: 1 if semaphore was successfully acquired, 0 on error.
\*===========================================================================*/
{
	PUSH_SEMAPHORE* psem = (PUSH_SEMAPHORE*)sem_handle;
	int res;
	int			using_priority;
	PSYSTEM_USER puser = get_system_user();

    /* If the priority of the requested task is its original priority (which marked as (-1)),
	   get the real priority */
	if(puser->priority == ORIGINAL_PRIORITY)
		puser->priority = XTV_OS_PriorityGet(puser->task_handle);
	/* Request for the internal semaphore, to exclusive lock the execution of the following 
		commands */
	res = X_NDS_OS_RequestSemaphore(s_Semaphore);
#ifdef DEBUG_SEMA
		XDBG_Printf("SZ@NDS  PushSemRequest requesting: %u, priority %d \n", puser->task_handle, puser->priority);
#endif
    /* If Push semaphore is in use, get the priority of the task using it */
	if(psem->UsingTask) {
		using_priority = XTV_OS_PriorityGet(psem->UsingTask);
#ifdef DEBUG_SEMA
		XDBG_Printf("SZ@NDS  PushSemRequest using: %u, priority %d \n", psem->UsingTask, using_priority);
#endif
		/* Check if the priority of the requested task is higher than the priority of the using task */
		if(XTV_OS_PriorityHigher(puser->priority, using_priority)) {
			/* Yes, priority boosting is required. Set the using task priority to the priority of the
			    requested task */
			PrioritySet(psem->UsingTask, puser->priority);
			/* Put the requested task in the highest priority waiting task */
			psem->WaitingTask = puser;
#ifdef DEBUG_SEMA
			XDBG_Printf(" SZ@NDS  PushSemRequest It is higher - push. requesting task: %d, priority: %d, Holding task %d, priority: %d\n",
			puser->task_handle, puser->priority, psem->UsingTask, using_priority);
#endif
		}
	}
	else	
		/* Push semaphore is not in use. The requested task can get the semaphore, but note
		   that is could not get CPU time (to set psem->UsingTask).
           Save the task ID in the Push semaphore waiting filed if it is empty, or if the priority
		   of the requested task is higher than the priority of the current waiting task */
		if(!psem->WaitingTask || XTV_OS_PriorityHigher(puser->priority, psem->WaitingTask->priority)){
			psem->WaitingTask = puser;
		}
    /* Release the internal semaphore */
	res = X_NDS_OS_ReleaseSemaphore(s_Semaphore);
	/* Part of the RTOS, gives the semaphore as soon it is released to the highest priority waiting task.
	   It can cause to priority inversion situation if the high priority task which released the
	   semaphore needs it again.
	   We try here to return the semaphore to the high priority task, if the low priority task
	   which got the semaphore did not have CPU time to use it */
	for(;;){
		/* Request for the Push semaphore from the RTOS (from the RTOS point of view, it is a regular semaphore */
		res = X_NDS_OS_RequestSemaphore(psem->Semaphore);
		/* The caller task got the semaphore. If no other task is waiting for the semaphore, or the priority of the 
		   highest priority waiting task is lower than the priority of the caller task, exit the loop and use it */
		if((!psem->WaitingTask) || !XTV_OS_PriorityHigher(psem->WaitingTask->priority, puser->priority)) 
			break;
		/* We have a situation of priority inversion : a higher priority task is waiting to the semaphore, which
		   a lower priority task got. The lower priroity task will release the semaphore, and therefore will give 
		   it to the higher priority waiting task. */
#ifdef DEBUG_SEMA
		XDBG_Printf("SZ@NDS  PushSemRequest high requesting: %u, priority %d \n", puser->task_handle, puser->priority);
		XDBG_Printf("SZ@NDS  PushSemRequest high priority process is waiting - give him the semaphore: %u, priority %d \n", 
			psem->WaitingTask->task_handle, psem->WaitingTask->priority);
#endif
		/* Request for the internal semaphore, to exclusive lock the execution of the following 
		commands */
		res = X_NDS_OS_RequestSemaphore(s_Semaphore);
		/* Clear semaphore using task filed */
		psem->UsingTask = 0;
		/* Put the lower priority task as the current known highest prioority waiting task */
		psem->WaitingTask = puser;
		/* Release the internal semaphore */
		res = X_NDS_OS_ReleaseSemaphore(s_Semaphore);
		/* Release the Push semaphore */
		res = X_NDS_OS_ReleaseSemaphore(psem->Semaphore);
		/* Restore the task original priority */
		PrioritySet(puser->task_handle, puser->priority);
	}
	/* We got the Push semaphore.
	   Request for the internal semaphore, to exclusive lock the execution of the following 
		commands */
	res = X_NDS_OS_RequestSemaphore(s_Semaphore);
	/* Set the Push semaphore using task filed to the current task handle */
	psem->UsingTask = puser->task_handle;
	/* If the current task is also on the waiting list, clear it */
	if(psem->WaitingTask == puser)
		psem->WaitingTask = 0;
    /* Release the internal semaphore */
	res = X_NDS_OS_ReleaseSemaphore(s_Semaphore);
#ifdef DEBUG_SEMA
		XDBG_Printf(" SZ@NDS  PushSemRequest got: %u, priority %d \n", puser->task_handle, puser->priority);
#endif
	return X_NDS_OS_STATUS_OK == res;
}


#endif
/* #ifdef XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE */



