/******************************************************************************
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        : VWS Server Util
*  Task/Module Name    : VWS Server Util
*  File Name           : vwss_util.c
*  Author              : Shruthi Muralidhara
*  Originated          : 06-Jul-2015
*
*  Description         : This file provides generic utilities required for
*                        VWS Server
*
******************************************************************************/

/* standard library includes */
#include "time.h"

/* CMCF Includes */
#include "system_common.h"
#include "memman_api.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"
#include "systemconfig_private.h"

#include "device.h"
#include "xtv1_037.h"
#include "suppress.h"

/* API Includes*/
#include "apitype.h"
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

#include "appbase.h"
#include "streamstate.h"
#include "parental.h"
#include "remoteaction.h"
#include "transportstream.h"

#include "apidlddg.h"
#include "diagnostics.h"

#include "vwss_api_types.h"
#include "vws_common.h"
#include "vwss_common.h"
#include "vwss_util.h"
#include "vwss_diag.h"
#include "vwss_sp_common.h"

/* Inter module includes */
#include "content_util.h"
#include "dpp_event_api.h"

#define DEFAULT_KEY_WORD "default"
#define FORM_PLAY_SESSION_URL(href, device_id, prefix, content_identifier) sprintf((char *)href, "/devices/%s/playsessions?%s=%s", (const char*)device_id, (const char*)prefix, (const char*)content_identifier)

/* STB Id, which is normally considered as device id */
static UBYTE f_ca_stb_id[CA_STB_MAX_DATA_LENGTH] = {'\0'};
static uint8_t f_tbl_ascii[256] = {0}; //Table for ASCII Character table.

static void ASCII_InitTable(void);

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetLocatorFromDVBUrl
 *****************************************************************************/
 /*!
 *  \brief          An interface to get locator from DVB Url .
 *
 *  \param[IN]      dvb_url
 *
 *  \param[_IN_OUT_]     locator
 *
 *  \return         VWSS_API_STATUS_OK/VWSS_API_STATUS_ERROR
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_GetLocatorFromDVBUrl( UBYTE *dvb_url, LOCATOR *locator)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    if ((!dvb_url) || (!locator) || (locator->loc_type <= LOCATOR_TYPE_UNKNOWN)
        || (locator->loc_type > LOCATOR_TYPE_LINK_EVENT))
    {
        return status;
    }

    if (!strncmp((char*)dvb_url, DVB_PREFIX, DVB_PREFIX_LENGTH))
    {
        /* This function expects dvb_url and locator loc type */
        switch(locator->loc_type)
        {
            case LOCATOR_TYPE_DVB_SERVICE:
            case LOCATOR_TYPE_DVB_REF_SERVICE:
            case LOCATOR_TYPE_DVB_TS_SERVICE:
                    if (3 == sscanf((char*)dvb_url, "dvb://%hx.%hx.%hx",
                    &(locator->loc.srv_ref.original_network_id),
                    &(locator->loc.srv_ref.transport_stream_id),
                    &(locator->loc.srv_ref.service_id)))
                {
                    status = VWSS_API_STATUS_OK;
                }
                break;

            case LOCATOR_TYPE_DVB_EVENT:
            case LOCATOR_TYPE_DVB_REF_EVENT:
            case LOCATOR_TYPE_DVB_TS_EVENT:
                if (4 == sscanf((char*)dvb_url, "dvb://%hx.%hx.%hx;%hx",
                    &(locator->loc.evt_ref.original_network_id),
                    &(locator->loc.evt_ref.transport_stream_id),
                    &(locator->loc.evt_ref.service_id),
                    &(locator->loc.evt_ref.event_id)))
                {
                    status = VWSS_API_STATUS_OK;
                }
                break;
            default:
                status = VWSS_API_STATUS_OK;
                break;
        }
    }
    return status;
}

SYSTEM_STATUS VWSS_UTIL_GetServiceContentIdentifer(const uint8_t *src_str, uint8_t *content_identifier)
{
    STATUS cu_status = ERROR;
    SERVICE_REF serv_ref = {0};
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;

    VWSS_LOG_FN_ENTRY();

    if ((!src_str) || (!content_identifier))
    {
        VWSS_LOG_ERROR(("Invalid input params passed!!!"));
        return status;
    }

    /*if condition holds good for strings which are ServRef(dvb://onid.tsid.sid)*/
    if (strncmp((const char *)src_str, DVB_PREFIX, strlen(DVB_PREFIX)) == 0)
    {

        sscanf((const char *)src_str, "dvb://%hx.%hx.%hx", &(serv_ref.original_network_id),
                                             &(serv_ref.transport_stream_id),
                                             &(serv_ref.service_id));
    }
    else
    {
        /*TODO : can be enhanced in future to interpret opaque string from source service*/
        VWSS_LOG_ERROR(("Invalid dvb url to create content identifier!!!"));
        return VWSS_API_STATUS_PATH_UNAVAILABLE;
    }

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_LOCAL,
                            CU_CONTENT_TYPE_SERVICE,
                            &serv_ref,
                            content_identifier,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    status = (cu_status == OK)?VWSS_API_STATUS_OK:VWSS_CU_ERROR_MAP(cu_status);

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_UTIL_GetEventContentIdentifer(const uint8_t *src_str, uint8_t *content_identifier)
{
    STATUS cu_status = ERROR;
    DVB_EVENT_REF event_ref = {0};
    SYSTEM_STATUS status = VWSS_API_STATUS_UTIL_ERROR;
    UBYTE  content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    UBYTE  instance_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    USHORT service_id = 0;
    unsigned long long start_time = 0;

    VWSS_LOG_FN_ENTRY();

    if ((!src_str) || (!content_identifier))
    {
        VWSS_LOG_ERROR(("Invalid input params passed!!!"));
        return status;
    }

    /*if condition holds good for strings which are dvbEvent(dvb://onid.tsid.sid;eid) or
    schedule instance id which contains dvb quadrats.*/
    if ((!strncmp((const char *)src_str, DVB_PREFIX, strlen(DVB_PREFIX))) &&
        (strchr((const char *)src_str, DVB_SEPARATOR)))
    {
        sscanf((const char *)src_str, "dvb://%hx.%hx.%hx;%hx", &(event_ref.original_network_id),
                                                 &(event_ref.transport_stream_id),
                                                 &(event_ref.service_id),
                                                 &(event_ref.event_id));
    }
    else if (strchr((const char *)src_str, SEPERATOR_TILT))
    {/*schedule instance id which has opaque string*/

        sscanf((const char *)src_str, "%[^~]~%s", content_id,instance_id);

        if (!SYSTEM_STATUS_IS_OK(DPPEvent_API_GetEventLocFromContentInstanceID(&event_ref, content_id, instance_id)))
        {
            VWSS_LOG_ERROR(("DPPEvent_API_GetEventLocFromContentInstanceID: Failed to get event_ref"));
            return VWSS_API_STATUS_DP_ERROR;
        }
    }
    else if (strchr((const char *)src_str, SEPERATOR_COLON))
    {/* channel id and startTime */

        sscanf((const char *)src_str, "%hu:%llu", &service_id, &start_time);
        if ((service_id == 0) || (start_time == 0))
        {
            VWSS_LOG_ERROR(("invalid start_time[%hu]/service_id[%llu]\n",
                service_id, start_time));
            return status;
        }

        start_time /= 1000; /* converting to seconds */

        if (!SYSTEM_STATUS_IS_OK(DPPEvent_API_GetEventLocFromServiceIDStartTime(
                                service_id, (ULONG)start_time, &event_ref)))
        {
            VWSS_LOG_ERROR(("DPPEvent_API_GetEventLocFromServiceIDStartTime: \
                                            Failed to get event_ref"));
            return VWSS_API_STATUS_DP_ERROR;
        }
    }
    else
    {
        VWSS_LOG_ERROR(("Invalid dvb url to create content identifier!!!"));
        return status;
    }

    cu_status = CU_CreateContentIdentifier( CU_CONTENT_SOURCE_LOCAL,
                            CU_CONTENT_TYPE_LINEAR,
                            &event_ref,
                            (UBYTE *)content_identifier,
                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    status = (cu_status == OK)?VWSS_API_STATUS_OK:VWSS_CU_ERROR_MAP(cu_status);

    VWSS_LOG_FN_EXIT(status);
    return status;

}

SYSTEM_STATUS VWSS_UTIL_GetValidDeviceID (UBYTE *src, UBYTE *dest)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE *src_string = src;

    VWSS_LOG_FN_ENTRY();

    if (!src || !dest)
    {
        VWSS_LOG_ERROR(("Invalid input parameters"));
        return VWSS_API_STATUS_INVALID_PARAMETER;
    }

    if (!strcmp((const char *)src, ""))
    {
        return VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
    }

    /*validate default value else numerical value is present or not. */
    if(!(strcmp((const char *)src, (const char *) DEFAULT_KEY_WORD)))
    {
        VWSS_LOG_INFO((" By default local device id is passed"));
    }
    else
    {
        /* Currently checking only if string is NULL or not */
    }
    strncpy((char *)dest, (char *)src, strlen((const char *)src));
    VWSS_LOG_INFO(("Given ID is:%s", dest));
    status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetTokenUsingIndicator
 *****************************************************************************/
 /*!
 *  \brief  Will fetch the token from PPS Query (Can be used to retrieve content identifier)
 *
 *  \param[IN] path to fetch token
 *
 *  \param[IN] indicator to identify the token location in the URI
 *
 * \param[OUT] *token to store the token fetched from the given PPS Query
 *
 * \return VWSS_API_STATUS_OK
 *
 *****************************************************************************/

SYSTEM_STATUS VWSS_UTIL_GetTokenUsingIndicator(uint8_t *path,uint8_t *ref,char indicator,uint8_t *token)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_UTIL_ERROR;

    uint8_t *path_base = NULL;;
    uint8_t *ref_base = NULL;
    uint8_t *p_path = NULL;
    uint32_t  hhid = 0;
    char skip_path[MAX_BASE_REQUEST_PATH_LEN] = { 0 };
    int scan_result = 0;
    bool  indicator_found = false;
    bool  ignore_other_indicator = false;
    uint8_t *token_ptr = NULL;

    VWSS_DECLARE_FN();

    if ((!path) || (!ref) || (!indicator) || (!token))
    {
        VWSS_LOG_ERROR(("Invalid input params passed!!!"));
        return status;
    }

    /* Handle PPS and REF_API calls seperately */
    if (strncmp((char *) path, "/pps", strlen("/pps")) == 0)
    {
        /* PPS Flow */
        scan_result = sscanf((char *) path, "/pps/households/%u/%s", &hhid,
                skip_path);
        if (scan_result != 2)
        {
            status = VWSS_API_STATUS_PATH_UNAVAILABLE;
            VWSS_LOG_ERROR(("Unable to read request path [%s]",path));
            return (status);
        }
    }
    else
    {
        /* REF_API Flow */
        scan_result = sscanf((char *) path, "/agg/library/%s", skip_path);
        if (scan_result != 1)
        {
            status = VWSS_API_STATUS_URI_UNAVAILABLE;
            VWSS_LOG_ERROR(("Unable to read request path [%s]",path));
            return (status);
        }
    }

    p_path = skip_path;
    token_ptr = token;

    VWSS_LOG_INFO(("Input - path[%s] ref[%s]",p_path,ref));

    while (*p_path && *ref)
    {
        path_base = p_path;
        ref_base = ref;

        while (*p_path && *ref && (*p_path == *ref))
        {
            ref++;
            p_path++;
        }

        if(*ref == indicator)
        {
            indicator_found = true;
            if(*(ref + 1) != '\0')
            {
                /*Identified '?' The rest of the string need to be parsed, so skip to the next character*/
                ref++;
            }
            else
            {
                /*Probably the ref ends with ?.Keep incrementing the path and and increment ref if p_path ends */
                *token_ptr++ = *p_path;
                p_path++;

                if (*p_path == '\0')
                {
                    ref++;
                }
            }
        }
        else if (*ref == PPS_PROFILE_INDICATOR_CHAR || *ref == PPS_CI_INDICATOR_CHAR || *ref == PPS_TRANS_QUEUE_POS_INDICATOR_CHAR )
        {
            ignore_other_indicator = true;
            /* Keep incrementing the path and increment ref if p_path ends.*/
            if(*(ref + 1) != '\0')
            {
                /*Identified '?' The rest of the string need to be parsed, so skip to the next character*/
                ref++;
            }
            else
            {
                p_path++;
                if (*p_path == '\0')
                {
                    ref++;
                }
            }
        }
        else if(indicator_found && (*p_path != *ref)) /*Only if indicator is previously found copy the token here*/
        {
            *token_ptr++ = *path_base;
            p_path = path_base + 1;     /*Moving the path to one step ahead in case of mis match*/
            ref = ref_base;             /*Setting the ref back in case of mis match as we need to search the whole reference again from the new path*/
        }
        else if(ignore_other_indicator && (*p_path != *ref)) /*Only if indicator is previously found copy the token here*/
        {
            p_path = path_base + 1;     /*Moving the path to one step ahead in case of mis match*/
            ref = ref_base;             /*Setting the ref back in case of mis match as we need to search the whole reference again from the new path*/
        }
        else
        {
            status = VWSS_API_STATUS_UTIL_ERROR;
            break;
        }
    }

    if(*p_path == '\0' && (*ref == '\0'))
    {
        *token_ptr = '\0';
        status = VWSS_API_STATUS_OK;
        VWSS_LOG_INFO(("Output - Token [%s]", token));
    }
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_UTIL_GetDeviceId
 *****************************************************************************/
 /*!
 *  \brief  Util to get cached device id
 *
 *  \param[OUT] *device_id to store cached device id
 *
 * \return VWSS_API_STATUS_OK
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_UTIL_GetDeviceId( UBYTE* device_id )
{
    SYSTEM_STATUS status = VWSS_API_STATUS_OK;
    ULONG  number_of_valid_bytes=0;
    UBYTE stb_id[VWSS_HEX_BYTE_STRING_LEN + 1]={0};
    USHORT idx = 0;
    UBYTE ca_stb_id[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    if(!device_id)
    {
        status = VWSS_API_STATUS_ERROR;
        VWSS_LOG_ERROR(("VWSS_UTIL_GetDeviceId Device Id is NULL"));
    }
    else if ( !strlen((const char *)f_ca_stb_id) )
    {
        if(OK == ENGAPIDiagnosticsGetCaChipId(ca_stb_id, &number_of_valid_bytes))
        {
            /* Each byte would be considered as 2 hexadecimal digits */
            number_of_valid_bytes = (number_of_valid_bytes < (CA_STB_MAX_DATA_LENGTH/VWSS_HEX_BYTE_STRING_LEN))?
                number_of_valid_bytes:CA_STB_MAX_DATA_LENGTH/VWSS_HEX_BYTE_STRING_LEN;

             memset (f_ca_stb_id, 0x00, ((number_of_valid_bytes * VWSS_HEX_BYTE_STRING_LEN)+1));
             for (idx = 0; idx < number_of_valid_bytes; idx++)
             {
                 sprintf((char *)stb_id, "%02x",ca_stb_id[idx]);
                 APIStrCat(f_ca_stb_id, stb_id);
             }
        }
        else
        {
            status = VWSS_API_STATUS_ERROR;
            VWSS_LOG_ERROR(("VWSS_UTIL_GetDeviceId ENGAPIDiagnosticsGetCaChipId failed"));
        }
    }

    if(SYSTEM_STATUS_IS_OK(status))
    {
        memcpy((void *)device_id, (void *)f_ca_stb_id, CA_STB_MAX_DATA_LENGTH);
    }

    VWSS_LOG_INFO(("device_id [%s]",device_id));

    VWSS_LOG_FN_EXIT(status);
    return status;
}

SYSTEM_STATUS VWSS_UTIL_GetPlaySessionURL(UBYTE *play_session_url, UBYTE *content_identifier_prefix,
                                                    UBYTE *content_identifier)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE device_id[CA_STB_MAX_DATA_LENGTH] = {0};

    VWSS_LOG_FN_ENTRY();

    if ((play_session_url != NULL) && (content_identifier != NULL))
    {
        status = VWSS_UTIL_GetDeviceId(device_id);
        if(status == VWSS_API_STATUS_OK)
        {
            FORM_PLAY_SESSION_URL (play_session_url, device_id, content_identifier_prefix, content_identifier);
        }
        else
        {
            VWSS_LOG_ERROR(("VWSS_UTIL_GetDeviceId failed"));
        }
    }
    else
    {
        status = VWSS_API_STATUS_INVALID_PARAMETER;
        VWSS_LOG_ERROR(("Invalid Parameter"));
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

#ifdef BUILD_UNIT_TEST

void VWSS_Util_Reset_Cached_DeviceId(void)
{
    memset((void *)f_ca_stb_id,0, (size_t)CA_STB_MAX_DATA_LENGTH);
}

#endif

UBYTE* VWSS_UTIL_UnescapeString(UBYTE *url, USHORT *length)
{
    USHORT src_idx = 0;
    USHORT dest_idx = 0;
    ULONG hex = 0;
    UBYTE in = 0;

    while (src_idx < *length)
    {
        in = (uint8_t)url[src_idx];

        /* this is for two hexadecimal digits following a '%' */
        if (('%' == in) &&
            ((src_idx+2) < *length) &&
                IS_HEX(url[src_idx+1]) && IS_HEX(url[src_idx+2]))
        {
            UBYTE hexstr[3];

            hexstr[0] = (uint8_t)url[src_idx+1];
            hexstr[1] = (uint8_t)url[src_idx+2];
            hexstr[2] = 0;

            hex = (uint32_t)strtol((UBYTE *)hexstr, NULL, 16);

            in = (uint8_t)hex; /* this long is never bigger than 255 anyway */
            src_idx += 2;
        }

        url[dest_idx++] = in;
        src_idx++;
    }
    *length = dest_idx;
    url[dest_idx] = 0; /* terminate it */

    return url;
}


/******************************************************************************
 *  Function Name : VWS_ASCII_InitTable
 *****************************************************************************
    tbl_ascii is an array for all ASCII character table,
    Here we initalize array.
*****************************************************************************/
static void ASCII_InitTable(void)
{
    static bool is_f_tbl_ascii_init = false;
    int index_looping = 0;

    if(is_f_tbl_ascii_init == false)
    {
        for (index_looping = 0; index_looping < 32; index_looping++)
        {
            f_tbl_ascii[index_looping] |= IS_CTRL_CHAR;  //Ascii control characters
        }
        f_tbl_ascii[127] |= IS_CTRL_CHAR;
        for (index_looping = 'A'; index_looping <= 'Z'; index_looping++)
        {
            f_tbl_ascii[index_looping] |= IS_ALPHA_CHAR; //Upper case characters
        }
        for (index_looping = 'a'; index_looping <= 'z'; index_looping++)
        {
            f_tbl_ascii[index_looping] |= IS_ALPHA_CHAR; //Lower case characters
        }
        for (index_looping = 48; index_looping < 58; index_looping++)
        {
            f_tbl_ascii[index_looping] |= IS_DIGIT_CHAR;   //Digits
        }
        for (index_looping = 128; index_looping < 256; index_looping++)
        {
            f_tbl_ascii[index_looping] |= IS_EXT_CHAR;  //Ascii extended characters
        }
        is_f_tbl_ascii_init = true;
    }
}

/******************************************************************************
 *  Function Name : VWS_UTIL_AsciiCCStrip
 *****************************************************************************
/*!
 *  \brief          An interface to process check string passed and
 *                  remove ASCII control characters.
 *
 *  \param[IN]      request_params - the service provider request strucutre
 *                      VWSS_SP_REQUEST_PARAMS
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *
*****************************************************************************/
SYSTEM_STATUS VWS_UTIL_AsciiCCStrip(const uint8_t *string, uint8_t type_ascii)
{

    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    uint8_t *local_ptr = '\0', *string_to_strip = (uint8_t*)string;

    VWSS_LOG_FN_ENTRY();
    ASCII_InitTable();
    if( NULL != string)
    {
        local_ptr = string_to_strip;
        while (*string_to_strip != '\0')
        {
            if ((f_tbl_ascii[*string_to_strip] & type_ascii) == 0)
            {
                *(local_ptr++) = *string_to_strip;
            }
            string_to_strip++;
        }
        *local_ptr = '\0';
        status = VWSS_API_STATUS_OK;
    }
    else
    {
        VWSS_LOG_ERROR(("VWS_JSON_ascii_cc_strip Invalid parameters failed"));
    }
    VWSS_LOG_FN_EXIT(status);
    return status;
}

