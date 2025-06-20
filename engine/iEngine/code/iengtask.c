/*****************************************************************************
*  Copyright (c) 1995-1999  : NDS Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : iEngine
*  Task/Module Name    : iEngine Task
*  File Name           : iengtask.c
*  Author              : Will Gibson
*  Originated          : Will Gibson
*
*  Description         : The iEngine task module
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.17  $$Author:   kavithap  $$Date:   Dec 26 2005 14:37:38  $
*
******************************************************************************/

#include "ieng_cfg.h"
#include "type.h"
#include "ucos.h"
#include "initcore.h"
#include "coretask.h"
#include "apitype.h"
#include "apievent.h"
#include "apiofs.h"
#include "api_cmm.h"
#include "ofs.h"
#include "iengevnt.h"
#include "iengine.h"
#include "dataobj.h"
#include "appsign.h"
#include "api_ieng.h"

#ifdef IVIDEOGUARD_SUPPORTED
#include "ivg.h"
#endif /* IVIDEOGUARD_SUPPORTED */

#ifdef BDOM_SUPPORTED
#include "bdom.h"
#endif /* BDOM_SUPPORTED */


#include "vod_int.h"

#include "applog.h"
#if (defined _DEBUG  || defined WIN32)
    #define IENG_DBG(params) IENG_IENGTASK_DBG(params)
#else
    #define IENG_DBG(params)
#endif
/* Queue timeout value */
#define NO_TIMEOUT          (0)

/* Task details */

#if (API == 40) || (API == 42)
#define IENGINE_PRIORITY	(209)
#else
#define IENGINE_PRIORITY    (52)
#endif

#define IENGINEQ_SIZE       (25)
#if defined (FEATURE_APPLICATION_SIGNING)

 #define IENGINE_STACK_SIZE  (8*CORE_BASIC_STACK_SIZE )
 static ULONG TaskIEngineStack[IENGINE_STACK_SIZE ];

#else

 #define IENGINE_STACK_SIZE  (CORE_BASIC_STACK_SIZE )
 static ULONG TaskIEngineStack[IENGINE_STACK_SIZE/4 ];


#endif /*FEATURE_APPLICATION_SIGNING*/

/* Task queue */
OS_EVENT *IENGINE_EV_QUEUE;
static void *iengine_queue[IENGINEQ_SIZE];

/* Task stack
static ULONG TaskIEngineStack[IENGINE_STACK_SIZE ];*/


static void iEngineTask(void *data);
static STATUS IEngineEvent_ObjectAcquired(void *payload);
static STATUS IEngineEvent_ObjectNotAcquired(void *payload);
static STATUS IEngineEvent_ObjectUpdated(void *payload);

UBYTE       g_iengine_comp_id = 0;

/*****************************************************************************
*
* Function Name : InitIEngineTask
* Description   : Initialises the iEngine task i.e. starts it up
*
* Parameters    :
* Changes       : IENGINE_EV_QUEUE
*
* Returns       :
*
*****************************************************************************/
void InitIEngineTask(void)
{

    APPDebugRegisterCompXDebug("IENG",&g_iengine_comp_id);

    IENG_ENTRY_DBG((" InitIEngineTask "));
    iEngine_GetVersion(); /* ensure version number is linked in */

    IENG_DBG(("InitIEngineTask -> Initializing the iengine Queue, IENGINEQ_SIZE = %d ",
            IENGINEQ_SIZE));
    /* Create the event queue */
    IENGINE_EV_QUEUE = OSQCreate(iengine_queue, IENGINEQ_SIZE);

    IENG_DBG(("InitIEngineTask -> Adding the iengine task, IENGINE_PRIORITY = %d, IENGINE_STACK_SIZE = %d ",
            IENGINE_PRIORITY, IENGINE_STACK_SIZE));
    /* Add the iEngine task */
    OSAddTask(iEngineTask, IENGINE_PRIORITY, TaskIEngineStack, IENGINE_STACK_SIZE);
    IENG_EXIT_DBG((" InitIEngineTask "));
}

/*****************************************************************************
*
* Function Name : iEngineTask
* Description   : Main iEngine task event loop
*
* Parameters    :
* Changes       :
*
* Returns       :
*
*****************************************************************************/
void iEngineTask(void *data)
{
    UBYTE error;
    OSMsg *msg = NULL;
    IENG_ENTRY_DBG((" iEngineTask "));

    /* Wait for the task syncronisation semaphore */
    OSSemPend (task_sync_sem, 0,  &error);

    /* Now return the semaphore back to the system */
    OSSemPost(task_sync_sem);

    /* Endless loop */
    for(;;)
    {
        /* Get a message from the queue */
        msg = OSQPend(IENGINE_EV_QUEUE, 0, &error);

        /* check for NULL msg */
        if (msg != NULL)
        {
            /* If there are no errors */
            if (error == OS_NO_ERR)
            {

#ifndef DIRECTV
				if ( ( msg->msg_ev & EV_VOD_MASK ) == EV_VOD_BASE )
				{
					VODBridge_HandleEvent( msg );
				} else
#endif /*DIRECTV*/
                {

                    IENG_DBG(("iEngineTask -> msg->msg_ev = %ld", msg->msg_ev));
					switch (msg->msg_ev)
					{
						case EV_OFS_OBJECT_ACQUIRED:
                            IENG_DBG(("iEngineTask -> EV_OFS_OBJECT_ACQUIRED, calling IEngineEvent_ObjectAcquired"));
							IEngineEvent_ObjectAcquired(msg->msg_pl);
							break;

						case EV_OFS_OBJECT_NOT_ACQUIRED:
                            IENG_DBG(("iEngineTask -> EV_OFS_OBJECT_NOT_ACQUIRED, calling IEngineEvent_ObjectNotAcquired"));
							IEngineEvent_ObjectNotAcquired(msg->msg_pl);
							break;

						case EV_OFS_MONITORED_OBJECT_UPDATED:
                            IENG_DBG(("iEngineTask -> EV_OFS_MONITORED_OBJECT_UPDATED, calling IEngineEvent_ObjectUpdated"));
							IEngineEvent_ObjectUpdated(msg->msg_pl);
							break;

#ifdef IVIDEOGUARD_SUPPORTED
#ifdef FEATURE_IVG
                        case EV_IENG_INIT_IVG:
                            IENG_DBG(("iEngineTask -> EV_IENG_INIT_IVG, calling IEngineEvent_InitIvg"));
                            IEngineEvent_InitIvg(msg->msg_pl);
                            break;
#endif /* FEATURE_IVG */
#ifdef FEATURE_APPLICATION_SIGNING
						case EV_IENG_INIT_APP_VERIFY:
                            IENG_DBG(("iEngineTask -> EV_IENG_INIT_APP_VERIFY, calling IEngineEvent_InitAppVerify"));
							IEngineEvent_InitAppVerify(msg->msg_pl);
							break;
#endif/*FEATURE_APPLICATION_SIGNING*/
#ifdef FEATURE_IVG
                        case EV_IENG_CLOSE_IVG:
                            IENG_DBG(("iEngineTask -> EV_IENG_CLOSE_IVG, calling IEngineEvent_CloseIvg"));
                            IEngineEvent_CloseIvg();
                            break;
#endif /* FEATURE_IVG */
#endif /* IVIDEOGUARD_SUPPORTED */

                       default:
                            break;
					}
				}

                /* Free the OS message buffer*/
                OSFreeMsgBuffer(msg);
            }
        }
    }
    IENG_EXIT_DBG((" iEngineTask "));
}

/*****************************************************************************
*
* Function Name : IEngineEvent_ObjectAcquired
* Description   : Event handler for file objects that have been acquired from
*                 the OFS
*
* Parameters    : payload - OFS payload associated with the
*                           EV_OFS_OBJECT_ACQUIRED event
* Changes       :
*
* Returns       : OK on success, ERROR otherwise
*
*****************************************************************************/
STATUS IEngineEvent_ObjectAcquired(void *payload)
{
    STATUS rc = ERROR;

    IENG_ENTRY_DBG((" IEngineEvent_ObjectAcquired "));
    if (payload != NULL)
    {
#ifdef FEATURE_IVG
#ifdef IVIDEOGUARD_SUPPORTED
        IENG_DBG(("iEngineTask -> IEngineEvent_ObjectAcquired calling IvgObjectAcquired "));
        rc = IvgObjectAcquired((PL_OFS_OBJECT_ACQUIRED *)payload);
#endif /* IVIDEOGUARD_SUPPORTED */
#endif /* FEATURE_IVG */

#ifdef BDOM_SUPPORTED
        if (rc != OK)
        {
            IENG_DBG(("iEngineTask -> IEngineEvent_ObjectAcquired calling bdomDataReceived "));
		    bdomDataReceived((PL_OFS_OBJECT_ACQUIRED *)payload);
        }
#endif /* BDOM_SUPPORTED */
        rc = OK;
    }
    IENG_EXIT_DBG((" IEngineEvent_ObjectAcquired "));
    return rc;
}
/*****************************************************************************
*
* Function Name : IEngineEvent_ObjectNotAcquired
* Description   : Event handler for file objects that have FAILED to be
*                 acquired from the OFS
*
* Parameters    : payload - OFS payload associated with the
*                           EV_OFS_OBJECT_NOT_ACQUIRED event
* Changes       :
*
* Returns       :
*
*****************************************************************************/
STATUS IEngineEvent_ObjectNotAcquired(void *payload)
{
    STATUS rc = ERROR;

    IENG_ENTRY_DBG((" IEngineEvent_ObjectNotAcquired "));
    if (payload != NULL)
    {
#ifdef FEATURE_IVG
#ifdef IVIDEOGUARD_SUPPORTED
        IENG_DBG(("iEngineTask -> IEngineEvent_ObjectNotAcquired calling IvgObjectNotAcquired "));
        rc = IvgObjectNotAcquired((PL_OFS_OBJECT_NOT_ACQUIRED *)payload);
#endif /* IVIDEOGUARD_SUPPORTED */
#endif /* FEATURE_IVG */

#ifdef BDOM_SUPPORTED
        if (rc != OK)
        {
            IENG_DBG(("iEngineTask -> IEngineEvent_ObjectNotAcquired calling bdomDataFail "));
		    bdomDataFail((PL_OFS_OBJECT_NOT_ACQUIRED *)payload);
        }
#endif /* BDOM_SUPPORTED */
		rc = OK;
    }
    IENG_EXIT_DBG((" IEngineEvent_ObjectNotAcquired "));
    return rc;
}

/*****************************************************************************
*
* Function Name : IEngineEvent_ObjectUpdated
* Description   : Event handler for object update notifications from the OFS
*
* Parameters    : payload - OFS payload associated with the
*                           EV_OFS_MONITORED_OBJECT_UPDATED event
* Changes       :
*
* Returns       : OK if successful, ERROR otherwise
*
*****************************************************************************/
STATUS IEngineEvent_ObjectUpdated(void *payload)
{
    STATUS rc = ERROR;

    IENG_ENTRY_DBG((" IEngineEvent_ObjectUpdated "));
    if (payload != NULL)
    {
#ifdef FEATURE_IVG
#ifdef IVIDEOGUARD_SUPPORTED
        IENG_DBG(("iEngineTask -> IEngineEvent_ObjectUpdated calling IvgObjectUpdated "));
        rc = IvgObjectUpdated((PL_OFS_MONITORED_OBJECT_UPDATED *)payload);
#endif /* IVIDEOGUARD_SUPPORTED */
#endif /* FEATURE_IVG */

#ifdef BDOM_SUPPORTED
        if (rc != OK)
        {
            IENG_DBG(("iEngineTask -> IEngineEvent_ObjectUpdated calling bdomDataUpdate "));
		    bdomDataUpdate((PL_OFS_MONITORED_OBJECT_UPDATED *)payload);
        }
#endif /* BDOM_SUPPORTED */
		rc = OK;
    }
    IENG_EXIT_DBG((" IEngineEvent_ObjectUpdated "));
    return rc;
}
