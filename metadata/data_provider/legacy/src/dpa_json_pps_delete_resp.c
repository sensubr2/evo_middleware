/*****************************************************************************
*  Copyright (c) 2013       : NDS/CISCO
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS/CISCO Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name             : Data Provider PPS Query
*  Task/Module Name         : DP PPS query
*  File Name                : dpa_json_pps_delete_resp.c
*  Author                   : Senthil Nathan D
*  Originated               : 26-April-2016
*
*  Description              : This file provides the interfaces required by the
*                             clients to interact with the data provider for planner
*
******************************************************************************/



/* ANSI Includes */
#include <stdio.h>
#include <time.h>
#include <stdlib.h>

/* System Includes */
#include "type.h"
#include "apitype.h"
#include "apirtc.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"

/* PCDB Includes*/
#include "pcdbif.h"
#include "pcdbif_ext.h"

/* CMCF Includes */
#include "system_common.h"
#include "memman_api.h"
#include "systemconfig.h"
#include "systemutil_json.h"

/* VWS Includes */
#include "vws_json.h"
#include "vwss_sp_util.h"
#include "vwss_api_types.h"

/* Threadpool Includes */
#include "threadpool_api.h"

/* SDBM Includes */
#include "device.h"
#include "xtvtypes.h"
#include "locator.h"
#include "apisienq.h"
#include "apisvm.h"
#include "sdbm.h"
#include "sdbm_util.h"
#include "sdbm_batdb.h"

#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"
#include "apitype.h"
#include "apievent.h"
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

#include "lpsapi_common.h"
#include "lpsapi_init.h"
#include "lpsapi_book.h"
#include "lpsapi_list.h"
#include "lpsapi_series.h"


#include "lpsapi_signup.h"
#include "lpsapi_manrec.h"
#include "lpsapi_util.h"

#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lps_init.h"


/* DP Includes */
#include "dp_api.h"
#include "dp_log.h"
#include "dp_cfg.h"
#include "dpa_json.h"
#include "dpa_json_util.h"
#include "dpa_json_cmdc.h"
#include "dpa_json_common.h"
#include "dpa_json_pps_set.h"
#include "dpa_json_pps_internal.h"

/* MH.SI Includes */
#include "apimhsi_event.h"

#define MAX_XTV_BOOKING_TYPE (XTV_BOOKING_TYPE_MAX)

static SYSTEM_STATUS DeleteAnEvent(ULONG catalog_id);
static SYSTEM_STATUS DeleteSeries(ULONG catalog_id, XTV_EVENT_CANCEL_OPTION cancel_option);
static XSTATUS CheckDeletionAllowed (LOCATOR *xtv_event_loc);

SYSTEM_STATUS DPA_JSON_PPSProcessDeleteRequest(DPA_JSON_REQUEST_PARAMS *request_params,UBYTE *pps_status_msg)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    USHORT count=0;
    UBYTE item_id[DPA_HOUSEHOLD_ID_LENGTH]={0};
    ULONG catalog_id=0;

    DP_DECLARE_FUNCTION("DPA_JSON_PPSProcessDeleteRequest");
    DP_LOG_FN_ENTRY();
    do
    {
        /*request param validation*/
        if( !(request_params) ||
            !(request_params->path)||
            !(request_params->response_callback) ||
            !(request_params->user_data))
        {
            DP_LOG_ERROR(("invalid request params"));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        count = DPA_JSON_REQUEST_PATH_PPS_LEN;
        count += DPA_JSON_UTIL_GetWordFromPath((request_params->path + count),item_id,BACKSLASH_DELIMETER);
        if (!strlen((char*)item_id))
        {
            DP_LOG_ERROR(("Invalid Household ID...."));
            status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }
        else if (STRNCMP((char*)(request_params->path + count),(char*)DPA_JSON_PPS_PATH_CATALOGUE,DPA_JSON_PPS_PATH_CATALOGUE_LEN))
        {
            count +=  DPA_JSON_PPS_PATH_CATALOGUE_LEN;
            count += DPA_JSON_UTIL_GetWordFromPath((request_params->path + count),item_id,BACKSLASH_DELIMETER);
            catalog_id=atoi((const char*)item_id);

            if (STRNCMP((char*)(request_params->path + count),(char*)DPA_JSON_PPS_PATH_RECURRENCE_EPISODES,strlen(DPA_JSON_PPS_PATH_RECURRENCE_EPISODES)))
            {
                /*Delete booking,recording and retain signup*/
                if ((status = DeleteSeries(catalog_id,XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE))!= DP_API_STATUS_OK)
                {
                    DP_LOG_ERROR(("Process series CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE failed...."));
                }
                if ((status = DeleteSeries(catalog_id,XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP))!= DP_API_STATUS_OK)
                {
                    DP_LOG_ERROR(("Process series CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP failed...."));
                }
            }
            else if (STRNCMP((char*)(request_params->path + count),(char*)DPA_JSON_PPS_PATH_RECURRENCE_RECORDINGS,strlen(DPA_JSON_PPS_PATH_RECURRENCE_RECORDINGS)))
            {
                /*Delete recordings and retain bookings and signup*/
                if ((status = DeleteSeries(catalog_id,XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE))!= DP_API_STATUS_OK)
                {
                    DP_LOG_ERROR(("Process series CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE failed...."));
                }
            }
            else if (STRNCMP((char*)(request_params->path + count),(char*)DPA_JSON_PPS_PATH_RECURRENCE_BOOKINGS,strlen(DPA_JSON_PPS_PATH_RECURRENCE_BOOKINGS)))
            {
                /*Delete bookings and retain recordings and signup*/
                if ((status = DeleteSeries(catalog_id,XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP))!= DP_API_STATUS_OK)
                {
                    DP_LOG_ERROR(("Process series CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP failed...."));
                }
            }
            else if (STRNCMP((char*)(request_params->path + count),(char*)DPA_JSON_PPS_PATH_RECURRENCE,strlen(DPA_JSON_PPS_PATH_RECURRENCE)))
            {
                /*Delete bookings,recording and signup*/
                if ((status = DeleteSeries(catalog_id,XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE))!= DP_API_STATUS_OK)
                {
                    DP_LOG_ERROR(("Process series CANCEL_OPTION_DELETE_ALL_EPISODE failed...."));
                }
            }
            else if ((status = DeleteAnEvent(catalog_id))!= DP_API_STATUS_OK)
            {
                DP_LOG_ERROR(("ProcessDeleteAnEvent failed...."));
            }
        }
        else
        {
            DP_LOG_ERROR(("DPA_JSON_PPSProcessDeleteRequest API not supported...."));
            status = DP_API_STATUS_NOT_SUPPORTED;
        }
    }while(0);
    DP_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS DeleteAnEvent(ULONG catalog_id)
{
    LOCATOR xtv_event_locator = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    XSTATUS xstatus =XSTATUS_ERROR;

    DP_DECLARE_FUNCTION("DeleteAnEvent");
    DP_LOG_FN_ENTRY();
    if(CLIENT_GetSupportedPVRCapabalities() & PVR_CAPABILITY_SUPPORTED_MASK_SCHEDULE_RECORD)
    {
        xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_event_locator.loc.xtv_prog_id = catalog_id;
        /*Using the implementation of REMOTEBOOKHELPER_CancelBooking api, since its not supporting to delete single episode TBR*/
        xstatus = CheckDeletionAllowed(&xtv_event_locator);
        DP_LOG_INFO1(("CheckDeletionAllowed xstatus[%d]", xstatus));
        if(XSTATUS_OK == xstatus)
        {
            xstatus = LPS_API_CancelXTVEvent(&xtv_event_locator, XTV_EVENT_CANCEL_OPTION_DELETE);
        }
    }
    if (XSTATUS_OK != xstatus)
    {
        DP_LOG_ERROR(("Event delete failed.... Catalogid[%d], status[%d]",catalog_id,xstatus));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }
    DP_LOG_FN_EXIT(status);
    return status;
}

static XSTATUS CheckDeletionAllowed (_in_ LOCATOR *xtv_event_loc)
{
    XSTATUS xstatus = XSTATUS_OK;
    XTV_EVENT_DISK_INFO disk_info = {0x00};
    XTV_BOOKING_TYPE xtv_booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    BOOLEAN playback_status = FALSE;
    XBOOL is_ppv = XFALSE;
    LPS_BOOKING_PURCHASE_INFO ppv_info = {0x00};
    XBOOL look_up_table[MAX_XTV_BOOKING_TYPE] = {
                                                  XFALSE, XTRUE, XTRUE, XTRUE, XTRUE, XFALSE, XTRUE, XFALSE, XTRUE, XFALSE,
                                                  XTRUE, XFALSE, XTRUE, XTRUE, XFALSE};
    DP_DECLARE_FUNCTION("CheckDeletionAllowed");
    DP_LOG_FN_ENTRY();

    /* if the recording is currently being played, dont allow deletion from
    the client side */

    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPS_API_GetPlaybackStatus (xtv_event_loc, &playback_status);
        DP_LOG_INFO1(("LPS_API_GetPlaybackStatus xstatus:[%d],playback_status[%d]",xstatus,playback_status));

        if (XSTATUS_OK == xstatus)
        {
            if(FALSE == playback_status)
            {
                xstatus = XSTATUS_OK;
            }
            else
            {
                xstatus = XSTATUS_CANT_DEL;
                DP_LOG_ERROR(("Can't delete playback event !!"));
            }
        }
    }

    /* To check the deletion status of different booking types */
    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPS_API_GetXTVEventBookingType (xtv_event_loc, &xtv_booking_type);
        DP_LOG_INFO1(("LPS_API_GetXTVEventBookingType xstatus:[%d],xtv_booking_type[%d]",xstatus,xtv_booking_type));

        if (XSTATUS_OK == xstatus)
        {
            if(xtv_booking_type < MAX_XTV_BOOKING_TYPE)
            {
                if(XTRUE == look_up_table[xtv_booking_type])
                {
                    xstatus = XSTATUS_OK;
                }
                else
                {
                    xstatus = XSTATUS_CANT_DEL;
                    DP_LOG_ERROR(("Deletion not allowed for this booking type !!"));
                }
            }
            else
            {
                xstatus = XSTATUS_ERROR;
                DP_LOG_ERROR(("Deletion not allowed invalid bookingtype !!"));
            }
        }
    }

    /* PPV Content */
    if (XSTATUS_OK == xstatus)
    {
        xstatus = LPS_API_IsPPVContent(xtv_event_loc, &is_ppv);
        DP_LOG_INFO1(("XTVEIM_IsPPVContent xstatus:[%d],is_ppv[%d]",xstatus,is_ppv));
        if ((XSTATUS_OK == xstatus) && (XTRUE == is_ppv))
        {
            ppv_info.xtv_event_locator = *xtv_event_loc;

            /*In case of Silent purchase, ppv info wont be available till the purchase is done.
            Hence, status should be updated with the cancel purchase API, only if the ppv info available and
            the event is not viewed. */
            if (XSTATUS_OK == LPS_API_GetXTVEventPpvInfo(&ppv_info))
            {

                /* Cancel the purchase in case of IPPV content.  In case of OPPV,
                no need to cancel the purchase*/
                xstatus = ((PPV_TYPE_IPPV == ppv_info.ppv_type) &&
                          (XFALSE == ppv_info.purchase_id_data.viewed)) ?
                          (XSTATUS) APICaEventCancelPurchase(ppv_info.purchase_slot_number) : XSTATUS_OK;
                DP_LOG_INFO1(("APICaEventCancelPurchase ppvtype[%d], dataviewed[%d], slotno[%d], xstatus:[%d]",
                             ppv_info.ppv_type,ppv_info.purchase_id_data.viewed,ppv_info.purchase_slot_number,xstatus));
            }
        }
    }

    DP_LOG_INFO1(("REMOTEBOOKHELPER_CheckRemoteDeletionAllowed xstatus:[%d]",xstatus));
    DP_LOG_FN_EXIT(status);
    return xstatus;
}

static SYSTEM_STATUS DeleteSeries(ULONG catalog_id, XTV_EVENT_CANCEL_OPTION cancel_option)
{
    LOCATOR xtv_event_locator = {0};
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    XSTATUS xstatus =XSTATUS_ERROR;
    XBOOL   commit  = XFALSE;
    XCATHANDLE  catalog_handle  = XCATHANDLE_ILLEGAL;
    XPROGHANDLE program_handle  = XPROGHANDLE_ILLEGAL;
    XBOOL   finish_process  = XTRUE;
    XSIGNUP_ID  signup_id = 0;
    XSIGNUP_HANDLE  signup_handle   = {0};
    XTV_COLLECTION_TYPE     collection_type = XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE;
    XBOOL    is_manual = XFALSE;
    XULONG    xbooking_type = F_XBOOKING_TYPE_UNDEF;

    DP_DECLARE_FUNCTION("DeleteSeries");
    DP_LOG_FN_ENTRY();
    if(CLIENT_GetSupportedPVRCapabalities() & PVR_CAPABILITY_SUPPORTED_MASK_SCHEDULE_RECORD)
    {
        xtv_event_locator.loc_type = LOCATOR_TYPE_XTV_EVENT;
        xtv_event_locator.loc.xtv_prog_id = catalog_id;
        LPS_MUTEX_LOCK;
        catalog_handle = LPSXCTLGSER_GetXTVGeneralCatalogHandle();
        if ((catalog_handle != XCATHANDLE_ILLEGAL) && (XSTATUS_OK == LPSXCTLGSER_LockXTVCatalog(catalog_handle)) )
        {
            xstatus = LPSXCTLGSER_GetXTVEventProgramHandler(catalog_handle, &xtv_event_locator, &program_handle);
            if(program_handle == XPROGHANDLE_ILLEGAL)
            {
                xstatus = XSTATUS_ERROR;
                DP_LOG_ERROR(("Delete series invalid program handle !!"));
            }
            else if(xstatus == XSTATUS_OK)
            {
                xstatus = LPSXCTLGSER_StartPropertiesChangeProcess(catalog_handle, program_handle);
                if(xstatus == XSTATUS_OK)
                {
                    switch(cancel_option)
                    {
                        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE:
                        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE:
                        case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED_AND_SIGN_UP:
                        {
                            xstatus = LPSXCTLGSER_GetXTVEventBookingType(catalog_handle, program_handle,&xbooking_type);

                            if(xstatus == XSTATUS_OK)
                            {
                                if(xbooking_type == XTV_BOOKING_TYPE_MANUAL_RECORD)
                                {
                                    collection_type = XTV_COLLECTION_TYPE_MANUAL_RECORD_RECURRENCE;
                                }
                                else
                                {
                                    collection_type = XTV_COLLECTION_TYPE_SERIES;
                                }
                            }

                            if(xstatus == XSTATUS_OK)
                            {
                                xstatus = LPS_API_XSignupGetSignupHandleFromXtvLocator(&xtv_event_locator, &collection_type, &signup_handle);
                            }

                            if(xstatus == XSTATUS_OK)
                            {
                                if(signup_handle.id != ILLEGAL_SERIES_ID)
                                {
                                    signup_id = signup_handle.id;
                                }
                                else
                                {
                                    DP_LOG_ERROR(("Delete series failed signup id is illegal [%d]",signup_handle.id));
                                    xstatus =XSTATUS_ERROR;
                                }
                            }

                            if(xstatus == XSTATUS_OK)
                            {
                                xstatus = LPS_API_XSeriesDeleteSeries(signup_id, cancel_option);
                            }
                        }
                        break;

                        default:
                            DP_LOG_ERROR(("Unknown cancel_option = %ul\n", cancel_option));
                            xstatus =XSTATUS_ERROR;
                        break;
                    } /* End Switch */

                    if(xstatus != XSTATUS_OK)
                    {
                        commit = XFALSE;
                        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
                        DP_LOG_ERROR(("LPS_API_XSeriesDeleteSeries failed status [%d]",xstatus));
                    }

                    if(finish_process == XTRUE)
                    {
                        xstatus = LPSXCTLGSER_FinishPropertiesChangeProcess(catalog_handle,program_handle, commit);
                        DP_LOG_INFO1(("LPSXCTLGSER_FinishPropertiesChangeProcess Status = %d \t Commit = %d", xstatus, commit));
                    }
                }
            }

            LPSXCTLGSER_UnLockXTVCatalog(catalog_handle);
        }
        LPS_MUTEX_UNLOCK;
    }

    if (XSTATUS_OK != xstatus)
    {
        DP_LOG_ERROR(("Event delete failed.... Catalogid[%d], status[%d]",catalog_id,xstatus));
        status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    }

    DP_LOG_FN_EXIT(status);
    return status;
}

