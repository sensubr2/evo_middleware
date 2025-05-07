/*
 * Copyright Notice:
 * Copyright Elmic Systems Japan 1997, 1998
 * Copyright Treck Incorporated 1997, 1998
 * No portions or the complete contents of this file may be copied or 
 * distributed in any form (including but not limited to printed or electronic
 * forms) without the expressed written consent of Treck Incorporated OR
 * Elmic Systems.  Copyright laws and International Treaties protect the 
 * contents of this file.  Unauthorized use is prohibited.  All rights 
 * reserved.
 *
 * Description: Kernel Hooks for uC/OS
 *              NOTE: This File is intended to be modified by the user
 *                    In order to add a new operating system
 * Filename: trucos.c
 * Author: Paul
 * Date Created: 11/10/97
 *
 * Modification History
 * Author:
 * Description:
 *
*  Project Name        : Core 3.5
*  Task/Module Name    : Treck IP stack
*  File Name           : trucos.c
*  Author              : Ian Walker
*  Originated          : 25th September 2001
*
*  Description         : Kernel Hooks for uC/OS

*                        
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  
*  $Revision:   1.12  $$Author:   prakashk  $$Date:   Dec 26 2006 12:48:38  $
*
******************************************************************************
 */ 
/* Ansi Includes */
#include <stdio.h>
#include <stdlib.h>

/* General Includes */
#include "type.h"
#include "ucos.h"

/* Api Includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apixdbg.h"

/* Intermodule Includes */
#include "coredbg.h"

/* Intramodule Includes */
#include "trsocket.h"


static char tlUcosErrorFunction[80];
static char tlUcosErrorType[80];
static char tlUcosWarnFunction[80];
static char tlUcosWarnType[80];



#define TM_KERN_OKAY   0
#define TM_KERN_ERROR -1

#ifndef TM_USE_SHEAP
OS_EVENT TM_FAR * tlMallocSemaphorePtr;
#endif /* TM_USE_SHEAP */

#ifdef DEBUG_STRINGS_TO_RS232
extern void SendRs232Info(UBYTE *debug_str);
#endif

void tfKernelInitialize(void)
{
#ifndef TM_USE_SHEAP
    tlMallocSemaphorePtr = OSSemCreate(1);
#endif /* TM_USE_SHEAP */
}

/*
 * Yields the CPU to another task - under uC/OS this function does nothing
 * because of uC/OS's priority structure.
 */
void tfKernelTaskYield(void)
{
    return;
}


/* 
 * Report an Error
 */
void tfKernelError(char TM_FAR *functionName, char TM_FAR *errorMessage)
{
    char TM_FAR *ptr;

#ifdef DEBUG_STRINGS_TO_RS232
    SendRs232Info((UBYTE*)errorMessage); 
#else
    TRECK_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "tfKernelError", "%s", errorMessage));
#endif

    ptr = tlUcosErrorFunction;
    while (*functionName)
    {
        *ptr++ = *functionName++;
    }
    ptr = tlUcosErrorType;
    while (*errorMessage)
    {
        *ptr++ = *errorMessage++;
    }

    tm_thread_stop;
}

void tfKernelWarning(char TM_FAR *functionName, char TM_FAR *warnMessage)
{
    char TM_FAR *ptr;

    ptr = tlUcosWarnFunction;
    while (*functionName)
    {
        *ptr++ = *functionName++;
    }
    ptr = tlUcosWarnType;
    while (*warnMessage)
    {
        *ptr++ = *warnMessage++;
    }
}

/*
 * Allocate a memory block of size from the kernel
 */

/* 
 * Since uC/OS does not provide a heap, we use the 'C' library call.
 */
void TM_FAR *tfKernelMalloc(unsigned size)
{
#ifdef TM_USE_SHEAP
    return tfSheapMalloc(size);
#else /* !TM_USE_SHEAP */
    void TM_FAR * allocPtr;
    UBYTE         kernelError;

    OSSemPend(tlMallocSemaphorePtr, 0, &kernelError);
    if (kernelError != OS_NO_ERR)
    {
        tfKernelError( "tfKernelPendCountSem",
                       "Unable to Pend on uC/OS Semaphore");
        tm_thread_stop;
    }
    allocPtr = NULL; /* APIMalloc(size); cannot be used by core tasks */
    kernelError = OSSemPost(tlMallocSemaphorePtr);
    if (kernelError != OS_NO_ERR)
    {
        tfKernelError( "tfKernelPendCountSem",
                       "Unable to Post on uC/OS Semaphore");
        tm_thread_stop;
    }
    return allocPtr;
#endif /* TM_USE_SHEAP */
}

/*
 * Since uC/OS does not provide a heap, we use the 'C' library call.
 */

void tfKernelFree(void TM_FAR *memoryBlockPtr)
{
#ifdef TM_USE_SHEAP
    tfSheapFree(memoryBlockPtr);
#else /* !TM_USE_SHEAP */
    UBYTE         kernelError;

    OSSemPend(tlMallocSemaphorePtr, 0, &kernelError);
    if (kernelError != OS_NO_ERR)
    {
        tfKernelError( "tfKernelPendCountSem",
                       "Unable to Pend on uC/OS Semaphore");
        tm_thread_stop;
    }
    /* APIFree(memoryBlockPtr); cannot be used by core tasks */
    kernelError = OSSemPost(tlMallocSemaphorePtr);
    if (kernelError != OS_NO_ERR)
    {
        tfKernelError( "tfKernelPendCountSem",
                       "Unable to Post on uC/OS Semaphore");
        tm_thread_stop;
    }
#endif /* TM_USE_SHEAP */
    return;
}


/*
 * Stop all other calls into Treck by 
 * a kernel context switch
 */
void tfKernelSetCritical()
{
    OSEnterCritical();
}

/*
 * Resume normal operation (from tfKernelSetCritical)
 */
void tfKernelReleaseCritical()
{
    OSExitCritical();
}

/*
 * Create a counting semaphore
 */
int tfKernelCreateCountSem(ttUserGenericUnionPtr countingSemaphore)
{
    OS_EVENT TM_FAR *semaphorePtr;
    int             retCode;
    
    retCode=TM_KERN_OKAY;
    

    /* Initialize the semaphore to zero */
    semaphorePtr =  OSSemCreate(0);
    if (semaphorePtr != (OS_EVENT TM_FAR *)0)
    {
        countingSemaphore->genVoidParmPtr = (void TM_FAR *)semaphorePtr;
    }
    else
    {
        tfKernelError( "tfKernelCreateCountSem",
                       "Unable to Create uC/OS Semaphore");
    }
    return retCode;
}


/*
 * Wait on a counting semaphore
 */
int tfKernelPendCountSem(ttUserGenericUnionPtr countingSemaphore)
{
    UBYTE   kernelError;
    int     retCode;

    retCode=TM_KERN_OKAY;
    OSSemPend( (OS_EVENT TM_FAR *)countingSemaphore->genVoidParmPtr, 0,
               &kernelError);
    if (kernelError != OS_NO_ERR)
    {
        tfKernelError( "tfKernelPendCountSem",
                       "Unable to Pend on uC/OS Semaphore");
    }
    return(retCode);
}

/*
 * Resume waiting tasks on a counting semaphore
 */
int tfKernelPostCountSem(ttUserGenericUnionPtr countingSemaphore)
{
    UBYTE   kernelError;
    int     retCode;
	

    retCode=TM_KERN_OKAY;
    kernelError = OSSemPost((OS_EVENT TM_FAR *)countingSemaphore->genVoidParmPtr);
    if (kernelError != OS_NO_ERR)
    {
        tfKernelError( "tfKernelPendCountSem",
                       "Unable to Post on uC/OS Semaphore");
    }

    return(retCode);
}

/*
 * Delete a counting semaphore
 */
int tfKernelDeleteCountSem(ttUserGenericUnionPtr countingSemaphore)
{
    countingSemaphore=countingSemaphore;
    /* No uC/OS facility to delete a semaphore */
    return(TM_KERN_OKAY);
}

/*
 * Create an event structure for pend/post from an ISR
 */
void tfKernelCreateEvent(ttUserGenericUnionPtr eventPtr)
{
    OS_EVENT TM_FAR *semaphorePtr;
    
    /* Initialize the semaphore to zero */
    semaphorePtr =  OSSemCreate(0);
    if (semaphorePtr != (OS_EVENT TM_FAR *)0)
    {
        eventPtr->genVoidParmPtr = (void TM_FAR *)semaphorePtr;
    }
    else
    {
        tfKernelError( "tfKernelCreateIsrEvent",
                       "Unable to Create uC/OS Semaphore");
        tm_thread_stop;
    }
}

/*
 * Wait on an Event from an ISR
 */
void tfKernelPendEvent(ttUserGenericUnionPtr eventPtr)
{
    UBYTE   kernelError;

    OSSemPend((OS_EVENT TM_FAR *)eventPtr->genVoidParmPtr, 0, &kernelError);
    if (kernelError != OS_NO_ERR)
    {
        tfKernelError( "tfKernelPendIsrEvent",
                       "Unable to Pend on uC/OS Semaphore");
        tm_thread_stop;
    }
}


/*
 * Resume waiting tasks that ware waiting on this event.  One of these
 * functions is called from an ISR, the other from a task.  In uC/OS, the
 * call is the same (OSSemPost).
 */
void tfKernelIsrPostEvent(ttUserGenericUnionPtr eventPtr)
{
    UBYTE   kernelError;

    kernelError = OSSemPost((OS_EVENT TM_FAR *)eventPtr->genVoidParmPtr);
    if (kernelError != OS_NO_ERR)
    {
        tfKernelError( "tfKernelPostIsrEvent",
                       "Unable to Post on uC/OS Semaphore");
    }
    return;
}

void tfKernelTaskPostEvent(ttUserGenericUnionPtr eventPtr)
{
    UBYTE   kernelError;

    kernelError = OSSemPost((OS_EVENT TM_FAR *)eventPtr->genVoidParmPtr);
    if (kernelError != OS_NO_ERR)
    {
        tfKernelError( "tfKernelPostIsrEvent",
                       "Unable to Post on uC/OS Semaphore");
    }
    return;
}

