/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: Extent In/Out utilities (Requests and Releases Extent semaphore).
      Make sure to uese them always before using the extent data.   
	  
   Project:		XTV
   Module:		XTVFS
   File:		ExtInOut.c

  ===========================================================================
  VSS file:    $Workfile: ExtInout.c $    $Revision: 11 $
  VSS last change:    $Author: Obeneliy $    $Date: 15/04/04 15:03 $    $Modtime: 15/04/04 15:03 $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#ifndef __KERNEL__
#include <assert.h>
#endif/* __KERNEL__*/

/* project include files */
#include "xtvporting.h"
#include "pushsem.h"
#include "xtvfs.h"
#include "extmanager.h"
#include "extent.h"


/*****************************************************************************\
  \Definitions
\*****************************************************************************/
#define BAD_HANDLE	((void*)-1)

/*****************************************************************************\
  \Constants
\*****************************************************************************/

/* version string_for WHAT.COM */
/*static const char *VersionString = "@(#)XXX_TEMPLATE: version 1.00a "__DATE__" " __TIME__;*/


/*****************************************************************************\
  \Variables
\*****************************************************************************/
PushSem s_ExtSemHandle = BAD_HANDLE;

#ifdef EXT_INOUT
static int	s_SemCount = 10;
static unsigned long s_t = 0;
#endif

#ifndef EXT_INOUT
void ExtInOutStart(void)
{
	return;
}
void ExtIn(void)
{
	return;
}
void ExtOut(void)
{
	return;
}
#else

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ExtInOutStart()
/*!<
  \Description: Creates the extent semaphore, and init its environment variables.
  \Parameters:  None.
  \Returns: None.
\*===========================================================================*/
{
	int res;

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: ExtInOutStart started\n");
#endif   	 
	/* Check if the extent semaphore is already defined from some reseaon */
	if(BAD_HANDLE == s_ExtSemHandle) {
		/* If XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE => create Priority Boost Semahpore */
#ifdef XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE
		res	= PushSemCreate (&s_ExtSemHandle);
		if(!res)
			XDBG_Printf("\nSZ@NDS ExtInOutStart: PushSemCreate failed\n");
#else /* XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE not defined => create regular Semaphore */
	res	= X_NDS_OS_CreateSemaphore (&s_ExtSemHandle, 1);
	if(X_NDS_OS_STATUS_OK != res)
		XDBG_Printf("\nSZ@NDS ExtInOutStart: X_NDS_OS_CreateSemaphore failed\n");
#endif /* XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE */
        /* Init semaphore counter to 1 (meaning only 1 semaphore is available) */
		s_SemCount = 1;
	}
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: ExtInOutStart finished\n");
#endif   	
}
/*===========================================================================*/
void ExtIn()
/*!<
  \Description: Requests the extent semaphore. 
  \Parameters:  None.
  \Returns: None.
\*===========================================================================*/
{
	int res;
   
#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: ExtIn started\n");
#endif   	
	/* If semaphore is not exist, exit with error message */
	if(BAD_HANDLE == s_ExtSemHandle) {
		XDBG_Printf("\nSZ@NDS ExtIn: Non initialised \n");
		return;
	}
    /* If DEBUG_SEMA (debug semaphores), print debug information */
#ifdef DEBUG_SEMA
	if(s_t == X_NDS_OS_Get_Task_Handle()) {
		XDEBUG_WARNING_0(0u,"SZ@NDS !!! ExtIn: The same task handle !!! ");
		return;
	}
	XDBG_Printf("\nSZ@NDS ExtIn:\n");
#endif /*DEBUG_SEMA*/

#ifdef XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE
	/* If XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE => Request the Priority Boost Semahpore */
	res = PushSemRequest(s_ExtSemHandle);
	if(!res)
		XDBG_Printf("\nSZ@NDS ExtIn: PushSemRequest failed\n");
#else /* XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE not defined => request the regular Semaphore */
    res = X_NDS_OS_RequestSemaphore (s_ExtSemHandle);
	/* If DEBUG_SEMA (debug semaphores), print debug information */
#ifdef DEBUG_SEMA
    s_t = X_NDS_OS_Get_Task_Handle();
	XDBG_Printf(" <<<\n");
#endif /* DEBUG_SEMA */
    /* Validate we get the regular semaphore */
	if(X_NDS_OS_STATUS_OK != res)
		XDBG_Printf("\nSZ@NDS ExtIn: X_NDS_OS_RequestSemaphore failed\n");
#endif /* XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE */
    /* If the semaphore counter is more than 1, print error message */
	if(s_SemCount != 1)
		XDBG_Printf("\nSZ@NDS ExtIn: s_SemCount = %d != 1\n", s_SemCount);
	/* Decrease number of available semaphores */
	s_SemCount--;

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: ExtIn finished\n");
#endif   	
}
/*===========================================================================*/
void ExtOut()
/*!<
  \Description: Releases the extent semaphore. 
  \Parameters:  None.
  \Returns: None.
\*===========================================================================*/
{
	int res;

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: ExtOut started\n");
#endif   	
	/* If semaphore is not exist, exit with error message */
	if(BAD_HANDLE == s_ExtSemHandle) {
		XDBG_Printf("\nSZ@NDS ExtOut: Non initialised \n");
		return;
	}
	/* If semaphore counter is not zero (meaning semaphore is used, print error message */
	if(s_SemCount != 0)
		XDBG_Printf("\n SZ@NDS ExtOut:s_SemCount = %d != 0\n", s_SemCount);
	/* Increase the number of semaphores available */
	s_SemCount++;
	s_t = 0;

#ifdef XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE
	/* If XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE => Release the Priority Boost Semahpore */
	res = PushSemRelease (s_ExtSemHandle);
	if(!res)
		XDBG_Printf("\n SZ@NDS ExtOut: PushSemRelease failed \n");
#else /* XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE not defined => Release the regular Semahpore */
    res = X_NDS_OS_ReleaseSemaphore (s_ExtSemHandle);
    /* If DEBUG_SEMA : print debug information */
#ifdef DEBUG_SEMA
    XDBG_Printf("\nSZ@NDS ExtOut: >>>\n");
#endif /* DEBUG_SEMA */
    /* Validate we releases the regular semaphore */
    if(X_NDS_OS_STATUS_OK != res)
		XDBG_Printf("\n SZ@NDS ExtOut: X_NDS_OS_ReleaseSemaphore failed \n");
#endif /* XTVSER_FEATURE_XTVFS_PUSH_SEMAPHORE */

#ifdef XTVFS_FULL_DEBUG
	XDBG_Printf("\nOB@NDS: ExtOut finished\n");
#endif   	

}
#endif   /* INOUT */
