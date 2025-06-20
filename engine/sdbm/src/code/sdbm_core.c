/*******************************************************************************
 *  Copyright (c) 2012  : NDS
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited. without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************/

/*! \file sdbm_core.c
 *  \brief Service Database Manager core module.
 *
 *  This module is responsible for creating and managing the SDBM task and
 *  semaphore as well
 *
 *  \author RavichandranR
 */


/*******************************************************************************
 *                            File Header includes                             *
 ******************************************************************************/

#include "type.h"
#include "device.h"
#include "apitype.h"
#include "ucos.h"

/* XTV specific headers */
#include "xtv1_037.h"

#include "apisienq.h"
#include "apidbm.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "apiprov.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram Includes */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#include "sdbm_util.h"
#include "sdbm_debug.h"
#include "sdbm.h"
#include "sdbm_common.h"
#include "coretask.h"
#include "sdbm_core.h"
#include "sdbm_init.h"
#include "sdbm_event.h"


/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/* Timeout ticks value for mutex*/
#define MUTEX_LOCK_TIMEOUT   (0)


/*******************************************************************************
 *                            Typedef Structures                               *
 ******************************************************************************/

typedef struct
{
    STATUS status;
} APP_PL_SYNC_RETURN;


/*******************************************************************************
 *                                   Externs                                   *
 ******************************************************************************/

/* Define SDBM Mutex,used to pend on task_sync_sem to ensure
    synchronisation with all core tasks */
extern OS_EVENT *task_sync_sem;
/* declare global data */
OS_EVENT *SDBM_EV_QUEUE;


/*******************************************************************************
 *                            Static Variables                                 *
 ******************************************************************************/

/*Define for ServiceManager stack*/
static ULONG sdbm_stack[SDBMSTACK_SIZE];

static void *sdbm_queue[SDBMQ_SIZE];


/*******************************************************************************
 *                        Local Function Prototypes                            *
 ******************************************************************************/

static void ServiceDBManagerTask (void *pdata);
static void SdbmCreateMessageQueue (void);
static void SdbmCreateThread (void);


/*******************************************************************************
 *                 Public Function Definitions  (Intra Module)                 *
 ******************************************************************************/

void SDBMCORE_CreateOSTask (void)
{
    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMCORE_CreateOSTask: ",  "start"));

    SdbmCreateMessageQueue();
    SdbmCreateThread();

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMCORE_CreateOSTask: ",  "End"));
}

STATUS SDBMCORE_SendSelfEvent (ULONG event, void *payload, USHORT payload_length)
{
    STATUS status = NOT_OK;

    /* Validate input parameter */
    if ((payload == NULL) || (payload_length > OS_MAX_PAYLOAD_SIZE))
    {
        status = ILLEGAL_PARAMETER;
    }
    /* Posting a event to SDBM task */
    else
    {
        status = OSQEasyPost (payload,
                             (UBYTE)payload_length,
                              SDBM_EV_QUEUE,
                              OSGetTaskID(),
                              SDBM_TASK,/* to be confirmed*/
                              event);
        /*
         * OS_NO_ERR and OK are both defined as 0, but are not dependant
         * on each other, therefore just map OS_NO_ERR to OK and all other
         * OS_STATUS values to NOT_OK.
         */
        status = (status == OS_NO_ERR) ? OK : NOT_OK;
    }

    return status;
}

STATUS SDBMCORE_CreateMutexLock (SDBM_MUTEX_HANDLE *mutex_lock)
{
    UBYTE ret_status = OK;

    /** It allocates and initializes a Mutex data structure and returns a pointer
    to it. The parameter “count” is set to 1 for a mutex lock.
    **/
    *mutex_lock = OSSemCreate(1);

    if (*mutex_lock == NULL)
    {
        ret_status = NOT_OK;
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMCORE_CreateMutexLock: ", " ret_status[%d]", ret_status));

    return ret_status;
}

/******************* Functions used for Mutex Management*******************/
STATUS SDBMCORE_LockMutex (SDBM_MUTEX_HANDLE mutex_lock)
{
    UBYTE ret_status = NOT_OK;

    if (mutex_lock != NULL)
    {
        /*Pend(wait) on a Mutex waits forever as timeout value is 0*/
        OSSemPend(mutex_lock, MUTEX_LOCK_TIMEOUT, &ret_status);
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMCORE_LockMutex: ", "ret_status[%d]", ret_status));

    return (ret_status == OK ? OK : NOT_OK);
}

STATUS SDBMCORE_UnLockMutex (SDBM_MUTEX_HANDLE mutex_lock)
{
    UBYTE ret_status = NOT_OK;

    if (mutex_lock != NULL)
    {
        /* Post(signal) to a Mutex */
        ret_status = OSSemPost (mutex_lock);
    }

    SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
        "SDBMCORE_UnLockMutex: ", "ret_status[%d]", ret_status));

    return (ret_status == OK) ? OK : NOT_OK;
}


/*******************************************************************************
 *                          Local Function Definitions                         *
 ******************************************************************************/

static void ServiceDBManagerTask (void *pdata)
{
    OSMsg *msg;
    UBYTE err;
    STATUS status;
    APP_PL_SYNC_RETURN payload;

    /*Remove warnings as parameter pdata is only required
      for uniform signature*/
    pdata = pdata;

    SDBMINIT_Initialise();

    /* Wait for the task synchronisation semaphore */
    OSSemPend(task_sync_sem, 0, &err);
    /* Signal a task synchronisation semaphore */
    OSSemPost(task_sync_sem);

    for (;;)
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "ServiceDBManagerTask: ","Waits forever for a message START"));

        /* Waits forever for a message to be sent to a ServiceManager Queue */
        msg = OSQPend(SDBM_EV_QUEUE, 0, &err);

        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "ServiceDBManagerTask: ",  "Waits forever for a message end"));
        /* Should not process the message if is null */
        if (msg != NULL)
        {
            status = SDBMEVENT_Handler (msg->msg_ev, msg->msg_pl);
            if (msg->mailbox)
            {
                payload.status = status;
                OSSyncResponse(&payload, sizeof(payload), msg->mailbox, \
                    SDBM_TASK, 0, SDBM_EV_SYNC_RETURN, msg->mb_count);
            }
            OSFreeMsgBuffer(msg);
        }
    }
}

/* This function will create message queue for SDBM */
static void SdbmCreateMessageQueue(void)
{
    SDBM_EV_QUEUE = OSQCreate (sdbm_queue, SDBMQ_SIZE);
    if (SDBM_EV_QUEUE == NULL)
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SdbmCreateMessageQueue: ", "Failed !!"));
    }
    else
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SdbmCreateMessageQueue: ", "Success!!"));
    }
}

/* Function will create the ServiceManager task */
static void SdbmCreateThread(void)
{
    if (OSAddTask (ServiceDBManagerTask,
                   SDBMTASK_PRIORITY,
                   sdbm_stack,
                   SDBMSTACK_SIZE) != OK)
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SdbmCreateThread: ", " Failed!!"));
    }
    else
    {
        SDBM_MSG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
            "SdbmCreateThread: ", " Success!!"));
    }
}

