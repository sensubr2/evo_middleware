/*****************************************************************************
*  Copyright (c) 2017  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name      :
*  Task/Module Name  : MOCA Task
*  File Name         : moca_epg_services.c
*  Author            : Kishan Godugu
*  Originated        :
*
*  Description       : This File handles the EPG events for MOCA
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
#include <poll.h>
#include <string.h>
#include <errno.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"


/* HDI Headers */
#include "type.h"
/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

/*CDI Include */
#include "xmoca.h"

/*ucos headers*/
#include "ucos.h"

/* Intermodule includes */
#include "moca_api.h"
#include "moca_common.h"
#include "moca_lib_interface.h"
#include "moca_cfg.h"

/* Intra modules */
#include "apibridge.h"
/* Macro defines */
#ifndef NUM_MOCA_EVENT_HANDLERS
#define MAX_MOCA_EVENT_HANDLERS 2
#else
#define MAX_MOCA_EVENT_HANDLERS NUM_MOCA_EVENT_HANDLERS
#endif

/* structure for Receiveing events from EPG/ENGINE to MOCA*/
typedef struct sys_event_handler
{
    uint32_t event;
    MOCA_STATUS (*Handler)(void *payload);
}APP_EVENT_HANDLER;

/* Callback Registration Handler structure */
typedef struct _MOCA_EV_CLBK_PARAMS_
{
    MOCAEventHandler handler;
    ULONG mask;
    MOCA_HANDLE handlerID;
}MOCA_EV_CLBK_PARAMS;

static APP_EVENT_HANDLER moca_app_handler[] =
{
    {MOCA_EV_SET_PARAMS,                MOCA_SetConfigParams},
    {MOCA_EV_ACTIVATE,                  MOCA_Activate},
    {MOCA_EV_ENABLE,                    MOCA_EnableMoca},
    {MOCA_EV_DISABLE,                   MOCA_DisableMoca},
    {MOCA_EV_RESET,                     MOCA_ResetMoca},
    {MOCA_EV_NONE,                      NULL}/* This statement required to exit while gracefully*/
};

/* File scope variable declarations */
static MOCA_EV_CLBK_PARAMS f_notifyMOCAEventHandler[MAX_MOCA_EVENT_HANDLERS];
static OS_EVENT *f_mocaSyncSem = NULL;

/* Static function prototypes */
static void NotifyEventHandler(MOCA_EVENT_HANDLER *eventPayload);
static MOCA_STATUS IsHandlerAlreadyRegistered(MOCA_HANDLE handler);
static ULONG GetAppSrvActionFailedEvent(ULONG appEvent);

/*******************************************************************************
 *  Function Name : MOCA_AppServicesInit
 *  Description   : This function used to initialize App Services .
 *  Parameters    : NONE.
 *  Returns       : NONE
 ******************************************************************************/

void MOCA_AppServicesInit(void)
{
    BYTE count;
    for(count=0;count<MAX_MOCA_EVENT_HANDLERS;count++)
    {
        f_notifyMOCAEventHandler[count].handler = NULL;
        f_notifyMOCAEventHandler[count].mask = 0;
        f_notifyMOCAEventHandler[count].handlerID = MOCA_HANDLE_INVALID;
    }
    f_mocaSyncSem = OSSemCreate(1);
}

/*******************************************************************************
 *  Function Name : MOCA_AppEventHandler
 *  Description   : This function used to handle Events from EPG/APP .
 *  Parameters    : NONE.
 *  Returns       : NONE
 ******************************************************************************/

void MOCA_AppEventHandler(void)
{
    APP_EVENT_HANDLER *handler;
    MOCA_STATUS handlerStatus = MOCA_STATUS_NOT_OK;
    MOCA_EV_PAYLOAD moca_pld;
    MOCA_EVENT_HANDLER mocaEvHandler;

    MOCA_LOG_FN_ENTRY(("MOCA_AppEventHandler"));

    memset_s((void *)&mocaEvHandler,(rsize_t)sizeof(MOCA_EVENT_HANDLER),
                                    0,(rsize_t)sizeof(MOCA_EVENT_HANDLER));

    /* set handler location and find the event handler if possible */
    handler = moca_app_handler;
    if (-1 != MOCA_ReadFIFO(&moca_pld))
    {
        while(handler->Handler)
        {
            if (moca_pld.event == handler->event)  /* found handler */
            {
                if(moca_pld.payload != NULL)
                {
                    handlerStatus = (*handler->Handler)(moca_pld.payload);
                    MOCA_LOG_INFO(("MOCA_AppEventHandler with Payload handlerStatus:%d",
                                                            handlerStatus));
                    APIPseudoFree(moca_pld.payload);
                }
                else
                {
                    handlerStatus = (*handler->Handler)(NULL);
                    MOCA_LOG_INFO(("MOCA_AppEventHandler handlerStatus:%d",
                                                            handlerStatus));
                }
                /* Report Failed event to APP/MW if subscribed */
                if(MOCA_STATUS_OK != handlerStatus)
                {
                    mocaEvHandler.event = GetAppSrvActionFailedEvent(moca_pld.event);
                    if(MOCA_EVENT_INVALID != mocaEvHandler.event)
                    {
                        MOCA_LOG_ERROR(("App Request event: %#x is failed, reporting failed event: %#x",\
                                         moca_pld.event,mocaEvHandler.event));
                        mocaEvHandler.payload.appResponse = handlerStatus;
                        NotifyEventHandler(&mocaEvHandler);
                    }
                }
                break; /* from while loop */
            }
            else
            {
                handler++; /* try next handler */
            }
        }
    }
    else
    {
        MOCA_PRINT_ERRNO();
        MOCA_LOG_ERROR(("MOCA_ReadFIFO Failed "));
    }
    MOCA_LOG_FN_EXIT(("  "));
}

/*******************************************************************************
 *  Function Name : MOCA_NotifyUpdateAPPMOCAEvent
 *  Description   : This function is to notify events to APP.
 *  Parameters    : payload: Event Payload.
 *  Returns       : NONE
 ******************************************************************************/

void MOCA_NotifyUpdateAPPMOCAEvent(uint32_t event, void *payload)
{

    uint32_t tempFreq = 0;
    uint32_t curFreq = 0;
    MOCA_EVENT_HANDLER mocaPld;

    MOCA_LOG_FN_ENTRY(("MOCA_NotifyUpdateAPPMOCAEvent"));
    if(NULL == f_notifyMOCAEventHandler)
    {
        return;
    }
    /* Only Valid handler is parsed */
    memset_s((void *)&mocaPld,(rsize_t)sizeof(MOCA_EVENT_HANDLER),
                                    0,(rsize_t)sizeof(MOCA_EVENT_HANDLER));
    switch(event)
    {
        case XMOCA_EVENT_NODE_JOINED:
        {
            curFreq = *(uint32_t *)payload;
            tempFreq = MOCA_CurFrequency2ChnlFrequency(curFreq);
            MOCA_LOG_INFO((" Cur Freq:[%#x] ",tempFreq));
            if(MOCA_IsValidChannelFrequency(tempFreq) == TRUE)
            {
                mocaPld.event = MOCA_EVENT_NODE_JOINED;
                mocaPld.payload.joinedEvent.frequency = tempFreq;
                /* notify moca_config to APP*/
                memcpy_s((void*)mocaPld.payload.joinedEvent.interfaceName,
                MAX_INTERFACE_NAME_LEN,
                (const void*)MOCA_INTERFACE_NAME,MOCA_INTERFACE_NAME_LEN);
                mocaPld.payload.joinedEvent.interfaceName[MOCA_INTERFACE_NAME_LEN] = '\0';
                NotifyEventHandler(&mocaPld);
                MOCA_LOG_MILESTONE(("MOCA Configured frequency changed "));
            }
            else
            {
                MOCA_LOG_ERROR(("MOCA connected to invalid frequency "));
            }
        }
        break;
        case XMOCA_EVENT_NODE_DROPPED:
        {
            mocaPld.event = MOCA_EVENT_NODE_DROPPED;
            memcpy_s((void*)mocaPld.payload.droppedEvent.interfaceName,
            MAX_INTERFACE_NAME_LEN,
            (const void*)MOCA_INTERFACE_NAME,MOCA_INTERFACE_NAME_LEN);
            mocaPld.payload.droppedEvent.interfaceName[MOCA_INTERFACE_NAME_LEN] = '\0';
            MOCA_LOG_MILESTONE(("MOCA Dropped Event"));
            NotifyEventHandler(&mocaPld);
        }
        break;
        case XMOCA_EVENT_NETWORK_RESET:
        case XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED:
        case XMOCA_EVENT_NETWORK_NC_HANDOFF:
        case XMOCA_EVENT_RESET_FAILED:
        case XMOCA_EVENT_L2ME_SUCCESS:
        case XMOCA_EVENT_L2ME_FAILED:
        case XMOCA_EVENT_ADMISSION_FAILED_PWD:
        case XMOCA_EVENT_ADMISSION_FAILED_TURBO:
        {
            /* notify moca_config to APP*/
            mocaPld.event  = event;
            NotifyEventHandler(&mocaPld);
        }
        break;
    }
    MOCA_LOG_FN_EXIT(("  "));
}

/*******************************************************************************
 *  Function Name : MOCA_RegisterMoCAEventHandler
 *  Description   : This function register EPG/APP handler to receive moca events..
 *  Parameters    : handler: Event Handler.
 *  Returns       : NONE
 ******************************************************************************/

MOCA_HANDLE MOCA_RegisterEventHandler(MOCAEventHandler handler,ULONG mask)
{
    ULONG handlerCount;
    MOCA_HANDLE clbkHandle = MOCA_HANDLE_INVALID;
    UBYTE err = 0;

    MOCA_LOG_FN_ENTRY(("MOCA_RegisterMOCAEventHandler"));

    if(NULL == handler)
    {
        MOCA_LOG_ERROR(("Invalid Handle for Register"));
        return clbkHandle;
    }
    OSSemPend(f_mocaSyncSem, OS_NO_TIMEOUT, &err);
    if(MOCA_STATUS_OK != IsHandlerAlreadyRegistered((MOCA_HANDLE)handler))
    {
        for(handlerCount=0;handlerCount<MAX_MOCA_EVENT_HANDLERS;handlerCount++)
        {
            if(f_notifyMOCAEventHandler[handlerCount].handlerID == MOCA_HANDLE_INVALID)
            {
                MOCA_LOG_INFO(("Registered Event hander with index:%d",handlerCount));
                f_notifyMOCAEventHandler[handlerCount].handler = handler;
                f_notifyMOCAEventHandler[handlerCount].mask = mask;
                f_notifyMOCAEventHandler[handlerCount].handlerID = handlerCount;
                clbkHandle = handlerCount;
                break;
            }
            else
            {
                MOCA_LOG_ERROR(("Registering Event hander Failed on index:%d",handlerCount));
            }
        }
    }
    else
    {
        MOCA_LOG_ERROR(("Failed: This callback handlers is already registered"));
    }
    OSSemPost(f_mocaSyncSem);

    MOCA_LOG_FN_EXIT(("  "));
    return clbkHandle;
}

/*******************************************************************************
 *  Function Name : MOCA_DeRegisterMoCAEventHandler
 *  Description   : This function register EPG/APP handler to receive moca events..
 *  Parameters    : handler: Event Handler.
 *  Returns       : NONE
 ******************************************************************************/
MOCA_STATUS MOCA_DeRegisterMoCAEventHandler(MOCA_HANDLE handlerID)
{
    ULONG handlerCount;
    MOCA_STATUS retStatus = MOCA_STATUS_NOT_OK;
    UBYTE err = 0;

    MOCA_LOG_FN_ENTRY(("MOCA_DeRegisterMoCAEventHandler"));

    if(MOCA_HANDLE_INVALID == handlerID)
    {
        MOCA_LOG_ERROR(("Invalid Handle for De-Register"));
        return retStatus;
    }
    OSSemPend(f_mocaSyncSem, OS_NO_TIMEOUT, &err);

    if(MOCA_STATUS_OK != IsHandlerAlreadyRegistered(handlerID))
    {
        for(handlerCount=0;handlerCount<MAX_MOCA_EVENT_HANDLERS;handlerCount++)
        {
            if(f_notifyMOCAEventHandler[handlerCount].handlerID == handlerID)
            {
                MOCA_LOG_INFO(("De-Registered Event hander with index:%d",handlerCount));
                f_notifyMOCAEventHandler[handlerCount].handler = NULL;
                f_notifyMOCAEventHandler[handlerCount].mask = 0;
                f_notifyMOCAEventHandler[handlerCount].handlerID = MOCA_HANDLE_INVALID;
                retStatus = MOCA_STATUS_OK;
                break;
            }
            else
            {
                MOCA_LOG_ERROR(("Registering Event hander Failed on index:%d",handlerCount));
            }
        }
    }
    else
    {
        MOCA_LOG_ERROR(("Failed: No Such Handler Registered"));
    }
    OSSemPost(f_mocaSyncSem);
    MOCA_LOG_FN_EXIT(("  "));
    return retStatus;
}

/******************************************************************************
 *  Function Name : MOCA_UpdateEventHandlerMask
 *  Description   : Event handler mask update
 *  Input Params  : handler_id: Event Handler which is registered.
                  : mask: mask value to  moca events
 *  Returns       : none
 * NOTE: Take care of deregister scenario as well
 ******************************************************************************/
MOCA_STATUS MOCA_UpdateEventHandlerMask(MOCA_HANDLE handlerId,ULONG mask)
{
    ULONG handlerCount;
    MOCA_STATUS status = MOCA_STATUS_NOT_OK;
    UBYTE err = 0;

    MOCA_LOG_FN_ENTRY(("MOCA_UpdateEventHandlerMask"));
    OSSemPend(f_mocaSyncSem, OS_NO_TIMEOUT, &err);
    for(handlerCount=0;handlerCount<MAX_MOCA_EVENT_HANDLERS;handlerCount++)
    {
        if(handlerId == (MOCA_HANDLE)f_notifyMOCAEventHandler[handlerCount].handlerID)
        {
            f_notifyMOCAEventHandler[handlerCount].mask |= mask;
            MOCA_LOG_INFO(("Hanlder found for mask update"));
            status = MOCA_STATUS_OK;
            break;
        }
        else
        {
            MOCA_LOG_ERROR(("No Hanlder found for mask update"));
        }
    }
    OSSemPost(f_mocaSyncSem);
    MOCA_LOG_FN_EXIT((" status : 0x%x",status));
    return status;
}


/******************************************************************************
*  Function Name : IsHandlerAlreadyRegistered
*  Description   : This function is to check if listeners already registered.
*  Input Params  : MOCA_HANDLE: Listener handle
*
*  Output Params : none
*  Changes       : none
*  Returns       : none
*
******************************************************************************/
static MOCA_STATUS IsHandlerAlreadyRegistered(MOCA_HANDLE handlerID)
{
    MOCA_STATUS status = MOCA_STATUS_NOT_OK;
    ULONG handlerCount;
    for(handlerCount=0;handlerCount<MAX_MOCA_EVENT_HANDLERS;handlerCount++)
    {
        if(f_notifyMOCAEventHandler[handlerCount].handlerID == handlerID)
        {
            status = MOCA_STATUS_OK;
        }
    }
    return status;
}

/******************************************************************************
 *
 *  Function Name : NotifyEventHandler
 *  Description   : This function is to notify listeners registered.
 *  Input Params  : event_payload: event and payload specific to event
 *
 *  Output Params : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void NotifyEventHandler(MOCA_EVENT_HANDLER *eventPayload)
{
    ULONG handlerCount;
    UBYTE err = 0;

    OSSemPend(f_mocaSyncSem, OS_NO_TIMEOUT, &err);
    for(handlerCount=0;handlerCount<MAX_MOCA_EVENT_HANDLERS;handlerCount++)
    {
        if(f_notifyMOCAEventHandler[handlerCount].handler != NULL)
        {
            if(eventPayload->event &
               f_notifyMOCAEventHandler[handlerCount].mask)
            {
                MOCA_LOG_INFO(("NotifyEventHandler called for Event handler: %#x",f_notifyMOCAEventHandler[handlerCount].handler));
                f_notifyMOCAEventHandler[handlerCount].handler(eventPayload);
            }
        }
    }
    OSSemPost(f_mocaSyncSem);
}

/******************************************************************************
 *
 *  Function Name : GetAppSrvActionFailedEvent
 *  Description   : This function is to convert event to failed event from App.
 *  Input Params  : appEvent:Event which is requested by APP
  * Returns       : Failed Event
 *
 ******************************************************************************/
static ULONG GetAppSrvActionFailedEvent(ULONG appEvent)
{
    ULONG event = MOCA_EVENT_INVALID;

    MOCA_LOG_FN_ENTRY(("GetAppSrvActionFailedEvent"));
    switch(appEvent)
    {
        case MOCA_EV_SET_PARAMS:
        {
            event = MOCA_EVENT_APP_SET_PARAMS_FAILED;
        }
        break;
        case MOCA_EV_RESET:
        {
            event = MOCA_EVENT_APP_NW_RESET_FAILED;
        }
        break;
        case MOCA_EV_ACTIVATE:
        {
            event = MOCA_EVENT_APP_ACTIVATE_FAILED;
        }
        break;
        case MOCA_EV_DISABLE:
        {
            event = MOCA_EVENT_APP_DISABLE_FAILED;
        }
        break;
        case MOCA_EV_ENABLE:
        {
            event = MOCA_EVENT_APP_ENABLE_FAILED;
        }
        break;
        default:
        {
            MOCA_LOG_ERROR(("Invalid Event "));
        }
        break;
    }
    MOCA_LOG_FN_EXIT(("AppEvent[in]:0x%x and event[out]:%#x",appEvent,event));
    return event;
}


/*******************************************************************************
 *  Function Name : MOCA_NotifyAPPBridgeInitEvent
 *  Description   : This function is to notify Bridge Init to APP.
 *  Parameters    : payload: Event Payload.
 *  Returns       : NONE
 ******************************************************************************/

void MOCA_NotifyAPPBridgeInitEvent(void)
{
    MOCA_EVENT_HANDLER mocaPld;

    MOCA_LOG_FN_ENTRY(("MOCA_NotifyAPPBridgeInitEvent"));
    if(NULL == f_notifyMOCAEventHandler)
    {
        return;
    }
    /* Only Valid handler is parsed */
    memset_s((void *)&mocaPld,(rsize_t)sizeof(MOCA_EVENT_HANDLER),
            0,(rsize_t)sizeof(MOCA_EVENT_HANDLER));

    mocaPld.event = MOCA_EVENT_APP_BRIDGE_INIT;
    /* notify moca_config to APP*/
    memcpy_s((void*)mocaPld.payload.bridgeInit.interfaceName,
    MAX_INTERFACE_NAME_LEN,
    (const void*)BRIDGE_INTERFACE_NAME,BRIDGE_INTERFACE_NAME_LEN);
    mocaPld.payload.joinedEvent.interfaceName[BRIDGE_INTERFACE_NAME_LEN] = '\0';
    NotifyEventHandler(&mocaPld);
    MOCA_LOG_MILESTONE(("Update App about Bridge INIT"));
}

