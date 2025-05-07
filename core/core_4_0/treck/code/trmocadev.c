/************************************************************************************
 *  Copyright (c)  : CISCO  Video technologies India Ltd.
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO  Video technologies India Ltd.
 *  without whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ************************************************************************************
 *
 *  Project Name        :CORE
 *  Task/Module Name    :treck
 *  File Name           :trmocadev.c
 *  Author              :sanjeev murthy
 *  Originated          :*
 *  Description         : MOCA interface to manage return path and MOCA events.
 *
 *************************************************************************************/

/* ANSI includes */
#include "type.h"
#include "ucos.h"
#include "coretask.h"
#include "apitype.h"
#include "apixdbg.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"
#include "safec_mem_lib.h"

/* inter module headers*/
#include "moca_api.h"

/* intra module headers */
#include "apiofs.h"
#include "ipevent.h"
#include "trmocadev.h"
#include "apibridge.h"


/* Debug */
#include "coredbg.h"

static void MocaEventCallback(MOCA_EVENT_HANDLER *event_payload);
static void MocaProcessJoinedEvent(MOCA_EVENT_HANDLER *event_payload);
static void MocaProcessDroppedEvent(MOCA_EVENT_HANDLER *event_payload);

/******************************************************************************
 *
 *  Function Name : MocaHandlerInit
 *  Description   : This is used to register callback with MOCA to receive 
 *                  Network events .
 *
 *  Input Params  : none
 *  Output Params : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

void MocaHandlerInit(void)
{
    MOCA_HANDLE mocaHandle = 0;
    mocaHandle = MOCA_API_RegisterEventHandler(MocaEventCallback, MOCA_EVENTS_MASK);
    MOCA_DBG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "MocaHandlerInit",
                  "mocaHandle =%d",mocaHandle));
}


/******************************************************************************
 *
 *  Function Name : MocaEventCallback
 *  Description   : callback to handle all moca events 
 *
 *  Input Params  : event_payload: event and payload specific to event
 *  Output Params : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/

static void MocaEventCallback(MOCA_EVENT_HANDLER *event_payload)
{
    if(event_payload == NULL)
    {
        MOCA_DBG((CORE_SEVERITY_NONE,
          INS_FILE_LINE,
          "MocaEventCallback",
          "NULL payload "));
        return;
    }
    MOCA_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "MocaEventCallback",
              "event_payload->event = %d",event_payload->event));

    switch(event_payload->event)
    {
        case MOCA_EVENT_NODE_JOINED:
        {

            MocaProcessJoinedEvent(event_payload);
            break;
        }
        case MOCA_EVENT_NODE_DROPPED:
        {
            MocaProcessDroppedEvent(event_payload);
            break;
        }
#ifdef ENABLE_BRIDGE_SUPPORT
        case MOCA_EVENT_APP_BRIDGE_INIT:
        {
            BridgeOpenInitilization(event_payload->payload.bridgeInit.interfaceName, ETHERNET_INTERFACE_NAME , MOCA_INTERFACE_NAME);
            break;
        }
#endif
        default:
        {
            MOCA_DBG((CORE_SEVERITY_NONE,
                     INS_FILE_LINE,
                     "MocaEventCallback",
                     "invalid MOCA event %d",event_payload->event));
            break;
        }
    }
}

/******************************************************************************
 *
 *  Function Name : MocaHandlerGetInterfaceName
 *  Description   : provide interface name specifc to Network device type 
 *  Input Params  : device type 
 *                  instance of device
 *  Output Params : interface name for device
 *  Changes       : none
 *  Returns       : OK on success NOT_OK on failure
 *
 ******************************************************************************/

STATUS MocaHandlerGetInterfaceName(NW_DEV_TYPE dev_type, char *iface_name)
{
    STATUS status = NOT_OK;

    if(dev_type == MOCA_DEV)
    {
        memcpy_s((void*)iface_name,
                 MAX_INTERFACE_NAME_LEN,
        (const void*)MOCA_INTERFACE_NAME,MOCA_INTERFACE_NAME_LEN);

        iface_name[MOCA_INTERFACE_NAME_LEN] = '\0';

        status = OK;
    }
    MOCA_DBG((CORE_SEVERITY_NONE,
              INS_FILE_LINE,
              "MocaHandlerGetInterfaceName",
              "status = %d",status));

    return status;
}

/******************************************************************************
 *
 *  Function Name : MocaProcessJoinedEvent
 *  Description   : process the joined event
 *  Input Params  : event_payload: event and payload specific to event
 *  Output Params : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void MocaProcessJoinedEvent(MOCA_EVENT_HANDLER *event_payload)
{
    IP_PL_NW_DEV_CARRIER_STATUS pl_nw_dev_carrier_status = {0};

    memset_s((void *)(&pl_nw_dev_carrier_status), (rsize_t)sizeof(IP_PL_NW_DEV_CARRIER_STATUS),
             0, (rsize_t)sizeof(IP_PL_NW_DEV_CARRIER_STATUS));

    pl_nw_dev_carrier_status.carrier_status = NW_DEV_CARRIER_DETECTED;

    strcpy_s((void*)pl_nw_dev_carrier_status.iface_name, (rsize_t)MAX_INTERFACE_NAME_LEN,
             (const void*)event_payload->payload.joinedEvent.interfaceName);

    if(OS_NO_ERR != OSQEasyPost(&pl_nw_dev_carrier_status,
                                sizeof(IP_PL_NW_DEV_CARRIER_STATUS),
                                IP_EV_QUEUE,
                                OSGetTaskID(),
                                IP_TASK,
                                IP_EV_NW_DEVICE_CARRIER_STATUS))
    {
        MOCA_DBG((CORE_SEVERITY_NONE,
                  INS_FILE_LINE,
                  "MocaProcessJoinedEvent",
                  "IP_EV_NW_DEVICE_CARRIER_STATUS post failed"));
    }
}

/******************************************************************************
 *
 *  Function Name : MocaProcessDroppedEvent
 *  Description   : process the Drop event
 *  Input Params  : event_payload: event and payload specific to event
 *  Output Params : none
 *  Changes       : none
 *  Returns       : none
 *
 ******************************************************************************/
static void MocaProcessDroppedEvent(MOCA_EVENT_HANDLER *event_payload)
{
    IP_PL_NW_DEV_CARRIER_STATUS pl_nw_dev_carrier_status = {0};

    memset_s((void *)(&pl_nw_dev_carrier_status), (rsize_t)sizeof(IP_PL_NW_DEV_CARRIER_STATUS),
             0, (rsize_t)sizeof(IP_PL_NW_DEV_CARRIER_STATUS));

    pl_nw_dev_carrier_status.carrier_status = NW_DEV_CARRIER_NOT_DETECTED;

    strcpy_s((void*)pl_nw_dev_carrier_status.iface_name, (rsize_t)MAX_INTERFACE_NAME_LEN,
    (const void*)event_payload->payload.droppedEvent.interfaceName);
    if(OS_NO_ERR != OSQEasyPost(&pl_nw_dev_carrier_status,
                                sizeof(IP_PL_NW_DEV_CARRIER_STATUS),
                                IP_EV_QUEUE,
                                OSGetTaskID(),
                                IP_TASK,
                                IP_EV_NW_DEVICE_CARRIER_STATUS))
    {
        MOCA_DBG((CORE_SEVERITY_NONE,
                 INS_FILE_LINE,
                 "MocaProcessDroppedEvent",
                 "IP_EV_NW_DEVICE_CARRIER_STATUS post failed"));
    }
}

