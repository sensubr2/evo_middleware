/******************************************************************************
 *  Copyright (c) 2015  : CISCO VIDEO TECHNOLOGIES
 *
 *  P R O P R I E T A R Y        C O N F I D E N T I A L
 *
 *  The copyright of this document is vested in CISCO VIDEO TECHNOLOGIES Limited
 *  without whose prior written permission its contents must not be published,
 *  adapted or reproduced in any form or disclosed or issued to any third party.
 ******************************************************************************
 *
 *       Project Name   : Transcode for pps
 *       File Name      : Vwss_transcoder.c
 *       Author         : Ramneek Grover
 *       Created        : 2/12/2015
 *       Originated     :
 *       Description    :
 *
 ******************************************************************************/
/* standard library includes */
#include "time.h"
#include "sqlite3.h"
#include "type.h"
#include "device.h"
#include "xtv1_037.h"
#include "stdlib.h"

/* API includes */
#include "apitype.h"
#include "systemconfig.h"
#include "systemconfig_common.h"
#include "api_cmm.h"
#include "apisvm.h"
#include "apicdb.h"
#include "apiinit.h"
#include "apiofs.h"
#include "apiprov.h"
#include "apisienq.h"
#include "apigui.h"
#include "apicagen.h"
#include "apirtc.h"
#include "apidbm.h"
#include "apimodem.h"
#include "apicaprv.h"
#include "api_event_property.h"
#include "apicontext.h"
#include "apidld.h"
#include "api_ffs.h"
#include "locator.h"

/* Nvram */
#include "memcfg.h"
#include "psclite_nvram.h"
#include "storage_api.h"
#include "client_cfg.h"
#include "istorage.h"

/* CMCF Includes */
#include "system_common.h"
#include "diag.h"
#include "diag_log.h"
#include "systemutil_thread.h"
#include "systemutil_dlist.h"
#include "systemitc_api.h"
#include "systemtime.h"
#include "systemlang.h"
#include "dbengine_api.h"
#include "systemutil_json.h"

/* SafeC includes */
#include "safe_types.h"
#include "safe_lib_errno.h"
#include "safec_str_lib.h"

/* HDI includes */
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"

/* VWSS includes */
#include "vws_json.h"
#include "vws_context.h"
#include "vws_mem.h"
#include "vwss_api.h"
#include "vwss_req_types.h"
#include "vwss_api_types.h"
#include "vwss_diag.h"
#include "vwss_util.h"
#include "vwss_common.h"
#include "vwss_transcoder.h"

static VWSS_TRANSCODER_CONFIG f_vwss_transcoder_config;

static SYSTEM_STATUS ReadTranscoderProfileSetting(void);
static SYSTEM_STATUS ReadTranscodingConfig(void);

static SYSTEM_STATUS VWSSPlannerPluginParseContentStreamingUri(UBYTE *uri,
                                        VWSS_URI_EXTRACT *extract);
static SYSTEM_STATUS VWSSPlannerPluginParseSyncAndGoUri(UBYTE *uri,
                                                  VWSS_URI_EXTRACT *extract);
static SYSTEM_STATUS VWSSTunerPluginParseUri(UBYTE *uri,
                                           VWSS_URI_EXTRACT *extract);
static SYSTEM_STATUS VWSSPlannerPluginParseUri(UBYTE *uri,
                                        VWSS_URI_EXTRACT *extract);

/******************************************************************************
 *  Function Name : VWSS_TranscodingInit
 *****************************************************************************/
 /*!
 *  \brief          To get supported transcoded profiles info
 *
 *  \param[IN]      None
 *
 *  \param[OUT]     None
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_TranscodingInit(void)
{
    SYSTEM_STATUS ret_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    /* Read the number of transcoder profiles */
    if ((TRANSCODER_GetNumberOfTranscoderProfiles(&f_vwss_transcoder_config.num_profiles) == OK)
        && (f_vwss_transcoder_config.num_profiles > 0))
    {
        /* Allocate memory to profile */
        f_vwss_transcoder_config.profiles = VWS_alloc(f_vwss_transcoder_config.num_profiles *sizeof(VWSS_TRANSCODER_PROFILE));

        if (f_vwss_transcoder_config.profiles !=NULL)
        {
            /* Read the transcoding profile info */
            ret_status = ReadTranscoderProfileSetting();
            ret_status |= ReadTranscodingConfig();
        }
    }

    if (ret_status != VWSS_API_STATUS_OK)
    {
        if (f_vwss_transcoder_config.profiles != NULL)
        {
            VWS_free(f_vwss_transcoder_config.profiles);
            f_vwss_transcoder_config.profiles = NULL;
        }

        f_vwss_transcoder_config.num_profiles = 0;
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
 *  Function Name : VWSS_TRANSCODE_GetProfileIdFromProfileName
 *****************************************************************************/
 /*!
 *  \brief          To get transcode profile Id from Profile name string
 *
 *  \param[IN]      profile_str
 *
 *  \param[OUT]     profile_id
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_TRANSCODE_GetProfileIdFromProfileName(UBYTE *profile_str,ULONG *profile_id)
{
    SYSTEM_STATUS status = VWSS_API_STATUS_ERROR;
    UBYTE profile_no= 0;

    VWSS_LOG_FN_ENTRY();

    if(!profile_str)
    {
        status = VWSS_API_STATUS_MANDATORY_PARAM_MISSING;
        VWSS_LOG_ERROR(("VWSS_TranscodingInit failed "));
    }
    else
    {
        if(f_vwss_transcoder_config.num_profiles == 0)
        {
            if(!SYSTEM_STATUS_IS_OK(status = VWSS_TranscodingInit()))
            {
                VWSS_LOG_ERROR(("VWSS_TranscodingInit failed "));
            }
        }

        for ( profile_no=0; profile_no < f_vwss_transcoder_config.num_profiles; profile_no++)
        {
            if(!strncmp((const char *)f_vwss_transcoder_config.profiles[profile_no].profile_name,
                        (const char *)profile_str, strlen((const char *)profile_str)))
            {
                *profile_id = f_vwss_transcoder_config.profiles[profile_no].profile_id;
                status=VWSS_API_STATUS_OK;
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

/******************************************************************************
 *  Function Name : VWSS_TRANSCODE_GetTranscodeProfileName
 *****************************************************************************/
 /*!
 *  \brief          To get transcode profile name from Profile Id
 *
 *  \param[IN]      profile_id
 *
 *  \param[OUT]     profile_name
 *
 *  \return         VWSS_API_STATUS_OK - Upon success.
 *                  VWSS_API_STATUS_ERROR - Otherwise.
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_TRANSCODE_GetTranscodeProfileName(ULONG profile_id,  UBYTE *profile_name)
{
    SYSTEM_STATUS   ret_status = VWSS_API_STATUS_ERROR;
    UBYTE profile_no=0;

    VWSS_LOG_FN_ENTRY();

    if(!profile_name)
    {
        VWSS_LOG_ERROR(("Invalid param so failed "));
        ret_status= VWSS_API_STATUS_INVALID_PARAMETER;
    }
    else
    {
        if(f_vwss_transcoder_config.num_profiles == 0)
        {
            if(!SYSTEM_STATUS_IS_OK(ret_status = VWSS_TranscodingInit()))
            {
                VWSS_LOG_ERROR(("VWSS_TranscodingInit failed "));
            }
        }

        for ( profile_no = 0; profile_no < f_vwss_transcoder_config.num_profiles; profile_no++)
        {
            if(f_vwss_transcoder_config.profiles[profile_no].profile_id == profile_id)
            {
                if((strncpy((char *)profile_name,
                    (const char *)f_vwss_transcoder_config.profiles[profile_no].profile_name,
                    strlen((const char *)f_vwss_transcoder_config.profiles[profile_no].profile_name))))
                {
                    ret_status=VWSS_API_STATUS_OK;
                }
                break;
            }
        }
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
 *  Function Name : VWSS_TRANSCODE_GetTranscoderConfig
 *****************************************************************************/
 /*!
 *  \brief          To get transcoder config.
 *
 *  \param[IN]      none.
 *
 *  \param[OUT]     none.
 *
 *  \return         VWSS_TRANSCODER_CONFIG *.
 *
 *****************************************************************************/
VWSS_TRANSCODER_CONFIG *VWSS_TRANSCODE_GetTranscoderConfig(void)
{
    VWSS_LOG_FN_ENTRY();

    if(f_vwss_transcoder_config.num_profiles == 0)
    {
        if( VWSS_API_STATUS_OK != VWSS_TranscodingInit() )
        {
            VWSS_LOG_ERROR(("VWSS_TranscodingInit failed "));
        }
    }

    VWSS_LOG_FN_EXIT(VWSS_API_STATUS_OK);
    return &f_vwss_transcoder_config;
}

static SYSTEM_STATUS ReadTranscoderProfileSetting(void)
{
    int profile_no = 0;
    TRANSCODER_PROFILE_PROP_VALUE property={0};
    SYSTEM_STATUS   ret_status = VWSS_API_STATUS_OK;

    VWSS_LOG_FN_ENTRY();

    memset (f_vwss_transcoder_config.profiles,
        0x00,
        (f_vwss_transcoder_config.num_profiles *sizeof(VWSS_TRANSCODER_PROFILE)));

    for ( profile_no= 0; profile_no < f_vwss_transcoder_config.num_profiles; profile_no++)
    {
        property.val_int = 0;
        /* Transcoder Profile ID */
        if(OK == TRANSCODER_GetTranscoderProfilesProp(profile_no,
            TRANSCODER_PROFILE_PROP_PROFILE_ID,
            &property))
        {
            f_vwss_transcoder_config.profiles[profile_no].profile_id = property.val_int;
        }
        else
        {
            VWSS_LOG_ERROR(("TRANSCODER_GetTranscoderProfilesProp profile id failed "));
            ret_status = VWSS_API_STATUS_ERROR;
            break;
        }

        property.val_str.str     = &(f_vwss_transcoder_config.profiles[profile_no].profile_name[0]);
        property.val_str.str_len = VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH;

        /* Transcoder Profile name */
        if(OK != TRANSCODER_GetTranscoderProfilesProp(profile_no,
            TRANSCODER_PROFILE_PROP_PROFILE_NAME,
            &property))
        {
            VWSS_LOG_ERROR(("TRANSCODER_GetTranscoderProfilesProp profile name failed "));
            ret_status = VWSS_API_STATUS_ERROR;
            break;
        }
        VWSS_LOG_INFO(("TRANSCODER_GetTranscoderProfilesProp profile name [%s] and profile_iD [%u] ",
            f_vwss_transcoder_config.profiles[profile_no].profile_name,
            f_vwss_transcoder_config.profiles[profile_no].profile_id));
    }

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
 *  Function Name : VWSS_TRANSCODE_IsValidTranscoderProfile
 *****************************************************************************/
 /*!
 *  \brief          To validate transcoder profile with profile presnt in system.
 *
 *  \param[IN]      none.
 *
 *  \param[OUT]     none.
 *
 *  \return         BOOLAN *.
 *
 *****************************************************************************/
BOOLEAN VWSS_TRANSCODE_IsValidTranscoderProfile(UBYTE *uri)
{
    int idx = 0;
    BOOLEAN is_valid = FALSE;
    int safec_ret_status = EOK;
    VWSS_TRANSCODER_CONFIG *transcoder_config = NULL;

    VWSS_LOG_FN_ENTRY();
    transcoder_config = VWSS_TRANSCODE_GetTranscoderConfig();

    if ((uri == NULL) || (transcoder_config == NULL))
    {
        VWSS_LOG_ERROR(("VWSS_TRANSCODE_IsValidTranscoderProfile Invalid params"));
        return is_valid;
    }

    VWSS_LOG_INFO(("VWSS_TRANSCODE_IsValidTranscoderProfile uri [%s]", uri));

    for (idx = 0; idx < transcoder_config->num_profiles; idx++)
    {
        VWSS_LOG_INFO(("VWSS_TRANSCODE_IsValidTranscoderProfile id [%s]",
            transcoder_config->profiles[idx].profile_name));

        if (ERR_IS_OK(strcmp_s((const char *)f_vwss_transcoder_config.profiles[idx].profile_name,
            VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH, (const char *)uri, &safec_ret_status))
            && (!safec_ret_status))
        {
            is_valid = TRUE;
            break;
        }
    }

    VWSS_LOG_INFO(("VWSS_TRANSCODE_IsValidTranscoderProfile return [%s]",
        (is_valid == TRUE)?"TRUE":"FALSE"));
    VWSS_LOG_FN_EXIT(is_valid);
    return is_valid;
}

static SYSTEM_STATUS ReadTranscodingConfig(void)
{
    SYSTEM_STATUS   ret_status = VWSS_API_STATUS_ERROR;
    SYSTEMCONFIG_HANDLE     config_handle = SYSTEMCONFIG_HANDLE_INVALID;
    uint32_t    uri_prefix_length = VWSS_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH;

    VWSS_LOG_FN_ENTRY();

    do
    {
        /* Init System Config */
        if (SYSTEMCONFIG_Init() != SYSTEMCONFIG_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Cannot Init System config !!!!"));
            break;
        }
        /* Open Config File */
        if (SYSTEMCONFIG_OpenFile(VWSS_TRANSCODING_CONFIG_FILE, &config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Cannot open %s config file", VWSS_TRANSCODING_CONFIG_FILE));
            break;
        }
        /* Read the download uri prefix */
        if (SYSTEMCONFIG_GetStringValue(
                                config_handle,
                                VWSS_TRANSCODING_CONF_SECTION_NAME,
                                VWSS_TRANSCODING_CONFIG_CONTENT_TRANSFER_URI_PREFIX_ITEM,
                                (uint32_t*)&uri_prefix_length,
                                (char *)&f_vwss_transcoder_config.content_transfer.uri_prefix) != SYSTEMCONFIG_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Cannot read transcoded download uri prefix"));
            break;
        }

        /* Read the download uri port number */
        if (SYSTEMCONFIG_GetIntegerValue(
                                    config_handle,
                                    VWSS_TRANSCODING_CONF_SECTION_NAME,
                                    VWSS_TRANSCODING_CONFIG_CONTENT_TRANSFER_PORT_NUMBER,
                                    (uint32_t*)&f_vwss_transcoder_config.content_transfer.port_no) != SYSTEMCONFIG_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Cannot read port num"));
            break;
        }

        /* Read the recorded Content streaming uri prefix */
        if (SYSTEMCONFIG_GetStringValue(
                                config_handle,
                                VWSS_TRANSCODING_CONF_SECTION_NAME,
                                VWSS_TRANSCODING_CONFIG_CONTENT_STREAMING_URI_PREFIX_ITEM,
                                (uint32_t*)&uri_prefix_length,
                                (char *)&f_vwss_transcoder_config.content_streaming.uri_prefix) != SYSTEMCONFIG_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Cannot read transcoder uri prefix"));
            break;
        }
        /* Read the recorded Content streaming uri port number */
        if (SYSTEMCONFIG_GetIntegerValue(
                                    config_handle,
                                    VWSS_TRANSCODING_CONF_SECTION_NAME,
                                    VWSS_TRANSCODING_CONFIG_CONTENT_STREAMING_PORT_NUMBER,
                                    (uint32_t*)&f_vwss_transcoder_config.content_streaming.port_no) != SYSTEMCONFIG_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Cannot read port num"));
            break;
        }

        /* Reset the uri length to the default max value to fit the Subtitle URL */
        uri_prefix_length = VWSS_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH;
        if (SYSTEMCONFIG_GetStringValue(
                                config_handle,
                                VWSS_TRANSCODING_CONF_SECTION_NAME,
                                VWSS_TRANSCODING_CONFIG_SUBTITLE_QUERY_URI_PREFIX_ITEM,
                                (uint32_t*)&uri_prefix_length,
                                (char *)&f_vwss_transcoder_config.subtitle_config.transcode_uri_prefix) != SYSTEMCONFIG_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Cannot read Subtitle uri prefix"));
            break;
        }

        /* Read the Subtitle uri port number */
        if (SYSTEMCONFIG_GetIntegerValue(
                                    config_handle,
                                    VWSS_TRANSCODING_CONF_SECTION_NAME,
                                    VWSS_TRANSCODING_CONFIG_SUBTITLE_QUERY_PORT_NUMBER,
                                    (uint32_t*)&f_vwss_transcoder_config.subtitle_config.transcode_port_no) != SYSTEMCONFIG_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Cannot read Subtitle port num"));
            break;
        }

        /* Reset the uri length to the default max value to fit the Subtitle URL */
        uri_prefix_length = VWSS_TRANSCODING_CONF_URI_PREFIX_MAX_LENGTH;
        if (SYSTEMCONFIG_GetStringValue(
                                config_handle,
                                VWSS_TRANSFER_CONF_SECTION_NAME,
                                VWSS_TRANSFER_CONFIG_SUBTITLE_QUERY_URI_PREFIX_ITEM,
                                (uint32_t*)&uri_prefix_length,
                                (char *)&f_vwss_transcoder_config.subtitle_config.transfer_uri_prefix) != SYSTEMCONFIG_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Cannot read transfer Subtitle uri prefix"));
            break;
        }

        /* Read the Subtitle uri port number */
        if (SYSTEMCONFIG_GetIntegerValue(
                                    config_handle,
                                    VWSS_TRANSFER_CONF_SECTION_NAME,
                                    VWSS_TRANSFER_CONFIG_SUBTITLE_QUERY_PORT_NUMBER,
                                    (uint32_t*)&f_vwss_transcoder_config.subtitle_config.transfer_port_no) != SYSTEMCONFIG_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Cannot read transfer Subtitle port num"));
            break;
        }
#ifdef ENABLE_LIVE_STREAMING
        if (SYSTEMCONFIG_GetStringValue(
                                    config_handle,
                                    VWSS_TRANSCODING_CONF_SECTION_NAME,
                                    VWSS_TRANSCODING_CONFIG_LIVE_STREAMING_URI_PREFIX_ITEM,
                                    (uint32_t*)&uri_prefix_length,
                                    (char *)&f_vwss_transcoder_config.content_live_streaming.uri_prefix) != SYSTEMCONFIG_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Cannot read live streaming uri prefix"));
            break;
        }
        if (SYSTEMCONFIG_GetIntegerValue(
                                    config_handle,
                                    VWSS_TRANSCODING_CONF_SECTION_NAME,
                                    VWSS_TRANSCODING_CONFIG_LIVE_STREAMING_PORT_NUMBER,
                                    (uint32_t*)&f_vwss_transcoder_config.content_live_streaming.port_no) != SYSTEMCONFIG_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Cannot read live streaming port num"));
            break;
        }
#endif /* ENABLE_LIVE_STREAMING */

        /* Close Config File */
        if (SYSTEMCONFIG_CloseFile(config_handle) != SYSTEMCONFIG_STATUS_OK)
        {
            VWSS_LOG_ERROR(("Failed to close %s config file", VWSS_TRANSCODING_CONFIG_FILE));
            break;
        }
        ret_status  = VWSS_API_STATUS_OK;

        SYSTEMCONFIG_Term();

    }while(0);

    VWSS_LOG_FN_EXIT(ret_status);
    return ret_status;
}

/******************************************************************************
 *  Function Name : VWSS_Transcode_ParseUri
 *****************************************************************************/
 /*!
 *  \brief          to extract the details specific to the container from the URI.
 *
 *  param[in] uri - uri fromwhich the details are needed.
 *  param[out] extract - uri details
 *
 *  Returns #OK, NOT_OK
 *
 *****************************************************************************/
SYSTEM_STATUS VWSS_Transcode_ParseUri(UBYTE *uri,
                            VWSS_URI_EXTRACT *extract)
{
    SYSTEM_STATUS  status = VWSS_API_STATUS_ERROR;
    int i = 0;

    VWSS_LOG_FN_ENTRY();

    if((uri != NULL) && (extract != NULL))
    {
        /* List of URI parsers one parser per container type */
        VWSS_PARSE_URI    uri_parsers[] =
        {
            VWSSPlannerPluginParseUri, /* PVR Container Uri Parser */
            VWSSTunerPluginParseUri,
            NULL
        };

        /* Try till one Parser successfully parses the URI */
        while ((uri_parsers[i] != NULL) && (status != VWSS_API_STATUS_OK))
        {
            status = uri_parsers[i](uri, extract);
            i++;
        }
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS VWSSPlannerPluginParseUri(UBYTE *uri,
                                        VWSS_URI_EXTRACT *extract)
{
    SYSTEM_STATUS  status = VWSS_API_STATUS_ERROR;
    int i = 0;

    VWSS_LOG_FN_ENTRY();

    /* List of URI Parsers */
    VWSS_PARSE_URI    uri_parsers[] =
    {
#ifdef ENABLE_CONTENT_STREAMING
        VWSSPlannerPluginParseContentStreamingUri, /* Recorded Content Streaming URI Parser */
#endif /* ENABLE_CONTENT_STREAMING */
#ifdef ENABLE_SYNC_AND_GO
        VWSSPlannerPluginParseSyncAndGoUri,
#endif
        NULL
    };

    /* Try till one of the parser successfully completes parsing of the given uri. */
    while ((uri_parsers[i] != NULL) && (status != VWSS_API_STATUS_OK))
    {
        status = uri_parsers[i](uri, extract);
        i++;
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS VWSSTunerPluginParseUri(UBYTE *uri,
                                           VWSS_URI_EXTRACT *extract)
{
    SYSTEM_STATUS  status = VWSS_API_STATUS_ERROR;
    char temp_buffer[VWSS_TRANSCODING_URI_PARSER_BUFFER_LENGTH] = {0};
    char *temp_ptr = NULL;
    char *uri_parser = NULL;
    int i = 0;
    VWSS_TRANSCODER_CONFIG *transcoder_config = NULL;
    ULONG nw_id = 0;
    ULONG ts_id = 0;
    ULONG ser_id = 0;
    IP_VERSION version = 0;
    UBYTE temp[MAX_IP_ADDR_LEN]  = {0};

    VWSS_LOG_FN_ENTRY();

    transcoder_config = VWSS_TRANSCODE_GetTranscoderConfig();

    if (uri != NULL)
    {
        VWSS_LOG_INFO(("VWSSTunerPluginParseUri : %s \n", uri));

        uri_parser  = (char *)uri;

        do
        {
            if(ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp, &version) != OK)
            {
                VWSS_LOG_ERROR(("VWSSTunerPluginParseUri Getting IP Address Failed \n"));
                break;
            }
            else
            {
                if (version == IP_VERSION_IPV4)
                {
                    sprintf((char *)temp_buffer, "%d.%d.%d.%d", temp[0],temp[1],temp[2],temp[3]);
                }
                else
                {
                    /* Need to modify this to support IPV6 when ENGAPIStorageGetIPParameter()
                                    starts supporting IPV6 */
                    VWSS_LOG_ERROR(("IPv6 IP address not supported for now !!!\n"));
                    break;
                }
            }

            /* 1. URL Scheme verification */
            temp_ptr = strstr((char *)uri_parser, VWSS_LIVE_STREAMING_URL_SCHEME);

            if (temp_ptr != uri_parser)
            {
                VWSS_LOG_ERROR(("VWSSTunerPluginParseUri : URL Scheme Mismatch \n"));
                break;
            }
            uri_parser += strlen (VWSS_LIVE_STREAMING_URL_SCHEME);

            /* 2. IP Address verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {

                VWSS_LOG_ERROR(("VWSSTunerPluginParseUri : IP ADDRESS Mismatch \n"));
                break;
            }

            uri_parser += strlen (temp_buffer);

            /* 3. IP Address:Port No delimiter Verification */
            if (*uri_parser != ':')
            {

                VWSS_LOG_ERROR(("VWSSTunerPluginParseUri : IP ADDRESS: Port delimiter Mismatch \n"));
                break;
            }
            uri_parser += 1;

            sprintf (temp_buffer, "%lu/", transcoder_config->content_live_streaming.port_no);
            /* 4. Port No Verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                VWSS_LOG_ERROR(("VWSSTunerPluginParseUri : Port No. Mismatch PORT[%s] \n",temp_buffer));
                break;
            }
            uri_parser += strlen (temp_buffer);

            /* 5. URI Prefix Verification */
            temp_ptr = strstr((char *)uri_parser, (char *)transcoder_config->content_live_streaming.uri_prefix);
            if (temp_ptr != uri_parser)
            {

                VWSS_LOG_ERROR(("VWSSTunerPluginParseUri : Transcode URI Prefix Mismatch \n"));
                break;
            }
            uri_parser += strlen ((char *)transcoder_config->content_live_streaming.uri_prefix);
            if (extract == NULL)
            {
                status = VWSS_API_STATUS_OK;
                break;
            }


            sprintf (temp_buffer, "/CHAN");
            /* 6. PVR Verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                VWSS_LOG_ERROR(("VWSSTunerPluginParseUri : PVR: Missing or Misplaced \n"));
                break;
            }

            uri_parser += strlen (temp_buffer);

            if (extract == NULL)
            {
                status = VWSS_API_STATUS_OK;
                break;
            }

            /* 7. Folder Name extraction */

            temp_ptr = strstr((char *)uri_parser, ":");
            /* Extract folder name and ID */
            if ((temp_ptr == NULL) || ((((ULONG)temp_ptr) - ((ULONG)uri_parser)) >= VWSS_TRANSCODING_URI_PARSER_BUFFER_LENGTH))
            {
                VWSS_LOG_ERROR(("VWSSTunerPluginParseUri : Unknown Program Name \n"));
                break;
            }
            uri_parser += 1;

            if (sscanf(uri_parser, "%hx.%hx.%hx",(short unsigned int *)&nw_id,
                                               (short unsigned int *)&ts_id,
                                               (short unsigned int *)&ser_id) == 3)
            {
                extract->extract.live_streaming.nw_id = nw_id;
                extract->extract.live_streaming.ts_id = ts_id;
                extract->extract.live_streaming.ser_id = ser_id;

                VWSS_LOG_INFO(("VWSSTunerPluginParseUri : service triplet from URI : %d %d %d \n",
                                extract->extract.live_streaming.nw_id,
                                extract->extract.live_streaming.ts_id,
                                extract->extract.live_streaming.ser_id));

            }
            else
            {
                VWSS_LOG_ERROR(("VWSSTunerPluginParseUri : Failed to fetch service triplet from URI \n"));
                break;

            }


            temp_ptr = strstr((char *)uri_parser, ".");
            if (temp_ptr == NULL)
            {
                break;
            }
            uri_parser = temp_ptr+1;
            temp_ptr = strstr((char *)uri_parser, ".");
            if (temp_ptr == NULL)
            {
                break;
            }

            uri_parser = temp_ptr+1;
            /* :2207:Profile_AVC_BP_L4_AAC_ADTS_HE_400x224_25FPS_16X9_1024Kbps.ts*/
            temp_ptr = strstr((char *)uri_parser, ":");
            if (temp_ptr == NULL)
            {
                break;
            }
            uri_parser = temp_ptr+1;


            /* 8. Profile name extraction */
            temp_ptr = strstr((char *)uri_parser, ".ts");

            /* Extract folder name and ID */
            if ((temp_ptr == NULL) || ((((ULONG)temp_ptr) - ((ULONG)uri_parser)) >= VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH))
            {

                VWSS_LOG_ERROR(("VWSSTunerPluginParseUri : Unknown Profile Name \n"));
                break;
            }
            /* Convert Profile name to Profile ID */
            for (i=0;i<transcoder_config->num_profiles;i++)
            {

                if (strncmp(uri_parser,
                            (char *)transcoder_config->profiles[i].profile_name,
                            strlen((char *)transcoder_config->profiles[i].profile_name)) == 0)
                {
                    extract->extract.live_streaming.profile_id = transcoder_config->profiles[i].profile_id;
                    break;
                }
            }

            if (i>=transcoder_config->num_profiles)
            {

                VWSS_LOG_ERROR(("VWSSTunerPluginParseUri : Unknown Profile Name 1 \n"));
                break;
            }

            extract->uri_type       = VWSS_TUNER_URI_TYPE_LIVE_STREAMING;
            extract->container_type = VWSS_CONTAINER_TYPE_TUNER;

            status = VWSS_API_STATUS_OK;
        }while (0);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS VWSSPlannerPluginParseSyncAndGoUri(UBYTE *uri,
                                                  VWSS_URI_EXTRACT *extract)
{
    SYSTEM_STATUS  status = VWSS_API_STATUS_ERROR;
    char temp_buffer[VWSS_TRANSCODING_URI_PARSER_BUFFER_LENGTH] = {0};
    char *temp_ptr = NULL;
    char *uri_parser = NULL;
    int i = 0;
    VWSS_TRANSCODER_CONFIG *transcoder_config = NULL;
    IP_VERSION version = 0;
    UBYTE temp[MAX_IP_ADDR_LEN]  = {0};

    VWSS_LOG_FN_ENTRY();

    transcoder_config = VWSS_TRANSCODE_GetTranscoderConfig();

    if (uri != NULL)
    {
        VWSS_LOG_INFO(("VWSSPlannerPluginParseSyncAndGoUri URI [%s]", uri));


        /* http://ip_addr:port<Read from cofig>/uri_prefix<Read from cofig>/PVR:foldername<maps to prog_id>:profile<profilenameString>.ts */
        uri_parser  = (char *)uri;
        do
        {
            if(ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp, &version) != OK)
            {
                VWSS_LOG_ERROR(("VWSSTunerPluginParseUri Getting IP Address Failed \n"));
                break;
            }
            else
            {
                if (version == IP_VERSION_IPV4)
                {
                    sprintf((char *)temp_buffer, "%d.%d.%d.%d", temp[0],temp[1],temp[2],temp[3]);
                }
                else
                {
                    /* Need to modify this to support IPV6 when ENGAPIStorageGetIPParameter()
                                    starts supporting IPV6 */
                    VWSS_LOG_ERROR(("IPv6 IP address not supported for now !!!\n"));
                    break;
                }
            }

            /* 1. Sync And Go URL Scheme verification */
            temp_ptr = strstr((char *)uri_parser, VWSS_CONTENT_TRANSFER_URL_SCHEME);

            if (temp_ptr != uri_parser)
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseSyncAndGoUri URL Scheme Mismatch\n"));
                break;
            }
            uri_parser += strlen (VWSS_CONTENT_TRANSFER_URL_SCHEME);

            /* 2. IP Address verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseSyncAndGoUri IP ADDRESS Mismatch\n"));
                break;
            }

            uri_parser += strlen (temp_buffer);

            /* 3. IP Address:Port No delimiter Verification */
            if (*uri_parser != ':')
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseSyncAndGoUri IP ADDRESS: Port delimiter Mismatch\n"));
                break;
            }
            uri_parser += 1;

            sprintf (temp_buffer, "%lu/", transcoder_config->content_transfer.port_no);
            /* 4. Sync and GO Port No Verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseSyncAndGoUri Port No. Mismatch\n"));
                break;
            }
            uri_parser += strlen (temp_buffer);

            /* 5. Sync and GO URI Prefix Verification */
            temp_ptr = strstr((char *)uri_parser, (char *)transcoder_config->content_transfer.uri_prefix);
            if (temp_ptr != uri_parser)
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseSyncAndGoUri Transcode URI Prefix Mismatch\n"));
                break;
            }
            uri_parser += strlen ((char *)transcoder_config->content_transfer.uri_prefix);

            sprintf (temp_buffer, "/pvr:");
            /* 6. PVR Verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseSyncAndGoUri /PVR: Missing or Misplaced\n"));
                break;
            }
            uri_parser += strlen (temp_buffer);

            if (extract == NULL)
            {
                status = VWSS_API_STATUS_OK;
                break;
            }

            /* 7. Folder Name extraction */

            temp_ptr = strstr((char *)uri_parser, ":");
            /* Extract folder name and ID */
            if ((temp_ptr == NULL) || ((((ULONG)temp_ptr) - ((ULONG)uri_parser)) >= VWSS_TRANSCODING_URI_PARSER_BUFFER_LENGTH))
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseSyncAndGoUri Unknown Program Name\n"));
                break;
            }

            /* Copy Folder Name  */
            strncpy(temp_buffer, uri_parser, (((ULONG)temp_ptr) - ((ULONG)uri_parser)));
            temp_buffer[(((ULONG)temp_ptr) - ((ULONG)uri_parser))] = 0;

            /* Convert Folder name to Program ID */
            if ((temp_buffer[0] == 'P') || (temp_buffer[0] == 'R'))
            {
                extract->extract.content_transfer.program_id = strtoul(&temp_buffer[1],NULL, 16);
            }
            else
            {
                extract->extract.content_transfer.program_id = strtoul(&temp_buffer[0],NULL, 16);
            }

            VWSS_LOG_INFO(("VWSSPlannerPluginParseSyncAndGoUri Program id %u\n",
                            extract->extract.content_transfer.program_id));

            uri_parser = temp_ptr + 1;

            /* 8. Profile name extraction */
            temp_ptr = strstr((char *)uri_parser, ".ts");

            /* Extract folder name and ID */
            if ((temp_ptr == NULL) || ((((ULONG)temp_ptr) - ((ULONG)uri_parser)) >= VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH))
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseSyncAndGoUri Unknown Profile Name\n"));
                break;
            }
            for (i=0;i<transcoder_config->num_profiles;i++)
            {
                if (strncmp(uri_parser,
                            (char *)transcoder_config->profiles[i].profile_name,
                            strlen((char *)transcoder_config->profiles[i].profile_name)) == 0)
                {
                    break;
                }
            }

            if (i>=transcoder_config->num_profiles)
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseSyncAndGoUri Unknown Profile Name\n"));
                break;
            }

            extract->uri_type       = VWSS_PVR_URI_TYPE_CONTENT_TRANSFER;
            extract->container_type = VWSS_CONTAINER_TYPE_PVR;

            status = VWSS_API_STATUS_OK;
        }while (0);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}

static SYSTEM_STATUS VWSSPlannerPluginParseContentStreamingUri(UBYTE *uri,
                                        VWSS_URI_EXTRACT *extract)
{
    SYSTEM_STATUS  status = VWSS_API_STATUS_ERROR;
    char temp_buffer[VWSS_TRANSCODING_URI_PARSER_BUFFER_LENGTH] = {0};
    char *temp_ptr = NULL;
    char *uri_parser = NULL;
    int i = 0;
    VWSS_TRANSCODER_CONFIG *transcoder_config = NULL;
    IP_VERSION version = 0;
    UBYTE temp[MAX_IP_ADDR_LEN]  = {0};

    VWSS_LOG_FN_ENTRY();

    transcoder_config = VWSS_TRANSCODE_GetTranscoderConfig();

    if (uri != NULL)
    {
        VWSS_LOG_INFO(("VWSSPlannerPluginParseContentStreamingUri %s\n", uri));

        /* http://ip_addr:port<Read from cofig>/uri_prefix<Read from cofig>/PVR:foldername<maps to prog_id>:profile<profilenameString>.ts */
        uri_parser  = (char *)uri;
        do
        {
            if(ENGAPIStorageGetIPParameter(IP_PARAMETER_ADDRESS, temp, &version) != OK)
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseContentStreamingUri Getting IP Address Failed \n"));
                break;
            }
            else
            {
                if (version == IP_VERSION_IPV4)
                {
                    sprintf((char *)temp_buffer, "%d.%d.%d.%d", temp[0],temp[1],temp[2],temp[3]);
                }
                else
                {
                    /* Need to modify this to support IPV6 when ENGAPIStorageGetIPParameter()
                                    starts supporting IPV6 */
                    VWSS_LOG_ERROR(("IPv6 IP address not supported for now !!!\n"));
                    break;
                }
            }

            /* 1. URL Scheme verification */
            temp_ptr = strstr((char *)uri_parser, VWSS_CONTENT_STREAMING_URL_SCHEME);

            if (temp_ptr != uri_parser)
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseContentStreamingUri URL Scheme Mismatch\n"));
                break;
            }
            uri_parser += strlen (VWSS_CONTENT_STREAMING_URL_SCHEME);

            /* 2. IP Address verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseContentStreamingUri IP ADDRESS Mismatch\n"));
                break;
            }

            uri_parser += strlen (temp_buffer);

            /* 3. IP Address:Port No delimiter Verification */
            if (*uri_parser != ':')
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseContentStreamingUri IP ADDRESS: Port delimiter Mismatch\n"));
                break;
            }
            uri_parser += 1;

            sprintf (temp_buffer, "%lu/", transcoder_config->content_streaming.port_no);
            /* 4. Port No Verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseContentStreamingUri Port No. Mismatch\n"));
                break;
            }
            uri_parser += strlen (temp_buffer);

            /* 5. URI Prefix Verification */
            temp_ptr = strstr((char *)uri_parser, (char *)transcoder_config->content_streaming.uri_prefix);
            if (temp_ptr != uri_parser)
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseContentStreamingUri Transcode URI Prefix Mismatch\n"));
                break;
            }
            uri_parser += strlen ((char *)transcoder_config->content_streaming.uri_prefix);

            sprintf (temp_buffer, "/pvr:");
            /* 6. PVR Verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseContentStreamingUri /PVR: Missing or Misplaced\n"));
                break;
            }

            uri_parser += strlen (temp_buffer);


            if (extract == NULL)
            {
                status = VWSS_API_STATUS_OK;
                break;
            }

            /* 7. Folder Name extraction */

            temp_ptr = strstr((char *)uri_parser, ":");
            /* Extract folder name and ID */
            if ((temp_ptr == NULL) || ((((ULONG)temp_ptr) - ((ULONG)uri_parser)) >= VWSS_TRANSCODING_URI_PARSER_BUFFER_LENGTH))
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseContentStreamingUri Unknown Program Name\n"));
                break;
            }

            /* Copy Folder Name  */
            strncpy(temp_buffer, uri_parser, (((ULONG)temp_ptr) - ((ULONG)uri_parser)));
            temp_buffer[(((ULONG)temp_ptr) - ((ULONG)uri_parser))] = 0;

            /* Convert Folder name to Program ID */
            /* CQ 1755561: Streaming will not happen till NVRAM clear in a particular scenario. */
            if ((temp_buffer[0] == 'P') || (temp_buffer[0] == 'R'))
            {
                extract->extract.content_streaming.program_id = strtoul(&temp_buffer[1],NULL, 16);
            }
            else
            {
                extract->extract.content_streaming.program_id = strtoul(&temp_buffer[0],NULL, 16);
            }

            VWSS_LOG_INFO(("VWSSPlannerPluginParseContentStreamingUri Program id %u\n",
                            extract->extract.content_streaming.program_id));

            uri_parser = temp_ptr + 1;

            /* 8. Profile name extraction */
            temp_ptr = strstr((char *)uri_parser, ".ts");

            /* Extract folder name and ID */
            if ((temp_ptr == NULL) || ((((ULONG)temp_ptr) - ((ULONG)uri_parser)) >= VWSS_TRANSCODER_PROFILE_NAME_MAX_LENGTH))
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseContentStreamingUri Unknown Profile Name\n"));
                break;
            }

            /* Convert Profile name to Profile ID */
            for (i=0;i<transcoder_config->num_profiles;i++)
            {
                if (strncmp(uri_parser,
                            (char *)transcoder_config->profiles[i].profile_name,
                            strlen((char *)transcoder_config->profiles[i].profile_name)) == 0)
                {
                    extract->extract.content_streaming.profile_id = transcoder_config->profiles[i].profile_id;
                    break;
                }
            }

            if (i>=transcoder_config->num_profiles)
            {
                VWSS_LOG_ERROR(("VWSSPlannerPluginParseContentStreamingUri Unknown Profile Name\n"));
                break;
            }

            extract->uri_type       = VWSS_PVR_URI_TYPE_CONTENT_STREAMING;
            extract->container_type = VWSS_CONTAINER_TYPE_PVR;

            status = VWSS_API_STATUS_OK;
        }while (0);
    }

    VWSS_LOG_FN_EXIT(status);
    return status;
}


