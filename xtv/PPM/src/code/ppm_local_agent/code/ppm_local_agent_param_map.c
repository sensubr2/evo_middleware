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
*  Task/Module Name    : Mapping Interfaces Implementation
*  File Name           : ppm_local_agent_param_map.c
*  Author              : Ashwin Nagaraja
*  Originated          :
*
*  Description         : Implementation of data mapping from PPM to LPS
*
******************************************************************************/
#include <stdbool.h>
#include <stdint.h>
#include <string.h>

#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "xpush_types.h"
#include "xsignup.h"

/* cmcf includes */
#include "diag_log.h"

/* SafeC includes */
#include "safe_lib.h"

/* API includes */
#include "apitype.h"
#include "apirtc.h"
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
#include "service_common.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"

#ifndef MW_CORE
#define MW_CORE
#endif
/* MSP Headers */
#include "mspif.h"

/* LPS */
#include "lpsapi_common.h"
#include "lpsapi_book.h"
#include "lpsapi_util.h"
#include "lpsapi_signup.h"

/* PPM API Includes */
#include "apippm.h"

/* PPM  */
#include "ppm_internal.h"
#include "ppm_local_agent_param_util.h"
#include "ppm_local_agent_param_map.h"
#include "ppm_util.h"

/* @brief : Get local content given the content identifier  */
/*          the content could be either local event / goup  */
static PPM_INT_STATUS GetLocalContent(
                                unsigned char                  *content_identifier,
                                PPM_LOCAL_CONTENT              *local_content);

/* @brief : Map PPM service info param to xtv bookable event */
static PPM_INT_STATUS MapServiceInformation(
                                PPM_API_SERVICE_INFO           *ppm_api_service_info,
                                XTV_BOOKABLE_EVENT             *xtv_bookable_event);

/* @brief : Map PPM dvb event info param to xtv bookable event */
static PPM_INT_STATUS MapDVBEventInformation(
                                PPM_API_DVB_EVENT_INFO         *ppm_api_dvb_event_info,
                                XTV_BOOKABLE_EVENT             *xtv_bookable_event);

#ifdef ENABLE_IBSI_SUPPORT
static PPM_INT_STATUS MapIBSIEventInformation(
                                PPM_API_IBSI_EVENT_INFO         *ppm_api_ibsi_event_info,
                                XTV_BOOKABLE_EVENT             *xtv_bookable_event);
#endif

/* @brief : Map PPM purchase info param to lps purchase structure */
static PPM_INT_STATUS MapPPVData(unsigned char                 *content_identifier,
                                 PPM_API_PURCHASE_INFO         *ppm_api_purchase_info,
                                 LPS_BOOKING_PURCHASE_INFO     *purchase_info);

/* @brief : Map PPM purchase aux data to lps purchase aux data structure */
static PPM_INT_STATUS MapPurchaseAuxiliaryData(
                         PPM_API_PURCHASE_AUXILIARY_DATA    *ppm_api_purchase_aux_data,
                         LPS_PURCHASE_AUXILIARY_DATA        *purchase_aux_data);

/* @brief : Map PPM IP event info param to xtv bookable ip event */
static PPM_INT_STATUS MapIPEventInformation(
                                PPM_API_IP_EVENT_INFO          *ppm_api_ip_event_info,
                                IP_EVENT                       *ip_event);

/* @brief : Map PPM TBR info param to xtv manrec booking option */
static PPM_INT_STATUS MapTBRInformation(
                                PPM_API_TBR_INFO               *ppm_api_tbr_info,
                                XTV_EVENT_BOOKING_OPTION       *booking_option);

/* @brief : Copy PPMAPIString to a buffer without null termination */
static PPM_INT_STATUS CopyPPMAPIStringToBuffer(
                                PPM_API_STRING                  *src_string,
                                uint32_t                        *length,
                                UBYTE                           *dst_buffer);

static PPM_INT_STATUS MapTBRTitle(
                                PPM_API_STRING                 *ppm_api_title,
                                XTV_EVENT_BOOKING_OPTION       *booking_option);

/* @brief : Map PPM String param to simple char string */
static PPM_INT_STATUS CopyPPMAPIString(
                                PPM_API_STRING                 *src_string,
                                uint32_t                       *length,
                                UBYTE                          *dst_string);

/* @brief : Is PPM String param valid */
static bool IsValidPPMAPIString(PPM_API_STRING                 *ppm_string,
                                uint32_t                       *length);

/*==================================================================*/
/* GENERAL NOTE FOR ALL PPM PARAM MAP FUNCTIONS                     */
/* If there are any extra params added that is not intended for the */
/* PPM request will not be processed, this is specifically true for */
/* PPM common params "PPM_COMMON_REQUEST_PARAMS".                   */
/*                                                                  */
/* Example :-                                                       */
/* "ignore_conflict" flag set for PPM cancel request.               */
/* When forming "PPM_LOCAL_AGENT_CANCEL_INFO" from PPM_INT_PARAMS   */
/* ignore_conflict will never be checked.                           */
/* Also PPM will not throw any errors if extra parameters are set   */
/* that is not relavent to the request                              */
/*==================================================================*/

/* Function Implementation */
/******************************************************************************
*  Function Name : LocalAgent_GetXTVEvent_CancellationParams
******************************************************************************/
/*!
*  \brief         Get XTV event cancellation info from PPM request params.
*
*  \param[in]     int_params    - PPM internal structure containing all params
*                                 that are set for current request.
*  \param[out]    cancel_info   - cancel evnet information.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetXTVEvent_CancellationParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_LOCAL_AGENT_CANCEL_INFO    *cancel_info)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_OK;
    PPM_CANCEL_REQUEST_PARAMS *cancel = NULL;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetXTVEvent_CancellationParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == cancel_info)
        || (NULL == int_params->req_params.cancel)
        || (int_params->request_type != PPM_API_REQUEST_OPERATION_TYPE_CANCEL))
    {
        ppm_int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        cancel = int_params->req_params.cancel;

        cancel_info->xtv_event_cancel_option =
            PPM_LA_MAP2_XTVCancelOption(cancel->cancellation_type);

        ppm_int_status =
            GetLocalContent(int_params->content_identifier,
                            &(cancel_info->local_content));
    }

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}

/******************************************************************************
*  Function Name : LocalAgent_GetUpdateBookingStrategyChangeParams
******************************************************************************/
/*!
*  \brief         Get UPDATE booking type / strategy change info from PPM
*                 request params.
*
*  \param[in]     int_params    - PPM internal structure containing all params
*                                 that are set for current request.
*  \param[out]    update_type   - Booking update type.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetUpdateBookingStrategyChangeParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_BOOKING_UPDATE_TYPE    *update_type)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_UPDATE_REQUEST_PARAMS *update = NULL;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetUpdateBookingStrategyChangeParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == update_type)
        || (NULL == int_params->req_params.update)
        || (int_params->request_type != PPM_API_REQUEST_OPERATION_TYPE_UPDATE))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        update = int_params->req_params.update;

        *update_type = update->update_type;
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : LocalAgent_GetUpdateKeepPropParams
******************************************************************************/
/*!
*  \brief         Get KEEP property update info from PPM request params.
*
*  \param[in]     int_params    - PPM internal structure containing all params
*                                 that are set for current request.
*  \param[out]    update_info   - Update event information.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetUpdateKeepPropParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_LOCAL_AGENT_UPDATE_INFO    *update_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_COMMON_REQUEST_PARAMS *common = NULL;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetUpdateKeepPropParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == update_info)
        || (NULL == int_params->common_params))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        common = int_params->common_params;

        int_status |=
            GetLocalContent(int_params->content_identifier,
                            &(update_info->local_content));

        if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_KEEP_OPTION))
        {
            update_info->lock_option = common->keep;
        }

        /* The LOCK option is being used in droid for LOCAL usecase */
        /* This will be removed going ahead as, for local content lock cannot be applied */
        if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_LOCK_OPTION))
        {
            update_info->lock_option = common->lock;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : GetLocalContent
******************************************************************************/
/*!
*  \brief         Get local content given the content identifier the content
*                 could be either local event / local group .
*
*  \param[in]     content_identifier    - content identifier.
*  \param[out]    local_content         - content in PPM internal format
*                                         (format that LPS can understand).
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
static PPM_INT_STATUS GetLocalContent(
                                unsigned char                  *content_identifier,
                                PPM_LOCAL_CONTENT              *local_content)
{
    CONTENT_ORIGIN_TYPE origin_type = ORIGIN_TYPE_UNDEF;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    STATUS status = ERROR;
    XULONG series_id = 0;

    PPM_DECLARE_FUNCTION(("GetLocalContent"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == content_identifier) || (NULL == local_content))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else if (PPM_INT_STATUS_OK !=
             LPS_API_UTIL_GetLocatorTypeFromCU(content_identifier,
                                               &(local_content->locator_type)))
    {
        PPM_LOG_INFO(("LPS_API_UTIL_GetLocatorFromCU failed"));
    }
    else
    {
        do
        {
            /* 01. If content identifier is a dvb event or ip event content, get
          xtv locator and return */
            if ((LOCATOR_TYPE_DVB_EVENT == local_content->locator_type) ||
                (LOCATOR_TYPE_DVB_REF_EVENT == local_content->locator_type) ||
                (LOCATOR_TYPE_DVB_TS_EVENT == local_content->locator_type) ||
                (LOCATOR_TYPE_IP_EVENT == local_content->locator_type))
            {
                if (PPM_INT_STATUS_OK ==
                    LocalAgent_GetXTVLocatorFromContentIdentifier(content_identifier,
                                                                  &(local_content->identifier.locator)))
                {
                    local_content->locator_type = local_content->identifier.locator.loc_type;
                    status = OK;
                }
                break;
            }
            /* 02. locator is of type XTV / Group - Check origin type */
            if (OK !=
                LPS_API_UTIL_GetOriginTypeFromCU(content_identifier, &origin_type))
            {
                PPM_LOG_INFO(("LPS_API_UTIL_GetOriginTypeFromCU failed"));
                break;
            }
            if (ORIGIN_TYPE_LOCAL != origin_type)
            {
                /* Booked content origin is not LOCAL, Local Agent can't handle this content */
                PPM_LOG_INFO(("Can't handle content : NON LOCAL"));
                int_status = PPM_INT_STATUS_INVALID_PARAMETER;
                break;
            }
            /* 03 - Local XTV event, get the xtv locator*/
            if (LOCATOR_TYPE_XTV_EVENT == local_content->locator_type)
            {
                status =
                    LPS_API_UTIL_GetLocatorFromCU(content_identifier,
                                                  &(local_content->identifier.locator));
                break;
            }
            /* 04 - Local Group content, get the signup id*/
            if (LOCATOR_TYPE_GROUP_CONTENT == local_content->locator_type)
            {
                status =
                    CU_GetContentReference((unsigned char *)content_identifier,
                                           CU_GET_REF_TYPE_SIGNUP_ID,
                                           (void *)&(local_content->identifier.signup_id),
                                           sizeof(XULONG));
                if(status != OK)
                {
                    /* incase of bulk delete series use cases, PPM will be given series id alone as part of
                     * content identifier. So, getting signup id will be failed in that case (GCL:seriesid://57805~~~).
                     * In this case, we are trying to extract series. if it is success, then we can consider this
                     * as valid scenarion and delete series based on series id
                     */
                    status =
                        CU_GetContentReference((unsigned char *)content_identifier,
                                               CU_GET_REF_TYPE_SERIES_ID,
                                               (void *)&(series_id),
                                               sizeof(XULONG));

                    if( (status == OK ) && (series_id != 0))
                    {
                        local_content->locator_type = LOCATOR_TYPE_GROUP_CONTENT;
                        local_content->identifier.locator.origin_type = ORIGIN_TYPE_LOCAL;
                        strcpy_s((char*)local_content->identifier.locator.content_identifier,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                                (char *)content_identifier);
                    }
                }
                break;
            }
        } while (0);
    }

    int_status = (OK == status) ? PPM_INT_STATUS_OK : PPM_INT_STATUS_NOT_OK;

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : LocalAgent_GetUpdateViewStatusParams
******************************************************************************/
/*!
*  \brief         Get planner event fully viewed update info from PPM request
*                 params.
*
*  \param[in]     int_params    - PPM internal structure containing all params
*                                 that are set for current request.
*  \param[out]    xtv_event_loc - Planner item for which fully viewed status has
*                                 to be updated.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetUpdateViewStatusParams(
                                PPM_INT_PARAMS                 *int_params,
                                LOCATOR                        *xtv_event_loc,
                                XBOOL                          *view_status)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_COMMON_REQUEST_PARAMS *common = NULL;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetUpdateViewStatusParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == xtv_event_loc)
        || (NULL == view_status) || (NULL == int_params->common_params))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        common = int_params->common_params;
        *view_status = common->viewed_status;

        if (OK ==
            LPS_API_UTIL_GetLocatorFromCU(int_params->content_identifier,
                                          xtv_event_loc))
        {
            int_status = PPM_INT_STATUS_OK;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : LocalAgent_GetUpdateViewPositionParams
******************************************************************************/
/*!
*  \brief         Get last viewed position update info from PPM request
*                 params.
*
*  \param[in]     int_params    - PPM internal structure containing all params
*                                 that are set for current request.
*  \param[out]    xtv_event_loc - Planner item for which last viewed position has
*                                 to be updated.
*  \param[out]    playback_position - last viewed position.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetUpdateViewPositionParams(
                                PPM_INT_PARAMS                 *int_params,
                                LOCATOR                        *xtv_event_loc,
                                XULONG                         *playback_position)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_COMMON_REQUEST_PARAMS *common = NULL;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetUpdateViewStatusParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == xtv_event_loc)
        || (NULL == playback_position) || (NULL == int_params->common_params))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        common = int_params->common_params;
        *playback_position = common->last_viewed_position;

        if (PPM_INT_STATUS_OK ==
            LocalAgent_GetXTVLocatorFromContentIdentifier(
                                int_params->content_identifier,
                                xtv_event_loc))
        {
            int_status = PPM_INT_STATUS_OK;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : LocalAgent_GetUpdateCollectionTitleParams
******************************************************************************/
/*!
*  \brief         Get collection title / series name update info from PPM
*                 request params.
*
*  \param[in]     int_params    - PPM internal structure containing all params
*                                 that are set for current request.
*  \param[out]    local_content - Planner item for which last viewed position has
*                                 to be updated.
*  \param[out]    series_name   - New collection name that is to be updated.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetUpdateCollectionTitleParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_LOCAL_CONTENT              *local_content,
                                XUCHAR                         *series_name)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_COMMON_REQUEST_PARAMS *common = NULL;
    uint32_t str_len = 0;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetUpdateCollectionTitleParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == local_content)
        || (NULL == series_name) || (NULL == int_params->common_params))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        common = int_params->common_params;
        if (NULL != common->collection_title.pString)
        {
            str_len = MAX_SERIES_EVENT_NAME + PREFIX_AND_TER_LEN;
            int_status =
                CopyPPMAPIString(&(common->collection_title), &str_len,
                                 series_name);
        }

        int_status |=
           GetLocalContent(int_params->content_identifier,
                                    local_content);

        PPM_LOG_INFO(("collection_title = [%s], ci = [%s]", series_name,
                      int_params->content_identifier));
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : LocalAgent_GetUpdateMaxEventsParams
******************************************************************************/
/*!
*  \brief         Get max collection events (count) update info from PPM
*                 request params.
*
*  \param[in]     int_params    - PPM internal structure containing all params
*                                 that are set for current request.
*  \param[out]    local_content - Group colletion for which max events has
*                                 to be updated.
*  \param[out]    max_events    - Max events that is allowed to be recorded
*                                 for given group content.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetUpdateMaxEventsParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_LOCAL_CONTENT              *local_content,
                                ULONG                          *max_events)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_COMMON_REQUEST_PARAMS *common = NULL;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetUpdateMaxEventsParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == local_content)
        || (NULL == max_events) || (NULL == int_params->common_params))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        common = int_params->common_params;
        *max_events = common->max_collection_events;

        int_status =
           GetLocalContent(int_params->content_identifier,
                                    local_content);

        PPM_LOG_INFO(("max_events = [%ld], ci = [%s]", *max_events,
                      int_params->content_identifier));
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : LocalAgent_GetBookmarkParams
******************************************************************************/
/*!
*  \brief         Get Bookmarks update info from PPM request params.
*
*  \param[in]     int_params    - PPM internal structure containing all params
*                                 that are set for current request.
*  \param[out]    local_content - Content for which bookmark info has
*                                 to be updated.
*  \param[out]    bookmark_info - Bookmark info for given content.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetBookmarkParams(
                                PPM_INT_PARAMS                   *int_params,
                                PPM_LOCAL_CONTENT                *local_content,
                                PPM_API_BOOKMARK_OPERATION_INFO  *bookmark_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_UPDATE_REQUEST_PARAMS *update_params = NULL;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetBookmarkParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == local_content)
        || (NULL == bookmark_info) ||
        (NULL == (update_params = int_params->req_params.update)))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        memcpy(bookmark_info, update_params->bookmark_info,
            sizeof(PPM_API_BOOKMARK_OPERATION_INFO));

        int_status =
           GetLocalContent(int_params->content_identifier,
                                    local_content);

        PPM_LOG_INFO(("bookmark_info = [0x%x], ci = [%s]", bookmark_info,
                      int_params->content_identifier));
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : LocalAgent_GetAutoTuneOptionParams
******************************************************************************/
/*!
*  \brief         Get Auto tune option info from PPM request params.
*
*  \param[in]     int_params   - PPM internal structure containing all params
*                                that are set for current request.
*  \param[out]     locator  - xtv event locator
*  \param[out]     is_auto_tune  - whether auto tune is enabled or not
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetAutoTuneOptionParams(
                                    PPM_INT_PARAMS      *int_params,
                                    LOCATOR             *locator,
                                    bool                *is_auto_tune)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    PPM_COMMON_REQUEST_PARAMS *common_param = NULL;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetAutoTuneOptionParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == locator) || (NULL == is_auto_tune))
    {
        ppm_int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {

       if (PPM_INT_STATUS_OK ==
            LocalAgent_GetXTVLocatorFromContentIdentifier(
                                int_params->content_identifier,
                                locator))
        {
            ppm_int_status = PPM_INT_STATUS_OK;
        }

        if (NULL != (common_param = int_params->common_params))
        {

            if (PPM_PMASK_CHECK(int_params->pmask,
                                PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION))
                {
                    *is_auto_tune = common_param->is_autotune;
                    ppm_int_status |= PPM_INT_STATUS_OK;
                }
        }
    }

    PPM_LOG_FN_EXIT(ppm_int_status);

    return ppm_int_status;
}

/******************************************************************************
*  Function Name : LocalAgent_GetReminderAcceptedParams
******************************************************************************/
/*!
*  \brief         Get reminder accepted flag information
*
*  \param[in]     int_params   - PPM internal structure containing all params
*                                that are set for current request.
*  \param[out]     locator  - xtv event locator
*  \param[out]     is_reminder_accepted  - whether reminder has been accepted or not
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetReminderAcceptedParams(
                                    PPM_INT_PARAMS      *int_params,
                                    LOCATOR             *locator,
                                    bool                *is_reminder_accepted)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    PPM_UPDATE_REQUEST_PARAMS *update_param = NULL;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetReminderAcceptedParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == locator) || (NULL == is_reminder_accepted))
    {
        ppm_int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {

       if (PPM_INT_STATUS_OK ==
            LocalAgent_GetXTVLocatorFromContentIdentifier(
                                int_params->content_identifier,
                                locator))
        {
            ppm_int_status = PPM_INT_STATUS_OK;
        }

        if (NULL != (update_param = int_params->req_params.update))
        {
            if (PPM_PMASK_CHECK(int_params->pmask,
                                PPM_API_PARAMETER_TYPE_REMINDER_ACCEPTED))
                {
                    *is_reminder_accepted = update_param->is_reminder_accepted;
                    ppm_int_status |= PPM_INT_STATUS_OK;
                }
        }
    }

    PPM_LOG_FN_EXIT(ppm_int_status);

    return ppm_int_status;
}

/******************************************************************************
*  Function Name : LocalAgent_GetBookingParams
******************************************************************************/
/*!
*  \brief         Get booking info from PPM request params.
*
*  \param[in]     int_params   - PPM internal structure containing all params
*                                that are set for current request.
*  \param[in]     booking_info - Filtered params required only for booking.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetBookingParams(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_LOCAL_AGENT_EVENT_BOOKING_INFO  *booking_info)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_OK;
    PPM_COMMON_REQUEST_PARAMS *common_param = NULL;
    PPM_ADD_REQUEST_PARAMS *add_param = NULL;
    LOCATOR *locator = NULL;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetBookingParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == booking_info))
    {
        ppm_int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        booking_info->xtv_booking_option.event_ppv_data.nvram_slot_number =
            NVRAM_ILLEGAL_SLOT_NUMBER;

        if (NULL != (common_param = int_params->common_params))
        {
            /* Not mandatory */
            if (PPM_PMASK_CHECK(int_params->pmask,
                                PPM_API_PARAMETER_TYPE_BOOKING_PRIORITY))
            {
                booking_info->xtv_booking_option.event_booking_priority =
                    common_param->booking_priority;
            }

            /* Not mandatory */
            if (PPM_PMASK_CHECK(int_params->pmask,
                                PPM_API_PARAMETER_TYPE_FINAL_EXPIRY_DATE))
            {
                booking_info->xtv_booking_option.event_final_expiray_date =
                    common_param->final_expiration_date;
            }

            /* Not mandatory */
            if (PPM_PMASK_CHECK(int_params->pmask,
                                PPM_API_PARAMETER_TYPE_COPY_FLAG))
            {
                booking_info->xtv_booking_option.copy_property =
                    common_param->copy_flag;
            }

            /* Not mandatory */
            if (NULL != common_param->purchase_info)
            {
                ppm_int_status |=
                    MapPPVData(int_params->content_identifier,
                               common_param->purchase_info,
                               &(booking_info->xtv_booking_option.event_ppv_data));
            }

            /* Not mandatory, used for HEP purchase*/
            if (NULL != common_param->aux_data)
            {
                ppm_int_status |=
                    MapPurchaseAuxiliaryData(common_param->aux_data,
                               &(booking_info->xtv_booking_option.event_ppv_data.ppv_aux_data));
            }

            /* Not mandatory */
            if (PPM_PMASK_CHECK(int_params->pmask,
                                PPM_API_PARAMETER_TYPE_PROGRESSIVE_PLAYBACK_OPTION))
            {
                booking_info->xtv_booking_option.progressive_playback =
                    common_param->progressive_playback_option;
            }

            /* Not mandatory */
            if (PPM_PMASK_CHECK(int_params->pmask,
                                PPM_API_PARAMETER_TYPE_AUTO_DELETE_OPTION))
            {
                booking_info->xtv_booking_option.auto_delete =
                    common_param->auto_delete_option;
            }

            /* Not mandatory */
            if (PPM_PMASK_CHECK(int_params->pmask,
                                PPM_API_PARAMETER_TYPE_FOLDER_ID))
            {
                booking_info->xtv_booking_option.folder_id =
                    common_param->folder_id;
            }

            /* Not mandatory */
            if (PPM_PMASK_CHECK(int_params->pmask,
                                PPM_API_PARAMETER_TYPE_COLLECTION_TITLE))
            {
                ppm_int_status |=
                    MapTBRTitle(&common_param->collection_title,
                                &(booking_info->xtv_booking_option));
            }

            /* Not mandatory */
            if (NULL != common_param->dvb_event_info)
            {
                ppm_int_status |=
                    MapDVBEventInformation(common_param->dvb_event_info,
                                           &(booking_info->info.dvb_event_info));
            }
#ifdef ENABLE_IBSI_SUPPORT
            if (NULL != common_param->ibsi_event_info)
            {
                ppm_int_status |=
                    MapIBSIEventInformation(common_param->ibsi_event_info,
                                           &(booking_info->info.dvb_event_info));
            }
#endif
            /* Not mandatory */
            if (NULL != common_param->service_info)
            {
                ppm_int_status |=
                    MapServiceInformation(common_param->service_info,
                                          &(booking_info->info.dvb_event_info));
            }

            /* Not mandatory */
            if (NULL != common_param->ip_event_info)
            {
                ppm_int_status |=
                    MapIPEventInformation(common_param->ip_event_info,
                                          &(booking_info->info.ip_event_info));
            }

            /* Not mandatory */
            if (PPM_PMASK_CHECK(int_params->pmask,
                                PPM_API_PARAMETER_TYPE_MEDIA_INFO))
            {
                if (int_params->req_params.add->booking_type == PPM_API_BOOKING_TYPE_DOWNLOAD)
                {
                    booking_info->info.ip_event_info.media_info.num_of_media_objects = 1;
                    booking_info->info.ip_event_info.media_info.media_data->media_uri =
                                                        common_param->media_info.pString;
                }
                else
                {
                    booking_info->info.dvb_event_info.media_info.num_of_media_objects = 1;
                    booking_info->info.dvb_event_info.media_info.media_data->media_uri =
                                                        common_param->media_info.pString;
                }
            }
        }

        /* Mandatory param */
        if (NULL != int_params->content_identifier)
        {
            if ((int_params->request_type == PPM_API_REQUEST_OPERATION_TYPE_ADD)
                && (int_params->req_params.add != NULL)
                && (int_params->req_params.add->booking_type == PPM_API_BOOKING_TYPE_DOWNLOAD))
            {
                locator = &(booking_info->info.ip_event_info.evt_loc);
            }
            else
            {
                locator = &(booking_info->info.dvb_event_info.event_loc);
            }

            ppm_int_status |=
                PPM_LA_GetSourceLocatorFromCI(int_params->content_identifier,
                                                locator);

#ifdef _DEBUG
           if ((PPM_INT_STATUS_OK == ppm_int_status)
                && (locator->loc_type == LOCATOR_TYPE_IP_EVENT))
            {
                PPM_LOG_INFO(("Booking IP Event [C%d:P%d:G%d]\n",
                              locator->loc.ip_evt_loc.catalogue_id,
                              locator->loc.ip_evt_loc.programme_id,
                              locator->loc.ip_evt_loc.group_programme_id));
            }
#endif
        }
        else
        {
            ppm_int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("Missing content identifier in PPM params"));
        }

        if ((NULL != (add_param = int_params->req_params.add))
            && (PPM_API_REQUEST_OPERATION_TYPE_ADD == int_params->request_type))
        {
            /* Not mandatory */
            if (NULL != add_param->tbr_info)
            {
                ppm_int_status |=
                    MapTBRInformation(add_param->tbr_info,
                                      &(booking_info->xtv_booking_option));
            }
        }
    }

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}

#if (defined FEATURE_IP_PDL || defined ENABLE_SYNC_AND_GO)
/******************************************************************************
*  Function Name : LocalAgent_GetSessionParams
******************************************************************************/
/*!
*  \brief         Get session start / create info params from PPM request params.
*
*  \param[in]     int_params        - PPM internal structure containing all
*                                     params that are set for current request.
*  \param[out]    session_init_info - Session info required to create a new
*                                     session.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetSessionParams(
                                PPM_INT_PARAMS                 *int_params,
                                XPROGRAM_ID                     xprogram_id,
                                void                           *session_init_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_COMMON_REQUEST_PARAMS *common_params = NULL;
    SESSION_INIT_INFO *p_session_init_info = NULL;


    PPM_DECLARE_FUNCTION(("LocalAgent_GetSessionParams"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == int_params) || (NULL == session_init_info))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("Invalid params"));
    }
    else
    {
        p_session_init_info = (SESSION_INIT_INFO *)session_init_info;
        if (NULL != (common_params = int_params->common_params))
        {
            if (NULL != common_params->session_config)
            {
                p_session_init_info->session_type = (MEDIA_SESSION_TYPE)
                    PPM_LA_MAP2_MSPSessionType(common_params->session_config->session_type, int_params);

                if (E_CDL_MEDIA_SESSION == p_session_init_info->session_type)
                {
                    p_session_init_info->type.cdl.config_info =
                        PPM_LA_MAP2_MSPConfigInfo(common_params->session_config->cfg.download.config_info);
                    p_session_init_info->type.cdl.start_type = (MEDIA_SESSION_START_TYPE)
                        PPM_LA_MAP2_MSPSessionStartType(common_params->session_config->cfg.download.start_type);
                    p_session_init_info->type.cdl.queue_option = (MEDIA_SESSION_QUEUE_OPTION)
                        PPM_LA_MAP2_MSPQueueOptionType(common_params->session_config->cfg.download.queue_option);
                    /* Not supported in MSP as of now */
                    /*
                                    p_session_init_info->type.cdl.start_time = common_params->session_config->start_time;
                                    */
                    p_session_init_info->type.cdl.prog_id = xprogram_id;
                }
                else if (E_ABR_VOD_DLD_MEDIA_SESSION == p_session_init_info->session_type)
                {
                    p_session_init_info->type.abr_vod_dld.config_info =
                        PPM_LA_MAP2_MSPConfigInfo(common_params->session_config->cfg.download.config_info);
                    p_session_init_info->type.abr_vod_dld.start_type = (MEDIA_SESSION_START_TYPE)
                        PPM_LA_MAP2_MSPSessionStartType(common_params->session_config->cfg.download.start_type);
                    p_session_init_info->type.abr_vod_dld.queue_option = (MEDIA_SESSION_QUEUE_OPTION)
                        PPM_LA_MAP2_MSPQueueOptionType(common_params->session_config->cfg.download.queue_option);
                    p_session_init_info->type.abr_vod_dld.prog_id = xprogram_id;
                }
                else if (E_TRANSCODE_MEDIA_SESSION == p_session_init_info->session_type)
                {
                    if (OK != LPS_API_UTIL_GetContentIdentifierFromProgramId(xprogram_id,
                                                                       p_session_init_info->type.transcode.dest_content_identifier))
                    {
                        int_status = PPM_INT_STATUS_NOT_OK;
                        PPM_LOG_ERROR(("Failed to get destination content identifier from program id"));
                    }
                    else
                    {
                        strncpy ((char*)p_session_init_info->type.transcode.src_content_identifier,
                            (char*)int_params->content_identifier,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

                        p_session_init_info->type.transcode.config_info =
                            PPM_LA_MAP2_MSPConfigInfo(common_params->session_config->cfg.transcode.config_info);
                        p_session_init_info->type.transcode.start_type = (MEDIA_SESSION_START_TYPE)
                            PPM_LA_MAP2_MSPSessionStartType(common_params->session_config->cfg.transcode.start_type);
                        p_session_init_info->type.transcode.queue_option = (MEDIA_SESSION_QUEUE_OPTION)
                            PPM_LA_MAP2_MSPQueueOptionType(common_params->session_config->cfg.transcode.queue_option);
                        p_session_init_info->type.transcode.profile_id = common_params->session_config->cfg.transcode.profile_id;
                    }
                }
                else
                {
                    int_status = PPM_INT_STATUS_INVALID_PARAMETER;
                    PPM_LOG_ERROR(("Invalid session type"));
                }
            }
            else
            {
                int_status = PPM_INT_STATUS_INVALID_PARAMETER;
                PPM_LOG_ERROR(("Invalid session config"));
            }
        }
        else
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("Invalid common params"));
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}
#endif
/******************************************************************************
*  Function Name : LocalAgent_IsManualRecurrenceRecordEvent
******************************************************************************/
/*!
*  \brief         Check if given planner event is a part of recurrence TBR.
*
*  \param[in]     xtv_locator   - Already booked planner event.
*  \param[out]    signup_id     - Signup id for.recurrence TBR, that given
*                                 planner event belongs to.
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_IsManualRecurrenceRecordEvent(
                                LOCATOR                        *xtv_locator,
                                XSIGNUP_ID                     *signup_id)
{
    XSIGNUP_HANDLE signup_handle = XSIGNUP_ILLEGAL_HANDLE;
    XTV_BOOKING_TYPE booking_type = XTV_BOOKING_TYPE_UNKNOWN;
    XTV_COLLECTION_TYPE collection_type = XTV_COLLECTION_TYPE_NONE;
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("LocalAgent_IsManualRecurrenceRecordEvent"));
    PPM_LOG_FN_ENTRY();

    if (OK != LPS_API_GetXTVEventBookingType(xtv_locator, &booking_type))
    {
        PPM_LOG_ERROR(("LPS GetXTVEventBookingType failed xpid = [%ld]",
                       xtv_locator->loc.xtv_prog_id));
    }
    else if (XTV_BOOKING_TYPE_MANUAL_RECORD == booking_type)
    {
        collection_type = XTV_COLLECTION_TYPE_SERIES_PLUS_MANUAL_RECORD_RECURRENCE;
        if ((XSTATUS_OK ==
             LPS_API_XSignupGetSignupHandleFromXtvLocator(xtv_locator,
                                                          &collection_type,
                                                          &signup_handle))
            && (ILLEGAL_XSIGNUP_ID != signup_handle.id))
        {
            *signup_id = signup_handle.id;
            int_status = PPM_INT_STATUS_OK;
        }
    }
    else
    {
        /* do nothing */
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : LocalAgent_GetXTVLocatorFromContentIdentifier
******************************************************************************/
/*!
*  \brief         Gets the xtv event locator for the given content identifier
*
*  \param[in]     content_identifier   - Content identifier.
*  \param[out]    locator              - XTV event locator
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetXTVLocatorFromContentIdentifier(
                                unsigned char                  *content_identifier,
                                LOCATOR                        *locator)
{
    PPM_INT_STATUS int_status   = PPM_INT_STATUS_NOT_OK;
    LOCATOR xtv_event_locator   = { 0 };
    XSTATUS stat = XSTATUS_ERROR;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetXTVLocatorFromContentIdentifier"));
    PPM_LOG_FN_ENTRY();

    if (OK ==
        LPS_API_UTIL_GetLocatorFromCU(content_identifier, locator))
    {
        if ((LOCATOR_TYPE_DVB_EVENT == locator->loc_type) ||
            (LOCATOR_TYPE_DVB_REF_EVENT == locator->loc_type) ||
            (LOCATOR_TYPE_DVB_TS_EVENT == locator->loc_type))
        {
            if (XSTATUS_OK ==
                    LPS_API_GetXTVLocatorFromDVBLocatorByRef(locator,
                                                         &xtv_event_locator))
            {
                int_status = PPM_INT_STATUS_OK;
            }
            else if (XSTATUS_OK ==
                (stat = LPS_API_GetXtvLocatorFromDvbLocator(locator, XTV_EVENT_XFILTER_TYPE_RECORDED,
                           &xtv_event_locator)))
            {
                int_status = PPM_INT_STATUS_OK;
            }
            else
            {
                stat = stat;
                PPM_LOG_ERROR(("returns %d ", stat));
            }
        }
        else if (LOCATOR_TYPE_IP_EVENT == locator->loc_type)
        {
            int_status = PPM_DP_UTIL_GetProgIDFromIpProgID(locator->loc.ip_evt_loc.programme_id,
                                                            &xtv_event_locator.loc.xtv_prog_id);
        }
        else if (LOCATOR_TYPE_XTV_EVENT == locator->loc_type)
        {
            /* Default */
            int_status = PPM_INT_STATUS_OK;
            xtv_event_locator = *locator;
        }

        PPM_LOG_INFO(("content_identifier[%s] loc_type[%u] programme_id[%u] int_status[%u]",
               content_identifier, locator->loc_type, xtv_event_locator.loc.xtv_prog_id, int_status));

        if (PPM_INT_STATUS_OK == int_status)
        {
            locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
            locator->loc.xtv_prog_id = xtv_event_locator.loc.xtv_prog_id;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : LocalAgent_GetXTVLocatorFromContentIdentifierForSFRB
******************************************************************************/
/*!
*  \brief		Get the xtv event locator for the given content identifier for the case save from RB,
*	                Created a separate interface to fetch the locator information during the RB playback,
*                      where we should refer only EVENT_REF,START_TIME,TEMP_BOOK,IS_DELET & not
*                      depends on IS_SHOW
*
*
*  \param[in]	  content_identifier   - Content identifier.
*  \param[out]	  locator			   - XTV event locator
*
*  \return		  PPM_INT_STATUS_OK - successful
*				  PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetXTVLocatorFromContentIdentifierForSFRB(
                                unsigned char                  *content_identifier,
                                LOCATOR                        *locator)
{
    PPM_INT_STATUS int_status   = PPM_INT_STATUS_NOT_OK;
    LOCATOR xtv_event_locator   = { 0 };
    XSTATUS stat = XSTATUS_ERROR;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetXTVLocatorFromContentIdentifier"));
    PPM_LOG_FN_ENTRY();

    if (OK ==
        LPS_API_UTIL_GetLocatorFromCU(content_identifier, locator))
    {
        if (LOCATOR_TYPE_DVB_EVENT == locator->loc_type)
        {
            if (XSTATUS_OK ==
                    LPS_API_GetXTVLocatorFromDVBLocatorByRefForSFRB(locator,
                                                         &xtv_event_locator))
            {
                int_status = PPM_INT_STATUS_OK;
            }
            else if (XSTATUS_OK ==
                (stat = LPS_API_GetXtvLocatorFromDvbLocator(locator, XTV_EVENT_XFILTER_TYPE_RECORDED,
                           &xtv_event_locator)))
            {
                int_status = PPM_INT_STATUS_OK;
            }
            else
            {
                stat = stat;
                PPM_LOG_ERROR(("returns %d ", stat));
            }
        }

        PPM_LOG_INFO(("content_identifier[%s] loc_type[%u] programme_id[%u] int_status[%u]",
               content_identifier, locator->loc_type, xtv_event_locator.loc.xtv_prog_id, int_status));

        if (PPM_INT_STATUS_OK == int_status)
        {
            locator->loc_type = LOCATOR_TYPE_XTV_EVENT;
            locator->loc.xtv_prog_id = xtv_event_locator.loc.xtv_prog_id;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}
/******************************************************************************
*  Function Name : LocalAgent_GetPurchaseInfo
******************************************************************************/
/*!
*  \brief         Gets the purchase info from PPM request param
*
*  \param[in]     int_params - PPM internal structure which has required params.
*  \param[out]    LPS_BOOKING_PURCHASE_INFO - Purchase info
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetPurchaseInfo(
                    PPM_INT_PARAMS                 *int_params,
                    LPS_BOOKING_PURCHASE_INFO      *purchase_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;


    PPM_DECLARE_FUNCTION(("LocalAgent_GetPurchaseInfo"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != int_params) && (NULL != int_params->content_identifier)
        && (NULL != purchase_info) && (NULL != int_params->common_params)
        && (NULL != int_params->common_params->purchase_info))
    {
        int_status = MapPPVData(int_params->content_identifier,
                                int_params->common_params->purchase_info,
                                purchase_info);
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : LocalAgent_IsManualRecurrenceRecordEvent
******************************************************************************/
/*!
*  \brief         Check if given planner event is a part of recurrence TBR.
*
*  \param[in]     transcode_id    - Already booked transcode id.
*  \param[out]    trans_signup_id - Series Transcode.signup id
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetSeriesTranscodeSignupId(
            _in_ XULONG transcode_id,
            _out_ XSIGNUP_ID *trans_signup_id)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("LocalAgent_GetSeriesTranscodeSignupId"));
    PPM_LOG_FN_ENTRY();

#if defined(FEATURE_SYNC_AND_GO) && defined(FEATURE_SERIES_TRANSCODE_SUPPORT)
    if (XSTATUS_OK == LPS_API_GetSeriesTranscodeSignupId(
                            transcode_id, trans_signup_id))
    {
        int_status = PPM_INT_STATUS_OK;
        PPM_LOG_INFO(("LPS_API_GetSeriesTranscodeSignupId Success \
                transcode_id[%ld] trans_signup_id[%ld]",transcode_id, *trans_signup_id));
    }
    else
#endif
    {
        int_status = PPM_INT_STATUS_FEATURE_NOT_SUPPORTED;
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/******************************************************************************
*  Function Name : LocalAgent_GetPurchaseAuxiliaryData
******************************************************************************/
/*!
*  \brief         Gets the auxilairy purchase data from PPM request param
*
*  \param[in]     int_params - PPM internal structure which has required params.
*  \param[out]    LPS_BOOKING_PURCHASE_INFO - Purchase info
*
*  \return        PPM_INT_STATUS_OK - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS LocalAgent_GetPurchaseAuxiliaryData(
                    PPM_INT_PARAMS                 *int_params,
                    LPS_BOOKING_PURCHASE_INFO      *purchase_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;


    PPM_DECLARE_FUNCTION(("LocalAgent_GetPurchaseAuxiliaryData"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != int_params) && (NULL != int_params->content_identifier)
        && (NULL != purchase_info) &&(NULL != int_params->common_params) &&
        (NULL != int_params->common_params->aux_data))
    {
        if (PPM_INT_STATUS_OK == LocalAgent_GetXTVLocatorFromContentIdentifier(
                                                int_params->content_identifier,
                                                &(purchase_info->xtv_event_locator)))
        {
            int_status = MapPurchaseAuxiliaryData(
                                    int_params->common_params->aux_data,
                                    &(purchase_info->ppv_aux_data));
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/* @brief : Get DVB Service/Event/IP locator from content identifier */
PPM_INT_STATUS PPM_LA_GetSourceLocatorFromCI(
                                unsigned char                  *content_identifier,
                                LOCATOR                        *locator)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    LOCATOR dvb_event_locator = {0};

    PPM_DECLARE_FUNCTION(("PPM_LA_GetSourceLocatorFromCI"));
    PPM_LOG_FN_ENTRY();

    if (OK ==
        LPS_API_UTIL_GetLocatorFromCU(content_identifier, locator))
    {
        int_status = PPM_INT_STATUS_OK;

        if (LOCATOR_TYPE_XTV_EVENT == locator->loc_type)
        {
            if (XSTATUS_OK ==
                LPS_API_GetXTVEventSchedulerEventLocator(locator,
                                                         &dvb_event_locator))
            {
                *locator = dvb_event_locator;
            }
            else
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return int_status;
}

/* @brief : Map PPM service info, LPS service info      */
static PPM_INT_STATUS MapServiceInformation(
                                PPM_API_SERVICE_INFO            *ppm_api_service_info,
                                XTV_BOOKABLE_EVENT              *xtv_bookable_event)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t str_len = 0;

    PPM_DECLARE_FUNCTION(("MapServiceInformation"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != ppm_api_service_info) && (NULL != xtv_bookable_event))
    {
        xtv_bookable_event->service_info.pseudo_ch =
            ppm_api_service_info->channel_number;
        xtv_bookable_event->service_info.serv_type =
            ppm_api_service_info->service_type;

        str_len = MAX_DVB_TITLE;
        if (PPM_INT_STATUS_OK ==
            CopyPPMAPIString(ppm_api_service_info->service_name, &str_len,
                             xtv_bookable_event->ext_service_info.title))
        {
            xtv_bookable_event->ext_service_info.title_length = str_len;
            ppm_int_status = PPM_INT_STATUS_OK;
        }
    }

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}

/* @brief : Map PPM DVB event info, LPS bookable event info     */
static PPM_INT_STATUS MapDVBEventInformation(
                                PPM_API_DVB_EVENT_INFO         *ppm_api_dvb_event_info,
                                XTV_BOOKABLE_EVENT             *xtv_bookable_event)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t str_len = 0;

    PPM_DECLARE_FUNCTION(("MapDVBEventInformation"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != ppm_api_dvb_event_info) && (NULL != xtv_bookable_event))
    {
        str_len = EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN - 1;
        if (PPM_INT_STATUS_OK ==
            CopyPPMAPIString(ppm_api_dvb_event_info->event_name, &str_len,
                             xtv_bookable_event->event_info.evt_grid.event_title))
        {
            xtv_bookable_event->event_info.evt_grid.event_duration =
                ppm_api_dvb_event_info->event_duration;
            xtv_bookable_event->event_info.evt_grid.event_rating =
                ppm_api_dvb_event_info->rating;
            xtv_bookable_event->event_info.evt_grid.event_content =
                ppm_api_dvb_event_info->content;
            xtv_bookable_event->event_info.evt_grid.user_nibble =
                ppm_api_dvb_event_info->genre;

            APIAnsiTimeTypeToNdsTime((const ULONG *)&(ppm_api_dvb_event_info->event_start_time),
                &(xtv_bookable_event->event_info.evt_grid.start_date_time));

            str_len = SYNOPSIS_MAX_SIZE + PREFIX_AND_TER_LEN - 1;
            CopyPPMAPIString(ppm_api_dvb_event_info->ext_event_desc,
                             &str_len, xtv_bookable_event->event_info.evt_grid.synopsis);

            ppm_int_status = PPM_INT_STATUS_OK;
        }
    }

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}

/* @brief : Map PPM DVB event info, LPS bookable event info     */
#ifdef ENABLE_IBSI_SUPPORT
static PPM_INT_STATUS MapIBSIEventInformation(
                                PPM_API_IBSI_EVENT_INFO         *ppm_api_ibsi_event_info,
                                XTV_BOOKABLE_EVENT             *xtv_bookable_event)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t str_len = 0;

    PPM_DECLARE_FUNCTION(("MapIBSIEventInformation"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != ppm_api_ibsi_event_info) && (NULL != xtv_bookable_event))
    {
        xtv_bookable_event->event_info.ibsi_event_info.start_date_time = ppm_api_ibsi_event_info->start_date_time;
        xtv_bookable_event->event_info.ibsi_event_info.duration = ppm_api_ibsi_event_info->duration;
        xtv_bookable_event->event_info.ibsi_event_info.genre = ppm_api_ibsi_event_info->genre;
        xtv_bookable_event->event_info.ibsi_event_info.sub_genre = ppm_api_ibsi_event_info->sub_genre;
        xtv_bookable_event->event_info.ibsi_event_info.flags= ppm_api_ibsi_event_info->flags;
        xtv_bookable_event->event_info.ibsi_event_info.epg_info_bits = ppm_api_ibsi_event_info->epg_info_bits;
        xtv_bookable_event->event_info.ibsi_event_info.content_id = ppm_api_ibsi_event_info->content_id;
        xtv_bookable_event->event_info.ibsi_event_info.content_id_expiry_date = ppm_api_ibsi_event_info->content_id_expiry_date;
        xtv_bookable_event->event_info.ibsi_event_info.group_type = ppm_api_ibsi_event_info->group_type;
        xtv_bookable_event->event_info.ibsi_event_info.group_id = ppm_api_ibsi_event_info->group_id;
        xtv_bookable_event->event_info.ibsi_event_info.group_id_expiry_date = ppm_api_ibsi_event_info->group_id_expiry_date;
        xtv_bookable_event->event_info.ibsi_event_info.event_description_length = ppm_api_ibsi_event_info->event_description_length;

         if (ppm_api_ibsi_event_info->event_name_length> 0)
         {
            if(ppm_api_ibsi_event_info->event_name_length > EPGE_NV_MAX_EVENT_NAME_SIZE)
            {
                xtv_bookable_event->event_info.ibsi_event_info.event_name_length = EPGE_NV_MAX_EVENT_NAME_SIZE;
            }
            else
            {
                xtv_bookable_event->event_info.ibsi_event_info.event_name_length = ppm_api_ibsi_event_info->event_name_length;
            }
            memcpy(xtv_bookable_event->event_info.ibsi_event_info.event_name, ppm_api_ibsi_event_info->event_name, xtv_bookable_event->event_info.ibsi_event_info.event_name_length );
         }
        if (ppm_api_ibsi_event_info->event_description_length > 0)
        {
            if(ppm_api_ibsi_event_info->event_description_length> SYNOPSIS_MAX_SIZE)
            {
                xtv_bookable_event->event_info.ibsi_event_info.event_description_length= SYNOPSIS_MAX_SIZE;
            }
            else
            {
                xtv_bookable_event->event_info.ibsi_event_info.event_description_length = ppm_api_ibsi_event_info->event_description_length;
            }
            memcpy(xtv_bookable_event->event_info.ibsi_event_info.event_description, ppm_api_ibsi_event_info->event_description, ppm_api_ibsi_event_info->event_description_length);
        }
        ppm_int_status = PPM_INT_STATUS_OK;

    }

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}
#endif

/* @brief : Map PPM ip event info, LPS bookable ip event info   */
static PPM_INT_STATUS MapIPEventInformation(
                                PPM_API_IP_EVENT_INFO          *ppm_api_ip_event_info,
                                IP_EVENT                       *ip_event)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t str_len = 0;

    PPM_DECLARE_FUNCTION(("MapIPEventInformation"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != ip_event) && (NULL != ppm_api_ip_event_info))
    {
        ip_event->event_content = ppm_api_ip_event_info->event_content;
        ip_event->event_rating = ppm_api_ip_event_info->event_rating;
        ip_event->event_category = ppm_api_ip_event_info->event_category;
        ip_event->is_series = ppm_api_ip_event_info->is_series;
        ip_event->event_content_type = ppm_api_ip_event_info->event_content_type;
        ip_event->asset_resolution_type =
                ppm_api_ip_event_info->asset_resolution_type;
        ip_event->group_program_id = ppm_api_ip_event_info->group_program_id;
        ip_event->event_duration = ppm_api_ip_event_info->event_duration;
        ip_event->event_estimated_size =
                ppm_api_ip_event_info->event_estimated_size;
        ip_event->event_expected_size =
                ppm_api_ip_event_info->event_expected_size;
        ip_event->catchup_evt_start_time =
                ppm_api_ip_event_info->catchup_evt_start_time;
        ip_event->ip_event_type = ppm_api_ip_event_info->ip_event_type;

        str_len = SYNOPSIS_MAX_SIZE + PREFIX_AND_TER_LEN - 1;
        CopyPPMAPIString(ppm_api_ip_event_info->event_synopsis, &str_len,
                            ip_event->event_synopsis);

        str_len = EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN - 1;
        CopyPPMAPIString(ppm_api_ip_event_info->event_name, &str_len,
                            ip_event->event_name);

        str_len = EPGE_MAX_CONTENT_URL_LEN + PREFIX_AND_TER_LEN - 1;
        CopyPPMAPIString(ppm_api_ip_event_info->oecm_url, &str_len,
                            ip_event->oecm_url);

        str_len = DOWNLOAD_ID_MAX_SIZE - 1;
        CopyPPMAPIString(ppm_api_ip_event_info->download_id, &str_len,
                            ip_event->download_id);

        str_len = MAX_CONTENT_URL_LEN + PREFIX_AND_TER_LEN - 1;
        CopyPPMAPIString(ppm_api_ip_event_info->url, &str_len,
                            ip_event->url);

        str_len = EPGE_MAX_ASSET_ID_LENGTH;
        if (PPM_INT_STATUS_OK == CopyPPMAPIString(ppm_api_ip_event_info->asset_id, &str_len,
                            ip_event->asset_id))
        {
            ip_event->asset_id_len = str_len;
        }

        str_len = EPGE_MAX_FECM_LENGTH;
        if (PPM_INT_STATUS_OK ==
            CopyPPMAPIString(ppm_api_ip_event_info->fecm, &str_len, ip_event->fecm))
        {
            ip_event->fecm_len = str_len;
        }

        str_len = EPGE_MAX_EPG_BIT_INFO_LENGTH;
        CopyPPMAPIString(ppm_api_ip_event_info->epg_info_data, &str_len,
                         ip_event->epg_info_data);

        str_len = EPGE_MAX_DVB_EXTENDED_EVENT_INFO_LEN + PREFIX_AND_TER_LEN - 1;
        CopyPPMAPIString(ppm_api_ip_event_info->ext_event_info, &str_len,
                         ip_event->ext_event_info);

        ppm_int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}

/* @brief : Map PPM purchase data to, LPS purchase info      */
static PPM_INT_STATUS MapPPVData(unsigned char                 *content_identifier,
                                 PPM_API_PURCHASE_INFO         *ppm_api_purchase_info,
                                 LPS_BOOKING_PURCHASE_INFO     *purchase_info)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t len = 0;
    LOCATOR locator = {0};

    PPM_DECLARE_FUNCTION(("MapPPVData"));
    PPM_LOG_FN_ENTRY();

    if (NULL != ppm_api_purchase_info)
    {
        purchase_info->purchase_slot_number =
                                    (TAG)(ULONG)ppm_api_purchase_info->purchase_slot_number;
        purchase_info->purchase_id_data.expiration_date =
                                    (ULONG)ppm_api_purchase_info->expiration_date;
        purchase_info->purchase_id_data.viewed = (BYTE)ppm_api_purchase_info->viewed;
        purchase_info->purchase_id_data.reported = (BYTE)ppm_api_purchase_info->reported;
        purchase_info->purchase_id_extra_data.ca_service_id =
                                    (ULONG)ppm_api_purchase_info->ca_service_id;
        purchase_info->purchase_id_extra_data.purchase_date =
                                    (ULONG)ppm_api_purchase_info->purchase_date;

        len = EPGE_MAX_PRICE_STRING_LENGTH - 1;
        CopyPPMAPIString(&(ppm_api_purchase_info->price_array),
                         &len, purchase_info->price_array);
        len = EPGE_NV_EXTENDED_PURCHASE_BUFFER_SIZE;
        CopyPPMAPIStringToBuffer(&(ppm_api_purchase_info->ex_purchase_data),
                         &len, purchase_info->ex_purchase_data);

        purchase_info->ppv_type = ppm_api_purchase_info->ppv_type;
        purchase_info->entitlement_type =
                        (UBYTE)ppm_api_purchase_info->entitlement_type;
        purchase_info->entitlement_status =
                        (UBYTE)ppm_api_purchase_info->entitlement_status;
        purchase_info->final_expiration_date =
                        (ULONG)ppm_api_purchase_info->final_expiration_date;
        purchase_info->nvram_slot_number =
                        (UBYTE)ppm_api_purchase_info->nvram_slot_number;

        if ((NULL != content_identifier) &&
            (PPM_INT_STATUS_OK ==
                LPS_API_UTIL_GetLocatorFromCU(content_identifier, &locator)))
        {
            if ((LOCATOR_TYPE_DVB_EVENT == locator.loc_type) ||
                (LOCATOR_TYPE_DVB_REF_EVENT == locator.loc_type) ||
                (LOCATOR_TYPE_DVB_TS_EVENT == locator.loc_type))
            {
                purchase_info->dvb_event_locator = locator;
                LPS_API_GetXTVLocatorFromDVBLocatorByRef(&locator,
                                    &purchase_info->xtv_event_locator);
            }
            else if (LOCATOR_TYPE_XTV_EVENT == locator.loc_type)
            {
                purchase_info->xtv_event_locator = locator;
                LPS_API_GetXTVEventSchedulerEventLocator(&locator,
                                    &purchase_info->dvb_event_locator);
            }
        }
        ppm_int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}


/* @brief : Map PPM purchase aux data to lps purchase aux data structure */
static PPM_INT_STATUS MapPurchaseAuxiliaryData(
                         PPM_API_PURCHASE_AUXILIARY_DATA    *ppm_api_purchase_aux_data,
                         LPS_PURCHASE_AUXILIARY_DATA        *purchase_aux_data)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("MapPurchaseAuxiliaryData"));
    PPM_LOG_FN_ENTRY();

    if (NULL != ppm_api_purchase_aux_data)
    {
        purchase_aux_data->offer_id = (ULONG)ppm_api_purchase_aux_data->offer_id;
        purchase_aux_data->action_type = ppm_api_purchase_aux_data->action_type;
        ppm_int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}

/* @brief : Map PPM TBR params to, LPS / XTV TBR booking options    */
static PPM_INT_STATUS MapTBRInformation(
                                PPM_API_TBR_INFO               *ppm_api_tbr_info,
                                XTV_EVENT_BOOKING_OPTION       *booking_option)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    MANUAL_RECORD_BOOKING_OPTION *manrec_option = NULL;
    uint32_t length = 0;

    PPM_DECLARE_FUNCTION(("MapTBRInformation"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != ppm_api_tbr_info) && (NULL != booking_option))
    {
        manrec_option = &(booking_option->manual_record_option);

        manrec_option->manual_record_start_time =
                    (XULONG) ppm_api_tbr_info->start_date_time;
        manrec_option->manual_record_duration =
                    (XULONG) ppm_api_tbr_info->duration;
        manrec_option->manual_record_end_time =
                    (XULONG) ppm_api_tbr_info->expiry_date_time;
        manrec_option->number_of_recordings_on_disk =
                    (XUSHORT) ppm_api_tbr_info->max_recorded_events;
        manrec_option->manual_record_frequency =
                    (XUSHORT) ppm_api_tbr_info->time_freq_info.time_frequency_type;
        booking_option->manual_record_option.manual_record_select_days =
                    (XUCHAR) ppm_api_tbr_info->time_freq_info.week_days_mask;

        if (NULL != ppm_api_tbr_info->title)
        {
            length = EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN - 1;
            CopyPPMAPIString(ppm_api_tbr_info->title, &length,
                             booking_option->manual_record_option.manual_record_title);
        }
        ppm_int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}

/* @brief : Map PPM TBR params to, LPS / XTV TBR booking options    */
static PPM_INT_STATUS MapTBRTitle(
                                PPM_API_STRING                 *ppm_api_title,
                                XTV_EVENT_BOOKING_OPTION       *booking_option)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;
    uint32_t length = EPGE_NV_MAX_EVENT_NAME_SIZE + PREFIX_AND_TER_LEN - 1;

    PPM_DECLARE_FUNCTION(("MapTBRInformation"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != ppm_api_title) && (NULL != booking_option))
    {
        CopyPPMAPIString(ppm_api_title, &length,
                         booking_option->manual_record_option.manual_record_title);

        ppm_int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(ppm_int_status);
    return ppm_int_status;
}

/* @brief : Copy PPMAPIString to a buffer without null termination */
static PPM_INT_STATUS CopyPPMAPIStringToBuffer(
                                PPM_API_STRING                  *src_string,
                                uint32_t                        *length,
                                UBYTE                           *dst_buffer)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;

    if (IsValidPPMAPIString(src_string, length))
    {
        memcpy(dst_buffer, src_string->pString, *length);
        ppm_int_status = PPM_INT_STATUS_OK;
    }

    return ppm_int_status;
}

/* @brief : Copy PPMAPIString to null terminated simple character string */
static PPM_INT_STATUS CopyPPMAPIString(
                                PPM_API_STRING                  *src_string,
                                uint32_t                        *length,
                                UBYTE                           *dst_string)
{
    PPM_INT_STATUS ppm_int_status = PPM_INT_STATUS_NOT_OK;

    if (IsValidPPMAPIString(src_string, length))
    {
        memcpy(dst_string, src_string->pString, *length);
        dst_string[*length] = '\0';
        ppm_int_status = PPM_INT_STATUS_OK;
    }

    return ppm_int_status;
}

/* @brief : Is PPM String param valid */
static bool IsValidPPMAPIString(PPM_API_STRING                 *ppm_string,
                                uint32_t                       *length)
{
    bool ret = false;

    PPM_DECLARE_FUNCTION(("IsValidPPMAPIString"));
    PPM_LOG_FN_ENTRY();

    if ((NULL != ppm_string) && (NULL != ppm_string->pString)
        && (ppm_string->string_len > 0))
    {
        if (ppm_string->string_len < *length)
        {
            *length = ppm_string->string_len;
        }
        ret = true;
    }

    return ret;
}

