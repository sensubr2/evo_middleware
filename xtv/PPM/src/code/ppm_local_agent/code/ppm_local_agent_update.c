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
 *  File Name           : ppm_local_agent_update.c
 *  Author              : ShrinivasK
 *  Originated          :
 *
 *  Description         : PPS Local Agent planner item UPDATE implementation
 *
 ******************************************************************************/

#include <stdint.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xpush_types.h"
#include "xsignup.h"

/* cmcf includes */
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
#include "lpsapi_signup.h"

/* CEB_H */
#ifdef ENABLE_RCE_SUPPORT
#include "ceb_api.h"
#endif

/* PPM Internal includes */
#include "ppm_internal.h"
#include "ppm_util.h"
#include "ppm_mem.h"
#include "ppm_local_agent.h"
#include "ppm_local_agent_booking.h"
#include "ppm_local_agent_update.h"
#include "ppm_local_agent_param_map.h"
#include "ppm_local_agent_msp.h"
#include "ppm_log.h"

/*----------------------------- M A C R O -----------------------------------*/
#ifdef ENABLE_RCE_SUPPORT
#define COPY_PPM_STRING_TO_CEB_STRING(ppm_string, ceb_string)                \
        if ((ppm_string.string_len > 0) &&                                   \
            (ppm_string.pString != NULL))                                    \
        {                                                                    \
            ceb_string.p_data = ppm_string.pString;                          \
            ceb_string.length = ppm_string.string_len;                       \
        }
#endif

/*-----------------------------S T A T I C-----------------------------------*/
static PPM_INT_STATUS PPM_LocalAgent_ChangeBookingStrategy(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info);

static PPM_INT_STATUS PPM_LocalAgent_UpdateKeepFlag(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params);

static PPM_INT_STATUS PPM_LocalAgent_UpdateViewPosition(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params);

static PPM_INT_STATUS PPM_LocalAgent_UpdateAutoTuneOption(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params);

static PPM_INT_STATUS PPM_LocalAgent_UpdateReminderAcceptedFlag(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params);

#if (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO)
static PPM_INT_STATUS PPM_LocalAgent_UpdateQueuePos(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params);
#endif

static PPM_INT_STATUS PPM_LocalAgent_UpdateCollectionTitle(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params);

static PPM_INT_STATUS PPM_LocalAgent_UpdateMaxEvents(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params);

static PPM_INT_STATUS PPM_LocalAgent_UpdateBookmark(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_RESPONSE_EXTRA_INFO *extra_info);

static PPM_INT_STATUS PPM_LocalAgent_MergeEventToSeries(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                XSIGNUP_ID                      *signup_id);

static PPM_INT_STATUS PPM_LocalAgent_UnlinkEventFromSeries(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params);

static PPM_INT_STATUS PPM_LocalAgent_UpdatePurchaseInfo(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params);

static PPM_INT_STATUS PPM_LocalAgent_UpdatePurchaseAuxiliaryData(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params);

static PPM_INT_STATUS PPM_LocalAgent_ConvertXPushToPDLEvent(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                UBYTE                          *content_identifier);

static PPM_INT_STATUS PPM_LocalAgent_ReviewBufferToRecord(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params);

static void CreateLocatorFromIPEventInfo(
                                PPM_API_IP_EVENT_INFO          *ip_event_info,
                                LOCATOR                        *loc);


/******************************************************************************
*  Function Name : PPM_LocalAgent_UpdateBookingProp
******************************************************************************/
/*!
*  \brief         Update booking properties or booking type of already booked
*                 events or group events.
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params_arr   - PPM internal structure array containing
*                                    params for update request.
*  \param[in]     request_count    - count of request int_params_arr items
*  \param[out]    extra_info       - Extra info that is neded to be returned as
*                                    part of response.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_LocalAgent_UpdateBookingProp(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                uint32_t                        request_count,
                                PPM_INT_PARAMS_ARR             *int_params_arr,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_UPDATE_MASK update_mask = PPM_UPDATE_MASK_NONE;
    uint32_t l_indx = 0;
    uint32_t req_indx = 0;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_UpdateBookingProp"));
    PPM_LOG_FN_ENTRY();

    if (NULL == extra_info)
    {
        return PPM_INT_STATUS_INVALID_PARAMETER;
    }

    while (req_indx < request_count)
    {
        /* Get all update operations of the request as mask */
        int_status = PPM_UTIL_GetUpdateMask(int_params_arr[req_indx], &update_mask);

        /* Perfrom update operation one at a time */
        for (l_indx = PPM_UPDATE_MASK_BOOKING;
             ((l_indx < PPM_UPDATE_MASK_LAST_VALUE) && (PPM_INT_STATUS_OK == int_status));
             l_indx <<= 1)
        {
            if (!(update_mask & l_indx))
            {
                /* This mask is not set, so continue */
                continue;
            }

            switch (update_mask & l_indx)
            {
            case PPM_UPDATE_MASK_BOOKING:
                int_status |=
                    PPM_LocalAgent_ChangeBookingStrategy(request_handle,
                                                         int_params_arr[req_indx],
                                                         extra_info);
                break;
            case PPM_UPDATE_MASK_KEEP_FLAG:
            case PPM_UPDATE_MASK_LOCK_FLAG:
                int_status |=
                    PPM_LocalAgent_UpdateKeepFlag(request_handle,
                                                  int_params_arr[req_indx]);
                break;
            case PPM_UPDATE_MASK_LAST_VIEW_POS:
                int_status |=
                    PPM_LocalAgent_UpdateViewPosition(request_handle,
                                                      int_params_arr[req_indx]);
                break;
            case PPM_UPDATE_MASK_COLLECTION_TITLE:
                int_status |=
                    PPM_LocalAgent_UpdateCollectionTitle(request_handle,
                                                      int_params_arr[req_indx]);
                break;
            case PPM_UPDATE_MASK_MAX_EVENTS:
                int_status |=
                    PPM_LocalAgent_UpdateMaxEvents(request_handle,
                                                   int_params_arr[req_indx]);
                break;

            case PPM_UPDATE_MASK_PURCHASE_INFO:
                int_status |=
                    PPM_LocalAgent_UpdatePurchaseInfo(request_handle,
                                                   int_params_arr[req_indx]);
                break;

            case PPM_UPDATE_MASK_PURCHASE_AUX_DATA:
                int_status |=
                    PPM_LocalAgent_UpdatePurchaseAuxiliaryData(request_handle,
                                                        int_params_arr[req_indx]);
                break;

            case PPM_UPDATE_MASK_BOOKMARK_INFO:
                int_status |=
                    PPM_LocalAgent_UpdateBookmark(request_handle,
                                                   int_params_arr[req_indx],
                                                   extra_info);
                break;

            case PPM_UPDATE_MASK_AUTOTUNE_OPTION:
                int_status |=
                    PPM_LocalAgent_UpdateAutoTuneOption(request_handle,
                                                        int_params_arr[req_indx]);
                break;

            case PPM_UPDATE_MASK_REMINDER_ACCEPTED:
                int_status |=
                    PPM_LocalAgent_UpdateReminderAcceptedFlag(request_handle,
                                                              int_params_arr[req_indx]);
                break;

#if (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO)
            case PPM_UPDATE_QUEUE_POS_VALUE:
                int_status |=
                    PPM_LocalAgent_UpdateQueuePos(request_handle,
                                                  int_params_arr[req_indx]);
                break;
#endif

            default:
                PPM_LOG_ERROR(("UPDATE type [%x], is not supported for LOCAL",
                                (update_mask & l_indx)));
                int_status = PPM_INT_STATUS_NOT_OK;
                break;
            }
        }

        /* If there is a failure in any update don't continue   */
        /* Exit update operation with failure status            */
        if (PPM_INT_STATUS_OK != int_status)
        {
            break;
        }

        req_indx++;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_ChangeBookingStrategy
******************************************************************************/
/*!
*  \brief         Change booking strategy of already booked planner event.
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for booking strategy change.
*  \param[out]    extra_info       - Extra info, which contains content id after updation,
*                                    currently used for xpush to pdl event conversion
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_ChangeBookingStrategy(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_BOOKING_UPDATE_TYPE update_type = PPM_API_BOOKING_UPDATE_TYPE_START;
    UBYTE *content_identifier = NULL;
    LOCATOR rb_event_loc = {{0}};
    CU_GROUP_CONTENT_REF content_ref = {0};
    ULONG series_id = 0;
    XSIGNUP_ID signup_id = ILLEGAL_XSIGNUP_ID;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_ChangeBookingStrategy"));
    PPM_LOG_FN_ENTRY();

    int_status =
        LocalAgent_GetUpdateBookingStrategyChangeParams(int_params,
                                                        &update_type);

    if (PPM_INT_STATUS_OK == int_status)
    {
        switch (update_type)
        {
         case PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_SERIES:
            int_status = PPM_LocalAgent_MergeEventToSeries(request_handle, int_params,&signup_id);

#ifdef ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD
            if (XSTATUS_OK == LPS_API_XSignupGetGroupIdFromSignupId(signup_id, XTV_COLLECTION_TYPE_SERIES, &series_id))
            {
                content_ref.series_id = &series_id;
                content_ref.signup_id = &signup_id;

                content_identifier = (unsigned char *)PPM_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                if (NULL != content_identifier)
                {
                    CU_CreateContentIdentifier(CU_CONTENT_SOURCE_LOCAL,
                                               CU_CONTENT_TYPE_GROUP,
                                               &content_ref,
                                               content_identifier,
                                               MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                    extra_info->type = PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER;
                    extra_info->info.dest_identifier = content_identifier;
                }
            }
#endif /* ENABLE_SYNC_LOCAL_PLANNER_TO_CLOUD */

            break;
         case PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_RECORD:
#ifdef ENABLE_EMD_SUPPORT
#if defined(FEATURE_OPEN_APP_SUPPORT) || !defined(ENABLE_PPVR_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY)
        int_status = PPM_LA_MD_SetMetaDataParams(int_params);
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Unable to set metadata params"));
            break;
        }
#endif
#endif
            int_status =
                PPM_LocalAgent_AddEventBooking(request_handle, int_params,
                                               XTV_BOOKING_TYPE_SCHEDULE_RECORD,
                                               NULL);
            break;
         case PPM_API_BOOKING_UPDATE_TYPE_RECORD_TO_REMIND:
#ifdef ENABLE_EMD_SUPPORT
#if defined(FEATURE_OPEN_APP_SUPPORT) || !defined(ENABLE_PPVR_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY)
        int_status = PPM_LA_MD_SetMetaDataParams(int_params);
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Unable to set metadata params"));
            break;
        }
#endif
#endif
            int_status =
                PPM_LocalAgent_AddEventBooking(request_handle, int_params,
                                               XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND,
                                               NULL);
            break;
         case PPM_API_BOOKING_UPDATE_TYPE_REMIND_TO_SERIES:
#ifdef ENABLE_EMD_SUPPORT
#if defined(FEATURE_OPEN_APP_SUPPORT) || !defined(ENABLE_PPVR_SUPPORT) || defined(ENABLE_MEDIA_GATEWAY)
        int_status = PPM_LA_MD_SetMetaDataParams(int_params);
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("Unable to set metadata params"));
            break;
        }
#endif
#endif
            int_status =
                PPM_LocalAgent_AddSeriesBooking(request_handle, int_params,
                                                XTV_BOOKING_TYPE_SERIES,
                                                NULL);
            break;
         case PPM_API_BOOKING_UPDATE_TYPE_XPUSH_TO_PDL:
             /* Allocate memory for content identifier. */
             content_identifier = (unsigned char *)PPM_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
             if (NULL == content_identifier)
             {
                 PPM_LOG_ERROR(("Malloc failed for %d size!!!!", MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN));
                 int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
             }
             else
             {
                int_status =
                    PPM_LocalAgent_ConvertXPushToPDLEvent(request_handle, int_params,
                                                          content_identifier);
                if (PPM_INT_STATUS_OK == int_status)
                {
                    extra_info->type = PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER;
                    extra_info->info.dest_identifier = content_identifier;
                }
                else
                {
                    PPM_SAFE_FREE(content_identifier);
                }
             }
             break;
         case PPM_API_BOOKING_UPDATE_TYPE_SERIES_TO_RECORD:
             int_status =
                 PPM_LocalAgent_UnlinkEventFromSeries(request_handle, int_params);
             break;
        case PPM_API_BOOKING_UPDATE_TYPE_RB_TO_RECORD:
            int_status = LocalAgent_GetXTVLocatorFromContentIdentifierForSFRB(int_params->content_identifier, &rb_event_loc);
            if (PPM_INT_STATUS_OK != int_status)
            {
                PPM_LOG_ERROR((" LocalAgent_GetXTVLocatorFromContentIdentifierForSFRB failed "));
            }
            else
            {
                int_status = PPM_LocalAgent_ReviewBufferToRecord(request_handle, int_params);
                if (PPM_INT_STATUS_OK == int_status)
                {
                    content_identifier = (unsigned char *)PPM_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
                    if (NULL != content_identifier)
                    {
                        LPS_API_UTIL_GetContentIdentifierFromLocator(&rb_event_loc, content_identifier);
                        extra_info->type = PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER;
                        extra_info->info.dest_identifier = content_identifier;
                    }
                }
            }
            break;
         default:
             int_status = PPM_INT_STATUS_NOT_OK;
            break;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_ReviewBufferToRecord
******************************************************************************/
/*!
*  \brief         Record past event which is part of RB
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for upgarding series to booking.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_ReviewBufferToRecord(
    PPM_API_REQUEST_HANDLE          request_handle,
    PPM_INT_PARAMS                 *int_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    XTV_BOOKING_STATUS booking_state = 0;
    LOCATOR rb_event_loc = {{0}};
    LOCATOR xtv_booked_event_loc = {{0}};
    LOCATOR current_service_locator  = {{0}};
    DVB_SERVICE_INFO serv_info = {{0}};

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_ReviewBufferToRecord"));
    PPM_LOG_FN_ENTRY();

    do
    {
        /* Fetching XTV locator from content identifier */
        if (PPM_INT_STATUS_OK !=
            LocalAgent_GetXTVLocatorFromContentIdentifierForSFRB(
                int_params->content_identifier, &rb_event_loc))
        {
            PPM_LOG_ERROR((" LocalAgent_GetXTVLocatorFromContentIdentifier failed "));
            break;
        }

        /* Fetching Current service locator using Primary Context to get service info */
        if (OK !=
            LPSCONFIG_GetCurrentDecoderServiceLocator(
                LPSCONFIG_GetPrimaryContextId(),
                &current_service_locator))
        {
            PPM_LOG_ERROR((" LPSCONFIG_GetCurrentDecoderServiceLocator failed "));
            break;
        }

        /* Fetching service info from current service locator */
        if (OK !=
            LPSSERVICE_GetDVBServiceInfo(&current_service_locator, &serv_info))
        {
            PPM_LOG_ERROR((" LPSSERVICE_GetDVBServiceInfo failed \n"));
            break;
        }

        PPM_LOG_INFO(("LPSSERVICE_GetDVBServiceInfo : DVB SERVICE Info ch-num[%d] srv_type[%d] ",
                serv_info.pseudo_ch, serv_info.serv_type));

        /* As LPS_API_BookReviewBufferEvent expects locator type to be XTV */
        if (LOCATOR_TYPE_XTV_EVENT == rb_event_loc.loc_type)
        {
            int_status = PPM_INT_STATUS_OK;

            xstatus = LPS_API_BookReviewBufferEvent(&rb_event_loc,
                &serv_info, &xtv_booked_event_loc, &booking_state);

            if (XSTATUS_OK != xstatus)
            {
                int_status =
                    PPM_LA_MAP2_PPMRequestStatus(booking_state);
            }

        }
    } while(0);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_UnlinkEventFromSeries
******************************************************************************/
/*!
*  \brief         Downgrade already booked series event to record.
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for upgarding series to booking.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_UnlinkEventFromSeries(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params)

{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    LOCATOR xtv_locator = {0};

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_UnlinkEventFromSeries"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != int_params->content_identifier) &&
        (PPM_INT_STATUS_OK ==
         LocalAgent_GetXTVLocatorFromContentIdentifier(
                                int_params->content_identifier, &xtv_locator)))
    {
        if (XSTATUS_OK == LPS_API_UnlinkBookingFromSeries(&xtv_locator))
        {
            int_status = PPM_INT_STATUS_OK;
        }
        else
        {
            PPM_LOG_ERROR(("ProcessUnlinkBookingRequest: Operation failed "));
        }
    }
    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_UpdateKeepFlag
******************************************************************************/
/*!
*  \brief         Update KEEP, LOCK properties already booked planner event.
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for booking property change.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_UpdateKeepFlag(
                            PPM_API_REQUEST_HANDLE              request_handle,
                            PPM_INT_PARAMS                     *int_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_LOCAL_AGENT_UPDATE_INFO update_info = { {0} };
    XTV_EVENT_DISK_INFO disk_info = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    ULONG val = 0;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_UpdateKeepFlag"));
    PPM_LOG_FN_ENTRY();

    PPM_UNUSED_ARG(request_handle);

    int_status =
        LocalAgent_GetUpdateKeepPropParams(int_params, &update_info);

    if (PPM_INT_STATUS_OK == int_status)
    {
        disk_info.xtv_event_disk_store_type = (XULONG)update_info.lock_option;

        /* Update XTV event Keep property */
        if (LOCATOR_TYPE_XTV_EVENT == update_info.local_content.locator_type)
        {
            PPM_LOG_INFO(("Updating KEEP for XTV event"));
            xstatus =
                LPS_API_SetXTVEventDiskInfo(&(update_info.local_content.identifier.locator),
                                            &disk_info, XTV_DISK_RECORD_INFO_SET_STORE_TYPE);
        }
        /* Update group event Keep property */
        else if (LOCATOR_TYPE_GROUP_CONTENT == update_info.local_content.locator_type)
        {
            PPM_LOG_INFO(("Updating KEEP for group content"));
            if (XSTATUS_OK ==
                LPS_API_XSignupGetPropNumber(update_info.local_content.identifier.signup_id,
                                             XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE,
                                             XTV_PROP_PIN_PROTECTED_MASK, &val))
            {
                if (val != update_info.lock_option)
                {
                    /* There is a small problem in setting KEEP property, the NEGATED value is */
                    /* taken for property set, this will have to be corrected going ahead in   */
                    /* XTVCollectionInfo, remoteaction and LPS                                 */
                    /* Ex LOCK -    set val 0                                                  */
                    /* Ex UNLOCK -  set val 1                                                  */
                    xstatus =
                        LPS_API_XSignupSetPropNumber(update_info.local_content.identifier.signup_id,
                                                     XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE,
                                                     XTV_PROP_PIN_PROTECTED_MASK,
                                                     (XULONG)!(update_info.lock_option));
                }
                else
                {
                    /* Desired keep property is already applied */
                    /* return status OK                         */
                    PPM_LOG_INFO(("KEEP propertyis already set"));
                    xstatus = XSTATUS_OK;
                }
            }
            else
            {
                xstatus = XSTATUS_ERROR;
                PPM_LOG_ERROR(("Unable to get sign up info"));
            }
        }
    }

    int_status = (XSTATUS_OK == xstatus) ? PPM_INT_STATUS_OK : PPM_INT_STATUS_NOT_OK;

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_UpdateViewPosition
******************************************************************************/
/*!
*  \brief         Update last viewed position of already booked planner event.
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for last viewed position change.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_UpdateViewPosition(
                            PPM_API_REQUEST_HANDLE              request_handle,
                            PPM_INT_PARAMS                     *int_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    XULONG playback_position = 0;
    LOCATOR xtv_event_loc = { 0 };

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_UpdateViewPosition"));
    PPM_LOG_FN_ENTRY();

    PPM_UNUSED_ARG(request_handle);

    if (PPM_INT_STATUS_OK !=
        LocalAgent_GetUpdateViewPositionParams(int_params, &xtv_event_loc,
                                               &playback_position))
    {
        PPM_LOG_ERROR(("Unable to get view position params"));
    }
    else if (XSTATUS_OK !=
             LPS_API_SetXTVLastPlaybackPosition(&xtv_event_loc,
                                                playback_position))
    {
        PPM_LOG_ERROR(("Unable to set plaback position with XTV"));
    }
    else
    {
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_UpdateCollectionTitle
******************************************************************************/
/*!
*  \brief         Update / Change collection title of already booked group
*                 collection event.
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for collection title change.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_UpdateCollectionTitle(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params)
{
    XUCHAR series_name[MAX_SERIES_EVENT_NAME + PREFIX_AND_TER_LEN] = {0};
    XSTATUS xstatus = XSTATUS_ERROR;
    PPM_LOCAL_CONTENT local_content = {0};
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_UpdateCollectionTitle"));
    PPM_LOG_FN_ENTRY();

    int_status =
        LocalAgent_GetUpdateCollectionTitleParams(int_params, &local_content,
                                                  series_name);

    if ((PPM_INT_STATUS_OK == int_status) &&
            (LOCATOR_TYPE_GROUP_CONTENT == local_content.locator_type))
    {
        PPM_LOG_INFO(("Update Collection Title Group Loc, signup_id = [%ld]",
                                local_content.identifier.signup_id));
        xstatus =
            LPS_API_XSignupSetGroupName(local_content.identifier.signup_id,
                    XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE,
                    series_name);
    }

    int_status = (xstatus == XSTATUS_OK) ? PPM_INT_STATUS_OK : PPM_INT_STATUS_NOT_OK;

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_UpdateMaxEvents
******************************************************************************/
/*!
*  \brief         Update / Change number of events that can be recorded as part
*                 of group collection booking (series / recurrence TBR).
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for updating max recordings for group booking.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_UpdateMaxEvents(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params)
{
    PPM_LOCAL_CONTENT local_content = {0};
    ULONG max_events = 0;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_UpdateMaxEvents"));
    PPM_LOG_FN_ENTRY();

    int_status =
        LocalAgent_GetUpdateMaxEventsParams(int_params, &local_content,
                                            &max_events);

    if ((PPM_INT_STATUS_OK == int_status) &&
        (LOCATOR_TYPE_GROUP_CONTENT == local_content.locator_type))
    {
        PPM_LOG_INFO(("Update Max Events Group Loc, signup_id = [%ld]",
                      local_content.identifier.signup_id));
        xstatus =
            LPS_API_XSignupSetPropNumber(local_content.identifier.signup_id,
                                         XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE,
                                         XTV_PROP_MAX_RECORDED_SERIES_EVENTS_MASK,
                                         max_events);
    }

    int_status = (xstatus == XSTATUS_OK) ? PPM_INT_STATUS_OK : PPM_INT_STATUS_NOT_OK;

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_UpdateBookmark
******************************************************************************/
/*!
*  \brief         Update bookmark database i.e. add or delete bookmark for the
*                 given content.
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for updating bookmark for a content.
*  \param[in]     extra_info       - extra info that is neded to be returned as
*                                    part of response.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_UpdateBookmark(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_RESPONSE_EXTRA_INFO    *extra_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

#ifdef ENABLE_RCE_SUPPORT
    PPM_LOCAL_CONTENT local_content = {0};
    PPM_API_BOOKMARK_OPERATION_INFO bookmark_info = {0};
    PPM_API_ADD_BOOKMARK_INFO *add_bookmark = NULL;
    PPM_API_REMOVE_BOOKMARK_INFO *remove_bookmark = NULL;
    CEB_IN_PARAM ceb_in_params = {0};
    CEB_IN_PARAM_BOOKMARK ceb_bookmark_params = {0};
    CEB_API_STATUS ceb_api_status = CEB_API_STATUS_ERROR;
    UBYTE dest_identifier_len = CEB_MAX_BOOKMARK_ID_LEN;
    UBYTE bookmark_identifier[CEB_MAX_BOOKMARK_ID_LEN] = {0};

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_UpdateBookmark"));
    PPM_LOG_FN_ENTRY();

    int_status =
        LocalAgent_GetBookmarkParams(int_params, &local_content,
                                            &bookmark_info);

    if (PPM_INT_STATUS_OK == int_status)
    {
        int_status = PPM_INT_STATUS_NOT_OK;

        switch (bookmark_info.operation_type)
        {
            case PPM_API_BOOKMARK_OPERATION_TYPE_ADD:
                add_bookmark = bookmark_info.operation_param.add_bookmark;

                COPY_PPM_STRING_TO_CEB_STRING(add_bookmark->annotation,
                    ceb_bookmark_params.annotation);

                COPY_PPM_STRING_TO_CEB_STRING(add_bookmark->snapshot_uri,
                    ceb_bookmark_params.snapshot_uri);

                ceb_bookmark_params.position = add_bookmark->position;

                ceb_in_params.param_type = CEB_IN_PARAM_TYPE_BOOKMARK;
                ceb_in_params.param.p_bookmark = &ceb_bookmark_params;

                ceb_api_status = CEB_API_AddUserBookmark(int_params->content_identifier,
                    &ceb_in_params, 1, bookmark_identifier, &dest_identifier_len);

                if (CEB_API_STATUS_OK == ceb_api_status)
                {
                    /* Allocate memory for response info. */
                    if (0 != dest_identifier_len)
                    {
                        extra_info->info.dest_identifier = (unsigned char *)PPM_Malloc(dest_identifier_len + 1);
                        if (NULL != extra_info->info.dest_identifier)
                        {
                            extra_info->type = PPM_API_RESPONSE_EXTRA_INFO_TYPE_DESTINATION_IDENTIFIER;
                            memcpy(extra_info->info.dest_identifier, bookmark_identifier, dest_identifier_len);
                            int_status = PPM_INT_STATUS_OK;
                        }
                        else
                        {
                            int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
                        }
                    }
                }
                break;

            case PPM_API_BOOKMARK_OPERATION_TYPE_REMOVE:
                remove_bookmark = bookmark_info.operation_param.remove_bookmark;

                ceb_api_status = CEB_API_RemoveUserBookmark(remove_bookmark->bookmark_identifier.pString);
                if (CEB_API_STATUS_OK == ceb_api_status)
                {
                    int_status = PPM_INT_STATUS_OK;
                }
                break;

            default:
                break;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
#endif

    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_UpdateAutoTuneOption
******************************************************************************/
/*!
*  \brief         Change the booking type to auto tune based on the autotune option
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for updating autotune option for a content.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_UpdateAutoTuneOption(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params)
{
    bool is_auto_tune = false;
    LOCATOR locator = {0};
    XSTATUS xstatus  = XSTATUS_ERROR;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    int_status = LocalAgent_GetAutoTuneOptionParams(int_params,
                                                    &locator, &is_auto_tune);

    if ((PPM_INT_STATUS_OK == int_status) && (true == is_auto_tune))
    {
        xstatus = LPS_API_SetXTVEventBookingType(&locator,
                                                 XTV_BOOKING_TYPE_SCHEDULE_AUTO_TUNE_REMIND);
        int_status = (xstatus == XSTATUS_OK) ? PPM_INT_STATUS_OK : PPM_INT_STATUS_NOT_OK;
    }

    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_UpdateReminderAcceptedFlag
******************************************************************************/
/*!
*  \brief         Set the reminder accepted flag
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for updating reminder accpepted flag.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_UpdateReminderAcceptedFlag(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params)
{
    bool is_reminder_accepted = false;
    LOCATOR locator = {0};
    XSTATUS xstatus  = XSTATUS_ERROR;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    int_status = LocalAgent_GetReminderAcceptedParams(int_params,
                                                    &locator, &is_reminder_accepted);

    if ((PPM_INT_STATUS_OK == int_status) && (true == is_reminder_accepted))
    {
        xstatus = LPS_API_BookedEventAccepted(&locator);
    }

    int_status = (xstatus == XSTATUS_OK) ? PPM_INT_STATUS_OK : PPM_INT_STATUS_NOT_OK;

    return int_status;
}

#if (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO)
/******************************************************************************
*  Function Name : PPM_LocalAgent_UpdateQueuePos
******************************************************************************/
/*!
*  \brief         Set the new queue position
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for updating reminder accpepted flag.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_UpdateQueuePos(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    ULONG xtv_program_id = 0 ;
    uint32_t queue_pos = 0 ;
    PPM_UPDATE_REQUEST_PARAMS *update_param = NULL;


    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_UpdateQueuePos"));
    PPM_LOG_FN_ENTRY();

    do
    {
        if (NULL == int_params || NULL == (update_param = int_params->req_params.update))
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
        }

        if (OK != CU_GetContentReference(int_params->content_identifier,
                                           CU_GET_REF_TYPE_PROGRAM_ID,
                                           (void*)&xtv_program_id,
                                           sizeof(xtv_program_id)))
        {
            PPM_LOG_ERROR(("Mandatory param missing"));
            break;
        }

        if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_QUEUE_POS_CHANGE))
        {
            queue_pos = update_param->queue_pos;
        }

        if ( PPM_INT_STATUS_NOT_OK == (int_status = PPM_LocalAgent_MSPChangeQueuePos(request_handle, xtv_program_id, queue_pos)))
        {
            PPM_LOG_ERROR(("PPM_LocalAgent_MSPChangeQueuePos Failed!!!"));
        }

    }while(false);

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}
#endif

/******************************************************************************
*  Function Name : PPM_LocalAgent_MergeEventToSeries
******************************************************************************/
/*!
*  \brief         Upgrade already booked record event to series.
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for upgarding booking to series.
*  \param[out]     signup_id       - signup handled created part of upgrade and return to caller.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_MergeEventToSeries(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                XSIGNUP_ID                     *signup_id)

{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    LOCATOR xtv_locator = {0};

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_MergeEventToSeries"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != int_params->content_identifier) && (NULL != signup_id) &&
        (PPM_INT_STATUS_OK ==
         LocalAgent_GetXTVLocatorFromContentIdentifier(
                                int_params->content_identifier, &xtv_locator)))
    {
        /* There are multiple cases for record to series                         */
        /* Consider the example of a service, with multiple eposides, SE1 to SE5 */
        /* with same series id.                                                  */
        /* ----------------------------- */
        /* | SE1 | SE2 | SE3 | SE4| SE5| */
        /* ----------------------------- */
        /* Case 1 - Series booking for already booked record event.                 */
        /*          SE1 is booked for record, change strategy of SE1 to series.     */
        /* Case 2 - Series booking for already booked record event,                 */
        /*          but subsequent events of series is already booked for series.   */
        /*          SE1 is booked for record, SE2 is booked for series (this will   */
        /*          also book SE3, SE4, SE5 for series as they are part of same     */
        /*          series link) change strategy of SE1 to series.                  */
        /* For Case 1, ILLEGAL_XSIGNUP_ID is passed to LPS_API_XSeriesMergeEventToSignup */
        /* For Case 2, read signup_id for given event, and a valid signup_id is passed to */
        /*             LPS_API_XSeriesMergeEventToSignup                            */
        LPS_API_XSignupGetSignupIdFromXtvLocator(&xtv_locator, signup_id);
        PPM_LOG_INFO(("signup_id = [%x]", (int) *signup_id));

        if (XSTATUS_OK ==
            LPS_API_XSeriesMergeEventToSignup(&xtv_locator, signup_id))
        {
            int_status = PPM_INT_STATUS_OK;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_UpdatePurchaseInfo
******************************************************************************/
/*!
*  \brief         Update the purchase info for a purchasable content
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for updating purchase info
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_UpdatePurchaseInfo(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params)
{
    LPS_BOOKING_PURCHASE_INFO purchase_info = {0};
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_UpdatePurchaseInfo"));
    PPM_LOG_FN_ENTRY();

    if (PPM_INT_STATUS_OK
            == LocalAgent_GetPurchaseInfo(int_params, &purchase_info))
    {
        xstatus = LPS_API_SetXTVEventPpvInfo(&purchase_info);
        int_status = (XSTATUS_OK == xstatus) ? PPM_INT_STATUS_OK : PPM_INT_STATUS_NOT_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_UpdatePurchaseAuxiliaryData
******************************************************************************/
/*!
*  \brief         Update purchase auxiliary data for a purchasable content
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for updating purchase auxiliary data
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_UpdatePurchaseAuxiliaryData(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params)
{
    LPS_BOOKING_PURCHASE_INFO purchase_info = {0};
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_UpdatePurchaseAuxiliaryData"));
    PPM_LOG_FN_ENTRY();

    if (PPM_INT_STATUS_OK
            == LocalAgent_GetPurchaseAuxiliaryData(int_params, &purchase_info))
    {
#ifdef FEATURE_HEP_BILL_ON_VIEW
        xstatus = LPS_API_SetXTVEventPpvAuxInfo(&purchase_info);
#endif
        int_status = (XSTATUS_OK == xstatus) ? PPM_INT_STATUS_OK : PPM_INT_STATUS_NOT_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : PPM_LocalAgent_ConvertXPushToPDLEvent
******************************************************************************/
/*!
*  \brief         Convert an XPUSH event(network quota) to PDL(user quota)
*
*  \param[in]     request_handle   - PPM request handle.
*  \param[in]     int_params       - PPM internal structure containing all params
*                                    for XPUSH to PDL conversion
*
*  \param[out]    content_identifier - Content identifier of converted event
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_LocalAgent_ConvertXPushToPDLEvent(
                                PPM_API_REQUEST_HANDLE          request_handle,
                                PPM_INT_PARAMS                 *int_params,
                                UBYTE                          *content_identifier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    XSTATUS xstatus = XSTATUS_ERROR;
    LOCATOR from_loc = {0};
    LOCATOR to_loc = {0};
    LOCATOR xtv_locator = {0};

    PPM_DECLARE_FUNCTION(("PPM_LocalAgent_ConvertXPushToPDLEvent"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != int_params->content_identifier) &&
        (PPM_INT_STATUS_OK ==
         LocalAgent_GetXTVLocatorFromContentIdentifier(
                                int_params->content_identifier, &from_loc)))
    {
        if ((NULL != int_params->common_params) &&
            (NULL != int_params->common_params->ip_event_info))
        {
            CreateLocatorFromIPEventInfo(int_params->common_params->ip_event_info, &to_loc);
        }
        else
        {
            /* Assigning the locator type to UNKNOWN so that we can check
               for locator type, in case of non connected scenario and
               create a dummy locator with UCRID value */
            to_loc.loc_type = LOCATOR_TYPE_UNKNOWN;
        }

        xstatus = LPS_API_ConvertEvent(&from_loc, &to_loc,
                                       XTV_BOOKING_TYPE_CONTENT_DOWNLOAD,
                                       &xtv_locator);

        if (XSTATUS_OK == xstatus)
        {
            int_status = PPM_INT_STATUS_OK;
            if (NULL != content_identifier)
            {
                LPS_API_UTIL_GetContentIdentifierFromLocator(&xtv_locator,
                                                             content_identifier);

                PPM_LOG_INFO(("LPS_API_UTIL_GetContentIdentifierFromLocator : content_identifier = [%s]",
                               content_identifier));
            }
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : CreateLocatorFromIPEventInfo
******************************************************************************/
/*!
*  \brief         Create IP event locator from PPM_API_IP_EVENT_INFO
*
*  \param[in]     ip_event_info   - PPM_API_IP_EVENT_INFO
*
*  \param[out]    loc - IP event locator
*
*  \return        None
*
******************************************************************************/
static void CreateLocatorFromIPEventInfo(PPM_API_IP_EVENT_INFO *ip_event_info,
                                         LOCATOR               *loc)
{
    PPM_DECLARE_FUNCTION(("CreateLocatorFromIPEventInfo"));
    PPM_LOG_FN_ENTRY();

    /* Deserialise content identifier, if required */
    loc->loc_type = LOCATOR_TYPE_IP_EVENT;

    loc->loc.ip_evt_loc.catalogue_id = ip_event_info->catalog_id;
    loc->loc.ip_evt_loc.programme_id = ip_event_info->program_id;
    loc->loc.ip_evt_loc.group_programme_id = ip_event_info->group_program_id;

    loc->origin_type = ORIGIN_TYPE_LOCAL;

    PPM_LOG_FN_EXIT(PPM_INT_STATUS_OK);
}

