/*****************************************************************************
*  Copyright (c) 2001  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Core 4.0
*  Task/Module Name    : OIG Client(OIGC)
*  File Name           : oqtpport.c
*  Author              : Prathima K.
*  Originated          :
*
*  Description         : Interfaces to request and release the memory block.
*
*                      :
******************************************************************************
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#ifdef OQTP_USED
/* General includes */
#include "type.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apioig.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coresock.h"
#include "coretask.h"
#include "oqtpc.h"
#include "cmi_cmm.h"
#include "coredbg.h"
#include "oqtpint.h"
#include "oqtpport.h"
#ifdef OQTP_SGW_USED
#include "sgwudp.h"
#endif

/* data types */
OS_EVENT *OQTP_EV_QUEUE;
static ULONG TaskOqtpStack[OQTP_STACK_SIZE];
static void *oqtp_queue[OQTPQ_SIZE];
static OS_EVENT *g_oqtp_request_sem;

/* Function Prototype */
void OQTPInitialise(void);
static void OqtpCreateThread(void);
static void OqtpCreateMessageQueue(void);

/* External Function Prototye*/
extern BOOLEAN IsIpAddressAcquired(void);

/*******************************************************************************
 *
 *  Function Name : OQTPInitialise
 *  Description   : Initialises the message queue and task.
 *
 *  Parameters    :None
 *  Changes       :None
 *  Returns       :None
 *
 ******************************************************************************/

void OQTPInitialise(void)
{
    OqtpCreateMessageQueue();
    OqtpCreateThread();

    /* create semaphore*/
    if((g_oqtp_request_sem = OSSemCreate(0)) == NULL)
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OQTPInitialise", "Oqtp Semaphore Creation Failed !!"));
    }
#ifdef OQTP_SGW_USED
    SGWUdpInitialize();
#endif
}

/*******************************************************************************
 *
 *  Function Name : OqtpCreateMessageQueue
 *  Description   :  THis function will create message queue.
 *
 *  Parameters    :None
 *  Changes       :None
 *  Returns       :None
 *
 ******************************************************************************/
static void OqtpCreateMessageQueue(void)
{
    OQTP_EV_QUEUE = OSQCreate(oqtp_queue, OQTPQ_SIZE);

    if(OQTP_EV_QUEUE == NULL)
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpCreateMessageQueue", "Failed !!"));
    }
    else
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpCreateMessageQueue", "Success !!"));
    }
}

/*******************************************************************************
 *
 *  Function Name : OqtpCreateThread
 *  Description   : function will creat the oqtp task.
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : None
 *
 ******************************************************************************/
static void OqtpCreateThread(void)
{
    if(OSAddTask(OqtpTask, OQTP_PRIORITY, TaskOqtpStack, OQTP_STACK_SIZE) != OK)
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpCreatThread", "Failed !!"));
    }
    else
    {
        OIG_MSG((CORE_SEVERITY_NONE, INS_FILE_LINE, "OqtpCreatThread", " Success !!"));
    }
}

/*******************************************************************************
 *
 *  Function Name : OqtpMessageQueuePost
 *  Description   :  function will post a message on the message queue.
 *  Parameters    :
 *                  payload             - pointer to payload structure
 *                  payload_size        - sizeof payload structure
 *                  event               -  event is to be sent to
 *  Changes       :
 *  Returns       : OK - on success
 *                  NOT_OK - on failure
 ******************************************************************************/

STATUS OqtpMessageQueuePost(ULONG event, void *payload, USHORT payload_size)
{
    return (OSQEasyPost(payload, payload_size, OQTP_EV_QUEUE, OSGetTaskID(), OQTP_TASK, event));
}

/*******************************************************************************
 *
 *  Function Name : OqtpMessageQueuePostSync
 *  Description   :  This function allows the sending task to synchronize with
 *                  the receiving task when posting a messge.
 *  Parameters    :
 *                  payload             - pointer to payload structure
 *                  payload_size        - sizeof payload structure
 *                  event               -  event is to be sent to
 *                   return_event        - event returned from synchronized task
 *                  return_payload      - pointer to area to receive payload
                                            data from returned event
 *                  return_payload_size  - size of space available to
                                            receive payload data
 *  Returns       : OK - on success
 *                  NOT_OK - on failure
 ******************************************************************************/
STATUS OqtpMessageQueuePostSync(ULONG event, void *payload, USHORT payload_size,
                                ULONG *return_event, void *return_payload,
                                USHORT return_payload_size)

{
    return (OSQEasyPostSync(payload, payload_size, OQTP_EV_QUEUE, OSGetTaskID(),
            OQTP_TASK, event, return_event, return_payload,
            return_payload_size));
}


/*******************************************************************************
 *
 *  Function Name : OqtpMemoryRequest
 *  Description   : memory request fucntion for allocating the memory
 *
 *  Parameters    : *p_tag - memroy_tag (allocated memory stored at the address
                                            pointed to by tag)
 *                  request_size - amount of requested memory
 *  Returns       : STATUS OK - succ
                             NOT_OK-  Not enough memory
 ******************************************************************************/

STATUS OqtpMemoryRequest(MEMORY_TAG *p_tag, size_t size)
{
    return (CMIMemoryRequest(p_tag, 0, size));
}

/*******************************************************************************
 *
 *  Function Name : OqtpMemoryRelease
 *  Description   : memory release function to release the allocated memory
 *
 *  Parameters    : tag (describing block)

 *  Returns       : STATUS : OK - Memory release is success
                             NOT_OK-  Not Success
 *
 ******************************************************************************/
STATUS OqtpMemoryRelease(MEMORY_TAG *tag)
{
    return (CMIMemoryRelease(tag));
}

/*******************************************************************************
 *
 *  Function Name : OqtpMemoryLock
 *  Description   : This function lock the memory specified by  tag.
 *
 *  Parameters    : tag (describing allocated block)
 *                  point (pointer to pointer)
 *  Changes       :
 *  Returns       : *point (pointer to present location of memory block)
                    STATUS : OK- LOCK is success
                             NOT_OK - Not Success
 *
 ******************************************************************************/
STATUS OqtpMemoryLock(MEMORY_TAG tag, void **ptr)
{
    return (CMIMemoryLock(tag, ptr));
}


/*******************************************************************************
 *
 *  Function Name : OqtpMemoryUnlock
 *  Description   : Unlocks the  memory block identified by the tag.
 *
 *  Parameters    : tag ( describing block )
 *  Changes       :
 *  Returns       : STATUS OK-UNLOCK Is Success
 *                          NOT_OK - Not Success
 ******************************************************************************/
STATUS OqtpMemoryUnLock(MEMORY_TAG tag)
{
    return (CMIMemoryUnlock(tag));
}


/******************************************************************************
 *
 *  Function Name : OqtpPendOnSemaphore
 *  Description   : This function will wait on the semaphore
 *  Parameters    : timeout:
 *  Changes       : None
 *  Returns       : OK - if successful
 *                  NOT_OK - if failure
 ******************************************************************************/

STATUS OqtpPendOnSemaphore(USHORT timeout)
{
    STATUS status;
    UBYTE sem_error;

    OSSemPend(g_oqtp_request_sem, timeout, &sem_error);

    if(sem_error == 0)
    {
        status = OK;
    }
    else
    {
        status = NOT_OK;
    }

    return (status);

}

/******************************************************************************
 *
 *  Function Name : OqtpPostSemaphore
 *  Description   : This function will relase semaphore
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : STATUS
 *
 ******************************************************************************/
STATUS OqtpPostSemaphore(void)
{
    STATUS status = OK;

    status = OSSemPost(g_oqtp_request_sem);

    return (status);
}
/******************************************************************************
 *
 *  Function Name : OqtpGetEthernetInterfaceStatus()
 *  Description   : Returns whether ethernet cable is plugged in or not.
 *  Parameters    : None
 *  Changes       : None
 *  Returns       : OK - If ethernet cable is plugged in.
 *                  NOT_OK - if ethernet cable is not plugged in.
 ******************************************************************************/
STATUS OqtpGetIPStatus(void)
{
   STATUS status = NOT_OK;

    if(IsIpAddressAcquired()== TRUE)
    {
        status = OK;
    }
    return status;
}
#else
static char dummy = 0;
#endif
