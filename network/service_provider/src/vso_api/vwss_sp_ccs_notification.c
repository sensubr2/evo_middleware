/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : Service Provider Context and Control Services
*  Task/Module Name    : SP CCS
*  File Name           : vwss_sp_ccs_notification.c
*  Author              : Vamsi Krishna U
*  Originated          : 18-Feb-2016
*
*  Description         : This file provides the interfaces to interact
*                        with the CCS module

*
******************************************************************************/
    /* standard library includes */

#ifdef ENABLE_VWS_NOTIFICATION_SERVER_SUPPORT
#include "time.h"
#include "sqlite3.h"
    /* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"


#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"

#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apirtc.h"
#include "apimodem.h"
#include "apidev.h"
#include "apicontext.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "api_ffs.h"
#include "locator.h"
#include "apidld.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* APP ENGINE INCLUDES */
#include "storage.h"

    /* VWSS includes */
#include "vws_json.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vws_mem.h"

#include "vws_platform.h"
#include "appbase.h"
#include "streamstate.h"
#include "parental.h"
#include "remoteaction.h"
#include "transportstream.h"
#include "videoguard.h"
#include "vwss_sp_ccs.h"
#include "vwss_sp_ccs_notification.h"
#ifdef ENABLE_RCE_SUPPORT
#include "ceb_api.h"
#include "uplayer.h"
#endif
#include "vws_cmn_cfg.h"

STATUS VWSS_CCS_SP_NotifyCAViewingStatus(ULONG viewing_problem)
{
    STATUS status =OK;
    SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS *notification=NULL;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("\nVWSS_CCS_SP_NotifyCAViewingStatus viewing_problem=%ld \n",viewing_problem));

    notification=VWS_alloc(sizeof(SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS));    /*Memory allocation is required as this is function arg for new thread*/
    if(notification !=NULL)
    {
        memset((void*)notification,0,sizeof(SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS));
        notification->viewing_problem = viewing_problem;
        strcpy((char*)notification->event_type,JSON_STRING_EVENTTYPE_PLAYERSTATECHANGED);
        status=VWSS_ProcessPlayoutMainEventNotification((void *)notification);
        /*Client will free memory*/
    }
    else
    {
        VWSS_LOG_ERROR(("VWSS_CCS_SP_NotifyCAViewingStatus: Malloc failed.."));
        status=ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

STATUS VWSS_CCS_SP_NotifyStreamState(ULONG stream_notification,STREAM_TYPE stream_type,LOCATOR *loc,ULONG speed, ULONG pos,UBYTE delivery_type,UBYTE delivery_sub_type)
{
    STATUS status = OK;
    SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS *notification=NULL;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("\nVWSS_CCS_SP_NotifyStreamState stream_notification=%ld stream_type %d speed =%ld pos = %ld\n",stream_notification,stream_type ,speed,pos));

    notification=VWS_alloc(sizeof(SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS));   /*Memory allocation is required as this is function arg for new thread*/

    if(notification != NULL)
    {
        memset((void*)notification,0,sizeof(SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS));
        notification->notification = stream_notification;
        notification->speed=speed;
        notification->position=pos;
        notification->stream_type=stream_type;
        memcpy(&(notification->locator),loc,sizeof(LOCATOR));

        switch(stream_notification)
        {
            case E_XPVR_NOTIFY_REACHED_END:   /*EOF*/
            case E_XPVR_NOTIFY_REACHED_BEGIN:  /*BOF*/
            case E_XPVR_NOTIFY_OFFSET:           /*SEEK*/
            case E_XPVR_NOTIFY_SPEED:           /*speed change*/
            case E_XPVR_NOTIFY_STOP_PLAY:
            case E_XPVR_NOTIFY_STOP_LIVE:
                    strcpy((char*)notification->event_type,JSON_STRING_EVENTTYPE_PLAYERSTATECHANGED);
                    status=VWSS_ProcessPlayoutMainEventNotification((void *)notification);
            break;
            case E_XPVR_NOTIFY_START_LIVE:
            case E_XPVR_NOTIFY_START_PLAY:
                    strcpy((char*)notification->event_type,JSON_STRING_EVENTTYPE_CONTENTCHANGE);
                    status=VWSS_ProcessPlayoutMainEventNotification((void *)notification);
            break;
            default:
            break;
        }

         /*Client will free memory*/
    }
    else
    {
         VWSS_LOG_ERROR(("VWSS_CCS_SP_NotifyStreamState: Malloc failed.."));
         status=ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

void VWSS_CCS_SP_NotifySignalState(TUNING_STATUS current_tuning_status)
{
    SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS *notification=NULL;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("\nVWSS_CCS_SP_NotifySignalState tuning status=%d\n",current_tuning_status));

    notification=VWS_alloc(sizeof(SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS));    /*Memory allocation is required as this is function arg for new thread*/
    if(notification !=NULL)
    {
        memset((void*)notification,0,sizeof(SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS));
        notification->tuning_status=current_tuning_status;
        strcpy((char*)notification->event_type,JSON_STRING_EVENTTYPE_PLAYERSTATECHANGED);
        VWSS_ProcessPlayoutMainEventNotification((void *)notification);
         /*Client will free memory*/
    }
    else
    {
        VWSS_LOG_ERROR(("VWSS_CCS_SP_NotifySignalState: Malloc failed.."));
    }

}

STATUS VWSS_CCS_SP_NotifyMuteChange(BOOLEAN mute_update)
{
    SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS *notification=NULL;

    VWSS_LOG_FN_ENTRY();
    VWSS_LOG_INFO(("\VWSS_CCS_SP_NotifyMuteChange mute=%d",mute_update));

    notification=VWS_alloc(sizeof(SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS));    /*Memory allocation is required as this is function arg for new thread*/
    if(notification !=NULL)
    {
        memset((void*)notification,0,sizeof(SP_CCS_PLAYOUT_MAIN_NOTIFICATION_PARAMS));
        strcpy((char*)notification->event_type,JSON_STRING_EVENTTYPE_PLAYERSTATECHANGED);
        VWSS_ProcessPlayoutMainEventNotification((void *)notification);
         /*Client will free memory*/
    }
    else
    {
        VWSS_LOG_ERROR(("VWSS_CCS_SP_NotifyMuteChange: Malloc failed.."));
    }

}

#endif
