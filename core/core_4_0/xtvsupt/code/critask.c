/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : XTV
*  Task/Module Name    :
*  File Name           : critask.c
*  Author              : NDS
*  Creation Date       :
*
*  Description         : CRID Interface state event handler.
*
******************************************************************************
*
*  Modification History
*  --------------------
*
*  $Revision:   1.1  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:14:06  $
*
******************************************************************************/

/* ANSI includes */
#include <string.h>         /* memcpy, strlen, etc. */

/* General includes */
#include "ucos.h"           /* OS API */
#include "xtvtypes.h"       /* common XTV types */

/* API includes */
#include "apitype.h"        /* for STATUS */
#include "apirtc.h"         /* for THANDLE */
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "ca_core.h"        /* CORE API's */
#include "tv_core.h"        /* Needed by Xpush_types.h */
#include "rtc.h"
#include "xpush_types.h"    /* Needed for crievent.h */
#include "cmi_cmm.h"        /* MEMORY_TAG definition  */
#include "crcommon.h"       /* CRID commomn types */
#include "crievent.h"       /* Supported task events */
#include "cridres.h"
#include "cridsrs.h"        /* CRID Search store API */
#include "crimain.h"
#include "coredbg.h"

/* local constants, not macros */

/* local enumerations */

/* local structs / unions etc. */
/* Event handler structure */
typedef struct sys_event_handler
{
    ULONG event;
    STATUS (*Handler)(void *payload);
}EVENT_HANDLER;

/* local data created */
OS_EVENT * CRI_EV_QUEUE;

/* Mutex to protect access to link list */
OS_EVENT *	g_cridsrsMutex;

/* Define the CRID Interface event handler table */
static EVENT_HANDLER cri_handler[] =
{
#if defined (IP_CMDC_SI_CLIENT) && !defined (ENABLE_EMD_SUPPORT)
    {CRI_EV_ADD_CRID,       CridActionAddCRIDToList},
    {CRI_EV_DELETE_CRID,    CridActionDeleteCRIDFromList},
    {CRI_EV_NEXT_EVENT,    CridActionNextEvent},
#else
    {CRI_EV_ADD_CRID,       CridActionAddCRID},
    {CRI_EV_DELETE_CRID,    CridActionDeleteCRID},
#endif   
    {CRI_EV_RELEASE_HNDL,   CridActionReleaseHndl},
    {CRI_EV_MATCH_ID,       CridActionMatchedID},
    {CRI_EV_SEARCH_INIT,    CridActionSearchInit},
#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
	{CRI_EV_PUSH_CRID,      CridActionStorePushCRID},
#endif
    {CRI_EV_POST_MATCHES,   CridActionPostMatches},
    {CRI_EV_RELEASE_EVNT,   CridActionReleaseEvnt},
    {CRI_EV_DELETE_EVNT,    CridActionDeleteEvnt},
    {CRI_EV_NONE,           NULL}, /* terminate list */
};

/* public function prototypes */

/* local function prototypes */

/* local macros */
#define FOREVER             for(;;)
#define NO_DATA             0
#define INFINITE_ATTEMPTS   0
#define THREE_ATTEMPTS      3
#define TIME_DELAY          1

/****************************************************************************
 *
 *  Function Name   : EventCRInterfaceTask
 *  Description     : Provides the interface to the xt_t310 interface
 *
 *  Arguments In    : pdata
 *
 *  Modifies        : N/A
 *  Returns         : Never.
 *
 ******************************************************************************/
void EventCRInterfaceTask(void *pdata)
{
    EVENT_HANDLER * p_ev_handler;
    OSMsg *msg;
    UBYTE os_err;
    ULONG task_event;
    void * payload;

    /* Wait for the task synchronisation semaphore */
    OSSemPend(task_sync_sem, OS_NO_TIMEOUT, &os_err);

    g_cridsrsMutex = OSSemCreate (1);

    /* Now return the semaphore back to the system */
    (void)OSSemPost(task_sync_sem);

    InitialiseStores();


    FOREVER
    {
        /* Block on the event queue */
        msg = OSQPend(CRI_EV_QUEUE, OS_NO_TIMEOUT, &os_err);

        /* Ignore any failures */
        if (os_err != OS_NO_ERR)
        {
            continue;
        }

        task_event = msg->msg_ev;
        payload = msg->msg_pl;

        /* set handler location and find the event handler if possible */
        p_ev_handler = cri_handler;
        while (p_ev_handler->Handler != NULL)
        {
            if (task_event == p_ev_handler->event)  /* found handler */
            {
                (void)(*p_ev_handler->Handler)(payload);
                break; /* from while loop */
            }
            else
            {
                p_ev_handler++; /* try next handler */
            }
        }

        /* Free message buffer */
        OSFreeMsgBuffer( msg );

    } /* FOREVER */
}

/*****************************************************************************
 *    Public Functions
 ****************************************************************************/

/*****************************************************************************
 *
 *  Function Name   : CriMatchingEvent
 *  Description     : Post a matched event to the CRID interface task
 *
 *  Parameters      : matched_info - matched info. relating to a crid handle
 *                  : source_id - originated process ID
 *  Changes         : N/A
 *  Returns         : OK, otherwise an error code
 *
 ****************************************************************************/
/*To be enabled when Search task is implemented*/
STATUS CriMatchingEvent( MEMORY_TAG matchedEventList, UBYTE source_id )
{
    OS_STATUS retVal = OK;
    CRI_PL_MATCH_ID eventPayload;

   CRID_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CriMatchingEvent", " "));

    /* Populate payload structure */
    eventPayload.matchIdTag = matchedEventList;

    /* Remember the originator of the request */
    eventPayload.origTaskId = source_id;

    /* Try and post event to the interface task. */
    retVal = OSQEasyPostDlyLoop(&eventPayload, sizeof(CRI_PL_MATCH_ID),
                CRI_EV_QUEUE, source_id, CRI_TASK, CRI_EV_MATCH_ID,
                TIME_DELAY, THREE_ATTEMPTS );

    if (retVal != OK)
    {
        return NOT_OK;
    }

    return OK;
}

/*****************************************************************************
 *
 *  Function Name   : CriSearchInitialised
 *  Description     : Informs the CRID interface task that the search engine
 *                  : has completed initialisation.
 *
 *  Parameters      : source_id - originated process ID
 *  Changes         : N/A
 *  Returns         : N/A
 *
 ****************************************************************************/
void CriSearchInitialised( UBYTE source_id  )
{
    /* Ignoring return as it will always be successful */
    (void)OSQEasyPostDlyLoop( NULL, NO_DATA, CRI_EV_QUEUE,
        source_id, CRI_TASK, CRI_EV_SEARCH_INIT, TIME_DELAY, INFINITE_ATTEMPTS );
}

#if defined (XPUSH_USED) || defined (SKEVT_B_SCHEDULE)
/*****************************************************************************
 *
 *  Function Name   : CriPushCRID
 *  Description     : Post a push CRID to the interface task
 *
 *  Parameters      : pushcrid_data - push data info
 *                  : source_id - originated process ID
 *  Changes         : N/A
 *  Returns         : OK otherwise an error
 *
 ****************************************************************************/
STATUS CriPushCRID(MEMORY_TAG pushCridList, UBYTE source_task)
{
    OS_STATUS retVal = OK;
    CRI_PL_PUSH_CRID eventPayload;

    /* Populate payload structure */
    eventPayload.pushCridTag = pushCridList;

    /* Try and post event to the interface task. */
    retVal = OSQEasyPostDlyLoop(&eventPayload, sizeof(CRI_PL_PUSH_CRID),
                CRI_EV_QUEUE, source_task, CRI_TASK, CRI_EV_PUSH_CRID,
                TIME_DELAY, THREE_ATTEMPTS );

    if (retVal != OK)
    {

        return NOT_OK;
    }

    return OK;
}
#endif


