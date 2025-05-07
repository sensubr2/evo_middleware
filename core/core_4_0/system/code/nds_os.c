/*****************************************************************************
*  Copyright (c) 2002  : NDS Ltd
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published, adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    VOD over IP
*  Task/Module Name    :    System
*  File Name           :    nds_os.c
*  Author              :    J Harish Prabhu
*  Originated          :    22 Jul 2005
*
*  Description         :    Operating Systems interface to VOD Client.
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  
*
******************************************************************************/
#if defined (IP_VOD_PLAYER_USED) && !defined (CDI)

/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "nds_os.h"
#include "coredbg.h"

/* Intramodule includes */
#include "initcore.h"

#ifdef BB_VOD_CLIENT_USED 
#define VOD_STR_STACK_SIZE        (CORE_BASIC_STACK_SIZE * 16)
#define VOD_CTRL_STACK_SIZE       (CORE_BASIC_STACK_SIZE * 16)

/* Stack space for VOD Streaming task */
static ULONG TaskVODStreamingStack[VOD_STR_STACK_SIZE / 4];

/* Stack space for VOD Control task */
static ULONG TaskVODControlStack[VOD_CTRL_STACK_SIZE / 4];

/*******************************************************************************
 *
 *  Function Name : NDSCreateVODStreamingTask
 *  Description   : Used by the VOD Client in order to create
 *                : a Streaming task.
 *                : Priority and Stack are decided by Core.
 *
 *  Parameters    : Input : FUNCPTR func - task function
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
SHORT NDSCreateVODStreamingTask (VODCALLBACK func)
{

    OS_STATUS status = OK;
 
    status = OSAddTask(func, VOD_STREAMING_PRIORITY,
                       TaskVODStreamingStack, VOD_STR_STACK_SIZE);
}

/*******************************************************************************
 *
 *  Function Name : NDSCreateVODControlTask
 *  Description   : Used by the VOD Client in order to create
 *                : a Control task.
 *                : Priority and Stack are decided by Core.
 *
 *  Parameters    : Input : FUNCPTR func - task function
 *
 *  Changes       :
 *  Returns       : STATUS
 *
 ******************************************************************************/
SHORT NDSCreateVODControlTask (VODCALLBACK func)
{
    OS_STATUS status = OK;
 
    status = OSAddTask(func, VOD_CONTROL_PRIORITY,
                       TaskVODControlStack, VOD_CTRL_STACK_SIZE);
    
}
#endif

/*******************************************************************************
 *
 *  Function Name : NDSTaskSynchronize
 *  Description   : 
 *                : Called by VOD Streaming and Control tasks for synchronization.
 *                : 
 *
 *  Parameters    : None
 *
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void NDSTaskSynchronize()
{
   UBYTE os_err;

   OSSemPend(task_sync_sem, 0, &os_err); 
   OSSemPost(task_sync_sem);
}

/*******************************************************************************
 *
 *  Function Name : NDSSemCreate
 *  Description   : Used to create a semaphore and initialising it 
 *                : with a given value
 *                : 
 *
 *  Parameters    : Input : USHORT value - initial value of semaphore
 *
 *  Changes       :
 *  Returns       : SEM_HANDLE
 *
 ******************************************************************************/
SEM_HANDLE NDSSemCreate (USHORT value)
{
    SEM_HANDLE handle = 0;
    
    handle = (SEM_HANDLE)OSSemCreate(value);

    return handle;
}

/*******************************************************************************
 *
 *  Function Name : NDSSemPend
 *  Description   : Used to pend on a semaphore until it is obtained
 *                : or a given timeout occurs
 *                : 
 *
 *  Parameters    : Input  : SEM_HANDLE sem  - initial value of semaphore
 *                    Input  : USHORT timeout  - time for which to pend
 *                    Output : UBYTE *err        - Error value
 *  Changes       :
 *  Returns       : void
 *
 ******************************************************************************/
void NDSSemPend (SEM_HANDLE sem, USHORT timeout, UBYTE *err)
{
    OSSemPend((OS_EVENT *)sem, timeout, err);
}

/*******************************************************************************
 *
 *  Function Name : NDSSemPost
 *  Description   : Used to post a semaphore
 *                : 
 *                : 
 *
 *  Parameters    : Input  : SEM_HANDLE sem  - initial value of semaphore
 *
 *  Changes       :
 *  Returns       : NDS_OS_STATUS
 *
 ******************************************************************************/
NDS_OS_STATUS NDSSemPost (SEM_HANDLE sem)
{
    NDS_OS_STATUS status = OK;
    status = OSSemPost((OS_EVENT *)sem);
    return status;
}

/*******************************************************************************
 *
 *  Function Name : NDSTimeDly
 *  Description   : Puts the caller task to sleep for that many OS ticks specified 
 *                : the param.
 *                : 
 *
 *  Parameters    : Input  : Time in OS ticks
 *                           1 tick = 10 millisecond
 *
 *  Changes       :
 *  Returns       : void 
 *
 ******************************************************************************/
void NDSTimeDly(USHORT ticks)
{
    OSTimeDly(ticks);
}

/*******************************************************************************
 *
 *  Function Name : NDSTimeGet
 *  Description   : Returns the current time is OS ticks 
 *                : 1 tick = 10 millisecond
 *
 *  Parameters    : void
 *
 *  Changes       :
 *  Returns       : time in ticks 
 *
 ******************************************************************************/
ULONG NDSTimeGet(void)
{
    return (OSTimeGet());
}

#else /* IP_VOD_PLAYER_USED */

static char dummy=0;

#endif /* !IP_VOD_PLAYER_USED */

