/*!******************************************************************************
*  Copyright (c) NDS Limited 2011-2012
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this code and related documentation together with
*  any other associated intellectual property rights are vested in
*  NDS Limited and may not be used except in accordance with the terms
*  of the license that you have entered into with NDS Limited.
*  Use of this material without an express license from NDS Limited
*  shall be an infringement of copyright and any other intellectual
*  property rights that may be incorporated with this material.
********************************************************************************
*
*  Project Name         : RMD
*  Task/Module Name     : MDA interface to internal PPSC agent
*  File Name            : rmd_mda_ppsc.c
*  Author               :
*  Originated           :
*  Description          : This file will have all the internal RMD implementation
*                         for PPSC MetaData Agent - Request and Retrieval of data
*                         for Servicelist object and other metadata properties
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* Std includes */
#include "type.h"

/* ANSI Includes */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <stdlib.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"
#include "ucos.h"

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "sqlite3.h"
#include "apiofs.h"
#include "apirtc.h"
#include "rtc.h"

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "diag_log.h"
#include "dbengine_api.h"
#include "appevent.h"

/* External includes */
#include "content_util.h"
#include "vws_mem.h"

#include "ppsc_api.h"

/* RMD Internal Includes */
#include "rmd_log.h"
#include "dp_internal.h"
#include "dp_mdm.h"
#include "dp_mdm_internal.h"
#include "rmd_mda_interface.h"
#include "rmd_mda_ppsc.h"
#include "dp_mdm.h"
#include "dp_mem.h"

#include "json_parser_util_api.h"
#include "json_parser_util_int.h"
#include "json_parse_catalogitem.h"
#include "pvr_parse_catalog_item_util.h"

/*!============================================================================*/
/*!====================Static Definitions and Macros===========================*/
/*!============================================================================*/
#define RMD_MDA_NUM_PPSC_REQ_PARAMS 3

#define MDA_SAFE_FREE(p)  if (p != NULL){DP_Free(p); p=NULL;}

#define STRNCMP(x,y,n)                          (strncmp(x,y,n) == 0)

#define BREAK_ON_ERROR(status)    \
                                                if (DP_RMD_STATUS_OK != (status))           \
                                                {                                               \
                                                    RMD_LOG_ERROR(("status = [%d]", (status))); \
                                                    break;                                      \
                                                }

/* Predefined Media Strings from Headend */
#define  MEDIA_TYPE_POSTER           "urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1"
#define  MEDIA_TYPE_TRAILER          "urn:nnds:Metro:metadata:MediaTypeCS:2007:1.1"
#define  MEDIA_TYPE_BOX_COVER        "urn:nnds:Metro:metadata:MediaTypeCS:2007:2.2"
#define  MEDIA_TYPE_THUMBNAIL        "urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1.1"
#define  MEDIA_TYPE_BARKER_CHANNEL   "urn:nnds:Metro:metadata:MediaTypeCS:2007:1.3"
#define  MEDIA_TYPE_HELP_VIDEO       "urn:nnds:Metro:metadata:MediaTypeCS:2007:1.2"
#define  MEDIA_TYPE_THEATRE          "urn:nnds:Metro:metadata:MediaTypeCS:2007:2.1.3"


#ifndef NELEMENTS
#define NELEMENTS(array)                        ((sizeof(array)/sizeof(array[0])))
#endif

typedef struct _RMD_MDA_PPSC_SOURCE_MAP
{
    char                           *source_str;
    DP_RMD_CONTENT_SOURCE           source;
} RMD_MDA_PPSC_SOURCE_MAP_t;

typedef struct _RMD_MDA_PPSC_MEDIA_TYPE_MAP
{
    char                           *mediatype_str;
    DP_RMD_MEDIA_TYPE               media_type;
} RMD_MDA_PPSC_MEDIA_TYPE_MAP_t;

typedef struct _RMD_MDA_PPSC_PR_SCHEME
{
    char                           *parental_scheme_str;
    DP_RMD_PARENTAL_RATING_SCHEME   parental_scheme;
} RMD_MDA_PARENTAL_RATING_SCHEME_MAP_t;

typedef struct _RMD_MDA_PPSC_AUDIO_TYPE
{
    char                           *audio_type_str;
    DP_RMD_AUDIO_TYPE               audio_type;
} RMD_MDA_PPSC_AUDIO_TYPE_MAP_t;

typedef DP_RMD_STATUS (*MDM_MAP_CATALOG_ITEM_PROP_HDLR)(
                                           uint8_t                     *json,
                                           JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                           DP_METADATA_EXTENDED_INT    *data);

#define MIN(a,b) (a)<(b)?(a):(b)

#define HHMMSS_TO_SECS(hh, mm, ss)      ((((hh) * 60) + (mm)) * 60 + (ss))
/*!============================================================================*/
/*!======================== External Functions =======================================*/
/*!============================================================================*/


/*!============================================================================*/
/*!========================== Static Functions =======================================*/
/*!============================================================================*/
static DP_RMD_STATUS MapCatalogItemBaseContent(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data);
static DP_RMD_STATUS MapCatalogItemShortSynopsis(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data);
static DP_RMD_STATUS MapCatalogItemLongSynopsis(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data);
static DP_RMD_STATUS MapCatalogItemExtendedContent(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data);
static DP_RMD_STATUS MapCatalogItemSubtitleLangs(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data);
static DP_RMD_STATUS MapCatalogItemAudioLangs(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data);
static DP_RMD_STATUS MapCatalogItemSubtitleHOH(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data);
static DP_RMD_STATUS MapCatalogItemContentDRMFlags(
                                    uint8_t  *json,
                                    JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                    DP_METADATA_EXTENDED_INT       *data);
static DP_RMD_STATUS MapCatalogItemContentGenreDetails(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data);
static DP_RMD_STATUS MapCatalogItemContentDeliveryDetails(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data);

static DP_RMD_STATUS MapCatalogItemContentMediaListDetails(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data);

static DP_RMD_STATUS MapHelper_Media_MediaType(
                                uint8_t                        *json,
                                JSON_MEDIA_LIST_DETAILS        *json_media,
                                DP_RMD_MEDIA                   *media);

static PPSC_API_STATUS PPSCResponseListener(
                                PPSC_API_RESPONSE              *response);

static DP_RMD_STATUS setRMDFilterParameters(
                                USHORT                          num_of_filters,
                                DP_RMD_FILTER_CONFIG_PARAMS    *filter_params,
                                PPSC_API_REQUEST_HANDLE         request_handle);

static DP_RMD_STATUS SetPPSContentIdentifierList(
                                unsigned char                  *content_identifier,
                                PPSC_API_REQUEST_PARAM         *p_request_param);

static DP_RMD_STATUS asciiHexToByte(
                                uint8_t                         ascii,
                                uint8_t                        *data);

static DP_RMD_STATUS PostPPSCResponse(
                                DP_RMD_Request_Handle           mdm_request_handle,
                                DP_METADATA_EXTENDED_INT       *pps_rmd_data,
                                STATUS                          rmd_status,
                                PPSC_API_ERROR_INFO            *ppsc_error_info );

static void ConvertPPSCToRMDStatus(
                                PPSC_API_STATUS                 ppsc_status,
                                DP_RMD_STATUS                  *rmd_status);

static void ConvertPPSCErrorToRMDMError(
                            PPSC_API_ERROR_STATUS error_status,
                            DP_RMD_ERROR_ID *error_id);

static DP_RMD_STATUS MapHelper_ExtItemChannelName(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data);

static DP_RMD_STATUS MapHelper_ExtItemRecordedDuration(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                EXTENDED_CONTENT_DATA          *ext_content);

static DP_RMD_STATUS MapHelper_ExtItemRecordReasonCode(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                EXTENDED_CONTENT_DATA          *ext_content);

static DP_RMD_STATUS ConvertPPSCErrorStatusToRecordReasonCode(
                                PPSC_API_ERROR_STATUS          error_status,
                                ULONG                          *record_reason_code);

static DP_RMD_STATUS ConvertPPSCStringToUTF8(uint8_t *json,
                                                 JSON_STRING_OBJECT *ppsc_str_obj,
                                                 uint32_t max_length,
                                                 uint8_t  *string_buffer);

static MDM_MAP_CATALOG_ITEM_PROP_HDLR f_mdm_ctlg_item_map_hdlr_list[] = {
        MapCatalogItemBaseContent,
        MapCatalogItemExtendedContent,
        MapCatalogItemSubtitleLangs,
        MapCatalogItemAudioLangs,
        MapCatalogItemSubtitleHOH,
        MapCatalogItemContentDRMFlags,
        MapCatalogItemContentGenreDetails,
        MapCatalogItemContentDeliveryDetails,
        MapCatalogItemContentMediaListDetails,
        NULL
};


/*******************************************************************************
 *
 *  Function Name : AsciiToByte
 *  Description   : Converts a one byte ASCII character into a decimal byte
 *  Parameters    : ascii - one byte ASCII character to be converted to byte
 *                : data  - return pointer to converted byte
 *  Returns       : void
 *
 *****************************************************************************/
static DP_RMD_STATUS asciiHexToByte(
                                uint8_t                         ascii,
                                uint8_t                        *data)
{
    DP_RMD_STATUS rmd_status   = DP_RMD_STATUS_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);

    /* initialise data */
    *data = 0;

    /* If is a digit */
    if (((ascii >= '0') && (ascii <= '9')) == TRUE)
    {
        /* add to the top nibble */
       *data = (ascii - '0');
    }
    /* Upper case hex [A - F]*/
    else if (((ascii >= 'A') && (ascii <= 'F')) == TRUE)
    {
        *data = (ascii - 'A') + 0x0a;
    }
    /* Lower case hex [a - f]*/
    else if (((ascii >= 'a') && (ascii <= 'f')) == TRUE)
    {
        *data = (ascii - 'a') + 0x0a;
    }
    else
    {
        RMD_LOG_ERROR(("Out of range ascii char [%c]", ascii));
        rmd_status = DP_RMD_STATUS_NOT_OK;
    }

    RMD_LOG_INFO1(("ascii = [%c], byte = [%d], status = [%d]", ascii, *data,
                   rmd_status));

    return (rmd_status);
}

static SYSTEM_STATUS MapHelper_BaseContent_ContentIdentifier(
                                           uint8_t                     *json,
                                           JSON_CATALOG_ITEM_DETAILS   *catalogItem,
                                           DP_METADATA_EXTENDED_INT    *data)
{
    SYSTEM_STATUS          rmd_status = SYSTEM_STATUS_NOT_OK;
    STATUS                 cu_status = NOT_OK;
    CU_PPS_CONTENT_REF     content_ref = {NULL};
    uint8_t                content_uri[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
    uint8_t                content_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = { 0 };
    unsigned long          program_id = 0;
    uint32_t               str_len = 0U;
    SYSTEM_STATUS          l_status = SYSTEM_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if (catalogItem->uri.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        str_len = MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN;
        l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                    json,
                                                    &(catalogItem->uri),
                                                    content_uri,
                                                    &str_len);
        if (SYSTEM_STATUS_OK == l_status)
        {
            /* program_id is not required in case of search and is not generated as of now */
            content_ref.prog_id_ref = (unsigned long *)&program_id;
            content_ref.uri = (unsigned char *)&content_uri;

            cu_status = CU_CreateContentIdentifier(CU_CONTENT_SOURCE_PPS,
                                                   CU_CONTENT_TYPE_PVR,
                                                   (void *)&content_ref, content_identifier,
                                                   MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
            if (OK == cu_status)
            {
                data->base_content_data.content_identifier =
                                    (UBYTE *)DP_Malloc(sizeof(UBYTE) * (DP_RMD_MAX_IDENTIFIER_LENGTH + 1));

                if (NULL != data->base_content_data.content_identifier)
                {
                    strncpy((char *)data->base_content_data.content_identifier,
                            (char *)content_identifier, DP_RMD_MAX_IDENTIFIER_LENGTH);
                }
                else
                {
                    RMD_LOG_ERROR(("Memory allocation failed for content identifier"));
                }
                rmd_status = SYSTEM_STATUS_OK;
            }
        }
    }

    RMD_LOG_INFO1(("content_identifier = [%s], status = [%d]",
                   data->base_content_data.content_identifier, rmd_status));

    return (rmd_status);
}

static DP_RMD_STATUS MapHelper_BaseContent_Duration(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_RMD_BASE_CONTENT_DATA       *base_content)
{
    DP_RMD_STATUS               rmd_status   = DP_RMD_STATUS_OK;
    uint32_t                    dur_hours       = 0;
    uint32_t                    dur_mins        = 0;
    uint32_t                    dur_seconds     = 0;
    uint32_t                    scanned         = 0;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if (catalogItem->booking_duration.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        scanned = sscanf((char *)&json[catalogItem->booking_duration.start_index],
                         "%u:%u:%u", &(dur_hours), &(dur_mins), &(dur_seconds));

        if (scanned == 3)
        {
            base_content->duration = HHMMSS_TO_SECS(dur_hours, dur_mins, dur_seconds) * MILLISECS_PER_SEC;
            rmd_status = DP_RMD_STATUS_OK;
            RMD_LOG_INFO1(("booking_duration = [%d]", base_content->duration));
        }
        else
        {
            rmd_status = DP_RMD_STATUS_NOT_OK;
            RMD_LOG_ERROR(("booking_duration failed"));
        }
    }

    RMD_LOG_FN_EXIT(rmd_status);
    return (rmd_status);
}

static DP_RMD_STATUS MapHelper_ExtItemRecordedDuration(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                EXTENDED_CONTENT_DATA          *ext_content)
{
    DP_RMD_STATUS               rmd_status   = DP_RMD_STATUS_OK;
    uint32_t                    dur_hours       = 0;
    uint32_t                    dur_mins        = 0;
    uint32_t                    dur_seconds     = 0;
    uint32_t                    scanned         = 0;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if (catalogItem->duration.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        scanned = sscanf((char *)&json[catalogItem->duration.start_index],
                         "%u:%u:%u", &(dur_hours), &(dur_mins), &(dur_seconds));

        if (scanned == 3)
        {
            ext_content->record_duration = HHMMSS_TO_SECS(dur_hours, dur_mins, dur_seconds) * MILLISECS_PER_SEC;
            rmd_status = DP_RMD_STATUS_OK;
            RMD_LOG_INFO1(("record_duration = [%d]", ext_content->record_duration));
        }
        else
        {
            rmd_status = DP_RMD_STATUS_NOT_OK;
            RMD_LOG_ERROR(("record_duration failed"));
        }
    }

    RMD_LOG_FN_EXIT(rmd_status);
    return (rmd_status);
}

static DP_RMD_STATUS MapHelper_ExtItemChannelName(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data)
{
    DP_RMD_STATUS   rmd_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    rmd_status = ConvertPPSCStringToUTF8(json,
                                         &(catalogItem->channel.name),
                                         DP_RMD_CHANNEL_NAME,
                                         data->extended_content_data.channel_name);

     RMD_LOG_FN_EXIT(rmd_status);
    return rmd_status;
}

static DP_RMD_STATUS MapHelper_ExtItemRecordReasonCode(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                EXTENDED_CONTENT_DATA       *data)
{
    DP_RMD_STATUS   rmd_status = DP_RMD_STATUS_NOT_OK;
    uint8_t http_error_code[PPSC_API_MAX_HTTP_ERROR_CODE_LEN + 1] = {0};
    uint32_t error_code_len = 0;
    PPSC_API_ERROR_STATUS error_status = PPSC_API_ERROR_STATUS_UNDEF;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if (catalogItem->error_code.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        error_code_len = PPSC_API_MAX_HTTP_ERROR_CODE_LEN;
        if (SYSTEM_STATUS_OK == JSON_PARSER_UTIL_API_CopyEscapedString(
                                                    json,
                                                    &(catalogItem->error_code),
                                                    http_error_code,
                                                    &error_code_len))
        {
            RMD_LOG_INFO1(("HTTP Error Code = [%s]", http_error_code));

                if(PPSC_API_STATUS_OK ==
                        PPSC_API_ConvertHttpErrorCodeToPPSCErrorStatus(http_error_code, &error_status))
                {
                    rmd_status = ConvertPPSCErrorStatusToRecordReasonCode(
                                                error_status, &data->record_reason_code);
                }
            }
        }

    RMD_LOG_FN_EXIT(rmd_status);
    return rmd_status;
}

static DP_RMD_STATUS ConvertPPSCErrorStatusToRecordReasonCode(
                                            PPSC_API_ERROR_STATUS error_status,
                                            ULONG *record_reason_code)
{
    switch(error_status)
    {
        case PPSC_API_ERROR_STATUS_INTERNAL_ERROR:
            *record_reason_code = E_XREC_ERR_IP_HTTP_INTERNAL_ERROR;
            break;
        case PPSC_API_ERROR_STATUS_INTERNAL_SERVER_ERROR :
            *record_reason_code = E_XREC_ERR_IP_SERVER_ERROR;
            break;
        case PPSC_API_ERROR_STATUS_BAD_REQUEST :
            *record_reason_code = E_XREC_ERR_IP_HTTP_BAD_REQUEST;
            break;
        case PPSC_API_ERROR_STATUS_DISK_SPACE_CONFLICT_DETECTED:
            *record_reason_code = E_XREC_ERR_REASON_NO_DISK;
            break;
        case PPSC_API_ERROR_STATUS_TUNER_CONFLICT_DETECTED:
            *record_reason_code = E_XREC_ERR_REASON_TUNER_NOT_RELEASED;
            break;
        case PPSC_API_ERROR_STATUS_PVR_CONFLICTS:
            *record_reason_code = E_XREC_WARN_REASON_CONFLICT;
            break;
        default :
            *record_reason_code = E_XREC_ERR_REASON_UNKNOWN;
            break;
    }

    return DP_RMD_STATUS_OK;
}

static DP_RMD_STATUS ConvertPPSCStringToUTF8(uint8_t *json,
                                                 JSON_STRING_OBJECT *ppsc_str_obj,
                                                 uint32_t max_length,
                                                 uint8_t  *string_buffer)
{
    DP_RMD_STATUS       rmd_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS       l_status = SYSTEM_STATUS_NOT_OK;
    uint32_t            length = 0;
    uint32_t            encode_length = 1U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if (ppsc_str_obj->length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        length = MIN(max_length, (ppsc_str_obj->length + 1 + encode_length));

        RMD_LOG_INFO1(("length = %d = MIN(%d, %d)", length,
                       max_length,
                       ppsc_str_obj->length));
        length = length - encode_length;
        /* Append Language Code */
        *string_buffer = DP_UTF8_PREFIX;
        l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                    json,
                                                    ppsc_str_obj,
                                                    (string_buffer + encode_length),
                                                    &length);

        if (SYSTEM_STATUS_OK == l_status)
        {
            RMD_LOG_INFO1(("String = [%s]",
                           (*string_buffer) + encode_length));
            rmd_status = DP_RMD_STATUS_OK;
        }
    }

    RMD_LOG_FN_EXIT(rmd_status);
    return rmd_status;
}

static DP_RMD_STATUS MapHelper_Media_MediaType(
                                uint8_t                        *json,
                                JSON_MEDIA_LIST_DETAILS        *json_media,
                                DP_RMD_MEDIA                   *media)
{
    DP_RMD_STATUS               rmd_status      = DP_RMD_STATUS_OK;
    uint32_t                    l_index         = 0;
    bool                        found           = false;

    /* Mapping done alligned with cmdc mapping */
    const RMD_MDA_PPSC_MEDIA_TYPE_MAP_t map[]       = {
                                                        {MEDIA_TYPE_POSTER,         DP_RMD_MEDIA_TYPE_POSTER},
                                                        {MEDIA_TYPE_TRAILER,        DP_RMD_MEDIA_TYPE_TRAILER},
                                                        {MEDIA_TYPE_BOX_COVER,      DP_RMD_MEDIA_TYPE_BOX_COVER},
                                                        {MEDIA_TYPE_THUMBNAIL,      DP_RMD_MEDIA_TYPE_THUMBNAIL},
                                                        {MEDIA_TYPE_BARKER_CHANNEL, DP_RMD_MEDIA_TYPE_BARKER_CHANNEL},
                                                        {MEDIA_TYPE_HELP_VIDEO,     DP_RMD_MEDIA_TYPE_HELP_VIDEO},
                                                        {MEDIA_TYPE_THEATRE,        DP_RMD_MEDIA_TYPE_THEATRE}
                                                       };

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if (json_media->media_type.length <= JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        media->media_type = DP_RMD_MEDIA_TYPE_UNDEF;
        RMD_LOG_INFO1(("Media Type field unavailable"));
    }
    else
    {
        for (l_index = 0; l_index < NELEMENTS(map); l_index++)
        {
            if (STRNCMP(map[l_index].mediatype_str,
                        (char *)&json[json_media->media_type.start_index],
                         json_media->media_type.length))
            {
                media->media_type = map[l_index].media_type;
                found = true;
                break;
            }
        }
        if (found == false)
        {
            rmd_status = DP_RMD_STATUS_NOT_OK;
        }
    }
    RMD_LOG_INFO1(("media tye = [%d], status = [%d]",media->media_type, rmd_status));

    return (rmd_status);
}

static DP_RMD_STATUS MapHelper_BaseContent_Source(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_RMD_BASE_CONTENT_DATA       *base_content)
{
    DP_RMD_STATUS               rmd_status   = DP_RMD_STATUS_OK;
    uint32_t                    l_index         = 0;
    bool                        found           = false;

    const RMD_MDA_PPSC_SOURCE_MAP_t map[]       = {
                                {"ltv",     DP_RMD_CONTENT_SOURCE_TYPE_LTV},
                                {"group",   DP_RMD_CONTENT_SOURCE_TYPE_GROUP},
                                {"widget",  DP_RMD_CONTENT_SOURCE_TYPE_WIDGET},
                                {"vod",     DP_RMD_CONTENT_SOURCE_TYPE_VOD},
                                {"pvr",     DP_RMD_CONTENT_SOURCE_TYPE_PVR}
                                                   };

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    /* invalid source field length */
    if (catalogItem->content.source.length <= JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        /* source field is not available in content, but there is no parsing error */
        base_content->content_source = DP_RMD_CONTENT_SOURCE_TYPE_UNDEF;
        RMD_LOG_INFO1(("Source field unavailable"));
    }
    else
    {
        for (l_index = 0; l_index < NELEMENTS(map); l_index++)
        {
            if (STRNCMP(map[l_index].source_str,
                        (char *)&json[catalogItem->content.source.start_index],
                        catalogItem->content.source.length))
            {
                base_content->content_source = map[l_index].source;
                found = true;
                break;
            }
        }

        if (found == false)
        {
            /* source field is available, but parsing error */
            rmd_status = DP_RMD_STATUS_NOT_OK;
        }
    }

    RMD_LOG_INFO1(("content_source = [%d], status = [%d]",
                   base_content->content_source, rmd_status));

    return (rmd_status);
}

static DP_RMD_STATUS MapHelper_BaseContent_ParentalRating(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_RMD_BASE_CONTENT_DATA       *base_content)
{
    DP_RMD_STATUS               rmd_status   = DP_RMD_STATUS_OK;
    uint32_t                    l_index      = 0;
    bool                        found        = false;
    DP_RMD_PARENTAL_RATING_INFO *pr_info     = &base_content->parental_rating_info;
    const RMD_MDA_PARENTAL_RATING_SCHEME_MAP_t map[] =   {
                                {"dvb",         DP_RMD_PARENTAL_RATING_SCHEME_DVB},
                                {"mpaa",        DP_RMD_PARENTAL_RATING_SCHEME_MPAA},
                                {"ustv",        DP_RMD_PARENTAL_RATING_SCHEME_USTV},
                                {"ofrb",        DP_RMD_PARENTAL_RATING_SCHEME_OFRB},
                                {"cstv",        DP_RMD_PARENTAL_RATING_SCHEME_CSTV},
                                {"fctv",        DP_RMD_PARENTAL_RATING_SCHEME_FCTV},
                                {"rqc",         DP_RMD_PARENTAL_RATING_SCHEME_RQC},
                                {"custom",      DP_RMD_PARENTAL_RATING_SCHEME_CUSTOM},
                                {"xsi",         DP_RMD_PARENTAL_RATING_SCHEME_XSI},
                                {"ccnr",        DP_RMD_PARENTAL_RATING_SCHEME_CCNR}
                                                        };

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    /* Check parental rating scheme field length */
    if (catalogItem->content.parental_details.scheme.length <=
                                                JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        /* parental rating scheme field is not available in content,
           but there is no parsing error */
        pr_info->parental_rating_scheme = DP_RMD_PARENTAL_RATING_SCHEME_UNDEF;
        RMD_LOG_INFO1(("Parental rating scheme field unavailable"));
    }
    else
    {
        for (l_index = 0; l_index < NELEMENTS(map); l_index++)
        {
            if (STRNCMP(map[l_index].parental_scheme_str,
                        (char *)&json[catalogItem->content.parental_details.scheme.start_index],
                        catalogItem->content.parental_details.scheme.length))
            {
                pr_info->parental_rating_scheme = map[l_index].parental_scheme;
                pr_info->parental_rating =
                        PPSC_CTLGITEM_GET_INT(catalogItem->content.parental_details.rating);
                found = true;
                break;
            }
        }

        if (found == false)
        {
            /* parental rating scheme field is available, but parsing error */
            rmd_status = DP_RMD_STATUS_NOT_OK;
        }
    }

    RMD_LOG_INFO1(("status  = [%d], parental_rating_scheme = [%d], parental_rating = [%d]",
                   rmd_status, pr_info->parental_rating_scheme,
                   pr_info->parental_rating));

    return (rmd_status);
}

static DP_RMD_STATUS MapHelper_BaseContent_AudioType(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_RMD_BASE_CONTENT_DATA       *base_content)
{
    DP_RMD_STATUS               rmd_status   = DP_RMD_STATUS_OK;
    uint32_t                    l_index      = 0;
    bool                        found        = false;

    const RMD_MDA_PPSC_AUDIO_TYPE_MAP_t map[] =   {
                                {"no sound",           DP_RMD_AUDIO_TYPE_NO_SOUND},
                                {"mono",               DP_RMD_AUDIO_TYPE_MONO},
                                {"stereo",             DP_RMD_AUDIO_TYPE_STEREO},
                                {"surround",           DP_RMD_AUDIO_TYPE_SURROUND},
                                {"dolby digital",      DP_RMD_AUDIO_TYPE_DOLBY_DIGITAL},
                                {"dolby prologic",     DP_RMD_AUDIO_TYPE_DOLBY_PROLOGIC},
                                {"movie theatre",      DP_RMD_AUDIO_TYPE_MOVIE_THEATRE},
                                {"dolby digital plus", DP_RMD_AUDIO_TYPE_DOLBY_DIGITAL_PLUS},
                                                   };

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    /* Check audioType field length */
    if (catalogItem->content.audio_type.length <= JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        /* parental rating scheme field is not available in json response */
        base_content->audio_type = DP_RMD_AUDIO_TYPE_UNDEF;
        RMD_LOG_INFO1(("audioType field unavailable"));
    }
    else
    {
        for (l_index = 0; l_index < NELEMENTS(map); l_index++)
        {
            if (STRNCMP(map[l_index].audio_type_str,
                        (char *)&json[catalogItem->content.audio_type.start_index],
                        catalogItem->content.audio_type.length))
            {
                base_content->audio_type = map[l_index].audio_type;
                found = true;
                break;
            }
        }

        if (found == false)
        {
            /* audioType field is available, but mapping error */
            rmd_status = DP_RMD_STATUS_NOT_OK;
        }
    }

    RMD_LOG_INFO1(("status  = [%d], audio_type = [%d]", rmd_status,
                   base_content->audio_type));

    return (rmd_status);
}

static DP_RMD_STATUS MapHelper_BaseContent_VideoFormat(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_RMD_BASE_CONTENT_DATA       *base_content)
{
    DP_RMD_STATUS           rmd_status   = DP_RMD_STATUS_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    do
    {
        /* Check videoFormat field length */
        if (catalogItem->content.video_format.length <= JSON_CTLGITEM_INVALID_STRING_LENGTH)
        {
            /* videoFormat field is not available in json response */
            RMD_LOG_INFO1(("videoFormat field unavailable"));
            base_content->video_format = DP_RMD_CONTENT_VIDEO_FORMAT_UNDEF;
            break;
        }

        if(STRNCMP("sd", (char *)&json[catalogItem->content.video_format.start_index],
                   catalogItem->content.video_format.length))
        {
            base_content->video_format = DP_RMD_CONTENT_VIDEO_FORMAT_SD;
        }
        else if(STRNCMP("hd", (char *)&json[catalogItem->content.video_format.start_index],
                   catalogItem->content.video_format.length))
        {
            base_content->video_format = DP_RMD_CONTENT_VIDEO_FORMAT_HD;
        }
        else if(STRNCMP("3d", (char *)&json[catalogItem->content.video_format.start_index],
                   catalogItem->content.video_format.length))
        {
            base_content->video_format = DP_RMD_CONTENT_VIDEO_FORMAT_HD;
        }
        else if(STRNCMP("4k", (char *)&json[catalogItem->content.video_format.start_index],
                   catalogItem->content.video_format.length))
        {
            base_content->video_format = DP_RMD_CONTENT_VIDEO_FORMAT_UHD_4K;
        }
        else if(STRNCMP("HDR10", (char *)&json[catalogItem->content.video_format.start_index],
                   catalogItem->content.video_format.length))
        {
            base_content->video_format = DP_RMD_CONTENT_VIDEO_FORMAT_UHD_HDR10;
        }
        else if(STRNCMP("HDR10+", (char *)&json[catalogItem->content.video_format.start_index],
                   catalogItem->content.video_format.length))
        {
            base_content->video_format = DP_RMD_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS;
        }
        else if(STRNCMP("HLG", (char *)&json[catalogItem->content.video_format.start_index],
                   catalogItem->content.video_format.length))
        {
            base_content->video_format = DP_RMD_CONTENT_VIDEO_FORMAT_UHD_HLG;
        }
        else
        {
            /* videoFormat field is available, but mapping error */
            rmd_status = DP_RMD_STATUS_NOT_OK;
        }
    } while (false);

    RMD_LOG_INFO1(("status = [%d], video_format = [%d]", rmd_status,
                   base_content->video_format));

    return (rmd_status);
}

static DP_RMD_STATUS MapHelper_BaseContent_ContentType(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_RMD_BASE_CONTENT_DATA       *base_content)
{
    DP_RMD_STATUS           rmd_status   = DP_RMD_STATUS_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    do {
        /* Check content "type" field length */
        if (catalogItem->content.type.length <= JSON_CTLGITEM_INVALID_STRING_LENGTH)
        {
            /* content "type" field is not available in json response */
            base_content->content_type = DP_RMD_CONTENT_TYPE_UNDEF;
            RMD_LOG_INFO1(("contentType field unavailable"));
            break;
        }

        if (STRNCMP("instance",
                    (char *)&json[catalogItem->content.type.start_index],
                    catalogItem->content.type.length))
        {
            base_content->content_type = DP_RMD_CONTENT_TYPE_INSTANCE;
        }
        else if (STRNCMP("group",
                         (char *)&json[catalogItem->content.type.start_index],
                         catalogItem->content.type.length))
        {
            base_content->content_type = DP_RMD_CONTENT_TYPE_GROUP;
        }
        else if (STRNCMP("collapsedInstance",
                         (char *)&json[catalogItem->content.type.start_index],
                         catalogItem->content.type.length))
        {
            base_content->content_type = DP_RMD_CONTENT_TYPE_GROUP;
        }
        else
        {
            RMD_LOG_ERROR(("Failed to map contentType"));
            rmd_status = DP_RMD_STATUS_NOT_OK;
        }
    } while (false);

    RMD_LOG_INFO1(("content_type = [%d], status = [%d]",
                   base_content->content_type, rmd_status));

    return (rmd_status);
}

static DP_RMD_STATUS MapHelper_BaseContent_UserNibbles(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_RMD_BASE_CONTENT_DATA       *base_content)
{
    DP_RMD_STATUS               rmd_status   = DP_RMD_STATUS_OK;
    uint32_t                    l_indx          = 0;
    uint8_t                     l_byte          = 0;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    /* Check userNibble field length */
    if (catalogItem->content.user_nibbles.length <= JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        /* userNibble field is not available in json response */
        RMD_LOG_INFO1(("userNibble field unavailable"));
    }
    else
    {
        for (l_indx = 0; (l_indx < catalogItem->content.user_nibbles.length) &&
                            (l_indx < DP_RMD_USER_NIBBLE);
             l_indx++)
        {
            rmd_status =
                asciiHexToByte(json[catalogItem->content.user_nibbles.start_index + l_indx],
                               &l_byte);

            if (DP_RMD_STATUS_OK != rmd_status)
            {
                RMD_LOG_ERROR(("user_nibbles conversion Failed!"));
                break;
            }

            base_content->user_nibbles[l_indx] = l_byte;

            RMD_LOG_INFO1(("user_nibbles[%d] = [%d]", l_indx,
                           base_content->user_nibbles[l_indx]));
        }
    }

    return (rmd_status);
}

static DP_RMD_STATUS MapHelper_BaseContent_AspectRatio(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_RMD_BASE_CONTENT_DATA       *base_content)
{
    DP_RMD_STATUS           rmd_status   = DP_RMD_STATUS_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    /* Check aspectRatio field length */
    if (catalogItem->content.aspect_ratio.length <= JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        /* aspectRatio field is not available in json response */
        base_content->aspect_ratio = DP_RMD_ASPECT_RATIO_UNDEF;
        RMD_LOG_INFO1(("aspectRatio field unavailable"));
    }
    else
    {
        if(STRNCMP("4:3", (char *)&json[catalogItem->content.aspect_ratio.start_index],
                   catalogItem->content.aspect_ratio.length))
        {
            base_content->aspect_ratio = DP_RMD_ASPECT_RATIO_4_3;
        }
        else if(STRNCMP("16:9", (char *)&json[catalogItem->content.aspect_ratio.start_index],
                catalogItem->content.aspect_ratio.length))
        {
            base_content->aspect_ratio = DP_RMD_ASPECT_RATIO_16_9;
        }
        else
        {
            /* aspectRatio field is available, but mapping error */
            rmd_status = DP_RMD_STATUS_NOT_OK;
        }
    }

    RMD_LOG_INFO1(("status = [%d], aspect_ratio = [%d]", rmd_status,
                   base_content->aspect_ratio));

    return (rmd_status);
}

static DP_RMD_STATUS MapCatalogItemExtendedContent(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data)
{
    DP_RMD_STATUS               rmd_status      = DP_RMD_STATUS_OK;
    EXTENDED_CONTENT_DATA       *ext_content    = &data->extended_content_data;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    do
    {
        /* content_type */
        rmd_status =
            MapHelper_ExtItemRecordedDuration(json, catalogItem, ext_content);

        BREAK_ON_ERROR(rmd_status);

        rmd_status =
            MapCatalogItemShortSynopsis(json, catalogItem, data);

        BREAK_ON_ERROR(rmd_status);

        rmd_status =
            MapCatalogItemLongSynopsis(json, catalogItem, data);

        BREAK_ON_ERROR(rmd_status);

        /* Channel Name */
        rmd_status =
            MapHelper_ExtItemChannelName(json, catalogItem, data);

        BREAK_ON_ERROR(rmd_status);

        /* Record reason code */
        rmd_status =
            MapHelper_ExtItemRecordReasonCode(json, catalogItem, ext_content);

        BREAK_ON_ERROR(rmd_status);

    }while(false);

    RMD_LOG_FN_EXIT(rmd_status);
    return DP_RMD_STATUS_OK;
}

static DP_RMD_STATUS MapCatalogItemBaseContent(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data)
{
    DP_RMD_STATUS               rmd_status      = DP_RMD_STATUS_OK;
    DP_RMD_BASE_CONTENT_DATA   *base_content    = &data->base_content_data;
    uint32_t                    year = 0;
    uint32_t                    month = 0;
    uint32_t                    day = 0;
    uint32_t                    hour = 0;
    uint32_t                    minute = 0;
    uint32_t                    second = 0;
    SYSTEMTIME_CLOCK_CALENDAR   clock_calendar = {0};

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    do
    {
        /* content_type */
        rmd_status =
            MapHelper_BaseContent_ContentType(json, catalogItem, base_content);

        BREAK_ON_ERROR(rmd_status);

        /* source */
        rmd_status =
            MapHelper_BaseContent_Source(json, catalogItem, base_content);

        BREAK_ON_ERROR(rmd_status);

        /* parentalRating */
        rmd_status =
            MapHelper_BaseContent_ParentalRating(json, catalogItem, base_content);

        BREAK_ON_ERROR(rmd_status);

        /* eventId */
        base_content->event_id =
            PPSC_CTLGITEM_GET_INT(catalogItem->content.event_id);

        RMD_LOG_INFO1(("eventId = [%d]", base_content->event_id));


        /* title */
        base_content->title = (UBYTE *)
                DP_Malloc(sizeof(UBYTE) * (DP_RMD_MAX_EVENT_NAME_LENGTH + 1));

        if (NULL != base_content->title)
        {
            rmd_status = ConvertPPSCStringToUTF8(json,
                                                 &(catalogItem->content.title),
                                                 DP_RMD_MAX_EVENT_NAME_LENGTH,
                                                 base_content->title);
        }
        else
        {
            RMD_LOG_ERROR((" Memory allocation failed for title field"));
        }

        /* user_nibbles */
        rmd_status =
            MapHelper_BaseContent_UserNibbles(json, catalogItem, base_content);

        BREAK_ON_ERROR(rmd_status);

        /* audioType */
        rmd_status =
            MapHelper_BaseContent_AudioType(json, catalogItem, base_content);

        BREAK_ON_ERROR(rmd_status);

        /* aspect_ratio */
        rmd_status =
            MapHelper_BaseContent_AspectRatio(json, catalogItem, base_content);

        BREAK_ON_ERROR(rmd_status);

        /* videoFormat */
        rmd_status =
            MapHelper_BaseContent_VideoFormat(json, catalogItem, base_content);

        BREAK_ON_ERROR(rmd_status);

        /* duration */
        rmd_status =
            MapHelper_BaseContent_Duration(json, catalogItem, base_content);

        BREAK_ON_ERROR(rmd_status);

        /* productionYear */
        base_content->production_year =
                            PPSC_CTLGITEM_GET_INT(catalogItem->content.production_year);

        RMD_LOG_INFO1(("production_year = [%d]", base_content->production_year));

        /* starRating */
        base_content->star_rating =
                            PPSC_CTLGITEM_GET_INT(catalogItem->content.star_rating);

        RMD_LOG_INFO1(("production_year = [%d]", base_content->production_year));

        /* content_identifier */
        rmd_status =
            MapHelper_BaseContent_ContentIdentifier(json, catalogItem, data);

        BREAK_ON_ERROR(rmd_status);

        /* catchupAvailable */
        base_content->is_catchup =
                            PPSC_CTLGITEM_GET_BOOL(catalogItem->content.catch_up);

        RMD_LOG_INFO1(("catchupAvailable = [%d]", base_content->is_catchup));

        /* adult */
        base_content->is_adult_content =
                            PPSC_CTLGITEM_GET_BOOL(catalogItem->content.adult);

        RMD_LOG_INFO1(("is_adult = [%d]", base_content->is_adult_content));


        if (catalogItem->start_time.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
        {
            if (6 == sscanf((char *)&json[catalogItem->start_time.start_index], (char *)JSON_CTLGITEM_PPSC_TIME_SCAN_STRING,
                            (unsigned int *)&year,
                            (unsigned int *)&month,
                            (unsigned int *)&day,
                            (unsigned int *)&hour,
                            (unsigned int *)&minute,
                            (unsigned int *)&second))
            {
                clock_calendar.year = year;
                clock_calendar.month = month;
                clock_calendar.day = day;
                clock_calendar.hour = hour;
                clock_calendar.minute = minute;
                clock_calendar.second = second;

                /* Not mandatory to check status */
                SYSTEMTIME_ConvertClockCalendarToTimeDate(
                    &clock_calendar,
                    (SYSTEMTIME_TIMEDATE *)&base_content->broadcast_date_time);
            }

            RMD_LOG_INFO1(("broadcast_date_time = [%d]", base_content->broadcast_date_time));
        }

        /* A few basecontent properties are not mapped as compared to CMDC agent */
        /* they will be taken care in future on need basis, below is the list    */
        /* seasonNumber */
        /* episodeNumber */
        /* numOfMembers */
        /* seriesId */
        /* endAvailability */
        /* episodeTitle */
        /* groupType */
    } while (false);

    RMD_LOG_FN_EXIT(rmd_status);
    return DP_RMD_STATUS_OK;
}

static DP_RMD_STATUS MapCatalogItemShortSynopsis(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data)
{
    DP_RMD_STATUS   rmd_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    rmd_status = ConvertPPSCStringToUTF8(json,
                                         &(catalogItem->content.synopsis),
                                         DP_RMD_MAX_EVENT_SYNOPSIS,
                                         data->extended_content_data.short_synopsis);

    RMD_LOG_FN_EXIT(rmd_status);
    return rmd_status;
}

static DP_RMD_STATUS MapCatalogItemLongSynopsis(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data)
{
    DP_RMD_STATUS       rmd_ret_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    /* Check longSynopsis field length */
    if (catalogItem->content.long_synopsis.length <= JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        /* longSynopsis field is not available in json response */
        RMD_LOG_INFO1(("longSynopsis field unavailable"));
        rmd_ret_status = DP_RMD_STATUS_OK;
    }
    else
    {
        rmd_ret_status = ConvertPPSCStringToUTF8(json,
                                                &(catalogItem->content.long_synopsis),
                                                DP_RMD_MAX_LONG_SYNOPSIS,
                                                data->extended_content_data.long_synopsis);
    }

    RMD_LOG_FN_EXIT(rmd_ret_status);
    return rmd_ret_status;
}

static DP_RMD_STATUS MapCatalogItemAudioLangs(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data)
{
    uint8_t         num_of_langs = 0;
    uint8_t         loop_index = 0;
    uint8_t         length = 0;
    uint32_t        str_len = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if (catalogItem->content.num_audio_langs > JSON_CTLGITEM_INVALID_ARRAY_LENGTH)
    {
        num_of_langs = MIN(DP_RMD_MAX_AUDIO_LANGUAGE,
                           catalogItem->content.num_audio_langs);

        RMD_LOG_INFO1(("num_of_langs = %d = MIN(%d, %d)", num_of_langs, DP_RMD_MAX_AUDIO_LANGUAGE,
                       catalogItem->content.num_audio_langs));

        for (loop_index = 0; loop_index < num_of_langs; loop_index++)
        {
            if (catalogItem->content.audio_languages[loop_index].length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
            {
                length = MIN(DP_RMD_MAX_LENGTH_OF_AUDIO_LANG,
                             catalogItem->content.audio_languages[loop_index].length + 1);

                RMD_LOG_INFO1(("length = %d = MIN(%d, %d)", length, DP_RMD_MAX_LENGTH_OF_AUDIO_LANG,
                               catalogItem->content.audio_languages[loop_index].length));
                str_len = length;
                (void)JSON_PARSER_UTIL_API_CopyEscapedString(
                                                            json,
                                                            &(catalogItem->content.audio_languages[loop_index]),
                                                            (uint8_t *)(&(data->audio_lang.audio_lang_list[loop_index])),
                                                            &str_len);

                RMD_LOG_INFO1(("audio lang [%d] = [%s]", loop_index,
                               &(data->audio_lang.audio_lang_list[loop_index])));
            }
        }
    }

    RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
    return DP_RMD_STATUS_OK;
}

static DP_RMD_STATUS MapCatalogItemSubtitleHOH(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data)
{
    RMD_DECLARE_FUNCTION(__FUNCTION__);

    if (JPU_API_BOOLEAN_TRUE == catalogItem->content.subtitles_HOH)
    {
        data->is_subtHOH_avail = true;
    }
    else
    {
        data->is_subtHOH_avail = false;
    }

    RMD_LOG_INFO1(("is_subtHOH_avail = [%d]", data->is_subtHOH_avail));

    return DP_RMD_STATUS_OK;
}

static DP_RMD_STATUS MapCatalogItemSubtitleLangs(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data)
{
    uint8_t         num_of_langs = 0;
    uint8_t         loop_index = 0;
    uint8_t         length = 0;
    uint32_t        str_len = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if (catalogItem->content.num_subtitle_langs > JSON_CTLGITEM_INVALID_ARRAY_LENGTH)
    {
        MEMSET_TO_ZERO(data->subtitle_lang.subtitle_lang_list,
            (DP_RMD_MAX_SUBTITLE_LANGUAGE * DP_RMD_MAX_LENGTH_OF_SUBTITLE_LANG));

        num_of_langs = MIN(DP_RMD_MAX_SUBTITLE_LANGUAGE,
                     catalogItem->content.num_subtitle_langs);

        RMD_LOG_INFO1(("num_of_langs = %d = MIN(%d, %d)", num_of_langs, DP_RMD_MAX_SUBTITLE_LANGUAGE,
                       catalogItem->content.num_subtitle_langs));

        for (loop_index = 0; loop_index < num_of_langs; loop_index++)
        {
            if (catalogItem->content.subtitle_languages[loop_index].length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
            {
                length = MIN(DP_RMD_MAX_LENGTH_OF_SUBTITLE_LANG,
                         catalogItem->content.subtitle_languages[loop_index].length + 1);

                RMD_LOG_INFO1(("length = %d = MIN(%d, %d)", length, DP_RMD_MAX_LENGTH_OF_SUBTITLE_LANG,
                               catalogItem->content.subtitle_languages[loop_index].length));
                str_len = length;
                (void)JSON_PARSER_UTIL_API_CopyEscapedString(
                                                            json,
                                                            &(catalogItem->content.subtitle_languages[loop_index]),
                                                            (uint8_t *)(&(data->subtitle_lang.subtitle_lang_list[loop_index])),
                                                            &str_len);

                RMD_LOG_INFO1(("subtitle lang [%d] = [%s]",loop_index,
                               &(data->subtitle_lang.subtitle_lang_list[loop_index])));
            }
        }
    }

    RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
    return DP_RMD_STATUS_OK;
}

static DP_RMD_STATUS MapCatalogItemContentDRMFlags(
                                uint8_t  *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data)
{
    DP_RMD_CONTENT_DRM_FLAGS   *drm_flags   = &data->content_drm_flags;
    JSON_DRM_DETAILS           *ci_drm      = &catalogItem->content.drm;    /* catalogItem drm */
    uint8_t                    length      = 0;
    uint32_t                   str_len = 0U;
    SYSTEM_STATUS              l_status = SYSTEM_STATUS_OK;
    DP_RMD_STATUS               rmd_ret_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    memset(drm_flags, 0x00, sizeof(DP_RMD_CONTENT_DRM_FLAGS));

    drm_flags->is_ippv         = PPSC_CTLGITEM_GET_BOOL(ci_drm->is_ippv);
    drm_flags->is_oppv         = PPSC_CTLGITEM_GET_BOOL(ci_drm->is_oppv);
    drm_flags->is_drmFree      = PPSC_CTLGITEM_GET_BOOL(ci_drm->is_drmFree);
    drm_flags->isISU           = PPSC_CTLGITEM_GET_BOOL(ci_drm->isISU);
    drm_flags->is_subscription = PPSC_CTLGITEM_GET_BOOL(ci_drm->is_subscription);
    drm_flags->rental_duration = (ULONG)(ci_drm->rental_duration);
    drm_flags->price           = (ULONG)(ci_drm->price);
    drm_flags->last_offer_enddatetime =
                                 (ULONG)(ci_drm->last_offer_enddatetime);

    if (ci_drm->currency_symbol.length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        length = MIN(DP_RMD_CURRENCY_SYMBOL_SIZE, ci_drm->currency_symbol.length + 1);

        RMD_LOG_INFO1(("currency_symbol length is %d = MIN(%d, %d)", length,
                       DP_RMD_CURRENCY_SYMBOL_SIZE, ci_drm->currency_symbol.length));
        str_len = length;
        l_status = JSON_PARSER_UTIL_API_CopyEscapedString(
                                                    json,
                                                    &(ci_drm->currency_symbol),
                                                    drm_flags->currency_symbol,
                                                    &str_len);
        if (SYSTEM_STATUS_OK == l_status)
        {
            RMD_LOG_INFO1(("currency symbol [%s]", drm_flags->currency_symbol));
            rmd_ret_status = DP_RMD_STATUS_OK;
        }
    }

    RMD_LOG_FN_EXIT(rmd_ret_status);
    return (rmd_ret_status);
}

static DP_RMD_STATUS MapCatalogItemContentGenreDetails(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data)
{
    DP_RMD_STATUS               rmd_status      = DP_RMD_STATUS_OK;
    DP_RMD_CONTENT_GENRE_DETAILS *content_genre = &data->content_genre;
    uint32_t                    scanned         = 0;
    uint32_t                    main_genre      = 0U;
    uint32_t                    sub_genre       = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if (catalogItem->content.genres[0].length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
    {
        scanned = sscanf((char *)&json[catalogItem->content.genres[0].start_index],
                         "%X~%X", &main_genre, &sub_genre);

        do
        {
            if (2U != scanned)
            {
                RMD_LOG_ERROR(("Genre scanning Failed!"));
                break;
            }

            content_genre->genre = main_genre;
            content_genre->sub_genre = sub_genre;

            rmd_status = DP_RMD_STATUS_OK;
        } while (false);
    }

    RMD_LOG_FN_EXIT(rmd_status);
    return (rmd_status);
}

static DP_RMD_STATUS MapCatalogItemContentMediaListDetails(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data)
{
    DP_RMD_STATUS                  rmd_status         = DP_RMD_STATUS_NOT_OK;
    DP_RMD_MEDIA_LIST             *content_media_list = &data->credit_media_list;
    USHORT                         num_media_list     = catalogItem->content.num_media_list;
    USHORT                         uri_length         = 0;
    USHORT                         mime_length        = 0;
    USHORT                         index              = 0;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if (num_media_list > 0)
    {
        content_media_list->num_of_media = num_media_list;

        for(;index < num_media_list; index++)
        {
            uri_length  = catalogItem->content.media_list[index].uri.length;

            if(uri_length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
            {
                content_media_list->media_list[index].uri = (UBYTE*)DP_Malloc(uri_length);

                if (NULL != content_media_list->media_list[index].uri)
                {
                    MEMORY_COPY(content_media_list->media_list[index].uri,&json[catalogItem->content.media_list[index].uri.start_index],uri_length);
                    RMD_LOG_INFO1(("content play uri = [%s]", content_media_list->media_list[index].uri));
                    rmd_status = DP_RMD_STATUS_OK;
                }
                else
                {
                    RMD_LOG_ERROR(("content play uri is NULL"));
                }
            }


            mime_length  = catalogItem->content.media_list[index].mime_type.length;

            if(mime_length > JSON_CTLGITEM_INVALID_STRING_LENGTH)
            {
                content_media_list->media_list[index].mime_type = (UBYTE*)DP_Malloc(mime_length);

                if (NULL != content_media_list->media_list[index].mime_type)
                {
                    MEMORY_COPY(content_media_list->media_list[index].mime_type,&json[catalogItem->content.media_list[index].mime_type.start_index],mime_length);
                    RMD_LOG_INFO1(("content play mine type = [%s]", content_media_list->media_list[index].mime_type));
                    rmd_status = DP_RMD_STATUS_OK;
                }
                else
                {
                    RMD_LOG_ERROR(("Content play mime type is NULL"));
                }
             }

             MapHelper_Media_MediaType(json,&(catalogItem->content.media_list[index]),&(content_media_list->media_list[index]));
        }
    }

    RMD_LOG_FN_EXIT(rmd_status);
    return (rmd_status);
}

static DP_RMD_STATUS MapCatalogItemContentDeliveryDetails(
                                uint8_t                        *json,
                                JSON_CATALOG_ITEM_DETAILS      *catalogItem,
                                DP_METADATA_EXTENDED_INT       *data)
{
    DP_RMD_STATUS                     rmd_status       =  DP_RMD_STATUS_NOT_OK;
    DP_RMD_CONTENT_INSTANCE_DELIVERY  *content_instance = &data->content_instance;
    USHORT                             uri_length       = catalogItem->content_play_uri.length;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if (uri_length > 0)
    {
        content_instance->uri = (UBYTE*)DP_Malloc(uri_length);
        if (NULL != content_instance->uri)
        {
            MEMORY_COPY(content_instance->uri,
                        &json[catalogItem->content_play_uri.start_index],
                        uri_length);
            RMD_LOG_INFO1(("content play URI = [%s]", content_instance->uri));
            rmd_status = DP_RMD_STATUS_OK;
        }
        else
        {
            RMD_LOG_INFO1(("content play URI length = [%d]", catalogItem->content_play_uri.length));
        }
    }
    RMD_LOG_FN_EXIT(rmd_status);
    return (rmd_status);
}

static SYSTEM_STATUS RMD_MDA_PPSC_ResponseMapper(
                                uint8_t                        *json,
                                void                           *object,
                                void                           *user_data)
{
    DP_RMD_STATUS               rmd_status      = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS               system_status   = SYSTEM_STATUS_OK;
    JSON_CATALOG_ITEM_DETAILS  *catalogItem     = (JSON_CATALOG_ITEM_DETAILS *)object;
    MDM_MAP_CATALOG_ITEM_PROP_HDLR *map_chain   = f_mdm_ctlg_item_map_hdlr_list;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    do {

        if ((NULL == json) || (NULL == object) || (NULL == catalogItem))
        {
            RMD_LOG_ERROR(("Invalid, params"));
            system_status = SYSTEM_STATUS_NOT_OK;
            break;
        }

        while (NULL != *map_chain)
        {
            rmd_status = (*map_chain++)(json, catalogItem, user_data);

            if (DP_RMD_STATUS_OK != rmd_status)
            {
                RMD_LOG_ERROR(("Error when mapping PPS response"));
            }
        }

    } while (false);

    RMD_LOG_FN_EXIT(system_status);
    return (system_status);
}

static PPSC_API_STATUS PPSCResponseListener(
                                PPSC_API_RESPONSE              *pps_response)
{
    PPSC_API_JSON_RESPONSE     *json_resp       = NULL;
    uint32_t                    item_count      = 1U;       /* pps response will have only one item for rmd request */
    SYSTEM_STATUS               sys_status      = SYSTEM_STATUS_NOT_OK;
    DP_RMD_STATUS               rmd_status      = DP_RMD_STATUS_NOT_OK;
    DP_METADATA_EXTENDED_INT   *pps_rmd_data    = NULL;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if (NULL == pps_response)
    {
        RMD_LOG_FATAL(("NULL pps_response"));
        return (PPSC_API_STATUS_NOT_OK);
    }

    do {
        ConvertPPSCToRMDStatus(pps_response->status, &rmd_status);

        if (DP_RMD_STATUS_OK == rmd_status)
        {
            /* Allocate pps_response rmd data buffer */
            pps_rmd_data =
                (DP_METADATA_EXTENDED_INT *)DP_Malloc(sizeof(DP_METADATA_EXTENDED_INT));

            if (NULL == pps_rmd_data)
            {
                RMD_LOG_ERROR(("Failed to allocate memory for pps_rmd_data"));
                rmd_status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
                break;
            }

            /* reset result node DP_METADATA_EXTENDED_INT data */
            memset(pps_rmd_data, 0x00U, sizeof(DP_METADATA_EXTENDED_INT));

            /* Parse PPS pps_response */
            json_resp  = pps_response->response_info.json_resp;
            sys_status = JSON_ParseMDMCatalogItem(json_resp->json_body,
                                                  json_resp->json_length,
                                                  pps_rmd_data,
                                                  RMD_MDA_PPSC_ResponseMapper,
                                                  &item_count);

            if ((item_count == 0) || !SYSTEM_STATUS_IS_OK(sys_status))
            {
                rmd_status = DP_RMD_STATUS_NOT_OK;
                RMD_LOG_ERROR(("PPS response parsing failed status = [0x%08X]",
                               sys_status));
            }
        }
    } while (false);

    /* In case of event post failure OR parsing failure, free up pps_rmd_data */
    if ((DP_RMD_STATUS_OK !=
         PostPPSCResponse((DP_RMD_Request_Handle)pps_response->user_data,
                           pps_rmd_data, rmd_status, pps_response->response_info.error_info))
         || (DP_RMD_STATUS_OK != rmd_status))
    {
        /* pps_rmd_data NULL check is performed within RMD_MDA_PPS_DestroyResponse */
        RMD_MDA_PPS_DestroyResponse((DP_RMD_Response_Handle) pps_rmd_data);
    }

    /* Destroy PPS response node */
    if ((PPSC_API_STATUS_OK == pps_response->status)
         && (NULL != pps_response->response_info.json_resp->json_body))
    {
        (void)PPSC_API_DestroyJSONResponse(pps_response->response_info.json_resp->json_body);
        pps_response->response_info.json_resp->json_body = NULL;
    }

    RMD_LOG_FN_EXIT(rmd_status);
    return (PPSC_API_STATUS_OK);
}

static DP_RMD_STATUS PostPPSCResponse(
                                DP_RMD_Request_Handle           mdm_request_handle,
                                DP_METADATA_EXTENDED_INT       *pps_rmd_data,
                                STATUS                          rmd_status,
                                PPSC_API_ERROR_INFO            *ppsc_error_info)
{
    AP_PL_METADATA_EVENT    rmd_event = {0};
    DP_RMD_STATUS           ret_status = DP_RMD_STATUS_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);

    rmd_event.event = MDM_EV_REQUEST;
    rmd_event.data.pl_md_resp.response_handle = (DP_RMD_Response_Handle)pps_rmd_data;
    rmd_event.data.pl_md_resp.status = rmd_status;
    rmd_event.data.pl_md_resp.user_tag = mdm_request_handle;
    rmd_event.data.pl_md_resp.retrieval_source = DP_RMD_RETRIEVAL_SOURCE_PPS;

    if (DP_RMD_STATUS_OK != rmd_status)
    {
        /* This memory should be freed after processing event AP_EV_MISC_RICH_METADATA_EVENT */
        rmd_event.data.pl_md_resp.error_response = (DP_RMD_ERROR_RESPONSE *)DP_Malloc(sizeof(DP_RMD_ERROR_RESPONSE));
        ConvertPPSCErrorToRMDMError(ppsc_error_info->error_status, &(rmd_event.data.pl_md_resp.error_response->error_id));
    }

    if (OK !=
        APISendSelfEvent(AP_EV_MISC_RICH_METADATA_EVENT,
                         &rmd_event,
                         sizeof(AP_PL_METADATA_EVENT)))
    {
        ret_status = DP_RMD_STATUS_NOT_OK;
    }

    RMD_LOG_INFO1(("ret_status = [0x%08X]", ret_status));
    return (ret_status);
}

static void ConvertPPSCToRMDStatus(
                                PPSC_API_STATUS                 ppsc_status,
                                DP_RMD_STATUS                  *rmd_status)
{
    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    switch(ppsc_status)
    {
        case PPSC_API_STATUS_OK:
           *rmd_status = DP_RMD_STATUS_OK;
            break;

        case PPSC_API_STATUS_INVALID_PARAMETER:
           *rmd_status = DP_RMD_STATUS_INVALID_PARAMETER;
            break;

        case PPSC_API_STATUS_FEATURE_NOT_SUPPORTED:
           *rmd_status = DP_RMD_STATUS_NOT_SUPPORTED;
            break;

        case PPSC_API_STATUS_REQUEST_TIMEOUT:
           *rmd_status = DP_RMD_STATUS_TIMEOUT;
            break;

        case PPSC_API_STATUS_NOT_OK:
           *rmd_status = DP_RMD_STATUS_NOT_OK;
            break;

        /* No mappings from PPSC
            *rmd_status = DP_RMD_STATUS_PARTIAL;
            *rmd_status = DP_RMD_STATUS_REQUEST_IN_PROGRESS;
            *rmd_status = DP_RMD_STATUS_MEMORY_UNAVAILABLE;
        */

        default:
        {
            /* Default Status should be NOT_OK */
           *rmd_status = DP_RMD_STATUS_NOT_OK;
            RMD_LOG_ERROR(("Invalid PPSC Status 0x%X", ppsc_status));
        }
    }
    RMD_LOG_FN_EXIT((DP_RMD_STATUS_OK));
}

static void ConvertPPSCErrorToRMDMError(
                            PPSC_API_ERROR_STATUS error_status,
                            DP_RMD_ERROR_ID *error_id)
{
    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

   switch(error_status)
    {
        case PPSC_API_ERROR_STATUS_INTERNAL_ERROR:
            *error_id = DP_RMD_ERROR_ID_PPSC_INTERNAL_ERROR;
            break;

        case PPSC_API_ERROR_STATUS_COMMUNICATION_ERROR:
            *error_id = DP_RMD_ERROR_ID_PPS_COMMUNICATION_ERROR;
            break;

        case PPSC_API_ERROR_STATUS_INTERNAL_SERVER_ERROR:
            *error_id = DP_RMD_ERROR_ID_PPS_INTERNAL_SERVER_ERROR;
            break;

        case PPSC_API_ERROR_STATUS_SERVER_NOT_IMPLEMENTED:
            *error_id = DP_RMD_ERROR_ID_PPS_SERVER_NOT_IMPLEMENTED;
            break;

        case PPSC_API_ERROR_STATUS_SERVICE_UNAVAILABLE:
            *error_id = DP_RMD_ERROR_ID_PPS_SERVICE_UNAVAILABLE;
            break;

        case PPSC_API_ERROR_STATUS_BAD_REQUEST:
            *error_id = DP_RMD_ERROR_ID_PPS_BAD_REQUEST;
            break;

        case PPSC_API_ERROR_STATUS_NOT_AUTHORIZED:
            *error_id = DP_RMD_ERROR_ID_PPS_NOT_AUTHORIZED;
            break;

        case PPSC_API_ERROR_STATUS_RESOURCE_DOES_NOT_EXIST:
            *error_id = DP_RMD_ERROR_ID_PPS_RESOURCE_DOES_NOT_EXIST;
            break;

        case PPSC_API_ERROR_STATUS_INVALID_ACCEPT_HEADER:
            *error_id = DP_RMD_ERROR_ID_PPS_INVALID_ACCEPT_HEADER;
            break;

        case PPSC_API_ERROR_STATUS_TRANSACTION_TIMEOUT:
            *error_id = DP_RMD_ERROR_ID_PPS_TRANSACTION_TIMEOUT;
            break;

        case PPSC_API_ERROR_STATUS_MISSING_METADATA:
            *error_id = DP_RMD_ERROR_ID_PPS_MISSING_METADATA;
            break;

        default:
            *error_id = DP_RMD_ERROR_ID_PPS_UNKNOWN;
            break;
    }
    RMD_LOG_FN_EXIT((DP_RMD_STATUS_OK));
}

static void FreePPSCContentIDList(PPSC_API_REQUEST_PARAM *p_ppsc_req_param_list)
{
    uint32_t cont_id_indx = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if ((NULL != p_ppsc_req_param_list) &&
        (NULL != p_ppsc_req_param_list->param.content_id_list))
    {
        if (NULL != p_ppsc_req_param_list->param.content_id_list->identifier_list)
        {
            for (cont_id_indx = 0U; cont_id_indx < p_ppsc_req_param_list->param.content_id_list->num_identifiers;cont_id_indx++)
            {
                if ((SYSTEMLOCATOR_NULL_HANDLE!= p_ppsc_req_param_list->param.content_id_list->identifier_list[cont_id_indx].identifier.locator) &&
                    (SYSTEMLOCATOR_ILLEGAL_HANDLE != p_ppsc_req_param_list->param.content_id_list->identifier_list[cont_id_indx].identifier.locator))
                {
                    RMD_LOG_INFO2((" Freeing content identifier list of index[%ld]", cont_id_indx));

                    SYSTEMLOCATOR_Delete(p_ppsc_req_param_list->param.content_id_list->identifier_list[cont_id_indx].identifier.locator);
                    p_ppsc_req_param_list->param.content_id_list->identifier_list[cont_id_indx].identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;
                }
            }
            DP_Free(p_ppsc_req_param_list->param.content_id_list->identifier_list);
         }
         DP_Free(p_ppsc_req_param_list->param.content_id_list);
     }

    RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
}

static void FreePPSCInternalRequestParams(PPSC_API_REQUEST_PARAMETERS *req_params)
{
    PPSC_API_REQUEST_PARAM *query_param = NULL;
    uint32_t l_indx = 0U;
    uint32_t num_req_params = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    do {
        if ((NULL == req_params) ||
            (NULL == req_params->request.personal_catalog_item_request) ||
            (NULL == req_params->request.personal_catalog_item_request->catalog_item_params))
        {
            break;
        }

        num_req_params = req_params->request.personal_catalog_item_request->num_item_params;
        query_param = req_params->request.personal_catalog_item_request->catalog_item_params;

        for (l_indx = 0U; l_indx < num_req_params;l_indx++)
        {
            if ((PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID == query_param[l_indx].param_type) &&
                (NULL != query_param[l_indx].param.content_id_list))
            {
                RMD_LOG_INFO2((" Freeing content identifier list "));
                FreePPSCContentIDList(&query_param[l_indx]);
            }
            else
            {
                RMD_LOG_INFO2((" Catalog item query parameter which is not using dynamic memory: 0x%08X",
                    query_param[l_indx].param_type));
            }
        }
    } while(false);

    RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
}

static DP_RMD_STATUS setRMDFilterParameters(
                                USHORT                          num_of_filters,
                                DP_RMD_FILTER_CONFIG_PARAMS    *filter_params,
                                PPSC_API_REQUEST_HANDLE         request_handle)
{
    PPSC_API_REQUEST_PARAM request_params[RMD_MDA_NUM_PPSC_REQ_PARAMS] = {{0}};
    PPSC_API_REQUEST_PARAMETERS req_params = {0};
    PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST item_qurey_params = {0};
    USHORT param_index = 0U;
    USHORT loop_index = 0U;
    DP_RMD_STATUS   rmd_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    for(loop_index = 0U; loop_index < num_of_filters; loop_index++)
    {
        switch(filter_params[loop_index].filter_type)
        {
            case DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER:
            {
                rmd_status = SetPPSContentIdentifierList(
                    (unsigned char *) filter_params[loop_index].config_info.p_config_value,
                    &request_params[param_index]);
                param_index++;

                /* By default MetaData requested from PPS, which supports all the RMD properties required from EPG */
                request_params[param_index].param_type = PPSC_API_REQUEST_PARAM_TYPE_B_INCLUDE_METADATA;
                request_params[param_index].param.include_metadata = true;
                param_index++;

                request_params[param_index].param_type = PPSC_API_REQUEST_PARAM_TYPE_I_ITEM_METADATA_PSET_GROUP;
                request_params[param_index].param.metadata_pset_group = PPSC_API_ITEM_METADATA_PSET_GROUP_GROUP3;
                param_index++;
                break;
            }

            default:
            {
                RMD_LOG_ERROR(("Unsupported/Invalid filter = %d is passed",
                               filter_params[loop_index].filter_type));
                break;
            }
        }
    }

    if (DP_RMD_STATUS_OK == rmd_status)
    {
        item_qurey_params.num_item_params = param_index;
        item_qurey_params.catalog_item_params = request_params;
        req_params.request_type = PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM;
        req_params.request.personal_catalog_item_request = (PPSC_API_PERSONAL_CATALOG_ITEM_REQUEST *)&item_qurey_params;

        RMD_LOG_INFO2((" param_type: 0x%08X", request_params[0].param_type));
        if (PPSC_API_STATUS_OK != PPSC_API_SetRequestParameters(request_handle, &req_params))
        {
            RMD_LOG_ERROR(("PPSC_API_SetRequestParameters failed "));
            rmd_status = DP_RMD_STATUS_NOT_OK;
        }
    }

    FreePPSCInternalRequestParams(&req_params);
    RMD_LOG_INFO2((" mdm_status: 0x%08X", rmd_status));

    RMD_LOG_FN_EXIT(rmd_status);
    return rmd_status;
}

/******************************************************************************
*
*  Function Name : SetPPSContentIdentifierList
*
******************************************************************************/
/*!
*  \brief         This function will set PPSC content identifier list by converting
*                 content identifier
*
*  \param[in]     content_identifier - Reference to Content identifier.
*  \param[out]    p_request_param - Reference to PPSC request param.
*
*  \return        DP_RMD_STATUS_OK - successful
*                 DP_RMD_STATUS_NOT_OK - failure
*
******************************************************************************/
static DP_RMD_STATUS SetPPSContentIdentifierList(
                                unsigned char                  *content_identifier,
                                PPSC_API_REQUEST_PARAM         *p_request_param)
{
    PPSC_API_CONTENT_IDENTIFIER *p_content_id = NULL;
    PPSC_API_CONTENT_IDENTIFIER_LIST *p_content_ident_list = NULL;
    SYSTEMLOCATOR_Handle uri_sysloc_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    unsigned char *uri_content_id_str = NULL;
    DP_RMD_STATUS mdm_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS sys_loc_status = SYSTEMLOCATOR_STATUS_FAILED;
    STATUS cu_status = NOT_OK;
    bool loop_out_condition = false;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    do
    {
        if (NULL == content_identifier)
        {
            RMD_LOG_ERROR(("Invalid content idenfifier"));
            break;
        }

        if (NULL == p_request_param)
        {
            RMD_LOG_ERROR(("Invalid Request param"));
            break;
        }

        p_content_id = (PPSC_API_CONTENT_IDENTIFIER *)DP_Malloc(sizeof(PPSC_API_CONTENT_IDENTIFIER));

        if (NULL == p_content_id)
        {
            RMD_LOG_ERROR(("Failed to alloc mem for PPSC content identifier"));
            break;
        }

        p_content_ident_list = (PPSC_API_CONTENT_IDENTIFIER_LIST *)DP_Malloc(sizeof(PPSC_API_CONTENT_IDENTIFIER_LIST));

        if (NULL == p_content_ident_list)
        {
            RMD_LOG_ERROR(("Failed to alloc mem for PPSC content identifier list"));
            break;
        }

        p_content_id->identifier.locator = SYSTEMLOCATOR_NULL_HANDLE;

        uri_content_id_str = (unsigned char *)DP_Malloc(MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (NULL == uri_content_id_str)
        {
            RMD_LOG_ERROR(("Failed to alloc mem for content idenfifier"));
            break;
        }

        cu_status = CU_GetContentReference(content_identifier, CU_GET_REF_TYPE_PVR_ITEM_URI,
                                           (void *)uri_content_id_str, MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

        if (OK != cu_status)
        {
            RMD_LOG_ERROR(("Failed to get CU content id ref"));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                                   SYSTEMLOCATOR_TYPE_GENERIC_ID, &uri_sysloc_hdl);

        if (SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            RMD_LOG_ERROR(("Failed to create sys loc"));
            break;
        }

        sys_loc_status = SYSTEMLOCATOR_SetStringProperty(uri_sysloc_hdl,
                                                         SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                         uri_content_id_str);

        if(SYSTEMLOCATOR_STATUS_OK != sys_loc_status)
        {
            RMD_LOG_ERROR(("Failed to set sys loc prop"));
            break;
        }

        p_content_id->identifier_type = PPSC_API_CONTENT_IDENTIFIER_TYPE_S_URI;
        p_content_id->identifier.locator = uri_sysloc_hdl;
        mdm_status = DP_RMD_STATUS_OK;
    } while (loop_out_condition);

    if (NULL != uri_content_id_str)
    {
        DP_Free(uri_content_id_str);
    }

    if (DP_RMD_STATUS_OK != mdm_status)
    {
        DP_Free(p_content_id);
        DP_Free(p_content_ident_list);
    }
    else if ((NULL != p_content_ident_list) &&
             (NULL != p_request_param))
    {
        p_content_ident_list->num_identifiers = 1;

        p_content_ident_list->identifier_list = p_content_id;
        p_request_param->param.content_id_list = p_content_ident_list;
        p_request_param->param_type = PPSC_API_REQUEST_PARAM_TYPE_SYSLOC_CONTENT_ID;

        RMD_LOG_INFO2((" param_type: 0x%08X", p_request_param->param_type));

    }

    RMD_LOG_INFO2((" mdm_status: 0x%08X", mdm_status));
    RMD_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/******************************************************************************
 *  Function Name : RMD_MDA_PPSCAgentInit
 *****************************************************************************/
 /*!
 *  Function Name : RMD_MDA_PPSCAgentInit
 *  Description   : This function initializes RMD PPSC Agent, which is required
 *                  for fetching rich metadata on-demand from PPSC.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - if PPSC Agent init succesful.
 *                  DP_RMD_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
DP_RMD_STATUS RMD_MDA_PPSCAgentInit(void)
{
    DP_RMD_STATUS       mdm_status = DP_RMD_STATUS_NOT_OK;
    static bool         init_complete    = false;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    do
    {
        if (!init_complete)
        {
            if (PPSC_API_STATUS_OK != PPSC_API_Init())
            {
                RMD_LOG_FATAL(("Failed To Init PPSC  "));
                break;
            }

            mdm_status = DP_RMD_STATUS_OK;
        }
    }while(0);

    RMD_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/*******************************************************************************
 *
 *  Function Name : RMD_MDA_PPSCRequestMetaData
 *  Description   : This function initiates the request to PPS-C for fetching
 *                  rich metadata from PPS. A callback function will be registered
 *                  with PPS-C, which gets invoked once PPS-C fetches the data
 *                  from PPS server asynchronously.
 *  Parameters    : [in]request_node - request node containing various request
 *                  filter info.
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - when able to initiate request with PPSC.
 *                  DP_RMD_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
DP_RMD_STATUS RMD_MDA_PPSCRequestMetaData(
                                DP_RMD_REQUEST_INFO_NODE       *request_node)
{
    PPSC_API_REQUEST_HANDLE     ppsc_request_handle  = PPSC_API_INVALID_REQUEST_HANDLE;
    DP_RMD_STATUS               rmd_status   = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    do
    {
        if (PPSC_API_STATUS_OK !=
            PPSC_API_CreateRequest(PPSC_API_REQUEST_TYPE_GET_PERSONAL_CATALOG_ITEM,
                                   &ppsc_request_handle))
        {
            RMD_LOG_ERROR(("PPSC_API_CreateRequest failed"));
        }
        else if (DP_RMD_STATUS_OK  !=
                 setRMDFilterParameters(request_node->num_of_filters,
                                        request_node->filter_params,
                                        ppsc_request_handle))
        {
            RMD_LOG_ERROR(("setRMDFilterParameters failed "));
        }
        else if (PPSC_API_STATUS_OK !=
                 PPSC_API_PerformRequest(ppsc_request_handle, (PPSC_TAG)request_node->response_handle,
                                         PPSCResponseListener))
        {
            RMD_LOG_ERROR(("PPSC_API_PerformRequest failed"));
        }
        else
        {
            request_node->agent_request_handle = ppsc_request_handle;
            rmd_status = DP_RMD_STATUS_OK;
        }
    } while(false);

    RMD_LOG_INFO2(("status = [%ld], ppsc_request_handle = [%ld]", rmd_status,
                   ppsc_request_handle));

    return (rmd_status);
}

/******************************************************************************
 *  Function Name : RMD_MDA_PPS_CancelRequest
 *****************************************************************************/
 /*!
 *  \brief            This function cancels PPS-C PERSONAL_CATALOG_ITEM request initiated already.
 *                    Also, this has to be called before response callback is initiated from MDM.
 *                    After cancelling the request, the request handle will be retained with the MDM,
 *                    so that the caller can initiate the request later.
 *                    If the cancel request is made after the response, the function will fail.
 *
 *  \param[in]       pps_session_handle  -  PPS-C Session Handle.
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_PPS_CancelRequest(DP_RMD_Request_Handle pps_session_handle)
{
    DP_RMD_STATUS       mdm_status = DP_RMD_STATUS_OK;
    SYSTEM_STATUS       sys_status = SYSTEM_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    sys_status = PPSC_API_CancelRequest(pps_session_handle);

    if(!SYSTEM_STATUS_IS_OK(sys_status))
    {
        mdm_status = DP_RMD_STATUS_NOT_OK;
        RMD_LOG_ERROR(("PPS Request cancel failed sys_status = [%x]",
                       sys_status));
    }
    else
    {
        mdm_status = DP_RMD_STATUS_OK;
        RMD_LOG_INFO1(("Cancelling Request success"));
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

static void DestroyContentDeliveryData(DP_RMD_CONTENT_INSTANCE_DELIVERY *rmd_content_delivery)
{
    RMD_DECLARE_FUNCTION(__FUNCTION__);

    if(NULL != rmd_content_delivery)
    {
        MDA_SAFE_FREE(rmd_content_delivery->uri);
    }
    return;
}


static void DestroyBaseContentData(DP_RMD_BASE_CONTENT_DATA *rmd_base_content)
{
    RMD_DECLARE_FUNCTION(__FUNCTION__);

    if (NULL != rmd_base_content)
    {
        MDA_SAFE_FREE(rmd_base_content->content_identifier);
        MDA_SAFE_FREE(rmd_base_content->title);
        MDA_SAFE_FREE(rmd_base_content->episode_title);
        MDA_SAFE_FREE(rmd_base_content->production_location);
        MDA_SAFE_FREE(rmd_base_content->channel_identifier);
        MDA_SAFE_FREE(rmd_base_content->parent_group_identifier);
    }

    return;
}

static void DestroyMediaListData(DP_RMD_MEDIA_LIST *rmd_media_list)
{
    USHORT index=0;

    RMD_DECLARE_FUNCTION(__FUNCTION__);

    if (NULL != rmd_media_list)
    {
        for( ; index<(rmd_media_list->num_of_media); index++)
        {
            MDA_SAFE_FREE(rmd_media_list->media_list[index].uri);
            MDA_SAFE_FREE(rmd_media_list->media_list[index].mime_type);
        }
    }
    return;
}

/******************************************************************************
 *  Function Name : RMD_MDA_PPS_DestroyResponse
 *****************************************************************************/
 /*!
 *  \brief            frees the allocated memory associated with rmd ppsc agent response
 *
 *  \param[in]        request_handle  - response handle of PPSC RMD agent

 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_INVALID_PARAMETER - failed to destroy bz of invalid param.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_PPS_DestroyResponse(DP_RMD_Response_Handle response_handle)
{
    DP_RMD_STATUS  mdm_status  = DP_RMD_STATUS_INVALID_PARAMETER;
    DP_METADATA_EXTENDED_INT *pps_rmd_data = (DP_METADATA_EXTENDED_INT *)response_handle;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    /* 'response_handle' is exact memory pointer allocated in PPSC response callback */
    if (NULL != pps_rmd_data)
    {
        DestroyBaseContentData(&pps_rmd_data->base_content_data);
        DestroyContentDeliveryData(&pps_rmd_data->content_instance);
        DestroyMediaListData(&pps_rmd_data->credit_media_list);
        DP_Free((void *)pps_rmd_data);
        pps_rmd_data = NULL;
        mdm_status = DP_RMD_STATUS_OK;
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/******************************************************************************
 *  Function Name : RMD_MDA_PPS_DestroyRequest
 *****************************************************************************/
 /*!
 *  \brief            This function used to destroy the PPS-C request
 *
 *  \param[in]        request_handle  - request handle of PPSC

 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - failed to destroy with PPSC/invalid param.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_PPS_DestroyRequest(
                                DP_RMD_REQUEST_INFO_NODE       *request_node)
{
    SYSTEM_STATUS           sys_status = SYSTEM_STATUS_NOT_OK;
    AP_PL_METADATA_EVENT    rmd_event_pl = {0};

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    sys_status = PPSC_API_DestroyRequest(request_node->agent_request_handle);

    RMD_LOG_INFO1(("MDM PPS request destroy success request_handle = [%X]",
                   request_node->agent_request_handle));

    if((DP_RMD_REQUEST_STATUS_MARKED_AS_CANCEL == request_node->request_state) ||
        (DP_RMD_REQUEST_STATUS_IN_PROGRESS      == request_node->request_state))
    {
        destroyResultNode(request_node->response_handle);
    }

    rmd_event_pl.event = MDM_EV_DESTROYED;
    rmd_event_pl.data.pl_md_resp.response_handle = 0U;
    rmd_event_pl.data.pl_md_resp.error_response = NULL;
    rmd_event_pl.data.pl_md_resp.request_handle = request_node->request_handle;
    rmd_event_pl.data.pl_md_resp.user_tag = request_node->response_handle;

    APISendSelfEvent(AP_EV_MISC_RICH_METADATA_EVENT, &rmd_event_pl,
                     sizeof(AP_PL_METADATA_EVENT));


    RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
    return (DP_RMD_STATUS_OK);
}

