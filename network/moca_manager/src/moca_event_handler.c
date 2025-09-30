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
*  Task/Module Name  : MOCA Event Handler
*  File Name         : moca_event_handler.c
*  Author            : Kishan Godugu
*  Originated        :
*
*  Description       : This File handles the MOCA network events and parameters from EPG
*
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
    /*system Includes */
#include "type.h"
#include "string.h"


/* CMCF Includes */
#include "system_common.h"
#include "systemconfig_common.h"
#include "systemconfig.h"

/*CDI Include */
#include "xmoca.h"

/*ucos headers*/
#include "ucos.h"

/* Intermodule includes */
#include "moca_api.h"
#include "moca_common.h"
#include "moca_lib_interface.h"
#include "moca_cfg.h"

/* SafeC includes */
#ifdef SAFEC_LIB_SUPPORT
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#endif

#ifdef MOCA_DEBUG
static char *MocaEvent2String(uint32_t event);
#endif
/*******************************************************************************
 *  Function Name : MOCA_MainEventCB
 *  Description   : Event handler for both driver and .EPG events
 *  Parameters    : INPUT: pdata; event fd
 *  Returns       : NONE
 ******************************************************************************/

void MOCA_XmocaEventHandler( int32_t fd)
{
    int32_t ret = 0;
    XMoCAEvent xmoca_event;
    XMoCAStatus moca_status;
    XMoCANetworkInfo network_info;
    XMoCAInterfaceInfo interface_info;
    MOCA_STATUS sys_status = MOCA_STATUS_NOT_OK;

    MOCA_LOG_FN_ENTRY("MOCA_XmocaEventHandler");

    do{
        /* Get the received event. */
        memset_s((void *)&xmoca_event, (rsize_t)sizeof(XMoCAEvent), 0, (rsize_t)sizeof(XMoCAEvent));

        ret = xmoca_get_event(fd, &xmoca_event);

        if (ret == 0)
        {
            MOCA_LOG_MILESTONE(("Received MoCA helper event ::\"%s\":: for interface \"%s\".",
                    MocaEvent2String(xmoca_event.event),
                    xmoca_event.ifName));
            switch (xmoca_event.event)
            {
                case XMOCA_EVENT_NODE_JOINED:
                {
                    if(MOCA_STATUS_OK == \
                            MOCA_GetInterfaceStatus(xmoca_event.ifName,&moca_status))
                    {
                        MOCA_NotifyUpdateAPPMOCAEvent(xmoca_event.event,(void*)&moca_status.currentFrequency);
                        MOCA_NotifyUpdateMOCAConfigParams(moca_status.currentFrequency);
                    }
#ifdef MOCA_DEBUG
                    MOCA_GetInterfaceInfo(xmoca_event.ifName,&interface_info);
                    MOCA_GetNetworkInfo(xmoca_event.ifName,&network_info);
#endif
                    break;
                }
                case XMOCA_EVENT_NODE_DROPPED:
                {
                    /* Assuming EPG calls reconfigure*/
                    if(MOCA_STATUS_OK == \
                            MOCA_GetInterfaceStatus(xmoca_event.ifName,&moca_status))
                    {
                        /* Interface state will be down if disable moca is called*/
                        if(XMOCA_INTERFACE_STATE_LINK_DOWN == moca_status.interfaceState &&
                           MOCA_RE_ACTIVATE_REQ == MOCA_GetReConfigureReq())
                        {
                            MOCA_SetReConfigureReq(MOCA_INVALID_REQ);
                            sys_status = MOCA_EnableInterface(xmoca_event.ifName);
                            MOCA_LOG_MILESTONE(("MOCA Re-Activate is complete with system status: %#x",sys_status));
                        }
                        else if(XMOCA_INTERFACE_STATE_LINK_DOWN == moca_status.interfaceState &&
                            MOCA_CONFIGURE_REQ== MOCA_GetReConfigureReq())
                        {
                            MOCA_CONFIGURATION currentConfig ={0};
                            MOCA_SetReConfigureReq(MOCA_INVALID_REQ);
                            if (MOCA_GetMocaConfig(&currentConfig) == MOCA_STATUS_OK)
                            {
                                sys_status = MOCA_ConfigureInterface(xmoca_event.ifName,&currentConfig);
                            }
                            MOCA_LOG_MILESTONE(("MOCA Re-Configure is complete with system status: %#x",sys_status));
                        }
                    }
                    MOCA_NotifyUpdateAPPMOCAEvent(xmoca_event.event,NULL);
                    break;
                }
                case XMOCA_EVENT_NETWORK_RESET:
                case XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED:
                case XMOCA_EVENT_NETWORK_NC_HANDOFF:
                case XMOCA_EVENT_RESET_FAILED:
                case XMOCA_EVENT_L2ME_SUCCESS:
                case XMOCA_EVENT_L2ME_FAILED:
                case XMOCA_EVENT_ADMISSION_FAILED_PWD:
                case XMOCA_EVENT_ADMISSION_FAILED_TURBO:
                {
                    MOCA_NotifyUpdateAPPMOCAEvent(xmoca_event.event,NULL);
#ifdef MOCA_DEBUG
                    MOCA_GetInterfaceStatus(xmoca_event.ifName,&moca_status);
#endif
                }
                break;
                default:
                {
                    MOCA_LOG_INFO(("MOCA Event \"%d\": not handled.",xmoca_event.event));
                    break;
                }
            }
        }
    }while(0);
}

#ifdef MOCA_DEBUG
static char *MocaEvent2String(uint32_t event)
{
    static char temp_str[64];  /* Keep 10+1 char for Hexa value. */
    char *xmoca_event_str = NULL;

    switch (event)
    {
        case XMOCA_EVENT_NODE_JOINED:
            xmoca_event_str = "XMOCA_EVENT_NODE_JOINED";
            break;
        case XMOCA_EVENT_NODE_DROPPED:
            xmoca_event_str = "XMOCA_EVENT_NODE_DROPPED";
            break;
        case XMOCA_EVENT_NETWORK_RESET:
            xmoca_event_str = "XMOCA_EVENT_NETWORK_RESET";
            break;
        case XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED:
            xmoca_event_str = "XMOCA_EVENT_NETWORK_TOPOLOGY_CHANGED";
            break;
        case XMOCA_EVENT_NETWORK_NC_HANDOFF:
            xmoca_event_str = "XMOCA_EVENT_NETWORK_NC_HANDOFF";
            break;
        case XMOCA_EVENT_RESET_FAILED:
            xmoca_event_str = "XMOCA_EVENT_RESET_FAILED";
            break;
        case XMOCA_EVENT_L2ME_SUCCESS:
            xmoca_event_str = "XMOCA_EVENT_L2ME_SUCCESS";
            break;
        case XMOCA_EVENT_L2ME_FAILED:
            xmoca_event_str = "XMOCA_EVENT_L2ME_FAILED";
            break;
        default:
            snprintf(temp_str, sizeof(temp_str), "<Unknown event %#x>", event);
            xmoca_event_str = temp_str;
            break;
    }
    return xmoca_event_str;
}

#endif /*#ifdef MOCA_DEBUG*/

