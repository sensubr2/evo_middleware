/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in CISCO/NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Service Provider Referemce API notification implementation
*  Task/Module Name     : sp ref notification
*  File Name                   : vwss_sp_ref_notification.c
*  Author                       : Sourav Dutta
*  Originated                  : 29-July-2016
*
*  Description         : This file provides the interfaces to provide notifications
*
******************************************************************************/

/* standard library includes */
#include "time.h"
/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemtime.h"
#include "systemutil_json.h"
#include "threadpool_api.h"
/*PPM include*/
#include "apippm.h"

#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"
#include "xpush_types.h"

/* API includes */
#include "apisvm.h"
#include "locator.h"
#include "content_util.h"
#include "apicagen.h"
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_mem_lib.h"
#include "safec_str_lib.h"
#include "streamstate.h"

#include "apirtc.h"
#include "apicagen.h"
#include "apicaprv.h"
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
#include "content_util.h"

#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"


/* LPS includes */
#include "lpsapi_common.h"

#include "memcfg.h"

#ifdef FEATURE_BLUETOOTH
#include "bluetooth.h"
#endif

/* VWSS includes */
#include "vws_json.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_common.h"
#include "vws_mem.h"
#include "vwss_sp.h"
#include "vwss_sp_util.h"
#include "vwss_sp_common.h"
#include "vwss_sp_ref_notification.h"
#include "vws_platform.h"
#include "vwss_util.h"
#include "dp_db_planner.h"
#include "dpa_json_ref.h"
#include "dpa_json.h"
#include "dpa_json_ref_util.h"
#include "dp_api.h"
#include "dp_db_planner.h"
#include "vwss_sp_ref_devices.h"
#include "vwss_sp_ref_volume_notification.h"

#define  MAX_NOTIFICATION_CACHE 8

typedef struct _SP_REF_PLANNER_NOTIFICATION_CACHE_
{
    ULONG                               prog_id;
    PPM_API_RECORD_NOTIFICATION_TYPE    record_notification_type;
}SP_REF_PLANNER_NOTIFICATION_CACHE;

/* RNC_XMPP_ADPT_Publishnode is declared in ip_xmpp_adpt.h, but not adding this file
   here as it has dependency on too many RNC include files. Could not locate include
   file sysinit_api.h required by rnc.h */
extern SYSTEM_STATUS RNC_XMPP_ADPT_Publishnode(const char *nodeName, const char *nsName, const char *nsURL, const char *payloadTitle, const char *messagePayload);

static SYSTEM_STATUS SendPlannerUpdateNotification(SP_REF_PLANNER_NOTIFICATION_INFO    notification_info);
static SYSTEM_STATUS GetPlannerBookingSchema(DPA_JSON_REF_PLANNER_INFO *dp_request_params, UBYTE *content_identifier);
static SYSTEM_STATUS GetPlannerDeletedSchema(VWS_JSON_Context_t *json_resp, UBYTE *content_identifier);
static BOOLEAN IsRedundantNotification(ULONG prog_id, PPM_API_RECORD_NOTIFICATION_TYPE record_notification_type);
#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS GetPlannerTranscodeSchema(DPA_JSON_REF_TRANSCODE_PLANNER_INFO *dp_request_params, UBYTE *content_identifier);
#endif /*ENABLE_SYNC_AND_GO*/
static SYSTEM_STATUS SendVolumeChangeNotification(SP_REF_VOLUME_NOTIFICATION_INFO *notify_volume);
static SYSTEM_STATUS AddVolumeInfo(SP_REF_VOLUME_NOTIFICATION_INFO *notify_volume);

STATUS VWSS_SP_Ref_NotifyVolumeState(BYTE left_level, BYTE right_level, BOOLEAN mute_state,
                                              SP_REF_VOLUME_NOTIFICATION_TYPE notification_type)
{
    STATUS status = OK;
    SP_REF_VOLUME_NOTIFICATION_INFO *notify_volume = NULL;
#ifdef THREAD_POOL_ENABLE
    THREADPOOL_API_JOB_HANDLE job_handle=0;
#endif

    VWSS_LOG_FN_ENTRY();

    /*Memory allocation is required as this is function arg for new thread*/
    notify_volume = (SP_REF_VOLUME_NOTIFICATION_INFO *)VWS_alloc(sizeof(SP_REF_VOLUME_NOTIFICATION_INFO));

    if(notify_volume != NULL)
    {
        memset_s((void*)notify_volume,sizeof(SP_REF_VOLUME_NOTIFICATION_INFO),0,sizeof(SP_REF_VOLUME_NOTIFICATION_INFO));
        notify_volume->left_level = left_level;
        notify_volume->right_level = right_level;
        notify_volume->mute_state = mute_state;
        notify_volume->notification_type = notification_type;

#ifdef THREAD_POOL_ENABLE
        (void) THREADPOOL_API_AddJob(VWSS_SP_GetThreadPoolHandle(),
                                        THREADPOOL_HIGH_PRIORITY,
                                        (THREADPOOL_JOB_FUNC)SendVolumeChangeNotification,
                                        (void *)notify_volume,
                                        NULL,
                                        &job_handle);
#else
        if (!SYSTEM_STATUS_IS_OK(SendVolumeChangeNotification(notify_volume)))
        {
            status = ERROR;
        }
#endif
    }
    else
    {
        VWSS_LOG_ERROR(("VWSS_SP_Ref_NotifyVolumeState : Malloc failed.."));
        status = ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static BOOLEAN IsRedundantNotification(ULONG prog_id, PPM_API_RECORD_NOTIFICATION_TYPE record_notification_type)
{

    UBYTE loop_index = 0;
    static SP_REF_PLANNER_NOTIFICATION_CACHE notification_cache[MAX_NOTIFICATION_CACHE]={{0}};
    BOOLEAN slot_assigned = false;
    BOOLEAN is_redundant = false;

    VWSS_LOG_FN_ENTRY();

    if(record_notification_type != PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED && \
        record_notification_type != PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED  )
    {
        VWSS_LOG_INFO(("\n We don't avoid this redundant notification",record_notification_type));
        return is_redundant;
    }

    VWSS_LOG_INFO(("\n Incoming Progid [%d]  Notification [%d]",prog_id,record_notification_type));

    VWSS_LOG_INFO(("\n Check is redudant"));
    /*Check redundant notifcation and ignore it*/
    for(loop_index = 0;loop_index < MAX_NOTIFICATION_CACHE; loop_index++)
    {
        if(notification_cache[loop_index].prog_id == prog_id && \
            notification_cache[loop_index].record_notification_type == record_notification_type )
        {
            is_redundant = true;
            VWSS_LOG_INFO(("\n yes redundant"));
            return is_redundant;
        }
    }

    /*Cache the new notification*/
    VWSS_LOG_INFO(("\n Cache the new notification"));

    if(record_notification_type == PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED)
    {
        /* Try to make use of existing slot cached for this programid, otherwise duplicate
        * entries are possible to get added in to cache.
        *  ex: Progid 1 started, stopped. Again progid 1 started and stopped.
        */
        for(loop_index = 0;loop_index < MAX_NOTIFICATION_CACHE; loop_index++)
        {
            if(notification_cache[loop_index].prog_id == prog_id && \
                notification_cache[loop_index].record_notification_type == PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED)
            {
                notification_cache[loop_index].record_notification_type = record_notification_type;
                slot_assigned = true;
                VWSS_LOG_INFO(("\n Notification change from STOPPED to STARTED[%d]",record_notification_type));
                VWSS_LOG_INFO(("\nSLOT NO[%d] progid[%d] notification[%d]",loop_index,notification_cache[loop_index].prog_id,notification_cache[loop_index].record_notification_type));
                break;
            }

        }
    }

    if(slot_assigned == false)
    {
        /*Check to reuse slot to cache new notification*/
        for(loop_index = 0;loop_index < MAX_NOTIFICATION_CACHE; loop_index++)
        {
            /*Update the cach slot notification when started ----> stopped*/
            if(notification_cache[loop_index].prog_id == prog_id && \
                notification_cache[loop_index].record_notification_type == PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED &&\
                record_notification_type == PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED )
            {
                notification_cache[loop_index].record_notification_type = record_notification_type;
                slot_assigned = true;
                VWSS_LOG_INFO(("\n Notification change from STARTED to STOPPED[%d]",record_notification_type));
                VWSS_LOG_INFO(("\nSLOT NO[%d] progid[%d] notification[%d]",loop_index,notification_cache[loop_index].prog_id,notification_cache[loop_index].record_notification_type));
                break;
            }

            /*Reused any slot with stopped state, when new program start notification has come*/
            if(notification_cache[loop_index].record_notification_type == PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED &&\
                record_notification_type == PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED)
            {
                notification_cache[loop_index].prog_id = prog_id;
                notification_cache[loop_index].record_notification_type = record_notification_type;
                slot_assigned = true;
                VWSS_LOG_INFO(("\n Notification change from STOPPED to STARTED[%d]",record_notification_type));
                VWSS_LOG_INFO(("\nSLOT NO[%d] progid[%d] notification[%d]",loop_index,notification_cache[loop_index].prog_id,notification_cache[loop_index].record_notification_type));
                break;
            }
        }

        if(slot_assigned == false)
        {
            /*Get fresh slot to cache new notification, executes rarely after recording reaching max SR*/
            for(loop_index = 0;loop_index < MAX_NOTIFICATION_CACHE; loop_index++)
            {
                if(notification_cache[loop_index].prog_id == 0 && record_notification_type == PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED )
                {
                    notification_cache[loop_index].prog_id = prog_id;
                    notification_cache[loop_index].record_notification_type = record_notification_type;
                    slot_assigned = true;
                    VWSS_LOG_INFO(("\n New Slot assinged"));
                    VWSS_LOG_INFO(("\nSLOT NO[%d] progid[%d] notification[%d]",loop_index,notification_cache[loop_index].prog_id,notification_cache[loop_index].record_notification_type));
                    break;
                }
            }

            /* Safe side handling - If all slots occupied and says recording inprogress (reaches cache max limit),
             * it means something went wrong because of which stop notification not received and updated.
             * Then reset the cache.
             */
            if(slot_assigned == false && record_notification_type == PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED )
            {

                VWSS_LOG_ERROR(("\n ERROR - SLOT NOT FREE, RESET THE CACHE ALL SLOT"));

                for(loop_index = 0;loop_index < MAX_NOTIFICATION_CACHE; loop_index++)
                {
                    notification_cache[loop_index].prog_id = 0;
                    notification_cache[loop_index].record_notification_type = 0;
                }
                notification_cache[0].prog_id = prog_id;
                notification_cache[0].record_notification_type = record_notification_type;
                slot_assigned = true;
                VWSS_LOG_INFO(("\n New Slot assinged"));
                VWSS_LOG_INFO(("\nprogid[%d] notification[%d]",notification_cache[0].prog_id,notification_cache[0].record_notification_type));

            }

            if(slot_assigned == false)
            {
                VWSS_LOG_INFO(("\nTHIS NOTIFICATION CONSIDERED AS REDUNTANT AND A LATE NOTIFICATION"));
                is_redundant = true;
            }
        }

    }

    return is_redundant;

}

static SYSTEM_STATUS SendVolumeChangeNotification(SP_REF_VOLUME_NOTIFICATION_INFO *notify_volume)
{
    SYSTEM_STATUS       status = VWSS_API_STATUS_OK;
    VWS_JSON_Context_t  json_resp = {0};

    VWSS_LOG_FN_ENTRY();

    do{
        if (!notify_volume || (notify_volume->notification_type == SP_REF_NOTIFICATION_TYPE_INVALID))
        {
            status = VWSS_API_STATUS_ERROR;
            break;
        }

        VWSS_LOG_INFO((" left volume 0x%x right volume 0x%x mute state 0x%x notification type 0x%x",
                            notify_volume->left_level, notify_volume->right_level, notify_volume->mute_state, notify_volume->notification_type));

        if (!SYSTEM_STATUS_IS_OK(status = AddVolumeInfo(notify_volume)))
        {
            VWSS_LOG_ERROR(("AddVolumeInfo failed .. "));
            break;
        }

        VWSS_LOG_INFO((" mute state 0x%x audio percentage %d", notify_volume->mute_state, notify_volume->audio_level_percentage));

        /*prepare JSON volume object*/
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_Context_Init failed"));
            break;
        }

        json_resp.respCb = NULL;
        json_resp.userData = NULL;

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_resp,JSON_STRING_EVENTTYPE, REF_VOLUME_NOTIFICATION_EVENTTYPE)))
        {
            VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON failed"));
            status = VWSS_API_STATUS_ERROR;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&json_resp, JSON_STRING_VOLUMESTATE)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_AddItem failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Bool_Property_To_JSON(&json_resp, JSON_STRING_MUTE, notify_volume->mute_state)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Bool_Property_To_JSON failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_Format_Uint32_Property_To_JSON(&json_resp, JSON_STRING_VOLUMELEVEL, notify_volume->audio_level_percentage)))
        {
            VWSS_LOG_ERROR(("VWS_Format_Uint32_Property_To_JSON failed"));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed "));
            break;
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed "));
            break;
        }

    }while(0);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        RNC_XMPP_ADPT_Publishnode(REF_VOLUME_NOTIFICATION_NODE_NAME,
                                  REF_VOLUME_NOTIFICATION_NAMESPACE,
                                  REF_VOLUME_NOTIFICATION_NAMESPACE_URL,
                                  REF_VOLUME_NOTIFICATION_EVENTTYPE,
                                  json_resp.buffer);
    }

    if(!SYSTEM_STATUS_IS_OK(VWS_JSON_Context_Term(&json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_Context_Term failed"));
        status = VWSS_API_STATUS_ERROR;
    }

    if (!SYSTEM_STATUS_IS_OK(VWS_free(notify_volume)))
    {
        VWSS_LOG_ERROR(("VWS_free failed .. "));
        status = VWSS_API_STATUS_ERROR;
    }
    else
    {
        notify_volume = NULL;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


STATUS VWSS_SP_Ref_NotifyStreamState(ULONG stream_notification,STREAM_TYPE stream_type,LOCATOR *loc,ULONG speed, ULONG pos,UBYTE delivery_type,UBYTE delivery_sub_type)
{
    STATUS status = OK;
    SP_REF_DEVICES_PLAYOUT_MAIN_NOTIFICATION_PARAMS *notification=NULL;

    VWSS_LOG_FN_ENTRY();

    VWSS_LOG_INFO(("\VWSS_SP_Ref_NotifyStreamState stream_notification=%ld stream_type %d speed =%ld pos = %ld\n",stream_notification,stream_type ,speed,pos));


    switch(stream_notification)
    {
        case E_XPVR_NOTIFY_REACHED_END:   /*EOF*/
        case E_XPVR_NOTIFY_REACHED_BEGIN:  /*BOF*/
            notification=(SP_REF_DEVICES_PLAYOUT_MAIN_NOTIFICATION_PARAMS *)VWS_calloc(1,
                sizeof(SP_REF_DEVICES_PLAYOUT_MAIN_NOTIFICATION_PARAMS));   /*Memory allocation is required as this is function arg for new thread*/

            if(notification != NULL)
            {
                notification->notification = stream_notification;
                notification->speed=speed;
                notification->position=pos;
                notification->stream_type=stream_type;
                memcpy_s(&(notification->locator),sizeof(LOCATOR),loc,sizeof(LOCATOR));
                strcpy_s((char*)notification->event_type,VWSS_MAX_PLAYERSTATE_ITEM_LENGHT,JSON_STRING_EVENTTYPE_PLAYERSTATECHANGED);

                /*Client will free memory*/
                status=VWSS_Ref_Devices_ProcessPlayoutMainEventNotification((void *)notification);
            }
            else
            {
                VWSS_LOG_ERROR(("VWSS_SP_Ref_NotifyStreamState: Calloc failed.."));
                status=ERROR;
            }
        break;
        default:
            VWSS_LOG_INFO(("Unhandled notification [%d]",stream_notification));
        break;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}



SYSTEM_STATUS VWSS_SP_Ref_NotifyPlannerUpdate(PPM_API_NOTIFICATION_PAYLOAD  *payload)
{
    SYSTEM_STATUS                       status = VWSS_API_STATUS_OK;
    SP_REF_PLANNER_NOTIFICATION_INFO    notification_info = {0};
    STATUS                              cu_status = ERROR;
#ifdef ENABLE_SYNC_AND_GO
    CU_PVR_CONTENT_REF                  content_ref = {0};
    UBYTE                               transcode_content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
#endif /*ENABLE_SYNC_AND_GO*/

    VWSS_LOG_FN_ENTRY();

    if(!payload)
    {
        VWSS_LOG_ERROR(("Invalid payload"));
        return VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_INFO(("Type of notification 0x%x",payload->type));

    switch(payload->type)
    {
        case PPM_API_NOTIFICATION_TYPE_UPDATE:

            if(!payload->payload.update_payload.content_identifier)
            {
                VWSS_LOG_ERROR(("Invalid content identifier "));
                status = VWSS_API_STATUS_ERROR;
                break;
            }

#ifdef ENABLE_SYNC_AND_GO
            if( (payload->payload.update_payload.event_notification_info->event_notification_type == PPM_API_UPDATE_NOTIFICATION_TYPE_UPDATED) &&
                ( (payload->payload.update_payload.event_notification_info->data.property_changed == PPM_API_PROPERTY_CHANGED_TRANSCODE_BOOKING_STATUS) ||
                (payload->payload.update_payload.event_notification_info->data.property_changed == PPM_API_PROPERTY_CHANGED_TRANSCODING_FAILED) ))
            {
                /*For transcode update notifications, content_identifier in update payload points to source content_identifier.*/
                /*transcode_id comes as extra_data. content_identifier for trnacode_id needs to be formed.*/
                notification_info.resource_type = REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_TRANSCODE;
                notification_info.prog_id = payload->payload.update_payload.event_notification_info->extra_data[0];
                memset_s(transcode_content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                content_ref.program_id = (UBYTE*)notification_info.prog_id;
                cu_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                            CU_CONTENT_TYPE_PVR, &content_ref,
                            transcode_content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                if (OK != cu_status)
                {
                    VWSS_LOG_ERROR(("CU_GetContentReference failed to create content_identifier for transcode_id[%lu] : sttaus[%x] ", notification_info.prog_id, cu_status));
                    status = VWSS_API_STATUS_ERROR;
                    break;
                }

                strcpy_s((char*)notification_info.content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (char*)transcode_content_identifier);
                notification_info.notification_type = REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_UPDATED;
            }
            else
#endif /*ENABLE_SYNC_AND_GO*/
            {
                VWSS_LOG_INFO(("content_identifier %s notification type 0x%x",
                    payload->payload.update_payload.content_identifier,
                    payload->payload.update_payload.event_notification_info->event_notification_type));

                strcpy_s((char*)notification_info.content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (char*)payload->payload.update_payload.content_identifier);

                cu_status = CU_GetContentReference((UBYTE*)payload->payload.update_payload.content_identifier,
                                                    CU_GET_REF_TYPE_PROGRAM_ID,
                                                    (void *)&notification_info.prog_id,
                                                    sizeof(notification_info.prog_id));
                if (OK != cu_status)
                {
                    VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ",cu_status));
                    status = VWSS_API_STATUS_ERROR;
                    break;
                }

                if(payload->payload.update_payload.event_notification_info->event_notification_type == PPM_API_UPDATE_NOTIFICATION_TYPE_BOOKED)
                {
#ifdef ENABLE_SYNC_AND_GO
                    /*Transcode added notification*/
                    if(notification_info.prog_id > DBP_TRANS_ID_TRANSCODE_OFFSET)
                    {
                        notification_info.resource_type = REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_TRANSCODE;
                    }
                    else
#endif
                    {
                        VWSS_LOG_INFO(("booking type 0x%x strategy 0x%x recurrence 0x%x",
                            payload->payload.update_payload.event_notification_info->data.booking_type.type,
                            payload->payload.update_payload.event_notification_info->data.booking_type.strategy,
                            payload->payload.update_payload.event_notification_info->data.booking_type.recurrence));

                        switch(payload->payload.update_payload.event_notification_info->data.booking_type.type)
                        {
                            case PPM_API_BOOKING_TYPE_RECORD:
                            case PPM_API_BOOKING_TYPE_DOWNLOAD:
                            case PPM_API_BOOKING_TYPE_XPUSH:
                            case PPM_API_BOOKING_TYPE_REMOTE_RECORD:
                            case PPM_API_BOOKING_TYPE_REMOTE_DOWNLOAD:
                                notification_info.resource_type = REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_BOOKING;
                            break;
                            /*Future implementation for reminder/transcode*/
                            default:
                                status = VWSS_API_STATUS_ERROR;
                                VWSS_LOG_ERROR(("Invalid booking type"));
                            break;
                        }
                    }
                    notification_info.notification_type = REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_ADDED;

                }
                else if(payload->payload.update_payload.event_notification_info->event_notification_type == PPM_API_UPDATE_NOTIFICATION_TYPE_CANCELLED)
                {
                     VWSS_LOG_INFO(("[Cancelled] Booking type 0x%x strategy 0x%x recurrence 0x%x",
                        payload->payload.update_payload.event_notification_info->data.booking_type.type,
                        payload->payload.update_payload.event_notification_info->data.booking_type.strategy,
                        payload->payload.update_payload.event_notification_info->data.booking_type.recurrence));

                     notification_info.notification_type = REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_DELETED;

#ifdef ENABLE_SYNC_AND_GO
                     /*Transcode delete notification*/
                     if(notification_info.prog_id > DBP_TRANS_ID_TRANSCODE_OFFSET)
                     {
                         notification_info.resource_type = REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_TRANSCODE;
                     }
                     else
#endif /*ENABLE_SYNC_AND_GO*/
                     {
                         switch(payload->payload.update_payload.event_notification_info->data.booking_type.type)
                         {
                            case PPM_API_BOOKING_TYPE_RECORD:
                            case PPM_API_BOOKING_TYPE_DOWNLOAD:
                            case PPM_API_BOOKING_TYPE_XPUSH:
                            case PPM_API_BOOKING_TYPE_REMOTE_RECORD:
                            case PPM_API_BOOKING_TYPE_REMOTE_DOWNLOAD:
                                notification_info.resource_type = REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_BOOKING;
                            break;
                            /*Future implementation for reminder/transcode*/
                            default:
                                status = VWSS_API_STATUS_ERROR;
                                VWSS_LOG_ERROR(("Invalid booking type"));
                            break;
                         }
                     }
                }
                else
                {
                    /*Future implementation for cancel/update - currently return error*/
                    status = VWSS_API_STATUS_ERROR;
                    VWSS_LOG_ERROR(("Invalid event notification type"));
                }
            }
        break;

        case PPM_API_NOTIFICATION_TYPE_RECORD:

            if(!payload->payload.rec_payload.content_identifier)
            {
                VWSS_LOG_ERROR(("Invalid content identifier "));
                status = VWSS_API_STATUS_ERROR;
                break;
            }

            VWSS_LOG_INFO(("content identifier %s rec notification type 0x%x rec reason 0x%x",
                payload->payload.rec_payload.content_identifier,
                payload->payload.rec_payload.rec_notification_type,
                payload->payload.rec_payload.rec_reason));

            cu_status = CU_GetContentReference((UBYTE*)payload->payload.rec_payload.content_identifier,
                                                CU_GET_REF_TYPE_PROGRAM_ID,
                                                (void *)&notification_info.prog_id,
                                                sizeof(notification_info.prog_id));
            if (OK != cu_status)
            {
                VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ",cu_status));
                status = VWSS_API_STATUS_ERROR;
                break;
            }

            switch(payload->payload.rec_payload.rec_notification_type)
            {
                case PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STARTED:
                case PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED:

                    if((payload->payload.rec_payload.rec_notification_type == PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED) && \
                    (payload->payload.rec_payload.rec_reason == E_XCATALOG_PROP_SAVE_FROM_RB))
                    {
                        DPA_JSON_REF_PLANNER_INFO   dp_request_params = {}; /* {0} will NOT initialize all the members */
                        VWS_JSON_Context_t          json_resp;
                        UBYTE                       content_instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

                        VWSS_LOG_INFO(("\n SFRB RECORD STOP \n"));
                        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_resp)))
                        {
                            VWSS_LOG_ERROR(("VWS_JSON_Context_Init failed"));
                        }

                        dp_request_params.prg_id = notification_info.prog_id;
                        dp_request_params.json_resp = &json_resp;
                        dp_request_params.content_instance_id = content_instance_id;

                        if (SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_Planner_GetInfo(&dp_request_params)))
                        {
                            if(!dp_request_params.content_available)
                            {
                                VWSS_LOG_INFO(("\n CANT ACQUITE PLANNER INFO, CONSIDERED PROGRAM DELETED \n"));
                                notification_info.notification_type = REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_DELETED;
                                notification_info.resource_type = REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_BOOKING;
                            }
                        }

                        VWSS_LOG_INFO(("JSON DATA -> %s\n",&json_resp.buffer));

                        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Term(&json_resp)))
                        {
                            VWSS_LOG_ERROR(("VWS_JSON_Context_Term failed"));
                        }
                        status = VWSS_API_STATUS_OK;
                    }

                   if(notification_info.notification_type != REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_DELETED)
                   {
                    notification_info.notification_type = REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_UPDATED;
                    notification_info.record_notification_type = payload->payload.rec_payload.rec_notification_type;
                    notification_info.resource_type = REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_BOOKING;
                    strcpy_s((char*)notification_info.content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (char*)payload->payload.rec_payload.content_identifier);
                   }
                break;

                case PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_FAILED:
                    /*rec fail notification curreently not supported, so returning error*/
                    status = VWSS_API_STATUS_ERROR;
                    VWSS_LOG_ERROR(("Record fail notification not supported"));
                break;

                default:
                    status = VWSS_API_STATUS_ERROR;
                    VWSS_LOG_ERROR(("Invalid record notification type"));
                break;
            }
        break;

        case PPM_API_NOTIFICATION_TYPE_SESSION_STATUS:
            if(!payload->payload.session_payload.content_identifier)
            {
                VWSS_LOG_ERROR(("Invalid content identifier "));
                status = VWSS_API_STATUS_ERROR;
                break;
            }

            VWSS_LOG_INFO(("Content_identifier %s Session_type 0x%x Reason 0x%x",
                payload->payload.session_payload.content_identifier,
                payload->payload.session_payload.session_type,
                payload->payload.session_payload.reason));

            strcpy_s((char*)notification_info.content_identifier, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, (char*)payload->payload.session_payload.content_identifier);

            cu_status = CU_GetContentReference((UBYTE*)payload->payload.session_payload.content_identifier,
                                                    CU_GET_REF_TYPE_PROGRAM_ID,
                                                    (void *)&notification_info.prog_id,
                                                    sizeof(notification_info.prog_id));
            if (OK != cu_status)
            {
                VWSS_LOG_ERROR(("CU_GetContentReference failed to get prog_id status : %x ",cu_status));
                status = VWSS_API_STATUS_ERROR;
                break;
            }

            if(payload->payload.session_payload.session_type == PPM_API_SESSION_TYPE_DOWNLOAD)
            {
                switch(payload->payload.session_payload.reason)
                {
                   case PPM_API_SESSION_STATUS_PENDING:
                   case PPM_API_SESSION_STATUS_STARTED:
                   case PPM_API_SESSION_STATUS_STOPPED:
                   case PPM_API_SESSION_STATUS_PROGRESS:
                   case PPM_API_SESSION_STATUS_ERROR_OCCURED:
                   case PPM_API_SESSION_STATUS_WAITING_FOR_RETRY:
                   case PPM_API_SESSION_STATUS_RETRY_ATTEMPT:
                   case PPM_API_SESSION_STATUS_COMPLETED:
                        notification_info.resource_type = REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_BOOKING;
                        notification_info.notification_type = REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_UPDATED;
                        break;
                    default:
                        status = VWSS_API_STATUS_ERROR;
                        VWSS_LOG_ERROR(("Invalid reason for Session Payload"));
                 }
            }

        break;

        /*Future implementation for other notification*/
        default:
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("Invalid type of notification"));
        break;
    }

    if (SYSTEM_STATUS_IS_OK(status))
    {
        status = SendPlannerUpdateNotification(notification_info);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS SendPlannerUpdateNotification(SP_REF_PLANNER_NOTIFICATION_INFO notification_info)
{
    SYSTEM_STATUS               status = VWSS_API_STATUS_OK;
    VWS_JSON_Context_t          json_resp;
    DPA_JSON_REF_PLANNER_INFO   dp_request_params = {}; /* {0} will NOT initialize all the members */
    UBYTE                       content_instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    char                        rnc_event_type[REF_PLANNER_NOTIFICATION_RNC_EVENTTYPE_MAX_LEN] = {0};
#ifdef ENABLE_SYNC_AND_GO
    DPA_JSON_REF_TRANSCODE_PLANNER_INFO dp_transcode_request_params = {0};
#endif /*ENABLE_SYNC_AND_GO*/

    VWSS_LOG_FN_ENTRY();

    do{
        if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Init(&json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_Context_Init failed"));
            break;
        }

        json_resp.respCb = NULL;
        json_resp.userData = NULL;

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(&json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed "));
            break;
        }
        /*Add JSON object params*/
        {
            /*Add resource type*/
            if(notification_info.resource_type == REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_BOOKING)
            {
                if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_resp,REF_PLANNER_NOTIFICATION_JSON_STRING_RESOURCE_TYPE, REF_PLANNER_NOTIFICATION_JSON_STRING_BOOKING)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed "));
                    break;
                }
            }
#ifdef ENABLE_SYNC_AND_GO
            else if(notification_info.resource_type == REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_TRANSCODE)
            {
                if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_resp,REF_PLANNER_NOTIFICATION_JSON_STRING_RESOURCE_TYPE, REF_PLANNER_NOTIFICATION_JSON_STRING_TRANSCODE)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed "));
                    break;
                }
            }
#endif /*ENABLE_SYNC_AND_GO*/
            else
            {
                /*Future implementation for  reminder/transcode - currently return error*/
                status = VWSS_API_STATUS_ERROR;
                VWSS_LOG_ERROR(("Invalid resource type"));
                break;
            }

            /*Add notification type*/
            if(notification_info.notification_type == REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_ADDED)
            {
                strcpy_s(rnc_event_type, REF_PLANNER_NOTIFICATION_RNC_EVENTTYPE_MAX_LEN, REF_PLANNER_NOTIFICATION_JSON_STRING_EVENTTYPE_ADDED);

                if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_resp,REF_PLANNER_NOTIFICATION_JSON_STRING_NOTIFICATION_TYPE, REF_PLANNER_NOTIFICATION_JSON_STRING_ADDED)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed "));
                    break;
                }
            }
            else if(notification_info.notification_type == REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_DELETED)
            {
                strcpy_s(rnc_event_type, REF_PLANNER_NOTIFICATION_RNC_EVENTTYPE_MAX_LEN, REF_PLANNER_NOTIFICATION_JSON_STRING_EVENTTYPE_DELETED);

                if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_resp,REF_PLANNER_NOTIFICATION_JSON_STRING_NOTIFICATION_TYPE, REF_PLANNER_NOTIFICATION_JSON_STRING_DELETED)))
                {
                    VWSS_LOG_ERROR(("[Deleted] VWS_Format_String_Property_To_JSON Failed "));
                    break;
                }
            }
            else if(notification_info.notification_type == REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_UPDATED)
            {
                strcpy_s(rnc_event_type, REF_PLANNER_NOTIFICATION_RNC_EVENTTYPE_MAX_LEN, REF_PLANNER_NOTIFICATION_JSON_STRING_EVENTTYPE_UPDATED);

                if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(&json_resp,REF_PLANNER_NOTIFICATION_JSON_STRING_NOTIFICATION_TYPE, REF_PLANNER_NOTIFICATION_JSON_STRING_UPDATED)))
                {
                    VWSS_LOG_ERROR(("VWS_Format_String_Property_To_JSON Failed "));
                    break;
                }
            }
            else
            {
                status = VWSS_API_STATUS_ERROR;
                VWSS_LOG_ERROR(("Invalid notification type"));
                break;
            }

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(&json_resp, REF_PLANNER_NOTIFICATION_JSON_STRING_PAYLOAD)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem Failed "));
                break;
            }
            if(notification_info.notification_type == REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_DELETED)
            {
                if (!SYSTEM_STATUS_IS_OK(status = GetPlannerDeletedSchema(&json_resp, notification_info.content_identifier)))
                {
                    VWSS_LOG_ERROR(("GetPlannerDeletedSchema Failed "));
                    break;
                }
            }
            else
            {
                if(notification_info.resource_type == REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_BOOKING)
                {
                    dp_request_params.prg_id = notification_info.prog_id;
                    dp_request_params.json_resp = &json_resp;
                    dp_request_params.content_instance_id = content_instance_id;
                    /*Supress RB related notifications. EMD_PLANNER_PROP_IS_REVIEW_BUFFER cannot be used for this purpose
                                    as this field gets updated once event is detached from RB. Use EMD_PLANNER_PROP_IS_SHOW instead.*/
                    dp_request_params.is_show_item = TRUE;
                    if (!SYSTEM_STATUS_IS_OK(status = GetPlannerBookingSchema(&dp_request_params, notification_info.content_identifier)))
                    {
                        VWSS_LOG_ERROR(("GetBookingSchema Failed "));
                        break;
                    }
                }
#ifdef ENABLE_SYNC_AND_GO
                else if(notification_info.resource_type == REF_NOTIFICATION_PLANNER_RESOURCE_TYPE_TRANSCODE)
                {
                    dp_transcode_request_params.json_resp = &json_resp;
                    dp_transcode_request_params.transcode_id = notification_info.prog_id;
                    if (!SYSTEM_STATUS_IS_OK(status = GetPlannerTranscodeSchema(&dp_transcode_request_params, notification_info.content_identifier)))
                    {
                        VWSS_LOG_ERROR(("GetBookingSchema Failed "));
                        break;
                    }
                }
#endif /*ENABLE_SYNC_AND_GO*/
            }
        }

        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(&json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed "));
            break;
        }
    }while(0);

    if (SYSTEM_STATUS_IS_OK(status))
    {
        /*If the event is deleted, since stop recording won't come, reset the cache slot if it is cached*/
        if(notification_info.notification_type == REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_DELETED)
        {
            VWSS_LOG_INFO(("\n PROGRAM DELETED, RESET cache slot if it cached progid[%d]",notification_info.prog_id));
            IsRedundantNotification(notification_info.prog_id,PPM_API_RECORD_NOTIFICATION_TYPE_RECORD_STOPPED);
        }


        if((notification_info.notification_type == REF_NOTIFICATION_PLANNER_NOTIFICATION_TYPE_UPDATED ) && \
            (IsRedundantNotification(notification_info.prog_id,notification_info.record_notification_type)==true))
        {
            VWSS_LOG_INFO(("\n!!!!!! Ignore redundant notification progid[%d] notification[%d]",notification_info.prog_id,notification_info.record_notification_type));
            status = VWSS_API_STATUS_ERROR;
        }
        else
        {
            VWSS_LOG_INFO(("\nSend notification progid[%d] notification[%d]",notification_info.prog_id,notification_info.record_notification_type ));

            /* Call RNC function with JSON string ,size and eventType */
            RNC_XMPP_ADPT_Publishnode(REF_PLANNER_NOTIFICATION_NODE_NAME,
                                      REF_PLANNER_NOTIFICATION_NAMESPACE,
                                      REF_PLANNER_NOTIFICATION_NAMESPACE_URL,
                                      rnc_event_type,
                                      json_resp.buffer);
        }

    }

    if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Term(&json_resp)))
    {
        VWSS_LOG_ERROR(("VWS_JSON_Context_Term failed"));
        status = VWSS_API_STATUS_ERROR;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS GetPlannerBookingSchema(DPA_JSON_REF_PLANNER_INFO *dp_request_params, UBYTE *content_identifier)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    UBYTE           link_buf[VWS_MAX_URI_LEN] = {0};
    char            encoded_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    VWSS_LOG_FN_ENTRY();

    do{
        if(!dp_request_params || !content_identifier)
        {
            VWSS_LOG_ERROR(("Invalid input param "));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(dp_request_params->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed "));
            break;
        }
        /*Add item details*/
        if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_Planner_GetInfo(dp_request_params)))
        {
            VWSS_LOG_ERROR(("DPA_JSON_REF_Planner_GetInfo failed"));
            break;
        }
        else
        {
            if(!dp_request_params->content_available)
            {
                VWSS_LOG_ERROR(("DPA_JSON_REF_Planner_GetInfo returned no content"));
                status = VWSS_API_STATUS_ERROR;
                break;
            }
        }
        /*Add target device*/
        if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_UTIL_FormTargetDevices(dp_request_params->json_resp)))
        {
            VWSS_LOG_ERROR(("DPA_JSON_REF_UTIL_FormTargetDevices failed"));
            break;
        }

        /*Add links*/
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_AddItem(dp_request_params->json_resp, JSON_FIELD_LINKS)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_AddItem failed"));
                break;
            }
            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(dp_request_params->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_StartObject failed"));
            }

            if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)content_identifier,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,encoded_str)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_URI_Encode failed"));
            }
            FORM_BOOKING_ID_URL((char *)link_buf, encoded_str);
            if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(dp_request_params->json_resp,
                                                                     REF_FIELD_EVENTBOOKING,
                                                                     (char *)link_buf, HTTP_REQ_GET, FALSE)))
            {
                VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON failed"));
                break;
            }

            memset_s(encoded_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN, 0, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            memset_s(link_buf, VWS_MAX_URI_LEN, 0, VWS_MAX_URI_LEN);

            if(*dp_request_params->content_instance_id)
            {
               if(!SYSTEM_STATUS_IS_OK(status = VWS_JSON_URI_Encode((char*)dp_request_params->content_instance_id,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,encoded_str)))
               {
                  VWSS_LOG_ERROR(("VWS_JSON_URI_Encode failed"));
               }
               FORM_CONTENT_INSTANCE_ID_URL((char *)link_buf, encoded_str);
               if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_Link_To_JSON(dp_request_params->json_resp,
                                                                         REF_FIELD_PLANNEREVENT,
                                                                         (char *)link_buf, HTTP_REQ_GET, FALSE)))
               {
                   VWSS_LOG_ERROR(("VWS_Format_Link_To_JSON failed"));
                   break;
               }
            }
            if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(dp_request_params->json_resp)))
            {
                VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed "));
                break;
            }

        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(dp_request_params->json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed "));
            break;
        }
    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef ENABLE_SYNC_AND_GO
static SYSTEM_STATUS GetPlannerTranscodeSchema(DPA_JSON_REF_TRANSCODE_PLANNER_INFO *dp_request_params, UBYTE *content_identifier)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do
    {
        if(!dp_request_params || !content_identifier)
        {
            VWSS_LOG_ERROR(("Invalid input param "));
            status = VWSS_API_STATUS_ERROR;
            break;
        }

        /*Add item details*/
        if (!SYSTEM_STATUS_IS_OK(status = DPA_JSON_REF_Transcode_Planner_GetInfo(dp_request_params)))
        {
            VWSS_LOG_ERROR(("DPA_JSON_REF_Transcode_Planner_GetInfo failed"));
            break;
        }
    }while(0);


    VWSS_LOG_FN_EXIT(status);
    return status;
}
#endif /*ENABLE_SYNC_AND_GO*/

static SYSTEM_STATUS GetPlannerDeletedSchema(VWS_JSON_Context_t *json_resp, UBYTE *content_identifier)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    do{
         if(!json_resp || !content_identifier)
         {
            VWSS_LOG_ERROR(("Invalid input param "));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_StartObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_StartObject Failed "));
            break;
        }
        if(!SYSTEM_STATUS_IS_OK(status = VWS_Format_String_Property_To_JSON(json_resp, REF_PLANNER_NOTIFICATION_JSON_STRING_ID, (char*)content_identifier)))
        {
            VWSS_LOG_ERROR(("[Deleted] VWS_Format_String_Property_To_JSON Failed "));
            break;
        }
        if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_EndObject(json_resp)))
        {
            VWSS_LOG_ERROR(("VWS_JSON_EndObject Failed "));
            break;
        }
     }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS AddVolumeInfo(SP_REF_VOLUME_NOTIFICATION_INFO *notify_volume)
{
    SYSTEM_STATUS   status = VWSS_API_STATUS_OK;
    BOOLEAN         balance = FALSE;
    BYTE            min_level = 0;
    BYTE            max_level = 0;
    SHORT           volume_level = 0;
    BYTE            volume_range = 0;

    VWSS_LOG_FN_ENTRY();

    do{
        if (notify_volume->notification_type == SP_REF_NOTIFICATION_TYPE_VOLUME_CHANGE)
        {
            /*for volume change notification get mute status*/
            if (OK != APIGetMuteStatus(&notify_volume->mute_state))
            {
                VWSS_LOG_ERROR(("APIGetMuteStatus failed .."));
                status = VWSS_API_STATUS_ERROR;
                break;
            }
        }

        if (notify_volume->notification_type == SP_REF_NOTIFICATION_TYPE_MUTE_STATE_CHANGE)
        {
            /*for mute state change notification get volume level*/
            if (OK != APIGetVolume(&notify_volume->left_level, &notify_volume->right_level))
            {
                VWSS_LOG_ERROR(("APIGetVolume failed .."));
                status = VWSS_API_STATUS_ERROR;
                break;
            }
        }

        if (OK !=  APIEnquireAudioLimits(&min_level, &max_level, &balance))
        {
            VWSS_LOG_ERROR(("APIEnquireAudioLimits failed .."));
            status = VWSS_API_STATUS_ERROR;
            break;
        }
        /*calculate audio level percentage - sync with ENGAPIStorageGetAudioVolume()*/
        volume_level = (SHORT)((((notify_volume->left_level + notify_volume->right_level) / 2) - min_level) * 100);
        volume_range = max_level - min_level;

        if (0 != volume_range)
        {
            notify_volume->audio_level_percentage = volume_level / volume_range;

            if ((2 * (volume_level % volume_range)) >= volume_range)
            {
                notify_volume->audio_level_percentage++;
            }
        }
        else
        {
            notify_volume->audio_level_percentage = 0;
        }
    }while(0);

    VWSS_LOG_FN_EXIT(status);
    return status;
}


