/*****************************************************************************
*  Copyright(c) 2017  : Cisco Video Technologies India Pvt Ltd.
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
*  File Name           : dpa_json_ref_ads_resp.c
*  Author              : IB-REF Users team
*
*  Description         :
*
******************************************************************************/

#include "type.h"

#include "system_common.h"

#include "dp_api.h"
#include "dp_internal.h"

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
#include "apicagen.h"

#ifndef _in_
#define _in_
#endif

#ifndef _out_
#define _out_
#endif

#ifndef _in_out_
#define _in_out_
#endif

#include "epgads.h"

#ifndef ERR_IS_OK
#define ERR_IS_OK(err_no)    ((err_no) == EOK)
#endif
#ifndef ERR_IS_NOTOK
#define ERR_IS_NOTOK(err_no) (!ERR_IS_OK((err_no)))
#endif

#define DPA_JSON_ADS_FEILD_ID                   "id"
#define DPA_JSON_ADS_FEILD_AD_ASSESTS           "adAssets"
#define DPA_JSON_ADS_FEILD_ASSET_TYPE           "assetType"
#define DPA_JSON_ADS_FEILD_CAMPAIGN_ID          "campaignId"
#define DPA_JSON_ADS_FEILD_DURATION             "duration"
#define DPA_JSON_ADS_FEILD_MEDIA                "media"
#define DPA_JSON_ADS_FEILD_MIME_TYPE            "mimeType"
#define DPA_JSON_ADS_FEILD_URL                  "url"
#define DPA_JSON_ADS_FEILD_ZONE                 "zone"
#define DPA_JSON_ADS_FEILD_AD_TEXT              "adText"

#define DPA_JSON_ADS_FEILD_ASSET_LIST           "assetList"

#define DPA_JSON_ADS_ASSET_ID_FORMAT            "assetId%d"
#define DPA_JSON_ADS_ZONE_ID_FORMAT             "zoneId%d"
#define DPA_JSON_ADS_CAMPAIGN_ID_FORMAT         "campaignId%d"

#define DPA_JSON_ADS_ERROR_ID_NOT_IMPLEMENTED       "NOT_IMPLEMENTED"
#define DPA_JSON_ADS_ERROR_TEXT_NOT_IMPLEMENTED     "Method is not implemented"


#define DPA_JSON_ADS_MAX_ASSET_TYPE             (4)


const char *f_dpa_ads_asset_type[DPA_JSON_ADS_MAX_ASSET_TYPE] =
{
    "unknown",
    "video",
    "image",
    "text"
};

 /*****************************************************************************
 *  Function Name : ADSFormMediaURL
 *****************************************************************************/
 /*!
 *  \brief Function for forming a media url string
 *
 *  \param[IN] info : Ad Asset Info
 *  \param[OUT] url : buffer to write the media url
 *  \param[IN/OUT] url_len : buffer length
 *
 *  \return none
 *
 *****************************************************************************/
static void ADSFormMediaURL(EPG_AD_ASSET_INFO *info, char *url, ULONG *url_len)
{
    ULONG bytes_written = 0;
    char buffer[VWS_MAX_URI_LEN] = {0};
    char *temp = NULL;

    /* Form the url based on the file server configuration */
    if ((g_dp_configurations.http_server_config.valid) &&
        (g_dp_configurations.ads_prefix[0] != 0))
    {
        temp = strrchr((char *)info->asset_data.image_asset_path, '/');
        if (temp== NULL)
        {
            temp = (char *)info->asset_data.image_asset_path;
        }
        else
        {
            temp++;
        }
        VWS_JSON_URI_Encode(temp, strnlen_s(temp, EPGE_ADS_MAX_IMAGE_FILENAME_LENGTH), buffer);
        bytes_written = snprintf(url, *url_len,
                                "http://%s:%u%s/%s/%s",
                                g_dp_configurations.http_server_config.ip_address,
                                g_dp_configurations.http_server_config.port_number,
                                g_dp_configurations.http_server_config.alias,
                                g_dp_configurations.ads_prefix,
                                buffer);
    }
    else
    {
        /* Form the url based on the file sytem url */
        temp = strrchr((char *)info->asset_data.image_asset_path, ':');
        if (temp == NULL)
        {
            temp = (char *)info->asset_data.image_asset_path;
        }
        else
        {
            temp++;
        }
        if (EOK == strncpy_s(buffer, VWS_MAX_URI_LEN, (const char *)temp, strnlen_s((const char *)temp, EPGE_ADS_MAX_IMAGE_FILENAME_LENGTH)))
        {
            bytes_written = snprintf(url, *url_len,
                                    "%s",
                                    buffer);
        }
    }
    *url_len = bytes_written;
}

 /*****************************************************************************
 *  Function Name : ADSFormAssetURI
 *****************************************************************************/
 /*!
 *  \brief Function for forming ad asset uri
 *
 *  \param[IN] info : Ad Asset Info
 *  \param[OUT] uri : buffer to write the asset uri
 *  \param[IN/OUT] uri_len : buffer length
 *
 *  \return none
 *
 *****************************************************************************/
static void ADSFormAssetURI(EPG_AD_ASSET_INFO *info, char *uri, ULONG *uri_len)
{
    ULONG bytes_written;
    UBYTE device_id[CA_STB_MAX_DATA_LENGTH];

    VWSS_UTIL_GetDeviceId(device_id);

    bytes_written = snprintf(uri, *uri_len,
                        "/devices/%s/adZones/zoneId%lu/adAssets/assetId%lu",
                        device_id,
                        info->zone_id,
                        info->asset_id);

    *uri_len = bytes_written;
}

 /*****************************************************************************
 *  Function Name : ADSFormZoneURI
 *****************************************************************************/
 /*!
 *  \brief Function for forming ad asset zone uri
 *
 *  \param[IN] info : Ad Asset Info
 *  \param[OUT] uri : buffer to write the zone uri
 *  \param[IN/OUT] uri_len : buffer length
 *
 *  \return none
 *
 *****************************************************************************/
static void ADSFormZoneURI(USHORT ad_zone_id, char *uri, ULONG *uri_len)
{
    ULONG bytes_written;
    UBYTE device_id[CA_STB_MAX_DATA_LENGTH];

    VWSS_UTIL_GetDeviceId(device_id);

    bytes_written = snprintf(uri, *uri_len,
                        "/devices/%s/adZones/zoneId%u",
                        device_id,
                        ad_zone_id);

    *uri_len = bytes_written;
}

 /*****************************************************************************
 *  Function Name : ADSFormZoneURI
 *****************************************************************************/
 /*!
 *  \brief Function for forming ad asset zone uri
 *
 *  \param[IN] info : Ad Asset Info
 *  \param[OUT] uri : buffer to write the zone uri
 *  \param[IN/OUT] uri_len : buffer length
 *
 *  \return none
 *
 *****************************************************************************/
static void ADSFormAssetListURI(USHORT zone_id, char *uri, ULONG *uri_len)
{
    ULONG bytes_return;
    UBYTE device_id[CA_STB_MAX_DATA_LENGTH];

    VWSS_UTIL_GetDeviceId(device_id);

    bytes_return = snprintf(uri, *uri_len,
                        "/devices/%s/adZones/zoneId%u/asAssets",
                        device_id,
                        zone_id);

    *uri_len = bytes_return;
}


 /*****************************************************************************
 *  Function Name : ADSFormMediaLinks
 *****************************************************************************/
 /*!
 *  \brief Function for forming ad asset media links
 *
 *  \param[OUT] resp : json response reference
 *  \param[IN] info : Ad Asset Info
 *
 *  \return none
 *
 *****************************************************************************/
static void ADSFormMediaLinks(VWS_JSON_Context_t *resp, EPG_AD_ASSET_INFO *info)
{
    char buffer[VWS_MAX_URI_LEN] = {0};
    ULONG   buff_len = 0;

/*
 *  "_links": {
 *      "self": {
 *      "href": "/devices/1234/adZones/zoneId0/adAssets/assetId0"
 *      },
 *      "zone": {
 *      "href": "/devices/1234/adZones/zoneId0"
 *      }
 */

    VWS_JSON_AddItem(resp, JSON_FIELD_LINKS);
    VWS_JSON_StartObject(resp);

    buff_len = VWS_MAX_URI_LEN;

    ADSFormAssetURI(info,buffer,&buff_len);
    VWS_Format_Link_To_JSON(resp,JSON_FIELD_LINK_SELF,buffer,NULL, FALSE);

    buff_len = VWS_MAX_URI_LEN;

    ADSFormZoneURI(info->zone_id,buffer,&buff_len);
    VWS_Format_Link_To_JSON(resp,DPA_JSON_ADS_FEILD_ZONE,buffer,NULL, FALSE);

    VWS_JSON_EndObject(resp);
}

 /*****************************************************************************
 *  Function Name : ADSFormMediaInfo
 *****************************************************************************/
 /*!
 *  \brief Function for forming ad asset media info
 *
 *  \param[OUT] resp : json response reference
 *  \param[IN] info : Ad Asset Info
 *
 *  \return none
 *
 *****************************************************************************/
static void ADSFormMediaInfo(VWS_JSON_Context_t *resp, EPG_AD_ASSET_INFO *info)
{
    char buffer[VWS_MAX_URI_LEN] = {0};
    ULONG   buff_len = 0;
/*
 * media": [{
 * "mimeType": "image/jpeg",
 * "url": "/devices/1234/adZones/zoneId0/adAssets/assetId0/65900.jpg",
 * "height": 300,
 * "width": 200
 *  }]
*/

    /*"media": */
    VWS_JSON_AddItem(resp, DPA_JSON_ADS_FEILD_MEDIA);
    VWS_JSON_StartArray(resp);
    VWS_JSON_StartObject(resp);

    switch (info->asset_type)
    {
        case EPGADS_ASSET_TYPE_VIDEO:
            VWS_JSON_AddItem(resp, DPA_JSON_ADS_FEILD_MIME_TYPE);
            DPA_JSON_UTIL_GetMimeTypeOfMediaRes(
                    info->asset_data.video_asset_path,
                    (UBYTE*)buffer);
            VWS_JSON_AddString(resp, buffer);
            buff_len = VWS_MAX_URI_LEN;

            ADSFormMediaURL(info, buffer, &buff_len);
            VWS_JSON_AddItem(resp, DPA_JSON_ADS_FEILD_URL);
            VWS_JSON_AddString(resp, buffer);
            break;

        case EPGADS_ASSET_TYPE_IMAGE:
            VWS_JSON_AddItem(resp, DPA_JSON_ADS_FEILD_MIME_TYPE);

            DPA_JSON_UTIL_GetMimeTypeOfMediaRes(
                    info->asset_data.image_asset_path,
                    (UBYTE*)buffer);

            VWS_JSON_AddString(resp, buffer);

            buff_len = VWS_MAX_URI_LEN;

            ADSFormMediaURL(info, buffer, &buff_len);
            VWS_JSON_AddItem(resp, DPA_JSON_ADS_FEILD_URL);
            VWS_JSON_AddString(resp, buffer);
            break;
    }

    VWS_JSON_EndObject(resp);
    VWS_JSON_EndArray(resp);
}

 /*****************************************************************************
 *  Function Name : ADSFormAdAsset
 *****************************************************************************/
 /*!
 *  \brief Function for forming ad asset info
 *
 *  \param[OUT] resp : json response reference
 *  \param[IN] info : Ad Asset Info
 *
 *  \return SYSTEM_STATUS
 *
 *****************************************************************************/
static SYSTEM_STATUS ADSFormAdAsset(VWS_JSON_Context_t *resp, EPG_AD_ASSET_INFO *info)
{
    char    buffer[VWS_MAX_URI_LEN] = {0};
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;

    DIAG_LOG_INFO(g_dp_diag_segment_id,
                    ("Forming Asset Info[ZoneID#%d, AssetID#%d, CampaignID%d, AssetType %d, Duration %u]",
                        info->zone_id,
                        info->asset_id,
                        info->campaign_id,
                        info->asset_type,
                        info->duration));
    do
    {
        if (VWS_STATUS_OK != VWS_JSON_StartObject(resp))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartObject failed"));
            break;
        }

        /*"id": "assetId0"*/
        if (VWS_STATUS_OK != VWS_JSON_AddItem(resp, DPA_JSON_ADS_FEILD_ID))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem failed for DPA_JSON_ADS_FEILD_ID"));
            break;
        }
        sprintf (buffer, DPA_JSON_ADS_ASSET_ID_FORMAT, info->asset_id);
        if (VWS_STATUS_OK != VWS_JSON_AddString(resp, buffer))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddString failed for DPA_JSON_ADS_FEILD_ID"));
            break;
        }

        /*"assetType": "image"*/
        if (VWS_STATUS_OK != VWS_JSON_AddItem(resp, DPA_JSON_ADS_FEILD_ASSET_TYPE))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem failed for DPA_JSON_ADS_FEILD_ASSET_TYPE"));
            break;
        }
        if (info->asset_type > EPGADS_ASSET_TYPE_TEXT)
        {
            info->asset_type = EPGADS_ASSET_TYPE_INVALID;
        }
        if (VWS_STATUS_OK != VWS_JSON_AddString(resp, f_dpa_ads_asset_type[info->asset_type]))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddString failed for asset type"));
            break;
        }

        /*"campaignId": "campaignId0"*/
        if (VWS_STATUS_OK != VWS_JSON_AddItem(resp, DPA_JSON_ADS_FEILD_CAMPAIGN_ID))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem failed for DPA_JSON_ADS_FEILD_CAMPAIGN_ID"));
            break;
        }
        sprintf (buffer, DPA_JSON_ADS_CAMPAIGN_ID_FORMAT, info->campaign_id);
        if (VWS_STATUS_OK != VWS_JSON_AddString(resp, buffer))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddString failed for DPA_JSON_ADS_FEILD_CAMPAIGN_ID"));
            break;
        }

        /*"duration" : 60*/
        if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(resp, DPA_JSON_ADS_FEILD_DURATION, info->duration))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Uint32_Property_To_JSON failed for DPA_JSON_ADS_FEILD_DURATION"));
            break;
        }

        /*"adText": "ad text string"*/
        if (info->asset_type == EPGADS_ASSET_TYPE_TEXT)
        {
            if (VWS_STATUS_OK != VWS_Format_String_Property_To_JSON(resp, DPA_JSON_ADS_FEILD_AD_TEXT, (const char*)(&(info->asset_data.text_asset_data[0]))))
            {
                DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_String_Property_To_JSON failed for DPA_JSON_ADS_FEILD_AD_TEXT"));
                break;
            }
        }
        else
        {
            ADSFormMediaInfo(resp, info);
        }

        ADSFormMediaLinks(resp, info);

        if (VWS_STATUS_OK != VWS_JSON_EndObject(resp))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndObject failed"));
            break;
        }
        ret_status = DP_API_STATUS_OK;
    }while(0);

    return ret_status;
}

/******************************************************************************
 *  Function Name : DPA_JSON_REF_ADS_GetAdAssetByID
 *****************************************************************************/
 /*!
 *  \brief            Gets Ad asset info for the given Asset ID
 *
 *
 *  \param[in]        ad_zone_id - zone id
 *  \param[in]        ad_asset_id - asset id
 *  \param[out]       resp - json response context reference
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ADS_GetAdAssetByID(USHORT ad_zone_id, USHORT ad_asset_id, VWS_JSON_Context_t *resp)
{
    STATUS status = NOT_OK;
    EPG_AD_ASSET_INFO   epg_ad_asset;
    SYSTEM_STATUS ret_status = DP_API_STATUS_INTERNAL_SERVER_ERROR;

    DIAG_DECLARE_FUNCTION("EPGADSGetAdAssetByID");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);


    status = ENGAPIEPGADSGetAdAssetByAssetID(ad_asset_id, &epg_ad_asset);

    if (status == OK)
    {
        ret_status = ADSFormAdAsset(resp, &epg_ad_asset);
    }
    else
    {
        /* As of now send no content for the failure case */
        ret_status = DP_API_STATUS_SUCCESS_NO_DATA;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ret_status);
    return ret_status;
}

/******************************************************************************
 *  Function Name : DPA_JSON_REF_ADS_GetAdAssetsByZoneID
 *****************************************************************************/
 /*!
 *  \brief            Gets ad asset info for the given zone ID
 *
 *
 *  \param[in]        ad_zone_id - zone id
 *                    count - query param for single ad asset
 *  \param[out]       resp - json response context reference
 *
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ADS_GetAdAssetsByZoneID(USHORT ad_zone_id, USHORT count, VWS_JSON_Context_t *resp)
{
    STATUS status = NOT_OK;
    ULONG num_assets = 0;
    EPG_AD_ASSET_LIST epg_ad_asset_list = {0};
    EPG_AD_ASSET_INFO epg_ad_asset = {0};
    ULONG asset_num = 0;
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("EPGADSGetAdAssetsByZoneID");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    do
    {
        if (VWS_STATUS_OK != VWS_JSON_StartObject(resp))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartObject failed"));
            break;
        }

        if (count == 1)
        {
            /* For single ad asset */
            status = ENGAPIEPGADSGetAdAsset(ad_zone_id, &epg_ad_asset);
            if (status == OK)
            {
                /* For single ad asset we shall not fetch number of assets as its should be used */
                /* only for asset list API of dynamiclite */
                if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(resp, JSON_FIELD_REF_TOTAL, count))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Uint32_Property_To_JSON failed"));
                    break;
                }
                if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(resp, JSON_FIELD_REF_COUNT, count))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Uint32_Property_To_JSON failed for JSON_FIELD_REF_COUNT"));
                    break;
                }
                DIAG_LOG_INFO(g_dp_diag_segment_id, ("[ZoneID#%u] Forming Json", ad_zone_id));
                if (VWS_STATUS_OK != VWS_JSON_AddItem(resp, DPA_JSON_ADS_FEILD_AD_ASSESTS))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem failed for DPA_JSON_ADS_FEILD_AD_ASSESTS"));
                    break;
                }
                if (VWS_STATUS_OK != VWS_JSON_StartArray(resp))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartArray failed"));
                    break;
                }
                ret_status = ADSFormAdAsset(resp, &epg_ad_asset);
                if (VWS_STATUS_OK != VWS_JSON_EndArray(resp))
                {
                    ret_status = DP_API_STATUS_NOT_OK;
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("ADSFormAdAsset failed"));
                    break;
                }
            }
            else
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id,("ENGAPIEPGADSGetAdAsset failed"));
                ret_status = DP_API_STATUS_SUCCESS_NO_DATA;
            }
        }
        else
        {
            num_assets = ENGAPIEPGADSGetNumOfAdAssets(ad_zone_id);
            DIAG_LOG_INFO(g_dp_diag_segment_id, ("[ZoneID#%u] number of assets %u", ad_zone_id, num_assets));

            if (num_assets > 0)
            {
                if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(resp, JSON_FIELD_REF_TOTAL, num_assets))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Uint32_Property_To_JSON failed"));
                    break;
                }
                /* For ad asset list*/
                epg_ad_asset_list.ad_asset_info = (EPG_AD_ASSET_INFO *)DPA_JSON_Malloc(num_assets * sizeof (EPG_AD_ASSET_INFO));
                epg_ad_asset_list.ad_asset_list_size = num_assets;
                if (VWS_STATUS_OK != VWS_Format_Uint32_Property_To_JSON(resp, JSON_FIELD_REF_COUNT, num_assets))
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_Format_Uint32_Property_To_JSON failed for JSON_FIELD_REF_COUNT"));
                    break;
                }
                if (epg_ad_asset_list.ad_asset_info != NULL)
                {
                    if (EOK != memset_s(epg_ad_asset_list.ad_asset_info, (num_assets)*sizeof(EPG_AD_ASSET_INFO), 0, (num_assets)*sizeof(EPG_AD_ASSET_INFO)))
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id,("memset_s failed for epg_ad_asset_list.ad_asset_info"));
                        break;
                    }
                    status = ENGAPIEPGADSGetAdAssetList(ad_zone_id, &epg_ad_asset_list);

                    if (status == OK)
                    {
                        DIAG_LOG_INFO(g_dp_diag_segment_id, ("[ZoneID#%u] Forming Json", ad_zone_id));
                        if (VWS_STATUS_OK != VWS_JSON_AddItem(resp, DPA_JSON_ADS_FEILD_AD_ASSESTS))
                        {
                            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddItem failed for DPA_JSON_ADS_FEILD_AD_ASSESTS"));
                            break;
                        }
                        if (VWS_STATUS_OK != VWS_JSON_StartArray(resp))
                        {
                            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_StartArray failed"));
                            break;
                        }
                        for (asset_num=0; asset_num<num_assets; asset_num++)
                        {
                            if (VWS_STATUS_OK != VWS_JSON_AddDelimiter(resp))
                            {
                                DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_AddDelimiter failed"));
                                break;
                            }
                            ret_status = ADSFormAdAsset(resp, &epg_ad_asset_list.ad_asset_info[asset_num]);
                            if (ret_status != DP_API_STATUS_OK)
                            {
                                DIAG_LOG_ERROR(g_dp_diag_segment_id,("ADSFormAdAsset failed"));
                                break;
                            }
                        }
                        if (VWS_STATUS_OK != VWS_JSON_EndArray(resp))
                        {
                            ret_status = DP_API_STATUS_NOT_OK;
                            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndArray failed"));
                            break;
                        }
                    }
                    else
                    {
                        DIAG_LOG_ERROR(g_dp_diag_segment_id, ("ENGAPIEPGADSGetAdAssetList(%u) failed %u", ad_zone_id, status));
                        ret_status = DP_API_STATUS_SUCCESS_NO_DATA;
                    }
                }
                else
                {
                    DIAG_LOG_ERROR(g_dp_diag_segment_id, ("Failed to allocate %u", (num_assets * sizeof (EPG_AD_ASSET_INFO))));
                }
            }
            else
            {
                DIAG_LOG_INFO(g_dp_diag_segment_id, ("No assets found for zone id %u", ad_zone_id));
                ret_status = DP_API_STATUS_SUCCESS_NO_DATA;
            }
        }

        if (VWS_STATUS_OK != VWS_JSON_EndObject(resp))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("VWS_JSON_EndObject failed"));
            ret_status = DP_API_STATUS_NOT_OK;
            break;
        }
    }while(0);

    if (epg_ad_asset_list.ad_asset_info != NULL)
    {
        if (DP_API_STATUS_OK != DPA_JSON_Free(epg_ad_asset_list.ad_asset_info))
        {
            DIAG_LOG_ERROR(g_dp_diag_segment_id,("DPA_JSON_Free failed"));
            ret_status = DP_API_STATUS_NOT_OK;
        }
        epg_ad_asset_list.ad_asset_info = NULL;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ret_status);

    return ret_status;
}

/******************************************************************************
 *  Function Name : DPA_JSON_REF_ADS_GetAdZoneInfo
 *****************************************************************************/
 /*!
 *  \brief            Gets ad zone information for the given zone ID
 *
 *
 *  \param[in]        ad_zone_id - zone id
 *  \param[out]       resp - json response context reference
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ADS_GetAdZoneInfo(USHORT ad_zone_id, VWS_JSON_Context_t *resp)
{
    SYSTEM_STATUS ret_status = DP_API_STATUS_INTERNAL_SERVER_ERROR;
    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_ADS_GetAdZoneInfo");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);
    char buffer[VWS_MAX_URI_LEN];
    ULONG   buff_len = 0;

    ULONG num_assets;

    num_assets = ENGAPIEPGADSGetNumOfAdAssets(ad_zone_id);

    if (num_assets > 0)
    {

        /*
         *  "_links": {
         *      "self": {
         *      "href": "/devices/1234/adZones/zoneId0"
         *      },
         *      "assetList": {
         *      "href": "/devices/1234/adZones/zoneId0/adAsset"
         *      }
         */

        VWS_JSON_AddItem(resp, JSON_FIELD_LINKS);
        VWS_JSON_StartObject(resp);

        buff_len = VWS_MAX_URI_LEN;

        ADSFormZoneURI(ad_zone_id,buffer,&buff_len);
        VWS_Format_Link_To_JSON(resp,JSON_FIELD_LINK_SELF,buffer,NULL, FALSE);

        buff_len = VWS_MAX_URI_LEN;

        ADSFormAssetListURI(ad_zone_id,buffer,&buff_len);
        VWS_Format_Link_To_JSON(resp,DPA_JSON_ADS_FEILD_ASSET_LIST,buffer,NULL, FALSE);

        VWS_JSON_EndObject(resp);

        ret_status = DP_API_STATUS_OK;
    }
    else
    {
        /*Currently sending no content*/
        ret_status = DP_API_STATUS_SUCCESS_NO_DATA;
    }

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ret_status);
    return ret_status;
}

/******************************************************************************
 *  Function Name : DPA_JSON_REF_ADS_GetAllAdZones
 *****************************************************************************/
 /*!
 *  \brief            Gets the list of ad zones
 *
 *
 *  \param[out]       resp - json response context reference
 *
 *
 *  \return           Returns the status of the request as SYSTEM_STATUS.
 *                    Possible values are
 *                    DP_API_STATUS_OK - Request executed successfully.
 *                    DP_API_STATUS_XXX - For respective error / warning.
 *
 *****************************************************************************/
SYSTEM_STATUS DPA_JSON_REF_ADS_GetAllAdZones(VWS_JSON_Context_t *resp)
{
    VWS_REF_ERROR_INFO err_info = {};
    char *err_msg = DPA_JSON_ADS_ERROR_TEXT_NOT_IMPLEMENTED;
    SYSTEM_STATUS ret_status = DP_API_STATUS_NOT_OK;

    DIAG_DECLARE_FUNCTION("DPA_JSON_REF_ADS_GetAllAdZones");
    DIAG_LOG_FN_ENTRY(g_dp_diag_segment_id);

    err_info.err_id = DPA_JSON_ADS_ERROR_ID_NOT_IMPLEMENTED;
    err_info.displayMessage = NULL;
    err_info.data = NULL;
    err_info.err_msg = &err_msg;
    err_info.err_msg_len = 1;

    VWS_JSON_Set_Http_Status(resp, HTTP_STATUS_CODE_500);
    ret_status = VWS_Format_REF_Error_To_JSON(resp, &err_info);

    DIAG_LOG_FN_EXIT(g_dp_diag_segment_id, ret_status);

    return ret_status;
}

