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
*  Project Name        :  XTV
*  Task/Module Name    :  trgtask
*  File Name           :  trgtask.c
*  Author              :  Richard Mckee
*  Originated          :  27/11/03
*
*  Description         :  Specific task to deal with event triggers.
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

/* HDI includes */
#include "device.h"

/* API includes */
#include "apitype.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apixdbg.h"

/* Intermodule includes */
#include "coretask.h"
#include "xt_t048.h"
#include "trgevent.h"
#include "trgmain.h"
#include "database.h"
#include "xconn.h"
#include "coredbg.h"

/* Intramodule includes */
#include "ca_core.h"
#include "sems.h"


#define NO_TIMEOUT 0    /* queue timeout value */

/* Event handler structure */
typedef struct sys_event_handler
{
    ULONG event;
    STATUS (*Handler)(void *payload);
}EVENT_HANDLER;

/* Define the Trigger Task queue */
OS_EVENT *TRG_EV_QUEUE;

/* CQ 1291334 */
#ifndef CORE_FECM_RETRY_REQUEST_TIMEOUT
#define CORE_FECM_RETRY_REQUEST_TIMEOUT 15000 /* 15000 ticks per 20 ms = 5min */
#endif

#define MAX_FECM_REQUESTS 3
typedef struct REQUEST_FECM_FOR_EVENT
{
    DVB_EVENT_REF event_ref;
    XCONNECTION xconnection;
    BOOLEAN used;
    TAG alarm_handle;
}REQUEST_FECM_FOR_EVENT;

REQUEST_FECM_FOR_EVENT request_fecm_for_event[MAX_FECM_REQUESTS]={{{0},0,0,0}};

/* Define the Trigger event handler table */
static EVENT_HANDLER trg_handler[] =
{
    {TRG_EV_START_MONITORING, ActionTrgStartMonitoring},
    {TRG_EV_EIT_ACQUIRED,     ActionTrgEitAcquired},
    {TRG_EV_PURCHASE_DATA_BUNDLE, ActionTrgNotifyPSC},
    {TRG_EV_STOP_MONITORING,  ActionTrgStopMonitoring},
    {TRG_EV_NONE,             NULL} /* terminate list */
};

void CoreRequestFecmTimedOut(TAG handle);
void DisableFECMRequests(XCONNECTION xconnection);
void CoreRequestFecmTimedOut(TAG handle);
/******************************************************************************
 *
 *  Function Name : EventTriggerCoreTask
 *  Description   : Event Trigger Task event handler.
 *
 *  Parameters    : data
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/

void EventTriggerCoreTask(void *data)
{
    EVENT_HANDLER *h;
    TRG_PL_SYNC_RETURN return_payload;
    OSMsg *msg;
    UBYTE err;
    ULONG event;
    void *payload;
    STATUS handler_status;

    /* Wait for the task synchronisation semaphore */
    OSSemPend (task_sync_sem, 0,  &err);

    TrgInitEventTrigger();

    SEMS_Init();

    /* Now return the semaphore back to the system */
    OSSemPost(task_sync_sem);

    /* Enter an endless loop */
    while (1)
    {
        /* wait to extract an event from the queue */
        /* wait indefinitely if required */
        msg = OSQPend(TRG_EV_QUEUE, NO_TIMEOUT, &err);

        event = msg->msg_ev;
        payload = msg->msg_pl;

        /* set handler location and find the event handler if possible */
        h = trg_handler;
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
                            TRG_TASK, 0, TRG_EV_SYNC_RETURN, msg->mb_count);
        }
        /* Free the messagebuffer if there is a message */
        if (msg)
        {
            OSFreeMsgBuffer(msg);
        }
    }
}


/******************************************************************************
 *
 *  Function Name : TrgEitAcquired
 *  Description   : Callback that will be called by the DBM when there is a
 *                  change in EIT-PF (new version, not available, etc).
 *
 *  Parameters    : EIT handle
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
void TrgEitAcquired(TAG eit_handle)
{
    TRG_PL_EIT_ACQUIRED payload;

    payload.eit_handle = eit_handle;
    /* CQ:791200 */
    payload.internal_event = FALSE;

    OSQEasyPostDlyLoop(&payload,
                       sizeof(payload),
                       TRG_EV_QUEUE,
                       DBM_TASK,
                       TRG_TASK,
                       TRG_EV_EIT_ACQUIRED, 1, 0);
}

/* CQ:791200 */
/******************************************************************************
 *
 *  Function Name : TrgRepostEitAcquired
 *  Description   : Called from EITAcquired to  repost eventent when EITPF table lock fails
 *                  
 *
 *  Parameters    : EIT handle
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
void TrgRepostEitAcquired(TAG eit_handle)
{
    TRG_PL_EIT_ACQUIRED payload;

    payload.eit_handle = eit_handle;
    payload.internal_event = TRUE;

    OSQEasyPostDlyLoop(&payload,
                       sizeof(payload),
                       TRG_EV_QUEUE,
                       DBM_TASK,
                       TRG_TASK,
                       TRG_EV_EIT_ACQUIRED, 1, 0);
}

/******************************************************************************
 *
 *  Function Name : PurchaseDataBundle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
 void PurchaseDataBundle(DVB_EVENT_REF *event_ref, UBYTE *purchase_bundle_tag,TAG connection)
{
    TRG_PL_PURCHASE_DATA_BUNDLE payload;
    UBYTE index=0;
    DVB_EVENT_REF dvb_evt_ref;
    if(purchase_bundle_tag!=NULL)
    {
        PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PurchaseDataBundle", "Purchase data bundleX:%d",connection));
        payload.event_ref = *event_ref;
        payload.connection = connection;
        payload.purchase_data_bundle_tag = (void*)purchase_bundle_tag;
        OSQEasyPostDlyLoop(&payload,
                            sizeof(payload),
                            TRG_EV_QUEUE,
                            OSGetTaskID(),
                            TRG_TASK,
                            TRG_EV_PURCHASE_DATA_BUNDLE, 1, 0);

    }
    else
    {
        if (XCGetDvbEventRef((XCONNECTION)connection, &dvb_evt_ref) == OK)
        {
            while(index < MAX_FECM_REQUESTS)
            {
                if(request_fecm_for_event[index].used!=TRUE)
                {
                    request_fecm_for_event[index].used=TRUE;
                    request_fecm_for_event[index].event_ref = *event_ref;
                    request_fecm_for_event[index].xconnection=(XCONNECTION)connection;
                    /* CQ 1291334 - Made timeout value as configuable */
                    request_fecm_for_event[index].alarm_handle=(TAG)CORE_SetAlarm(CORE_FECM_RETRY_REQUEST_TIMEOUT, CoreRequestFecmTimedOut);
                    PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"PurchaseDataBundle", "Request FECM for X: %d ",(XCONNECTION)connection));
                    break;
                }
                index+=1;
            }
        }

    }
}

/******************************************************************************
 *
 *  Function Name : CORE_PurchaseDataBundle
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
void CORE_PurchaseDataBundle(USHORT event_id,USHORT service_id,USHORT transport_stream_id,USHORT original_network_id,UBYTE *purchase_bundle,TAG connection)
{
    DVB_EVENT_REF event_ref;
    
    event_ref.event_id = event_id;
    event_ref.service_id = service_id;
    event_ref.transport_stream_id = transport_stream_id;
    event_ref.original_network_id = original_network_id;

    PurchaseDataBundle(&event_ref,purchase_bundle,connection);
}
/******************************************************************************
 *
 *  Function Name : CoreRequestFecmTimedOut
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
void CoreRequestFecmTimedOut(TAG handle)
{
    UBYTE index=0;
    DVB_EVENT_REF dvb_evt_ref={0};
    while(index < MAX_FECM_REQUESTS)
    {
        if(request_fecm_for_event[index].used==TRUE && request_fecm_for_event[index].alarm_handle==handle)
        {
            if (XCGetDvbEventRef(request_fecm_for_event[index].xconnection, &dvb_evt_ref) == OK)
            {
                CA_GetPurchaseDataBundle((TAG)request_fecm_for_event[index].xconnection, &request_fecm_for_event[index].event_ref);
                            PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"CoreRequestFecmTimedOut", "CA_GetPurchaseDataBundle REQ FECM AGAIN for X:%d",request_fecm_for_event[index].xconnection));
            }
            request_fecm_for_event[index].used=FALSE;
            break;
        }
        index+=1;
    }
}
/******************************************************************************
 *
 *  Function Name : DisableFECMRequests
 *  Description   :
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : void
 *
 *****************************************************************************/
void DisableFECMRequests(XCONNECTION xconnection)
{
    UBYTE index=0;
    PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableFECMRequests", "X:%d",xconnection));
    while(index < MAX_FECM_REQUESTS)
    {
        if(request_fecm_for_event[index].used==TRUE && request_fecm_for_event[index].xconnection==xconnection)
        {
            request_fecm_for_event[index].used=FALSE;
            if(request_fecm_for_event[index].alarm_handle != NULL)
            {
                   PUSH_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,"DisableFECMRequests", "ALARM:%d",xconnection));
                CORE_CancelAlarm(request_fecm_for_event[index].alarm_handle);
            }
            break;
        }
        index+=1;
    }
 }

