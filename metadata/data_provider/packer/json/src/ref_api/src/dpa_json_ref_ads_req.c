/*****************************************************************************
*  Copyright(c) 2016  : Cisco Video Technologies India Pvt Ltd.
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : DataProvider
*  Task/Module Name    :
*  File Name           : dpa_json_ref_ads_req.c
*  Author              : IB-REF Users team
*
*  Description         :
*
******************************************************************************/
#include <stdlib.h>
#include <limits.h>

#include "type.h"

#include "system_common.h"

#include "dp_api.h"
#include "dp_cfg.h"
#include "dp_log.h"
#include "dpa_json.h"
#include "dpa_json_util.h"

#include "dpa_json_ref_common.h"
#include "vws_ref_error.h"
#include "vwss_util.h"

#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"

#include "dpa_json_ref_ads.h"

#define DPA_JSON_ADS_GET_METHOD_PREFIX          "adZones"
#define DPA_JSON_ADS_GET_METHOD_PREFIX_LEN      7

#define DPA_JSON_ADS_RESOURCE_AD_ASSETS         "adAssets"
#define DPA_JSON_ADS_RESOURCE_AD_ASSETS_LEN     8

static BOOLEAN ADSIsValidRequest(DPA_JSON_REQUEST_PARAMS *request_params);
static SYSTEM_STATUS ADSGetInfo(DPA_JSON_REQUEST_PARAMS *request_params, VWS_JSON_Context_t *resp);
static SYSTEM_STATUS ADSConvertStrToUSHORT(UBYTE *str, USHORT *value);
static SYSTEM_STATUS ParseAdsRequestQueryParams(DPA_JSON_REQUEST_PARAMS *request_params,
                                                 USHORT *ads_count);

 /*****************************************************************************
 *  Function Name : ADSConvertStrToUSHORT
 *****************************************************************************/
 /*!
 *  \brief Converts string to USHORT
 *
 *  \param[IN] str: string to convert
 *  \param[OUT] value: interger value of the string
 *
 *  \return DP_API_STATUS_INVALID_PARAMETER, DP_API_STATUS_OK
 *
 *****************************************************************************/
static SYSTEM_STATUS ADSConvertStrToUSHORT(UBYTE *str, USHORT *value)
{
    SYSTEM_STATUS status = DP_API_STATUS_INVALID_PARAMETER;
    UBYTE *errorcode = NULL;
    int base = 0;
    long val;

    DIAG_DECLARE_FUNCTION("ADSGetInfo");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    val = strtol((char *)str, (char**)&errorcode,base);

    do
    {
        if (str == errorcode)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("No Digits found in %s. Cant convert to number", str));
            break;
        }

        if ((val == LONG_MAX) ||(val == LONG_MIN))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("%s is too large. Cant convert to number", str));
            break;
        }

        if (*errorcode != '\0')
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("%s in %s is not numeric.", errorcode, str));
            break;
        }

        if ((val < 0) || (val > USHRT_MAX))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("%s is out of range.", str));
            break;
        }

        *value = (USHORT) val;
        status = DP_API_STATUS_OK;

    }while (0);

    return status;
}


 /*****************************************************************************
 *  Function Name : ADSIsValidRequest
 *****************************************************************************/
 /*!
 *  \brief Function for input validation
 *
 *  \param[IN] request_params: input params
 *
 *  \return BOOLEAN
 *
 *****************************************************************************/
static BOOLEAN ADSIsValidRequest(DPA_JSON_REQUEST_PARAMS *request_params)
{
    int ret_value = 0;
    BOOLEAN is_valid = FALSE;

    if(request_params && request_params->path && (request_params->path_length > 0)
        && request_params->response_callback && request_params->user_data &&
         (ERR_IS_OK(strncmp_s((const char *) request_params->method,
         HTTP_REQUEST_METHOD_LENGTH, (const char*) HTTP_REQ_GET,
         HTTP_REQUEST_METHOD_LENGTH, &ret_value)) && (!ret_value)))
    {
        is_valid = TRUE;
    }

    return is_valid;
}

 /*****************************************************************************
 *  Function Name : ADSGetInfo
 *****************************************************************************/
 /*!
 *  \brief process the request and dipatches the corresponding response method
 *
 *  \param[IN] request_params: input params
 *  \param[OUT] resp: Json response reference
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS ADSGetInfo(DPA_JSON_REQUEST_PARAMS *request_params, VWS_JSON_Context_t *resp)
{
    UBYTE   *t_buffer = NULL;
    UBYTE   *path = NULL;
    USHORT  key_len = 0;
    int     is_equal = 0;
    USHORT  ad_zone_id = 0;
    USHORT  ad_asset_id = 0;
    USHORT  ad_count = 0;

    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("ADSGetInfo");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        ret_status = ParseAdsRequestQueryParams(request_params, &ad_count);
        if(ret_status != DP_API_STATUS_OK)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ParseAdsRequestQueryParams failed status[0x%x]", ret_status));
            break;
        }

        t_buffer = (UBYTE *)DPA_JSON_Malloc(request_params->path_length);

        if (t_buffer == NULL)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed to allocate Mem %u", request_params->path_length));
            ret_status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
            break;
        }

        path = request_params->path;

        /*Fetch the first keyword*/
        key_len = DPA_JSON_UTIL_GetWordFromPath(path, t_buffer, '/');

        if (key_len <= 1)
        {
            /*No keywords found. invalid request*/
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Unexpected Path %s", request_params->path));
            ret_status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        path += key_len;

        /*Check the keyword matches the adzone request*/
        if (EOK != (strcmp_s(DPA_JSON_ADS_GET_METHOD_PREFIX,
                        DPA_JSON_ADS_GET_METHOD_PREFIX_LEN,
                        (char *)t_buffer,
                        &is_equal))
            || (is_equal != 0))
        {
            /*Not a valid request*/
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed to locate %s in path %s", DPA_JSON_ADS_GET_METHOD_PREFIX, request_params->path));
            ret_status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /*Look for next keyword*/
        key_len = DPA_JSON_UTIL_GetWordFromPath(path, t_buffer, '/');

        if (key_len <= 1)
        {
            /*end of path. Retrieve list of ad zones*/
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Retrieving list of ad zones"));
            ret_status = DPA_JSON_REF_ADS_GetAllAdZones(resp);
            break;
        }

        path += key_len;

        /*convert the keyword to integer. Must be the zone ID*/
        ret_status = ADSConvertStrToUSHORT(t_buffer, &ad_zone_id);

        if (ret_status != DP_API_STATUS_OK)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Unexpected Zone ID in path %s", request_params->path));
            break;
        }

        /*Look for next keyword*/
        key_len = DPA_JSON_UTIL_GetWordFromPath(path, t_buffer, '/');

        if (key_len <= 1)
        {
            /*end of path. Retrieve the zone information*/
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Retrieving the information of a %d adZone", ad_zone_id));
            ret_status = DPA_JSON_REF_ADS_GetAdZoneInfo(ad_zone_id, resp);
            break;
        }

        path += key_len;
        /*check whether it is ad asset request or not*/
        if (EOK != (strcmp_s(DPA_JSON_ADS_RESOURCE_AD_ASSETS,
                        DPA_JSON_ADS_RESOURCE_AD_ASSETS_LEN,
                        (char *)t_buffer,
                        &is_equal))
            || (is_equal != 0))
        {
            /*unexpected request*/
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed to locate %s in path %s", DPA_JSON_ADS_RESOURCE_AD_ASSETS, request_params->path));
            ret_status = DP_API_STATUS_INVALID_PARAMETER;
            break;
        }

        /*fetch the next keyword*/
        key_len = DPA_JSON_UTIL_GetWordFromPath(path, t_buffer, '/');

        if (key_len <= 1)
        {
            /*End of path. Retrieve ad assets*/
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Retrieves single/ list of ad assets applicable for %d adZone", ad_zone_id));
            ret_status = DPA_JSON_REF_ADS_GetAdAssetsByZoneID(ad_zone_id, ad_count, resp);
            break;
        }

        path += key_len;

        /*convert keyword to integer. Must be asset ID.*/
        ret_status = ADSConvertStrToUSHORT(t_buffer,&ad_asset_id);

        if (ret_status != DP_API_STATUS_OK)
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Unexpected Asset ID in path %s", request_params->path));
            break;
        }

        key_len = DPA_JSON_UTIL_GetWordFromPath(path, t_buffer, '/');

        if (key_len <= 1)
        {
            /*end of path. retrieve ad asset information*/
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("Retrieving the information of a %d adZone", ad_zone_id));
            ret_status = DPA_JSON_REF_ADS_GetAdAssetByID(ad_zone_id, ad_asset_id, resp);
            break;
        }

        ret_status = DP_API_STATUS_INVALID_PARAMETER;

    }while(0);

    if (t_buffer != NULL)
    {
        DPA_JSON_Free(t_buffer);
        t_buffer = NULL;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ret_status);
    return ret_status;
}

/******************************************************************************
 *  Function Name : DPA_JSON_REF_ADS_GetInfo
 *****************************************************************************/
 /*!
 *  \brief            Gets AD info from Dynamic Ads
 *
 *
 *  \param[in]        request_params - url path & query params for ad
 *
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ADS_GetInfo(DPA_JSON_REQUEST_PARAMS *request_params)
{
    VWS_JSON_Context_t json_resp = {0};
    SYSTEM_STATUS status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_ADS_GetInfo");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* Check the validity of the request */
    if(ADSIsValidRequest(request_params) != TRUE)
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,("ADSIsValidRequest failed"));
        return DP_API_STATUS_INVALID_PARAMETER;
    }

    /* Initialise the json response */
    if(!SYSTEM_STATUS_IS_OK((status =
                DPA_JSON_REF_InitJSONResponse(&json_resp, request_params))))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
            ("DPA_JSON_REF_InitJSONResp failed with with STATUS[0x%x]", status));
    }
    else if(!SYSTEM_STATUS_IS_OK(status = ADSGetInfo(request_params, &json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id,
        ("ADSGetInfo failed STATUS[0x%x]!!", status));
    }
    else
    {
        /* nothing to do */
    }

    if(!SYSTEM_STATUS_IS_OK(status))
    {
        DPA_JSON_REF_FormErrorJson(&json_resp, status);
    }

    DIAG_LOG_INFO(g_dp_diag_segment_id, ("CI JSON RESPONSE:\n %s",
                        json_resp.buffer?json_resp.buffer:"NULL Response"));

    if (!SYSTEM_STATUS_IS_OK(status = VWS_JSON_Context_Term(&json_resp)))
    {
        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("DPA_JSON_REF_TermJSONResponse failed.."));
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

static SYSTEM_STATUS ParseAdsRequestQueryParams(          DPA_JSON_REQUEST_PARAMS *request_params,
                                                          USHORT *ads_count)
{
    SYSTEM_STATUS status = DP_API_STATUS_OK;
    const UBYTE *param_name = NULL;
    const UBYTE *param_value = NULL;
    USHORT param_name_len = 0;
    USHORT param_value_len = 0;
    USHORT query_offset = 0;
    int safec_ret_status = EOK;

    DIAG_DECLARE_FUNCTION(("ParseAdsRequestQueryParams"));
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    /* default value */
    *ads_count = 0;
    if (!request_params->query || request_params->query_length < 1)
    {
        DIAG_LOG_WARN(g_dp_diag_segment_id,("Query is NULL/Length is zero Leng:[%d]",
                                                    request_params->query_length ));
        return DP_API_STATUS_OK;
    }

    do
    {
        DPA_JSON_UTIL_ParseRestfulQueryString(request_params->query,
                                          request_params->query_length,
                                          &query_offset,
                                          &param_name, &param_name_len,
                                          &param_value, &param_value_len);

        if( !param_value || !param_value_len || !param_name || !param_name_len )
        {
             DIAG_LOG_WARN(g_dp_diag_segment_id,("Unsupported parameter "
                    "len=%d, name=\"%s\"", param_name_len, param_name));
             status = DP_API_STATUS_INVALID_PARAMETER;
             break;
        }

        DIAG_LOG_INFO(g_dp_diag_segment_id,("Process parameter len=%u, name=\"%s\","
                                            "value_len=%u, value=\"%s\"",
                                            param_name_len,
                                            param_name,
                                            param_value_len,
                                            param_value));

        if (REF_IS_PARAM_PRESENT(param_name, JSON_FIELD_REF_COUNT, param_name_len, safec_ret_status))
        {
            if (!GET_SHORT_INT_PARAMVALUE(param_value,
                ads_count) || (*ads_count != REF_MAX_LIMIT_MINIMUM_VALUE))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("Unsupported "
                    "len=%d, param_value=\"%s\"", param_value_len, param_value));
                status = DP_API_STATUS_INVALID_PARAMETER;
                break;
            }
        }
    }while ((query_offset + 1) < (request_params->query_length));

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, status);
    return status;
}

