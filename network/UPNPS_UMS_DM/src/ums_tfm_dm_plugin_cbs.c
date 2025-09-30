/*****************************************************************************
*  Copyright (c) 2013  : CISCO Video Technologies Ltd
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Content Streaming And Transcoding
*  Task/Module Name       : UMS Data Manager, Transform Plugin
*  File Name              : ums_tfm_dm_plugin_cbs.c
*  Author                 : Suresh Gani
*  Originated             :
*
*  Description            : This source file contains Transform Plugin
                            module implementation, which implements all Transcoding
                            feature UMS callbacks.
******************************************************************************
*  Last Modification  (Ref. ClearCase for Modification History)
*  -------------------------------------------------------
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "type.h"
#include "ucos.h"
#include "systemtime.h"

#include "apitype.h"
#include "apievent.h"
#include "api_upnp.h"
#include "api_cmm.h"
#include "apixdbg.h"
#include "apirtc.h"
#include "rtc.h"

#include "tv_core.h"
#include "coredbg.h"
#include "enqutils.h"
#include "coretask.h"
#include "upnp_mgr.h"

#include "pcdbif_ext.h"
#include "pcdbif.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_dm_mw_if.h"

/* UMS */
#include "ums_cds.h"
#include "ums_cds_callbacks.h"
#include "ums_fmt.h"

/* UMS_DM */
#include "ums_dm.h"
#include "ums_dm_init_handler.h"
#include "ums_dm_planner_plugin.h"
#include "ums_dm_planner_plugin_int.h"
#include "ums_tfm.h"
#include "ums_tfm_dm_plugin.h"
#include "ums_tfm_dm_plugin_cbs.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

/*******************************************************************************
    Function pointer declaration used for passing Response set routines of UMS
********************************************************************************/
typedef SYSTEM_STATUS (*UMS_Transfm_RespFunc)(void *request_handle,
                                         struct UMS_TFM_TransformList *transform_list,
                                         UMS_TFM_FreeResp free_cb,
                                         uint32_t upnp_error_code);

typedef STATUS (*UMS_TFM_DM_Get_Rec_Prog_Id_Cb)(void *req_data,
                                                ULONG req_indx,
                                                XPROGRAM_ID *prog_id);

static UMS_TFM_DM_STATUS GetAllTransforms(void *request_handle,
                                            UMS_Transfm_RespFunc Tfm_RespFunc);
static SYSTEM_STATUS MapTfm_Status_To_Ums(UMS_TFM_DM_STATUS status);

static bool IsResourceObjectValid(UMS_CDS_OBJECT_HANDLE object,
                                    UMS_DM_PLANNER_PLUGIN_OBJECT **object_handle);
static UMS_TFM_DM_STATUS GetObjectIDFromTfmResource(const struct UMS_TFM_ResourceDesc *resource_array,
                                            ULONG num_resources,
                                            ULONG  *object_id);
static bool IsTransformSupported(const char *transform_name);



/* master variable */
extern UMS_TFM_DM_PLUGIN_MASTER g_tfm_plugin_master;
/* Global list handler to control SYNC and GO feature enable/diable */
extern struct UMS_TFM_Callbacks  g_transform_cbs;

/* The parameters supported and exposed for Transcoding feature */
extern const char *f_param_HorizontalSize;
extern const char *f_param_VerticalSize;
extern const char *f_param_OutputVideoMimeExtendedType;
extern const char *f_param_OutputMimeExtendedType;
extern const char *f_param_OutputAudioMimeExtendedType;
extern const char *f_param_Aspectratio;
extern const char *f_param_VideoFrameRate;
extern const char *f_param_bitRateEncoding;
extern const char *f_param_TargetBitrate;
extern const char *f_param_MinBitrate;
extern const char *f_param_MaxBitrate;

typedef struct _transcode_item_data
{
    ULONG rec_prog_id;
    ULONG tfm_state;
    xuint64_t tfm_size;
    ULONG tfm_percentage;
    ULONG error_reason;
    UBYTE *progress_msg;
}TRANSCODE_ITEM_DATA;

/* transcode res id length in bytes */
#define TFM_MAX_RES_ID_LEN                  (45)

#define TFM_MAX_PROGRESS_MSG_LEN            (64)

/* Timeour used for searching on a transcode id */
#define TFM_TRANS_RESULT_SEARCH_TIMEOUT     (500) /* 5 sec */
/* Transform properties */
#define UMS_TFM_DM_DATA_TRANSFER_RATE_STRING        "Mbps"
#define UMS_TFM_DM_CONVERT_BITRATE_MBPS_TO_BPS             (1024*1024) /* 1Mpbs Supported */

/*******************************************************************************
 *  @func   GetAllTransforms
 *  @brief Function gets all transforms from CORE, and send to UMS through respective
            action callbacks
 *  @param[in] request_handle - request_handle, which is used sending the response back.
 *  @param[in] Tfm_RespFunc - Transform callback pointer.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS GetAllTransforms(void *request_handle, UMS_Transfm_RespFunc Tfm_RespFunc)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    struct UMS_TFM_TransformList *tfms_list = NULL;

    UMS_TFM_DM_FUNC_ENTRY();

    /* get transforms list which is populated already during tfm plugin init */
    tfms_list = UMS_TFM_DM_GetTransformsList();

    if(NULL != tfms_list)
    {
        /* send success response to UMS */
        if(UMS_TFM_STATUS_OK == Tfm_RespFunc((void *)request_handle, tfms_list, NULL, UMS_DM_SOAP_E_ACTION_SUCCESS))
        {
            status = UMS_TFM_DM_STATUS_OK;
        }
        else
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Not able to send reponse to UMS, failed !"));
        }
    }
    else
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,__FUNCTION__,"transform list is empty !"));
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func   MapTfm_Status_To_Ums
 *  @brief Function maps UMS Transform Plugin status to UMS status
 *  @param[in] status - Transform Plugin status.
 *  @param[out] ret_status - UMS status.

 *  @retval #void
********************************************************************************/
static SYSTEM_STATUS MapTfm_Status_To_Ums(UMS_TFM_DM_STATUS status)
{
    SYSTEM_STATUS ret_status;
    switch(status)
    {
        case UMS_TFM_DM_STATUS_OK:
            ret_status = UMS_TFM_STATUS_OK;
            break;

        case UMS_TFM_DM_STATUS_INVALID_PARAM:
            ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
            break;

        case UMS_TFM_DM_STATUS_FAILED:
        default:
            ret_status = UMS_TFM_STATUS_FAILED;
        break;
    }
    return ret_status;
}

/*******************************************************************************
 *  @func   IsResourceObjectValid
 *  @brief Check the resource object is valid, if valid sends back cds planner
                                            object handle
 *  @param[in] object - cds object handle.
 *  @param[out] object_handle - CDS Planner object handle.

 *  @retval #true/false
********************************************************************************/
static bool IsResourceObjectValid(UMS_CDS_OBJECT_HANDLE object,
                                            UMS_DM_PLANNER_PLUGIN_OBJECT **object_handle)
{
    bool isObjectValid = false;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;

    if((object != UMS_CDS_NULL_OBJECT_HANDLE) && (NULL != obj_handle) &&
                                                    (true == IsValidObjectHandle(obj_handle)))
    {
        isObjectValid = true;
        *object_handle = obj_handle;
    }

    return (isObjectValid);
}

/*******************************************************************************
 *  @func   GetObjectIDFromTfmResource
 *  @brief Reads all resource objects. right now only one object transcoding is
            supported per request
 *  @param[in] resource_array - resource objects array.
 *  @param[in] num_resources - number of resources
 *  @param[out] object_id - object id.

 *  @retval #UMS_TFM_DM_STATUS_FAILED
            #UMS_TFM_DM_STATUS_OK
            #UMS_TFM_DM_STATUS_INVALID_PARAM
********************************************************************************/
static UMS_TFM_DM_STATUS GetObjectIDFromTfmResource(
                                                const struct UMS_TFM_ResourceDesc *resource_array,
                                                ULONG num_resources,
                                                ULONG  *object_id)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle = NULL;

    UMS_TFM_DM_FUNC_ENTRY();

    /* a single resource transcoding supported now */
    /* check whether this object is of PVR. EPG and TUNER objects are not supported */
    if(true == IsResourceObjectValid(resource_array->object, &object_handle))
    {
        /* copy object id */
        *object_id = object_handle->program_id;
        status = UMS_TFM_DM_STATUS_OK;
    }
    else
    {
        status = UMS_TFM_DM_STATUS_NO_SUCH_OBJECT;
        /* object is invalid, so we fail the action here */
    }

    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"object_id = %d", *object_id));

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func   ConvertOutputVideoMimeTypeToInt
 *  @brief converts string value to an integer value.
 *  @param[in] value_str - transform settings param value.
 *  @param[out] value - value in integer format.

 *  @retval #NOT_OK/OK
********************************************************************************/
static STATUS ConvertOutputVideoMimeTypeToInt(const char *value_str, ULONG *value)
{
    STATUS status = OK;

    if(!strcmp(value_str, VIDEO_MIME_TYPE_STRING))
    {
        *value = TRANSCODER_PROF_VIDEO_ENCODING_FORMAT_MPEG4_AVC;
    }
    else
    {
        status = NOT_OK;
    }

    return (status);
}

/*******************************************************************************
 *  @func   ConvertOutputAudioMimeTypeToInt
 *  @brief converts string value to an integer value.
 *  @param[in] value_str - transform settings param value.
 *  @param[out] value - value in integer format.

 *  @retval #NOT_OK/OK
********************************************************************************/
static STATUS ConvertOutputAudioMimeTypeToInt(const char *value_str, ULONG *value)
{
    STATUS status = OK;

    if(!strcmp(value_str, AUDIO_MIME_TYPE_STRING))
    {
        *value = TRANSCODER_PROF_AUDIO_ENCODING_AAC_ADTS;
    }
    else
    {
        status = NOT_OK;
    }

    return (status);
}

/*******************************************************************************
 *  @func   ConvertBitRateEncTypeStringToInt
 *  @brief Function maps bit rate value to integer value
 *  @param[in] container_type - conainer type of the media.
 *  @param[out] mime_type_str - mime type string holder.

 *  @retval #OK/NOT_OK
********************************************************************************/
static STATUS ConvertBitRateEncTypeStringToInt(const char *bit_rate_string, ULONG *value)
{
    STATUS status = OK;

    if(!strcmp(bit_rate_string, CONSTANT_BIT_RATE))
    {
            *value = TRANSCODER_PROF_BIT_RATE_CONSTANT;
    }
    else if(!strcmp(bit_rate_string, VARIABLE_BIT_RATE))
    {
        *value = TRANSCODER_PROF_BIT_RATE_VARIABLE;
    }
    else
    {
        status = NOT_OK;
    }

    return (status);
}

/*******************************************************************************
 *  @func   ReadTransformsParams
 *  @brief Reads all transform parameters.
 *  @param[in] tfm_settings - transform settings.
 *  @param[out] profile - profile.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS ReadTransformsParams(const struct UMS_TFM_Setting *tfm_settings,
                                                  UMS_DM_TRANSCODER_PROFILE  *profile)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    struct UMS_TFM_Parameter *params_arr = (struct UMS_TFM_Parameter *)tfm_settings->param_array;
    ULONG indx = 0u;
    bool read_success = true;

    UMS_TFM_DM_FUNC_ENTRY();

    /* Right now Aspect Ratio and Video Frame Rate params are not exposed from the core,
        once exposed will be used for comparison, other params have the same value as bitrateEncoding
        param so, only comparing that */
    for(indx = 0u; indx < (tfm_settings->num_params); indx++)
    {
        if(!strcmp((const char *)(params_arr[indx].name), f_param_HorizontalSize))
        {
            sscanf((const char *)params_arr[indx].value, "%u",(unsigned int *)&(profile->vid_resolution.width));
        }
        else if(!strcmp((const char *)(params_arr[indx].name), f_param_VerticalSize))
        {
            sscanf((const char *)params_arr[indx].value, "%u",(unsigned int *)&(profile->vid_resolution.height));
        }
        else if(!strcmp((const char *)(params_arr[indx].name), f_param_OutputMimeExtendedType))
        {
            if(!strcmp((const char *)(params_arr[indx].value),OUTPUT_MIME_TYPE_STRING))
            {
                profile->container_type = TRANSCODER_PROF_MUXER_CONTAINER_TYPE_MPEG2_TS;
            }
            else
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,
                                 "Param Name: %s and Value: %s, Invalid transform settings",
                                 (params_arr[indx].name),
                                 (params_arr[indx].value)));
                read_success = false;
            }
        }
        else if(!strcmp((const char *)(params_arr[indx].name), f_param_Aspectratio))
        {
            /* Validating aspect ratio with  16:9 */
            if(0 != strcmp((const char *)(params_arr[indx].value),ASPECT_RATIO))
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,
                                 "Param Name: %s and Value: %s, Invalid transform settings",
                                 (params_arr[indx].name),
                                 (params_arr[indx].value)));
                read_success = false;
            }
        }
        else if(!strcmp((const char *)(params_arr[indx].name), f_param_VideoFrameRate))
        {
            /* Validating Video Frame Rate with 25fps */
            if(!strcmp((const char *)params_arr[indx].value,VIDEO_FRAME_RATE))
            {
                profile->video_frame_rate = TRANSCODER_PROF_FRAME_RATE_25;
            }
            else
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,
                                 "Param Name: %s and Value: %s, Invalid transform settings",
                                 (params_arr[indx].name),
                                 (params_arr[indx].value)));
                read_success = false;
            }

        }
        else if(!strcmp((const char *)(params_arr[indx].name), f_param_TargetBitrate))
        {
            /*  strcasestr cannot be used to compare case sensitive string because it does not conforms to C89 and C99 */
            if (NULL == strstr((const char *)(params_arr[indx].value),UMS_TFM_DM_DATA_TRANSFER_RATE_STRING))
            {
                 UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,
                      "Param Name: %s and Value: %s, Invalid transform settings",
                     (params_arr[indx].name),
                     (params_arr[indx].value)));
                 read_success = false;
            }
        }
        else if(!strcmp((const char *)(params_arr[indx].name), f_param_MinBitrate))
        {
                /*  strcasestr cannot be used to compare case sensitive string because it does not conforms to C89 and C99 */
            if(NULL == strstr((const char *)(params_arr[indx].value),UMS_TFM_DM_DATA_TRANSFER_RATE_STRING))
            {
                 UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,
                      "Param Name: %s and Value: %s, Invalid transform settings",
                     (params_arr[indx].name),
                     (params_arr[indx].value)));
                 read_success = false;
            }
        }
        else if(!strcmp((const char *)(params_arr[indx].name), f_param_MaxBitrate))
        {
            /*  strcasestr cannot be used to compare case sensitive string because it does not conforms to C89 and C99 */
            if (NULL != strstr((const char *)params_arr[indx].value,UMS_TFM_DM_DATA_TRANSFER_RATE_STRING))
            {
                profile->output_max_bit_rate = ((ULONG)atol((const char *)params_arr[indx].value) * UMS_TFM_DM_CONVERT_BITRATE_MBPS_TO_BPS);
            }
            else
            {
                 UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,
                                 "Param Name: %s and Value: %s, Invalid transform settings",
                                 (params_arr[indx].name),
                                 (params_arr[indx].value)));
                read_success = false;
            }
        }
        else if(!strcmp((const char *)(params_arr[indx].name), f_param_OutputVideoMimeExtendedType))
        {
            if(OK != ConvertOutputVideoMimeTypeToInt((const char *)params_arr[indx].value, (ULONG *)&(profile->video_format)))
            {
                read_success = false;
                break;
            }
        }
        else if(!strcmp((const char *)(params_arr[indx].name), f_param_bitRateEncoding))
        {
            if(OK != ConvertBitRateEncTypeStringToInt((const char *)params_arr[indx].value,  (ULONG *)&(profile->output_bit_rate_control)))
            {
                read_success = false;
                break;
            }
        }
        else if(!strcmp((const char *)(params_arr[indx].name), f_param_OutputAudioMimeExtendedType))
        {
            if(OK != ConvertOutputAudioMimeTypeToInt((const char *)params_arr[indx].value, (ULONG *)&(profile->audio_format)))
            {
                read_success = false;
                break;
            }
        }
        else
        {
            /* failed to read a transform settings param */
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,
                                "Param Name: %s and Value: %s, Failed to read transform settings",
                                (params_arr[indx].name),
                                (params_arr[indx].value)));
            read_success = false;
        }
    }

    /* incoming transform settings */
    UMS_TFM_DM_DBG((CORE_SEVERITY_LEVEL_MSG,INS_FILE_LINE,__FUNCTION__,
                        "input params: width = %u, height = %u, video_format = %u, audio_format = %u, output_bit_rate_control = %u, output_max_bit_rate = %u!",
                        profile->vid_resolution.width,
                        profile->vid_resolution.height,
                        profile->video_format,
                        profile->audio_format,
                        profile->output_bit_rate_control,
                        profile->output_max_bit_rate));

    status = (read_success) ? (UMS_TFM_DM_STATUS_OK): (UMS_TFM_DM_STATUS_FAILED);

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func   IsProfileMatchFound
 *  @brief Check the requested profile is configured for transcoder.
 *  @param[in] cfg_profile - pointer to one of transcoder profile.
 *  @param[in] in_profile - requested profile.

 *  @retval #true/false
********************************************************************************/
static bool IsProfileMatchFound(UMS_DM_TRANSCODER_PROFILE *cfg_profile,
                                        UMS_DM_TRANSCODER_PROFILE *in_profile)
{
    bool matched = false;

    if((cfg_profile->video_format == in_profile->video_format) &&
        (cfg_profile->audio_format == in_profile->audio_format) &&
        (cfg_profile->output_max_bit_rate == in_profile->output_max_bit_rate) &&
        (cfg_profile->output_bit_rate_control == in_profile->output_bit_rate_control) &&
        (cfg_profile->vid_resolution.width == in_profile->vid_resolution.width) &&
        (cfg_profile->vid_resolution.height == in_profile->vid_resolution.height) &&
        (cfg_profile->video_frame_rate == in_profile->video_frame_rate))
    {
        matched = true;
    }

    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,
                        "cfg profile params: width = %u, height = %u, video_format = %u, audio_format = %u,\
                        output_max_bit_rate = %u, output_bit_rate_control = %u ! aspect_ratio = %u video_frame_rate = %u",
                        cfg_profile->vid_resolution.width,
                        cfg_profile->vid_resolution.height,
                        cfg_profile->video_format,
                        cfg_profile->audio_format,
                        cfg_profile->output_max_bit_rate,
                        cfg_profile->output_bit_rate_control,
                        cfg_profile->aspect_ratio,
                        cfg_profile->video_frame_rate));
    return (matched);
}

/*******************************************************************************
 *  @func   GetTranscodeProfileID
 *  @brief Get profile ID of the profile which is used for booking an item
            for transcoding.
 *  @param[in] in_profile - transcoder profile.
 *  @param[out] profile_id - profile ID.

 *  @retval #UMS_TFM_DM_STATUS_FAILED
            #UMS_TFM_DM_STATUS_OK
********************************************************************************/
static UMS_TFM_DM_STATUS GetTranscodeProfileID(UMS_DM_TRANSCODER_PROFILE *in_profile,
                                                ULONG *profile_id)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    UMS_DM_TRANSCODER_CONFIG *transcoder_config = NULL;
    UMS_DM_TRANSCODER_PROFILE *profiles = NULL;
    USHORT num_profiles = 0u;
    USHORT profile_indx = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    /* get transcoder configuration */
    transcoder_config = UMS_DM_GetTranscoderConfig();

    if(NULL != transcoder_config)
    {
        /* number of profiles configured for transcoder */
        num_profiles = transcoder_config->num_profiles;

        /* configured profiles */
        profiles = transcoder_config->profiles;

        for(profile_indx = 0u; profile_indx < num_profiles; profile_indx++)
        {
            /* check profile matches */
            if(true == IsProfileMatchFound((UMS_DM_TRANSCODER_PROFILE *)&(profiles[profile_indx]), in_profile))
            {
                /* profile matched */
                *profile_id = profiles[profile_indx].profile_id;
                status = UMS_TFM_DM_STATUS_OK;
                UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"profile_id = %u", *profile_id));
                break;
            }
        }
    }
    else
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Getting Transcoder Configuration failed !"));
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func   IsTransformSupported
 *  @brief Function validates transform name..
 *  @param[in] transform_name - name of transform.

 *  @retval #true/false
********************************************************************************/
static bool IsTransformSupported(const char *transform_name)
{
    bool isTfmSupported = false;

    if(!strcmp(transform_name, (const char *)UMS_TFM_DM_TRANSFORM_NAME))
    {
        /* Transform supported */
        isTfmSupported = true;
    }

    return (isTfmSupported);
}

/*******************************************************************************
 *  @func   GetProgIDFromTfmTaskID
 *  @brief Function converts transform id string to program id, which represents
            a valid transfromed content in XCatalog.
 *  @param[in] transform_id_str - transform ID string.
 *  @param[out] program_id - Program ID in XCatalog.

 *  @retval #UMS_TFM_DM_STATUS_FAILED/UMS_TFM_DM_STATUS_OK
********************************************************************************/
UMS_TFM_DM_STATUS UMS_TFM_DM_GetProgIDFromTfmTaskID(const char *transform_id_str, ULONG *program_id)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    UBYTE *transform_id = NULL;
    ULONG trans_prog_id = 0;

    /* Transform ID: TRFM:00123 */

    /* Check the Prefix in Transform ID */
    transform_id = (UBYTE *)strstr(transform_id_str, (const char *)TFM_ID_PREFIX);

    if(NULL != transform_id)
    {
        /* prefix found, traverse pointer till id */
        transform_id += strlen((const char *)TFM_ID_PREFIX);

        if(NULL != transform_id)
        {
            /* ASCII to integer conversion */
            trans_prog_id = strtoul((const char *)transform_id,NULL,10);
            if(trans_prog_id == 0u)
            {
                status = UMS_TFM_DM_STATUS_INVALID_PARAM;
            }
            else
            {
                *program_id = trans_prog_id;
                status = UMS_TFM_DM_STATUS_OK;
            }

            UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"tfm program_id = %u", *program_id));
        }
    }
    else
    {
        status = UMS_TFM_DM_STATUS_INVALID_PARAM;
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"TRFM needle not found in %s!", transform_id_str));
    }

    return (status);
}

/*******************************************************************************
 *  @func  CheckIfResultsFound
 *  @brief check whether number of results is more then zero
 *  @param [out] num_results => number of search results

 *  @retval  #true => if (num_results > 0u)
 *           #false => if (num_results == 0u)
 ******************************************************************************/
static bool CheckIfResultsFound(ULONG num_results)
{
    return ((num_results) ? true : false);
}

/*******************************************************************************
 *  @func  IsSystemTimeAvailable
 *  @brief check whether system time is available now, and also get the system time
 *  @param [out] nds_time => nds system time

 *  @retval  #true => if time available
 *           #false => if not available
 ******************************************************************************/
static bool IsSystemTimeAvailable(NDS_TIME *nds_time)
{
    bool available = false;

    if(OK == APIGetUtcNdsCurrentTime(nds_time))
    {
        available = true;
    }

    return (available);
}

/*******************************************************************************
 *  @func  AddParanthesisToParamBag
 *  @brief function adds paranthesis to param bag
 *  @param [in] type => paranthesis type
 *  @param [out] p_bag => param bag pointer
 *  @retval        : void
 ******************************************************************************/
static void AddParanthesisToParamBag(ULONG type, PCDB_PARAMETER_BAG_PARAMETER *p_bag)
{
    /* open/close paranthesis */
    p_bag->type = type;
    p_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_NONE;
    p_bag->lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    p_bag->data.int_value = (XULONG)0u;
}

/*******************************************************************************
 *  @func  PreparePCDBParamBagWithSystemTime
 *  @brief function prepares param bag to search based on system time
 *  @param [in] nds_time => system time
 *  @param [out] p_bag => param bag search pointer
 *  @retval        : void
 ******************************************************************************/
static void PreparePCDBParamBagWithSystemTime(NDS_TIME *nds_time, PCDB_PARAMETER_BAG_PARAMETER *p_bag)
{
    ULONG current_time = 0u;
    ULONG actual_status_time = 0u;

    /***************************************************************************
        param bag criteria expression

        (transcode_prog_id != 0 and ((transcode_comp_time == 0) or
        (transcode_comp_time >= actual_status_time))
    ***************************************************************************/

    current_time = ConvertNdsTimeToTimeStamp(nds_time);
    actual_status_time = current_time - 30u; /* 30 seconds */

    /* open paranthesis */
    AddParanthesisToParamBag(PCDB_PARAM_TYPE_OPEN_PARANTHESIS, &p_bag[0]);

    /* all transcode programs */
    p_bag[1].type = PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID;
    p_bag[1].mOperator = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
    p_bag[1].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_AND;
    p_bag[1].data.int_value = (XULONG)0u;

    /* open paranthesis */
    AddParanthesisToParamBag(PCDB_PARAM_TYPE_OPEN_PARANTHESIS, &p_bag[2]);

    /* all transcode programs which has completion time 0 */
    p_bag[3].type = PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME;
    p_bag[3].mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    p_bag[3].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_OR;
    p_bag[3].data.int_value = (XULONG)0u; /* in seconds */

    /* all transcode programs which has completed just within 30 sec */
    p_bag[4].type = PCDB_PARAM_TYPE_TRANSCODE_COMPLETION_TIME;
    p_bag[4].mOperator = PCDB_PARAMETER_MATH_OPERATOR_GREATER_THAN_OR_EQUALS_TO;
    p_bag[4].lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    p_bag[4].data.int_value = (XULONG)actual_status_time;

    /* close paranthesis */
    AddParanthesisToParamBag(PCDB_PARAM_TYPE_CLOSE_PARANTHESIS, &p_bag[5]);

    /* close paranthesis */
    AddParanthesisToParamBag(PCDB_PARAM_TYPE_CLOSE_PARANTHESIS, &p_bag[6]);
}

/*******************************************************************************
 *  @func  PreparePCDBParamBagWithoutSystemTime
 *  @brief function prepares a param bag
 *  @param [out] p_bag => param bag pointer
 *  @retval        : void
 ******************************************************************************/
static void PreparePCDBParamBagWithoutSystemTime(PCDB_PARAMETER_BAG_PARAMETER *p_bag)
{
    /* sgle Param bag */
    p_bag->type = PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID;
    p_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
    p_bag->lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;
    p_bag->data.int_value = (XULONG)0u;
}

/*******************************************************************************
 *  @func  GetMemoryForParamBag
 *  @brief function allocates memory for holding param bags
 *  @param [in] num_of_params => number of params bags required
 *  @param [out] p_bag => param bag pointer
 *  @retval        : OK/NOT_OK
 ******************************************************************************/
static STATUS GetMemoryForParamBag(ULONG num_of_params, PCDB_PARAMETER_BAG_PARAMETER **p_bag)
{
    STATUS status = NOT_OK;
    ULONG memory_req_size = 0u;

    /* calculate the memory required to hold all params */
    memory_req_size = (num_of_params) * sizeof(PCDB_PARAMETER_BAG_PARAMETER);

    /* allocate memory for param bag */
    *p_bag = (PCDB_PARAMETER_BAG_PARAMETER *)UPNP_MGR_MemoryAllocate(memory_req_size);

    if(NULL != *p_bag)
    {
        /* reset param bag memory */
        memset((void *)(*p_bag), 0x0, memory_req_size);
        status= OK;
    }

    return (status);
}

/*******************************************************************************
 *  @func  GetCurrTfmStSearchParamBag
 *  @brief Prepares PCDB param bag parameter for search, can only
                    be used for GetCurrTransformStatusList
 *  @param [out] search_filter => search filter pointer
 *  @retval        : OK/NOT_OK
 ******************************************************************************/
static STATUS GetCurrTfmStSearchParamBag(UMS_TFM_DM_SEARCH_FILTER *search_filter)
{
    STATUS status = NOT_OK;
    NDS_TIME nds_time = {0};

    /* check wether system time is available */
    if(true == IsSystemTimeAvailable(&nds_time))
    {
        search_filter->num_of_params = TFM_MAX_NUM_PCDB_PARAM_BAG_WITH_TIME; /* seven param bags */

        if(OK == GetMemoryForParamBag(search_filter->num_of_params, &(search_filter->sch_param_bag)))
        {
            /* prepare param bag with system time param */
            PreparePCDBParamBagWithSystemTime(&nds_time, search_filter->sch_param_bag);
            status = OK;
        }
    }
    else
    {
        search_filter->num_of_params = TFM_MAX_NUM_PCDB_PARAM_BAG_WITHOUT_TIME; /* one param bag */

        if(OK == GetMemoryForParamBag(search_filter->num_of_params, &(search_filter->sch_param_bag)))
        {
            /* prepare param bag without system time param */
            PreparePCDBParamBagWithoutSystemTime(search_filter->sch_param_bag);
            status = OK;
        }
    }

    return (status);
}

/*******************************************************************************
 *
 *  @func  SetDefaultLangAndEncodingParams
 *  @brief Get default language and encoding string values
 *  @param [out] *p_searchparam - Search param bag pointer
 *
 *  @retval None
 ******************************************************************************/
static void SetDefaultLangAndEncodingParams(PCDB_SEARCH_PARAM *p_searchparam)
{
    /*Default language and encoding for result strings */
    p_searchparam->resultEncoding = SYSTEMSTRING_ENCODING_UTF8;
    p_searchparam->resultLang = SYSTEMLANG_ANY;
    p_searchparam->max_results_req = MAX_ULONG_VALUE;
}

/*******************************************************************************
 *  @func  GetRecordProgList
 *  @brief function prepares a list
 *  @param [in] handle - search handle
 *  @param [out] p_list_handle - list handle
 *
 *  @retval #UMS_TFM_DM_STATUS_OK
            #UMS_TFM_DM_STATUS_FAILED
 ******************************************************************************/
static UMS_TFM_DM_STATUS GetRecordProgList(UMS_TFM_DM_PLUGIN_PCDB_SEARCH_INFO *handle,
                                        UMS_TFM_DM_LIST_HANDLE **p_list_handle)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    UMS_TFM_DM_LIST_HANDLE *tfm_list_handle = NULL;

    UMS_TFM_DM_FUNC_ENTRY();

    /* inititialise list handle */
    *p_list_handle = (UMS_TFM_DM_LIST_HANDLE *)UMS_CDS_NULL_LIST_HANDLE;

    if ((handle->search_status == PCDB_SEARCH_STATUS_COMPLETED) ||
                (handle->search_status == PCDB_SEARCH_STATUS_PARTIAL))
    {
            /* get free list handle */
            if (OK == UMS_TFM_GetFreeListHandle(&tfm_list_handle))
            {
                tfm_list_handle->PcdbSessionHandle = handle->search_handle;
                tfm_list_handle->start_index = 0u;
                /* number of record program id's which has transcode entry */
                tfm_list_handle->total_num_items = handle->actual_num_results;
                *p_list_handle = tfm_list_handle;
                status = UMS_TFM_DM_STATUS_OK;

                UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,__FUNCTION__,
                                   "Successful list = 0x%x, total_num_items = %lu",
                                   *p_list_handle, tfm_list_handle->total_num_items));
            }
            else
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,
                                   "TFM_GetFreeListHandle failed"));
            }
        }

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  @func GetTranscodeProgList
 *  @brief function browses the record program items list from PCDB.
 *  @param [out] p_list_handle - list handle

 *@retval #UMS_TFM_DM_STATUS_OK/UMS_TFM_DM_STATUS_FAILED
********************************************************************************/
static UMS_TFM_DM_STATUS GetTranscodeProgList(UMS_TFM_DM_LIST_HANDLE **p_list_handle)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    XSTATUS pcdb_status = XSTATUS_ERROR;
    XBOOL is_pcdb_ready = XFALSE;
    PCDB_SESSION_HANDLE PcdbSessionHandle = PCDB_INVALID_SESSION_HANDLE;
    PCDB_SEARCH_PARAM pSearchParam;
    PCDB_SESSION_DATA session_data = {PCDB_SESSION_TYPE_UNDEF};
    UMS_TFM_DM_SEARCH_FILTER search_filter;
    UMS_TFM_DM_PLUGIN_PCDB_SEARCH_INFO *handle = NULL;
    UBYTE sem_err = OS_NO_ERR;

    UMS_TFM_DM_FUNC_ENTRY();

    /* check whether DB is ready */
    pcdb_status = PCDB_IsDBReady(&is_pcdb_ready);

    if((XSTATUS_OK == pcdb_status) && (XTRUE == is_pcdb_ready))
    {
        /* Initialize the search parameter */
        memset((void *)&pSearchParam, 0x0, sizeof(pSearchParam));

        /* create param bags for search */
        if(OK == GetCurrTfmStSearchParamBag(&search_filter))
        {
            /* Update the search criteria in PCDB search param */
            pSearchParam.num_of_params = search_filter.num_of_params;
            pSearchParam.pParam_bag = search_filter.sch_param_bag;

            /* Default Language and Encoding Strings */
            SetDefaultLangAndEncodingParams(&pSearchParam);

            /* validate search parameters */
            pcdb_status = PCDB_ValidateParam(&pSearchParam);
            if(pcdb_status == XSTATUS_OK)
            {
                /* pcdb Search Session Type */
                session_data.session_type = PCDB_SESSION_TYPE_SEARCH;

                /* create a pcdb Search Session */
                if (XSTATUS_OK == PCDB_CreateSessionEx(g_tfm_plugin_master.pcdb_client.handle,
                                                    session_data, &PcdbSessionHandle))
                {

                    UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"client_handle = 0x%x, PcdbSessionHandle = 0x%x",
                                                    g_tfm_plugin_master.pcdb_client.handle, PcdbSessionHandle));

                    if(OK == UMS_TFM_GetFreeSearchSessionHandle(&handle))
                    {
                        /* Perform the search */
                        handle->search_handle = PcdbSessionHandle;
                        handle->search_status = PCDB_SEARCH_STATUS_UNDEF;
                        handle->actual_num_results = 0u;

                        /* This search is going to return only record program id's which has at least one transcode entry */
                        if(XSTATUS_OK == PCDB_StartSearch(PcdbSessionHandle,
                                                            &pSearchParam,
                                                            (PCDB_CLIENT_USER_DATA)handle))
                        {
                            /* Pend on the semaphore, untill the search callback is called by PCDB notifying the search status */
                            OSSemPend(g_tfm_plugin_master.ums_tfm_dm_pcdb_sync_sem, 0u, &sem_err);

                            if(sem_err == OS_NO_ERR)
                            {
                                UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"PCDB search is complete"));

                                /* search success, update the list with results meta data */
                                status = GetRecordProgList(handle, p_list_handle);
                            }

                            /* if an error in creating the programs list, close search */
                            if(UMS_TFM_DM_STATUS_OK != status)
                            {
                                /* close search */
                                PCDB_CloseSearch(PcdbSessionHandle);
                            }
                        }

                        /* Releasing the search session handle */
                        UMS_TFM_FreeSearchSessionHandle(handle);
                    }

                    /* if an error in creating the programs list */
                    if(UMS_TFM_DM_STATUS_OK != status)
                    {
                        /* release session aquired */
                        PCDB_ReleaseSession(PcdbSessionHandle);
                    }
                }
                else
                {
                     /* PCDB_CreateSessionEx failed */
                     UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"PCDB_CreateSessionEx Failed!"));
                }
            }

            /*Search is over. So free up the memory used for search query independent of search status*/
            UPNP_MGR_MemoryFree(search_filter.sch_param_bag);
        }
        else
        {
            /* parambag creation failed */
            UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"Failed in creating param bag!"));
        }
    }
    else
    {
        /* PCDB is not READY */
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"DB not READY !"));
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  @func CreateTransformStatusItems
 *  @brief function create transcode status items for transcode items which belongs
            to a perticular record program id.
 *  @param [in] trans_st_item - transcode status array
 *  @param [in] prog_id - program id
 *  @param [in] trans_status - transcode status of program

 *  @retval #OK/NOT_OK
********************************************************************************/
static UMS_TFM_DM_STATUS CreateTransformStatusItems(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                                        ULONG record_prog_id,
                                                        USHORT num_transcode_ids,
                                                        struct UMS_TFM_TransformStatus *trans_st_item)
{
    STATUS status = NOT_OK;
    USHORT trans_indx = 0u;
    ULONG transcode_id = 0u;
    UMS_String prog_msg = NULL;

    UMS_TFM_DM_FUNC_ENTRY();

    /* memset all new transcode structs to 0 value */
    memset((void *)trans_st_item, 0, (sizeof(struct UMS_TFM_TransformStatus) * num_transcode_ids));

    /* loop for each transcode entry */
    for(trans_indx = 0u; trans_indx < num_transcode_ids; trans_indx++)
    {
        /* allocate memory for transform task id string */
        trans_st_item[trans_indx].transform_task_id = (UMS_String)UPNP_MGR_MemoryAllocate(TFM_MAX_TRANSFORM_ID_LEN);

        if(NULL != trans_st_item[trans_indx].transform_task_id)
        {
            /* reset transcode id var */
            transcode_id = 0u;

            /* Get Transcode ID */
            if(OK == UMS_TFM_DM_GetTranscodeID(PcdbSessionHandle, record_prog_id, trans_indx, &transcode_id))
            {
                /* Format Transform Task ID */
                if(OK == UMS_TFM_DM_CreateTransformID(transcode_id, (char *)(trans_st_item[trans_indx].transform_task_id)))
                {
                    /* Get Transcode status */
                    if(OK == UMS_TFM_DM_GetTranscodeState(PcdbSessionHandle, record_prog_id, trans_indx,
                                                          &(trans_st_item[trans_indx].state)))
                    {
                        prog_msg = (UMS_String)UPNP_MGR_MemoryAllocate(TFM_MAX_PROGRESS_MSG_LEN);
                        if (NULL != prog_msg)
                        {
                            memset((void*)prog_msg,0,TFM_MAX_PROGRESS_MSG_LEN);
                            if (UMS_DM_PrepareProgressMsg(PcdbSessionHandle, record_prog_id,
                                                          trans_indx,
                                                          (BYTE *)prog_msg,
                                                          TFM_MAX_PROGRESS_MSG_LEN) == OK)
                            {
                                trans_st_item[trans_indx].transform_task_progress_message = prog_msg;
                            }
                            else
                            {
                                UPNP_MGR_MemoryFree((void *)prog_msg);
                            }
                        }

                        /* success */
                        status = OK;
                    }
                    else
                    {
                        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"GetTranscodeState failed !"));
                    }
                }
                else
                {
                    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"UMS_TFM_DM_CreateTransformID failed !"));
                }
            }
            else
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"GetTranscodeID failed !"));
            }
        }
        else
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,__FUNCTION__,"Memory Allocation failed !"));
        }
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}
/*******************************************************************************
 *  @func GetTranscodeProgStatusList
 *  @brief Gets the TransformStatus for all the transcode program ID's for the list of
 *         Record Program ID passed
 *  @param [in] PcdbSessionHandle - PCDB Search/Update session handle
 *  @param [in] total_num_items - Total no. of record program ID's
 *  @param [in] get_prog_id_cb - Callback to retreive the Rec Program ID's based on the strategy
 *                               which can be different got Search/Update session
 *
 *  @param [in] prog_id_priv - Priv to be passed in get_prog_id_cb
 *  @param [out] num_statuses - Num of transform status entries populated
 *  @param [out] status_array - Transform status values

 *@retval #UMS_TFM_DM_STATUS_OK/UMS_TFM_DM_STATUS_FAILED
********************************************************************************/
static UMS_TFM_DM_STATUS GetTranscodeProgStatusList(PCDB_SESSION_HANDLE PcdbSessionHandle,
                                                    ULONG total_num_items,
                                                    UMS_TFM_DM_Get_Rec_Prog_Id_Cb get_prog_id_cb,
                                                    void *prog_id_priv,
                                                    ULONG *num_statuses,
                                                    struct UMS_TFM_TransformStatus **status_array)
{
    XSTATUS pcdb_status = XSTATUS_ERROR;
    UMS_TFM_DM_STATUS ret_status = UMS_TFM_DM_STATUS_OK;
    struct UMS_TFM_TransformStatus *l_trans_status_arr = NULL;
    ULONG rec_prog_list_index = 0u;
    USHORT trans_prog_index = 0u;
    XULONG NumElems = 1u;
    XPROGRAM_ID record_prog_id = 0u;
    USHORT num_transcode_ids = 0u;
    USHORT new_mem_req = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
                    "PcdbSessionHandle = %lu, total_num_items = %lu",
                    PcdbSessionHandle, total_num_items));

    /* loop for all record program id's */
    for(rec_prog_list_index = 0u; ((rec_prog_list_index < total_num_items) && (UMS_TFM_DM_STATUS_OK == ret_status));
        rec_prog_list_index++)
    {
        ret_status = (*get_prog_id_cb)(prog_id_priv, rec_prog_list_index, &record_prog_id);

        if(UMS_TFM_DM_STATUS_OK == ret_status)
        {
            /* Notify PCDB that results will be retreived for the PROG id so
               caches all the data for that object */
            pcdb_status = PCDB_StartRetriveResultForProgId(
                                        PcdbSessionHandle,
                                        record_prog_id,
                                        PCDB_CALLBACK_TYPE_CLIENT_CONTEX);

            if(XSTATUS_OK == pcdb_status)
            {
                /* reset number of transcode id's variable */
                num_transcode_ids = 0u;

                /* Get number of transcode items associated with this record program id */
                if(OK == UMS_TFM_DM_GetNumTranscodeEntries(PcdbSessionHandle, record_prog_id, &num_transcode_ids))
                {
                    /* new memory requirement */
                    new_mem_req = ((trans_prog_index  + num_transcode_ids) * sizeof(struct UMS_TFM_TransformStatus));

                    /* allocate memory buffer */
                    l_trans_status_arr = (struct UMS_TFM_TransformStatus *)UPNP_MGR_MemoryReAllocate(l_trans_status_arr, new_mem_req);

                    if(NULL != l_trans_status_arr)
                    {
                        /* create transcode status items for this record program id's transcode entries */
                        if(OK != CreateTransformStatusItems(PcdbSessionHandle,
                                                                record_prog_id,
                                                                num_transcode_ids,
                                                                &(l_trans_status_arr[trans_prog_index])))
                        {
                            ret_status = UMS_TFM_DM_STATUS_FAILED;
                            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"Failed to create item %d", record_prog_id));
                        }
                        else
                        {
                            /* successfully added transcode id's associated with this rec prog id */
                            trans_prog_index += num_transcode_ids;
                        }
                    }
                    else
                    {
                        ret_status = UMS_TFM_DM_STATUS_FAILED;
                        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,__FUNCTION__,"Memory allocation failed"));
                    }
                }

                /* close this retrieval result for this program id */
                if(XSTATUS_OK != PCDB_StopRetriveResultForProgId(PcdbSessionHandle,
                                                        record_prog_id,
                                                        PCDB_CALLBACK_TYPE_CLIENT_CONTEX))
                {
                    /* if this fails it's a serious issue, pcdb will not accept next requests */
                    ret_status = UMS_TFM_DM_STATUS_FAILED;
                    UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"PCDB_StopRetriveResultForProgId Failed for item %d", record_prog_id));
                }
            }
            else
            {
                ret_status = UMS_TFM_DM_STATUS_FAILED;
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"PCDB_StartRetriveResultForProgId Failed for item %d, pcdb_status = 0x%x", record_prog_id, pcdb_status));
            }
        }
        else
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING, INS_FILE_LINE,__FUNCTION__,"get_prog_id_cb failed status = %0x%x", ret_status));
        }
    }

    /* if an error occured during transform item status creation */
    if(UMS_TFM_DM_STATUS_OK != ret_status)
    {
        /* Free memory allocated, only trans_prog_index number of elements are allocated with TransformTask ID pointer */
        UMS_TFM_DM_Plugin_CurStListFreeCb((void *)l_trans_status_arr, (uint32_t)trans_prog_index);
        *status_array = (void *)NULL;
    }
    else
    {
        /* everything is fine */
        *status_array = l_trans_status_arr;

        /* number of transcode statuses */
        *num_statuses = trans_prog_index;

        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL, INS_FILE_LINE,__FUNCTION__,
                        "Successfully created a tramsform status list num_statuses = %lu",
                        *num_statuses));
    }

    UMS_TFM_DM_FUNC_EXIT(ret_status);
    return (ret_status);
}

/*******************************************************************************
 *  @func  GetTfmTaskResultSearchParamBag
 *  @brief Prepares PCDB param bag parameter for search, can only
                    be used for GetTransformTaskResultCb
 *  @param [in] transcode_id => transcode id of which state details are going to
                                be retrieved
 *  @param [out] param_bag => param bag pointer
 *  @retval        : OK/NOT_OK
 ******************************************************************************/
static STATUS GetTfmTaskResultSearchParamBag(ULONG transcode_id,
                                            PCDB_PARAMETER_BAG_PARAMETER *param_bag)
{
    /* 1st Param bag */
    param_bag->type = PCDB_PARAM_TYPE_TRANSCODE_PROGRAM_ID;
    param_bag->mOperator = PCDB_PARAMETER_MATH_OPERATOR_EQUALS_TO;
    param_bag->lOperator = PCDB_PARAMETER_LOGIC_OPERATOR_NONE;

    /* transcode id */
    param_bag->data.int_value = (XULONG)transcode_id;

    return (OK);
}

/*******************************************************************************
 *  Function Name : MapErrorReason
 *  Description   : Map the STB error reason to UPnP error reasons
 *  Parameters    : [in] error_reason => STB error reason
 *                  [out] *upnp_error_reason => upnp_error_reason
 *  Changes       :
 *  Returns       : void
 ******************************************************************************/
static void MapErrorReason(ULONG error_reason, enum UMS_TFM_ErrorReason *upnp_error_reason)
{
#if 0
    switch(error_reason)
    {
        case
        break;

        default:
        break;
    }
#endif
}

/*******************************************************************************
 *  Function Name : FormatTransformObject
 *  Description   : Format Transform Object
 *  Parameters    : [in] transcode_item =>structure has all data about the transcode
 *                  [in] percentage => percentage of transform completed
 *                  [out] *tfm_object => sform object structure
 *
 *  Changes       :
 *  Returns       : OK => SUCCESS
                    NOT_OK => FAILED
 ******************************************************************************/
static STATUS FormatTransformObject(TRANSCODE_ITEM_DATA *transcode_item,
                                    ULONG percentage,
                                    struct UMS_TFM_TransfmObject *tfm_object)
{
    STATUS status = NOT_OK;
    uint32_t *cont_ids = NULL;
    uint32_t pvr_cont_id = 0u;
    xuint64_t temp_length = u64zero;
    uint32_t item_type = 0u;
    UBYTE loc_id[ITEM_TYPE_LOC_ID_LENGTH] = {0};

    /* get container ID's */
    cont_ids = UMS_DM_CDS_GetContainerIds();

    /* access only PVR container id */
    pvr_cont_id = cont_ids[PVR_CONT_ID_INDEX];

    if(UMS_CDS_INVALID_CONTAINER_ID != pvr_cont_id)
    {
        /* Get PVR item type */
        item_type = UMS_DM_PLANNER_GetPVRItemType();

        /* convert item type to string */
        snprintf((char *)loc_id, ITEM_TYPE_LOC_ID_LENGTH, "%u", (unsigned int)transcode_item->rec_prog_id);

        /* create parent pvr object */
        if(UMS_CDS_STATUS_OK == UMS_CDS_CreateCdsObjId(pvr_cont_id,
                                                        NULL,
                                                        item_type,
                                                        (const UMS_String)loc_id,
                                                        &(tfm_object->object_id)))
        {
            /* allocate memory for object id */
            tfm_object->res_id = (UMS_String)UPNP_MGR_MemoryAllocate(TFM_MAX_RES_ID_LEN);

            if(NULL != tfm_object->res_id)
            {
               /* file:prog_id:instance so format the same */
                memset(tfm_object->res_id, 0 , TFM_MAX_RES_ID_LEN);

                /* This instance is always zero as each Tfm has a single
                    transform corresponding to it */
                snprintf((char *)tfm_object->res_id, TFM_MAX_RES_ID_LEN, "file:%u",
                                                        (unsigned int)transcode_item->rec_prog_id);

                /* state value */
                tfm_object->state = transcode_item->tfm_state;
                if(UMS_TFM_ST_COMPLETED == transcode_item->tfm_state)
                {
                    /* error reason */
                    MapErrorReason(transcode_item->error_reason, &(tfm_object->error_reason));
                }

                /* not filling anything now */
                tfm_object->result_object_id = NULL;
                tfm_object->result_res_id = NULL;

                temp_length = transcode_item->tfm_size;

                /* total bytes transformed */
                tfm_object->result_length = temp_length;

                /* percenatge of estimated size transformed */
                tfm_object->result_percentage = percentage;

                /* successfully created Transform Task result */
                status = OK;
            }
            else
            {
                /* memory allocation failed */
                UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"Mem Alloction Failed!"));
            }
        }
        else
        {
            /* CDS Object ID creation failed */
            UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"UMS_CDS_CreateCdsObjId Failed!"));
        }
    }
    else
    {
        /* Invalid PVR container ID */
        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"Invalid PVR container ID!"));
    }

    return (status);
}

/*******************************************************************************
 *  Function Name : FormatTfmTaskResult
 *  Description   : Format Transform Task Result
 *  Parameters    : [in] transcode_id => Booking ID of the transcode
 *                  [in] transcode_item =>structure has all data about the transcode
 *                  [out] *tfm_task_result => Structure holding the transcode info
 *
 *  Changes       :
 *  Returns       : OK => SUCCESS
                    NOT_OK => FAILED
 ******************************************************************************/
static STATUS FormatTfmTaskResult(const UMS_String transform_id,
                                        TRANSCODE_ITEM_DATA *transcode_item,
                                        struct UMS_TFM_TransformTaskResult *tfm_task_result)
{
    STATUS status = NOT_OK;
    ULONG prog_msg_len = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    /* Allocate memory for Transform Task ID */
    tfm_task_result->transform_task_id =
                        (UMS_String)UPNP_MGR_MemoryAllocate(TFM_MAX_TRANSFORM_ID_LEN);

    if(NULL != tfm_task_result->transform_task_id)
    {
        memset(tfm_task_result->transform_task_id, 0, TFM_MAX_TRANSFORM_ID_LEN);

        strcpy((char *)tfm_task_result->transform_task_id, (char *)transform_id);

        /* transform task state */
        tfm_task_result->transform_task_state = transcode_item->tfm_state;

            /* percentage of total bytes transformed */
        tfm_task_result->transform_task_percentage = transcode_item->tfm_percentage;

        /* allocate memory for an tfm object */
        tfm_task_result->object_array = (struct UMS_TFM_TransfmObject *)UPNP_MGR_MemoryAllocate(sizeof(struct UMS_TFM_TransfmObject));

        if(NULL != tfm_task_result->object_array)
        {
            memset(tfm_task_result->object_array, 0 , sizeof(struct UMS_TFM_TransfmObject));

            /* Format the Transform Object */
            status = FormatTransformObject(transcode_item, transcode_item->tfm_percentage,
                                           tfm_task_result->object_array);

            /* number of transform objects associated with this transform id */
            tfm_task_result->num_objects = 1u;

            if (NULL != transcode_item->progress_msg)
            {
                prog_msg_len = strlen((char *)transcode_item->progress_msg) + 1;
                tfm_task_result->transform_task_progress_message =
                                        (UMS_String)UPNP_MGR_MemoryAllocate(prog_msg_len);

                if (NULL != tfm_task_result->transform_task_progress_message)
                {
                    strncpy((char *)tfm_task_result->transform_task_progress_message,
                            (char *)transcode_item->progress_msg,
                                prog_msg_len);
                }
            }

            /* everything is fine here */
            status = OK;
        }
    }
    else
    {
        /* memory allocation failed */
        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"Mem Alloction Failed!"));
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return (status);
}

/*******************************************************************************
 *  Function Name : GetTranscodeInfoAndFormatTfmResult
 *  Description   : Fetch transcode entry info
 *  Parameters    : [in]  transform_id => transform ID of the transcode item
 *                  [in] PcdbSessionHandle => pcdb session handle
 *                  [out] *tfm_task_result => Structure holding the transcode info
 *
 *  Changes       :
 *  Returns       : OK => SUCCESS
                    NOT_OK => FAILED
 ******************************************************************************/
static STATUS GetTranscodeInfoAndFormatTfmResult(const UMS_String transform_id,
                                            PCDB_SESSION_HANDLE PcdbSessionHandle,
                                            struct UMS_TFM_TransformTaskResult *tfm_task_result)
{
    STATUS status = NOT_OK;
    XSTATUS pcdb_status = XSTATUS_ERROR;
    USHORT rec_prog_list_index = 0u;
    XULONG NumElems = 1u;
    PCDB_CALLBACK_TYPE pcdb_context = PCDB_CALLBACK_TYPE_CLIENT_CONTEX;
    XPROGRAM_ID record_prog_id = 0u;
    UBYTE progress_msg_buf[TFM_MAX_PROGRESS_MSG_LEN] = {0u};
    TRANSCODE_ITEM_DATA transcode_item = {0};
    xuint64_t percentage = u64zero;

    UMS_TFM_DM_FUNC_ENTRY();

    /* get the program ID for the required index in the list */
    pcdb_status = PCDB_GetResultProgramIds(PcdbSessionHandle,
                                        rec_prog_list_index,
                                        &NumElems,
                                        &record_prog_id,
                                        pcdb_context);
    if(XSTATUS_OK == pcdb_status)
    {
        /*Inform PCDB to fetch the details of the program indicated by 'record_prog_id'*/
        pcdb_status = PCDB_StartRetriveResultForProgId(PcdbSessionHandle,
                                                        record_prog_id,
                                                        pcdb_context);

        if(XSTATUS_OK == pcdb_status)
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"Result retrieval started"));

            /* retrieve transcode state */
            if(OK == UMS_TFM_DM_GetTranscodeState(PcdbSessionHandle,
                                                record_prog_id,
                                                rec_prog_list_index,
                                                &transcode_item.tfm_state))
            {

                /* if state is completed, check whether error reason set */
                if(UMS_TFM_ST_COMPLETED == transcode_item.tfm_state)
                {
                    /* if state is completed, check whether error reason set */
                    UMS_TFM_DM_GetErrorReasonSet(PcdbSessionHandle,
                                               record_prog_id,
                                               rec_prog_list_index,
                                                 &transcode_item.error_reason);

                    /* we are ignoring if fail status */
                }

                /* Get actual trancode item size produced */
                (void)UMS_TFM_DM_GetTranscodeProgSize(PcdbSessionHandle,
                                                record_prog_id,
                                                rec_prog_list_index,
                                                      &transcode_item.tfm_size);


                /* Get trancode percentage */
                (void)UMS_TFM_DM_GetTranscodePercentage(PcdbSessionHandle,
                                                    record_prog_id,
                                                    rec_prog_list_index,
                                                  &percentage);

                /* fill data structure */
                transcode_item.rec_prog_id = record_prog_id;
                transcode_item.tfm_percentage = xuint64_t_low(&percentage);

                transcode_item.progress_msg = progress_msg_buf;

                (void)UMS_DM_PrepareProgressMsg(PcdbSessionHandle,
                                                  record_prog_id,
                                                  rec_prog_list_index,
                                                  transcode_item.progress_msg,
                                                  TFM_MAX_PROGRESS_MSG_LEN);


                /* create transform result */
                status = FormatTfmTaskResult(transform_id,
                                             &transcode_item,
                                             tfm_task_result);

                /* stop retrieving results from PCDB */
                PCDB_StopRetriveResultForProgId(PcdbSessionHandle, record_prog_id, pcdb_context);
            }
        }
        else
        {
            /* PCDB results retrieval start failed */
            UMS_TFM_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"PCDB start results retrieval Failed"));
        }
    }
    else
    {
        /* PCDB get result ids failed */
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"PCDB_GetResultProgramIds Failed"));
    }

    UMS_TFM_DM_FUNC_EXIT(status);
    return status;
}

/*******************************************************************************
 *  @func IsValidResultFilter
 *  @brief function checks all filter criterias are not set.
 *  @param[in] result_filter - result filter.
 *  @retval #true/false
********************************************************************************/
static bool IsValidResultFilter(const struct UMS_TFM_TransfmTaskResultFilter *result_filter)
{
    bool isValidFilterCriteria = false;

    /*************************************************************************
            only * criteria has been supported now, if one these is not set
            we say it's invalid param
    *************************************************************************/
    if((true == result_filter->active) && (true == result_filter->completed) &&
        (true == result_filter->pending) && (true == result_filter->error))
    {
        isValidFilterCriteria = true;
    }

    UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"isValidFilterCriteria = %d", isValidFilterCriteria));

    return (isValidFilterCriteria);
}

/*******************************************************************************
 *  @func PrepareSearchParam
 *  @brief function prepares pcdb search parameter.
 *  @param[in] transform_id - transform id of the item.
 *  @param[out] pSearchParam - pcdb search parameter
 *  @retval #OK/NOT_OK
********************************************************************************/
static STATUS PrepareSearchParam(const char *transform_id, PCDB_SEARCH_PARAM *pSearchParam)
{
    STATUS status = NOT_OK;
    UMS_TFM_DM_SEARCH_FILTER search_filter;
    ULONG memory_req_size = 0u;
    ULONG transcode_id = 0u;

    search_filter.num_of_params = 1u; /* one param pag */
    memory_req_size = (search_filter.num_of_params) * sizeof(PCDB_PARAMETER_BAG_PARAMETER);

    search_filter.sch_param_bag = (PCDB_PARAMETER_BAG_PARAMETER *)UPNP_MGR_MemoryAllocate(memory_req_size);

    if(NULL != search_filter.sch_param_bag)
    {
        /* reset param bag memory */
        memset((void *)(search_filter.sch_param_bag), 0x0, memory_req_size);

        /* parse transcode_id from transform id */
        if(UMS_TFM_DM_STATUS_OK == UMS_TFM_DM_GetProgIDFromTfmTaskID((const char *)transform_id, &transcode_id))
        {
            /* create param bags for search */
            (void)GetTfmTaskResultSearchParamBag(transcode_id, search_filter.sch_param_bag);

            /* Update the search criteria in PCDB search param */
            pSearchParam->num_of_params = search_filter.num_of_params;
            pSearchParam->pParam_bag = search_filter.sch_param_bag;

            status = OK;
        }
        else
        {
            UPNP_MGR_MemoryFree(search_filter.sch_param_bag);
        }
    }

    return (status);
}

/*******************************************************************************
 *  @func GetSearchSessionProgID
 *  @brief Callback used in GetTranscodeProgStatusList() to get the record program ID
 *         for a Search session
 *  @param[in] req_data - Request Privated data of type UMS_TFM_DM_LIST_HANDLE
 *  @param[in] req_indx - Index of the record program id to be retrieved
 *  @param[out] prog_id - Record Program id of item at index req_indx
 *  @retval #UMS_TFM_DM_STATUS_OK/UMS_TFM_DM_STATUS_FAILED
********************************************************************************/
static STATUS GetSearchSessionProgID(void *req_data,
                                     ULONG req_indx,
                                     XPROGRAM_ID *prog_id)
{
    STATUS ret_status = UMS_TFM_DM_STATUS_FAILED;
    UMS_TFM_DM_LIST_HANDLE *tfm_list_handle = (UMS_TFM_DM_LIST_HANDLE *)req_data;
    XSTATUS pcdb_status;
    XULONG NumElems = 1;

    UMS_TFM_DM_FUNC_ENTRY();

    /* get the program ID for the required index in the list */
    pcdb_status = PCDB_GetResultProgramIds(tfm_list_handle->PcdbSessionHandle,
                                           req_indx,
                                           &NumElems,
                                           prog_id,
                                           PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
    if (pcdb_status == XSTATUS_OK)
    {
        ret_status = UMS_TFM_DM_STATUS_OK;
    }
    return ret_status;

    UMS_TFM_DM_FUNC_EXIT(ret_status);
}

/*******************************************************************************
 *  @func GetUpdateSessionProgID
 *  @brief Callback used in GetTranscodeProgStatusList() to get the record program ID
 *         for a Monitor session
 *  @param[in] req_data - Request Privated data of type UMS_TFM_DM_STATUS_HANDLE
 *  @param[in] req_indx - Index of the record program id to be retrieved
 *  @param[out] prog_id - Record Program id of item at index req_indx
 *  @retval #UMS_TFM_DM_STATUS_OK/UMS_TFM_DM_STATUS_FAILED
********************************************************************************/

static STATUS GetUpdateSessionProgID(void *req_data,
                                     ULONG req_indx,
                                     XPROGRAM_ID *prog_id)
{
    UMS_TFM_DM_STATUS_HANDLE *tfm_update_handle = (UMS_TFM_DM_STATUS_HANDLE *)req_data;
    PCDB_RESULT_LIST_DATA    *resultListData  = NULL;
    SYSTEMUTIL_DLIST_ListNode_t node          = NULL;
    ULONG prog_indx = 0;
    STATUS ret_status = UMS_TFM_DM_STATUS_FAILED;

    UMS_TFM_DM_FUNC_ENTRY();
    UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    __FUNCTION__,
                    "req_indx = %lu tfm_update_handle->rec_prog_id_count = %lu",
                    req_indx, tfm_update_handle->rec_prog_id_count));

    if (req_indx > tfm_update_handle->rec_prog_id_count)
    {
        ret_status = UMS_TFM_DM_STATUS_INVALID_PARAM;
    }
    else
    {
        /* Fetch first node of the pcdb_d_list of prog_id for update event */
        node = SYSTEMUTIL_DLIST_First(tfm_update_handle->rec_prog_id_list);

        for(prog_indx = 0;((prog_indx < req_indx) && (NULL != node));prog_indx++)
        {
            node = SYSTEMUTIL_DLIST_Next(tfm_update_handle->rec_prog_id_list, node);
        }

        if ((prog_indx >= req_indx) && (node != NULL))
        {
            /* typecast the node to PCDB_RESULT_LIST_DATA */
            resultListData  =  (PCDB_RESULT_LIST_DATA *)SYSTEMUTIL_DLIST_NodeGet(node);

            *prog_id = resultListData->list_data.prog_id;

            ret_status = UMS_TFM_DM_STATUS_OK;

            UMS_TFM_DM_DBG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            __FUNCTION__,
                            "prog_id [%d] = %u", req_indx, resultListData->list_data.prog_id));

        }
    }

    UMS_TFM_DM_FUNC_EXIT(ret_status);
    return ret_status;
}

/*******************************************************************************
            START OF UMS TFM CALLBACK FUNCTION DEFINITIONS
*******************************************************************************/

/*******************************************************************************
 *  @brief Callback for GetAllAvailableTransforms action.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetAllAvailTransfmsResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetAllAvailableTransformsCb(void *request_handle)
{
    SYSTEM_STATUS ret_status = g_transform_cbs.get_all_avail_transfm(request_handle);
    return (ret_status);
}
/*******************************************************************************
 *  @brief Callback for GetAllowedTransforms action.
 *  @param[in] resource - resource to query for list of supported transforms.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetAllowedTranformsResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetAllowedTransformsCb(const struct UMS_TFM_ResourceDesc *resource,
                                                        void *request_handle)
{
    SYSTEM_STATUS ret_status = g_transform_cbs.get_allowed_transfms(resource,request_handle);
    return ret_status;
}

/*******************************************************************************
 *  @brief Callback for StartTransformTask action.
 *  @param[in] resource_array - array of resources to be transformed.
 *  @param[in] num_resources - number of resources in \p resource_array.
 *  @param[in] settings - settings for the transform.
 *  @param[in] overwrite - true if transform will overwrite the existing resource.
 *  @param[in] rollback - true to verify that rollback using the RollbackTransform()
 *                        action is possible for the specified transform.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_DM_Plugin_StartTransformTaskCb().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_StartTransformTaskCb(const struct UMS_TFM_ResourceDesc *resource_array,
                                                  uint32_t num_resources,
                                                  const struct UMS_TFM_Setting *settings_array,
                                                  bool overwrite,
                                                  bool rollback,
                                                  void *request_handle)
{
    SYSTEM_STATUS ret_status = g_transform_cbs.start_transfm_task(resource_array,
                                                        num_resources,
                                                        settings_array,
                                                        overwrite,
                                                        rollback,
                                                        request_handle);
    return (ret_status);
}

/*******************************************************************************
 *  @brief Callback for CancelTransformTask action.
 *  @param[in] transform_id - identifies the transform to cancel.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_CancelTransfmResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_CancelTransformTaskCb(const UMS_String transform_id,
                                                    void *request_handle)
{
    SYSTEM_STATUS ret_status = g_transform_cbs.cancel_transfm_task(transform_id,request_handle);

    return (ret_status);
}

/*******************************************************************************
 *  @brief Callback for GetCurrentTransformStatusList action.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetCurTransfmStListResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This action returns a list of TransformIDs with their current status.
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetCurTransformStListCb(void *request_handle)
{
    SYSTEM_STATUS ret_status = g_transform_cbs.get_cur_transfm_st_list(request_handle);

    return (ret_status);
}

/*******************************************************************************
 *  @brief Callback for CDS:GetTransformTaskResult action.
 *  @param[in] transform_id - identifies the transform to query.
 *  @param[in] result_filter - used to restrict the returned result to only the
 *             objects that are in one of the states as specified by the value
               of this argument.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetTransfmResultResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformTaskResultCb(
                                            const UMS_String transform_id,
                                            const struct UMS_TFM_TransfmTaskResultFilter *result_filter,
                                            void *request_handle)
{
    SYSTEM_STATUS ret_status = g_transform_cbs.get_transfm_task_result(transform_id,
                                                                    result_filter,
                                                                    request_handle);
    return (ret_status);
}

/*******************************************************************************
 *  @brief Callback for CDS:GetTransform action.
 *  @param[in] transform_id - identifies the transform to query.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetTransfmResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This action returns the current parameter settings of the Transform
 *  associated with the \p transform_id argument
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformCb(const UMS_String transform_id,
                                                void *request_handle)
{
    SYSTEM_STATUS ret_status = g_transform_cbs.get_transfms(transform_id,request_handle);
    return (ret_status);
}

/*******************************************************************************
 *  @brief Gets the current TransformStatus to be evented.
 *  @param[in] request_handle - Request handle to identify the notification which was
 *                              passed in UMS_TFM_TransfmStatusUpdate()
 *  @param[out] transfm_status_array - array of transform statuses to be evented.
 *  @param[out] num_status_entries - number of elements in \p transfm_status_array.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  If there is a change in TransformStatus then the UMS client calls
 *  UMS_TFM_TransfmStatusUpdate(). UMS sets a moderation period timer and when
 *  this expires it invokes this callback to get the current status to event.
 *  UMS_TFM_FreeTransfmStatus() is then called to free the supplied current status.
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformStatusCb(void *request_handle,
                                            struct UMS_TFM_TransformStatus **transfm_status_array,
                                            uint32_t *num_status_entries)
{
    SYSTEM_STATUS ret_status = g_transform_cbs.get_transfm_status(request_handle,
                                                                  transfm_status_array,
                                                                  num_status_entries);

    return (ret_status);
}

/*******************************************************************************
  * @brief Gets the position of the Transform Task in the queue as a result of a
                CDS:X_NDS_GetTransformTaskQueuePosition action.
  *  @param[in] transform_task_id - Transform Task of id of the transform
  *  @param[in] request_handle - UMS action request handle to be used when calling
  *             UMS_TFM_GetTransfmTaskQueuePositionResp().
  *  @retval #UMS_TFM_STATUS_OK
  *  @retval #UMS_TFM_STATUS_FAILED
  *
  *  This action returns the current position of the transform task in the queue and the
  *  total no. of tasks in the transform queue
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransfmTaskQueuePositionCb(const UMS_String transform_task_id,
                                                             void *request_handle)
{
    SYSTEM_STATUS ret_status = g_transform_cbs.get_transfm_task_position(transform_task_id,request_handle);
    return (ret_status);
}

/*******************************************************************************
 * @brief Sets the position of the Transform Task in the queue as a result of a
                    CDS:X_NDS_SetTransformTaskQueuePosition action.
 *  @param[in] transform_task_id - Transform Task of id of the transform
 *  @param[in] queue_position - Position to be set for \p transform_task_id
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_SetTransfmTaskQueuePositionResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This action sets the current position of the transform task in the queue.
 *  The range of the position values are (1 - queue_size) with 1 being the head of queue
 ********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_SetTransfmTaskQueuePositionCb(const UMS_String transform_task_id,
                                                                uint32_t queue_position,
                                                                void *request_handle)
{
    SYSTEM_STATUS ret_status = g_transform_cbs.set_transfm_task_position(transform_task_id,
                                                             queue_position,
                                                             request_handle);
    return (ret_status);
}

/*******************************************************************************
 *  @brief Frees the evented current TransformStatus.
 *  @param[in] request_handle - Request handle passed in UMS_TFM_TransfmStatusUpdate()
 *  @param[in] transfm_status_array - array of evented transform statuses.
 *  @param[in] num_status_entries - number of elements in \p transfm_status_array.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  After UMS has evented the TransformStatus it invokes this callback to free
 *  the supplied status. This can be set to NULL if the UMS client is not
 *  dynamically allocating memory for \p transfm_status_array.
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_FreeTransformStatusCb(void *request_handle,
                                            struct UMS_TFM_TransformStatus *transfm_status_array,
                                            uint32_t num_status_entries)
{
    SYSTEM_STATUS ret_status = g_transform_cbs.free_transfm_status(request_handle,
                                            transfm_status_array,
                                            num_status_entries);
    return (ret_status);
}

/*******************************************************************************
 *  @brief Callback for freeing up memory allocated in functionality callback.
 *  @param[in] response_data_array - pointer to the array.
 *  !param [in] num_elements - number of elements to be freed in this callback
 *  @retval #void
********************************************************************************/
void UMS_TFM_DM_Plugin_CurStListFreeCb(void *response_data_array, uint32_t num_elements)
{
    USHORT indx = 0u;
    struct UMS_TFM_TransformStatus *status_array = NULL;

    UMS_TFM_DM_FUNC_ENTRY();

    if(NULL != response_data_array)
    {
        status_array = (struct UMS_TFM_TransformStatus *)response_data_array;

        for(indx = 0; indx < num_elements; indx++)
        {
            if(NULL != (void *)(status_array[indx].transform_task_id))
            {
                UPNP_MGR_MemoryFree((void *)(status_array[indx].transform_task_id));
            }

            if(NULL != (void *)(status_array[indx].transform_task_progress_message))
            {
                UPNP_MGR_MemoryFree((void *)(status_array[indx].transform_task_progress_message));
            }
        }

        /* Free all element structure */
        UPNP_MGR_MemoryFree((void *)(status_array));
    }

    UMS_TFM_DM_FUNC_EXIT(UMS_TFM_DM_STATUS_OK);
}

/*******************************************************************************
 *  @brief Callback for freeing up memory allocated in GetTfmResult callback.
 *  @param[in] response_data_array - pointer to the array.
 *  @retval #void
********************************************************************************/
void UMS_TFM_DM_Plugin_TransformTaskResultFreeCb(void *response_data)
{
    struct UMS_TFM_TransformTaskResult *transform_task_result =
                                            (struct UMS_TFM_TransformTaskResult *)response_data;

    struct UMS_TFM_TransfmObject *object_array = NULL;
    UBYTE object_indx = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    if(NULL != transform_task_result)
    {
        /* Free tafm task id */
        UPNP_MGR_MemoryFree((void *)(transform_task_result->transform_task_id));

        /* single object is supported now */
        if(0u < transform_task_result->num_objects)
        {
            for(object_indx = 0u; object_indx < transform_task_result->num_objects; object_indx++)
            {
                object_array = &transform_task_result->object_array[object_indx];

                if(NULL != object_array)
                {
                    /* Free CDS object ID */
                    UMS_CDS_FreeCdsObjId(object_array->object_id);

                    /* Free res object ID */
                    UPNP_MGR_MemoryFree((void *)(object_array->res_id));
                }
            }

            UPNP_MGR_MemoryFree((void *)(transform_task_result->object_array));
        }

        if (NULL != transform_task_result->transform_task_progress_message)
        {
            UPNP_MGR_MemoryFree((void *)(transform_task_result->transform_task_progress_message));
        }

        /* Free transform result structure here */
        UPNP_MGR_MemoryFree((void *)(transform_task_result));
    }

    UMS_TFM_DM_FUNC_EXIT(UMS_TFM_DM_STATUS_OK);
}


/*******************************************************************************
 *  @brief Function for CDS:GetTransform action.
 *  @param[in] transform_id - identifies the transform to query.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetTransfmResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This action returns the current parameter settings of the Transform
 *  associated with the \p transform_id argument
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransform(const UMS_String transform_id,
                                                void *request_handle)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_FAILED;

    return (ret_status);
}

/*******************************************************************************
 *  @brief Function for GetAllAvailableTransforms action.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_DM_Plugin_GetAllAvailableTransformsValidCb().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetAllAvailableTransforms(void *request_handle)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    SYSTEM_STATUS  ret_status = UMS_TFM_STATUS_FAILED;

    UMS_TFM_DM_FUNC_ENTRY();

    if(NULL != request_handle)
    {
        /* Get all available transforms and send response to UMS */
        status = GetAllTransforms(request_handle, UMS_TFM_GetAllAvailTransfmsResp);

        /* map status values */
        ret_status = MapTfm_Status_To_Ums(status);
    }
    else
    {
        ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
    }

    UMS_TFM_DM_FUNC_EXIT(ret_status);
    return (ret_status);
}


/*******************************************************************************
 *  @brief Callback for GetAllowedTransforms action.
 *  @param[in] resource - resource to query for list of supported transforms.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetAllowedTranformsResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetAllowedTransforms(const struct UMS_TFM_ResourceDesc *resource,
                                                        void *request_handle)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    SYSTEM_STATUS  ret_status = UMS_TFM_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle = NULL;

    UMS_TFM_DM_FUNC_ENTRY();

    /***************************************************************************
            ALL TRANSCODING PROFILES ARE SUPPORTED ON ALL OBJECTS/PROGRAMS
    ***************************************************************************/
    if((NULL != resource) && (NULL != request_handle) && IsResourceObjectValid(resource->object, &object_handle))
    {
        /* Get all allowed transforms and send response to UMS */
        status = GetAllTransforms(request_handle, UMS_TFM_GetAllowedTransfmsResp);

        /* map status values */
        ret_status = MapTfm_Status_To_Ums(status);
    }
    else
    {
        ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
    }

    UMS_TFM_DM_FUNC_EXIT(ret_status);
    return (ret_status);
}

/*******************************************************************************
 *  @brief Callback for StartTransformTask action.
 *  @param[in] resource_array - array of resources to be transformed.
 *  @param[in] num_resources - number of resources in \p resource_array.
 *  @param[in] settings - settings for the transform.
 *  @param[in] overwrite - true if transform will overwrite the existing resource.
 *  @param[in] rollback - true to verify that rollback using the RollbackTransform()
 *                        action is possible for the specified transform.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetAllowedTransfmsResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_StartTransformTask(const struct UMS_TFM_ResourceDesc *resource_array,
                                                  uint32_t num_resources,
                                                  const struct UMS_TFM_Setting *settings_array,
                                                  bool overwrite,
                                                  bool rollback,
                                                  void *request_handle)
{
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_FAILED;
    UMS_DM_TRANSCODER_PROFILE  in_profile = {0};
    ULONG object_id = 0u;
    ULONG profile_id = 0u;
    UMS_TFM_DM_FUNC_ENTRY();

    /* parameter validation and only if this Transform supported */
    if((false == overwrite) && (false == rollback) && (NULL != resource_array) && (NULL != settings_array) && (NULL != request_handle) &&
        (1u == num_resources) && (true == IsTransformSupported((const char *)settings_array->transform_name)))
    {
        do
        {
            /* read all resources/objects in an array */
            status = GetObjectIDFromTfmResource(resource_array, (ULONG)num_resources, (ULONG *)&object_id);

            if(UMS_TFM_DM_STATUS_NO_SUCH_OBJECT == status)
            {
                /* setting response to UMS*/
                (void)UMS_TFM_StartTransfmTaskResp((void *)request_handle,
                                                (const UMS_String)NULL,
                                                (uint32_t)UPNP_ERROR_NO_SUCH_TFM_RESOURCE);

                ret_status = UMS_TFM_STATUS_OK;

                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_DM_ReadAllResources failed !"));
                break;
            }

            /* read transform settings */
            status = ReadTransformsParams(settings_array, &in_profile);

            if(UMS_TFM_DM_STATUS_OK != status)
            {
                ret_status = UMS_TFM_STATUS_FAILED;
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_DM_ReadParams failed !"));
                break;
            }

            /* match transform settings to a profile id */
            status = GetTranscodeProfileID(&in_profile, &profile_id);
            if(UMS_TFM_DM_STATUS_OK != status)
            {
                ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"GetTranscodeProfileID failed !"));
                break;
            }

            /* form start transform request and send to engine */
            if(UMS_TFM_DM_STATUS_OK != UMS_TFM_DM_SendStartTransformReq(object_id,
                                                                    profile_id,
                                                                    (void *)request_handle))
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_DM_SendStartTransformReq failed !"));
            }
            else
            {
                /* item transcode request posting to engine is success */
                ret_status = UMS_TFM_STATUS_OK;
            }

        }while(false);
    }
    else
    {
        ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"Memory Allocation failed !"));
    }

    UMS_TFM_DM_FUNC_EXIT(ret_status);
    return (ret_status);
}

/*******************************************************************************
 *  @brief Callback for CancelTransformTask action.
 *  @param[in] transform_id - identifies the transform to cancel.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_CancelTransfmResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_CancelTransformTask(const UMS_String transform_id,
                                                    void *request_handle)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_FAILED;
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    ULONG program_id = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    /* parameter validation */
    if((NULL != transform_id) && (NULL != request_handle))
    {
        /* get transcode program id from transform id */
        status = UMS_TFM_DM_GetProgIDFromTfmTaskID((const char *)transform_id, &program_id);

        if(UMS_TFM_DM_STATUS_OK == status)
        {
            /* Send request to Engine */
            if(UMS_TFM_DM_STATUS_OK != UMS_TFM_DM_SendCancelTransformReq(program_id, request_handle))
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Sending event to enge failed !"));
            }
            else
            {
                /* cancel transcode request posting to engine is success */
                ret_status = UMS_TFM_STATUS_OK;
            }
        }
        else
        {
            ret_status = UPNP_ERROR_NO_SUCH_TRANSFORM_TASK;
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_DM_GetProgIDFromTfmTaskID failed !"));
        }
    }
    else
    {
        ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"invalid parameter !"));
    }

    UMS_TFM_DM_FUNC_EXIT(ret_status);
    return (ret_status);
}

/*******************************************************************************
 *  @brief Callback for GetCurrentTransformStatusList action.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetCurTransfmStListResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This action returns a list of TransformIDs with their current status.
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetCurTransformStList(void *request_handle)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_FAILED;
    UMS_TFM_DM_LIST_HANDLE *tfm_list_handle = NULL;
    struct UMS_TFM_TransformStatus *status_array = NULL;
    ULONG num_statuses = 0u;
    uint32_t upnp_error_code = UMS_DM_SOAP_E_ACTION_SUCCESS;

    UMS_TFM_DM_FUNC_ENTRY();

    /* parameter validation */
    if(NULL != request_handle)
    {
        if(UMS_TFM_DM_STATUS_OK == GetTranscodeProgList(&tfm_list_handle))
        {
            /* validate the results are more then zero */
            if(true == CheckIfResultsFound(tfm_list_handle->total_num_items))
            {
                if(UMS_TFM_DM_STATUS_OK == GetTranscodeProgStatusList(tfm_list_handle->PcdbSessionHandle,
                                                                  tfm_list_handle->total_num_items,
                                                                  GetSearchSessionProgID,
                                                                  (void *)tfm_list_handle,
                                                                      &num_statuses,
                                                                      &status_array))
                {
                    ret_status = UMS_TFM_STATUS_OK;
                }
            }
            else
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,
                                "No transforms booked currently "));
            }

            /* send response to UMS */
            ret_status = UMS_TFM_GetCurTransfmStListResp(request_handle,
                                                         status_array,
                                                         num_statuses,
                                                         UMS_TFM_DM_Plugin_CurStListFreeCb,
                                                         upnp_error_code);


            if (tfm_list_handle->PcdbSessionHandle != PCDB_INVALID_SESSION_HANDLE)
            {
                /* close PCDB search session */
                (void)PCDB_CloseSearch(tfm_list_handle->PcdbSessionHandle);

                /* Release pcdb session */
                (void)PCDB_ReleaseSession(tfm_list_handle->PcdbSessionHandle);

                /* Free List handle here */
                if(UMS_TFM_IsValidListHandle(tfm_list_handle))
                {
                    UMS_TFM_FreeListHandle(tfm_list_handle);
                }
            }
        }
        else
        {
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_DM_GetTransProgramsList failed !"));
        }
    }
    else
    {
        ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"invalid parameter !"));
    }

    UMS_TFM_DM_FUNC_EXIT(ret_status);
    return (ret_status);
}

/*******************************************************************************
 *  @brief Callback for CDS:GetTransformTaskResult action.
 *  @param[in] transform_id - identifies the transform to query.
 *  @param[in] result_filter - used to restrict the returned result to only the
 *             objects that are in one of the states as specified by the value
               of this argument.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetTransfmResultResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformTaskResult(
                                            const UMS_String transform_id,
                                            const struct UMS_TFM_TransfmTaskResultFilter *result_filter,
                                            void *request_handle)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_FAILED;
    SYSTEM_STATUS ums_status = UMS_TFM_STATUS_FAILED;
    XSTATUS pcdb_status = XSTATUS_ERROR;
    XBOOL is_pcdb_ready = XFALSE;
    PCDB_SESSION_HANDLE PcdbSessionHandle = PCDB_INVALID_SESSION_HANDLE;
    PCDB_SEARCH_PARAM pSearchParam;
    PCDB_SESSION_DATA session_data = {PCDB_SESSION_TYPE_UNDEF};
    UMS_TFM_DM_PLUGIN_PCDB_SEARCH_INFO *handle = NULL;
    struct UMS_TFM_TransformTaskResult *transform_task_result = NULL;
    UBYTE sem_err = OS_NO_ERR;

    UMS_TFM_DM_FUNC_ENTRY();

    UMS_TFM_DM_DBG((CORE_SEVERITY_ENTRY,INS_FILE_LINE,__FUNCTION__,"transform_id = %s, result_filter = 0x%x, request_handle = 0x%x!",
                        transform_id, result_filter, request_handle));

    /* check whether DB is ready */
    pcdb_status = PCDB_IsDBReady(&is_pcdb_ready);

    if((NULL != transform_id) && (NULL != result_filter) &&
                    (NULL != request_handle) && IsValidResultFilter(result_filter))
    {
        if((XSTATUS_OK == pcdb_status) && (XTRUE == is_pcdb_ready))
        {
            /* Initialize the search parameter */
            memset((void *)&pSearchParam, 0x0, sizeof(pSearchParam));

            if(OK == PrepareSearchParam((const char *)transform_id, &pSearchParam))
            {
                /* Default Language and Encoding Strings */
                SetDefaultLangAndEncodingParams(&pSearchParam);

                /* validate search parameters */
                pcdb_status = PCDB_ValidateParam(&pSearchParam);

                if(pcdb_status == XSTATUS_OK)
                {
                    /* pcdb Search Session Type */
                    session_data.session_type = PCDB_SESSION_TYPE_SEARCH;

                    /* create a pcdb Search Session */
                    if (XSTATUS_OK == PCDB_CreateSessionEx(g_tfm_plugin_master.pcdb_client.handle,
                                                        session_data, &PcdbSessionHandle))
                    {

                        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"client_handle = 0x%x, PcdbSessionHandle = 0x%x",
                                                        g_tfm_plugin_master.pcdb_client.handle, PcdbSessionHandle));

                        if(OK == UMS_TFM_GetFreeSearchSessionHandle(&handle))
                        {
                            /* Perform the search */
                            handle->search_handle = PcdbSessionHandle;
                            handle->search_status = PCDB_SEARCH_STATUS_UNDEF;
                            handle->actual_num_results = 0u;

                            /* This search is going to return record program id which has at transcode entry in the state queried on */
                            if(XSTATUS_OK == PCDB_StartSearch(PcdbSessionHandle,
                                                                &pSearchParam,
                                                                (PCDB_CLIENT_USER_DATA)handle))
                            {
                                /* Pend on the semaphore, untill the search callback is called by PCDB notifying the search statusor timeout occurs */
                                OSSemPend(g_tfm_plugin_master.ums_tfm_dm_pcdb_sync_sem, TFM_TRANS_RESULT_SEARCH_TIMEOUT, &sem_err);

                                UMS_TFM_DM_DBG((CORE_SEVERITY_NONE,INS_FILE_LINE,__FUNCTION__,"PCDB search is complete"));

                                if((PCDB_SEARCH_STATUS_COMPLETED == handle->search_status) ||
                                            (PCDB_SEARCH_STATUS_PARTIAL == handle->search_status))
                                {
                                    /* check if the transcode item found */
                                    if(sem_err == OS_NO_ERR)
                                    {
                                        if (0u == handle->actual_num_results)
                                        {
                                            /* successfully generated transform result */
                                            ums_status = UMS_TFM_GetTransfmTaskResultResp(request_handle,
                                                                                          NULL,
                                                                                          NULL,
                                                                                          UPNP_ERROR_NO_SUCH_TRANSFORM_TASK);
                                            if(UMS_TFM_STATUS_OK == ums_status)
                                            {
                                                ret_status = UMS_TFM_STATUS_OK;
                                            }
                                        }
                                        else if (1u == handle->actual_num_results)
                                        {
                                            /* allocate memory for response struct */
                                            transform_task_result = (struct UMS_TFM_TransformTaskResult *)
                                                                    UPNP_MGR_MemoryAllocate(sizeof(struct UMS_TFM_TransformTaskResult));

                                            if(NULL != transform_task_result)
                                            {
                                                memset(transform_task_result, 0, sizeof(struct UMS_TFM_TransformTaskResult));

                                                /* search success, update the list with results meta data */
                                                if(OK == GetTranscodeInfoAndFormatTfmResult(transform_id, PcdbSessionHandle, transform_task_result))
                                                {
                                                    /* successfully generated transform result */
                                                    ums_status = UMS_TFM_GetTransfmTaskResultResp(request_handle,
                                                                                            transform_task_result,
                                                                                            UMS_TFM_DM_Plugin_TransformTaskResultFreeCb,
                                                                                            UMS_DM_SOAP_E_ACTION_SUCCESS);
                                                    if(UMS_TFM_STATUS_OK == ums_status)
                                                    {
                                                        ret_status = UMS_TFM_STATUS_OK;
                                                    }
                                                    else
                                                    {
                                                        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,
                                                                        "UMS_TFM_GetTransfmTaskResultResp Failed ums_status = 0x%x!", ums_status));
                                                    }
                                                }
                                                else
                                                {
                                                    /* Free Transform_task_result if GetTranscodeInfoAndFormatTfmResult fails*/
                                                    UMS_TFM_DM_Plugin_TransformTaskResultFreeCb(transform_task_result);
                                                }
                                            }
                                            else
                                            {
                                                /* memory allocation failed */
                                                UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"Mem Alloction Failed!"));
                                            }
                                        }
                                    }
                                    else
                                    {
                                        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Semaphore Time out or No results Found !"));
                                    }
                                }

                                /* close search */
                                PCDB_CloseSearch(PcdbSessionHandle);
                            }

                            /* Releasing the search session handle */
                            UMS_TFM_FreeSearchSessionHandle(handle);
                        }

                        /* release session aquired */
                        PCDB_ReleaseSession(PcdbSessionHandle);
                    }
                    else
                    {
                         /* PCDB_CreateSessionEx failed */
                         UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"PCDB_CreateSessionEx Failed!"));
                    }
                }

                /*Search is over. So free up the memory used for search query independent of search status*/
                UPNP_MGR_MemoryFree(pSearchParam.pParam_bag);
            }
            else
            {
                /* preparing search param failed */
                ret_status = UPNP_ERROR_NO_SUCH_TRANSFORM_TASK;
                UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"PrepareSearchParam Failed!"));
            }
        }
        else
        {
            /* PCDB is not READY */
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"DB not READY !"));
        }
    }
    else
    {
        ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
        UMS_TFM_DM_DBG((CORE_SEVERITY_FATAL,INS_FILE_LINE,__FUNCTION__,"Invalid Parameter !"));
    }

    UMS_TFM_DM_FUNC_EXIT(ret_status);
    return (ret_status);
}

/*******************************************************************************
 *  @brief Gets the current TransformStatus to be evented.
 *  @param[in] request_handle - Request handle to identify the notification which was
 *                              passed in UMS_TFM_TransfmStatusUpdate()
 *  @param[out] transfm_status_array - array of transform statuses to be evented.
 *  @param[out] num_status_entries - number of elements in \p transfm_status_array.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  If there is a change in TransformStatus then the UMS client calls
 *  UMS_TFM_TransfmStatusUpdate(). UMS sets a moderation period timer and when
 *  this expires it invokes this callback to get the current status to event.
 *  UMS_TFM_FreeTransfmStatus() is then called to free the supplied current status.
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformStatus(void *request_handle,
                                            struct UMS_TFM_TransformStatus **transfm_status_array,
                                            uint32_t *num_status_entries)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_FAILED;
    UMS_TFM_DM_STATUS_HANDLE *tfm_update_handle = NULL;

    UMS_TFM_DM_FUNC_ENTRY();

    if (NULL != request_handle)
    {
        tfm_update_handle = (UMS_TFM_DM_STATUS_HANDLE *)request_handle;

        if (UMS_TFM_DM_STATUS_OK == GetTranscodeProgStatusList(tfm_update_handle->session_handle,
                                                tfm_update_handle->rec_prog_id_count,
                                                GetUpdateSessionProgID,
                                                (void *)tfm_update_handle,
                                                num_status_entries,
                                                transfm_status_array))
        {
            ret_status = UMS_TFM_STATUS_OK;
        }
    }

    return ret_status;
}

/*******************************************************************************
  * @brief Gets the position of the Transform Task in the queue as a result of a
                CDS:X_NDS_GetTransformTaskQueuePosition action.
  *  @param[in] transform_task_id - Transform Task of id of the transform
  *  @param[in] request_handle - UMS action request handle to be used when calling
  *             UMS_TFM_GetTransfmTaskQueuePositionResp().
  *  @retval #UMS_TFM_STATUS_OK
  *  @retval #UMS_TFM_STATUS_FAILED
  *
  *  This action returns the current position of the transform task in the queue and the
  *  total no. of tasks in the transform queue
********************************************************************************/
 SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransfmTaskQueuePosition(const UMS_String transform_task_id,
                                                             void *request_handle)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_FAILED;
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    ULONG trans_program_id = 0u;

    UMS_TFM_DM_FUNC_ENTRY();

    /* parameter validation */
    if((NULL != transform_task_id) && (NULL != request_handle))
    {
        /* get transcode program id from transform task id */
         status = UMS_TFM_DM_GetProgIDFromTfmTaskID((const char *)transform_task_id, &trans_program_id);

        if(UMS_TFM_DM_STATUS_OK == status)
        {
            /* Send request to Engine */
            if(UMS_TFM_DM_STATUS_OK != UMS_TFM_DM_SendGetQueuePosReq(trans_program_id, request_handle))
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Sending event to enge failed !"));
            }
            else
            {
                /* get transcode item queue position request posting to engine is success */
                ret_status = UMS_TFM_STATUS_OK;
            }
        }
        else
        {
            ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
             UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_DM_GetProgIDFromTfmTaskID failed !"));
        }
    }
    else
    {
        ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"invalid parameter !"));
    }

    UMS_TFM_DM_FUNC_EXIT(ret_status);
    return (ret_status);
}

 /*******************************************************************************
 * @brief Sets the position of the Transform Task in the queue as a result of a
                    CDS:X_NDS_SetTransformTaskQueuePosition action.
 *  @param[in] transform_task_id - Transform Task of id of the transform
 *  @param[in] queue_position - Position to be set for \p transform_task_id
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_SetTransfmTaskQueuePositionResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This action sets the current position of the transform task in the queue.
 *  The range of the position values are (1 - queue_size) with 1 being the head of queue
 ********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_SetTransfmTaskQueuePosition(const UMS_String transform_task_id,
                                                                uint32_t queue_position,
                                                                void *request_handle)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_FAILED;
    UMS_TFM_DM_STATUS status = UMS_TFM_DM_STATUS_FAILED;
    ULONG trans_program_id = 0u;
    UBYTE sem_err = OS_NO_ERR;

    UMS_TFM_DM_FUNC_ENTRY();

    /* parameter validation */
    if((NULL != transform_task_id) && (NULL != request_handle) && (queue_position > 0u))
    {
        /* get transcode program id from transform task id */
        status = UMS_TFM_DM_GetProgIDFromTfmTaskID((const char *)transform_task_id, &trans_program_id);

        if(UMS_TFM_DM_STATUS_OK == status)
        {
            /* Send request to Engine */
            if(UMS_TFM_DM_STATUS_OK != UMS_TFM_DM_SendSetQueuePosReq(trans_program_id,
                                                                    queue_position,
                                                                    request_handle))
            {
                UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"Sending event to enge failed !"));
            }
            else
            {
                /* set transcode item queue position request posting to engine is success */
                OSSemPend(g_tfm_plugin_master.ums_tfm_dm_pcdb_sync_sem, 0u, &sem_err);
                ret_status = UMS_TFM_STATUS_OK;
            }
        }
        else
        {
            ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
            UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"UMS_TFM_DM_GetProgIDFromTfmTaskID failed !"));
        }
    }
    else
    {
        ret_status = UMS_TFM_STATUS_INVALID_PARAMETER;
        UMS_TFM_DM_DBG((CORE_SEVERITY_WARNING,INS_FILE_LINE,__FUNCTION__,"invalid parameter !"));
    }

    UMS_TFM_DM_FUNC_EXIT(ret_status);
    return (ret_status);
}


/*******************************************************************************
 *  @brief Frees the evented current TransformStatus.
 *  @param[in] request_handle - Request handle passed in UMS_TFM_TransfmStatusUpdate()
 *  @param[in] transfm_status_array - array of evented transform statuses.
 *  @param[in] num_status_entries - number of elements in \p transfm_status_array.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  After UMS has evented the TransformStatus it invokes this callback to free
 *  the supplied status. This can be set to NULL if the UMS client is not
 *  dynamically allocating memory for \p transfm_status_array.
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_FreeTransformStatus(void *request_handle,
                                            struct UMS_TFM_TransformStatus *transfm_status_array,
                                            uint32_t num_status_entries)
{
    SYSTEM_STATUS ret_status = UMS_TFM_STATUS_FAILED;
    UMS_TFM_DM_STATUS_HANDLE *tfm_update_handle = NULL;

    UMS_TFM_DM_Plugin_CurStListFreeCb(transfm_status_array, num_status_entries);

    if (NULL != request_handle)
    {
        tfm_update_handle = (UMS_TFM_DM_STATUS_HANDLE *)request_handle;
        PCDB_ResultList_Free(tfm_update_handle->rec_prog_id_list);
        UPNP_MGR_MemoryFree(request_handle);
    }

    return (ret_status);
}

/*******************************************************************************
 *  @brief Callback for GetAllAvailableTransforms action.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetAllAvailTransfmsResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetAllAvailableTransformsNullCb(void *request_handle)
{
    SYSTEM_STATUS ums_status = UMS_TFM_GetAllAvailTransfmsResp(request_handle,
                                                               NULL,
                                                               NULL,
                                                               UPNP_ERROR_TRANSCODE_FEATURE_NOT_SUPPORTED);

    if(UMS_TFM_STATUS_OK != ums_status)
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,"NULL UMS_TFM_GetAllAvailTransfmsResp failed: ums_status = %u", ums_status));
        return UMS_TFM_STATUS_FAILED;
    }

    return UMS_TFM_STATUS_OK;

}

/*******************************************************************************
 *  @brief Function for  NULL GetAllowedTransforms action.
 *  @param[in] resource - resource to query for list of supported transforms.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetAllowedTranformsResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetAllowedTransformsNullCb(const struct UMS_TFM_ResourceDesc *resource,
                                                        void *request_handle)
{
    SYSTEM_STATUS ums_status = UMS_TFM_GetAllowedTransfmsResp(request_handle,
                                                              NULL,
                                                              NULL,
                                                              UPNP_ERROR_TRANSCODE_FEATURE_NOT_SUPPORTED);

    if(UMS_TFM_STATUS_OK != ums_status)
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,"NULL UMS_TFM_GetAllowedTransfmsResp failed: ums_status = %u", ums_status));
        return UMS_TFM_STATUS_FAILED;
    }

    return UMS_TFM_STATUS_OK;
}

/*******************************************************************************
 *  @brief Function for  NULL StartTransformTask action.
 *  @param[in] resource_array - array of resources to be transformed.
 *  @param[in] num_resources - number of resources in \p resource_array.
 *  @param[in] settings - settings for the transform.
 *  @param[in] overwrite - true if transform will overwrite the existing resource.
 *  @param[in] rollback - true to verify that rollback using the RollbackTransform()
 *                        action is possible for the specified transform.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_DM_Plugin_StartTransformTaskCb().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *  @retval #UMS_TFM_STATUS_INVALID_PARAMETER
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_StartTransformTaskNullCb(const struct UMS_TFM_ResourceDesc *resource_array,
                                                  uint32_t num_resources,
                                                  const struct UMS_TFM_Setting *settings_array,
                                                  bool overwrite,
                                                  bool rollback,
                                                  void *request_handle)
{
    SYSTEM_STATUS ums_status = UMS_TFM_StartTransfmTaskResp(request_handle,
                                                            NULL,
                                                            UPNP_ERROR_TRANSCODE_FEATURE_NOT_SUPPORTED);
    if(UMS_TFM_STATUS_OK != ums_status)
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,"NULL UMS_TFM_StartTransfmTaskResp failed: ums_status = %u", ums_status));
        return UMS_TFM_STATUS_FAILED;
    }

    return UMS_TFM_STATUS_OK;
}

/*******************************************************************************
 *  @brief Function for  NULL  CancelTransformTask action.
 *  @param[in] transform_id - identifies the transform to cancel.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_CancelTransfmResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_CancelTransformTaskNullCb(const UMS_String transform_id,
                                                    void *request_handle)
{
    SYSTEM_STATUS ums_status = UMS_TFM_CancelTransfmTaskResp(request_handle,UPNP_ERROR_TRANSCODE_FEATURE_NOT_SUPPORTED);

    if(UMS_TFM_STATUS_OK != ums_status)
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,"NULL UMS_TFM_CancelTransfmTaskResp failed: ums_status = %u", ums_status));
        return UMS_TFM_STATUS_FAILED;
    }

    return UMS_TFM_STATUS_OK;
}

/*******************************************************************************
 *  @brief Function for  NULL  GetCurrentTransformStatusList action.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetCurTransfmStListResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This action returns a list of TransformIDs with their current status.
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetCurTransformStListNullCb(void *request_handle)
{
    SYSTEM_STATUS ums_status = UMS_TFM_GetCurTransfmStListResp(request_handle,
                                                               NULL,
                                                               0,
                                                               NULL,
                                                               UPNP_ERROR_TRANSCODE_FEATURE_NOT_SUPPORTED);

    if(UMS_TFM_STATUS_OK != ums_status)
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,
                                "NULL UMS_TFM_GetCurTransfmStListResp failed: ums_status = %u", ums_status));
        return UMS_TFM_STATUS_FAILED;
    }

    return UMS_TFM_STATUS_OK;

}

/*******************************************************************************
 *  @brief Function for  NULL CDS:GetTransformTaskResult action.
 *  @param[in] transform_id - identifies the transform to query.
 *  @param[in] result_filter - used to restrict the returned result to only the
 *             objects that are in one of the states as specified by the value
               of this argument.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetTransfmResultResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformTaskResultNullCb(
                                            const UMS_String transform_id,
                                            const struct UMS_TFM_TransfmTaskResultFilter *result_filter,
                                            void *request_handle)
{
    SYSTEM_STATUS ums_status = UMS_TFM_GetTransfmTaskResultResp(request_handle,
                                                                0,
                                                                NULL,
                                                                UPNP_ERROR_TRANSCODE_FEATURE_NOT_SUPPORTED);
    if(UMS_TFM_STATUS_OK != ums_status)
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,
                                "NULL UMS_TFM_GetTransfmTaskResultResp failed: ums_status = %u", ums_status));
        return UMS_TFM_STATUS_FAILED;
    }

    return UMS_TFM_STATUS_OK;
}

/*******************************************************************************
 *  @brief Function for  NULL  CDS:GetTransform action.
 *  @param[in] request_handle - Request handle passed in UMS_TFM_TransfmStatusUpdate()
 *  @param[in] transform_id - identifies the transform to query.
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_GetTransfmResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This action returns the current parameter settings of the Transform
 *  associated with the \p transform_id argument
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformNullCb(const UMS_String transform_id,
                                                void *request_handle)
{
    return UMS_TFM_STATUS_FAILED;
}

/*******************************************************************************
 *  @brief Function for  Getting the current TransformStatus to be evented.
 *  @param[out] transfm_status_array - array of transform statuses to be evented.
 *  @param[out] num_status_entries - number of elements in \p transfm_status_array.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  If there is a change in TransformStatus then the UMS client calls
 *  UMS_TFM_TransfmStatusUpdate(). UMS sets a moderation period timer and when
 *  this expires it invokes this callback to get the current status to event.
 *  UMS_TFM_FreeTransfmStatus() is then called to free the supplied current status.
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransformStatusNullCb(void *request_handle,
                                            struct UMS_TFM_TransformStatus **transfm_status_array,
                                            uint32_t *num_status_entries)
{
    return UMS_TFM_STATUS_FAILED;
}

/*******************************************************************************
  * @brief Gets the position of the Transform Task in the queue as a result of a
                CDS:X_NDS_GetTransformTaskQueuePosition action.
  *  @param[in] transform_task_id - Transform Task of id of the transform
  *  @param[in] request_handle - UMS action request handle to be used when calling
  *             UMS_TFM_GetTransfmTaskQueuePositionResp().
  *  @retval #UMS_TFM_STATUS_OK
  *  @retval #UMS_TFM_STATUS_FAILED
  *
  *  This action returns the current position of the transform task in the queue and the
  *  total no. of tasks in the transform queue
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_GetTransfmTaskQueuePositionNullCb(const UMS_String transform_task_id,
                                                             void *request_handle)
{
    SYSTEM_STATUS ums_status = UMS_TFM_GetTransfmTaskQueuePositionResp(NULL,
                                                                       0,
                                                                       0,
                                                                       UPNP_ERROR_TRANSCODE_FEATURE_NOT_SUPPORTED);

    if(UMS_TFM_STATUS_OK != ums_status)
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,
                                "NULL UMS_TFM_GetTransfmTaskQueuePositionResp failed: ums_status = %u", ums_status));
        return UMS_TFM_STATUS_FAILED;
    }

    return UMS_TFM_STATUS_OK;
}

/*******************************************************************************
 * @brief Sets the position of the Transform Task in the queue as a result of a
                    CDS:X_NDS_SetTransformTaskQueuePosition action.
 *  @param[in] transform_task_id - Transform Task of id of the transform
 *  @param[in] queue_position - Position to be set for \p transform_task_id
 *  @param[in] request_handle - UMS action request handle to be used when calling
 *             UMS_TFM_SetTransfmTaskQueuePositionResp().
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  This action sets the current position of the transform task in the queue.
 *  The range of the position values are (1 - queue_size) with 1 being the head of queue
 ********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_SetTransfmTaskQueuePositionNullCb(const UMS_String transform_task_id,
                                                                uint32_t queue_position,
                                                                void *request_handle)
{
    /* Send Set Transform Item Queue Position response to UMS */
    SYSTEM_STATUS ums_status = UMS_TFM_SetTransfmTaskQueuePositionResp(request_handle,
                                                                       UPNP_ERROR_TRANSCODE_FEATURE_NOT_SUPPORTED);

    if(UMS_TFM_STATUS_OK != ums_status)
    {
        UMS_TFM_DM_DBG((CORE_SEVERITY_NONE ,INS_FILE_LINE,__FUNCTION__,
                    "NULL UMS_TFM_SetTransfmTaskQueuePositionResp failed: ums_status = %u", ums_status));
        return UMS_TFM_STATUS_FAILED;
    }
    return UMS_TFM_STATUS_OK;
}

/*******************************************************************************
 *  @brief Frees the evented current TransformStatus.
 *  @param[in] request_handle - Request handle passed in UMS_TFM_TransfmStatusUpdate()
 *  @param[in] transfm_status_array - array of evented transform statuses.
 *  @param[in] num_status_entries - number of elements in \p transfm_status_array.
 *  @retval #UMS_TFM_STATUS_OK
 *  @retval #UMS_TFM_STATUS_FAILED
 *
 *  After UMS has evented the TransformStatus it invokes this callback to free
 *  the supplied status. This can be set to NULL if the UMS client is not
 *  dynamically allocating memory for \p transfm_status_array.
********************************************************************************/
SYSTEM_STATUS UMS_TFM_DM_Plugin_FreeTransformStatusNullCb(void *request_handle,
                                            struct UMS_TFM_TransformStatus *transfm_status_array,
                                            uint32_t num_status_entries)
{
    return UMS_TFM_STATUS_FAILED;
}

