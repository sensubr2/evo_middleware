/******************************************************************************
*           Copyright (c) 2009       : NDS - News Digital Systems                                                        *
*                                                                                                                                          *
*            P R O P R I E T A R Y       C O N F I D E N T I A L                                                             *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.                                            *
* without whose prior written permission its contents must not be published,                                      *
* adapted or reproduced in any form or disclosed or issued to any third party.                                     *
*******************************************************************************
*                                                                                                                                          *
*  Project Name            :  AppEngine                                                                                          *
*  Task/Module Name   : Purchase Module                                                                                  *
*  File Name                 :  billonview.c                                                                                         *
*  Author                     :  Enen Lobo                                                                                          *
*  Originated                :                                                                                                          *
*                                                                                                                                           *
*  Description               :  This handles all billing activities after viewing an asset. Currently supports      *
*                                   only HEP for IPPV PDL assets.                                                                *
*                                                                                                                                           *
*******************************************************************************
*                                                                                                                                           *
*  Last Modification  (Ref. PVCS for Modification History)                                                                 *
*  -------------------------------------------------------                                                 *
*                                                                                                                                           *
*******************************************************************************/
#ifdef FEATURE_HEP_BILL_ON_VIEW

#include <string.h>
#include <stdio.h>

/* System common headers */
#include <time.h>

/* XTV includes */
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#ifdef FEATURE_MR_DVR_SERVER
#include "ara_server.h"
#endif


/* Middleware includes */
#include "apitype.h"
#include "apisienq.h"
#include "apisvm.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apigui.h"
#include "apidbm.h"
#include "apicagen.h"
#include "apicaprv.h"
#include "apimodem.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

/* Navigator */
#include "navitypes.h"
#include "parambagtypes.h"
#include "parambagapi.h"
#include "naviapi.h"

/* Girgit */
#include "gimtypes.h"

/* MSP includes */
#include "mspif.h"

/* LPS includes */
#include "lpsapi_common.h"
#include "lpsapi_book.h"

/* AppEngine includes */
#include "appbase.h"
#include "transportstream.h"
#include "istorage.h"
#include "dvbsim.h"
#include "dvbeim.h"
#include "purchase.h"
#include "xtveim.h"
#include "lpsapi_book.h"
#include "corestubs.h"
#include "system.h"
#include "stream.h"
#include "streamstate.h"
#include "onsim.h"
#include "remotebook.h"
#include "parental.h"
#include "videoguard.h"
#include "simonitoring.h"
#include "housekeeping.h"
#include "storage.h"
#include "autofav.h"
#include "epgads.h"
#include "dlna.h"
#include "session.h"
#include "data2ird.h"
#include "xtvappengclient.h"
#include "clientdef.h"
#include "billonview.h"
#include "context.h"
#include "cmc_util.h"
#include "dataretriever.h"

/*For Logger*/
#include "appenglog.h"

#if (defined _DEBUG || defined WIN32)
    #define EPGE_DBG(params) EPGE_BILLONVIEW_DBG(params)
#else
    #define EPGE_DBG(params)
#endif

/* HEP Event name with adding the escape charecters. Max 6 special chars allowed (6 * 6) + 2 */
#define MAX_EVENT_NAME_LENGTH_NSC 		(2*MAX_EVENT_NAME_LENGTH)


typedef struct _VIEW_REPORT_PLAYBACK_DATA_
{
    XTV_EVENT_REPORTED_VIEWED_INFO view_report;
    REPORTING_STATE state;
    XULONG trigger_offset;
    CONTEXT_ID context_id;
    DR_REQUEST_ID request_id;
    ULONG ctlg_read_timer_id;
}VIEW_REPORT_PLAYBACK_DATA;

static VIEW_REPORT_REQUEST_CACHE f_view_report_cache[MAX_SUPPORTED_REQ_CACHE_SIZE] = {{{0}}};
static VIEW_REPORT_PLAYBACK_DATA f_view_report_playback_data[EPGE_MAX_NUMBER_OF_CONTEXTS] = {{{0}}};
/* View Report handler */
static ViewReportEventHandler NotifyViewReportEventHandler = NULL;


#define NUMBER_OF_METATADATA_PARAMS (1) /* defined to avoid using magic number */

/*****************************************************************************************
                                                             STATIC FUNCTIONS
 *****************************************************************************************/
static XSTATUS RetrieveHEPDataFromCatalog(_in_ LOCATOR *xtv_locator,
                                       _out_ EVENT_DETAILS *xtv_event_data);
static XSTATUS RetrieveHEPDataFromNetworkCache(
                              _in_ NW_EVENT_CACHE *nw_event_cache,
                              _out_ EVENT_DETAILS *xtv_event_data);
static STATUS ValidateTriggerConditions(_in_ EVENT_DETAILS *hep_data,
                                            _in_ UBYTE bov_idx);
static STATUS HandleAVBlockState(_in_ LOCATOR *xtv_locator,
    _in_ XTV_EVENT_REPORTED_VIEWED_INFO *view_report, _in_ UBYTE bov_idx);
static void ClearViewReportSettings(_in_ UBYTE bov_idx);
static XSTATUS SetTriggerOffset(_in_ XCONNECTION play_xconn,
                                  _in_ ULONG offset);
static STATUS UpdateViewedReported(_in_ LOCATOR *xtv_locator,
    _in_ XTV_EVENT_REPORTED_VIEWED_INFO *view_report, _in_ UBYTE bov_idx);

static STATUS GetHepEventTitleFromLocator(_in_ LOCATOR *xtv_locator, _out_ UBYTE **hep_event_utf8_str);

static STATUS GetPurchaseMetaData(_in_ LOCATOR *xtv_locator, _out_ PURCHASE_METADATA_INFO *metadata);

static STATUS SendReport(_in_ LOCATOR *xtv_locator, _in_ ULONG offer_id);
static STATUS GetBOVIndexFromContextID(_in_ CONTEXT_ID context_id,
                                              _out_ UBYTE *bov_idx);
static STATUS GetBOVIndexFromDRRequestID(_in_ DR_REQUEST_ID request_id,
                                                  _out_ UBYTE *bov_idx);
static void NotifyViewReportStatus(_in_ VIEW_REPORT_STATUS view_report_status,
        _in_ HEP_VIEW_REPORT_STATUS report_status);
static STATUS SetCatalogReadTimer(_in_ CONTENT_ORIGIN_TYPE origin_type,
    _in_ UBYTE bov_idx);
static STATUS ClearCatalogReadTimer(_in_ UBYTE bov_idx);
static STATUS GetFreeViewReportCacheIndex(USHORT *free_slot);
static STATUS HandleLocalPlaybackTimeout(TAG user_data);
#ifdef FEATURE_MR_DVR_CLIENT
static STATUS HandleRemotePlaybackTimeout(TAG user_data);
static STATUS CreateDRRequestForViewReportData(_in_ LOCATOR *locator,
                                                        _in_ UBYTE bov_idx);
static void BILLONVIEW_MetadataResponseHandler(_in_ DR_RESPONSE *response);
#endif
static STATUS CheckViewedReported(_in_ LOCATOR *xtv_locator,
    _in_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed, _in_ UBYTE bov_idx);

static void MapViewReportReasoncode(_in_ HEP_VIEW_REPORT_STATUS view_report_error,
                                            _out_ USHORT *notify_status);
static void MapCASMErrorCodes(_in_ HEP_COMPLETED_REASON casm_reason_code,
                                     _out_ HEP_VIEW_REPORT_STATUS *engine_reason_code);
static void AddEscapeCharacter(UBYTE *inputString,UBYTE *outputString,ULONG outputStringLength);

static GCA_STATUS AppViewReportResponseCB(_in_ CASM_REQUEST_TAG request_tag,
                                      _in_ CASM_USER_TAG user_tag, _in_ CASM_VIEW_REPORT_RESPONSE *response);

/*****************************************************************************************
                                                            EXTERNAL FUNCTIONS
*****************************************************************************************/
void ENGAPIBillOnViewRegisterViewReportCallback(_in_ ViewReportEventHandler handler)
{
    EPGE_ENTRY_DBG(("ENGAPIBillOnViewRegisterViewReportCallback()"));
    NotifyViewReportEventHandler = handler;
    EPGE_DBG(("ENGAPIBillOnViewRegisterViewReportCallback() <event =0x%x>", handler));
    EPGE_EXIT_DBG(("ENGAPIBillOnViewRegisterViewReportCallback()"));
}

void BILLONVIEW_Init(void)
{
    STATUS status = ERROR;
    CONTEXT_ID context_id_list[EPGE_MAX_NUMBER_OF_CONTEXTS] = {0};
    USHORT used_no_contexts = 0;
    USHORT bov_idx = 0;

    EPGE_ENTRY_DBG(("BILLONVIEW_Init"));

    status = ENGAPIStreamStateGetContextIDList(context_id_list, &used_no_contexts);
    if (OK == status)
    {
      for (bov_idx = 0; bov_idx < EPGE_MAX_NUMBER_OF_CONTEXTS; bov_idx++)
      {
          if (bov_idx < used_no_contexts)
          {
            f_view_report_playback_data[bov_idx].context_id = context_id_list[bov_idx];
          }
          else
          {
            f_view_report_playback_data[bov_idx].context_id = CONTEXT_ID_INVALID;
          }

          f_view_report_playback_data[bov_idx].state = NO_REPORT;
          f_view_report_playback_data[bov_idx].trigger_offset = 0;
          f_view_report_playback_data[bov_idx].request_id = INVALID_DR_REQUEST_ID;
          f_view_report_playback_data[bov_idx].ctlg_read_timer_id = INVALID_TIMER_ID;
          f_view_report_playback_data[bov_idx].view_report.report_status = HEP_VIEW_REPORT_STATUS_INVALID;
          f_view_report_playback_data[bov_idx].view_report.prog_id = INVALID_PROGRAM_ID;
          f_view_report_playback_data[bov_idx].view_report.offer_id = INVALID_OFFER_ID;
          f_view_report_playback_data[bov_idx].view_report.padding_bytes= 0x0;
      }
    }

    EPGE_DBG((" BILLONVIEW_Init: Return status = %d", status));
    EPGE_EXIT_DBG(("BILLONVIEW_Init"));
}

XSTATUS BILLONVIEW_HandleStreamTransition(_in_ STREAM_TYPE stream_type,
                             _in_ VIEW_REPORT_START_PLAY_DATA *view_report_pb_data)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    EVENT_DETAILS xtv_event_data = {{0}};
    UBYTE bov_idx = 0;

    EPGE_ENTRY_DBG(("BILLONVIEW_HandleStreamTransition"));

    status = GetBOVIndexFromContextID(view_report_pb_data->context_id, &bov_idx);

    if (OK == status)
    {
        if (STREAM_TYPE_PLAYBACK == stream_type)
        {
            if (NULL != view_report_pb_data)
            {
                EPGE_DBG(("BILLONVIEW_HandleStreamTransition: origin_type = %d,"\
                        " context ID = %d, position = %d",
                        view_report_pb_data->xtv_locator.origin_type,
                        view_report_pb_data->context_id,
                        view_report_pb_data->position));

                switch (view_report_pb_data->xtv_locator.origin_type)
                {
                    case ORIGIN_TYPE_LOCAL:
                        xstatus = RetrieveHEPDataFromCatalog(
                                                  &view_report_pb_data->xtv_locator,
                                                  &xtv_event_data);
                        break;

                    case ORIGIN_TYPE_HOME_NETWORK:
                            xstatus = RetrieveHEPDataFromNetworkCache(
                                                  &view_report_pb_data->nw_event_cache,
                                                  &xtv_event_data);
                        break;

                    default:
                        EPGE_ERROR_DBG(("BILLONVIEW_HandleStreamTransition: OriginType[%d]"\
                            " is not handled!",view_report_pb_data->xtv_locator.origin_type ));
                        break;
                }

                if (XSTATUS_OK == xstatus)
                {
                    if (TRUE == xtv_event_data.is_hep)
                    {
                        xtv_event_data.position = view_report_pb_data->position;

                        EPGE_DBG(("BILLONVIEW_HandleStreamTransition: Validate trigger conditions for HEP event."));
                        status = ValidateTriggerConditions(&xtv_event_data, bov_idx);
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("BILLONVIEW_HandleStreamTransition: Could not retrieve the required HEP data!"));
                    status = ERROR;
                }
            }
        }
        else
        {
            ClearViewReportSettings(bov_idx);
        }
    }

    EPGE_EXIT_DBG(("BILLONVIEW_HandleStreamTransition: Returns status = %d", status));
    return status;
}

STATUS BILLONVIEW_HandleStreamNotifications(_in_ XULONG xtv_event,
    _in_ XCONNECTION xconnection, _in_ CONTEXT_ID context_id, _in_ LOCATOR *xtv_locator)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    UBYTE bov_idx = 0;

    EPGE_ENTRY_DBG(("BILLONVIEW_HandleStreamNotifications"));

    status = GetBOVIndexFromContextID(context_id, &bov_idx);

    if (OK == status)
    {
        switch(xtv_event)
        {
            case E_XPVR_NOTIFY_START_PLAY:
                EPGE_DBG(("BILLONVIEW_HandleStreamNotifications:"\
                    " E_XPVR_NOTIFY_START_PLAY for xconnection %d , context ID %d & bov_idx %d",
                         xconnection, context_id, bov_idx));

                EPGE_DBG(("BILLONVIEW_HandleStreamNotifications: state = %u offset = %u"\
                    ,f_view_report_playback_data[bov_idx].state, f_view_report_playback_data[bov_idx].trigger_offset));

                /* Set trigger with XTV. */
                if (REPORT_ON_TRIGGER == f_view_report_playback_data[bov_idx].state)
                {
                    EPGE_DBG(("BILLONVIEW_HandleStreamNotifications: Set trigger with XTV[%u].",\
                        f_view_report_playback_data[bov_idx].trigger_offset ));

                    xstatus = SetTriggerOffset(xconnection,
                                  f_view_report_playback_data[bov_idx].trigger_offset);
                    status = (xstatus == XSTATUS_OK)? OK : ERROR;
                }
                /*For adult content, send the view report at the start of playback.*/
                else if (REPORT_ON_PLAY_START == f_view_report_playback_data[bov_idx].state)
                {
                    EPGE_DBG(("BILLONVIEW_HandleStreamNotifications: Adult content--> Send view report"));
                    status = UpdateViewedReported(xtv_locator,
                                  &f_view_report_playback_data[bov_idx].view_report, bov_idx);
                }
                /* If play position is greater than trigger offset, block AV & send view report. */
                else if (REPORT_AFTER_AV_BLOCK == f_view_report_playback_data[bov_idx].state)
                {
                    EPGE_DBG(("BILLONVIEW_HandleStreamNotifications: "\
                        " Playback position is greater than trigger offset."\
                        " Notify EPG & send view report."));
                    status = HandleAVBlockState(xtv_locator,
                                    &f_view_report_playback_data[bov_idx].view_report, bov_idx);
                }
                else
                {
                                EPGE_DBG(("BILLONVIEW_HandleStreamNotifications: else case state = %u offset = %u"\
                                        ,f_view_report_playback_data[bov_idx].state, f_view_report_playback_data[bov_idx].trigger_offset));
                }
                break;

            case E_XPVR_NOTIFY_STOP_PLAY:
                EPGE_DBG(("BILLONVIEW_HandleStreamNotifications:"\
                    " E_XPVR_NOTIFY_STOP_PLAY for xconnection %d, context ID %d & bov_idx %d",
                         xconnection, context_id, bov_idx));
                /* For PDL assets with small duration, send the view report at the end of playback. */
                if (REPORT_AFTER_PLAY_STOP == f_view_report_playback_data[bov_idx].state)
                {
                    EPGE_DBG(("BILLONVIEW_HandleStreamNotifications:"\
                        " Adset duration is smaller than trigger offset --> Send view report"));
                    status = UpdateViewedReported(xtv_locator,
                                      &f_view_report_playback_data[bov_idx].view_report, bov_idx);
                }
                /* Clear the HEP data. */
                ClearViewReportSettings(bov_idx);
                break;

            case E_XPVR_NOTIFY_OFFSET_REACHED:
                EPGE_DBG(("BILLONVIEW_HandleStreamNotifications:"\
                        " E_XPVR_NOTIFY_OFFSET_REACHED for xconnection %d, context ID %d &"\
                        " bov_idx %d", xconnection, context_id, bov_idx));
                status = UpdateViewedReported(xtv_locator,
                               &f_view_report_playback_data[bov_idx].view_report, bov_idx);
                break;


            default:
                break;
        }
    }

    EPGE_DBG(("BILLONVIEW_HandleStreamNotifications: Return status = %d", status));
    return status;
}

/*
    1. Map the CASM error codes to the Engine ones.
    2. The payload contains the offer ID.
        Loop through the cache to find the entries associated with the offer ID.
    3. If server returns timeout or busy, resend the view report for a maximum
        of 1 more time.
    3. Update the REPORTED_VIEWED property.
    4. Delete the cache entry.
*/
STATUS BILLONVIEW_ViewReportStatusHandler(_in_ VIEW_REPORT_STATUS_DESC *payload)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    ULONG   cache_index = 0, bov_index = 0;
    XTV_EVENT_REPORTED_VIEWED_INFO reported_viewed = {0};

    EPGE_ENTRY_DBG(("BILLONVIEW_ViewReportStatusHandler"));

    if (NULL != payload)
    {
        EPGE_DBG(("BILLONVIEW_ViewReportStatusHandler: Payload --> OfferID = %lu,"\
            " Status = %d, Error Code = %d", payload->offer_id,
            payload->view_report_update_status, payload->view_report_error_code));

        /* Loop through the cache & update all entries for the given offer ID. */
        for (cache_index = 0; cache_index < MAX_SUPPORTED_REQ_CACHE_SIZE; cache_index++)
        {
            if (f_view_report_cache[cache_index].view_report.offer_id ==  payload->offer_id)
            {
                /* If server is busy, resend the view report one more time. */
                if (((VIEWING_STATUS_SYSTEM_BUSY == payload->view_report_error_code) ||
                    (VIEWING_STATUS_TIMEOUT == payload->view_report_error_code) ||
                    (VIEWING_STATUS_COMMUNICATION_ERROR == payload->view_report_error_code)) &&
                    (FALSE == f_view_report_cache[cache_index].retry_in_progress))
                {
                        /* Retry sending the view report. */
                        EPGE_DBG(("BILLONVIEW_ViewReportStatusHandler: Resend view report"\
                                  " for offer_id = %d", payload->offer_id));
                        status = SendReport(&f_view_report_cache[cache_index].xtv_locator,
                                            f_view_report_cache[cache_index].view_report.offer_id);
                        EPGE_DBG(("BILLONVIEW_ViewReportStatusHandler: SendReport returns status = %d", status));
                        if (OK == status)
                        {
                            f_view_report_cache[cache_index].retry_in_progress = TRUE;
                        }
                }
                else
                {
                    f_view_report_cache[cache_index].retry_in_progress = FALSE;
                }

                xstatus = XTVEIM_GetXTVEventReportedViewedProperty(
                                    &f_view_report_cache[cache_index].xtv_locator, &reported_viewed);

                if (XSTATUS_OK == xstatus)
                {
                    if(f_view_report_cache[cache_index].view_report.prog_id == reported_viewed.prog_id)
                    {
                        MapCASMErrorCodes(payload->view_report_error_code, &reported_viewed.report_status);

                        EPGE_DBG(("BILLONVIEW_ViewReportStatusHandler: Matching entry present in cache... "\
                            " Update catalog for prog_id = %d, offer_id = %d, report status = %d",
                            reported_viewed.prog_id, reported_viewed.offer_id, reported_viewed.report_status));

                        xstatus = XTVEIM_SetXTVEventReportedViewedProperty(
                                        &f_view_report_cache[cache_index].xtv_locator,
                                        &reported_viewed);

                        if (FALSE == f_view_report_cache[cache_index].retry_in_progress)
                        {
#ifdef FEATURE_ENABLE_HEP_SUPPORT
                            /* In case of playing asset is already expired, notify to EPG to handle the appropriate action */
                            if (reported_viewed.report_status == HEP_VIEW_REPORT_STATUS_CONTENT_ALREADY_EXPIRED)
                            {
                                /* Find the bov_index from the playback data using the offer_id from HEP response */
                                for (bov_index = 0; bov_index < EPGE_MAX_NUMBER_OF_CONTEXTS; ++bov_index)
                                {
                                    if (f_view_report_playback_data[bov_index].view_report.offer_id == payload->offer_id)
                                    {
                                        ClearCatalogReadTimer(bov_index);
                                        NotifyViewReportStatus(VIEW_REPORT_STATUS_FAILURE, reported_viewed.report_status);
                                        break;
                                    }
                                }
                            }
                            else
                            {
                                /*this case further to be fine tuned gracefully for each error scenario while validating error code scenario*/
                                if (0 != payload->expiration_date)
                                {
                                    /* Update the Rental expiry got from the ViewEvent Response to catalog */
                                    xstatus = XTVEIM_SetXTVEventRentalExpiryDate(&f_view_report_cache[cache_index].xtv_locator,
                                                                        payload->offer_id, payload->expiration_date );
                                    if (XSTATUS_OK != xstatus)
                                    {
                                        EPGE_ERROR_DBG(("BILLONVIEW_ViewReportStatusHandler: SetXTVEventRentalExpiryDate status=%u, \
                                            offer_id=%u, exp_date=%lu", xstatus, payload->offer_id, payload->expiration_date ));
                                    }
                                }
                            }
#endif/* FEATURE_ENABLE_HEP_SUPPORT */

                            /* Delete the cache entry. */
                            memset(&f_view_report_cache[cache_index], 0x00, sizeof(VIEW_REPORT_REQUEST_CACHE));
                            EPGE_DBG(("BILLONVIEW_ViewReportStatusHandler: Delete the cache entry"));
                        }
                    }
                    else
                    {
                        EPGE_ERROR_DBG(("BILLONVIEW_ViewReportStatusHandler: Prog Id's don't match!"));
                        xstatus = XSTATUS_ERROR;
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("BILLONVIEW_ViewReportStatusHandler Failed to retrieve property!"));
                }

                status = (XSTATUS_OK == xstatus)? OK : ERROR;
                if (OK != status)
                {
                    break;
                }
            }
        }
    }
    EPGE_EXIT_DBG(("BILLONVIEW_ViewReportStatusHandler: Return status = %d", status));
    return status;
}

STATUS BILLONVIEW_HideAVComponentHandler(_in_ BILL_ON_VIEW_EVENT bov_event, _in_ CONTEXT_ID context_id)
{
    UBYTE bov_idx = 0;
    STATUS status = ERROR;
    BOOLEAN hide = FALSE;

    EPGE_ENTRY_DBG(("BILLONVIEW_HideAVComponentHandler"));

    switch(bov_event)
    {
        case BILL_ON_VIEW_EVENT_CHANNEL_CHANGE:
            if(GetBOVIndexFromContextID(context_id, &bov_idx) == OK)
            {
                /* If play position is greater than trigger offset, block AV & send view report. */
                if (REPORT_AFTER_AV_BLOCK == f_view_report_playback_data[bov_idx].state)
                {
                    EPGE_DBG((" BILLONVIEW_HideAVComponentHandler: state is REPORT_AFTER_AV_BLOCK. Hiding AV!"));
                    hide = TRUE;
                }
                else
                {
                    EPGE_DBG((" BILLONVIEW_HideAVComponentHandler: state is not REPORT_AFTER_AV_BLOCK. Unhiding AV!"));
                    hide = FALSE;
                }
            }
            else
            {
                EPGE_ERROR_DBG(("BILLONVIEW_HideAVComponentHandler bov_index retrieval failed"));
            }
            break;

        case BILL_ON_VIEW_EVENT_VIEW_REPORTED:
        default:
            hide = FALSE;
            break;
    }

    status = STREAM_HideAVComponents((TAG)(ULONG)context_id, AV_BLOCK_REQ_MODULE_BILL_ON_VIEW, hide);

    EPGE_DBG(("BILLONVIEW_HideAVComponentHandler: status:%d", status));

    EPGE_EXIT_DBG(("BILLONVIEW_HideAVComponentHandler"));

    return status;
}

/*****************************************************************************************
                                                             STATIC FUNCTIONS
 *****************************************************************************************/
 /* This is called whenever the playback position is greater than the trigger offset.
     Engine should first stop AV decoding & then notify VIEW_REPORT_VALIDATING_PURCHASE to EPG.*/
 static STATUS HandleAVBlockState(_in_ LOCATOR *xtv_locator,
     _in_ XTV_EVENT_REPORTED_VIEWED_INFO *view_report, _in_ UBYTE bov_idx)
 {
     STATUS status = ERROR;

     EPGE_ENTRY_DBG(("HandleAVBlockState"));

     EPGE_DBG(("HandleAVBlockState: AV decoding is stopped. Notify 'VALIDATING_PURCHASE' to EPG."));
     NotifyViewReportStatus(VIEW_REPORT_VALIDATING_PURCHASE, HEP_VIEW_REPORT_STATUS_NOT_REPORTED);
     status = UpdateViewedReported(xtv_locator, view_report, bov_idx);

     if (OK != status)
     {
         EPGE_ERROR_DBG(("HandleAVBlockState Failed to update view report!"))
     }

     EPGE_EXIT_DBG(("HandleAVBlockState: Return status = %d", status));
     return status;
 }

 /* CheckAndUpdateViewReport does the following:
    1. Read the property from the catalog.
    2. If REPORTED, do nothing; Return success. The clients will read the catalog property after timeout.
    3. If NOT_REPORTED, loop through the cache of view report requests.
        View report for the same asset could be sent from multiple clients OR from server & remote client.
    4. If an entry already exists, do nothing; Return success.
    5. If a matching entry cannot be found & the cache is not full, make an entry in the cache & send
        the view report. If CASM API returned failure, return error to caller.
*/
STATUS BILLONVIEW_SendViewReport(_in_ LOCATOR *xtv_locator)
{
    STATUS      status  = ERROR;
    XSTATUS     xstatus = XSTATUS_ERROR;
    XTV_EVENT_REPORTED_VIEWED_INFO reported_viewed = {0};
    USHORT  free_slot = 0;
    USHORT  cache_index = 0;
    BOOLEAN found = FALSE;

    EPGE_ENTRY_DBG(("BILLONVIEW_SendViewReport"));

    /* Read from the catalog. */
    xstatus = XTVEIM_GetXTVEventReportedViewedProperty(xtv_locator,
                                            &reported_viewed);

    if (XSTATUS_OK == xstatus)
    {
        if (xtv_locator->loc.xtv_prog_id == reported_viewed.prog_id)
        {
            EPGE_DBG(("BILLONVIEW_SendViewReport: reported_viewed.report_status = %d",
                        reported_viewed.report_status));
            if ((HEP_VIEW_REPORT_STATUS_REPORTED != reported_viewed.report_status) &&
                (HEP_VIEW_REPORT_STATUS_ALREADY_REPORTED != reported_viewed.report_status))
            {
                EPGE_DBG(("BILLONVIEW_SendViewReport: Event is not yet reported as viewed."));
                status = GetFreeViewReportCacheIndex(&free_slot);

                /* Status OK means there's an empty slot in the cache to service this request. */
                if (OK == status)
                {
                   /* Loop through the cache to check if an older entry exists.
                                  Cache is maintained per (prog_id, offer_id) pair.
                                  Offer ID can be the same for different prog_id's.  (Group purchase)
                                  In such a case,  the view report requests must be cached
                                  but only one view report per offerID should be sent.
                                  Upon receiving an update from the headend,
                                  catalog entries for all prog_id's matching the offer ID must be updated*/
                    for (cache_index = 0; cache_index < MAX_SUPPORTED_REQ_CACHE_SIZE; cache_index++)
                    {
                        if(f_view_report_cache[cache_index].view_report.offer_id == reported_viewed.offer_id)
                        {
                            EPGE_DBG(("BILLONVIEW_SendViewReport: Entry for offerID"\
                                " [%lu] present in the cache.", reported_viewed.offer_id));

                            /* Same offer ID, but different prog_id's */
                            if (f_view_report_cache[cache_index].view_report.prog_id != reported_viewed.prog_id )
                            {
                                /* Make an entry in the cache... Don't send view report for the same offer ID.*/
                                EPGE_DBG(("BILLONVIEW_SendViewReport: Adding entry"\
                                    " for progId [%lu]", xtv_locator->loc.xtv_prog_id));
                                f_view_report_cache[free_slot].retry_in_progress = FALSE;
                                f_view_report_cache[free_slot].view_report.prog_id  = xtv_locator->loc.xtv_prog_id;
                                f_view_report_cache[free_slot].view_report.offer_id = reported_viewed.offer_id;
                                f_view_report_cache[free_slot].view_report.report_status = reported_viewed.report_status;
                                memcpy(&f_view_report_cache[free_slot].xtv_locator, xtv_locator, sizeof(LOCATOR));
                                f_view_report_cache[free_slot].is_used = TRUE;
                            }
                            else
                            {
                                EPGE_DBG(("BILLONVIEW_SendViewReport: Ignoring duplicate requests for same event."));
                            }
                            found  = TRUE;
                            break;
                        }
                    }

                    if (FALSE == found)
                    {
                        /* Add new entry into catalog & send view report. */
                        EPGE_DBG(("BILLONVIEW_SendViewReport: Adding new entry"\
                                " into cache. OfferID[%lu] - ProgID[%lu]",
                                reported_viewed.offer_id, xtv_locator->loc.xtv_prog_id));
                        f_view_report_cache[free_slot].retry_in_progress = FALSE;
                        f_view_report_cache[free_slot].view_report.prog_id  = xtv_locator->loc.xtv_prog_id;
                        f_view_report_cache[free_slot].view_report.offer_id = reported_viewed.offer_id;
                        f_view_report_cache[free_slot].view_report.report_status = reported_viewed.report_status;
                        memcpy(&f_view_report_cache[free_slot].xtv_locator, xtv_locator, sizeof(LOCATOR));
                        f_view_report_cache[free_slot].is_used = TRUE;

                        status = SendReport(xtv_locator, reported_viewed.offer_id);

                        if (OK != status)
                        {
                            status = ERROR;

                            /* Update the catalog entry. */
                            reported_viewed.report_status = HEP_VIEW_REPORT_STATUS_SEND_ERROR;
                            XTVEIM_SetXTVEventReportedViewedProperty(xtv_locator, &reported_viewed);

                            /* Clear the cache entry as the request was not sent. */
                            memset(&f_view_report_cache[free_slot], 0x0, sizeof(VIEW_REPORT_REQUEST_CACHE));
                            f_view_report_cache[free_slot].is_used = FALSE;

                        }
                    }
                }
                else
                {
                    EPGE_ERROR_DBG(("BILLONVIEW_SendViewReport: Failed to"\
                        " get a free slot. Can't service this request"));
                }
            }
            else if ((HEP_VIEW_REPORT_STATUS_REPORTED == reported_viewed.report_status) ||
                (HEP_VIEW_REPORT_STATUS_ALREADY_REPORTED == reported_viewed.report_status))
            {
                /* Asset has been reported. Return success.*/
                status = XSTATUS_ALREADY_EXIST;
                EPGE_DBG(("BILLONVIEW_SendViewReport: Asset has already been reported as viewed!"));
            }
        }

        else
        {
            EPGE_ERROR_DBG(("BILLONVIEW_SendViewReport: Program ID mismatch"));
        }
    }
    else
    {
        EPGE_ERROR_DBG(("BILLONVIEW_SendViewReport: Failed to read catalog property!"));
    }

    EPGE_EXIT_DBG(("BILLONVIEW_SendViewReport: Return status = %d", status));
    return status;
}

static XSTATUS RetrieveHEPDataFromCatalog(_in_ LOCATOR *xtv_locator,
    _out_ EVENT_DETAILS *xtv_event_data)
{
    XSTATUS     xstatus = XSTATUS_ERROR;
    XTV_EVENT_REPORTED_VIEWED_INFO reported_viewed = {0};

    xstatus = XTVEIM_GetXTVEventIsHep(xtv_locator,
                                  &xtv_event_data->is_hep);
    if (XSTATUS_OK == xstatus)
    {
        if(TRUE == xtv_event_data->is_hep)
        {
            EPGE_DBG(("RetrieveHEPDataFromCatalog: Retrieving properties for HEP event."));
            xstatus = XTVEIM_GetXTVEventReportedViewedProperty(
                                      xtv_locator, &reported_viewed);

            if (XSTATUS_OK == xstatus)
            {
                /* If it's HEP, compare the prog_id field in the playback locator with the prog_id field in the
                           VIEWED_REPORTED catalog property. */
                if (xtv_locator->loc.xtv_prog_id == reported_viewed.prog_id)
                {
                    memcpy(&xtv_event_data->view_report, &reported_viewed,
                            sizeof(XTV_EVENT_REPORTED_VIEWED_INFO));

                    xstatus = XTVEIM_GetXTVEventDuration(xtv_locator,
                                    &xtv_event_data->duration);

                    xstatus |= XTVEIM_GetXTVEventRating(xtv_locator,
                                         &xtv_event_data->parental_rating);

                    EPGE_DBG(("RetrieveHEPDataFromCatalog: Event details are --->"));
                    EPGE_DBG(("is_hep [%d], duration[%lu], parental rating[%d],"\
                        " position[%lu], report status = %lu, offerId= %lu, progId = %lu",
                        xtv_event_data->is_hep, xtv_event_data->duration,
                        xtv_event_data->parental_rating, xtv_event_data->position,
                        xtv_event_data->view_report.report_status, xtv_event_data->view_report.offer_id,
                        xtv_event_data->view_report.prog_id));
                }
                else
                {
                    /* If prog_id's dont match, return error! */
                    xstatus = XSTATUS_ERROR;
                    EPGE_ERROR_DBG(("RetrieveHEPDataFromCatalog: Prog ID's don't match!"))
                }
            }
        }
        else
        {
            EPGE_ERROR_DBG(("RetrieveHEPDataFromCatalog: Not a HEP event."));
        }
    }

    EPGE_DBG(("RetrieveHEPDataFromCatalog: Return status = %d", xstatus));
    return xstatus;
}

static XSTATUS RetrieveHEPDataFromNetworkCache(_in_ NW_EVENT_CACHE *nw_event_cache,
    _out_ EVENT_DETAILS *xtv_event_data)
{
    XSTATUS status = XSTATUS_OK;

    xtv_event_data->duration = nw_event_cache->duration;
    xtv_event_data->parental_rating = nw_event_cache->parental_rating;
    xtv_event_data->is_hep = nw_event_cache->is_hep;
    xtv_event_data->view_report.report_status = nw_event_cache->report_status;
    xtv_event_data->view_report.offer_id = nw_event_cache->offer_id;
    xtv_event_data->view_report.prog_id = nw_event_cache->prog_id;
    xtv_event_data->view_report.padding_bytes = 0x00;

    EPGE_DBG(("RetrieveHEPDataFromNetworkCache: Event details are --->"));
    EPGE_DBG(("is_hep [%d], duration[%lu], parental rating[%d],"\
        " position[%lu], report status = %lu, offerId= %lu, progId = %lu",
        xtv_event_data->is_hep, xtv_event_data->duration,
        xtv_event_data->parental_rating, xtv_event_data->position,
        xtv_event_data->view_report.report_status, xtv_event_data->view_report.offer_id,
        xtv_event_data->view_report.prog_id));

    EPGE_DBG(("RetrieveHEPDataFromNetworkCache: Return status = %d", status));
    return status;
}

static STATUS ValidateTriggerConditions(_in_ EVENT_DETAILS *xtv_event_data, _in_ UBYTE bov_idx)
{
    STATUS status = ERROR;
    UBYTE adult_content_rating = 0;

    if ((xtv_event_data->view_report.report_status != HEP_VIEW_REPORT_STATUS_REPORTED) &&
        (xtv_event_data->view_report.report_status != HEP_VIEW_REPORT_STATUS_ALREADY_REPORTED))
    {
        memcpy(&f_view_report_playback_data[bov_idx].view_report,
                &xtv_event_data->view_report,
                sizeof(XTV_EVENT_REPORTED_VIEWED_INFO));

        f_view_report_playback_data[bov_idx].state = REPORT_ON_TRIGGER;

        /* Read trigger offset from client config. */
        status = CLIENT_GetBOVTriggerOffset(&f_view_report_playback_data[bov_idx].trigger_offset);

        EPGE_DBG(("ValidateTriggerConditions: CLIENT_GetBOVTriggerOffset"\
                    " returns xstatus = %u offset = %u",\
            status, f_view_report_playback_data[bov_idx].trigger_offset));

        if (OK == status)
        {
            /* Check if the asset is adult content. */
            CLIENT_GetParentalRatingForAdultContent(&adult_content_rating);
            if (xtv_event_data->parental_rating >= adult_content_rating)
            {
                EPGE_DBG(("ValidateTriggerConditions: parental_rating[%d] is "\
                    ">= adult_content_rating[%d]!", xtv_event_data->parental_rating,
                    adult_content_rating));
                f_view_report_playback_data[bov_idx].state = REPORT_ON_PLAY_START;
            }
            /* Check if the asset duration is smaller than the trigger offset. */
            else if (xtv_event_data->duration < f_view_report_playback_data[bov_idx].trigger_offset)
            {
                f_view_report_playback_data[bov_idx].state = REPORT_AFTER_PLAY_STOP;
            }
            /* If the playback position is greater than trigger offset,
                        AV decoding should be stopped & the view report must be sent. */
            else if (xtv_event_data->position > f_view_report_playback_data[bov_idx].trigger_offset)
            {
                f_view_report_playback_data[bov_idx].state = REPORT_AFTER_AV_BLOCK;
                EPGE_DBG(("ValidateTriggerConditions: Playback position"\
                    " is greater than trigger offset. Hide AV!"));
            }
            else
            {
                EPGE_DBG(("ValidateTriggerConditions: ERROR xtv_event_data->duration[%u].trigger_offset = %u",
                        xtv_event_data->duration, f_view_report_playback_data[bov_idx].trigger_offset));
            }
        }
        EPGE_DBG(("ValidateTriggerConditions: f_view_report_playback_data[%d].state = %d",
            bov_idx, f_view_report_playback_data[bov_idx].state));
    }
    else
    {
        status = OK;
        EPGE_DBG(("ValidateTriggerConditions: Event is already reported as viewed!"));
    }

    EPGE_DBG(("ValidateTriggerConditions: Reporting state = %d, Return status = %d",
            f_view_report_playback_data[bov_idx].state, status));
    return status;
}

static void ClearViewReportSettings(_in_ UBYTE bov_idx)
{
    f_view_report_playback_data[bov_idx].state = NO_REPORT;
    f_view_report_playback_data[bov_idx].trigger_offset = 0;
    f_view_report_playback_data[bov_idx].request_id = INVALID_DR_REQUEST_ID;
    f_view_report_playback_data[bov_idx].view_report.report_status = HEP_VIEW_REPORT_STATUS_INVALID;
    f_view_report_playback_data[bov_idx].view_report.prog_id = INVALID_PROGRAM_ID;
    f_view_report_playback_data[bov_idx].view_report.offer_id = INVALID_OFFER_ID;
    f_view_report_playback_data[bov_idx].view_report.padding_bytes= 0x0;
    ClearCatalogReadTimer(bov_idx);
    EPGE_DBG(("ClearViewReportSettings"));
}

static XSTATUS SetTriggerOffset(_in_ XCONNECTION play_xconn, _in_ ULONG offset)
{
    XSTATUS xstatus = XSTATUS_ERROR;

    EPGE_DBG(("SetTriggerOffset: Requesting notification for xcon = %lu,"\
            " offset = %d", play_xconn, offset));

    /* The offset that we are getting has to be divided by 1000 to convert it into seconds as
       XTV is expecting offset in seconds*/
    xstatus = XPVR_PlaySetTriggerOffset(play_xconn,
                      (offset/1000),
                      XPOSITION_OFFSET_START, BILL_ON_VIEW_TRIGGER_OFFSET_HANDLE,
                      XPVR_OFFSET_NOTIFYCATION_TYPE_ONCE);

    EPGE_DBG(("SetTriggerOffset: Return status = %d", xstatus));
    return xstatus;
}

static STATUS UpdateViewedReported(_in_ LOCATOR *xtv_locator,
    _in_ XTV_EVENT_REPORTED_VIEWED_INFO *view_report, _in_ UBYTE bov_idx)
{
    STATUS status = ERROR;

    EPGE_DBG(("UpdateViewedReported: report status = %d, offer_id = %d, bov_idx = %d",
               view_report->report_status, view_report->offer_id, bov_idx));

    if (xtv_locator != NULL)
    {
        if (ORIGIN_TYPE_LOCAL == xtv_locator->origin_type)
        {
            status = BILLONVIEW_SendViewReport(xtv_locator);
        }
        else if ((ORIGIN_TYPE_HOME_NETWORK == xtv_locator->origin_type) ||
            (ORIGIN_TYPE_REMOTE_NETWORK == xtv_locator->origin_type))
        {
#if (defined(FEATURE_PROXIMITY_SUPPORT) ||defined(FEATURE_MEDIA_EXTENDER)\
        ||defined(FEATURE_MR_DVR_CLIENT) ||defined(FEATURE_MR_DVR_SERVER) ||defined(FEATURE_MEDIA_GATEWAY_CLIENT))
            status = DLNA_UpdateObjectProperties(DLNA_PROPERRTY_TYPE_VIEWED_REPORTED,
                        xtv_locator->content_identifier, view_report);
#endif/*(defined(FEATURE_PROXIMITY_SUPPORT) ||defined(FEATURE_MEDIA_EXTENDER) ||defined(FEATURE_MR_DVR_CLIENT))*/
        }

        if (OK == status)
        {
            /* After sending the request, Engine sets a timer to read the catalog
                     property. In case of events with short duration since the view report
                     is sent after STOP_PLAY, no timer is set. */
            if (f_view_report_playback_data[bov_idx].state != REPORT_AFTER_PLAY_STOP)
            {
                status = SetCatalogReadTimer(xtv_locator->origin_type, bov_idx);
                EPGE_DBG(("UpdateViewedReported: SetCatalogReadTimer-> status:%d", status));
            }
        }
        else if (ERROR == status)
        {
            EPGE_ERROR_DBG(("UpdateViewedReported: Failed to send the view report! "));
            NotifyViewReportStatus(VIEW_REPORT_STATUS_FAILURE, HEP_VIEW_REPORT_STATUS_SEND_ERROR);
        }
    }

    EPGE_DBG(("UpdateViewedReported: Return status = %d", status));
    return status;
}
static void AddEscapeCharacter(UBYTE *inputString,UBYTE *outputString,ULONG outputStringLenngth)
{
	ULONG outputStringLen = 0;

	while( (*inputString!='\0') && (outputStringLen < outputStringLenngth))
	{
		switch(*inputString){
			case '&':
				*outputString='\0';
				strcat(outputString,"&amp;");
				outputString=outputString+5;
				outputStringLen=outputStringLen+5;
				break;
				
			case '`':
				*outputString='\0';
				strcat(outputString,"&apos;");
				outputString=outputString+6;
				outputStringLen=outputStringLen+6;
				break;
				
			case '"':
				*outputString='\0';
				strcat(outputString,"&quot;");
				outputString=outputString+6;
				outputStringLen=outputStringLen+6;
				break;
				
			case '>':
				*outputString='\0';
				strcat(outputString,"&gt;");
				outputString=outputString+4;
				outputStringLen=outputStringLen+4;
				break;
				
			case '<':
				*outputString='\0';
				strcat(outputString,"&lt;");
				outputString=outputString+4;
				outputStringLen=outputStringLen+4;
				break;
				
			default:
				*outputString=*inputString;
				*outputString++;
				outputStringLen++;
				break;
		}
		*inputString++;
	}
	*outputString='\0';

}

static STATUS GetHepEventTitleFromLocator(_in_ LOCATOR *xtv_locator, _out_ UBYTE **hep_event_utf8_str)
{
    XSTATUS xstatus = XSTATUS_ERROR;
    STATUS status = ERROR;
    UBYTE hep_event_name[MAX_EVENT_NAME_LENGTH] = {0};
    UBYTE hep_event_name_NSC[MAX_EVENT_NAME_LENGTH_NSC] = {0};
    XUSHORT hep_event_name_len = MAX_EVENT_NAME_LENGTH;
    ULONG utf8_str_len = 0;

    xstatus = ENGAPIXtvEimGetXTVEventName(xtv_locator, XTRUE,hep_event_name, &hep_event_name_len);
    if (XSTATUS_OK == xstatus)
    {
        AddEscapeCharacter(hep_event_name,hep_event_name_NSC,MAX_EVENT_NAME_LENGTH_NSC);
        status = ENGAPICmcUtilGetUtf8StringFromDvbString((UBYTE*)hep_event_name_NSC, hep_event_utf8_str, &utf8_str_len);
        EPGE_DBG(("GetHepEventTitleFromLocator: ENGAPICmcUtilGetUtf8StringFromDvbString"\
                    " returned status = %d, UTF-8 Event title = %s.", status, hep_event_utf8_str));
    }

    return status;
}

static STATUS GetPurchaseMetaData(_in_ LOCATOR *xtv_locator, _out_ PURCHASE_METADATA_INFO *metadata)
{
    STATUS status = ERROR;
    PURCHASE_METADATA_TYPE_VALUE *type_value = NULL;
    UBYTE *hep_event_utf8_str = NULL;

    /* Current requriment to set only assetTitle, in future if more meta data needs add
       client macro read number of metadata's and medata types */
    metadata->number_of_params = NUMBER_OF_METATADATA_PARAMS;
    type_value = (PURCHASE_METADATA_TYPE_VALUE *)APIMalloc(sizeof(PURCHASE_METADATA_TYPE_VALUE));
    if (NULL != type_value)
    {
        status = GetHepEventTitleFromLocator(xtv_locator, &hep_event_utf8_str);
        if (OK == status)
        {
            type_value->metadata_type = CASM_PURCHASE_METADATA_TYPE_ASSET_TITLE;
            type_value->value = hep_event_utf8_str;
            metadata->meta_data_value = type_value;
        }
        else
        {
            if (NULL != hep_event_utf8_str)
            {
                APIFree(hep_event_utf8_str);
                hep_event_utf8_str = NULL;
            }
            if (NULL != type_value)
            {
                APIFree(type_value);
                type_value = NULL;
            }
        }
    }
    else
    {
        EPGE_ERROR_DBG(("GetPurchaseMetaData: Failed to allocate memory!!!"));
    }

    EPGE_DBG(("GetPurchaseMetaData: status = %d",status));

    return status;
}

static STATUS SendReport(_in_ LOCATOR *xtv_locator, _in_ ULONG offer_id)
{
    STATUS status = OK;
    CASM_PURCHASE_VIEWED_INFO inViewReport = {0};
    CASM_PURCHASE_VIEW_REPORT_PARAM *req_param = NULL;
    ULONG device_id = 0;
    CASM_REQUEST_TAG request_tag = CASM_INVALID_REQUEST_TAG;
    UBYTE *hep_event_utf8_str = NULL;
    UBYTE *tag_value = (UBYTE*)TAG_HEP_ASSET_TITLE;
    CASM_API_VIEWED_REPORT_RESPONSE_LISTENER call_back_fn = NULL;
    HEP_METADATA_TAG_VALUE meta_data = {0};
    CASM_VIEWED_REPORT_REQ_PARAM_TYPE report_params[CASM_VIEWED_REPORT_REQ_PARAM_TYPE_LAST - 1] = {CASM_VIEWED_REPORT_REQ_PARAM_TYPE_INVALID};
    ULONG number_of_params = CASM_VIEWED_REPORT_REQ_PARAM_TYPE_LAST - 1;
    ULONG loop_count = 0;
    PURCHASE_METADATA_INFO hep_metadata = {0};
#ifdef FEATURE_ENABLE_HEP_SUPPORT
    USHORT cache_index = 0;
#endif  /* FEATURE_ENABLE_HEP_SUPPORT */

    EPGE_DBG(("ENTRY: SendReport"));

#ifdef FEATURE_ENABLE_HEP_SUPPORT
    inViewReport.purchase_type = CASM_PURCHASE_TYPE_HEP_PURCHASE;
#else
    /*This case TBD for CASM_PURCHASE_TYPE_SMART_CARD case if required */
    inViewReport.purchase_type = CASM_PURCHASE_TYPE_CA_HEP_PURCHASE;
#endif/*FEATURE_ENABLE_HEP_SUPPORT*/
    status = CLIENT_GetHepViewedReportParamList(&number_of_params, report_params);
    if (OK == status)
    {
        inViewReport.number_of_params = number_of_params;
        req_param = (CASM_PURCHASE_VIEW_REPORT_PARAM *) APIMalloc(number_of_params * sizeof(CASM_PURCHASE_VIEW_REPORT_PARAM));

        if (NULL != req_param)
        {
            inViewReport.param = &req_param[0];
            for (loop_count = 0; (loop_count < number_of_params) && (ERROR != status); loop_count++,req_param++)
            {
                switch(report_params[loop_count])
                {
                    case CASM_VIEWED_REPORT_REQ_PARAM_TYPE_DEVICE_INFO:
                        status = PURCHASE_GetDeviceID(&device_id);
                        EPGE_DBG(("SendReport: device_id = 0x%x",device_id));
                        if (ERROR != status)
                        {
                            req_param->param_type = CASM_VIEWED_REPORT_REQ_PARAM_TYPE_DEVICE_INFO;
                            req_param->data.device_info = device_id;
                        }
                        break;

                    case CASM_VIEWED_REPORT_REQ_PARAM_TYPE_OFFER_ID:
                        req_param->param_type = CASM_VIEWED_REPORT_REQ_PARAM_TYPE_OFFER_ID;
                        req_param->data.offer_id = offer_id;
                        break;

                    case CASM_VIEWED_REPORT_REQ_PARAM_TYPE_PURCHASE_METADATA:
                        req_param->param_type = CASM_VIEWED_REPORT_REQ_PARAM_TYPE_PURCHASE_METADATA;
                        status = GetPurchaseMetaData(xtv_locator, &hep_metadata);
                        if (OK == status)
                        {
                            req_param->data.meta_data = hep_metadata;
                        }
                        break;

                    case CASM_VIEWED_REPORT_REQ_PARAM_TYPE_VIEW_REPORT_META_INFO:
                        status = GetHepEventTitleFromLocator(xtv_locator, &hep_event_utf8_str);
                        if (OK == status)
                        {
                            req_param->param_type = CASM_VIEWED_REPORT_REQ_PARAM_TYPE_VIEW_REPORT_META_INFO;
                            req_param->data.content_details.number_of_params = 1;
                            req_param->data.content_details.params_data.tag = (UBYTE*)tag_value;
                            req_param->data.content_details.params_data.value = (UBYTE*)hep_event_utf8_str;
                        }
                        break;
                    default:
                        status = ERROR;
                        break;
                }
            }

            if (CASM_PURCHASE_TYPE_HEP_PURCHASE == inViewReport.purchase_type)
            {
                call_back_fn = AppViewReportResponseCB;
            }
            else
            {
                call_back_fn = NULL;
            }
        }
        else
        {
            status = ERROR;
            EPGE_ERROR_DBG(("SendReport: Failed to allocate memory!!!"));
        }
    }

    if (status == OK )
    {
#ifdef FEATURE_ENABLE_HEP_SUPPORT
        status = APICasmSetContentViewStatus(&inViewReport,call_back_fn,&request_tag);
#else
        meta_data.tag = tag_value;
        meta_data.value = hep_event_utf8_str;
        status = APICASetContentViewStatus(offer_id, 1, &meta_data);
#endif/*FEATURE_ENABLE_HEP_SUPPORT*/

        if (status != GCA_OK )
        {
            EPGE_DBG(("SendReport: APICasmSetContentViewStatus Failed : status = %d", status));
        }
        else
        {
            EPGE_DBG(("SendReport: APICasmSetContentViewStatus Success : status = %d", status));
#ifdef FEATURE_ENABLE_HEP_SUPPORT
            for (cache_index = 0; cache_index < MAX_SUPPORTED_REQ_CACHE_SIZE; cache_index++)
            {
                if (f_view_report_cache[cache_index].view_report.offer_id == offer_id)
                {
                    f_view_report_cache[cache_index].request_tag = request_tag;
                    EPGE_DBG (( "SendReport : APICasmSetContentViewStatus offer_id[%u] request_tag[%lu] cache_index[%u]", \
                        offer_id, request_tag, cache_index ));
                    break;
                }
            }
#endif  /* FEATURE_ENABLE_HEP_SUPPORT */

        }
    }

    /* Free the UTF-8 string memory that was allocated within ENGAPICmcUtilGetUtf8StringFromDvbString(). */
    if ( NULL != hep_event_utf8_str )
        APIFree(hep_event_utf8_str);

    if (NULL != hep_metadata.meta_data_value)
    {
        if (NULL != hep_metadata.meta_data_value->value)
        {
            APIFree(hep_metadata.meta_data_value->value);
            hep_metadata.meta_data_value->value = NULL;
        }
        APIFree(hep_metadata.meta_data_value);
        hep_metadata.meta_data_value = NULL;
    }
    EPGE_DBG(("Exit: SendReport"));

    return status;
}


static GCA_STATUS AppViewReportResponseCB(_in_ CASM_REQUEST_TAG request_tag,
                                      _in_ CASM_USER_TAG user_tag, _in_ CASM_VIEW_REPORT_RESPONSE *response)
{
    STATUS                      status                      = ERROR;
    VIEW_REPORT_STATUS_DESC     view_report_desc_payload    = {0};
#ifdef FEATURE_ENABLE_HEP_SUPPORT
    USHORT                      cache_index                 = 0;
#endif  /* FEATURE_ENABLE_HEP_SUPPORT */

    EPGE_DBG(("AppViewReportResponseCB Entry response payload ptr = %p request_tag=%lu", response, request_tag));

    if((NULL != response) && (response->param_type == CASM_VIEW_REPORT_RESP_PARAM_TYPE_HEP))
    {
#ifdef FEATURE_ENABLE_HEP_SUPPORT
        /* Added the below handling for backward compatability:
         * Viewed report response with empty payload case
         */
        if ( 0 == response->data.hep.msg_info.offer_id )
        {
            /* As the offer_id from HEP server is invalid, as a intermident fix, overriding the offer_id using other mechanism */
            for (cache_index = 0; cache_index < MAX_SUPPORTED_REQ_CACHE_SIZE; cache_index++)
            {
                if (f_view_report_cache[cache_index].request_tag == request_tag)
                {
                    response->data.hep.msg_info.offer_id = f_view_report_cache[cache_index].view_report.offer_id;
                    EPGE_DBG(( "AppViewReportResponseCB : offer_id[%u] request_tag[%lu] cache_index[%u]\n", \
                        response->data.hep.msg_info.offer_id, request_tag, cache_index ));
                    break;
                }
            }
        }
#endif  /* FEATURE_ENABLE_HEP_SUPPORT */

        view_report_desc_payload.offer_id = response->data.hep.msg_info.offer_id;
        view_report_desc_payload.view_report_update_status = response->data.hep.msg_info.view_report_update_status;
        view_report_desc_payload.view_report_error_code = response->data.hep.msg_info.view_report_error_code;
        view_report_desc_payload.expiration_date = response->data.hep.msg_info.expiration_date;

        EPGE_DBG(("AppViewReportResponseCB: view_report_update_status = %u view_report_error_code = %u",\
            view_report_desc_payload.view_report_update_status, view_report_desc_payload.view_report_error_code));

        status = APISendSelfEvent (EV_CA_VIEW_REPORT_COMPLETED, &view_report_desc_payload, ((UBYTE)sizeof(VIEW_REPORT_STATUS_DESC)));
    }
    EPGE_DBG(("AppViewReportResponseCB:Exit APISendSelfEvent status = %u", status));

    return(status);
}

static STATUS GetBOVIndexFromContextID(_in_ CONTEXT_ID context_id, _out_ UBYTE *bov_idx)
{
    STATUS status = ERROR;
    USHORT state_idx = 0;

    EPGE_DBG(("GetBOVIndexFromContextID: context_id = %d", context_id));

    for (state_idx = 0; state_idx < EPGE_MAX_NUMBER_OF_CONTEXTS; state_idx++)
    {
        if ( f_view_report_playback_data[state_idx].context_id ==  context_id)
        {
            *bov_idx = state_idx;
            status = OK;
            break;
        }
    }

    EPGE_DBG(("GetBOVIndexFromContextID: Return status = %d \
                  bov_idx = %d context_id:%d", status, *bov_idx, context_id));
    return status;
}

static STATUS GetBOVIndexFromDRRequestID(_in_ DR_REQUEST_ID request_id, _out_ UBYTE *bov_idx)
{
    STATUS status = ERROR;
    USHORT state_idx = 0;

    EPGE_DBG(("GetBOVIndexFromDRRequestID: request_id = %d", request_id));

    for (state_idx = 0; state_idx < EPGE_MAX_NUMBER_OF_CONTEXTS; state_idx++)
    {
        if ( f_view_report_playback_data[state_idx].request_id ==  request_id)
        {
            *bov_idx = state_idx;
            status = OK;
            break;
        }
    }

    EPGE_DBG(("GetBOVIndexFromDRRequestID: status = %d, request_id = %d, context_id =%d, *bov_idx = %d",
        status, request_id, f_view_report_playback_data[state_idx].context_id, *bov_idx));
    return status;
}

static void NotifyViewReportStatus(_in_ VIEW_REPORT_STATUS view_report_status,
    _in_ HEP_VIEW_REPORT_STATUS report_status)
{
    USHORT reason_code = VIEWING_STATUS_UPDATED;

    EPGE_DBG(("NotifyViewReportStatus: view_report_status = %d, report_status = %d",
            view_report_status, report_status));

    if (NotifyViewReportEventHandler != NULL)
    {
        MapViewReportReasoncode(report_status, &reason_code);
        EPGE_DBG(("NotifyViewReportStatus: Notifying EPG with status = %d, reason code = %d",
            view_report_status, reason_code));
        NotifyViewReportEventHandler(view_report_status, reason_code);
    }
    else
    {
        EPGE_DBG(("NotifyViewReportStatus : No registered handler available!"));
    }
}

static STATUS SetCatalogReadTimer(_in_ CONTENT_ORIGIN_TYPE origin_type,
    _in_ UBYTE bov_idx)
{
    STATUS status = ERROR;
    ULONG timer_delay = 0;

    status = CLIENT_GetTimerDelayForReadingCatalogProperty(&timer_delay);
    EPGE_DBG(("SetCatalogReadTimer: Timer delay = %u", timer_delay));

    if (OK == status)
    {
        switch (origin_type)
        {
            case ORIGIN_TYPE_LOCAL:
                status = TIMERUTIL_StartTimer(&f_view_report_playback_data[bov_idx].ctlg_read_timer_id,
                                                timer_delay, (TIMER_CALLBACK)HandleLocalPlaybackTimeout,
                                                (TAG)(ULONG)f_view_report_playback_data[bov_idx].context_id);
                break;

            case ORIGIN_TYPE_REMOTE_NETWORK:
            case ORIGIN_TYPE_HOME_NETWORK:
#ifdef FEATURE_MR_DVR_CLIENT
                status = TIMERUTIL_StartTimer(&f_view_report_playback_data[bov_idx].ctlg_read_timer_id,
                                                timer_delay, (TIMER_CALLBACK)HandleRemotePlaybackTimeout,
                                                (TAG)(ULONG)f_view_report_playback_data[bov_idx].context_id);
#else
                status = ERROR;
#endif /* FEATURE_MR_DVR_CLIENT */
                break;

            case ORIGIN_TYPE_UNDEF:
            case ORIGIN_TYPE_LAST_VALUE:
                EPGE_ERROR_DBG(("SetCatalogReadTimer: Invalid origin type!"));
                status = ERROR;
                break;
        }
    }

    EPGE_DBG(("SetCatalogReadTimer: Return status = %d", status));
    return status;
}

static STATUS ClearCatalogReadTimer(_in_ UBYTE bov_idx)
{
    STATUS status = OK;

    if (f_view_report_playback_data[bov_idx].ctlg_read_timer_id != INVALID_TIMER_ID)
    {
        status = TIMERUTIL_StopTimer(f_view_report_playback_data[bov_idx].ctlg_read_timer_id);
        f_view_report_playback_data[bov_idx].ctlg_read_timer_id = INVALID_TIMER_ID;
    }

    EPGE_DBG(("ClearCatalogReadTimer: bov_idx:%d Return status = %d", bov_idx, status));

    return status;
}

static STATUS GetFreeViewReportCacheIndex(USHORT *free_slot)
{
    STATUS status = ERROR;
    USHORT cache_index = 0;

    for (cache_index = 0; cache_index < MAX_SUPPORTED_REQ_CACHE_SIZE; cache_index++)
    {
        /* Find an empty slot. */
        if (FALSE == f_view_report_cache[cache_index].is_used)
        {
            *free_slot = cache_index;
            status = OK;
            break;
        }
    }
    EPGE_DBG(("GetFreeViewReportCacheIndex(): free_slot = %d, status = %d", *free_slot, status));
    return status;
}

/* After the specified timeout, read the catalog property for VIEWED_REPORTED.
    If the value is NOT_REPORTED, retry one more time.
    If the value is still not changed, report error! */
static STATUS HandleLocalPlaybackTimeout(TAG user_data)
{
    STATUS status   = ERROR;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR xtv_locator = {0};
    XTV_EVENT_REPORTED_VIEWED_INFO reported_viewed = {0};
    UBYTE bov_idx = 0;

    EPGE_DBG(("HandleLocalPlaybackTimeout: user_data = %u", (ULONG)user_data));
    status = GetBOVIndexFromContextID((ULONG)user_data, &bov_idx);
    if (OK == status)
    {
        EPGE_DBG(("HandleLocalPlaybackTimeout: bov_idx = %d", bov_idx));
        /* Get the xtv locator. */
        ENGAPIStreamStateGetCurrentDecoderLocatorEx((ULONG)user_data, &xtv_locator);
        if (LOCATOR_TYPE_XTV_EVENT == xtv_locator.loc_type)
        {
            xstatus = XTVEIM_GetXTVEventReportedViewedProperty(&xtv_locator,
                                                          &reported_viewed);

            if (XSTATUS_OK == xstatus)
            {
                EPGE_DBG(("HandleLocalPlaybackTimeout: Check REPORTED_VIEWED property."));
                status = CheckViewedReported(&xtv_locator, &reported_viewed, bov_idx);
            }
            else
            {
                EPGE_ERROR_DBG(("HandleLocalPlaybackTimeout: Failed to read the catalog property!"));
                NotifyViewReportStatus(VIEW_REPORT_STATUS_FAILURE, HEP_VIEW_REPORT_STATUS_DATA_FETCH_ERROR);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("HandleLocalPlaybackTimeout: Not an XTV event!"));
        }
    }
    else
    {
        /* Notify error */
    }
    EPGE_DBG(("HandleLocalPlaybackTimeout: Return status = %d", status));
    return status;
}


#ifdef FEATURE_MR_DVR_CLIENT
static STATUS HandleRemotePlaybackTimeout(TAG user_data)
{
    STATUS status   = ERROR;
    LOCATOR xtv_locator = {0};
    UBYTE bov_idx = 0;

    EPGE_DBG(("HandleRemotePlaybackTimeout: user_data = %d", user_data));
    status = GetBOVIndexFromContextID((ULONG)user_data, &bov_idx);

    if (OK == status)
    {
        EPGE_DBG(("HandleRemotePlaybackTimeout: bov_idx = %d", bov_idx));

        /* Get the current decoder locator. */
        ENGAPIStreamStateGetCurrentDecoderLocatorEx((ULONG)user_data, &xtv_locator);
        if (LOCATOR_TYPE_XTV_EVENT == xtv_locator.loc_type)
        {
            status = CreateDRRequestForViewReportData(&xtv_locator, bov_idx);

            if (OK == status)
            {
                EPGE_DBG(("HandleRemotePlaybackTimeout: MDM request is sent."));
            }
            else
            {
                EPGE_ERROR_DBG(("HandleRemotePlaybackTimeout: Failed to send MDM request!"));
                NotifyViewReportStatus(VIEW_REPORT_STATUS_FAILURE, HEP_VIEW_REPORT_STATUS_DATA_FETCH_ERROR);
            }
        }
        else
        {
            EPGE_ERROR_DBG(("HandleRemotePlaybackTimeout: Not an XTV event!"));
        }
    }

    EPGE_DBG(("HandleRemotePlaybackTimeout: Return status = %d", status));
    return status;
}

static STATUS CreateDRRequestForViewReportData(_in_ LOCATOR *locator, _in_ UBYTE bov_idx)
{
    STATUS status = ERROR;
    DR_REQUEST request = {0};
    DR_FILTER dr_filter = {0};

    EPGE_DBG(("CreateDRRequestForViewReportData: bov_idx = %d", bov_idx));
    if ((LOCATOR_TYPE_XTV_EVENT == locator->loc_type) && (ORIGIN_TYPE_HOME_NETWORK == locator->origin_type))
    {
        request.num_filters = 1;
        request.sub_req_type = DR_SUB_REQ_TYPE_NONE;
        dr_filter.filter_type = DR_FILTER_TYPE_LOCATOR;
        dr_filter.filter_data = (void *)locator;
        status = OK;
    }

    if (OK == status)
    {
        request.request_type = DR_REQ_TYPE_VIEW_REPORT_DATA;
        request.filter_array = &dr_filter;

        /* create DR Request for playback data */
        status = DATARETRIEVER_RequestData( &request,
                                            0,
                                            BILLONVIEW_MetadataResponseHandler,
                                            &f_view_report_playback_data[bov_idx].request_id );
    }

    EPGE_DBG(("CreateDRRequestForViewReportData: Return status = %d", status));
    return status;
}

static void BILLONVIEW_MetadataResponseHandler(_in_ DR_RESPONSE *response)
{
    STATUS status = ERROR;
    DR_DATA dr_data = {{{{0}}}};
    LOCATOR loc = {0};
    UBYTE bov_idx = 0;

    EPGE_DBG(("BILLONVIEW_MetadataResponseHandler: DR RequestId [%d] DR request type[%d] "\
        "response status [%d] ", response->request_id, response->request_type,
        response->response_status));

    if ((response->request_id != INVALID_DR_REQUEST_ID) &&
        (DR_RESPONSE_STATUS_SUCCESS == response->response_status))
    {
        status = GetBOVIndexFromDRRequestID(response->request_id, &bov_idx);

        if (OK == status)
        {
            /* Get the current decoder locator. */
            ENGAPIStreamStateGetCurrentDecoderLocatorEx(
                    f_view_report_playback_data[bov_idx].context_id, &loc);

            if (DATARETRIEVER_FetchData(f_view_report_playback_data[bov_idx].request_id,
                                        &dr_data) == OK)
            {
                CheckViewedReported(&loc, &dr_data.view_report_data.report, bov_idx);
            }
        }
        else
        {
            EPGE_DBG(("BILLONVIEW_MetadataResponseHandler GetBOVIndexFromDRRequestID failed"));
        }
    }
    else
    {
        EPGE_DBG(("BILLONVIEW_MetadataResponseHandler request failed"));
    }
}
#endif /* FEATURE_MR_DVR_CLIENT */

static STATUS CheckViewedReported(_in_ LOCATOR *xtv_locator,
    _in_ XTV_EVENT_REPORTED_VIEWED_INFO *reported_viewed, _in_ UBYTE bov_idx)
{
    STATUS status = ERROR;
    VIEW_REPORT_STATUS view_report_status = VIEW_REPORT_STATUS_FAILURE;
    static USHORT retry_count  = MAX_CATALOG_READ_RETRIES;

    EPGE_DBG(("CheckViewedReported: reported_viewed = %d, bov_idx = %d",
                reported_viewed->report_status, bov_idx));

    /* If the server returns SYSTEM_BUSY or TIMEOUT erros,
                there's no need to set the timer & retry.  Notify error.
                Playback should be stopped immediately.*/
    switch(reported_viewed->report_status)
    {
        case HEP_VIEW_REPORT_STATUS_REPORTED:
        case HEP_VIEW_REPORT_STATUS_ALREADY_REPORTED:
            /* Asset has been reported as viewed. Only for assets whose playback
                        position is greater than the trigger offset, notify success to dismiss popup.
                        Start AV decoding. */
            EPGE_DBG(("Asset is reported as viewed."));
            if (REPORT_AFTER_AV_BLOCK == f_view_report_playback_data[bov_idx].state)
            {
                status = BILLONVIEW_HideAVComponentHandler(
                                   BILL_ON_VIEW_EVENT_VIEW_REPORTED,
                                   f_view_report_playback_data[bov_idx].context_id);
                view_report_status = VIEW_REPORT_STATUS_SUCCESS;
                NotifyViewReportStatus(view_report_status, reported_viewed->report_status);
                EPGE_DBG(("Restart AV decoding & notify EPG with SUCCESS. status:%d", status));
            }
            else
            {
                status = OK;
            }
            break;

        case HEP_VIEW_REPORT_STATUS_SYSTEM_BUSY:
        case HEP_VIEW_REPORT_STATUS_TIMEOUT:
        case HEP_VIEW_REPORT_STATUS_COMMUNICATION_ERROR:
        /* The next 2 errors are checked as they could have
                been stored in the catalog earlier & not changed. */
        case HEP_VIEW_REPORT_STATUS_NOT_REPORTED:
        case HEP_VIEW_REPORT_STATUS_SEND_ERROR:
            EPGE_DBG(("CheckViewedReported: Asset is not yet reported."));
            if (retry_count > 0)
            {
                EPGE_DBG(("CheckViewedReported: Retry reading the catalog property."));
                status = SetCatalogReadTimer(xtv_locator->origin_type, bov_idx);
                retry_count--;
            }
            else
            {
                /* Maximum of 2 retries is complete. Notify Error ! */
                EPGE_DBG(("CheckViewedReported: No more retries possible. Notify EPG with FAILURE"));
                NotifyViewReportStatus(view_report_status, reported_viewed->report_status);
            }
            break;

        case HEP_VIEW_REPORT_STATUS_INVALID_PACKET:
        case HEP_VIEW_REPORT_STATUS_REGISTRATION_ERROR:
        case HEP_VIEW_REPORT_STATUS_DOMAIN_NOT_AUTHORIZED:
        case HEP_VIEW_REPORT_STATUS_UNKNOWN_ERROR:
            EPGE_DBG(("CheckViewedReported: Notifying EPG for reported = %d",
                        reported_viewed->report_status));
            NotifyViewReportStatus(view_report_status, reported_viewed->report_status);
            break;

        default:
            EPGE_ERROR_DBG(("CheckViewedReported: reported = %d is not handled.",
                        reported_viewed->report_status));
            break;

    }

    EPGE_DBG(("CheckViewedReported: Return status = %x",status));
    return status;
}

static void MapViewReportReasoncode(_in_ HEP_VIEW_REPORT_STATUS view_report_error,
    _out_ USHORT *notify_status)
{
    switch(view_report_error)
    {
        case HEP_VIEW_REPORT_STATUS_REPORTED:
            *notify_status = VIEWING_STATUS_UPDATED;
            break;

        case HEP_VIEW_REPORT_STATUS_ALREADY_REPORTED:
            *notify_status = VIEWING_STATUS_ALREADY_UPDATED;
            break;

        case HEP_VIEW_REPORT_STATUS_SEND_ERROR:
            *notify_status = REASON_CODE_VIEW_REPORT_SEND_ERROR;
            break;

        case HEP_VIEW_REPORT_STATUS_DATA_FETCH_ERROR:
            *notify_status = REASON_CODE_VIEW_REPORT_DATA_FETCH_ERROR;
            break;

        case HEP_VIEW_REPORT_STATUS_NOT_REPORTED:
           *notify_status = REASON_CODE_VIEW_REPORT_NOT_REPORTED;
            break;

        case HEP_VIEW_REPORT_STATUS_COMMUNICATION_ERROR:
            *notify_status = VIEWING_STATUS_COMMUNICATION_ERROR;
            break;

        case HEP_VIEW_REPORT_STATUS_INVALID_PACKET:
            *notify_status = VIEWING_STATUS_INVALID_PACKET;
            break;

        case HEP_VIEW_REPORT_STATUS_REGISTRATION_ERROR:
            *notify_status = VIEWING_STATUS_REGISTRATION_PROBLEM;
            break;

        case HEP_VIEW_REPORT_STATUS_DOMAIN_NOT_AUTHORIZED:
            *notify_status = VIEWING_STATUS_ACCOUNT_NOT_IN_SERVICE;
            break;

        case HEP_VIEW_REPORT_STATUS_SYSTEM_BUSY:
            *notify_status = VIEWING_STATUS_SYSTEM_BUSY;
            break;

        case HEP_VIEW_REPORT_STATUS_TIMEOUT:
            *notify_status = VIEWING_STATUS_TIMEOUT;
            break;

        case HEP_VIEW_REPORT_STATUS_UNKNOWN_ERROR:
            *notify_status = VIEWING_STATUS_UNKOWN_ERROR;
            break;

        default:
            EPGE_ERROR_DBG(("MapViewReportReasoncode: Invalid report reason code[%d]!", view_report_error));
            break;
    }

    EPGE_DBG(("MapViewReportReasoncode: notify_status = %d", *notify_status));
}

void MapCASMErrorCodes(_in_ HEP_COMPLETED_REASON casm_reason_code,
        _out_ HEP_VIEW_REPORT_STATUS *engine_reason_code)
{
    switch(casm_reason_code)
    {
        case VIEWING_STATUS_UPDATED:
            *engine_reason_code = HEP_VIEW_REPORT_STATUS_REPORTED;
            break;

        case VIEWING_STATUS_ALREADY_UPDATED:
            *engine_reason_code = HEP_VIEW_REPORT_STATUS_ALREADY_REPORTED;
            break;

        case VIEWING_STATUS_COMMUNICATION_ERROR:
            *engine_reason_code = HEP_VIEW_REPORT_STATUS_COMMUNICATION_ERROR;
            break;

        case VIEWING_STATUS_INVALID_PACKET:
            *engine_reason_code = HEP_VIEW_REPORT_STATUS_INVALID_PACKET;
            break;

        case VIEWING_STATUS_REGISTRATION_PROBLEM:
            *engine_reason_code = HEP_VIEW_REPORT_STATUS_REGISTRATION_ERROR;
            break;

        case VIEWING_STATUS_ACCOUNT_NOT_IN_SERVICE:
            *engine_reason_code = HEP_VIEW_REPORT_STATUS_DOMAIN_NOT_AUTHORIZED;
             break;

        case VIEWING_STATUS_SYSTEM_BUSY:
            *engine_reason_code = HEP_VIEW_REPORT_STATUS_SYSTEM_BUSY;
             break;

        case VIEWING_STATUS_TIMEOUT:
            *engine_reason_code = HEP_VIEW_REPORT_STATUS_TIMEOUT;
             break;

        case VIEWING_STATUS_CONTENT_ALREADY_EXPIRED:
            *engine_reason_code = HEP_VIEW_REPORT_STATUS_CONTENT_ALREADY_EXPIRED;
             break;

        case VIEWING_STATUS_UNKOWN_ERROR:
            *engine_reason_code = HEP_VIEW_REPORT_STATUS_UNKNOWN_ERROR;
            break;

        default:
            EPGE_ERROR_DBG(("MapCASMErrorCodes: Invalid report reason code[%d]!",
                    casm_reason_code));
            *engine_reason_code = HEP_VIEW_REPORT_STATUS_UNKNOWN_ERROR;
            break;

    }
    EPGE_DBG(("MapCASMErrorCodes: engine_reason_code = %d", *engine_reason_code));
}

#endif /* FEATURE_HEP_BILL_ON_VIEW */
