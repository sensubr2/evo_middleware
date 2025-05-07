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
*  Project Name        :  Core4
*  Task/Module Name    :  XTV. Record
*  File Name           :  rectask.c
*  Author              :  Lee Edwards
*  Originated          :  15/10/03
*
*  Description         :  Specific task to deal with recording issues.
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  $Revision:   1.2  $$Author:   dharmendrap  $$Date:   Jul 04 2007 15:09:20  $
*
******************************************************************************/

/* General includes */
#include "type.h"
#include "xtvtypes.h"
#include "ucos.h"

#include "hditype.h"
#include "hdievent.h"
#ifdef CDI
#include "hdishim_pvr.h"
#endif

/* API includes */
#include "apitype.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "coredbg.h"
#include "tv_core.h"

/* Intramodule includes */
#include "recevent.h"
#include "recmain.h"
#include "xtvmaapi.h"

#define NO_TIMEOUT 0    /* queue timeout value */

/* Event handler structure */
typedef struct sys_event_handler
{
    ULONG event;
    STATUS (*Handler)(void *payload);
}EVENT_HANDLER;

/* Define the Playback Task queue */
OS_EVENT *REC_EV_QUEUE;

/* Define the Playback event handler table */
static EVENT_HANDLER rec_handler[] =
{
    {REC_EV_PROGRAM_DELETE,         ActionDeleteFile},
    {REC_EV_OPEN_RECORD,            ActionOpenRecord},
    {REC_EV_START_RECORD,           ActionStartRecord},
    {REC_EV_STOP_RECORD,            ActionStopRecord},
    {REC_EV_CLOSE_FILE,             ActionCloseRecordFile},
#if (defined(ENABLE_BDL_SUPPORT) && defined(CDI))
    {HDISHIM_EV_REMUX_RESET,       ActionResetRemux},    
#endif    
    {REC_EV_NONE,                   NULL} /* terminate list */
};

static void InitialiseRecord(void);

#ifdef ENABLE_EVENT_PROFILING

static EVENT_INFO_NODE rec_events[REC_MAX_EVENT+1];
EVENT_PROFILING rec_event_profile = {
                                        "RecordTask",
                                        REC_MAX_EVENT,
                                        0,
                                        rec_events
                                     };
#endif /* ENABLE_EVENT_PROFILING */

/*******************************************************************************
 *
 *  Function Name : RecordCoreTask
 *  Description   : Record task event handler.
 *  Parameters    :
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/
void RecordCoreTask(void *data)
{
    EVENT_HANDLER *h;
    REC_PL_SYNC_RETURN return_payload;
    OSMsg *msg;
    UBYTE err;
    ULONG event;
    void *payload;
    STATUS handler_status;

    /* Wait for the task syncronisation semaphore */
    OSSemPend (task_sync_sem, 0,  &err);

    InitialiseRecord();

    /* Now return the semaphore back to the system */
    OSSemPost(task_sync_sem);

    /* Enter an endless loop */
    while (1)
    {
        /* wait to extract an event from the HDD queue */
        /* wait indefinately if required */
        msg = OSQPend(REC_EV_QUEUE, NO_TIMEOUT, &err);


        /* Used for event profiling */
        EVENT_TRACE_SET_IN_TIME(rec_event_profile, msg->msg_ev);


        event = msg->msg_ev;
        payload = msg->msg_pl;

        /* set handler location and find the event handler if possible */
        h = rec_handler;
        handler_status = NOT_OK;
        while(h->Handler)
        {
            if (event == h->event)  /* found handler */
            {
                handler_status = (*h->Handler)(payload);
                break; /* from while loop */
            }
            else
            {
                h++; /* try next handler */
            }
        }

        /* If using a pending mailbox then get the function status and */
        /* return it to the sender */
        if (msg->mailbox)
        {
            return_payload.status = handler_status;
            OSSyncResponse(&return_payload, sizeof(return_payload), msg->mailbox,
                            REC_TASK, 0, REC_EV_SYNC_RETURN, msg->mb_count);
        }
        /* Free the messagebuffer if there is a message */
        if (msg)
        {
            OSFreeMsgBuffer(msg);
        }


        /* Used for event profiling */
        EVENT_TRACE_SET_OUT_TIME(rec_event_profile);


    }
}

/*******************************************************************************
 *
 *  Function Name : InitialiseRecord
 *  Description   : Initialise record_files array
 *  Parameters    :
 *  Changes       :
 *  Returns       : None
 *
 ******************************************************************************/

static void InitialiseRecord(void)
{
    InitRecordStructures();

#ifdef ENABLE_BDL_SUPPORT
    RegisterCnpmonSkipRecordRequest();
#endif
}

