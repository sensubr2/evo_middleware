/*****************************************************************************
 *  Copyright (c) 2013  : NDS Limited
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in NDS Limited without
 *  whose prior written permission its contents must not be published,adapted
 *  or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *  Project Name        : PPM
 *  Task/Module Name    : PPM Local Agent
 *  File Name           : ppm_local_agent_cancel.c
 *  Author              : ShrinivasK
 *  Originated          :
 *
 *  Description         : PPM Local Agent Delete Booking (CANCEL) implementation
 *
 ******************************************************************************/
#include <stdint.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xpush_types.h"

#include "diag_log.h"

/* API includes */
#include "apitype.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apiinit.h"
#include "apigui.h"
#include "apiofs.h"
#include "api_ffs.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apiprov.h"
#include "apicontext.h"
#include "apidld.h"
#include "content_util.h"
#include "locator.h"
#include "apippm.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* LPS */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_series.h"

/* PPM Internal includes */
#include "ppm_internal.h"
#include "ppm_util.h"
#include "ppm_local_agent_cancel.h"
#include "ppm_local_agent_param_map.h"
#include "ppm_log.h"

#ifdef FEATURE_SYNC_AND_GO
static void MapXtvToTranscodeCancelOption(
                                    _in_ XTV_EVENT_CANCEL_OPTION xtv_cancel_option,
                                    _out_ XTV_TRANSCODE_EVENT_DELETE_OPTION
                                        *transcode_cancel_option);
#endif /* FEATURE_SYNC_AND_GO */

/******************************************************************************
*  Function Name : PPM_LocalAgent_CancelBooking
******************************************************************************/
/*!
*  \brief         Cancel / Delete a planner item.
*
*  \param[in]     request_handle - request handle from PPM_API_CreateRequest().
*  \param[in]     request_count  - Number of sub requests, this is greater
*                                  than 1, if its a multple planner item mark
*                                  and delete, count is 1 for single event
*                                  deletion.
*  \param[in]     param_node_arr - Array of param list pointer, each array
*                                  subscript pointing to params related to
*                                  planner item deletion.
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LocalAgent_CancelBooking(
                                PPM_API_REQUEST_HANDLE        request_handle,
                                uint32_t                      request_count,
                                PPM_INT_PARAMS_ARR           *int_params_arr)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    XSIGNUP_ID signup_id = ILLEGAL_XSIGNUP_ID;
    uint32_t request_indx = 0;
    PPM_LOCAL_AGENT_CANCEL_INFO cancel_info = {{0}};
#ifdef ENABLE_SYNC_AND_GO
    XTV_TRANSCODE_EVENT_DELETE_OPTION transcode_cancel_option = XTV_TRANSCODE_EVENT_DELETE_OPTION_NONE;
#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    XSIGNUP_ID trans_signup_id = ILLEGAL_XSIGNUP_ID;
#endif
#endif
    PPM_INT_PARAMS  *int_params = NULL;
    XULONG series_id = INVALID_SERIES_ID;
    XTV_CANCEL_OPTION_INFO cancel_option_info = {0};

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_CancelBooking"));
    PPM_LOG_FN_ENTRY();

    while (request_indx < request_count)
    {
        int_status |=
            LocalAgent_GetXTVEvent_CancellationParams(
                                        int_params_arr[request_indx],
                                        &cancel_info);

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("ERROR retrieving cancellation params"));
            break;
        }

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
        if ((LOCATOR_TYPE_XTV_EVENT == cancel_info.local_content.locator_type)
             && ((cancel_info.xtv_event_cancel_option ==
                    XTV_EVENT_CANCEL_OPTION_DELETE_SERIES_TRANSCODES_ITEM)
                || (cancel_info.xtv_event_cancel_option ==
                    XTV_EVENT_CANCEL_OPTION_DELETE_SERIES_TRANSCODES_RETAIN_TRANSCODED)))
        {
            if (PPM_INT_STATUS_OK == (int_status =
                    LocalAgent_GetSeriesTranscodeSignupId(
                        (XULONG)cancel_info.local_content.identifier.locator.loc.xtv_prog_id, &trans_signup_id)))
            {
                if(trans_signup_id != ILLEGAL_XSIGNUP_ID)
                {
                    PPM_LOG_INFO(("Transcode Signup id found for transcode id signup[0x%x] \
                        for transcode[0x%x]",trans_signup_id,
                        cancel_info.local_content.identifier.locator.loc.xtv_prog_id));

                    MapXtvToTranscodeCancelOption(cancel_info.xtv_event_cancel_option,&transcode_cancel_option);
                    /* Delete Series Transcode */
                    xstatus = LPS_API_DeleteTranscodeEvent(&(cancel_info.local_content.identifier.locator),
                        transcode_cancel_option, trans_signup_id);
                }
            }
            if(trans_signup_id == ILLEGAL_XSIGNUP_ID)
            {
                xstatus = XCATALOG_WARN_DIDNT_FIND_BY_ID;
            }
        }
        else
#endif
        if (LOCATOR_TYPE_XTV_EVENT == cancel_info.local_content.locator_type)
        {
            PPM_LOG_INFO(("Delete XTV Event, cancel_option = [%d]",
                          cancel_info.xtv_event_cancel_option));

            int_status =
                LocalAgent_IsManualRecurrenceRecordEvent(
                            &(cancel_info.local_content.identifier.locator),
                            &signup_id);

            /* IF MANUAL REC && cancel option is DELETE_ALL_EPISODE Or
               DELETE_ALL_EPISODE_RETAIN_SAVED */
            if ((PPM_INT_STATUS_OK == int_status)
                && ((XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE ==
                     cancel_info.xtv_event_cancel_option)
                || (XTV_EVENT_CANCEL_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED ==
                    cancel_info.xtv_event_cancel_option)))
            {
                /* Delete TBR recurrence via XTV event locator */
                PPM_LOG_INFO(("Delete XTV Event, that is part of TBR cancel_option = [%d]",
                              cancel_info.xtv_event_cancel_option));
                xstatus =
                    LPS_API_XSeriesDeleteSeries(signup_id,
                                                cancel_info.xtv_event_cancel_option);
            }
#ifdef ENABLE_SYNC_AND_GO
            else if( (cancel_info.xtv_event_cancel_option == XTV_EVENT_CANCEL_OPTION_DELETE_TRANSCODE_ITEM) ||
                (cancel_info.xtv_event_cancel_option == XTV_EVENT_CANCEL_OPTION_DELETE_ALL_TRANSCODES_FOR_ONE_CTLG_ITEM) )
            {
                MapXtvToTranscodeCancelOption(cancel_info.xtv_event_cancel_option,
                        &transcode_cancel_option);
                if (transcode_cancel_option != XTV_TRANSCODE_EVENT_DELETE_OPTION_NONE)
                {
                    /*Delete Transcode*/
                    xstatus =
                        LPS_API_DeleteTranscodeEvent(&(cancel_info.local_content.identifier.locator),
                               transcode_cancel_option,
                                           cancel_info.local_content.identifier.locator.loc.xtv_prog_id);
                }
            }
#endif
            else
            {
                /* Delete XTV Event + Series + TBR Once */
                xstatus =
                    LPS_API_CancelXTVEvent(&(cancel_info.local_content.identifier.locator),
                                           cancel_info.xtv_event_cancel_option);
            }
        }
        else if (LOCATOR_TYPE_GROUP_CONTENT == cancel_info.local_content.locator_type)
        {
            int_params = int_params_arr[request_indx];

            CU_GetContentReference((unsigned char *)int_params->content_identifier,
                                   CU_GET_REF_TYPE_SERIES_ID,
                                   (void *)&(series_id),
                                   sizeof(XULONG));

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
            if ((cancel_info.xtv_event_cancel_option
                    == XTV_EVENT_CANCEL_OPTION_DELETE_SERIES_TRANSCODES_ITEM) ||
                (cancel_info.xtv_event_cancel_option
                    == XTV_EVENT_CANCEL_OPTION_DELETE_SERIES_TRANSCODES_RETAIN_TRANSCODED))
            {
                MapXtvToTranscodeCancelOption(cancel_info.xtv_event_cancel_option,
                    &transcode_cancel_option);
                if (transcode_cancel_option != XTV_TRANSCODE_EVENT_DELETE_OPTION_NONE)
                {
                    xstatus = LPS_API_DeleteTranscodeEvent(&(cancel_info.local_content.identifier.locator),
                               transcode_cancel_option,
                               cancel_info.local_content.identifier.signup_id);
                }
            }
            else
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
            if(cancel_info.local_content.identifier.signup_id != 0)
            {
                /* Delete Series / TBR recurrence via group content */
                xstatus =
                    LPS_API_XSeriesDeleteSeries(cancel_info.local_content.identifier.signup_id,
                                            cancel_info.xtv_event_cancel_option);
            }
            else if(series_id != INVALID_SERIES_ID)
            {
                PPM_LOG_INFO(("deletion series based on series id:%u", series_id));
                if(cancel_info.xtv_event_cancel_option == XTV_EVENT_CANCEL_OPTION_DELETE_RECORDINGS_RETAIN_EPISODES)
                {
                    cancel_option_info.cancel_option = XTV_EVENT_CANCEL_OPTION_DELETE_ALL_SAVED_RETAIN_EPISODE;
                    cancel_option_info.cancel_pref = XTV_EVENT_PREF_SERIES;
                    cancel_option_info.is_explicit_del_req = TRUE;

                    PPM_LOG_INFO(("deletion series based on LPS_API_XSeriesDeleteSeriesEx locator:%s",
                                                    cancel_info.local_content.identifier.locator.content_identifier));

                    xstatus = LPS_API_XSeriesDeleteSeriesEx(
                                            &(cancel_info.local_content.identifier.locator),
                                            &cancel_option_info);
                }
            }
        }

        if ( (XSTATUS_OK == xstatus) || (XSTATUS_ASYNCHRONOUS == xstatus) )
        {
            int_status = PPM_INT_STATUS_OK;
        }
        else if (XCATALOG_WARN_DIDNT_FIND_BY_ID == xstatus)
        {
            PPM_LOG_ERROR(("ERROR Cancelling Event because content not found"));
            int_status = PPM_INT_STATUS_RESOURCE_DOES_NOT_EXIST;
        }
        else
        {
            int_status = PPM_INT_STATUS_NOT_OK;
            PPM_LOG_ERROR(("ERROR Cancelling Event"));
            break;
        }

        request_indx++;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

#ifdef FEATURE_SYNC_AND_GO
static void MapXtvToTranscodeCancelOption(
                                    _in_ XTV_EVENT_CANCEL_OPTION xtv_cancel_option,
                                    _out_ XTV_TRANSCODE_EVENT_DELETE_OPTION
                                        *transcode_cancel_option)
{

    PPM_DECLARE_FUNCTION(("MapXtvToTranscodeCancelOption"));
    PPM_LOG_FN_ENTRY();

    switch (xtv_cancel_option)
    {
    case XTV_EVENT_CANCEL_OPTION_DELETE_TRANSCODE_ITEM:
        *transcode_cancel_option = XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_TRANSCODE_ITEM;
        break;
    case XTV_EVENT_CANCEL_OPTION_DELETE_ALL_TRANSCODES_FOR_ONE_CTLG_ITEM:
        *transcode_cancel_option = XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_TRANSCODES_FOR_ONE_CTLG_ITEM;
        break;

#ifdef FEATURE_SERIES_TRANSCODE_SUPPORT
    case XTV_EVENT_CANCEL_OPTION_DELETE_SERIES_TRANSCODES_ITEM:
        *transcode_cancel_option = XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE;
        break;
    case XTV_EVENT_CANCEL_OPTION_DELETE_SERIES_TRANSCODES_RETAIN_TRANSCODED:
        *transcode_cancel_option = XTV_TRANSCODE_EVENT_DELETE_OPTION_DELETE_ALL_EPISODE_RETAIN_SAVED;
#endif /* FEATURE_SERIES_TRANSCODE_SUPPORT */
    default:
        PPM_LOG_ERROR(("ERROR MapXtvToTranscodeCancelOption failed option[0x%x]",
            xtv_cancel_option));
    }

    return ;
}

#endif /* FEATURE_SYNC_AND_GO */

