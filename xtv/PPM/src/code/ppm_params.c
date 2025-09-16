/*****************************************************************************
*  Copyright (c) 2012  : NDS Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : PPM
*  Task/Module Name    : PPM parameter related implementation
*  File Name           : ppm_param.c
*  Author              : Dilip Kumar
*  Originated          :
*
*  Description         : Implementation of PPM parameter interfaces.
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72*/

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string.h>

#include "diag_log.h"


/* API includes */
#include "apippm.h"
#include "apigui.h"

/* Internal Includes */
#include "ppm_internal.h"
#include "ppm_mem.h"
#include "ppm_util.h"
#include "ppm_param.h"
#include "ppm_log.h"

/*lint +e19 +e612* +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72*/

#define PPM_PARAM_RANGE_CHECK(val, ll, ul)      \
    (val <= ll) || (val >= ul)

#define PPM_PARAM_VALIDATE_BOOL(val)            \
    ((val) != 0 && (val) != 1)

static PPM_INT_STATUS PPM_PARAM_CopyContentIdentifier(
                                unsigned char                  *src_identifier,
                                unsigned char                 **dest_identfier);

static PPM_INT_STATUS PPM_PARAM_CopyTBRInfo(
                                PPM_API_TBR_INFO               *src_tbr_info,
                                PPM_API_TBR_INFO              **dest_tbr_info);

static PPM_INT_STATUS PPM_PARAM_Copy_PPMAPIStr(
                                PPM_API_STRING                 *src,
                                PPM_API_STRING                **dest);

static PPM_INT_STATUS PPM_PARAM_Copy_PPMAPIStrEx(
                                PPM_API_STRING                 *src_ppm_api_string,
                                PPM_API_STRING                *dest_ppm_api_string);

static PPM_INT_STATUS PPM_PARAM_CopyPPVData(
                                PPM_API_PURCHASE_INFO          *src_purchase_info,
                                PPM_API_PURCHASE_INFO         **dest_purchase_info);

static PPM_INT_STATUS PPM_PARAM_CopyPurchaseAuxiliaryData(
                        PPM_API_PURCHASE_AUXILIARY_DATA          *src_purchase_aux_data,
                        PPM_API_PURCHASE_AUXILIARY_DATA         **dest_purchase_aux_data);

static PPM_INT_STATUS PPM_PARAM_CopyIPEventInfo(
                                PPM_API_IP_EVENT_INFO          *src_ip_event_info,
                                PPM_API_IP_EVENT_INFO         **dest_ip_event_info);

#ifndef ENABLE_IBSI_SUPPORT
static PPM_INT_STATUS PPM_PARAM_CopyDVBEventInfo(
                                PPM_API_DVB_EVENT_INFO         *src_dvb_event_info,
                                PPM_API_DVB_EVENT_INFO        **dest_dvb_event_info);
#else
static PPM_INT_STATUS PPM_PARAM_CopyIBSIEventInfo(
                                PPM_API_IBSI_EVENT_INFO *src_ibsi_event_info,
                                PPM_API_IBSI_EVENT_INFO        **dest_ibsi_event_info);
#endif

static PPM_INT_STATUS PPM_PARAM_CopyServiceInfo(
                                PPM_API_SERVICE_INFO           *src_service_info,
                                PPM_API_SERVICE_INFO          **dest_service_info);

static PPM_INT_STATUS PPM_PARAM_CopySessionConfiguration(
                                    PPM_API_SESSION_CONFIG *src_session_config,
                                    PPM_API_SESSION_CONFIG **dst_session_config);

static PPM_INT_STATUS PPM_PARAM_CopyAddBookmarkInfo(
                                    PPM_API_ADD_BOOKMARK_INFO *src_add_bookmark_info,
                                    PPM_API_ADD_BOOKMARK_INFO **dest_add_bookmark_info);

static PPM_INT_STATUS PPM_PARAM_CopyRemoveBookmarkInfo(
                                    PPM_API_REMOVE_BOOKMARK_INFO *src_remove_bookmark_info,
                                    PPM_API_REMOVE_BOOKMARK_INFO **dest_remove_bookmark_info);

static PPM_INT_STATUS PPM_PARAM_CopyBookmarkInfo(
                                    PPM_API_BOOKMARK_OPERATION_INFO *src_bookmark_info,
                                    PPM_API_BOOKMARK_OPERATION_INFO **dest_bookmark_info);

static PPM_INT_STATUS PPM_PARAM_Delete_PPMAPIStr(
                                PPM_API_STRING                 *p_target);

static PPM_INT_STATUS PPM_PARAM_Delete_PPMAPIStrEx(
                                PPM_API_STRING                 *ppm_api_str);

static PPM_INT_STATUS PPM_PARAM_DeleteTBRInfo(
                                PPM_API_TBR_INFO               *p_tbr_info);

static PPM_INT_STATUS PPM_PARAM_DeletePPVData(
                                PPM_API_PURCHASE_INFO          *purchase_info);

static PPM_INT_STATUS PPM_PARAM_DeletePurchaseAuxiliarydata(
                                PPM_API_PURCHASE_AUXILIARY_DATA *purchase_aux_data);

static PPM_INT_STATUS PPM_PARAM_DeleteIPEventInfo(
                                PPM_API_IP_EVENT_INFO          *ip_event_info);

static PPM_INT_STATUS PPM_PARAM_DeleteDVBEventInfo(
                                PPM_API_DVB_EVENT_INFO         *dvb_event_info);

static PPM_INT_STATUS PPM_PARAM_DeleteIBSIEventInfo(
                                PPM_API_IBSI_EVENT_INFO *ibsi_event_info);

static PPM_INT_STATUS PPM_PARAM_DeleteServiceInfo(
                                PPM_API_SERVICE_INFO           *service_info);

static PPM_INT_STATUS PPM_PARAM_DeleteSessionConfig(
                                PPM_API_SESSION_CONFIG         *session_config);

static PPM_INT_STATUS PPM_PARAM_DeleteBookmarkInfo(
                                PPM_API_BOOKMARK_OPERATION_INFO *p_bookmark_info);

static PPM_INT_STATUS PPM_PARAM_LIST_NODE_CopyParam(
                                PPM_API_REQUEST_OPERATION_TYPE  request_type,
                                PPM_API_PARAMETER              *api_param,
                                PPM_INT_PARAM_LIST             *param_node);

static PPM_INT_STATUS PPM_PARAM_REQUEST_COMMON_CopyParam(
                                PPM_API_PARAMETER              *api_param,
                                PPM_COMMON_REQUEST_PARAMS     **common);

static PPM_INT_STATUS PPM_PARAM_ADD_REQUEST_CopyParam(
                                PPM_API_PARAMETER              *api_param,
                                PPM_ADD_REQUEST_PARAMS        **add);

static PPM_INT_STATUS PPM_PARAM_UPDATE_REQUEST_CopyParam(
                                PPM_API_PARAMETER              *api_param,
                                PPM_UPDATE_REQUEST_PARAMS     **update);

static PPM_INT_STATUS PPM_PARAM_CANCEL_REQUEST_CopyParam(
                                PPM_API_PARAMETER              *api_param,
                                PPM_CANCEL_REQUEST_PARAMS     **cancel);

static PPM_INT_STATUS PPM_PARAM_FETCH_REQUEST_CopyParam(
                                PPM_API_PARAMETER            *api_param,
                                PPM_FETCH_REQUEST_PARAMS     **fetch_params);

static PPM_INT_STATUS PPM_PARAM_Destroy(
                                PPM_INT_PARAMS                 *int_params);

static PPM_INT_STATUS PPM_PARAM_COMMON_REQUEST_ParamDestroy(
                                PPM_COMMON_REQUEST_PARAMS      *common_params);

static PPM_INT_STATUS PPM_PARAM_ADD_REQUEST_ParamDestroy(
                                PPM_ADD_REQUEST_PARAMS         *booking_param);

static PPM_INT_STATUS PPM_PARAM_UPDATE_REQUEST_ParamDestroy(
                                PPM_UPDATE_REQUEST_PARAMS      *update_param);

static PPM_INT_STATUS PPM_PARAM_CANCEL_REQUEST_ParamDestroy(
                                PPM_CANCEL_REQUEST_PARAMS      *cancel_param);

static PPM_INT_STATUS PPM_PARAM_FETCH_REQUEST_ParamDestroy(
                                PPM_FETCH_REQUEST_PARAMS         *fetch_param);

static PPM_INT_STATUS PPM_PARAM_Validate_SessionControlData(
                                PPM_API_SESSION_CONTROL_DATA   *session_control);

static PPM_INT_STATUS PPM_PARAM_Validate_BookmarkInfo(
                                PPM_API_BOOKMARK_OPERATION_INFO *p_bookmark_info);


/* Function Definitions */
/******************************************************************************
*  Function Name : PPM_PARAM_CopyContentIdentifier
******************************************************************************/
/*!
*  \brief         Copy content identifier
*
*  \param[in]     src_identifier - src content identifier
*  \param[out]    dest_identfier - dest content identifier (resultant)
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_CopyContentIdentifier(
                                unsigned char                  *src_identifier,
                                unsigned char                 **dest_identfier)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    unsigned char *p_content_identifier = NULL;
    uint16_t content_identfier_len = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN + 1;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CopyContentIdentifier"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_identifier) ||
        (NULL == dest_identfier))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else if (NULL == (p_content_identifier = PPM_Malloc(content_identfier_len)))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
        PPM_LOG_ERROR(("NOT_ENOUGH_MEMORY"));
    }
    else
    {
        APIStrnCpy(p_content_identifier, src_identifier, content_identfier_len);
        *dest_identfier = p_content_identifier;
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_Copy_PPMAPIStr
******************************************************************************/
/*!
*  \brief         Copy ppm string
*
*  \param[in]     src_ppm_api_string  - soure string
*  \param[out]    dest_ppm_api_string - destination string
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_Copy_PPMAPIStr(
                                PPM_API_STRING                 *src_ppm_api_string,
                                PPM_API_STRING                **dest_ppm_api_string)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_STRING *p_ppm_api_str = NULL;
    unsigned char *p_str = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_Copy_PPMAPIStr"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_ppm_api_string) ||
        (NULL == dest_ppm_api_string) ||
        (NULL == src_ppm_api_string->pString) ||
        (0U == src_ppm_api_string->string_len))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else if (NULL == (p_ppm_api_str = PPM_Malloc(sizeof(PPM_API_STRING))))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
        PPM_LOG_ERROR(("NOT_ENOUGH_MEMORY"));
    }
    else if (NULL ==
             (p_str = PPM_Malloc((src_ppm_api_string->string_len)+1)))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
        PPM_LOG_ERROR(("NOT_ENOUGH_MEMORY"));
    }
    else
    {
        memcpy(p_str, src_ppm_api_string->pString,
               src_ppm_api_string->string_len);
        p_str[src_ppm_api_string->string_len] = '\0';
        p_ppm_api_str->pString = p_str;
        p_ppm_api_str->string_len = src_ppm_api_string->string_len;

        *dest_ppm_api_string = p_ppm_api_str;
        int_status = PPM_INT_STATUS_OK;
    }

    /* Clean up in case of failure */
    if (PPM_INT_STATUS_OK != int_status)
    {
        (void) PPM_PARAM_Delete_PPMAPIStr(p_ppm_api_str);
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_Copy_PPMAPIStrEx
******************************************************************************/
/*!
*  \brief         Copy ppm string, malloc is used only once
*
*  \param[in]     src_ppm_api_string  - soure string
*  \param[out]    dest_ppm_api_string - destination string
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_Copy_PPMAPIStrEx(
                                PPM_API_STRING                 *src_ppm_api_string,
                                PPM_API_STRING                *dest_ppm_api_string)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    uint8_t *p_str = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_Copy_PPMAPIStrEx"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_ppm_api_string->pString) ||
        (0U == src_ppm_api_string->string_len))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else if (NULL ==
             (p_str = PPM_Malloc((src_ppm_api_string->string_len)+1)))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
        PPM_LOG_ERROR(("NOT_ENOUGH_MEMORY"));
    }
    else
    {
        memcpy(p_str, src_ppm_api_string->pString,
               src_ppm_api_string->string_len);
        p_str[src_ppm_api_string->string_len] = '\0';
        dest_ppm_api_string->pString = p_str;
        dest_ppm_api_string->string_len = src_ppm_api_string->string_len;

        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}


/******************************************************************************
*  Function Name : PPM_PARAM_CopyTBRInfo
******************************************************************************/
/*!
*  \brief         Copy PPM TBR info parameter
*
*  \param[in]     src_tbr_info  - source TBR info parameter
*  \param[out]    dest_tbr_info - destination TBR info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_CopyTBRInfo(
                                    PPM_API_TBR_INFO               *src_tbr_info,
                                    PPM_API_TBR_INFO              **dest_tbr_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_TBR_INFO *p_tbr_info = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CopyTBRInfo"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_tbr_info) ||
        (NULL == dest_tbr_info))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else if (NULL == (p_tbr_info = PPM_Malloc(sizeof(PPM_API_TBR_INFO))))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
        PPM_LOG_ERROR(("NOT_ENOUGH_MEMORY"));
    }
    else
    {
        memset(p_tbr_info, 0x00, sizeof(PPM_API_TBR_INFO));
        memcpy(p_tbr_info, src_tbr_info, sizeof(PPM_API_TBR_INFO));

        if (NULL != (p_tbr_info->title))
        {
            int_status =
                PPM_PARAM_Copy_PPMAPIStr(src_tbr_info->title, &(p_tbr_info->title));
        }
        else
        {
            int_status = PPM_INT_STATUS_OK;
        }
    }

    if (PPM_INT_STATUS_OK != int_status)
    {
        PPM_PARAM_DeleteTBRInfo(p_tbr_info);
    }
    else
    {
        *dest_tbr_info = p_tbr_info;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_CopyPPVData
******************************************************************************/
/*!
*  \brief         Copy PPM PPV / Purchase info parameter
*
*  \param[in]     src_purchase_info  - source PPV info parameter
*  \param[out]    dest_purchase_info - destination PPV info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_CopyPPVData(
                                    PPM_API_PURCHASE_INFO          *src_purchase_info,
                                    PPM_API_PURCHASE_INFO         **dest_purchase_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_PURCHASE_INFO *p_purchase_info = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CopyPPVData"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_purchase_info) ||
        (NULL == dest_purchase_info))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else if (NULL == (p_purchase_info = PPM_Malloc(sizeof(PPM_API_PURCHASE_INFO))))
    {
     int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }
    else
    {
        memset(p_purchase_info, 0x00, sizeof(PPM_API_PURCHASE_INFO));
        p_purchase_info->purchase_slot_number = src_purchase_info->purchase_slot_number;
        p_purchase_info->expiration_date = src_purchase_info->expiration_date;
        p_purchase_info->viewed = src_purchase_info->viewed;
        p_purchase_info->reported = src_purchase_info->reported;
        p_purchase_info->ca_service_id = src_purchase_info->ca_service_id;
        p_purchase_info->purchase_date = src_purchase_info->purchase_date;
        PPM_PARAM_Copy_PPMAPIStrEx(&(src_purchase_info->price_array),
                                 &(p_purchase_info->price_array));
        PPM_PARAM_Copy_PPMAPIStrEx(&(src_purchase_info->ex_purchase_data),
                                 &(p_purchase_info->ex_purchase_data));
        p_purchase_info->ppv_type = src_purchase_info->ppv_type;
        p_purchase_info->entitlement_type = src_purchase_info->entitlement_type;
        p_purchase_info->entitlement_status = src_purchase_info->entitlement_status;
        p_purchase_info->final_expiration_date = src_purchase_info->final_expiration_date;
        p_purchase_info->nvram_slot_number = src_purchase_info->nvram_slot_number;

        *dest_purchase_info = p_purchase_info;
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_CopyPurchaseAuxiliaryData
******************************************************************************/
/*!
*  \brief         Copy PPM PPV / Purchase info parameter
*
*  \param[in]     src_purchase_aux_data  - source Purchase auxiliary data
*  \param[out]    dest_purchase_aux_data - destination Purchase auxiliary data
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_CopyPurchaseAuxiliaryData(
    PPM_API_PURCHASE_AUXILIARY_DATA          *src_purchase_aux_data,
    PPM_API_PURCHASE_AUXILIARY_DATA         **dest_purchase_aux_data)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_PURCHASE_AUXILIARY_DATA *p_purchase_aux_data = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CopyPurchaseAuxiliaryData"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_purchase_aux_data) ||
        (NULL == dest_purchase_aux_data))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else if (NULL == (p_purchase_aux_data = PPM_Malloc(sizeof(PPM_API_PURCHASE_AUXILIARY_DATA))))
    {
     int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }
    else
    {
        memset(p_purchase_aux_data, 0x00, sizeof(PPM_API_PURCHASE_AUXILIARY_DATA));
        p_purchase_aux_data->offer_id = src_purchase_aux_data->offer_id;
        p_purchase_aux_data->action_type = src_purchase_aux_data->action_type;

        *dest_purchase_aux_data = p_purchase_aux_data;
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_CopyIPEventInfo
******************************************************************************/
/*!
*  \brief         Copy PPM IP Event info parameter
*
*  \param[in]     src_ip_event_info  - source IP Event info parameter
*  \param[out]    dest_ip_event_info - destination IP Event info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_CopyIPEventInfo(
                                PPM_API_IP_EVENT_INFO          *src_ip_event_info,
                                PPM_API_IP_EVENT_INFO         **dest_ip_event_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_IP_EVENT_INFO *p_ip_event_info = NULL;


    PPM_DECLARE_FUNCTION(("PPM_PARAM_CopyIPEventInfo"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_ip_event_info) ||
        (NULL == dest_ip_event_info))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else if (NULL == (p_ip_event_info = PPM_Malloc(sizeof(PPM_API_IP_EVENT_INFO))))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }
    else
    {
        memcpy(p_ip_event_info, src_ip_event_info, sizeof(PPM_API_IP_EVENT_INFO));

        PPM_PARAM_Copy_PPMAPIStr(src_ip_event_info->event_synopsis,
                                 &p_ip_event_info->event_synopsis);
        PPM_PARAM_Copy_PPMAPIStr(src_ip_event_info->event_name,
                                 &p_ip_event_info->event_name);
        PPM_PARAM_Copy_PPMAPIStr(src_ip_event_info->oecm_url,
                                 &p_ip_event_info->oecm_url);
        PPM_PARAM_Copy_PPMAPIStr(src_ip_event_info->url,
                                 &p_ip_event_info->url);
        PPM_PARAM_Copy_PPMAPIStr(src_ip_event_info->asset_id,
                                 &p_ip_event_info->asset_id);
        PPM_PARAM_Copy_PPMAPIStr(src_ip_event_info->fecm,
                                 &p_ip_event_info->fecm);
        PPM_PARAM_Copy_PPMAPIStr(src_ip_event_info->epg_info_data,
                                 &p_ip_event_info->epg_info_data);
        PPM_PARAM_Copy_PPMAPIStr(src_ip_event_info->ext_event_info,
                                 &p_ip_event_info->ext_event_info);
        PPM_PARAM_Copy_PPMAPIStr(src_ip_event_info->download_id,
                                 &p_ip_event_info->download_id);

        *dest_ip_event_info = p_ip_event_info;
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

#ifndef ENABLE_IBSI_SUPPORT

/******************************************************************************
*  Function Name : PPM_PARAM_CopyDVBEventInfo
******************************************************************************/
/*!
*  \brief         Copy PPM IP Event info parameter
*
*  \param[in]     src_dvb_event_info  - Source DVB Event info parameter
*  \param[out]    dest_dvb_event_info - Destination DVB Event info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_CopyDVBEventInfo(
                                PPM_API_DVB_EVENT_INFO         *src_dvb_event_info,
                                PPM_API_DVB_EVENT_INFO        **dest_dvb_event_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_DVB_EVENT_INFO *p_dvb_event_info = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CopyDVBEventInfo"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_dvb_event_info) ||
        (NULL == dest_dvb_event_info))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else if (NULL == (p_dvb_event_info = PPM_Malloc(sizeof(PPM_API_DVB_EVENT_INFO))))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }
    else
    {
        p_dvb_event_info->event_duration = src_dvb_event_info->event_duration;
        p_dvb_event_info->rating = src_dvb_event_info->rating;
        p_dvb_event_info->content = src_dvb_event_info->content;
        p_dvb_event_info->genre = src_dvb_event_info->genre;
        p_dvb_event_info->event_start_time = src_dvb_event_info->event_start_time;

        /* Event name is mandatory param */
        int_status = PPM_PARAM_Copy_PPMAPIStr(src_dvb_event_info->event_name,
                            &(p_dvb_event_info->event_name));

        if (PPM_INT_STATUS_OK == int_status)
        {
            PPM_PARAM_Copy_PPMAPIStr(src_dvb_event_info->ext_event_desc,
                                     &(p_dvb_event_info->ext_event_desc));
            PPM_PARAM_Copy_PPMAPIStr(src_dvb_event_info->ext_event_info,
                                     &(p_dvb_event_info->ext_event_info));
            PPM_PARAM_Copy_PPMAPIStr(src_dvb_event_info->epg_info_data,
                                     &(p_dvb_event_info->epg_info_data));

            *dest_dvb_event_info = p_dvb_event_info;
        }
        else
        {
            /* If schedule information is available and string db is not available */
            int_status = PPM_INT_STATUS_METADATA_MISSING;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

#else
static PPM_INT_STATUS PPM_PARAM_CopyIBSIEventInfo(
                                PPM_API_IBSI_EVENT_INFO *src_ibsi_event_info,
                                PPM_API_IBSI_EVENT_INFO        **dest_ibsi_event_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_IBSI_EVENT_INFO *p_ibsi_event_info = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CopyIBSIEventInfo"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_ibsi_event_info) ||
        (NULL == dest_ibsi_event_info))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else if (NULL == (p_ibsi_event_info = PPM_Malloc(sizeof(PPM_API_IBSI_EVENT_INFO))))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }
    else
    {
        p_ibsi_event_info->start_date_time = src_ibsi_event_info->start_date_time;
        p_ibsi_event_info->duration = src_ibsi_event_info->duration;
        p_ibsi_event_info->event_rating = src_ibsi_event_info->event_rating;
        p_ibsi_event_info->genre = src_ibsi_event_info->genre;
        p_ibsi_event_info->sub_genre = src_ibsi_event_info->sub_genre;
        p_ibsi_event_info->flags = src_ibsi_event_info->flags;
        p_ibsi_event_info->epg_info_bits = src_ibsi_event_info->epg_info_bits;
        p_ibsi_event_info->content_id = src_ibsi_event_info->content_id;
        p_ibsi_event_info->content_id_expiry_date = src_ibsi_event_info->content_id_expiry_date;
        p_ibsi_event_info->group_type = src_ibsi_event_info->group_type;
        p_ibsi_event_info->group_id = src_ibsi_event_info->group_id;
        p_ibsi_event_info->group_id_expiry_date = src_ibsi_event_info->group_id_expiry_date;
        p_ibsi_event_info->event_name_length = src_ibsi_event_info->event_name_length ;
        p_ibsi_event_info->event_description_length = src_ibsi_event_info->event_description_length;

        if (src_ibsi_event_info->event_name_length > 0)
        {
           memcpy(p_ibsi_event_info->event_name, src_ibsi_event_info->event_name, PPM_MAX_EVENT_TITLE_LEN);

            if (src_ibsi_event_info->event_description_length > 0)
            {
                memcpy(p_ibsi_event_info->event_description, src_ibsi_event_info->event_description, PPM_MAX_SYNOPSIS_SIZE);
            }

            *dest_ibsi_event_info = p_ibsi_event_info;
            int_status = PPM_INT_STATUS_OK;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

#endif
/******************************************************************************
*  Function Name : PPM_PARAM_CopyServiceInfo
******************************************************************************/
/*!
*  \brief         Copy PPM IP Event info parameter
*
*  \param[in]     src_service_info  - Source Service info parameter
*  \param[out]    dest_service_info - Destination Service info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_CopyServiceInfo(
                                PPM_API_SERVICE_INFO           *src_service_info,
                                PPM_API_SERVICE_INFO          **dest_service_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_SERVICE_INFO *p_service_info = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CopyServiceInfo"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_service_info) ||
        (NULL == dest_service_info))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else if (NULL == (p_service_info = PPM_Malloc(sizeof(PPM_API_SERVICE_INFO))))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }
    else
    {
        memcpy(p_service_info, src_service_info, sizeof(PPM_API_SERVICE_INFO));

        PPM_PARAM_Copy_PPMAPIStr(src_service_info->service_name,
                                 &p_service_info->service_name);

        *dest_service_info = p_service_info;
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_CopySessionConfiguration
******************************************************************************/
/*!
*  \brief         Copy PPM Session config info parameter
*
*  \param[in]     src_session_config  - Source session config parameter
*  \param[out]    dst_session_config  - Destination session config parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_CopySessionConfiguration(
                                    PPM_API_SESSION_CONFIG *src_session_config,
                                    PPM_API_SESSION_CONFIG **dst_session_config)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_SESSION_CONFIG *p_session_config = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CopySessionConfiguration"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_session_config) ||
        (NULL == dst_session_config))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else if (NULL == (p_session_config = PPM_Malloc(sizeof(PPM_API_SESSION_CONFIG))))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }
    else
    {
        memcpy(p_session_config, src_session_config, sizeof(PPM_API_SESSION_CONFIG));
        *dst_session_config = p_session_config;
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_CopySessionControlData
******************************************************************************/
/*!
*  \brief         Copy PPM Session config info parameter
*
*  \param[in]     src_session_control  - Source session control parameter
*  \param[out]    dst_session_control  - Destination session control parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_CopySessionControlData(
                                    PPM_API_SESSION_CONTROL_DATA *src_session_control,
                                    PPM_API_SESSION_CONTROL_DATA **dst_session_control)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_SESSION_CONTROL_DATA *p_session_control = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CopySessionControlData"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_session_control) ||
        (NULL == dst_session_control))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else if (NULL ==
             (p_session_control = PPM_Malloc(sizeof(PPM_API_SESSION_CONTROL_DATA))))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
    }
    else
    {
        memcpy(p_session_control, src_session_control,
               sizeof(PPM_API_SESSION_CONTROL_DATA));

        *dst_session_control = p_session_control;
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_CopyAddBookmarkInfo
******************************************************************************/
/*!
*  \brief         Copy PPM Add Bookmark info parameter
*
*  \param[in]     src_add_bookmark_info  - source Bookmark info parameter
*  \param[out]    dest_add_bookmark_info - destination Bookmark info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_CopyAddBookmarkInfo(
                                    PPM_API_ADD_BOOKMARK_INFO *src_add_bookmark_info,
                                    PPM_API_ADD_BOOKMARK_INFO **dest_add_bookmark_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_API_ADD_BOOKMARK_INFO *p_add_bookmark_info = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CopyAddBookmarkInfo"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_add_bookmark_info) ||
        (NULL == dest_add_bookmark_info))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else if (NULL == (p_add_bookmark_info = PPM_Malloc(sizeof(PPM_API_ADD_BOOKMARK_INFO))))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
        PPM_LOG_ERROR(("NOT_ENOUGH_MEMORY"));
    }
    else
    {
        memcpy(p_add_bookmark_info, src_add_bookmark_info, sizeof(PPM_API_ADD_BOOKMARK_INFO));

        do
        {
            if (NULL != src_add_bookmark_info->snapshot_uri.pString)
            {
                int_status =
                    PPM_PARAM_Copy_PPMAPIStrEx(&src_add_bookmark_info->snapshot_uri, &(p_add_bookmark_info->snapshot_uri));
                if (PPM_INT_STATUS_OK != int_status)
                {
                    PPM_LOG_ERROR(("COPYING SNAPSHOT URI FAILED!!!!!"));
                    break;
                }
            }

            if (NULL != src_add_bookmark_info->annotation.pString)
            {
                int_status =
                    PPM_PARAM_Copy_PPMAPIStrEx(&src_add_bookmark_info->annotation, &(p_add_bookmark_info->annotation));
                if (PPM_INT_STATUS_OK != int_status)
                {
                    PPM_LOG_ERROR(("COPYING SNAPSHOT ANNOTATION FAILED!!!!!"));
                    break;
                }
            }

            *dest_add_bookmark_info = p_add_bookmark_info;
        } while(0);

        /* Free up the resources in case of any failure. */
        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_SAFE_FREE(p_add_bookmark_info->snapshot_uri.pString);
            PPM_SAFE_FREE(p_add_bookmark_info);
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_CopyRemoveBookmarkInfo
******************************************************************************/
/*!
*  \brief         Copy PPM Remove Bookmark info parameter
*
*  \param[in]     src_remove_bookmark_info  - source Bookmark info parameter
*  \param[out]    dest_remove_bookmark_info - destination Bookmark info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_CopyRemoveBookmarkInfo(
                                    PPM_API_REMOVE_BOOKMARK_INFO *src_remove_bookmark_info,
                                    PPM_API_REMOVE_BOOKMARK_INFO **dest_remove_bookmark_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_REMOVE_BOOKMARK_INFO *p_remove_bookmark_info = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CopyRemoveBookmarkInfo"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_remove_bookmark_info) ||
        (NULL == dest_remove_bookmark_info))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else if (NULL == (p_remove_bookmark_info = PPM_Malloc(sizeof(PPM_API_REMOVE_BOOKMARK_INFO))))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
        PPM_LOG_ERROR(("NOT_ENOUGH_MEMORY"));
    }
    else
    {
        memcpy(p_remove_bookmark_info, src_remove_bookmark_info, sizeof(PPM_API_REMOVE_BOOKMARK_INFO));

        if (NULL != src_remove_bookmark_info->bookmark_identifier.pString)
        {
            int_status =
                PPM_PARAM_Copy_PPMAPIStrEx(&src_remove_bookmark_info->bookmark_identifier,
                    &(p_remove_bookmark_info->bookmark_identifier));
            if (PPM_INT_STATUS_OK != int_status)
            {
                PPM_SAFE_FREE(p_remove_bookmark_info);
            }
            else
            {
                *dest_remove_bookmark_info = p_remove_bookmark_info;
            }
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_CopyBookmarkInfo
******************************************************************************/
/*!
*  \brief         Copy PPM Bookmark info parameter
*
*  \param[in]     src_bookmark_info  - source Bookmark info parameter
*  \param[out]    dest_bookmark_info - destination Bookmark info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_CopyBookmarkInfo(
                                    PPM_API_BOOKMARK_OPERATION_INFO *src_bookmark_info,
                                    PPM_API_BOOKMARK_OPERATION_INFO **dest_bookmark_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_API_BOOKMARK_OPERATION_INFO *p_bookmark_info = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CopyBookmarkInfo"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == src_bookmark_info) ||
        (NULL == dest_bookmark_info))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else if (NULL == (p_bookmark_info = PPM_Malloc(sizeof(PPM_API_BOOKMARK_OPERATION_INFO))))
    {
        int_status = PPM_INT_STATUS_NOT_ENOUGH_MEMORY;
        PPM_LOG_ERROR(("NOT_ENOUGH_MEMORY"));
    }
    else
    {
        memset(p_bookmark_info, 0x00, sizeof(PPM_API_BOOKMARK_OPERATION_INFO));

        switch (src_bookmark_info->operation_type)
        {
            case PPM_API_BOOKMARK_OPERATION_TYPE_ADD:
                int_status = PPM_PARAM_CopyAddBookmarkInfo(src_bookmark_info->operation_param.add_bookmark,
                    &p_bookmark_info->operation_param.add_bookmark);
                break;

            case PPM_API_BOOKMARK_OPERATION_TYPE_REMOVE:
                int_status = PPM_PARAM_CopyRemoveBookmarkInfo(src_bookmark_info->operation_param.remove_bookmark,
                    &p_bookmark_info->operation_param.remove_bookmark);
                break;

            default:
                break;
        }

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_FREE(p_bookmark_info);
        }
        else
        {
            p_bookmark_info->operation_type = src_bookmark_info->operation_type;

            *dest_bookmark_info = p_bookmark_info;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_Delete_PPMAPIStr
******************************************************************************/
/*!
*  \brief         Delete / Free memory allocated to param type PPM API String.
*
*  \param[in]     ppm_api_str - PPM Service info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_Delete_PPMAPIStr(
                                PPM_API_STRING                 *ppm_api_str)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_Delete_PPMAPIStr"));
    PPM_LOG_FN_ENTRY();

    if (NULL == ppm_api_str)
    {
        /* Nothing to destroy, fail silently */
        PPM_LOG_ERROR(("INVALID PPM API String"));
        int_status = PPM_INT_STATUS_OK;
    }
    else
    {
        int_status = PPM_INT_STATUS_OK;
        if (NULL == ppm_api_str->pString)
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            PPM_LOG_ERROR(("INVALID String"));
        }
        else
        {
            PPM_FREE(ppm_api_str->pString);
        }

        PPM_FREE(ppm_api_str);
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_Delete_PPMAPIStrEx
******************************************************************************/
/*!
*  \brief         Delete / Free memory allocated to param type PPM API StringEx.
*                 Deletes the memory allocated for the string inside the structure
*
*  \param[in]     ppm_api_str - PPM API String structure
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_Delete_PPMAPIStrEx(
                                PPM_API_STRING                 *ppm_api_str)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_Delete_PPMAPIStrEx"));
    PPM_LOG_FN_ENTRY();


    int_status = PPM_INT_STATUS_OK;
    if (NULL == ppm_api_str->pString)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID String"));
    }
    else
    {
        PPM_FREE(ppm_api_str->pString);
        ppm_api_str->string_len = 0;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_DeleteTBRInfo
******************************************************************************/
/*!
*  \brief         Delete / Free memory allocated to param type TBR info
*
*  \param[in]     *p_tbr_info - PPM TBR info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_DeleteTBRInfo(PPM_API_TBR_INFO *p_tbr_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_DeleteTBRInfo"));
    PPM_LOG_FN_ENTRY();

    if (NULL == p_tbr_info)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else
    {
        int_status  = PPM_PARAM_Delete_PPMAPIStr(p_tbr_info->title);
        PPM_FREE(p_tbr_info);
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_DeletePPVData
******************************************************************************/
/*!
*  \brief         Delete / Free memory allocated to param type PPV / Purchase
*                 info.
*
*  \param[in]     purchase_info - PPM PPV / Purchase info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_DeletePPVData(
                                PPM_API_PURCHASE_INFO          *purchase_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_DeletePPVData"));
    PPM_LOG_FN_ENTRY();

    if (NULL == purchase_info)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else
    {
        (void) PPM_PARAM_Delete_PPMAPIStrEx(&(purchase_info->price_array));
        (void) PPM_PARAM_Delete_PPMAPIStrEx(&(purchase_info->ex_purchase_data));
        PPM_FREE(purchase_info);
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_DeletePurchaseAuxiliarydata
******************************************************************************/
/*!
*  \brief         Delete / Free memory allocated to param type Purchase
*                 auxiliary data.
*
*  \param[in]     purchase_aux_data - PPM Purchase auxiliary data parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_DeletePurchaseAuxiliarydata(
                                PPM_API_PURCHASE_AUXILIARY_DATA *purchase_aux_data)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_DeletePPVData"));
    PPM_LOG_FN_ENTRY();

    if (NULL == purchase_aux_data)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else
    {
        PPM_FREE(purchase_aux_data);
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_DeleteIPEventInfo
******************************************************************************/
/*!
*  \brief         Delete / Free memory allocated to param type IP Event info.
*
*  \param[in]     ip_event_info -IP Event info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_DeleteIPEventInfo(
                                PPM_API_IP_EVENT_INFO          *ip_event_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_DeleteIPEventInfo"));
    PPM_LOG_FN_ENTRY();

    if (NULL == ip_event_info)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else
    {
        (void) PPM_PARAM_Delete_PPMAPIStr(ip_event_info->event_synopsis);
        (void) PPM_PARAM_Delete_PPMAPIStr(ip_event_info->event_name);
        (void) PPM_PARAM_Delete_PPMAPIStr(ip_event_info->oecm_url);
        (void) PPM_PARAM_Delete_PPMAPIStr(ip_event_info->url);
        (void) PPM_PARAM_Delete_PPMAPIStr(ip_event_info->asset_id);
        (void) PPM_PARAM_Delete_PPMAPIStr(ip_event_info->fecm);
        (void) PPM_PARAM_Delete_PPMAPIStr(ip_event_info->epg_info_data);
        (void) PPM_PARAM_Delete_PPMAPIStr(ip_event_info->ext_event_info);
        (void) PPM_PARAM_Delete_PPMAPIStr(ip_event_info->download_id);

        PPM_FREE(ip_event_info);
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_DeleteDVBEventInfo
******************************************************************************/
/*!
*  \brief         Delete / Free memory allocated to param type DVB Event info.
*
*  \param[in]     dvb_event_info - DVB Event info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_DeleteDVBEventInfo(
                                PPM_API_DVB_EVENT_INFO         *dvb_event_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_DeleteDVBEventInfo"));
    PPM_LOG_FN_ENTRY();

    if (NULL == dvb_event_info)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else
    {
        (void) PPM_PARAM_Delete_PPMAPIStr(dvb_event_info->event_name);
        (void) PPM_PARAM_Delete_PPMAPIStr(dvb_event_info->ext_event_desc);
        (void) PPM_PARAM_Delete_PPMAPIStr(dvb_event_info->ext_event_info);
        (void) PPM_PARAM_Delete_PPMAPIStr(dvb_event_info->epg_info_data);

        PPM_FREE(dvb_event_info);
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}
/******************************************************************************
*  Function Name : PPM_PARAM_DeleteIBSIEventInfo
******************************************************************************/
/*!
*  \brief         Delete / Free memory allocated to param type DVB Event info.
*
*  \param[in]     ibsi_event_info - IBSI Event info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_DeleteIBSIEventInfo(
                                PPM_API_IBSI_EVENT_INFO *ibsi_event_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_DeleteIBSIEventInfo"));
    PPM_LOG_FN_ENTRY();

    if (NULL == ibsi_event_info)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else
    {
        PPM_FREE(ibsi_event_info);
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_DeleteServiceInfo
******************************************************************************/
/*!
*  \brief         Delete / Free memory allocated to param type Service info.
*
*  \param[in]     service_info - PPM Service info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_DeleteServiceInfo(
                                PPM_API_SERVICE_INFO           *service_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_DeleteServiceInfo"));
    PPM_LOG_FN_ENTRY();

    if (NULL == service_info)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else
    {
        PPM_PARAM_Delete_PPMAPIStr(service_info->service_name);
        PPM_FREE(service_info);
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_DeleteSessionConfig
******************************************************************************/
/*!
*  \brief         Delete / Free memory allocated to param type Session config.
*
*  \param[in]     service_info - PPM Session Config parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_DeleteSessionConfig(
                                PPM_API_SESSION_CONFIG          *session_config)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_DeleteSessionConfig"));
    PPM_LOG_FN_ENTRY();

    if (NULL == session_config)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else
    {
        PPM_FREE(session_config);
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_Validate_SessionControlData
******************************************************************************/
/*!
*  \brief         Validate PPM session control data param.
*
*  \param[in]     session_control - PPM Session Control data parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_Validate_SessionControlData(
                                PPM_API_SESSION_CONTROL_DATA   *session_control)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_Validate_SessionControlData"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == session_control)
        ||(PPM_PARAM_RANGE_CHECK(session_control->operation_type,
                                 PPM_API_SESSION_CONTROL_TYPE_NONE,
                                 PPM_API_SESSION_CONTROL_TYPE_LAST)))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("session_control is null OR invalid operation_type"));
    }
    else
    {
        switch (session_control->operation_type)
        {
         case PPM_API_SESSION_CONTROL_TYPE_START:
            if (PPM_PARAM_RANGE_CHECK(session_control->data.start_option,
                                      PPM_API_SESSION_START_OPTION_NONE,
                                      PPM_API_SESSION_START_OPTION_LAST))
            {
                int_status = PPM_INT_STATUS_INVALID_PARAMETER;
                PPM_LOG_ERROR(("Invalid Start / Resume option : [%d]",
                               session_control->data.start_option));
            }
            break;
         case PPM_API_SESSION_CONTROL_TYPE_SUSPEND:
            if ((session_control->data.suspend_reason < PPM_API_SESSION_SUSPEND_REASON_UNKNOWN)
                    || (session_control->data.suspend_reason >= PPM_API_SESSION_SUSPEND_REASON_LAST))
            {
                int_status = PPM_INT_STATUS_INVALID_PARAMETER;
                PPM_LOG_ERROR(("Invalid Suspend reason : [%d]",
                               session_control->data.suspend_reason));
            }
            break;
         case PPM_API_SESSION_CONTROL_TYPE_STOP:
            if (PPM_PARAM_RANGE_CHECK(session_control->data.stop_option,
                                      PPM_API_SESSION_STOP_OPTION_START,
                                      PPM_API_SESSION_STOP_OPTION_END))
            {
                int_status = PPM_INT_STATUS_INVALID_PARAMETER;
                PPM_LOG_ERROR(("Invalid Stop / Destroy option : [%d]",
                               session_control->data.stop_option));
            }
            break;
         default:
            /* PPM_API_SESSION_CONTROL_TYPE_ENABLE_ALL and
               PPM_API_SESSION_CONTROL_TYPE_DISABLE_ALL does not require any
               range check as of now */
            break;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_DeleteSessionControlData
******************************************************************************/
/*!
*  \brief         Delete / Free memory allocated to param type Session control data.
*
*  \param[in]     session_control - PPM Session Control data parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_DeleteSessionControlData(
                                PPM_API_SESSION_CONTROL_DATA    *session_control)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_DeleteSessionControlData"));
    PPM_LOG_FN_ENTRY();

    if (NULL == session_control)
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("INVALID Params"));
    }
    else
    {
        PPM_FREE(session_control);
        int_status = PPM_INT_STATUS_OK;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_Validate_BookmarkInfo
******************************************************************************/
/*!
*  \brief         Validate PPM Bookmark Info data param.
*
*  \param[in]     p_bookmark_info - PPM Bookmark Info data parameter
*
*  \return        PPM_INT_STATUS_OK on success PPM_INT_STATUS_INVALID_PARAMETER
*                 on failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_Validate_BookmarkInfo(
                                PPM_API_BOOKMARK_OPERATION_INFO *p_bookmark_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_Validate_BookmarkInfo"));
    PPM_LOG_FN_ENTRY();

    if ((NULL == p_bookmark_info) ||
        (PPM_PARAM_RANGE_CHECK(p_bookmark_info->operation_type,
                              PPM_API_BOOKMARK_OPERATION_TYPE_START,
                              PPM_API_BOOKMARK_OPERATION_TYPE_END)) ||
        (NULL == p_bookmark_info->operation_param.add_bookmark))
    {
        PPM_LOG_ERROR(("p_bookmark_info is null OR invalid operation_type"));
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_DeleteBookmarkInfo
******************************************************************************/
/*!
*  \brief         Delete / Free memory allocated to param type Bookmark info
*
*  \param[in]     *p_bookmark_info - PPM Bookmark info parameter
*
*  \return        PPM_INT_STATUS_OK on success any other PPM_INT_STATUS on
*                 failure
*
******************************************************************************/
static PPM_INT_STATUS PPM_PARAM_DeleteBookmarkInfo(PPM_API_BOOKMARK_OPERATION_INFO *p_bookmark_info)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_API_ADD_BOOKMARK_INFO *p_add_bookmark = NULL;
    PPM_API_REMOVE_BOOKMARK_INFO *p_remove_bookmark = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_DeleteBookmarkInfo"));
    PPM_LOG_FN_ENTRY();

    switch (p_bookmark_info->operation_type)
    {
        case PPM_API_BOOKMARK_OPERATION_TYPE_ADD:
            if (NULL != (p_add_bookmark = p_bookmark_info->operation_param.add_bookmark))
            {
                PPM_SAFE_FREE(p_add_bookmark->snapshot_uri.pString);
                PPM_SAFE_FREE(p_add_bookmark->annotation.pString);
                PPM_FREE(p_add_bookmark);
            }
            break;
        case PPM_API_BOOKMARK_OPERATION_TYPE_REMOVE:
            if (NULL != (p_remove_bookmark = p_bookmark_info->operation_param.remove_bookmark))
            {
                PPM_SAFE_FREE(p_remove_bookmark->bookmark_identifier.pString);
                PPM_FREE(p_remove_bookmark);
            }
            break;
        default:
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

static PPM_INT_STATUS PPM_PARAM_Validate(
                                PPM_API_PARAMETER              *params,
                                uint32_t                        no_of_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    uint32_t l_indx = 0;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_Validate"));
    PPM_LOG_FN_ENTRY();

    for (l_indx = 0; l_indx < no_of_params; l_indx++)
    {
        switch (params[l_indx].parameter_type)
        {
        case PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER:
            if (NULL == params[l_indx].params.content_identifier)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_TARGET:
            if (NULL == params[l_indx].params.target.pString)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        /*--------------------------INTEGER--------------------------*/
        case PPM_API_PARAMETER_TYPE_TARGET_TYPE:
            if (PPM_PARAM_RANGE_CHECK(params[l_indx].params.target_type,
                                      PPM_API_TARGET_TYPE_START,
                                      PPM_API_TARGET_TYPE_END))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_BOOKING_TYPE:
            if (PPM_PARAM_RANGE_CHECK(params[l_indx].params.booking_type,
                                      PPM_API_BOOKING_TYPE_START,
                                      PPM_API_BOOKING_TYPE_END))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_BOOKING_PRIORITY:
            break;

        case PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE:
            if (PPM_PARAM_RANGE_CHECK(params[l_indx].params.update_type,
                                      PPM_API_BOOKING_UPDATE_TYPE_START,
                                      PPM_API_BOOKING_UPDATE_TYPE_END))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE:
            if (PPM_PARAM_RANGE_CHECK(params[l_indx].params.cancellation_type,
                                      PPM_API_CANCELLATION_TYPE_START,
                                      PPM_API_CANCELLATION_TYPE_END))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_LAST_VIEWED_POSITION:
            if (params[l_indx].params.last_viewed_position <= 0)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_TRANSCODE_ID:
            if (params[l_indx].params.transcode_id <= INVALID_TRANSCODE_ID)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY :
            if (PPM_PARAM_RANGE_CHECK(params[l_indx].params.booking_strategy,
                                      PPM_API_BOOKING_STRATEGY_START,
                                      PPM_API_BOOKING_STRATEGY_END))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE :
            if (PPM_PARAM_RANGE_CHECK(params[l_indx].params.booking_recurrence,
                                      PPM_API_BOOKING_RECURRENCE_START,
                                      PPM_API_BOOKING_RECURRENCE_END))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_LINK_CHANNEL_TYPE:
            if (PPM_PARAM_RANGE_CHECK(params[l_indx].params.link_channel_type,
                                      PPM_API_LINK_CHANNEL_TYPE_START,
                                      PPM_API_LINK_CHANNEL_TYPE_END))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_LINK_EPISODE_TYPE:
            if (PPM_PARAM_RANGE_CHECK(params[l_indx].params.link_episode_type,
                                      PPM_API_LINK_EPISODE_TYPE_START,
                                      PPM_API_LINK_EPISODE_TYPE_END))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_USER_PROFILE_ID:
            /* Needs to check for possible values */
            break;


        case PPM_API_PARAMETER_TYPE_DISK_PARTITION:
            if (PPM_PARAM_RANGE_CHECK(params[l_indx].params.disk_partition_type,
                                      PPM_API_DISK_PARTITION_TYPE_START,
                                      PPM_API_DISK_PARTITION_TYPE_END))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_FETCH:
            if (PPM_PARAM_RANGE_CHECK(params[l_indx].params.fetch_type,
                                      PPM_API_FETCH_TYPE_START,
                                      PPM_API_FETCH_TYPE_END))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        /*--------------------------BOOLEAN--------------------------*/
        case PPM_API_PARAMETER_TYPE_LOCK_OPTION:
            if (PPM_PARAM_VALIDATE_BOOL(params[l_indx].params.lock))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_KEEP_OPTION:
            if (PPM_PARAM_VALIDATE_BOOL(params[l_indx].params.keep))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_COPY_FLAG:
            if (PPM_PARAM_VALIDATE_BOOL(params[l_indx].params.copy_flag))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_AUTO_DELETE_OPTION:
            if (PPM_PARAM_VALIDATE_BOOL(params[l_indx].params.auto_delete_option))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_SAVE_FROM_RB_OPTION:
            if (PPM_PARAM_VALIDATE_BOOL(params[l_indx].params.save_from_rb_option))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT:
            if (PPM_PARAM_VALIDATE_BOOL(params[l_indx].params.ignore_conflict))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_VIEWED_STATUS:
            if (PPM_PARAM_VALIDATE_BOOL(params[l_indx].params.viewed_status))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_PROGRESSIVE_PLAYBACK_OPTION:
            if (PPM_PARAM_VALIDATE_BOOL(params[l_indx].params.progressive_playback_option))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION:
            if (PPM_PARAM_VALIDATE_BOOL(params[l_indx].params.is_autotune))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_REMINDER_ACCEPTED:
            if (PPM_PARAM_VALIDATE_BOOL(params[l_indx].params.is_reminder_accepted))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        /*--------------------------LONG--------------------------*/
        case PPM_API_PARAMETER_TYPE_GROUP_ID:
            break;

        case PPM_API_PARAMETER_TYPE_FINAL_EXPIRY_DATE:
            break;

        case PPM_API_PARAMETER_TYPE_START_GUARD_TIME:
            break;

        case PPM_API_PARAMETER_TYPE_END_GUARD_TIME:
            break;

        case PPM_API_PARAMETER_TYPE_FOLDER_ID :
            break;

        /*--------------------------STRUCTURES--------------------*/
        case PPM_API_PARAMETER_TYPE_PURCHASE_INFO:
            if (NULL == params[l_indx].params.purchase_info)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_PURCHASE_AUXILIARY_DATA:
            if (NULL == params[l_indx].params.aux_data)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION:
            if (NULL == params[l_indx].params.ip_event_info)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION:
            if (NULL == params[l_indx].params.dvb_event_info)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION:
            if (NULL == params[l_indx].params.service_info)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
        case PPM_API_PARAMETER_TYPE_TBR_INFO:
            if (NULL == params[l_indx].params.tbr_info)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_COLLECTION_TITLE:
            if (NULL == params[l_indx].params.collection_title.pString)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_COLLECTION_MAX_EVENTS:
            if (params[l_indx].params.max_collection_events <= 0)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_SESSION_CONFIGURATION:
            if (NULL == params[l_indx].params.session_config)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA:
            int_status =
                PPM_PARAM_Validate_SessionControlData(params[l_indx].params.session_control);
            break;

        case PPM_API_PARAMETER_TYPE_BOOKMARK_INFO:
            int_status =
                PPM_PARAM_Validate_BookmarkInfo(params[l_indx].params.bookmark_info);
            break;

        case PPM_API_PARAMETER_TYPE_QUEUE_POS_CHANGE:
            if (params[l_indx].params.queue_pos <= 0)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_MEDIA_INFO:
            if (!(params[l_indx].params.media_info &&
                params[l_indx].params.media_info->media_data[0].media_uri &&
                params[l_indx].params.media_info->media_data[0].media_uri->pString))
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        case PPM_API_PARAMETER_TYPE_AUDIO_LANGUAGES:
        case PPM_API_PARAMETER_TYPE_SUBTITLE_LANGUAGES:
            if (NULL == params[l_indx].params.lang_codes.pString)
            {
                int_status = PPM_INT_STATUS_NOT_OK;
            }
            break;

        default:
            int_status = PPM_INT_STATUS_NOT_OK;
            break;
        }

        if (PPM_INT_STATUS_OK != int_status)
        {
            PPM_LOG_ERROR(("PPM Prama Validation Failed l_indx = [%d], PPM_API_PARAMETER_TYPE = [%d]",
                           l_indx, params[l_indx].parameter_type));
            break;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_LIST_CopyParams
******************************************************************************/
/*!
*  \brief         Copy params to ppm internal list
*
*  \param[in]     params             - PPM Parameter set / array from
*                                      application
*  \param[in]     no_of_params       - Number of entry in parameter array
*  \param[out]    param_list - return updated indexed param list
*
*  \return        PPM_INT_STATUS_OK                - successful
*                 PPM_INT_STATUS_NOT_ENOUGH_MEMORY - memory error
*                 PPM_INT_STATUS_NOT_OK            - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_PARAM_LIST_CopyParams(
                                PPM_API_REQUEST_OPERATION_TYPE  request_type,
                                PPM_API_PARAMETER              *params,
                                uint32_t                        no_of_params,
                                PPM_INT_PARAM_LIST            **param_list)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_INT_PARAM_LIST *node = NULL;
    uint32_t l_indx = 0;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_LIST_CopyParams"));
    PPM_LOG_FN_ENTRY();

    /* 01. Validate all PPM API params */
    if (PPM_INT_STATUS_OK != PPM_PARAM_Validate(params, no_of_params))
    {
        PPM_LOG_ERROR(("PARAM Validation failed"));
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
    }
    else
    {
        for (l_indx = 0; l_indx < no_of_params; l_indx++)
        {
            /* 02. Get node corresponding to param item ID */
            if (PPM_INT_STATUS_OK !=
                (int_status = PPM_UTIL_PARAM_LIST_GetNodeByItemID(params[l_indx].item_indx,
                                                                  param_list, &node)))
            {
                PPM_LOG_ERROR(("PPM_UTIL_GetNodeByItemID Failed index = [%d], param type = [%d], param idx = [%d]",
                               l_indx, params[l_indx].parameter_type,
                               params[l_indx].item_indx));
                break;
            }
            /* 03. Copy param to node */
            else if (PPM_INT_STATUS_OK !=
                     (int_status = PPM_PARAM_LIST_NODE_CopyParam(request_type,
                                                                 &params[l_indx],
                                                                 node)))
            {
                PPM_LOG_ERROR(("PPM_UTIL_CopyParam Failed index = %d", l_indx));
                break;
            }
            else
            {
                /* do nothing */
            }
        }
    }

    /* All old params will be deleted in case of any error */
    /* Param copy should not fail, after they are validated */
    if (PPM_INT_STATUS_OK != int_status)
    {
        PPM_PARAM_LIST_Destroy(*param_list);
        *param_list = NULL;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/*----------------------------------------------------------------------------*/
static PPM_INT_STATUS PPM_PARAM_LIST_NODE_CopyParam(
                                PPM_API_REQUEST_OPERATION_TYPE  request_type,
                                PPM_API_PARAMETER              *api_param,
                                PPM_INT_PARAM_LIST             *param_node)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    PPM_INT_PARAMS *int_params = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_LIST_NODE_CopyParam"));
    PPM_LOG_FN_ENTRY();

    if (NULL == param_node->int_params)
    {
        int_params = PPM_Malloc(sizeof(PPM_INT_PARAMS));

        if (NULL == int_params)
        {
            /* Memory allocation failed, return  */
            PPM_LOG_ERROR(("PPM memory allocation failed for %ld bytes",
                           sizeof(PPM_INT_PARAMS)));
            return (PPM_INT_STATUS_NOT_ENOUGH_MEMORY);
        }
        else
        {
            /* cache request type */
            int_params->request_type = request_type;
            param_node->int_params = int_params;
        }
    }

    int_status = PPM_PARAM_CopyParam(api_param, param_node->int_params);

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/*----------------------------------------------------------------------------*/
PPM_INT_STATUS PPM_PARAM_CopyParam(
                                PPM_API_PARAMETER              *api_param,
                                PPM_INT_PARAMS                 *int_param)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_NOT_OK;
    bool found = true;
    PPM_DECLARE_FUNCTION(("PPM_PARAM_LIST_NODE_CopyParam"));
    PPM_LOG_FN_ENTRY();

    do {
        /* Copy content params */
        switch (api_param->parameter_type)
        {
         case PPM_API_PARAMETER_TYPE_CONTENT_IDENTIFIER:
            int_status =
                PPM_PARAM_CopyContentIdentifier(api_param->params.content_identifier,
                                                &(int_param->content_identifier));
            break;
         case PPM_API_PARAMETER_TYPE_TARGET_TYPE:
            int_param->target_type = api_param->params.target_type;
            int_status = PPM_INT_STATUS_OK;
            break;
         case PPM_API_PARAMETER_TYPE_TARGET:
            int_status =
                PPM_PARAM_Copy_PPMAPIStrEx(&(api_param->params.target),
                                           &(int_param->target));
            break;
         default:
            found = false;
            break;
        }

        if (true == found) { break; }

        /* Copy common params */
        found = true;
        switch (api_param->parameter_type)
        {
         case PPM_API_PARAMETER_TYPE_BOOKING_PRIORITY:
         case PPM_API_PARAMETER_TYPE_PURCHASE_INFO:
         case PPM_API_PARAMETER_TYPE_PURCHASE_AUXILIARY_DATA:
         case PPM_API_PARAMETER_TYPE_FINAL_EXPIRY_DATE:
         case PPM_API_PARAMETER_TYPE_LAST_VIEWED_POSITION:
         case PPM_API_PARAMETER_TYPE_GROUP_ID:
         case PPM_API_PARAMETER_TYPE_FOLDER_ID:
         case PPM_API_PARAMETER_TYPE_LOCK_OPTION:
         case PPM_API_PARAMETER_TYPE_KEEP_OPTION:
         case PPM_API_PARAMETER_TYPE_COPY_FLAG:
         case PPM_API_PARAMETER_TYPE_AUTO_DELETE_OPTION:
         case PPM_API_PARAMETER_TYPE_SAVE_FROM_RB_OPTION:
         case PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT:
         case PPM_API_PARAMETER_TYPE_VIEWED_STATUS:
         case PPM_API_PARAMETER_TYPE_PROGRESSIVE_PLAYBACK_OPTION:
         case PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION:
         case PPM_API_PARAMETER_TYPE_COLLECTION_TITLE:
         case PPM_API_PARAMETER_TYPE_COLLECTION_MAX_EVENTS:
         case PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION:
         case PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION:
         case PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION:
         case PPM_API_PARAMETER_TYPE_SESSION_CONFIGURATION:
         case PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA:
         case PPM_API_PARAMETER_TYPE_LINK_CHANNEL_TYPE:
         case PPM_API_PARAMETER_TYPE_LINK_EPISODE_TYPE:
         case PPM_API_PARAMETER_TYPE_USER_PROFILE_ID:
         case PPM_API_PARAMETER_TYPE_START_GUARD_TIME:
         case PPM_API_PARAMETER_TYPE_END_GUARD_TIME:
         case PPM_API_PARAMETER_TYPE_TRANSCODE_ID:
         case PPM_API_PARAMETER_TYPE_MEDIA_INFO:
         case PPM_API_PARAMETER_TYPE_AUDIO_LANGUAGES:
         case PPM_API_PARAMETER_TYPE_SUBTITLE_LANGUAGES:
            int_status =
                PPM_PARAM_REQUEST_COMMON_CopyParam(api_param,
                                                   &(int_param->common_params));
            break;
         default:
            found = false;
            break;
        }

        if (true == found) { break; }

        /* Copy add request params */
        found = true;
        if (PPM_API_REQUEST_OPERATION_TYPE_ADD == int_param->request_type)
        {
            switch (api_param->parameter_type)
            {
             case PPM_API_PARAMETER_TYPE_BOOKING_TYPE:
             case PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE:
             case PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY:
             case PPM_API_PARAMETER_TYPE_TBR_INFO:
                int_status =
                    PPM_PARAM_ADD_REQUEST_CopyParam(api_param,
                                                    &(int_param->req_params.add));
                break;
             default:
                found = false;
                break;
            }
        }
        /* Copy update request params */
        else if (PPM_API_REQUEST_OPERATION_TYPE_UPDATE == int_param->request_type)
        {
            switch (api_param->parameter_type)
            {
             case PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE:
             case PPM_API_PARAMETER_TYPE_BOOKMARK_INFO:
             case PPM_API_PARAMETER_TYPE_REMINDER_ACCEPTED:
             case PPM_API_PARAMETER_TYPE_QUEUE_POS_CHANGE:
                int_status =
                    PPM_PARAM_UPDATE_REQUEST_CopyParam(api_param,
                                                       &(int_param->req_params.update));
                break;
             default:
                found = false;
                break;
            }
        }
        /* Copy cancel request params */
        else if (PPM_API_REQUEST_OPERATION_TYPE_CANCEL == int_param->request_type)
        {
            switch (api_param->parameter_type)
            {
             case PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE:
                int_status =
                    PPM_PARAM_CANCEL_REQUEST_CopyParam(api_param,
                                                       &(int_param->req_params.cancel));
                break;
             default:
                found = false;
                break;
            }
        }
        /* Copy Fetch data request params */
        else if (PPM_API_REQUEST_OPERATION_TYPE_FETCH == int_param->request_type)
        {
            switch (api_param->parameter_type)
            {
                case PPM_API_PARAMETER_TYPE_DISK_PARTITION:
                case PPM_API_PARAMETER_TYPE_FETCH:
                    int_status =
                        PPM_PARAM_FETCH_REQUEST_CopyParam(api_param,
                                                           &(int_param->req_params.fetch));
                    break;
                default:
                    found = false;
                    break;
            }
        }
        else
        {
            /* do nothing */
        }

        if (false == found)
        {
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        }
    } while(0);

    if (PPM_INT_STATUS_OK == int_status)
    {
        PPM_PMASK_SET(int_param->pmask, api_param->parameter_type);
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/*----------------------------------------------------------------------------*/
static PPM_INT_STATUS PPM_PARAM_REQUEST_COMMON_CopyParam(
                                PPM_API_PARAMETER              *api_param,
                                PPM_COMMON_REQUEST_PARAMS     **common)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_COMMON_REQUEST_PARAMS *common_param = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_REQUEST_COMMON_CopyParam"));
    PPM_LOG_FN_ENTRY();

    common_param = *common;
    if (NULL == common_param)
    {
        common_param = PPM_Malloc(sizeof(PPM_COMMON_REQUEST_PARAMS));
        if (NULL == common_param)
        {
            /* Memory allocation failed */
            PPM_LOG_ERROR(("PPM memory allocation failed for %ld bytes",
                           sizeof(PPM_COMMON_REQUEST_PARAMS)));
            return (PPM_INT_STATUS_NOT_ENOUGH_MEMORY);
        }

        /* common params, assign to int_params */
        *common = common_param;
    }

    switch(api_param->parameter_type)
    {
     case PPM_API_PARAMETER_TYPE_BOOKING_PRIORITY:
        common_param->booking_priority = api_param->params.booking_priority;
        break;
     case PPM_API_PARAMETER_TYPE_PURCHASE_INFO:
        int_status =
            PPM_PARAM_CopyPPVData(api_param->params.purchase_info,
                                  &(common_param->purchase_info));
        break;
     case PPM_API_PARAMETER_TYPE_PURCHASE_AUXILIARY_DATA:
        int_status =
            PPM_PARAM_CopyPurchaseAuxiliaryData(api_param->params.aux_data,
                                  &(common_param->aux_data));
        break;
     case PPM_API_PARAMETER_TYPE_DVB_EVENT_INFORMATION:
#ifndef ENABLE_IBSI_SUPPORT
        int_status =
            PPM_PARAM_CopyDVBEventInfo(api_param->params.dvb_event_info,
                                       &(common_param->dvb_event_info));
#else
        int_status =
            PPM_PARAM_CopyIBSIEventInfo(api_param->params.ibsi_event_info,
                                       &(common_param->ibsi_event_info));
#endif
        break;
     case PPM_API_PARAMETER_TYPE_SERVICE_INFORMATION:
        int_status =
            PPM_PARAM_CopyServiceInfo(api_param->params.service_info,
                                      &(common_param->service_info));
        break;
    case PPM_API_PARAMETER_TYPE_IP_EVENT_INFORMATION:
       int_status =
           PPM_PARAM_CopyIPEventInfo(api_param->params.ip_event_info,
                                     &(common_param->ip_event_info));
       break;
     case PPM_API_PARAMETER_TYPE_FINAL_EXPIRY_DATE:
        common_param->final_expiration_date =
            api_param->params.final_expiration_date;
        break;
     case PPM_API_PARAMETER_TYPE_LAST_VIEWED_POSITION:
        common_param->last_viewed_position =
            api_param->params.last_viewed_position;
        break;
     case PPM_API_PARAMETER_TYPE_GROUP_ID:
        common_param->group_id = api_param->params.group_id;
        break;
     case PPM_API_PARAMETER_TYPE_FOLDER_ID:
        common_param->folder_id = api_param->params.folder_id;
        break;
     case PPM_API_PARAMETER_TYPE_LOCK_OPTION:
        common_param->lock = api_param->params.lock;
        break;
     case PPM_API_PARAMETER_TYPE_KEEP_OPTION:
        common_param->keep = api_param->params.keep;
        break;
     case PPM_API_PARAMETER_TYPE_COPY_FLAG:
        common_param->copy_flag = api_param->params.copy_flag;
        break;
     case PPM_API_PARAMETER_TYPE_AUTO_DELETE_OPTION:
        common_param->auto_delete_option = api_param->params.auto_delete_option;
        break;
     case PPM_API_PARAMETER_TYPE_SAVE_FROM_RB_OPTION:
        common_param->save_from_rb_option =
            api_param->params.save_from_rb_option;
        break;
     case PPM_API_PARAMETER_TYPE_IGNORE_CONFLICT:
        common_param->ignore_conflict = api_param->params.ignore_conflict;
        break;
     case PPM_API_PARAMETER_TYPE_VIEWED_STATUS:
        common_param->viewed_status = api_param->params.viewed_status;
        break;
     case PPM_API_PARAMETER_TYPE_PROGRESSIVE_PLAYBACK_OPTION:
        common_param->progressive_playback_option =
            api_param->params.progressive_playback_option;
        break;
     case PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION:
        common_param->is_autotune = api_param->params.is_autotune;
        break;
     case PPM_API_PARAMETER_TYPE_COLLECTION_TITLE:
         int_status =
             PPM_PARAM_Copy_PPMAPIStrEx(&(api_param->params.collection_title),
                                        &(common_param->collection_title));
        break;
     case PPM_API_PARAMETER_TYPE_COLLECTION_MAX_EVENTS:
        common_param->max_collection_events =
            api_param->params.max_collection_events;
        break;
     case PPM_API_PARAMETER_TYPE_SESSION_CONFIGURATION:
        int_status =
            PPM_PARAM_CopySessionConfiguration(api_param->params.session_config,
                                               &(common_param->session_config));
        break;
     case PPM_API_PARAMETER_TYPE_SESSION_CONTROL_DATA:
        int_status =
            PPM_PARAM_CopySessionControlData(api_param->params.session_control,
                                             &(common_param->session_control));
        break;
     case PPM_API_PARAMETER_TYPE_LINK_CHANNEL_TYPE:
        common_param->link_channel_type = api_param->params.link_channel_type;
        break;
     case PPM_API_PARAMETER_TYPE_LINK_EPISODE_TYPE:
        common_param->link_episode_type = api_param->params.link_episode_type;
        break;
     case PPM_API_PARAMETER_TYPE_START_GUARD_TIME:
        common_param->start_guard_time = api_param->params.start_guard_time;
        break;
     case PPM_API_PARAMETER_TYPE_END_GUARD_TIME:
        common_param->end_guard_time = api_param->params.end_guard_time;
        break;
     case PPM_API_PARAMETER_TYPE_USER_PROFILE_ID:
        common_param->user_profile_id = api_param->params.user_profile_id;
        break;
    case PPM_API_PARAMETER_TYPE_TRANSCODE_ID:
       common_param->transcode_id = api_param->params.transcode_id;
       break;
    case PPM_API_PARAMETER_TYPE_MEDIA_INFO:
        int_status = PPM_PARAM_Copy_PPMAPIStrEx(
                        api_param->params.media_info->media_data[0].media_uri,
                        &(common_param->media_info));
        break;
    case PPM_API_PARAMETER_TYPE_AUDIO_LANGUAGES:
        int_status = PPM_PARAM_Copy_PPMAPIStrEx(&api_param->params.lang_codes,
                        &(common_param->audio_lang));
       break;
    case PPM_API_PARAMETER_TYPE_SUBTITLE_LANGUAGES:
        int_status = PPM_PARAM_Copy_PPMAPIStrEx(&api_param->params.lang_codes,
                        &(common_param->subt_lang));
       break;
     default:
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/*----------------------------------------------------------------------------*/
static PPM_INT_STATUS PPM_PARAM_ADD_REQUEST_CopyParam(
                                PPM_API_PARAMETER              *api_param,
                                PPM_ADD_REQUEST_PARAMS        **add)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_ADD_REQUEST_PARAMS *booking_param = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_ADD_REQUEST_CopyParam"));
    PPM_LOG_FN_ENTRY();

    booking_param = *add;
    if (NULL == booking_param)
    {
        booking_param = PPM_Malloc(sizeof(PPM_ADD_REQUEST_PARAMS));
        if (NULL == booking_param)
        {
            /* Memory allocation failed */
            PPM_LOG_ERROR(("PPM memory allocation failed for %ld bytes",
                           sizeof(PPM_ADD_REQUEST_PARAMS)));
            return (PPM_INT_STATUS_NOT_ENOUGH_MEMORY);
        }

        /* param for request type add */
        *add = booking_param;
    }

    switch(api_param->parameter_type)
    {
     case PPM_API_PARAMETER_TYPE_BOOKING_TYPE:
        booking_param->booking_type = api_param->params.booking_type;
        break;
     case PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE:
        booking_param->booking_recurrence = api_param->params.booking_recurrence;
        break;
     case PPM_API_PARAMETER_TYPE_BOOKING_STRATEGY:
        booking_param->booking_strategy = api_param->params.booking_strategy;
        break;
     case PPM_API_PARAMETER_TYPE_TBR_INFO:
        int_status =
            PPM_PARAM_CopyTBRInfo(api_param->params.tbr_info,
                                  &(booking_param->tbr_info));
        break;
     default:
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/*----------------------------------------------------------------------------*/
static PPM_INT_STATUS PPM_PARAM_UPDATE_REQUEST_CopyParam(
                                PPM_API_PARAMETER              *api_param,
                                PPM_UPDATE_REQUEST_PARAMS     **update)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_UPDATE_REQUEST_PARAMS *update_param = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_UPDATE_REQUEST_CopyParam"));
    PPM_LOG_FN_ENTRY();

    update_param = *update;
    if (NULL == update_param)
    {
        update_param = PPM_Malloc(sizeof(PPM_UPDATE_REQUEST_PARAMS));
        if (NULL == update_param)
        {
            /* Memory allocation failed */
            PPM_LOG_ERROR(("PPM memory allocation failed for %ld bytes",
                           sizeof(PPM_UPDATE_REQUEST_PARAMS)));
            return (PPM_INT_STATUS_NOT_ENOUGH_MEMORY);
        }
        /* param for request type update */
        *update = update_param;
    }

    switch(api_param->parameter_type)
    {
     case PPM_API_PARAMETER_TYPE_BOOKING_UPDATE_TYPE:
        update_param->update_type = api_param->params.update_type;
        break;
     case PPM_API_PARAMETER_TYPE_BOOKMARK_INFO:
        int_status =
            PPM_PARAM_CopyBookmarkInfo(api_param->params.bookmark_info,
                                  &(update_param->bookmark_info));
        break;
    case PPM_API_PARAMETER_TYPE_REMINDER_ACCEPTED:
        update_param->is_reminder_accepted = api_param->params.is_reminder_accepted;
        break;
    case PPM_API_PARAMETER_TYPE_QUEUE_POS_CHANGE:
        update_param->queue_pos= api_param->params.queue_pos;
        break;
     default:
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/*----------------------------------------------------------------------------*/
static PPM_INT_STATUS PPM_PARAM_CANCEL_REQUEST_CopyParam(
                                PPM_API_PARAMETER              *api_param,
                                PPM_CANCEL_REQUEST_PARAMS     **cancel)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_CANCEL_REQUEST_PARAMS *cancel_param = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CANCEL_REQUEST_CopyParam"));
    PPM_LOG_FN_ENTRY();

    cancel_param = *cancel;
    if (NULL == cancel_param)
    {
        cancel_param = PPM_Malloc(sizeof(PPM_CANCEL_REQUEST_PARAMS));
        if (NULL == cancel_param)
        {
            /* Memory allocation failed */
            PPM_LOG_ERROR(("PPM memory allocation failed for %ld bytes",
                           sizeof(PPM_CANCEL_REQUEST_PARAMS)));
            return (PPM_INT_STATUS_NOT_ENOUGH_MEMORY);
        }
        /* param for request type cancel */
        *cancel = cancel_param;
    }

    switch(api_param->parameter_type)
    {
     case PPM_API_PARAMETER_TYPE_CANCELLATION_TYPE:
        cancel_param->cancellation_type = api_param->params.cancellation_type;
        break;
     default:
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/*----------------------------------------------------------------------------*/
static PPM_INT_STATUS PPM_PARAM_FETCH_REQUEST_CopyParam(
                                PPM_API_PARAMETER            *api_param,
                                PPM_FETCH_REQUEST_PARAMS     **fetch_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_FETCH_REQUEST_PARAMS *fetch_param = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_FETCH_REQUEST_CopyParam"));
    PPM_LOG_FN_ENTRY();

    fetch_param = *fetch_params;
    if (NULL == fetch_param)
    {
        fetch_param = PPM_Malloc(sizeof(PPM_FETCH_REQUEST_PARAMS));
        if (NULL == fetch_param)
        {
            /* Memory allocation failed */
            PPM_LOG_ERROR(("PPM memory allocation failed for %ld bytes",
                           sizeof(PPM_FETCH_REQUEST_PARAMS)));
            return (PPM_INT_STATUS_NOT_ENOUGH_MEMORY);
        }
        /* param for request type fetch */
        *fetch_params = fetch_param;
    }

    switch(api_param->parameter_type)
    {
        case PPM_API_PARAMETER_TYPE_DISK_PARTITION:
            fetch_param->req_params.disk_partition_type = api_param->params.disk_partition_type;
            break;
        case PPM_API_PARAMETER_TYPE_FETCH:
            fetch_param->fetch_type = api_param->params.fetch_type;
            break;
        default:
            int_status = PPM_INT_STATUS_INVALID_PARAMETER;
            break;
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_LIST_Destroy
******************************************************************************/
/*!
*  \brief         Destroy PPM param list.
*
*  \param[in]     head - head pointer to PPM param list
*
*  \return        PPM_INT_STATUS_OK                - successful
*                 PPM_INT_STATUS_NOT_OK            - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_PARAM_LIST_Destroy(PPM_INT_PARAM_LIST       *head)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_INT_PARAM_LIST *temp_node = NULL;
    PPM_INT_PARAM_LIST *destroy_node = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_LIST_Destroy"));
    PPM_LOG_FN_ENTRY();

    temp_node = head;
    while (NULL != temp_node)
    {
        int_status |= PPM_PARAM_Destroy(temp_node->int_params);
        destroy_node = temp_node;
        temp_node = temp_node->next;
        PPM_FREE(destroy_node);
    }

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/*----------------------------------------------------------------------------*/
static PPM_INT_STATUS PPM_PARAM_Destroy(
                                PPM_INT_PARAMS                 *int_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_Destroy"));
    PPM_LOG_FN_ENTRY();

    if (NULL == int_params)
    {
        /* Nothing to destroy */
        return PPM_INT_STATUS_OK;
    }

    if (NULL != int_params->content_identifier)
    {
        PPM_FREE(int_params->content_identifier);
    }

    if (NULL != int_params->target.pString)
    {
        int_status |= PPM_PARAM_Delete_PPMAPIStrEx(&(int_params->target));
    }

    if (NULL != int_params->common_params)
    {
        int_status |=
            PPM_PARAM_COMMON_REQUEST_ParamDestroy(int_params->common_params);
    }

    switch (int_params->request_type)
    {
     case PPM_API_REQUEST_OPERATION_TYPE_ADD:
        int_status |=
            PPM_PARAM_ADD_REQUEST_ParamDestroy(int_params->req_params.add);
        break;
     case PPM_API_REQUEST_OPERATION_TYPE_UPDATE:
        int_status |=
            PPM_PARAM_UPDATE_REQUEST_ParamDestroy(int_params->req_params.update);
        break;
     case PPM_API_REQUEST_OPERATION_TYPE_CANCEL:
       int_status |=
           PPM_PARAM_CANCEL_REQUEST_ParamDestroy(int_params->req_params.cancel);
       break;
     case PPM_API_REQUEST_OPERATION_TYPE_FETCH:
       int_status |=
           PPM_PARAM_FETCH_REQUEST_ParamDestroy(int_params->req_params.fetch);
       break;
     default:
            /* Debug if control will reach default case                   */
            /* This should never be the case, I would like to assert here */
        break;
    }

    /* Atlast free the PPM internal param structure */
    PPM_FREE(int_params);

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/*----------------------------------------------------------------------------*/
static PPM_INT_STATUS PPM_PARAM_COMMON_REQUEST_ParamDestroy(
                                PPM_COMMON_REQUEST_PARAMS      *common_params)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_COMMON_REQUEST_ParamDestroy"));
    PPM_LOG_FN_ENTRY();

    /* Validate common_params at the caller */

    if (NULL != common_params->purchase_info)
    {
        int_status |=
            PPM_PARAM_DeletePPVData(common_params->purchase_info);
    }

    if (NULL != common_params->aux_data)
    {
        int_status |=
            PPM_PARAM_DeletePurchaseAuxiliarydata(common_params->aux_data);
    }

    if (NULL != common_params->content_id.pString)
    {
        int_status |=
            PPM_PARAM_Delete_PPMAPIStrEx(&(common_params->content_id));
    }

    if (NULL != common_params->instance_id.pString)
    {
        int_status |=
            PPM_PARAM_Delete_PPMAPIStrEx(&(common_params->instance_id));
    }

    if (NULL != common_params->media_info.pString)
    {
        int_status |=
            PPM_PARAM_Delete_PPMAPIStrEx(&(common_params->media_info));
    }

    if (NULL != common_params->collection_title.pString)
    {
        int_status |=
            PPM_PARAM_Delete_PPMAPIStrEx(&(common_params->collection_title));
    }

    if (NULL != common_params->dvb_event_info)
    {
        int_status |=
            PPM_PARAM_DeleteDVBEventInfo(common_params->dvb_event_info);
    }

    if (NULL != common_params->ibsi_event_info)
    {
        int_status |=
            PPM_PARAM_DeleteIBSIEventInfo(common_params->ibsi_event_info);
    }

    if (NULL != common_params->service_info)
    {
        int_status |=
            PPM_PARAM_DeleteServiceInfo(common_params->service_info);
    }

    if (NULL != common_params->ip_event_info)
    {
        int_status |=
            PPM_PARAM_DeleteIPEventInfo(common_params->ip_event_info);
    }

    if (NULL != common_params->session_config)
    {
        int_status |=
            PPM_PARAM_DeleteSessionConfig(common_params->session_config);
    }

    if (NULL != common_params->session_control)
    {
        int_status |=
            PPM_PARAM_DeleteSessionControlData(common_params->session_control);
    }

    if (NULL != common_params->audio_lang.pString)
    {
        int_status |=
            PPM_PARAM_Delete_PPMAPIStrEx(&(common_params->audio_lang));
    }

    if (NULL != common_params->subt_lang.pString)
    {
        int_status |=
            PPM_PARAM_Delete_PPMAPIStrEx(&(common_params->subt_lang));
    }

    /* Atlast free the common param */
    PPM_FREE(common_params);

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/*----------------------------------------------------------------------------*/
static PPM_INT_STATUS PPM_PARAM_ADD_REQUEST_ParamDestroy(
                                PPM_ADD_REQUEST_PARAMS         *booking_param)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_Destroy"));
    PPM_LOG_FN_ENTRY();

    if (NULL == booking_param)
    {
        /* There is no ADD REQUEST param */
        return PPM_INT_STATUS_OK;
    }

    if (NULL != booking_param->tbr_info)
    {
        int_status |= PPM_PARAM_DeleteTBRInfo(booking_param->tbr_info);
    }

    /* Atlast free the add request param */
    PPM_FREE(booking_param);

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/*----------------------------------------------------------------------------*/
static PPM_INT_STATUS PPM_PARAM_UPDATE_REQUEST_ParamDestroy(
                                PPM_UPDATE_REQUEST_PARAMS         *update_param)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_UPDATE_REQUEST_ParamDestroy"));
    PPM_LOG_FN_ENTRY();

    if (NULL == update_param)
    {
        /* There is no UPDATE REQUEST param */
        return PPM_INT_STATUS_OK;
    }

    if (NULL != update_param->bookmark_info)
    {
        int_status |= PPM_PARAM_DeleteBookmarkInfo(update_param->bookmark_info);
    }

    /* Atlast free the update request param */
    PPM_FREE(update_param);

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/*----------------------------------------------------------------------------*/
static PPM_INT_STATUS PPM_PARAM_CANCEL_REQUEST_ParamDestroy(
                                PPM_CANCEL_REQUEST_PARAMS         *cancel_param)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_CANCEL_REQUEST_ParamDestroy"));
    PPM_LOG_FN_ENTRY();

    /* Nothing to destroy for now */

    /* Atlast free the add cancel param */
    PPM_FREE(cancel_param);

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/*----------------------------------------------------------------------------*/
static PPM_INT_STATUS PPM_PARAM_FETCH_REQUEST_ParamDestroy(
                                PPM_FETCH_REQUEST_PARAMS         *fetch_param)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_FETCH_REQUEST_ParamDestroy"));
    PPM_LOG_FN_ENTRY();

    /* Nothing to destroy inside for now */

    /* Atlast free the fetch param */
    PPM_FREE(fetch_param);

    PPM_LOG_FN_EXIT(int_status);
    return(int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_GetBookingProperties
******************************************************************************/
/*!
*  \brief         Get Booking properties from PPM params.
*
*  \param[in]     int_params - PPM params.
*  \param[out]    booking_type       - Booking type, one of PPM_API_BOOKING_TYPE
*                 booking_strategy   - booking strategy, one of
*                                      PPM_API_BOOKING_STRATEGY
*                 booking_recurrence - booking recurrence,one of
*                                      PPM_API_BOOKING_RECURRENCE
                  auto_tune_enabled  - wether auto tune reminder is enabled
*
*  \return        PPM_INT_STATUS_OK     - successful
*                 PPM_INT_STATUS_NOT_OK - failure
*
******************************************************************************/
PPM_INT_STATUS PPM_PARAM_GetBookingProperties(
                                PPM_INT_PARAMS                 *int_params,
                                PPM_API_BOOKING_TYPE           *booking_type,
                                PPM_API_BOOKING_STRATEGY       *booking_strategy,
                                PPM_API_BOOKING_RECURRENCE     *booking_recurrence,
                                bool                           *is_auto_tune)
{
    PPM_INT_STATUS int_status = PPM_INT_STATUS_OK;
    PPM_ADD_REQUEST_PARAMS *add_params = NULL;
    PPM_COMMON_REQUEST_PARAMS *common_params = NULL;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_GetBookingProperties"));
    PPM_LOG_FN_ENTRY();

    if (NULL == (add_params = int_params->req_params.add))
    {
        int_status = PPM_INT_STATUS_INVALID_PARAMETER;
        PPM_LOG_ERROR(("Add request params not set"));
    }
    else
    {
        *booking_type = add_params->booking_type;
        *booking_strategy = add_params->booking_strategy;

        /* booking recurrence is not set in droid always consider default as single */
        /* this is only for now, until droid cleans up                              */
        *booking_recurrence = PPM_API_BOOKING_RECURRENCE_SINGLE;
        if (PPM_PMASK_CHECK(int_params->pmask,
                            PPM_API_PARAMETER_TYPE_BOOKING_RECURRENCE))
        {
            *booking_recurrence = add_params->booking_recurrence;
        }

        /* Auto tune option is not mandatory */
        common_params = int_params->common_params;
        if ((NULL != common_params)
            && PPM_PMASK_CHECK(int_params->pmask,
                               PPM_API_PARAMETER_TYPE_AUTOTUNE_OPTION))
        {
            *is_auto_tune = common_params->is_autotune;
        }
    }

    PPM_LOG_FN_EXIT(int_status);
    return (int_status);
}

/******************************************************************************
*  Function Name : PPM_PARAM_GetTotalItems
******************************************************************************/
/*!
*  \brief         Get total item ids / sub requests set in PPM params
*
*  \param[in]     int_param_list - Name of the client only used for debugging /
*                                  unit test / purposes
*
*  \return        indexes - Count of item ids / param nodes
*
******************************************************************************/
#ifdef UNIT_TEST_BUILD
uint32_t PPM_PARAM_GetTotalItems(PPM_INT_PARAM_LIST *int_param_list)
{
    uint32_t indexes = 0;
    PPM_INT_PARAM_LIST *temp_node = int_param_list;

    PPM_DECLARE_FUNCTION(("PPM_PARAM_GetTotalItems"));
    PPM_LOG_FN_ENTRY();

    /* param validation to be done in caller */
    while (temp_node != NULL)
    {
        indexes++;
        temp_node = temp_node->next;
    }

    PPM_LOG_RETURN(("Total indexes = [%d]", indexes));
    return (indexes);
}
#endif

