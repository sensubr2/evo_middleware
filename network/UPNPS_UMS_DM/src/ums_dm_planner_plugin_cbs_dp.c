/*****************************************************************************
*  Copyright (c) 2015  : CISCO VIDEO TECHNOLOGIES Limited
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Limited without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name           : Companion Device
*  Task/Module Name       : UMS Data Manager
*  File Name              : ums_dm_planner_plugin_cbs_dp.c
*  Author                 : Dhinakaran K
*  Originated             :
*
*  Description            : This file contains the UMS/PCDB callback functions implementation of
*                           Planner Plugin
*
******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e72 -e607*/
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

#include "type.h"
#include "ucos.h"
#include "device.h"
#include "xtvtypes.h"
#include "x37_ctlg.h"
#include "x37_common.h"
#include "x37_psched.h"

#include "systemtime.h"

#include "apitype.h"
#include "apievent.h"
#include "apixdbg.h"

#include "coredbg.h"
#include "coretask.h"
#include "upnp_mgr.h"
#include "enqutils.h"
#include "hditype.h"
#include "hdishim_transcoder.h"
#include "transcoder.h"
#include "ums_cds.h"
#ifdef ENABLE_SYNC_AND_GO
#include "ums_tfm.h"
#endif
#include "ums_cds_callbacks.h"
#include "ums_fmt.h"
#include "ums_scp_tree.h"
#include "ums_scp_tree_stack.h"
#include "ums_srs.h"

#include "ums_dm_mw_if.h"
#include "ums_dm.h"

#include "ums_dm_planner_plugin_dp.h"
#include "ums_dm_planner_plugin_int.h"
#include "ums_dm_planner_callbacks.h"
#include "ums_dm_planner_plugin_if.h"
#ifdef ENABLE_SYNC_AND_GO
#include "ums_tfm_dm_plugin_cbs.h"
#include "ums_tfm_dm_plugin.h"
#endif
#include "ums_dm_planner_plugin_int.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/


#ifndef UNUSED_PARAMETER
#define UNUSED_PARAMETER(x) (x = x)
#endif
#define MS_TO_SECS (1000)

#define MIN(a,b) ((a <= b) ? a : b)


#define CLOCK_TICKS_PER_SEC  (100) /* Number of system ticks per second
                                                                 assuming clock tick time is 10 MS. */

#define UPDATE_OBJ_RESP_TIMEOUT (10 * CLOCK_TICKS_PER_SEC)

#define MAX_CDS_QUERY_STRING_LENGTH        4096


#define SERVICE_TYPE_DIGITAL      "DIGITAL"
#define SERVICE_TYPE_SI           "SI"
#define DVB_RATING_TYPE           "nds.com_internal"
#define RES_PROTOCOL_INFO         "internal:%s:*:*"
#define EVENT_ID_TYPE             "SI_PROGRAMID"
#define SERIES_ID_TYPE            "nds.com_SID"

/* Protocol information related to content streaming */
#define RES_CONTENT_STREAMING_PROTOCOL_PREFIX    "http-get:*: X-nds-vgtranscode/mpeg:"  /* http get protocol prefix */

/* DLNA ORG Flags related defines */
#define RES_CONTENT_STREAMING_PROTOCOL_DLNA_ORG_PN  "DLNA.ORG_PN"
#define RES_CONTENT_STREAMING_PROTOCOL_DLNA_ORG_OP  "DLNA.ORG_OP"
#define RES_CONTENT_STREAMING_PROTOCOL_DLNA_ORG_CI  "DLNA.ORG_CI"
#define RES_CONTENT_STREAMING_PROTOCOL_DLNA_ORG_FLAGS  "DLNA.ORG_FLAGS"
#define RES_CONTENT_STREAMING_PROTOCOL_DLNA_ORG_FLAGS_RESERVED_DATA  "000000000000000000000000"

/* Usage info related to content streaming URL. Currently it is hard coded. */
#define RES_CONTENT_STREAMING_USAGE_INFO            "This content is in 16:9 Aspect Ratio"

#define MAX_LEN_OF_IPV4_ADDRESS            16 /*XXX.XXX.XXX.XXX"*/
#define DB_MAX_DIR_PATH_LENGTH             8

#define MAX_RES_ID_SIZE                    (64)
#define INVALID_UNSIGNED_INTEGER_VALUE     (0xFFFFFFFF)

/* CQ1277031 */
#ifndef UMS_DM_ARA_PLAYBACK_PORT_NO
#define UMS_DM_ARA_PLAYBACK_PORT_NO    (38767u)
#endif

#define UMS_DM_OPTIONAL_URIS_START_INDEX        2
#define UMS_DM_RES_PROP_FILE_URI_INSTANCE       0
#define UMS_DM_RES_PROP_ARA_URI_INSTANCE        1
#define UMS_DM_CONTENT_STREAMING_URL_SCHEME             "http://"
#define UMS_DM_CONTENT_TRANSFER_URL_SCHEME              "http://"

#define DP_BOOK_SQL_STR_LEN                     64
#define PLANNER_DEFAULT_SEARCH_NUM_PARAM_BAGS   (1)
#define MAX_EVENT_NAME_LENGTH                   60
extern UMS_DM_PLANNER_PLUGIN_MASTER  g_planner_plugin_master;
extern bool f_planner_db_ready;

static SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetEventRefFromProgID(_in_ UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle, _out_ DVB_EVENT_REF *event_ref);

/*******************************************************************************
 *  UmsDmPlannerPluginGetNumberOfURIsToGenerate
 *  is to get the total number of uri needs to be generated
 *
 *  param[in] obj_handle - object handle.
 *
 *  Returns total number of uris needs to be generated
 ******************************************************************************/
static uint32_t UmsDmPlannerPluginGetNumberOfURIsToGenerate(UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle)
{
    uint32_t    num_inst = 0;

#ifdef ENABLE_CONTENT_STREAMING
    UMS_DM_TRANSCODER_CONFIG    *transcoder_config;
#endif /* ENABLE_CONTENT_STREAMING */

    if (obj_handle->uris_required & UMS_DM_PVR_URI_TYPE_FILE)
    {
        num_inst++;   /* file */
    }

    if (obj_handle->uris_required & UMS_DM_PVR_URI_TYPE_ARA)
    {
        num_inst++;   /* ara */
    }

#ifdef ENABLE_CONTENT_STREAMING
    if (obj_handle->uris_required & UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING)
    {
        transcoder_config = UMS_DM_GetTranscoderConfig();

        num_inst += transcoder_config->num_profiles;
    }
#endif /* ENABLE_CONTENT_STREAMING */

#ifdef ENABLE_SYNC_AND_GO
    if (obj_handle->uris_required & UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER)
    {
        num_inst += obj_handle->num_trans_ids;
    }
#endif /* ENABLE_SYNC_AND_GO */

    return num_inst;
}

/*******************************************************************************
 *  UmsDmPlannerPluginFindURIsToGenerate
 *  is to find the types of URIs needs to be generated for the given object.
 *
 *  param[in] obj_handle - object handle.
 *  param[out] uri_mask - uris to generated.
 *
 *  Returns None
 ******************************************************************************/
static void UmsDmPlannerPluginFindURIsToGenerate(UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle, ULONG *uri_mask)
{
#ifdef ENABLE_CONTENT_STREAMING
    XBOOL streamable = XFALSE;
    XBOOL streaming_ready = XFALSE;
    XSTATUS x_status;
#endif /* ENABLE_CONTENT_STREAMING */

#ifdef ENABLE_SYNC_AND_GO
    USHORT num_transcode_ids = 0u;
#endif /* ENABLE_SYNC_AND_GO */

    *uri_mask = (ULONG)(UMS_DM_PVR_URI_TYPE_FILE | UMS_DM_PVR_URI_TYPE_ARA);

#ifdef ENABLE_CONTENT_STREAMING
    if (TRUE == UMS_DM_IsFeatureEnabled(UMS_DM_FEATURE_CONTENT_STREAMING))
    {
        /*
         * only the completed recording and completely downloaded PDL
         * records can be streamed out.
         */
        x_status = PCDB_GetPropBool(obj_handle->session_handle,
                                    obj_handle->program_id,
                                    E_PCDB_PROP_IS_READY_FOR_STREAMING,
                                    &streaming_ready);


        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                          "UmsDmPlannerPluginFindURIsToGenerate",
                          "obj_handle->program_id = %lu streaming_ready = %u, x_status = %u",
                          obj_handle->program_id, streaming_ready, x_status));

        /* Check For UCCS information */

        if (x_status == OK)
        {
            x_status = PCDB_GetPropBool(obj_handle->session_handle,
                                        obj_handle->program_id,
                                        E_PCDB_PROP_IS_STREAMABLE,
                                        &streamable);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                              "UmsDmPlannerPluginFindURIsToGenerate",
                              "obj_handle->program_id = %lu streamable = %u, x_status = %u",
                              obj_handle->program_id, streamable, x_status));

        }


        if ((x_status == OK) && (streaming_ready == XTRUE) && (streamable == XTRUE))
        {
            *uri_mask |= (ULONG)UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING;
        }
    }
#endif /* ENABLE_CONTENT_STREAMING */

#ifdef ENABLE_SYNC_AND_GO
    obj_handle->num_trans_ids = 0u;

    if(OK == UMS_TFM_DM_GetNumTranscodeEntries(obj_handle->session_handle,
                                                obj_handle->program_id,
                                                &num_transcode_ids))
    {
        if(num_transcode_ids > 0u)
        {
            /* associated transcode entries present for this record program id */
            obj_handle->num_trans_ids = num_transcode_ids;

            *uri_mask |= (ULONG)UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER;
        }
    }
#endif /* ENABLE_SYNC_AND_GO */

}

/*******************************************************************************
 *  UmsDmPlannerPluginGetURIDetailByInst
 *  is to get uri details based on the uri instance.
 *
 *  param[in] obj_handle - object handle.
 *  param[in] instance - uri instance.
 *  param[out] uri_type - pvr container uri type.
 *  param[out] uri_instance - uri instance of type uri_type
 *
 *  Returns None
 ******************************************************************************/
static void UmsDmPlannerPluginGetURIDetailByInst(UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle,
                            uint32_t instance,
                            UMS_DM_PVR_URI_TYPE *uri_type,
                            uint32_t *uri_instance)
{
    uint32_t    uri_type_start_instance = UMS_DM_OPTIONAL_URIS_START_INDEX;

#if defined (ENABLE_CONTENT_STREAMING ) || defined(ENABLE_SYNC_AND_GO)
    UMS_DM_TRANSCODER_CONFIG    *transcoder_config;
#endif /* ENABLE_CONTENT_STREAMING */

    *uri_type = UMS_DM_PVR_URI_TYPE_INVALID;
    *uri_instance = 0;

    do
    {
        if (instance == UMS_DM_RES_PROP_FILE_URI_INSTANCE)
        {
            *uri_type = UMS_DM_PVR_URI_TYPE_FILE;
            break;
        }

        if (instance == UMS_DM_RES_PROP_ARA_URI_INSTANCE)
        {
            *uri_type = UMS_DM_PVR_URI_TYPE_ARA;
            break;
        }

        uri_type_start_instance = UMS_DM_OPTIONAL_URIS_START_INDEX;

#ifdef ENABLE_CONTENT_STREAMING
        if (obj_handle->uris_required & UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING)
        {
            transcoder_config = UMS_DM_GetTranscoderConfig();

            if (instance < (uri_type_start_instance + transcoder_config->num_profiles))
            {
                *uri_type = UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING;
                *uri_instance = (instance - uri_type_start_instance);
                break;
            }

            uri_type_start_instance += transcoder_config->num_profiles;
        }
#endif /* ENABLE_CONTENT_STREAMING */

#ifdef ENABLE_SYNC_AND_GO
        if (obj_handle->uris_required & UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER)
        {
            if (instance < (uri_type_start_instance + obj_handle->num_trans_ids))
            {
                *uri_type = UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER;
                *uri_instance = (instance - uri_type_start_instance );
                break;
            }
        }
#endif /* ENABLE_SYNC_AND_GO */


    }while(0);
}

/*******************************************************************************
*    Below are the PVR container callbacks registered with UMS
*    Please refer ums_cds_callbacks.h for the function usage details
*******************************************************************************/
/* Callback function registered with UMS for #UMS_CDS_GetNumPropInst */
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetNumInst(void *client_prop_id,
                                                UMS_CDS_OBJECT_HANDLE object,
                                                void *priv,
                                                uint32_t *num_prop_inst)
{
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property = NULL;
#ifdef ENABLE_SYNC_AND_GO
    USHORT num_transcode_ids = 0u;
#endif /* ENABLE_SYNC_AND_GO */

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_GetNumInst",
                       "client_prop_id = 0X%x, object:%lu",
                       client_prop_id, object));

    if ((object != UMS_CDS_NULL_OBJECT_HANDLE) && (NULL != obj_handle) &&
        ((IsValidObjectHandle(obj_handle)) == true) && (client_prop_id != NULL) &&
        (num_prop_inst != NULL) && (priv == &g_planner_plugin_master))
    {
        *num_prop_inst = 0;
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_GetNumInst",
                       "global_table_prop_id = 0X%x",
                       property->global_table_prop_id));

        /* If content streaming is enabled UMS_DM returns number of "res" instances as 4 */
        if (property->global_table_prop_id == PROP_INDEX_RES)
        {
            *num_prop_inst = UmsDmPlannerPluginGetNumberOfURIsToGenerate(obj_handle);
        }
        /* CQ 1265874 : upnp:channelID and res has two instances */
        else
        {
            if (property->global_table_prop_id == PROP_INDEX_CHANNEL_ID)
            {
                *num_prop_inst = 2U;
            }
            else
            {
#ifdef ENABLE_SYNC_AND_GO
                if(true == IsTransformProperty(property->global_table_prop_id))
                {
                    if(OK == UMS_TFM_DM_GetNumTranscodeEntries(obj_handle->session_handle,
                                                                obj_handle->program_id,
                                                                &num_transcode_ids))
                    {
                        if(num_transcode_ids > 0u)
                        {
                            /* associated transcode entries present for this record program id */
                            *num_prop_inst = num_transcode_ids;
                        }
                    }
                }
                else
#endif /* ENABLE_SYNC_AND_GO */
                {
                    *num_prop_inst = 1U;
                }
            }
        }
        ret_status = UMS_CDS_CB_STATUS_OK;
    }

    return ret_status;

}

/*******************************************************************************
 *  function generates resource id
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] program_id - pvr object id .
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  param [in] value_buffer - buffer to write property value string into.

 *  Returns #OK - If successful
 *  Returns #NOT_OK - If failed
 *
 ******************************************************************************/
static STATUS FormatResID(uint32_t instance,
                          UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle,
                          uint32_t buffer_length,
                          uint8_t *prop_value_buffer)
{
    STATUS status = OK;
    UMS_DM_PVR_URI_TYPE uri_type = UMS_DM_PVR_URI_TYPE_INVALID;
    uint32_t uri_instance = 0;

#if defined (ENABLE_CONTENT_STREAMING ) || defined(ENABLE_SYNC_AND_GO)
    ULONG transcode_id;
#endif /* ENABLE_CONTENT_STREAMING ||  ENABLE_SYNC_AND_GO*/
    UmsDmPlannerPluginGetURIDetailByInst(obj_handle,
                                         instance,
                                         &uri_type,
                                         &uri_instance);

    /* "file:prog_id:instance" so format the same */
    memset(prop_value_buffer, 0 , buffer_length);

    switch(uri_type)
    {
        case UMS_DM_PVR_URI_TYPE_FILE:
        {    /* "file:prog_id:instance" so format the same */
            snprintf((char *)prop_value_buffer, buffer_length, "file:%lu", obj_handle->program_id);
            break;
        }
        case UMS_DM_PVR_URI_TYPE_ARA:
        {
               /* ara:prog_id:instance so format the same*/
                snprintf((char *)prop_value_buffer, buffer_length, "ara:%lu", obj_handle->program_id);
                break;
        }
#ifdef ENABLE_CONTENT_STREAMING
        case UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING:
        {
               /* http:prog_id:instance so format the same*/
                 snprintf((char *)prop_value_buffer, buffer_length, "http:%lu", obj_handle->program_id);
                break;
        }
#endif /* ENABLE_CONTENT_STREAMING */
#ifdef ENABLE_SYNC_AND_GO
        case UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER:
        {
           /* http:prog_id:instance so format the same*/
            if(OK == UMS_TFM_DM_GetTranscodeID(obj_handle->session_handle,
                                        obj_handle->program_id,
                                        uri_instance,
                                        &transcode_id))
            {
                snprintf((char *)prop_value_buffer, buffer_length, "http:%lu",transcode_id);
            }
            else
            {
                status = NOT_OK;
            }
            break;
        }
#endif /* ENABLE_SYNC_AND_GO */
        default:
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                            "FormatResID",
                            "Invalid Instance : %d",instance));
            status = NOT_OK;
            break;
        }
    }
    return status;
}

/*******************************************************************************
 *  Common UMS Callback registered to read a property which is type string
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadStringCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    USHORT  dvbstrlen =0;
    UBYTE   *dvbstr;
    UBYTE   title_str[MAX_EVENT_NAME_LENGTH + 1] = {0};
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[2];

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadStringCB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;

        if(DBP_INVALID_PROGRAM_ID != obj_handle->program_id)
        {
            dvbstr = UPNP_MGR_MemoryAllocate(buffer_length);
            if(NULL == dvbstr)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_ReadStringCB",
                               " UPNP_MGR_MemoryAllocate failed"));
                return UMS_CDS_CB_STATUS_FAILED;
            }

            ppvr_res_content[0].pvr_property_id = property->db_prob_id;
            ppvr_res_content[0].property_value.char_value.char_value = dvbstr;
            ppvr_res_content[0].property_value.char_value.length = buffer_length;
            res_data.num_of_properties = 1;

            if (property->global_table_prop_id == PROP_INDEX_CHANNEL_NAME)
            {
                ppvr_res_content[1].pvr_property_id = EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT;
                res_data.num_of_properties = 2;
            }
            res_data.content_property =  &ppvr_res_content[0];

            ret_status = ReadItemProperty(obj_handle,&res_data);
            if (ret_status == DP_API_STATUS_OK)
            {
                /*ppvr_res_content[1].property_value.integer_value is EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT*/
                if((property->global_table_prop_id == PROP_INDEX_CHANNEL_NAME) &&
                    (TRUE == ppvr_res_content[1].property_value.integer_value)&&
                    (dvbstr[0] == '\0'))
                {
                    strncpy((char *)prop_value_buffer, UMS_DM_PLANNER_PLUGIN_VOD_CHANNEL_NAME, (buffer_length -1));
                }
                else if(property->global_table_prop_id == PROP_INDEX_CANONICAL_NAME)
                {
                    DvbStringLength((const UBYTE *)dvbstr, &dvbstrlen);
                    if (UMS_DM_MW_ConvertEncTypeDVBToUTF8(title_str, (UBYTE *)dvbstr,dvbstrlen, MAX_EVENT_NAME_LENGTH) == OK)
                    {
                        GetSortString(title_str, MAX_EVENT_NAME_LENGTH , prop_value_buffer, buffer_length);
                    }
                }
                else
                {
                    DvbStringLength((const UBYTE *)dvbstr, &dvbstrlen);
                    if (UMS_DM_MW_ConvertEncTypeDVBToUTF8(prop_value_buffer, (UBYTE *)dvbstr,dvbstrlen, buffer_length) != OK)
                    {
                        memcpy(prop_value_buffer,(char *)dvbstr,dvbstrlen);
                    }
                }

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "UMS_DM_PLANNER_PLUGIN_ReadStringCB",
                                 "prop_id:%lu prop_value_buffer %s",property->db_prob_id, (char *)prop_value_buffer));
                ret_status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "UMS_DM_PLANNER_PLUGIN_ReadStringCB",
                            "Read from DB failed"));
                ret_status = UMS_CDS_CB_STATUS_FAILED;
            }
            /* Free local copy */
            UPNP_MGR_MemoryFree(dvbstr);
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadStringCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  Common UMS Callback registered to read a property upnp:class of an item
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadClass(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT  *obj_handle   =
                                     (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    char    *class_str = NULL;
    XBOOL   is_remind = XFALSE;
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};


    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadClass",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        memset(prop_value_buffer, 0 , buffer_length);

        if(DBP_INVALID_PROGRAM_ID != obj_handle->program_id)
        {
            ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_STRATEGY_REMIND;

            res_data.num_of_properties = 1;
            res_data.content_property =  &ppvr_res_content[0];

            ret_status = ReadItemProperty(obj_handle,&res_data);
            if (ret_status == DP_API_STATUS_OK)
            {
                is_remind = (XBOOL) ppvr_res_content[0].property_value.integer_value;
                if (is_remind == true)
                {
                    class_str = UMS_DM_PLANNER_PLUGIN_REMINDER_ITEM_CLASS;
                    //memcpy(class_str,(char *)UMS_DM_PLANNER_PLUGIN_REMINDER_ITEM_CLASS,buffer_length);
                }
                else
                {
                    class_str = UMS_DM_PLANNER_PLUGIN_VIDEO_ITEM_CLASS;
                }

                strncpy((char *)prop_value_buffer,
                         class_str,
                        (buffer_length - 1));

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "UMS_DM_PLANNER_PLUGIN_ReadClass",
                                 "prop_value_buffer %s",(char *)prop_value_buffer));
                ret_status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "UMS_DM_PLANNER_PLUGIN_ReadClass",
                            "Read from DB failed"));
                ret_status = UMS_CDS_CB_STATUS_FAILED;
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadClass",
                        "Invalid parameter passed"));
            ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadClass",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}


/*******************************************************************************
 *  Common UMS Callback registered to read a property which is type long
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadLongCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;

    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    xuint64_t size = 0;
    xuint64_t temp = 0;
    const xuint64_t multiplier = 1024u;
    ULONG property_value = 0;
    ULONG mapped_status = 0;
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[1];

   UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
      "UMS_DM_PLANNER_PLUGIN_ReadLongCB",
      "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
      client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property    = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 , buffer_length);

        if(DBP_INVALID_PROGRAM_ID != obj_handle->program_id)
        {
            ppvr_res_content[0].pvr_property_id = property->db_prob_id;

            res_data.num_of_properties = 1;
            res_data.content_property =  &ppvr_res_content[0];

            ret_status = ReadItemProperty(obj_handle,&res_data);
            if (ret_status == DP_API_STATUS_OK)
            {
                property_value = ppvr_res_content[0].property_value.integer_value;
                /*CQ01912903 : Convert disk estimated size from KB to bytes.*/
                if (PROP_INDEX_DISK_ESTIMATED_SIZE == property->global_table_prop_id)
                {
                    /* Convert the 32-bit value to a 64-bit value with higher word value as 0*/
                    temp = u32_to_xuint64_t(0 , (uint32_t)property_value);

                    /* Convert Kilobytes into bytes as the property is expected to be in terms of bytes */
                    size = xuint64_t_mult(&temp, &multiplier);

                    UMS_FMT_FormatXuint64(size, prop_value_buffer);
                }
                else if (PROP_INDEX_REMINDER_STATUS == property->global_table_prop_id)
                {
                    PVRQUERY_Util_ConvertXTVEventStatus(property_value,&mapped_status);
                    UMS_FMT_FormatUint32((uint32_t) mapped_status, prop_value_buffer);
                }
                else if (PROP_INDEX_FLAGS_HD == property->global_table_prop_id)
                {
                    mapped_status = (property_value == XSTREAM_DEFINITION_TYPE_VIDEO_HD)? TRUE : FALSE;
                    UMS_FMT_FormatUint32((uint32_t) mapped_status, prop_value_buffer);
                }
                else if (PROP_INDEX_FLAGS_UHD == property->global_table_prop_id)
                {
                    mapped_status = (property_value == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K)? TRUE : FALSE;
                    UMS_FMT_FormatUint32((uint32_t) mapped_status, prop_value_buffer);
                }

                else if (PROP_INDEX_IS_SERIES_LINKED == property->global_table_prop_id)
                {
                    mapped_status = (property_value != 0)? TRUE : FALSE;
                    UMS_FMT_FormatUint32((uint32_t) mapped_status, prop_value_buffer);
                }
                else if (PROP_INDEX_FLAGS_IS_LINKED == property->global_table_prop_id)
                {
                    mapped_status = (property_value !=0)? TRUE : FALSE;
                    UMS_FMT_FormatUint32((uint32_t) mapped_status, prop_value_buffer);
                }
                else
                {
                    UMS_FMT_FormatUint32((uint32_t) property_value, prop_value_buffer);
                }

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "UMS_DM_PLANNER_PLUGIN_ReadLongCB",
                                 "prop_id:%lu property_value = %lu, prop_value_buffer %s",
                                 property->db_prob_id, property_value, (char *)prop_value_buffer));
                ret_status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "UMS_DM_PLANNER_PLUGIN_ReadLongCB",
                            "DBP_GetContentProperties Failed "));
                ret_status = UMS_CDS_CB_STATUS_FAILED;
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadLongCB",
                        "Invalid parameter passed"));
            ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadLongCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  Function Name : UMS_DM_PLANNER_PLUGIN_ContGetNumInst
 *  Description   : Returns the number of instances present for the given property for PVR container
 *
 *  Parameters    : *client_prop_id => The property id for which the number of instances is enquired
 *                  object => The handle of the object for which the property detail is enquired
 *                  *priv => The private data which is passed to UMS while registering item properties
 *                  *num_prop_inst => Number of instances for the given property is returned
 *  Changes       :
 *  Returns       : UMS_CDS_CB_STATUS_OK => Success
 ******************************************************************************/

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ContGetNumInst(void *client_prop_id,
                                                   UMS_CDS_OBJECT_HANDLE object,
                                                   void *priv,
                                                   uint32_t *num_prop_inst)
{
    if(NULL != num_prop_inst)
    {
        /* Currently there are only two properties dc:title and upnp:class
           and both have only one instance */
        *num_prop_inst = 1;
        return UMS_CDS_CB_STATUS_OK;
    }

    return UMS_CDS_CB_STATUS_INVALID_PARAM;
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "res"
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadResCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    char folder_name[DB_MAX_DIR_PATH_LENGTH + 1] = {0};
    char ip_address[16] = {0}; /* Only IPV4 supported */
    UMS_DM_PVR_URI_TYPE uri_type = UMS_DM_PVR_URI_TYPE_INVALID;
    uint32_t uri_instance = 0;
    DBP_CONTENT_PROPERTY ppvr_res_content[1];
    DBP_CONTENT_ELEMENT res_data;

#if defined(ENABLE_CONTENT_STREAMING)|| defined(ENABLE_SYNC_AND_GO)
    UMS_DM_TRANSCODER_CONFIG *transcoder_config;
#endif /* ENABLE_CONTENT_STREAMING  || ENABLE_SYNC_AND_GO */

#ifdef ENABLE_SYNC_AND_GO
    USHORT trans_indx = 0u;
    PCDB_TRANSCODE_BOOKING_STATUS booking_status = PCDB_TRANSCODE_BOOKING_STATUS_ILLEGAL;
    ULONG profile_id = 0u;
    UBYTE profile_name[128];
    bool profile_found = false;
#endif /* ENABLE_SYNC_AND_GO */

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_ReadResCB",
                      "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
                      client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        ret_status = UMS_CDS_CB_STATUS_OK;

        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;

        ppvr_res_content[0].pvr_property_id = property->db_prob_id;
        ppvr_res_content[0].property_value.char_value.char_value = folder_name;
        ppvr_res_content[0].property_value.char_value.length = 50;

        res_data.num_of_properties = 1;
        res_data.content_property =  &ppvr_res_content[0];

        status = ReadItemProperty(obj_handle,&res_data);
        if ((status == DP_API_STATUS_OK) && (folder_name[0] != 0))
        {
            if (UPNP_MGR_GetIPv4AddressAsString(ip_address) == OK) /* CQ 1274944 */
            {
                UmsDmPlannerPluginGetURIDetailByInst(
                            obj_handle,
                            instance,
                            &uri_type,
                            &uri_instance);

                memset(prop_value_buffer, 0, buffer_length);

                switch (uri_type)
                {
                    case UMS_DM_PVR_URI_TYPE_FILE:
                    /* CQ:1736281- Removed IP address from the File URI */
                    /* the res property for local playback will take the format
                       "file://pvr/foldername" so format the same */
                    snprintf((char *)prop_value_buffer, buffer_length, "file://pvr/%s",
                                folder_name);
                        break;

                    case UMS_DM_PVR_URI_TYPE_ARA:
                    /* CQ1277031 Instance 2 of res property will be used for ARA playback in MRDVR
                       Format will be ara://STB-IP-address:port/pvr/foldername */
                    snprintf((char *)prop_value_buffer, buffer_length, "ara://%s:%u/pvr/%s",
                                        ip_address,UMS_DM_ARA_PLAYBACK_PORT_NO,folder_name);
                        break;

#ifdef ENABLE_CONTENT_STREAMING
                    case UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING:
                        transcoder_config = UMS_DM_GetTranscoderConfig();

                        snprintf((char *)prop_value_buffer,
                                buffer_length,
                                UMS_DM_CONTENT_STREAMING_URL_SCHEME"%s:%u/%s/pvr:%s:%s.ts",
                                ip_address,
                                (unsigned int)transcoder_config->content_streaming.port_no,
                                transcoder_config->content_streaming.uri_prefix,
                                folder_name,
                                transcoder_config->profiles[uri_instance].profile_name);
                        break;
#endif /* ENABLE_CONTENT_STREAMING */

#ifdef ENABLE_SYNC_AND_GO
                    case UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER:
                        if(OK == UMS_DM_GetTranscodeBookingStatus(obj_handle->session_handle,
                                                                   obj_handle->program_id,
                                                                   uri_instance,
                                                                   &booking_status))
                        {
                            if(booking_status == PCDB_TRANSCODE_BOOKING_STATUS_ENDED ||
                               booking_status == PCDB_TRANSCODE_BOOKING_STATUS_FAILED)
                            {
                                if(OK == UMS_TFM_DM_GetTranscodeFolderName(obj_handle->session_handle,
                                                                    obj_handle->program_id,
                                                                    uri_instance,
                                                                    folder_name,
                                                                    sizeof(folder_name)))
                                {
                                    if(OK == UMS_TFM_DM_GetTranscodeProfileID(obj_handle->session_handle,
                                                                            obj_handle->program_id,
                                                                            uri_instance,
                                                                            &profile_id))
                                    {
                                        transcoder_config = UMS_DM_GetTranscoderConfig();

                                        for(trans_indx = 0u; trans_indx < transcoder_config->num_profiles; trans_indx++)
                                        {
                                            if(profile_id == transcoder_config->profiles[trans_indx].profile_id)
                                            {
                                                profile_found = true;
                                                strcpy((char *)profile_name, (char *)transcoder_config->profiles[trans_indx].profile_name);
                                                break;
                                            }
                                        }

                                        if(profile_found)
                                        {
                                            snprintf((char *)prop_value_buffer,
                                                buffer_length,
                                                UMS_DM_CONTENT_TRANSFER_URL_SCHEME"%s:%u/%s/pvr:%s:%s.ts",
                                                ip_address,
                                                (unsigned int)transcoder_config->content_transfer.port_no,
                                                transcoder_config->content_transfer.uri_prefix,
                                                folder_name,
                                                profile_name);
                                        }
                                    }
                                }
                            }
                            else
                            {
                                /* skip this instance adding to XML */
                                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                            "UMS_DM_PLANNER_PLUGIN_ReadResCB",
                                            "booking_Status: %d Transcode not completed",booking_status));
                                ret_status = UMS_CDS_CB_STATUS_SKIP;
                            }
                        }
                        break;
#endif /* ENABLE_SYNC_AND_GO */
                    default:
                        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
                        break;
                }

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "UMS_DM_PLANNER_PLUGIN_ReadResCB",
                                 "prop_value_buffer %s", (char *)prop_value_buffer));

            }
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadResCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "res@id"
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadResIdCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadResIdCB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        ret_status = UMS_CDS_CB_STATUS_OK;

        FormatResID(instance,obj_handle,buffer_length,prop_value_buffer);
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadResIdCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "res@size"
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadResSizeCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property = NULL;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    XULONG property_value = 0;
    xuint64_t size = {0};
    xuint64_t temp = {0};
    const xuint64_t multiplier = {1024u};
#if defined (ENABLE_CONTENT_STREAMING ) || defined(ENABLE_SYNC_AND_GO)
    UMS_DM_PVR_URI_TYPE uri_type = UMS_DM_PVR_URI_TYPE_INVALID;
    uint32_t uri_instance = 0;
#endif /* (ENABLE_CONTENT_STREAMING ) || defined(ENABLE_SYNC_AND_GO)*/
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[1];

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadResSizeCB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        memset(prop_value_buffer, 0 , buffer_length);
#ifdef ENABLE_SYNC_AND_GO
        UmsDmPlannerPluginGetURIDetailByInst(obj_handle,
                                             instance,
                                             &uri_type,
                                             &uri_instance);

        if(uri_type == UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER)
        {
            ret_status = UMS_CDS_CB_STATUS_OK;

            if (OK != UMS_TFM_DM_GetTranscodeProgSize(obj_handle->session_handle,
                                            obj_handle->program_id,
                                            uri_instance,
                                                      &size))
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                "UMS_DM_PLANNER_PLUGIN_ReadResSizeCB",
                                "UMS_TFM_DM_GetTranscodeProgSize Failed "));
            }
            else
            {
                UMS_FMT_FormatXuint64(size, prop_value_buffer);

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "UMS_DM_PLANNER_PLUGIN_ReadResSizeCB",
                                 "property_value = %u, prop_value_buffer %s",
                                 property_value, (char *)prop_value_buffer));
            }
        }
        else
#endif /* ENABLE_SYNC_AND_GO */
        {
            property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;

            ppvr_res_content[0].pvr_property_id = property->db_prob_id;

            res_data.num_of_properties = 1;
            res_data.content_property =  &ppvr_res_content[0];

            ret_status = ReadItemProperty(obj_handle,&res_data);
            if (ret_status == DP_API_STATUS_OK)
            {
                property_value = ppvr_res_content[0].property_value.integer_value;
                /* Convert the 32-bit value to a 64-bit value with higher word value as 0*/
                temp = u32_to_xuint64_t(0 , (uint32_t)property_value);

                /* Convert Kilobytes into bytes as UPnP expects size to be in terms of
                   bytes with size of 64 bit integer */
                size = xuint64_t_mult(&temp, &multiplier);

                UMS_FMT_FormatXuint64(size, prop_value_buffer);

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "UMS_DM_PLANNER_PLUGIN_ReadResSizeCB",
                                 "property_value = %u, prop_value_buffer %s",
                                 property_value, (char *)prop_value_buffer));

                ret_status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "UMS_DM_PLANNER_PLUGIN_ReadResSizeCB",
                            "PCDB_GetPropShort Failed "));
            }
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadResSizeCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;

}


/*******************************************************************************
 *  UMS Callback registered to read the value of property "res@protocolInfo"

 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.

 *  Returns #OK - If successful
 *  Returns #NOT_OK - If failed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPropProtocolInfo(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    UMS_DM_PVR_URI_TYPE uri_type = UMS_DM_PVR_URI_TYPE_INVALID;
    uint32_t uri_instance = 0;

    char iface_str_IpAddress[MAX_LEN_OF_IPV4_ADDRESS] = "";

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
    UMS_DM_TRANSCODER_CONFIG    *transcoder_config;
    ULONG dlna_flag;
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
     "UMS_DM_PLANNER_PLUGIN_ReadPropProtocolInfo",
     "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
     client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {

        UmsDmPlannerPluginGetURIDetailByInst(
                obj_handle,
                instance,
                &uri_type,
                &uri_instance);

        memset(prop_value_buffer, 0 , buffer_length);

        switch (uri_type)
        {
            case UMS_DM_PVR_URI_TYPE_ARA:
            case UMS_DM_PVR_URI_TYPE_FILE:
                if (OK == UPNP_MGR_GetIPv4AddressAsString(iface_str_IpAddress)) /* CQ 1274944 */
                {
                    snprintf((char *)prop_value_buffer,buffer_length,
                              RES_PROTOCOL_INFO,
                              iface_str_IpAddress);
                    ret_status = UMS_CDS_CB_STATUS_OK;
                }
                break;

#if defined(ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
            case UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING:
            case UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER:
                dlna_flag = ((uri_type == UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING) ?DLNA_ORG_FLAG_TM_S:DLNA_ORG_FLAG_TM_B);
                transcoder_config = UMS_DM_GetTranscoderConfig();
                /* Forming the protocol info.  */
                snprintf((char *)
                        prop_value_buffer,
                        buffer_length,
                        RES_CONTENT_STREAMING_PROTOCOL_PREFIX""\
                            RES_CONTENT_STREAMING_PROTOCOL_DLNA_ORG_PN"=%s;"\
                                RES_CONTENT_STREAMING_PROTOCOL_DLNA_ORG_OP"=00;"\
                                    RES_CONTENT_STREAMING_PROTOCOL_DLNA_ORG_CI"=1;"\
                                        RES_CONTENT_STREAMING_PROTOCOL_DLNA_ORG_FLAGS"=%08X"\
                                            RES_CONTENT_STREAMING_PROTOCOL_DLNA_ORG_FLAGS_RESERVED_DATA,
                        transcoder_config->profiles[uri_instance].dlna_org_pn,
                        dlna_flag);
                 ret_status = UMS_CDS_CB_STATUS_OK;
                break;
#endif /* ENABLE_CONTENT_STREAMING */
            default:
                ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
                break;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_ReadPropProtocolInfo",
                           "Invalid Input Param"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  Common UMS Callback registered to read a property of PVR container
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadContProp(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    UMS_DM_PLANNER_PLUGIN_CONT_PROP *prop_table_entry = NULL;

    if((NULL != client_prop_id) && (NULL != prop_value_buffer) && (buffer_length > 0))
    {
        sys_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        prop_table_entry = (UMS_DM_PLANNER_PLUGIN_CONT_PROP *)client_prop_id;

        snprintf((char *)prop_value_buffer,buffer_length,UMS_DM_PLANNER_PLUGIN_CONTAINER_NAME);
    }

    return sys_status;
}

/*******************************************************************************
 *  Common UMS Callback registered to read a property of PVR container
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadContClassProp(void *client_prop_id,
                                                                uint32_t instance,
                                                                UMS_CDS_OBJECT_HANDLE object,
                                                                void *priv,
                                                                uint8_t *prop_value_buffer,
                                                                uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    UMS_DM_PLANNER_PLUGIN_CONT_PROP *prop_table_entry = NULL;

    if((NULL != client_prop_id) && (NULL != prop_value_buffer) && (buffer_length > 0))
    {
        sys_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        prop_table_entry = (UMS_DM_PLANNER_PLUGIN_CONT_PROP *)client_prop_id;

        snprintf((char *)prop_value_buffer,buffer_length,UMS_DM_PLANNER_PLUGIN_CONTAINER_CLASS);
    }

    return sys_status;
}

/*******************************************************************************
 *  Common UMS Callback registered to read a property of PVR container
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadContStorageProp(void *client_prop_id,
                                                                  uint32_t instance,
                                                                  UMS_CDS_OBJECT_HANDLE object,
                                                                  void *priv,
                                                                  uint8_t *prop_value_buffer,
                                                                  uint32_t buffer_length)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    UMS_DM_PLANNER_PLUGIN_CONT_PROP *prop_table_entry = NULL;
    ULONG disk_size = 0;
    XSTATUS stat = 0;

    if((NULL != client_prop_id) && (NULL != prop_value_buffer) && (buffer_length > 0))
    {
        sys_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        prop_table_entry = (UMS_DM_PLANNER_PLUGIN_CONT_PROP *)client_prop_id;

        switch(prop_table_entry->global_table_prop_id)
        {
            case PROP_INDEX_STORAGE_TOTAL:
            {
                stat = XQUOTA_GetMaxSizeInKB (XQUOTA_ID_USER, &disk_size);

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_ReadContProp",
                                  "buff len = %u free disk_size: %u",buffer_length,disk_size ));
                snprintf((char *)prop_value_buffer,buffer_length,"%lu", disk_size);
            }
            break;
            case PROP_INDEX_STORAGE_USED:
            {

                stat = XQUOTA_GetUsedSizeInKB (XQUOTA_ID_USER, &disk_size);

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_ReadContProp",
                                  "storage used size : %u",buffer_length,disk_size ));
                snprintf((char *)prop_value_buffer,buffer_length,"%lu", disk_size);
            }
            break;
            case PROP_INDEX_STORAGE_FREE:
            {

                stat = XQUOTA_GetFreeSizeInKB (XQUOTA_ID_USER, &disk_size);

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_ReadContProp",
                                  "buff len = %u free space available %u",buffer_length,disk_size ));
                snprintf((char *)prop_value_buffer,buffer_length,"%lu", disk_size);
            }
            break;
            case PROP_INDEX_PVR_MODE_STATUS:
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_ReadContProp",
                                  "buff len = %u pvr mode is %u",buffer_length,GetPVRModeStatus()));
                snprintf((char *)prop_value_buffer,buffer_length,"%lu", GetPVRModeStatus());
            break;

            default:
            sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
            break;
        }
    }

    return sys_status;
}

/*******************************************************************************
 *  Common UMS Callback registered to read a property which is type string
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadSrsTtlCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    USHORT  dvbstrlen =0;
    UBYTE   *dvbstr;
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[2];

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadSrsTtlCB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;

        if(DBP_INVALID_PROGRAM_ID != obj_handle->program_id)
        {
            dvbstr = UPNP_MGR_MemoryAllocate(buffer_length);
            if(NULL == dvbstr)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_ReadSrsTtlCB",
                               " UPNP_MGR_MemoryAllocate failed"));
                return UMS_CDS_CB_STATUS_FAILED;
            }

            ppvr_res_content[0].pvr_property_id = property->db_prob_id - EMD_PLANNER_PROP_MAX;
            ppvr_res_content[0].property_value.char_value.char_value = dvbstr;
            ppvr_res_content[0].property_value.char_value.length = buffer_length;
            res_data.num_of_properties = 1;
            res_data.content_property =  &ppvr_res_content[0];
#ifdef PPVR_SERIES_SUPPORTED
            ret_status = ReadSgnupProperty(obj_handle,&res_data);
#endif
            if (ret_status == DP_API_STATUS_OK)
            {
                DvbStringLength((const UBYTE *)dvbstr, &dvbstrlen);
                if (UMS_DM_MW_ConvertEncTypeDVBToUTF8(prop_value_buffer, (UBYTE *)dvbstr,dvbstrlen, buffer_length) != OK)
                {
                    memcpy(prop_value_buffer,(char *)dvbstr,dvbstrlen);
                }

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "UMS_DM_PLANNER_PLUGIN_ReadSrsTtlCB",
                                 "prop_id:%lu prop_value_buffer %s",property->db_prob_id, (char *)prop_value_buffer));
                ret_status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "UMS_DM_PLANNER_PLUGIN_ReadSrsTtlCB",
                            "Read from DB failed"));
                ret_status = UMS_CDS_CB_STATUS_FAILED;
            }
            /* Free local copy */
            UPNP_MGR_MemoryFree(dvbstr);
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadSrsTtlCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}



/*******************************************************************************
 *  Common UMS Callback registered to read a property which is type long
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadSignupLongCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;

    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    ULONG property_value;
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[1];

   UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
      "UMS_DM_PLANNER_PLUGIN_ReadSignupLongCB",
      "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
      client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property    = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 , buffer_length);

        if(DBP_INVALID_PROGRAM_ID != obj_handle->program_id)
        {
            ppvr_res_content[0].pvr_property_id = property->db_prob_id - EMD_PLANNER_PROP_MAX;

            res_data.num_of_properties = 1;
            res_data.content_property =  &ppvr_res_content[0];
#ifdef PPVR_SERIES_SUPPORTED
            ret_status = ReadSgnupProperty(obj_handle,&res_data);
#endif
            if (ret_status == DP_API_STATUS_OK)
            {
                property_value = ppvr_res_content[0].property_value.integer_value;
                UMS_FMT_FormatUint32((uint32_t) property_value, prop_value_buffer);

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "UMS_DM_PLANNER_PLUGIN_ReadSignupLongCB",
                                 "prop_id:%lu property_value = %lu, prop_value_buffer %s",
                                 property->db_prob_id, property_value, (char *)prop_value_buffer));
                ret_status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "UMS_DM_PLANNER_PLUGIN_ReadSignupLongCB",
                            "DBP_GetContentProperties Failed "));
                ret_status = UMS_CDS_CB_STATUS_FAILED;
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadSignupLongCB",
                        "Invalid parameter passed"));
            ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadSignupLongCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

void UMS_DM_PLANNER_PLUGIN_BrowseStartCB(void *priv)
{
    UNUSED_PARAMETER(priv);
    /* No OP*/
}

void UMS_DM_PLANNER_PLUGIN_SearchStartCB(void *priv)
{
    UNUSED_PARAMETER(priv);
    /*No OP*/
}
void UMS_DM_PLANNER_PLUGIN_BrowseEndCB(void *priv)
{
    UNUSED_PARAMETER(priv);
    /* No Op */
}
void UMS_DM_PLANNER_PLUGIN_SearchEndCB(void *priv)
{
    UNUSED_PARAMETER(priv);
    /*No OP*/
}

/*******************************************************************************
 *  Common UMS Callback registered which  Maps sort criteria specified in action request to equivalent UMS client sort order.
 *  param [in] sort_criteria - from browse/search request.
 *  param [in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  param[out] sort_order - equivalent UMS client sort order object.
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_SortCriteriaToSortOrderCB(const struct UMS_CDS_SortCriteria *sort_criteria,
                                                         void *priv,
                                                         UMS_CDS_FILTER_HANDLE object_filter,
                                                         UMS_CDS_SORT_ORDER *sort_order)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
    UMS_DM_PLANNER_SORT_ORDER *planner_sort_order = NULL;
    bool loop_control = false;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_SortCriteriaToSortOrderCB",
                      "Entered"));

    do
    {
        /* Validate received function arguments */
        if((sort_criteria == NULL) || (priv != &g_planner_plugin_master) || (sort_order == NULL) ||
           (sort_criteria->num_criterion > UMS_CDS_MAX_SORT_CRITERION))
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_SortCriteriaToSortOrderCB",
                        "Invalid parameter passed"));
            sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
            break; /* Break DO-WHILE loop */
        }

        status = GetFreeSortOrder(&planner_sort_order);
        if (status != OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_SortCriteriaToSortOrderCB",
                              "No Free Sort Orders available [STATUS: %d]", status));
            sys_status = UMS_CDS_CB_STATUS_FAILED;
            break; /* Break DO-WHILE loop */
        }

        status = FormDBSortCriteria(&(planner_sort_order->sort_order), sort_criteria);
        if(status != OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_SortCriteriaToSortOrderCB",
                      "FormPCDBSortCriteria failed [Status:%d]", status));

            sys_status = UMS_CDS_CB_STATUS_INVALID_SORT;
            break; /* Break DO-WHILE loop */
        }

        /* Store the result */
        *sort_order = (UMS_CDS_SORT_ORDER)planner_sort_order;
        sys_status = UMS_CDS_CB_STATUS_OK;

    }while(loop_control);

    /* Free any resources that were allocated in case of a failure */
    if (sys_status != UMS_CDS_CB_STATUS_OK)
    {
        if (planner_sort_order != NULL)
        {
            FreeSortOrder(planner_sort_order);
        }
    }

    return sys_status;
}

/*******************************************************************************
 *  UMS Callback registered which Frees sort order object created by #UMS_CDS_SortCriteriaToSortOrder
 *  param [in] sort_order - UMS client sort order object.
 *  param [in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_FreeSortOrderCB(UMS_CDS_SORT_ORDER sort_order,
                                               void *priv)
{
    SYSTEM_STATUS status = UMS_CDS_CB_STATUS_OK;
    UMS_DM_PLANNER_SORT_ORDER *planner_sort_order =
                                          (UMS_DM_PLANNER_SORT_ORDER *)sort_order;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_FreeSortOrderCB",
                       "Entered"));

    if((priv != &g_planner_plugin_master) || (planner_sort_order == NULL) ||
        (IsValidSortOrder(planner_sort_order) != true))
    {
       UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                 "UMS_DM_PLANNER_PLUGIN_FreeSortOrderCB",
                 "Received function arguments are Invalid "));

       status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    else
    {
        FreeSortOrder(planner_sort_order);
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_FreeSortOrderCB",
                       "Exit status = %u", status));

    return status;
}

/*******************************************************************************
 *
 *  Function Name : CreateDefaultObjectFilter
 *  Description   : Creates the default search filter to filter all objects
 *  Parameters    : In/Out : search_filter - Search filter to be formed
 *
 *
 *
 *  Changes       : None
 *  Returns       : OK - If successful
 *                  NOT_OK - On Failure
 ******************************************************************************/
STATUS CreateDefaultObjectFilter(UMS_DM_PLANNER_SEARCH_FILTER *search_filter)
{
    STATUS status = NOT_OK;
    ULONG req_size;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "CreateDefaultObjectFilter",
                       "Entered"));


    if (search_filter != NULL)
    {
        search_filter->num_of_params = PLANNER_DEFAULT_SEARCH_NUM_PARAM_BAGS;

        req_size = (PLANNER_DEFAULT_SEARCH_NUM_PARAM_BAGS *
                                        sizeof(DB_PARAMETER_BAG_PARAMETER));

        search_filter->sch_param_bag = UPNP_MGR_MemoryAllocate(req_size);

        if (search_filter->sch_param_bag != NULL)
        {
            memset(search_filter->sch_param_bag, 0 ,
                               req_size);
            /* ProgIDd != 0 */
            search_filter->sch_param_bag[0].prop.pvr_property_id = EMD_PLANNER_PROP_PROGRAMID;
            search_filter->sch_param_bag[0].global_table_prop_id = PROP_INDEX_PROGRAM_ID;
            search_filter->sch_param_bag[0].prop.property_value.integer_value = 0;
            search_filter->sch_param_bag[0].eqOperator = SQL_EQOP_NOT_EQUALS;
            search_filter->sch_param_bag[0].lOperator = SQL_LGOP_UNDEF;
            search_filter->sch_param_bag[0].prcOperator = SQL_PRCOP_UNDEF;

            status = OK;
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "CreateDefaultObjectFilter",
                               "UPNP_MGR_MemoryAllocate failed "));

                search_filter->sch_param_bag = NULL;
                search_filter->num_of_params = 0;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "CreateDefaultObjectFilter",
                    "Invalid Input passed "));
    }

    return status;
}

/*******************************************************************************
 *  UMS Callback registered which Gets the default object filter.
 *  param [in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  param[out] object_filter - default object filter.
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetDefaultObjFilterCB(void *priv,
                                                          UMS_CDS_FILTER_HANDLE *object_filter)
{
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
    UMS_DM_PLANNER_SEARCH_FILTER *search_filter = NULL;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_GetDefaultObjFilterCB",
                       "Entered"));

    if((priv != NULL) && (priv == &g_planner_plugin_master)
        && (object_filter != NULL))
    {
        status = GetFreeSearchFilter(&search_filter);
        if (status == OK)
        {
            status = CreateDefaultObjectFilter(search_filter);
            if (status == OK)
            {
                *object_filter = (UMS_CDS_FILTER_HANDLE)search_filter;
                ret_status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_GetDefaultObjFilterCB",
                                   "CreateDefaultObjectFilter failed "));
                search_filter->sch_param_bag = NULL;
                search_filter->num_of_params = 0;
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_GetDefaultObjFilterCB",
                               "GetFreeSearchFilter failed "));
        }
    }
    else
    {
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_GetDefaultObjFilterCB",
                           "Invalid parameters passed "));
    }

    return ret_status;
}

/*******************************************************************************

 *  UMS Callback registered which Retrieve an object identified by a locator.
 *  The locator would have been retreived by the callback UMS_CDS_GetItemLocator.
 *
 *  param[in] item_type - Item type registered for PVR container using UMS_CDS_RegisterItemType()
 *  param[in] locator - locator string
 *  param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  param[out] object - handle for object identified by locator.
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_NO_SUCH_OBJECT - If the object matching the locator was not found
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB(uint32_t item_type,
                                                  const UMS_String locator,
                                                  void *priv,
                                                  UMS_CDS_OBJECT_HANDLE *object)
{
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_FAILED;
    ULONG ProgId;
    STATUS status;
    UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle = NULL;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB",
                       "Entered locator = %s priv =0x%x ",
                        locator,priv));
    do
    {
        if ((NULL == priv) || (NULL == object) ||
            (NULL == locator) || (priv != &g_planner_plugin_master) ||
            (item_type != g_planner_plugin_master.cds_container.bound_item_type))
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB",
                               "Received function arguments are Invalid "));

            ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
            break; /* Break DO-WHILE loop */
        }

        ProgId =  atoi((char *)locator);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB",
                          "ProgId =%u ",
                          ProgId));

        status = GetFreeObjectHandle(&object_handle);
        if (status != OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB",
                               "GetFreeObjectHandle failed "));

            break; /* Break DO-WHILE loop */
        }

        ret_status = PrepItemPropsQuery (object_handle);
        if (ret_status != UMS_CDS_CB_STATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "UMS_DM_PLANNER_PLUGIN_GetListObjectCB",
                   "PrepItemPropsQuery failed"));

            break; /* Break DO-WHILE loop */
        }

        object_handle->program_id = ProgId;
        object_handle->ums_dm_object_type = UMS_DM_OBJECT_TYPE_LOCATED_OBJECT;

        ret_status = RetrvItemPropsQuery(object_handle);
        if (ret_status != UMS_CDS_CB_STATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                   "UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB",
                   "Bind/Step failed as Object is not found!"));
            ret_status = UMS_CDS_CB_NO_SUCH_OBJECT;
            break;
        }

        UmsDmPlannerPluginFindURIsToGenerate(object_handle, &object_handle->uris_required);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
              "UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB",
               " success ProgId =%u ",
               ProgId));
        *object = (UMS_CDS_OBJECT_HANDLE)object_handle;
        ret_status = UMS_CDS_CB_STATUS_OK;

    }while(0);

    /* In case of any failure close the session with PCDB if it was created */
    if (UMS_CDS_CB_STATUS_OK != ret_status)
    {
        /* Free the object handle irrespective of the status */
        FreeObjectHandle(object_handle);
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB",
                       "Exit status = %u ", ret_status));

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered which Gets an item's refID.
 *
 *  param[in] object - object to get refID for
 *  param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  param[in]  buffer_length - length of buffer to write refCdsId into.
 *  param[out] refCdsId - buffer to write referenced CDS object id into.
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetItemRefCB(UMS_CDS_OBJECT_HANDLE object,
                                              void *priv,
                                              uint32_t buffer_length,
                                              uint8_t *refCdsId_buffer)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;

    if((object != UMS_CDS_NULL_OBJECT_HANDLE) &&
        (object_handle != NULL) &&
        ((IsValidObjectHandle(object_handle)== true)) &&
        (refCdsId_buffer != NULL))
    {
        /* We don't support RefId currently so just set to NULL as UMS expects it to be */
        *refCdsId_buffer = '\0';
        ret_status = UMS_CDS_CB_STATUS_OK;
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_GetItemRefCB",
                           "Invalid Input Param"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  Common UMS Callback registered which Checks if database is available for queries.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [out] db_is_available - true if database is available else false.
 *
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_IsDBAvailableCB(void *priv,
                                               bool *db_is_available)
{
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_OK;

    if ((priv != NULL) && (priv == &g_planner_plugin_master) &&
        (NULL != db_is_available))
    {
        if(f_planner_db_ready == true)
            *db_is_available = true;

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_IsDBAvailableCB",
                    "db_is_available = %u", *db_is_available));
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_IsDBAvailableCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered which Requests a list of objects to be exported via CDS based on the supplied filter.
 *  param[in]  get_list_params - pointer to structure having the request details
 *  param[out] total_num_objs - total number of objects that match the filter.
 *  param[out] actual_num_objs - actual number of objects returned.
 *  param[out] list - list of objects to be exported.
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_NO_OBJECTS - If no matching objects were found
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetListCB(const struct UMS_CDS_GetListParams *get_list_params,
                                              uint32_t *total_num_objs,
                                              uint32_t *actual_num_objs,
                                              UMS_CDS_LIST_HANDLE *list)
{
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status = NOT_OK;
    UMS_DM_PLANNER_LIST_HANDLE *list_handle = NULL;
    DBP_CONTENT_REQUEST     content_request = INITIALIZE_DBP_CONTENT_REQUEST;
    EMD_PLANNER_PROP        req_prop_list[1] = {EMD_PLANNER_PROP_PROGRAMID};
    DBP_CONTENT_RESULT      content_result  = INITIALIZE_DBP_CONTENT_RESULT;
    UBYTE                   *sql_query = NULL;

    do
    {
        if((NULL == get_list_params) || (NULL == total_num_objs) ||
            (NULL == actual_num_objs))
        {
           UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_GetListCB",
                              "Received function arguments are Invalid "));

           ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
           break; /* Break DO-WHILE loop */
        }

        if(get_list_params->list_object_type == UMS_CDS_OT_CONTAINER)
        {
            /* No containers below PVR so return the same */
            ret_status = UMS_CDS_CB_STATUS_OK;
            *total_num_objs = 0;
            *actual_num_objs = 0;
            *list = UMS_CDS_NULL_LIST_HANDLE;

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_GetListCB",
                               "No containers below PVR notify the same "));

            break;/* Break DO-WHILE loop */
        }

        /* Validate search & sort params */
        if ((get_list_params->filter != UMS_CDS_NULL_FILTER_HANDLE) &&
            ((IsValidSearchFIlter((UMS_DM_PLANNER_SEARCH_FILTER *)get_list_params->filter))== true))
        {
            if ((get_list_params->sort_order != UMS_CDS_NULL_SORT_ORDER) &&
                ((IsValidSortOrder((UMS_DM_PLANNER_SORT_ORDER *)get_list_params->sort_order)) != true))
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                   "UMS_DM_PLANNER_PLUGIN_GetListCB",
                                   "Invalid sort/search param received "));

                ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
                break; /* Break DO-WHILE loop */
            }

            sql_query = UPNP_MGR_MemoryAllocate(MAX_CDS_QUERY_STRING_LENGTH);
            if(NULL == sql_query)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                   "UMS_DM_PLANNER_PLUGIN_GetListCB",
                                   "Failed to allocate memory "));
            
                ret_status = UMS_CDS_CB_STATUS_FAILED;
                break; /* Break DO-WHILE loop */
            }
            else
            {
                memset(sql_query,0,MAX_CDS_QUERY_STRING_LENGTH);
            }

            status = CreateFilterString(get_list_params,sql_query);
            if(status != OK)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                   "UMS_DM_PLANNER_PLUGIN_GetListCB",
                                   "Invalid sort/search param received "));

                ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
                break; /* Break DO-WHILE loop */
            }
        }

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMS_DM_PLANNER_PLUGIN_GetListCB",
           "Given start_index = %u req_num_items = %u priv = 0x%x",
            get_list_params->start_index,
            get_list_params->req_num_objs,get_list_params->cont_priv));

        /* Initialize the request properties */
        content_request.content_req_prop.num_props = 1;
        content_request.content_req_prop.prop_id_list = &req_prop_list[0];
        /* Initialize the filter properties */
        content_request.filter_str = sql_query;
        ret_status = DBP_GetContentCountByFilter(sql_query,&content_request.num_of_req_results);
        if (ret_status != DP_API_STATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_GetListCB",
                               "DBP_GetContentCountByFilter FAILED "));

            ret_status = UMS_CDS_CB_STATUS_FAILED;
            break; /* Break DO-WHILE loop */
        }
        else if(content_request.num_of_req_results == 0)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_GetListCB",
                               "No objects matching the criteria found"));

            /* If there are no objects matching the criteria then we should return
                            Ok with num of items as 0 */
            *total_num_objs = 0;
            *actual_num_objs = 0;
            *list = UMS_CDS_NULL_LIST_HANDLE;

            ret_status = UMS_CDS_CB_STATUS_OK;
            break;/* Break DO-WHILE loop */
        }

        /* Get a LIST for this session */
        status = GetFreeListHandle(&list_handle);
        if (status == OK)
        {
            list_handle->start_index = get_list_params->start_index;
            list_handle->total_num_items = content_request.num_of_req_results;
            list_handle->list_type = UMS_DM_LIST_TYPE_SEARCH_OR_BROWSE;
            list_handle->list.search_list.no_of_result_props = content_request.content_req_prop.num_props;
            status = ListHandleAllocateMemory(list_handle,content_request.content_req_prop);
            if (status == OK)
            {
                content_result.content_res_props = list_handle->list.search_list.content_res_props;
            }
            else
            {
                FreeListHandle(list_handle);

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                   "UMS_DM_PLANNER_PLUGIN_GetListCB",
                                   "Cannot allocate memory to store results "));

                ret_status = UMS_CDS_CB_STATUS_FAILED;
                break; /* Break DO-WHILE loop */
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_GetListCB",
                               "GetFreeListHandle failed"));
            ret_status = UMS_CDS_CB_STATUS_FAILED;
            break; /* Break DO-WHILE loop */
        }

        ret_status = DBP_GetContent(&content_request, &content_result);
        if(ret_status == DP_API_STATUS_OK)
        {
            if((content_result.total_available_results <= 0)&&
            (content_result.total_available_results <= get_list_params->start_index))
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_GetListCB",
                                   "No objects matching the criteria found"));

                /* If there are no objects matching the criteria then we should return
                                Ok with num of items as 0 */
                *total_num_objs = 0;
                *actual_num_objs = 0;
                *list = UMS_CDS_NULL_LIST_HANDLE;

                ListHandleFreeMemory(list_handle);
                FreeListHandle(list_handle);

                ret_status = UMS_CDS_CB_STATUS_OK;
                break;/* Break DO-WHILE loop */
            }
            else
            {
                list_handle->start_index = get_list_params->start_index;
                //DO NOT OVERRIDE. memory was alloced based on this
                //list_handle->total_num_items = content_result.total_available_results;
                list_handle->list_type = UMS_DM_LIST_TYPE_SEARCH_OR_BROWSE;

                *total_num_objs = content_result.total_available_results;
                *actual_num_objs = MIN(get_list_params->req_num_objs,
                           (content_result.total_available_results - get_list_params->start_index));
                *list = (UMS_CDS_LIST_HANDLE)list_handle;

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_GetListCB",
                                   "Successful *list = 0x%x *total_num_items = %lu *actual_num_items = %lu",
                                   *list, *total_num_objs ,*actual_num_objs));

                ret_status = UMS_CDS_CB_STATUS_OK;
            }
        }
        else
        {
            /* Free resources either the callback failed or no matching objects were found */
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_GetListCB",
                              " Callback operation failed "));

            ListHandleFreeMemory(list_handle);
            FreeListHandle(list_handle);
        }
    }while(false);

    if(sql_query)
    {
        UPNP_MGR_MemoryFree(sql_query);
        sql_query = NULL;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_GetListCB",
                       "Returns status = %u", ret_status));

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered which frees a list.
 *  param[in] list_handle - list to be destroyed.
 *  param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_FreeListCB(UMS_CDS_LIST_HANDLE list_handle,
                                               void *priv)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_LIST_HANDLE *planner_list_handle = (UMS_DM_PLANNER_LIST_HANDLE *)list_handle;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_FreeListCB",
                       "Entered list_handle = 0x%x priv =0x%x ", list_handle, priv));

    if ((list_handle != UMS_CDS_NULL_LIST_HANDLE) && (priv == &g_planner_plugin_master) &&
        (IsValidListHandle(planner_list_handle) == true))
    {
        ListHandleFreeMemory(planner_list_handle);
        FreeListHandle(planner_list_handle);
        ret_status = UMS_CDS_CB_STATUS_OK;
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_FreeListCB",
                           "Invalid param passed  "));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}


/*******************************************************************************
 *  Internal function which converts PCDB property value to UMS DM Property.
 *  param[in] pcdb_prop_id - pcdb property id, one of the members of PCDB_PROP.
 *  param[out] ums_prop_id - UMS property id of requested property.
 *
 *  Returns OK - If successful
 *  Returns NOT_OK - If failed
 *
 ******************************************************************************/

static STATUS ConvertDBPropIdToUMSDMPropId(EMD_PLANNER_PROP db_prop_id, uint32_t num_of_props,
                                    UMS_DM_PROPERTY_TABLE_INDEX *ums_dm_prop_list)
{
    STATUS ret_status = NOT_OK;
    UBYTE indx = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConvertDBPropIdToUMSDMPropId",
                      "Entered pcdb_prop_id = %d num_of_props = %d", db_prop_id, num_of_props));

    for(indx = 0;((num_of_props) && (indx < UMS_DM_PLANNER_PLUGIN_MAX_CDS_ITEM_PROPERTY));indx ++)
    {
        if(g_planner_plugin_master.property[indx].db_prob_id == db_prop_id)
        {
            *ums_dm_prop_list++ = g_planner_plugin_master.property[indx].global_table_prop_id;
            num_of_props--;
            ret_status = OK;
        }
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"ConvertDBPropIdToUMSDMPropId",
                      "exit ret_status = %d", ret_status));

    return ret_status;
}

/*******************************************************************************
 *  Internal function which gives number of ums_dm properties matching
 *  with given pcdb property.
 *  param[in]  pcdb_prop_id - pcdb property id, one of the members of PCDB_PROP.
 *  param[out] num_of_props - number of ums_dm properties.
 *
 *  Returns OK - If successful
 *  Returns NOT_OK - If failed
 *
 ******************************************************************************/
static void GetAssociatedUMSDMPropertyCount(EMD_PLANNER_PROP db_prop_id, USHORT *num_of_props)
{
    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetAssociatedUMSDMPropertyCount",
                      "entry db_prop_id = %d", db_prop_id));

    switch(db_prop_id)
    {
        case EMD_PLANNER_PROP_EVENT_REF:
            *num_of_props = 3;
        break;

        case EMD_PLANNER_PROP_CONTENT_FLAG:
        case EMD_PLANNER_PROP_PRICE:
        case EMD_PLANNER_PROP_RECORD_DURATION:
        case EMD_PLANNER_PROP_TITLE:
        case EMD_PLANNER_PROP_CRID:
            *num_of_props = 2;
        break;

        case EMD_PLANNER_PROP_MAX:
            *num_of_props = 0;
        break;

        default:
            *num_of_props = 1;
        break;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "GetAssociatedUMSDMPropertyCount",
                      "num_of_props = %d", *num_of_props));
    return;
}

/*******************************************************************************
 *  UMS Callback registered which Requests the number of objects in the supplied list.
 *  param[in]  list_handle - list of objects to query.
 *  param[out] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  param[out] num_obj - number of objects in the list.
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_NumOfListObjs(UMS_CDS_LIST_HANDLE list_handle,
                                                   void *priv,
                                                   uint32_t *num_obj)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_LIST_HANDLE *planner_list_handle = (UMS_DM_PLANNER_LIST_HANDLE *)list_handle;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMS_DM_PLANNER_PLUGIN_NumOfListObjs",
                      "Entered list_handle = 0x%x priv =0x%x ", list_handle, priv));

    if ((list_handle != UMS_CDS_NULL_LIST_HANDLE) && (priv == &g_planner_plugin_master) &&
        (IsValidListHandle(planner_list_handle) == true) &&(NULL != num_obj))
    {
        *num_obj    = planner_list_handle->total_num_items;
        ret_status  = UMS_CDS_CB_STATUS_OK;
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                 "UMS_DM_PLANNER_PLUGIN_NumOfListObjs", "Invalid param passed "));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_NumOfListObjs",
                      "ret_status = 0x%x num_obj : %ld", ret_status, *num_obj));
    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered which Gets the object at a given position in the list.
 *  param[in] list_handle - identifies list.
 *  param[in] object_index - index of required object.
 *  param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  param[out] object - handle of object retrieved.
 *  param[out] object_type - Item type corresponding to the object index should be returned
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetListObjectCB(
                        UMS_CDS_LIST_HANDLE list_handle, uint32_t object_index,
                        void *priv, UMS_CDS_OBJECT_HANDLE *object, uint32_t *object_type)
{
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle = NULL;
    STATUS status = NOT_OK;
    UMS_DM_PLANNER_LIST_HANDLE *planner_list_handle = (UMS_DM_PLANNER_LIST_HANDLE *)list_handle;
    ULONG actual_index,prop_indx = 0;
    UMS_DM_BATCH_UPDATE_LIST *update_list = NULL;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_GetListObjectCB",
                      "Entered list_handle = 0x%x object_index = %u priv =0x%x ",
                      list_handle, object_index, priv));

    if ((list_handle != UMS_CDS_NULL_LIST_HANDLE) && (object != NULL) && (object_type != NULL) &&
        ((IsValidListHandle(planner_list_handle) == true)))
    {
        /* Calculate the actual index with the start index stored while retrieving the
                * list and the requested index
                */
        actual_index = planner_list_handle->start_index + object_index;
        update_list = planner_list_handle->list.batch_update_list;

        if (actual_index < planner_list_handle->total_num_items)
        {
            status = GetFreeObjectHandle(&object_handle);
            if (status == OK)
            {
                switch(planner_list_handle->list_type)
                {
                    case UMS_DM_LIST_TYPE_SEARCH_OR_BROWSE:
                        object_handle->ums_dm_object_type = UMS_DM_OBJECT_TYPE_SEARCH_OR_BROWSE;

                        /* get program ID for the required index from search list */
                        prop_indx = actual_index * planner_list_handle->list.search_list.no_of_result_props;
                        object_handle->program_id = *(planner_list_handle->list.search_list.content_res_props[prop_indx].integer_value);
                        ret_status = PrepItemPropsQuery (object_handle);
                        if (ret_status == UMS_CDS_CB_STATUS_OK)
                        {
                            /* BIND prepared stmt with this ProgID and STEP */
                            ret_status = RetrvItemPropsQuery(object_handle);
                        }
                        *object_type = g_planner_plugin_master.cds_container.bound_item_type;
                        break;
                    case UMS_DM_LIST_TYPE_UPDATED:
                        object_handle->ums_dm_object_type = UMS_DM_OBJECT_TYPE_BATCH_UPDATE;
                        object_handle->program_id = update_list[object_index].prog_id;

                        /* get program ID for the required index from update list */
                        object_handle->object_list.object_data_list.num_of_prop =\
                            update_list[object_index].object_data_list.num_of_prop;
                        object_handle->object_list.object_data_list.db_props =\
                            update_list[object_index].object_data_list.db_props;
                        object_handle->object_list.object_data_list.ums_dm_props=\
                            update_list[object_index].object_data_list.ums_dm_props;
                        /*Fall through is not required for ums_dm_props as no EVODB operations like prepare and bind required */
                        if ((update_list[object_index].object_data_list.db_props == NULL) && \
                            (update_list[object_index].object_data_list.ums_dm_props != NULL))
                        {
                            update_list[object_index].object_data_list.ums_dm_props = NULL;
                            ret_status = UMS_CDS_CB_STATUS_OK;
                            *object_type = g_planner_plugin_master.cds_container.container_type;
                            break;
                        }

                        /* This property pointer will be freed while freeing
                        * the list handle. So once we copy the properties we
                        * should make it to NULL just to prevent double free.
                        */
                        update_list[object_index].object_data_list.db_props = NULL;

                        update_list[object_index].object_data_list.ums_dm_props = NULL;
                        *object_type = g_planner_plugin_master.cds_container.bound_item_type;
                        /* Do NOT break fall through */
                    case UMS_DM_LIST_TYPE_ADDED:
                        object_handle->program_id = update_list[object_index].prog_id;
                        ret_status = PrepItemPropsQuery (object_handle);
                        if (ret_status == UMS_CDS_CB_STATUS_OK)
                        {
                            /* BIND prepared stmt with this ProgID and STEP */
                            ret_status = RetrvItemPropsQuery(object_handle);
                        }
                        *object_type = g_planner_plugin_master.cds_container.bound_item_type;
                        break;
                    case UMS_DM_LIST_TYPE_DELETED:
                        object_handle->program_id = update_list[object_index].prog_id;
                        ret_status = UMS_CDS_CB_STATUS_OK;
                        *object_type = g_planner_plugin_master.cds_container.bound_item_type;
                        break;
                    default:
                        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                          "UMS_DM_PLANNER_PLUGIN_GetListObjectCB",
                                          "List type not supported"));
                        *object_type = g_planner_plugin_master.cds_container.bound_item_type;
                        ret_status = UMS_CDS_CB_STATUS_FAILED;
                        break;
                }

                if (ret_status != UMS_CDS_CB_STATUS_OK)
                {
                    /* Reset prepared stmt */
                    PVRDB_Prepared_Stmt_Reset(PVRDB_DB_TYPE_PLANNER, object_handle->SessionHandle[0]);

#ifdef PPVR_SERIES_SUPPORTED
                    if (DVR_SYSTEM_MODE_PVR == DBP_GetCurrentSystemMode())
                    {
                        PVRDB_Prepared_Stmt_Reset(PVRDB_DB_TYPE_SIGNUP, object_handle->SessionHandle[1]);
                    }
#endif

                    /* Free the object handle irrespective of the status */
                    FreeObjectHandle(object_handle);
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_GetListObjectCB",
                          "Object population FAILED ProgId =%u ", object_handle->program_id));
                }
                else
                {
                    UmsDmPlannerPluginFindURIsToGenerate(object_handle, &object_handle->uris_required);

                    *object = (UMS_CDS_OBJECT_HANDLE)object_handle;

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_GetListObjectCB",
                          "Object population success ProgId =%u ", object_handle->program_id));
                }
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_GetListObjectCB",
                                   "GetFreeObjectHandle failed"));
                ret_status = UMS_CDS_CB_STATUS_FAILED;
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
              "UMS_DM_PLANNER_PLUGIN_GetListObjectCB",
               "Index out of range  planner_list_handle->start_index = %u object_index = %u ",
               planner_list_handle->start_index, object_index));
            ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
          "UMS_DM_PLANNER_PLUGIN_GetListObjectCB",
           "Invalid Input "));

        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered which Gets number of available properties for an object.
 *  param[in/out] object - object to query.
 *  param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  param[out] num_props - number of properties.
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_NumOfObjProps(UMS_CDS_OBJECT_HANDLE object,
                                                  void *priv, uint32_t *num_props)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_OK;
    STATUS status = NOT_OK;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle =
                                  (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    UMS_DM_BATCH_UPDATE_OBJECT_LIST *data_list = &(obj_handle->object_list.object_data_list);
    USHORT db_prop_count = 0;
    USHORT ums_dm_prop_count = 0;
    USHORT count           = 0;
    USHORT indx            = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_NumOfObjProps",
                      "Entered object = 0x%x priv =0x%x ", object, priv));

    if ((object != UMS_CDS_NULL_OBJECT_HANDLE) && (priv == &g_planner_plugin_master) &&
        (IsValidObjectHandle(obj_handle) == true) && (NULL != num_props) &&
        (UMS_DM_OBJECT_TYPE_BATCH_UPDATE == obj_handle->ums_dm_object_type))
    {
        *num_props = 0;
        db_prop_count = data_list->num_of_prop;

        /**/
        if ((data_list->db_props == NULL) && (data_list->ums_dm_props != NULL))
        {
            *num_props = data_list->num_of_prop;
            return ret_status;
        }

        for(indx = 0;indx < db_prop_count;indx ++)
        {
            /* Get the counts of ums_dm properties which corresponds with pcdb property */
            GetAssociatedUMSDMPropertyCount(data_list->db_props[indx], &count);
            (*num_props) += count;
        }

        if(*num_props > 0)
        {
            data_list->ums_dm_props =
                (UMS_DM_PROPERTY_TABLE_INDEX *)UPNP_MGR_MemoryAllocate(sizeof(UMS_DM_PROPERTY_TABLE_INDEX) * (*num_props));

            if(NULL != data_list->ums_dm_props)
            {
                memset(data_list->ums_dm_props, 0,(sizeof(UMS_DM_PROPERTY_TABLE_INDEX) * (*num_props)));
                for(indx = 0;indx < db_prop_count;indx ++)
                {
                    /* Get the counts of ums_dm properties which corresponds with pcdb property */
                    GetAssociatedUMSDMPropertyCount(data_list->db_props[indx], &count);
                    /* Convert pcdb property id to ums_dm property id */
                    status = ConvertDBPropIdToUMSDMPropId(data_list->db_props[indx],
                                                        count,&data_list->ums_dm_props[ums_dm_prop_count]);
                    if(NOT_OK == status)
                    {
                        /* if status is NOT_OK then property count should be decreased */
                        (*num_props) -= count;
                    }
                    else
                    {
                        ums_dm_prop_count += count;
                    }
                }
            }
            /*[MWCOMQC -reg testing:PCDB Plug_in] Box crashed after continuous
             * search using IEX.
             * if allocation fails then set num_props equal to 0 */
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_NumOfObjProps",
                          "Failed to allocate memory to store object properties."));
                *num_props = 0;
            }
        }
        /* if num of property count is 0 then also we should return OK as this is valid */
        data_list->num_of_prop = (USHORT)*num_props;
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                  "UMS_DM_PLANNER_PLUGIN_NumOfObjProps",
                  "data_list.ums_dm_prop_count : %d",
                  data_list->num_of_prop));
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_NumOfObjProps",
                          "Invalid param passed obj_handle->ums_dm_object_type : %d",
                          obj_handle->ums_dm_object_type));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE, "UMS_DM_PLANNER_PLUGIN_NumOfObjProps",
                      "ret_status = 0x%x num_props = %d", ret_status, *num_props));
    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered which is used to enumerate the available properties
 *  for an object.
 *  param[in] object - object to query.
 *  param[in] prop_index - index of required property.
 *  param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  param[out] ums_prop_id - UMS property id of requested property.
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetObjPropCb(UMS_CDS_OBJECT_HANDLE object,
                                                 uint32_t prop_index, void *priv,
                                                 uint32_t *ums_prop_id)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    const struct UMS_CDS_Container_Props *cont_prop;

    UMS_DM_PLANNER_PLUGIN_OBJECT *planner_obj_hdl = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_GetObjPropCb",
                      "Entered object = 0x%x prop_index = %ld priv =0x%x ",
                      object, prop_index, priv));

    if ((object != UMS_CDS_NULL_OBJECT_HANDLE) && (priv == &g_planner_plugin_master) &&
        (IsValidObjectHandle(planner_obj_hdl) == true) && (NULL != ums_prop_id) &&
        (UMS_DM_OBJECT_TYPE_BATCH_UPDATE == planner_obj_hdl->ums_dm_object_type) &&
        (prop_index < planner_obj_hdl->object_list.object_data_list.num_of_prop))
    {
        /* Convert ums_dm property into ums property */
        cont_prop = UMS_DM_GetGlobalPropertyInstance(planner_obj_hdl->object_list.object_data_list.ums_dm_props[prop_index]);
        if(cont_prop != NULL)
        {
            *ums_prop_id = cont_prop->ums_property_id;
            ret_status = UMS_CDS_CB_STATUS_OK;
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_GetObjPropCb", "cont_prop is NULL"));
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_GetObjPropCb",
                          "Invalid param passed prop_index : 0x%x, ums_dm_object_type : %d",
                          prop_index, planner_obj_hdl->ums_dm_object_type));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_GetObjPropCb", "ret_status = %d",ret_status));

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered which Frees an object previously obtained via #UMS_CDS_GetListObject. or UMS_CDS_GetLocatedObject
 *  param[in] object - object to free.
 *  param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_FreeObjectCB(UMS_CDS_OBJECT_HANDLE object,
                                                void *priv)
{
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_FreeObjectCB",
                       "Entered object_handle = 0x%x priv =0x%x ",
                        object,priv));

    if((UMS_CDS_NULL_OBJECT_HANDLE == object) || (NULL == object_handle)||
        (priv != &g_planner_plugin_master) || (IsValidObjectHandle(object_handle)!= true))
    {
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    else
    {
        /* Reset prepared stmt */
        PVRDB_Prepared_Stmt_Reset(PVRDB_DB_TYPE_PLANNER, object_handle->SessionHandle[0]);

        /* Free the object handle irrespective of the status */
        FreeObjectHandle(object_handle);

        ret_status = UMS_CDS_CB_STATUS_OK;
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_FreeObjectCB",
                       "status : %#X",ret_status));

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered which Gets an item's locator which will be used to construct the item's CDS Id.
 *
 *  param[in] object - object to get locator of.
 *  param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  param[in] buffer_length - length of buffer to write locator into.
 *  param[out] locator_buffer - buffer to write locator into.
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetItemLocatorCB(UMS_CDS_OBJECT_HANDLE object,
                                                     void *priv,
                                                     uint32_t buffer_length,
                                                     uint8_t *locator_buffer)
{
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_OK;
    UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_GetItemLocatorCB",
                       "Entered object_handle = 0x%x priv =0x%x ",
                        object,priv));

    if((object == UMS_CDS_NULL_OBJECT_HANDLE) || (NULL == object_handle ) ||
        (priv != &g_planner_plugin_master) || (locator_buffer == NULL) ||
        (buffer_length == 0))
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UMS_DM_PLANNER_PLUGIN_GetItemLocatorCB",
                       " Received Invalid function arguments "));

        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    else
    {
        /* For PVR container the locator is nothing but the PROG id */
        snprintf((char *)locator_buffer, buffer_length, "%u",
                 (uint32_t)object_handle->program_id);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_GetItemLocatorCB",
                           "locator_buffer = %s ", (char*)locator_buffer));
    }

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered which Gets an item's restricted flag.
 *
 *  param[in] object - object to get refID for
 *  param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  param[out] restricted - true if the item can not be modified by a control point.
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetItemRestrictedCB(UMS_CDS_OBJECT_HANDLE object,
                                                        void *priv,
                                                        bool *restricted)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_GetItemRestrictedCB",
                       "Entered object_handle = 0x%x priv =0x%x ",
                        object,priv));

    if((object != UMS_CDS_NULL_OBJECT_HANDLE) &&
        (object_handle != NULL) &&
        ((IsValidObjectHandle(object_handle)== true)) &&
        (restricted != NULL))
    {
        /* No item is restricted so always return FALSE */
        *restricted = false;
        ret_status = UMS_CDS_CB_STATUS_OK;
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_GetItemRestrictedCB",
                           "Invalid Input Param"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered for deleting an item following a CDS DestroyObject action.
 *
 *  param[in] object - object to destroy.
 *  param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  param[in] request_handle - UMS action request handle.
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_DestroyObjectCB(UMS_CDS_OBJECT_HANDLE object,
                                                    void *priv,
                                                    const uint8_t *secure_key_buffer,
                                                    uint32_t secure_key_buffer_len,
                                                    void *request_handle)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_OK;
    UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_DestroyObjectCB",
                       "Entered object_handle = 0x%x priv =0x%x request_handle = 0x%x",
                        object, priv, request_handle));

    if ((object != UMS_CDS_NULL_OBJECT_HANDLE) && (NULL != object_handle) &&
        (priv == &g_planner_plugin_master) && (NULL != request_handle))
    {
        /* if the content is not protected by PIN */
        if((NULL == secure_key_buffer) && (0 == secure_key_buffer_len))
        {
            if(OK != SendDestroyObjectReq(object_handle->program_id,
                                          request_handle))
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UMS_DM_PLANNER_PLUGIN_DestroyObjectCB",
                               " SendDestroyObjectReq Failed "));
                ret_status = UMS_CDS_CB_STATUS_FAILED;
            }
        }
        else
        {
            /* CQ:01709606, if the content is protected by PIN */
            if(0 != secure_key_buffer_len)
            {
                if(OK != X_NDS_SendDestroyObjectReq(object_handle->program_id,
                                                (const char *)secure_key_buffer,   /* key */
                                                (ULONG)secure_key_buffer_len, /* key length */
                                                request_handle)) /* request handle */
                {
                    ret_status = UMS_CDS_CB_STATUS_FAILED;
                }
            }
            else
            {
                ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
            }
        }
    }
    else
    {
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered which Convert search criteria to a filter object.
 *  param[in] search_criteria - string containing the search criteria
 *  param[in] priv - private data supplied in call to #UMS_CDS_RegisterContainer.
 *  param[out] object_filter - object filter that realises search parse tree.
 *
 *  Returns - UMS_CDS_CB_STATUS_OK - On success
 *  Returns - UMS_CDS_CB_STATUS_FAILED - On failure
 *  Returns - UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param is passed
 *  Returns - UMS_CDS_CB_STATUS_INVALID_SEARCH - if invalid search criteria is passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB(const UMS_String search_criteria,
                                                 void *priv,
                                                 UMS_CDS_FILTER_HANDLE *object_filter)
{
    SYSTEM_STATUS sys_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status;
    UMS_DM_PLANNER_SEARCH_FILTER *search_filter = NULL;
    UBYTE num_of_parambag_req = 0;
    ULONG req_size = 0;
    struct UMS_SCP_Tree *search_tree = NULL;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB",
                       "Entered"));

    do
    {
        /* Validate received function arguments */
        if((NULL == search_criteria) || (priv != &g_planner_plugin_master)
            || (NULL == object_filter))
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB",
                           " Received Invalid Function arguments "));
            sys_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
            break; /* Break DO-WHILE loop */
        }

        /* CQ 1482892 */
        if(UMS_SCP_Parse((const char *)search_criteria,&search_tree) != UMS_SCP_STATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,"UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB",
                           "Failed to create the parse tree "));
            /*CQ1909688: Return UMS_CDS_CB_STATUS_INVALID_SEARCH to UMS in case the search criteria
                        is not supported so that upnp error code 708 will be correctly returned to CD.*/
            sys_status = UMS_CDS_CB_STATUS_INVALID_SEARCH;
            break; /* Break DO-WHILE loop */
        }

        if (UMS_SCP_RemoveAllExtraParenthesis(search_tree) == UMS_SCP_STATUS_OK)
        {
            num_of_parambag_req = GetNumberofParamBags(search_tree);
        }

        if(num_of_parambag_req > 0)
        {
            status = GetFreeSearchFilter(&search_filter);
            if(OK != status)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB",
                                  "GetFreeSearchFilter failed [status:%d]", status));
                sys_status = UMS_CDS_CB_STATUS_FAILED;
                break; /* Break DO-WHILE loop */
            }

            search_filter->num_of_params = (uint32_t)num_of_parambag_req;

            req_size = (num_of_parambag_req*sizeof(DB_PARAMETER_BAG_PARAMETER));

            search_filter->sch_param_bag = UPNP_MGR_MemoryAllocate(req_size);
            if(NULL == search_filter->sch_param_bag)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB",
                               " UPNP_MGR_MemoryAllocate failed"));
                sys_status = UMS_CDS_CB_STATUS_FAILED;

                break; /* Break DO-WHILE loop */
            }
            else
            {
                memset(search_filter->sch_param_bag,0,req_size);
            }

            status = FormDBSearchCriteria(search_filter->sch_param_bag,
                                            search_tree, num_of_parambag_req);
            if(OK != status)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB",
                               " FormPCDBSearchCriteria failed [status: %u]",
                               status));
                sys_status = ((status == ERROR) ? UMS_CDS_CB_STATUS_INVALID_SEARCH :
                               UMS_CDS_CB_STATUS_FAILED);
                break; /* Break DO-WHILE loop */
            }
#ifdef PLANNER_TEST_USED
            PrintParamBag(search_filter->sch_param_bag, num_of_parambag_req);
#endif
            //TODO validate search_filter here.

            /* Store results */
            *object_filter = (UMS_CDS_FILTER_HANDLE)search_filter;

            sys_status = UMS_CDS_CB_STATUS_OK;
            break;
        }
        else
        {
            sys_status = UMS_CDS_CB_STATUS_INVALID_SEARCH;
        }
    }while(false);

    if(search_tree != NULL)
    {
        UMS_SCP_FreeParseTree(search_tree);
    }

    /* release any resources if they were allocated and a failure happened */
    if (UMS_CDS_CB_STATUS_OK != sys_status)
    {
        if ((search_filter != NULL) &&
           (search_filter->sch_param_bag != NULL))
        {
            FreeSearchFilter(search_filter);
        }
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB",
                      "Exit sys_status= %ld", sys_status));

    return sys_status;
}

/*******************************************************************************
 *  UMS Callback registered which frees a object filter.
 *  param[in] object_filter - to destroy.
 *  param[in] priv - private data supplied in call to UMS_CDS_RegisterContainer()
 *
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_DestroyObjectFilterCB(UMS_CDS_FILTER_HANDLE object_filter,
                                                                 void *priv)
{
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_OK;
    UMS_DM_PLANNER_SEARCH_FILTER *search_filter =
                                    (UMS_DM_PLANNER_SEARCH_FILTER *)object_filter;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_DestroyObjectFilterCB",
                       "Entered object_filter = 0x%x",object_filter));

    if((NULL == search_filter) || (priv != &g_planner_plugin_master) ||
       (IsValidSearchFIlter(search_filter) != true))
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                       "UMS_DM_PLANNER_PLUGIN_DestroyObjectFilterCB",
                       " Received Invalid Function arguments "));

        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    else
    {
        /* release the memory allocated to hold the stings in param bag if any */
        FreeSearchFilter(search_filter);
    }

    return ret_status;
}
/*******************************************************************************
 *  UMS Callback registered to read the value of property "upnp:channelID"
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadServiceLocatorCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    UMS_DM_PLANNER_PLUGIN_OBJECT  *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    DVB_EVENT_REF event_locator;
    ULONG   channelNr_value = 0;
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[1];

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
             "UMS_DM_PLANNER_PLUGIN_ReadServiceLocatorCB",
             "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
             client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if(((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0)))
    {
        obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;

        if(DBP_INVALID_PROGRAM_ID == obj_handle->program_id)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadServiceLocatorCB",
                        "Invalid program_id"));
            return ret_status;
        }

        ret_status = UMS_CDS_CB_STATUS_OK;

        /*Get the value for type "SI"*/
        if (instance == 0)
        {
            status = UMS_DM_PLANNER_PLUGIN_GetEventRefFromProgID(obj_handle,&event_locator);
            if (status == DP_API_STATUS_OK)
            {
                memset(prop_value_buffer, 0 , buffer_length);

                snprintf((char *)prop_value_buffer, buffer_length, "%u,%u,%u",
                            event_locator.original_network_id,event_locator.transport_stream_id, event_locator.service_id );

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UMS_DM_PLANNER_PLUGIN_ReadServiceLocatorCB",
                                " ServiceLocator data is %s",
                                (char *)prop_value_buffer));
            }
        }
        else if(instance == 1)/* CQ 1265874 : Get the value for type "DIGITAL"*/
        {
            ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_CHANNEL_NUMBER;

            res_data.num_of_properties = 1;
            res_data.content_property =  &ppvr_res_content[0];

            status = ReadItemProperty(obj_handle,&res_data);
            if (status == DP_API_STATUS_OK)
            {
                channelNr_value = ppvr_res_content[0].property_value.integer_value;
                memset(prop_value_buffer, 0 , buffer_length);

                /* The format is LCN,0 as we don't have a major channel no. */
                snprintf((char *)prop_value_buffer,buffer_length,"%hu,0",
                            (USHORT)channelNr_value);

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                    "UMS_DM_PLANNER_PLUGIN_ReadServiceLocatorCB",
                                    " ServiceLocator data is %s",
                                    (char *)prop_value_buffer));
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadServiceLocatorCB",
                        "Invalid Instance"));
            ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadServiceLocatorCB",
                    "Invalid params passed "));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return ret_status;
}

/*******************************************************************************
*  Common UMS Callback registered to read a property which is a constant string
*  such as upnp:channelID@type , upnp:programID@type, upnp:seriesID@type
*  param [in] client_prop_id - client property id that identifies property to read.
*  param [in] instance - specifies instance of multi-valued independent property.
*  param [in] object - to read property from.
*  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
*  param [in] prop_value_buffer - buffer to write property value string into.
*  param [in] buffer_length - length of buffer to write property value string into.
*  Returns #UMS_CDS_CB_STATUS_OK - If successful
*  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
*  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
*  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
*  CQ 1265874
******************************************************************************/

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadConstantString(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property = NULL;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
     "UMS_DM_PLANNER_PLUGIN_ReadConstantString",
     "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
     client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property    = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 , buffer_length);

        ret_status = UMS_CDS_CB_STATUS_OK;

        switch(property->global_table_prop_id)
        {
            /*String for upnp:channelID@type */
            case PROP_INDEX_CHANNEL_ID_TYPE:
            {
                if(instance == 0)
                {
                    snprintf((char *)prop_value_buffer,buffer_length,SERVICE_TYPE_SI);
                }
                else if(instance == 1)
                {
                    snprintf((char *)prop_value_buffer,buffer_length,SERVICE_TYPE_DIGITAL);
                }
                else
                {
                    ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
                }
                break;
            }

            /*String for upnp:programId@type*/
            case PROP_INDEX_PROGRAM_ID_TYPE:
            {
                snprintf((char *)prop_value_buffer,buffer_length,EVENT_ID_TYPE);
                break;
            }

            /*String for upnp:seriesId@type*/
            case PROP_INDEX_SERIES_ID_TYPE:
            {
                snprintf((char *)prop_value_buffer,buffer_length,SERIES_ID_TYPE);
                break;
            }

            /*String for upnp:rating@type*/
            case PROP_INDEX_RATING_TYPE:
            {
                snprintf((char *)prop_value_buffer,buffer_length,DVB_RATING_TYPE);
                break;
            }

            default:
            {
                ret_status = UMS_CDS_CB_STATUS_FAILED;
                break;
            }
        }

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
         "UMS_DM_PLANNER_PLUGIN_ReadConstantString",
         "prop_value_buffer = %s", (char *)prop_value_buffer));

    }
    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "upnp:programID"
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadProgramIDCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    SYSTEM_STATUS   status				= DP_API_STATUS_NOT_OK;
    UMS_DM_PLANNER_PLUGIN_OBJECT  *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    DVB_EVENT_REF   event_locator;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
             "UMS_DM_PLANNER_PLUGIN_ReadProgramIDCB",
             "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
             client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if(((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0)))
    {
        obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    	if(DBP_INVALID_PROGRAM_ID == obj_handle->program_id)
    	{
    	    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
    	              "UMS_DM_PLANNER_PLUGIN_ReadProgramIDCB",
    	             "Invalid program_id"));
    	    return ret_status;
    	}

        ret_status = UMS_CDS_CB_STATUS_OK;
    	status = UMS_DM_PLANNER_PLUGIN_GetEventRefFromProgID(obj_handle,&event_locator);
    	if (status == DP_API_STATUS_OK)
        {
        	memset(prop_value_buffer, 0 , buffer_length);

        	snprintf((char *)prop_value_buffer, buffer_length, "%u,%u,%u,%u",
        			 event_locator.original_network_id,event_locator.transport_stream_id, event_locator.service_id, event_locator.event_id);
        	UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
        					 "UMS_DM_PLANNER_PLUGIN_ReadProgramIDCB",
        					 " ServiceLocator data is %s",
        					 (char *)prop_value_buffer));
    	}
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadProgramIDCB",
                        "Invalid Instance"));
            ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadServiceLocatorCB",
                    "Invalid params passed "));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  Common UMS Callback registered to read a property  "upnp:srsRecordScheduleID"
 *  This property will exist only if both CDS ans SRS are in use
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadRecSchId(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    ULONG signup_id = 0;
    bool is_sign_up = XFALSE;
    uint32_t record_id = 0;
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[1];

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
     "UMS_DM_PLANNER_PLUGIN_ReadRecSchId",
     "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
     client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length >= UMS_SRS_OBJ_ID_BUFF_LEN))
    {
        memset(prop_value_buffer, 0 , buffer_length);

        ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_SIGNUP_HDL_ID;

        res_data.num_of_properties = 1;
        res_data.content_property =  &ppvr_res_content[0];

        ret_status = ReadItemProperty(obj_handle,&res_data);
        if (ret_status == DP_API_STATUS_OK)
        {
            signup_id = ppvr_res_content[0].property_value.integer_value;
            if(signup_id != 0)
            {
                is_sign_up = XTRUE;
                record_id = signup_id;
            }
            else
            {
                record_id = (uint32_t)obj_handle->program_id;
            }

            /* Get the recorded schedule Id from UMS */
            (void)UMS_SRS_GetRecordScheduleID((uint32_t)record_id,
                                                  is_sign_up,
                                              (char *)prop_value_buffer,
                                              buffer_length);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadRecSchId",
                             "prop_value_buffer %s",
                             prop_value_buffer));

            ret_status = UMS_CDS_CB_STATUS_OK;
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadRecSchId",
                             "Failed %u",
                             ret_status));
            ret_status = UMS_CDS_CB_STATUS_FAILED;
        }
    }

    return ret_status;
}

/*******************************************************************************
 *  Common UMS Callback registered to read a property  "upnp:srsRecordTaskID"
 *  This property will exist only if both CDS ans SRS are in use
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadRecTaskId(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
     "UMS_DM_PLANNER_PLUGIN_ReadRecTaskId",
     "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
     client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length >= UMS_SRS_OBJ_ID_BUFF_LEN))
    {
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        (void)UMS_SRS_GetRecordTaskID(obj_handle->program_id,
                                      (char *)prop_value_buffer,
                                      buffer_length);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadRecTaskId",
                         "prop_value_buffer %s",
                         prop_value_buffer));
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadRecTaskId",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
*  UMS Callback registered to read a property vx:X_serviceType
*  param [in] client_prop_id - client property id that identifies property to read.
*  param [in] instance - specifies instance of multi-valued independent property.
*  param [in] object - to read property from.
*  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
*  param [in] prop_value_buffer - buffer to write property value string into.
*  param [in] buffer_length - length of buffer to write property value string into.
*  Returns #UMS_CDS_CB_STATUS_OK - If successful
*  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
*  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
*  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
*
******************************************************************************/

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadServiceTypeCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    SYSTEM_STATUS   status = DP_API_STATUS_NOT_OK;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    ULONG service_type_value = 0;
    ULONG service_type = 0;
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[1];


    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
         "UMS_DM_PLANNER_PLUGIN_ReadServiceTypeCB",
         "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
         client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
    	property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;

        ppvr_res_content[0].pvr_property_id = property->db_prob_id;

        res_data.num_of_properties = 1;
        res_data.content_property =  &ppvr_res_content[0];

        status = ReadItemProperty(obj_handle,&res_data);
        if (status == DP_API_STATUS_OK)
        {
            service_type = ppvr_res_content[0].property_value.integer_value;
    		memset(prop_value_buffer, 0 , buffer_length);
    		service_type_value = ConvertXServTypeToUpnp((ULONG)service_type);
    		UMS_FMT_FormatUint32(service_type_value, prop_value_buffer);

    		UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
    						 "UMS_DM_PLANNER_PLUGIN_ReadServiceTypeCB",
    						 "service_type_value = %lu, prop_value_buffer %s",
    						 service_type_value, (char *)prop_value_buffer));
           		 ret_status  = UMS_CDS_CB_STATUS_OK;

    	}
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadServiceTypeCB",
                        "PCDB_GetPropLong Failed "));
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadServiceTypeCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return ret_status;
}

/*******************************************************************************
 *  Common UMS Callback registered to read a property which is of type XI64
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadLongLongCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property = NULL;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    DBP_XI64 property_value = {{0}};
    xuint64_t property_val_xuint64 = {0};
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[1];

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadLongLongCB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE)
        && ((IsValidObjectHandle((UMS_DM_PLANNER_PLUGIN_OBJECT *)object)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 , buffer_length);

        ppvr_res_content[0].pvr_property_id = property->db_prob_id;
        res_data.num_of_properties = 1;
        res_data.content_property =  &ppvr_res_content[0];
        ret_status = ReadItemProperty(obj_handle,&res_data);

        if (ret_status == DP_API_STATUS_OK)
        {
            property_value = ppvr_res_content[0].property_value.dbp_xi64;

            /* Update only if any one of the two long values of property is valid. */
            if ((INVALID_UNSIGNED_INTEGER_VALUE != (uint32_t)property_value.val[0]) ||
                (INVALID_UNSIGNED_INTEGER_VALUE != (uint32_t)property_value.val[1]))
            {
                property_val_xuint64 = u32_to_xuint64_t((uint32_t)property_value.val[1], (uint32_t)property_value.val[0]);
            }

            UMS_FMT_FormatXuint64(property_val_xuint64, prop_value_buffer);
            ret_status = UMS_CDS_CB_STATUS_OK;
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadLongLongCB",
                        "DBP_GetContentProperties Failed "));
            ret_status = UMS_CDS_CB_STATUS_FAILED;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadXI64CB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}


/*******************************************************************************
 *  UMS Callback registered to read the value of property "upnp:payPerView",vx:X_flags@subscription
 *..vx:X_flags@clear
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadIsPPVFlagCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    XBOOL prop_value = XFALSE;
    XBOOL is_OPPV = XFALSE;
    XBOOL is_IPPV = XFALSE;
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[2];

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
      "UMS_DM_PLANNER_PLUGIN_ReadIsPPVFlagCB",
      "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
      client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if(((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0) && (buffer_length >= STR_FORMATTED_UINT_STORAGE)))
    {
        property    = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 , buffer_length);

        ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV;
        ppvr_res_content[1].pvr_property_id = EMD_PLANNER_PROP_CONTENT_DRM_IS_OPPV;

        res_data.num_of_properties = 2;
        res_data.content_property =  &ppvr_res_content[0];

        ret_status = ReadItemProperty(obj_handle,&res_data);
        if (ret_status == DP_API_STATUS_OK)
        {
            is_IPPV = ppvr_res_content[0].property_value.integer_value;
            is_OPPV = ppvr_res_content[1].property_value.integer_value;

            /* vx:X_flags@subscription  and  vx:X_flags@clear */
            if ((PROP_INDEX_FLAGS_IS_SUBSCRIPTION == property->global_table_prop_id) ||
                (PROP_INDEX_FLAGS_IS_CLEAR == property->global_table_prop_id))
            {
                /*If is it not IPPV or OPPV then it will be Subcription and clear.*/
                /*NOTE: Implemented same as PCDB impl*/
                if ((is_OPPV != XTRUE) &&
                    (is_IPPV != XTRUE))
                {
                    prop_value = XTRUE;
                }
            }
            else if ((XTRUE == is_OPPV ) || (XTRUE == is_IPPV)) /* upnp:payPerView */
            {
                prop_value = XTRUE;
            }

            UMS_FMT_FormatUint32((uint32_t) prop_value, prop_value_buffer);
            ret_status = UMS_CDS_CB_STATUS_OK;

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadIsPPVFlagCB",
                             "prop_value_buffer %s", (char *)prop_value_buffer));
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadIsPPVFlagCB",
                        "DBP_GetContentProperties Failed "));
            ret_status = UMS_CDS_CB_STATUS_FAILED;
        }

    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadIsPPVFlagCB",
                    "Invalid params passed "));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "vx:X_PDLContentType"
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPDLContentTypeCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT  *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[3] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    UMS_DM_EVENT_CONTENT_TYPE content_type = UMS_DM_EVENT_CONTENT_TYPE_NONE;
    XBOOL is_trailer = XFALSE;
    XBOOL is_marketing_video = XFALSE;
    XBOOL is_help_video = XFALSE;


    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
     "UMS_DM_PLANNER_PLUGIN_ReadPDLContentType",
     "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
     client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property    = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 , buffer_length);

        ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_IS_TRAILER;
        ppvr_res_content[1].pvr_property_id = EMD_PLANNER_PROP_IS_MARKETING_VIDEO;
        ppvr_res_content[2].pvr_property_id = EMD_PLANNER_PROP_IS_HELP_VIDEO;

        res_data.num_of_properties = 3;
        res_data.content_property =  &ppvr_res_content[0];

        ret_status = ReadItemProperty(obj_handle, &res_data);
        if (ret_status == DP_API_STATUS_OK)
        {
            is_trailer          = ppvr_res_content[0].property_value.integer_value;
            is_marketing_video  = ppvr_res_content[1].property_value.integer_value;
            is_help_video       = ppvr_res_content[2].property_value.integer_value;

            if (is_trailer == XTRUE)
            {
                content_type = UMS_DM_EVENT_CONTENT_TYPE_TRAILERS;
            }
            else if (is_marketing_video == XTRUE)
            {
                content_type = UMS_DM_EVENT_CONTENT_TYPE_MARKETING_VIDEO;
            }
            else if (is_help_video == XTRUE)
            {
                content_type = UMS_DM_EVENT_CONTENT_TYPE_HELP_VIDEO;
            }
            else
            {
                content_type = UMS_DM_EVENT_CONTENT_TYPE_MOVIE;
            }
            UMS_FMT_FormatUint32((uint32_t) content_type, prop_value_buffer);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadPDLContentType",
                             "content_type = %lu, is_trailer:%u, is_marketing_video:%d, is_help_video:%d, prop_value_buffer %s",
                             content_type,is_trailer, is_marketing_video, is_help_video,(char *)prop_value_buffer));
            ret_status = UMS_CDS_CB_STATUS_OK;

        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadPDLContentType",
                        "DBP_GetContentProperties Failed "));
            ret_status = UMS_CDS_CB_STATUS_FAILED;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadPDLContentType",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  Common UMS Callback registered to read the price property which is type string
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPriceStringCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UBYTE *ptr;
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[1];

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadPriceStringCB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE)
        && ((IsValidObjectHandle((UMS_DM_PLANNER_PLUGIN_OBJECT *)object)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 , buffer_length);

        ppvr_res_content[0].pvr_property_id = property->db_prob_id;
        ppvr_res_content[0].property_value.char_value.char_value = prop_value_buffer;
        ppvr_res_content[0].property_value.char_value.length = buffer_length;
        res_data.content_property = &ppvr_res_content[0];
        res_data.num_of_properties = 1;
        ret_status = ReadItemProperty(obj_handle, &res_data);
        if (ret_status == DP_API_STATUS_OK)
        {
            /*The price and currency are stored as a single string in DB in the format "price_value currency_string"
             Eg: "2 EURO". So after retrieval of the string from DB, it has to be parsed for the price and currency.*/
            ptr = (uint8_t *)strchr((char *)prop_value_buffer,' ');
            if (ptr != NULL)
            {
                if (property->global_table_prop_id == PROP_INDEX_PRICE)
                {
                    *ptr = '\0';

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "UMS_DM_PLANNER_PLUGIN_ReadPriceStringCB",
                                 "prop_value_buffer %s", (char *)prop_value_buffer));
                }
                else
                {
                    ptr++;
                    memmove(prop_value_buffer , ptr, strlen((const char *)ptr)+1);

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "UMS_DM_PLANNER_PLUGIN_ReadPriceStringCB",
                                 "prop_value_buffer %s", (char *)prop_value_buffer));
                }
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadPriceStringCB",
                    "Price string is not available or Improper Price string format "));
            }
            ret_status = UMS_CDS_CB_STATUS_OK;
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadPriceStringCB",
                        "DBP_GetContentProperties Failed "));
            ret_status = UMS_CDS_CB_STATUS_FAILED;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadPriceStringCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
*  UMS Callback registered to read a property vx:X_bookingDiskQuotaName
*  param [in] client_prop_id - client property id that identifies property to read.
*  param [in] instance - specifies instance of multi-valued independent property.
*  param [in] object - to read property from.
*  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
*  param [in] prop_value_buffer - buffer to write property value string into.
*  param [in] buffer_length - length of buffer to write property value string into.
*  Returns #UMS_CDS_CB_STATUS_OK - If successful
*  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
*  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
*  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
*
******************************************************************************/

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadDiskQuotaNameCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    ULONG property_value;
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[1];

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadDiskQuotaNameCB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

     if((client_prop_id != NULL) && (instance == 0)
         && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
         && ((IsValidObjectHandle(obj_handle)) == true)
         && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
         && (buffer_length != 0))
     {
         property    = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
         memset(prop_value_buffer, 0 , buffer_length);

         if(DBP_INVALID_PROGRAM_ID != obj_handle->program_id)
         {
             ppvr_res_content[0].pvr_property_id = property->db_prob_id;

             res_data.num_of_properties = 1;
             res_data.content_property =  &ppvr_res_content[0];

             ret_status = ReadItemProperty(obj_handle,&res_data);
             if (ret_status == DP_API_STATUS_OK)
             {
                 property_value = ppvr_res_content[0].property_value.integer_value;

                 if (property_value == XQUOTA_ID_USER) /* User Quata */
                 {
                     strncpy((char *)prop_value_buffer, "User", buffer_length);
                 }
                 else if(property_value == XQUOTA_ID_NETWORK)
                 {
                     strncpy((char *)prop_value_buffer, "Network", buffer_length);
                 }
                 UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_ReadDiskQuotaNameCB",
                                  "property_value = %lu, prop_value_buffer %s",
                                  property_value, (char *)prop_value_buffer));
                 ret_status = UMS_CDS_CB_STATUS_OK;
             }
             else
             {
                 UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadDiskQuotaNameCB",
                             "DBP_GetContentProperties Failed "));
                 ret_status = UMS_CDS_CB_STATUS_FAILED;
             }
         }
         else
         {
             UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadDiskQuotaNameCB",
                         "Invalid parameter passed"));
             ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
         }
     }
     else
     {
         UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                     "UMS_DM_PLANNER_PLUGIN_ReadDiskQuotaNameCB",
                     "Invalid parameter passed"));
         ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
     }
     return ret_status;
}

/*******************************************************************************
 *  Common UMS Callback registered to read a property which is type UTC date time
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTimeCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    XULONG property_time = 0;
    ULONG start_time;
    ULONG duration;
    ULONG book_time;
    ULONG final_exp_time;
    ULONG download_completion_time;
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[6] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
         "UMS_DM_PLANNER_PLUGIN_ReadTimeCB",
         "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
         client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property    = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 , buffer_length);

        ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_EVENT_START_TIME;
        ppvr_res_content[1].pvr_property_id = EMD_PLANNER_PROP_DURATION;
        ppvr_res_content[2].pvr_property_id = EMD_PLANNER_PROP_BOOKING_START_TIME;
        ppvr_res_content[3].pvr_property_id = EMD_PLANNER_PROP_FINAL_EXPIRATION_DATE;
        ppvr_res_content[4].pvr_property_id = EMD_PLANNER_PROP_DOWNLOAD_END_TIME;
        ppvr_res_content[5].pvr_property_id = EMD_PLANNER_PROP_RECORDING_START_TIME;

        res_data.num_of_properties = 6;
        res_data.content_property =  &ppvr_res_content[0];

        ret_status = ReadItemProperty(obj_handle,&res_data);
        if (ret_status == DP_API_STATUS_OK)
        {
            start_time = ppvr_res_content[0].property_value.integer_value;
            duration = ppvr_res_content[1].property_value.integer_value;
            book_time = ppvr_res_content[2].property_value.integer_value;
            final_exp_time = ppvr_res_content[3].property_value.integer_value;
            download_completion_time = ppvr_res_content[4].property_value.integer_value;

            switch(property->global_table_prop_id)
            {
                case PROP_INDEX_SCHD_START_TIME:
                    property_time = start_time;
                    break;
                case PROP_INDEX_SCHD_END_TIME:
                    property_time = start_time + (duration /MS_TO_SECS);
                    break;
                case PROP_INDEX_BOOKING_TIME:
                    property_time = book_time;
                    break;
                case PROP_INDEX_FINAL_EXPIRY_DATE:
                    property_time = final_exp_time;
                    break;
                case PROP_INDEX_PDL_DOWNLOAD_END_TIME:
                    property_time = download_completion_time;
                    break;
                case PROP_INDEX_REC_START_DATE_TIME:
                    property_time = ppvr_res_content[5].property_value.integer_value;
                    break;
                default:
                    ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
                    break;
            }

            /* No need to Convert xtv time to system time as both are in timestamps  */
            if (property_time != 0)
            {
                UMS_FMT_FormatUtcTime(property_time, prop_value_buffer);
            }

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadTimeCB",
                             "prop_id:%d property_time = %lu, prop_value_buffer %s",
                              property->db_prob_id, property_time, (char *)prop_value_buffer));

            ret_status = UMS_CDS_CB_STATUS_OK;
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadTimeCB",
                        "DBP_GetContentProperties Failed "));
            ret_status = UMS_CDS_CB_STATUS_FAILED;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadTimeCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  Common UMS Callback registered to read a property which is type duration
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_buffer - buffer to write property value string into.
 *  param [in] buffer_length - length of buffer to write property value string into.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadDurationCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    STATUS status_int = NOT_OK;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    XULONG property_duration = 0;
#if defined (ENABLE_CONTENT_STREAMING ) || defined(ENABLE_SYNC_AND_GO)
    UMS_DM_PVR_URI_TYPE uri_type = UMS_DM_PVR_URI_TYPE_INVALID;
    uint32_t uri_instance = 0;
#endif /* (ENABLE_CONTENT_STREAMING ) || defined(ENABLE_SYNC_AND_GO)*/
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
     "UMS_DM_PLANNER_PLUGIN_ReadDurationCB",
     "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
     client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        memset(prop_value_buffer, 0 , buffer_length);
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;

#ifdef ENABLE_SYNC_AND_GO
       UmsDmPlannerPluginGetURIDetailByInst(obj_handle,
                                            instance,
                                            &uri_type,
                                            &uri_instance);

       if(uri_type == UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER)
       {
            status_int = UMS_TFM_DM_GetTranscodeProgDuration(obj_handle->session_handle,
                                                              obj_handle->program_id,
                                                              uri_instance,
                                                              &property_duration);
       }
       else
#endif /* ENABLE_SYNC_AND_GO */
       {
            ppvr_res_content[0].pvr_property_id = property->db_prob_id;

            res_data.num_of_properties = 1;
            res_data.content_property =  &ppvr_res_content[0];

            ret_status = ReadItemProperty(obj_handle,&res_data);
            if (ret_status == DP_API_STATUS_OK)
            {
                property_duration = ppvr_res_content[0].property_value.integer_value;
                status_int = OK;
            }
        }

        if (status_int == OK)
        {
            if (property_duration != 0)
            {
                /* res@duration has to be formatted in a seperate format H+:MM:SS[.FFF] */
                if (property->global_table_prop_id == PROP_INDEX_RES_DURATION)
                {
                    (void)UMS_FMT_FormatResDuration((uint32_t) property_duration, prop_value_buffer);
                }
                else
                {
                    /* DB returns durations in milliseconds so convert it to seconds */
                    property_duration = property_duration/MS_TO_SECS;
                    (void)UMS_FMT_FormatDuration((uint32_t) property_duration, prop_value_buffer);
                }
            }
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadDurationCB",
                             "prop_id:%d property_duration = %lu, prop_value_buffer %s",
                             property->db_prob_id,property_duration, (char *)prop_value_buffer));
            ret_status = UMS_CDS_CB_STATUS_OK;
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadDurationCB",
                        "DBP_GetContent Failed "));
            ret_status = UMS_CDS_CB_STATUS_FAILED;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadDurationCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadBookingInfoCB(void *client_prop_id,
                                                 uint32_t instance,
                                                 UMS_CDS_OBJECT_HANDLE object,
                                                 void *priv,
                                                 uint8_t *prop_value_buffer,
                                                 uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    ULONG property_value;
    DBP_CONTENT_PROPERTY ppvr_res_content[10] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    DBP_CONTENT_ELEMENT result;
    ULONG download_status;
    ULONG record_status;
    XBOOL               is_remind       = XFALSE;
    XBOOL               is_record       = XFALSE;
    XBOOL               is_manual       = XFALSE;
    XBOOL               is_download     = XFALSE;
    XBOOL               is_auto_tune    = XFALSE;
    DBP_BOOKING_TYPE    booking_type = F_XBOOKING_TYPE_UNDEF;
    DBP_BOOKING_DETAILS booking_details;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
         "UMS_DM_PLANNER_PLUGIN_ReadBookingInfoCB",
         "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
         client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property    = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 , buffer_length);

        ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_BOOKING_TYPE;
        ppvr_res_content[1].pvr_property_id = EMD_PLANNER_PROP_STRATEGY_REMIND;
        ppvr_res_content[2].pvr_property_id = EMD_PLANNER_PROP_STRATEGY_RECORD;
        ppvr_res_content[3].pvr_property_id = EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT;
        ppvr_res_content[4].pvr_property_id = EMD_PLANNER_PROP_IS_MANUAL_RECORD;
        ppvr_res_content[5].pvr_property_id = EMD_PLANNER_PROP_IS_AUTO_TUNE;
        ppvr_res_content[6].pvr_property_id = EMD_PLANNER_PROP_DOWNLOAD_BOOKING_STATUS;
        ppvr_res_content[7].pvr_property_id = EMD_PLANNER_PROP_RECORD_BOOKING_STATUS;

        result.num_of_properties = 8;
        result.content_property =  &ppvr_res_content[0];

        ret_status = ReadItemProperty(obj_handle,&result);
        if (ret_status != DP_API_STATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                           "UMS_DM_PLANNER_PLUGIN_ReadBookingInfoCB",
                           " DBP_GetContentProperties FAILED "));

            return UMS_CDS_CB_STATUS_FAILED;
        }

        /* Read result props */
        booking_type    = ppvr_res_content[0].property_value.integer_value;
        is_remind       = ppvr_res_content[1].property_value.integer_value;
        is_record       = ppvr_res_content[2].property_value.integer_value;
        is_download     = ppvr_res_content[3].property_value.integer_value;
        is_manual       = ppvr_res_content[4].property_value.integer_value;
        is_auto_tune    = ppvr_res_content[5].property_value.integer_value;
        download_status = ppvr_res_content[6].property_value.integer_value;
        record_status   = ppvr_res_content[7].property_value.integer_value;

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
            "UMS_DM_PLANNER_PLUGIN_ReadBookingInfoCB",
            "booking_type:%u, is_record:%d, is_remind:%d, is_manual:%d, is_download:%d, is_auto_tune:%d",
            booking_type, is_record, is_remind, is_manual, is_download, is_auto_tune));

        ret_status = PVRQUERY_Util_PopulateBookingDetails(is_remind,is_record,is_manual,is_download,is_auto_tune,booking_type,&booking_details);
        if (ret_status != OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                           "UMS_DM_PLANNER_PLUGIN_ReadBookingInfoCB",
                           " Cannot map to a booking type "));

            return UMS_CDS_CB_STATUS_FAILED;
        }

        /* Get required property */
        switch(property->global_table_prop_id)
        {
            case PROP_INDEX_BASE_TYPE:
                property_value = booking_details.base_type;
                break;
            case PROP_INDEX_BOOKING_TYPE:
                property_value = booking_details.booking_type;
                break;
            case PROP_INDEX_BOOKING_SOURCE:
                property_value = booking_details.booking_source;
                break;
            case PROP_INDEX_BOOKING_ACTIVE:
                switch(booking_details.booking_type)
                {
                    case DBP_BOOKING_PRI_TYPE_DOWNLOAD:
                        property_value = (download_status == DBP_BOOKING_STATUS_IN_PROGRESS) ? TRUE : FALSE;
                        break;
                    case DBP_BOOKING_PRI_TYPE_RECORD:
                        property_value = (record_status == DBP_BOOKING_STATUS_IN_PROGRESS) ? TRUE : FALSE;
                        break;
                    case DBP_BOOKING_PRI_TYPE_REMINDER:
                    case DBP_BOOKING_PRI_TYPE_SOFTWARE_DOWNLOAD:
                    default :
                        /*Not handled as of now*/
                        ret_status = NOT_OK;
                        break;
                }
                break;
            default:
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_ReadBookingInfoCB",
                               " Invalid global prop id "));
                ret_status = NOT_OK;
                break;
        }

        if (ret_status != OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                           "UMS_DM_PLANNER_PLUGIN_ReadBookingInfoCB",
                           " Invalid global prop "));

            return UMS_CDS_CB_STATUS_INVALID_PARAM;
        }

        UMS_FMT_FormatUint32(property_value, prop_value_buffer);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadBookingInfoCB",
                             "property_value = %lu, prop_value_buffer %s",
                             property_value, (char *)prop_value_buffer));

        ret_status = UMS_CDS_CB_STATUS_OK;
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadBookingInfoCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return ret_status;
}


static SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_GetEventRefFromProgID(_in_ UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle, _out_ DVB_EVENT_REF *event_ref)
{
    SYSTEM_STATUS           status = DP_API_STATUS_NOT_OK;
    DBP_CONTENT_ELEMENT     res_data;
    DBP_CONTENT_PROPERTY    ppvr_res_content[1] = {INITIALIZE_DBP_CONTENT_PROPERTY};

    if (event_ref)
    {
        ppvr_res_content[0].pvr_property_id = EMD_PLANNER_PROP_EVENT_REF;
        ppvr_res_content[0].property_value.priv_value.priv_value = (void *)event_ref;
        ppvr_res_content[0].property_value.priv_value.size = sizeof(DVB_EVENT_REF);

        res_data.num_of_properties = 1;
        res_data.content_property =  &ppvr_res_content[0];

        status = ReadItemProperty(obj_handle,&res_data);
    }

    return status;
}

/* Prepare CDS ITEM props query statement for a given programm id */
SYSTEM_STATUS PrepItemPropsQuery(UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle)
{
    SYSTEM_STATUS           status      = UMS_CDS_CB_STATUS_OK;

    do{
    /*1. give the property list to PREPARE & bind the statement */
    status = PVRDB_Prepared_Stmt_GetHandle(PVRDB_DB_TYPE_PLANNER,
                                PVRDB_SQL_PREPARE_STMT_GET_CDS_PROP_BY_PROGID,
                                    &(object_handle->SessionHandle[0]));
        if ( DP_API_STATUS_OK != status ) {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                             "PrepItemPropsQuery",
                             "status = %lu, PrepStmtReadHandle %p",
                                 status, object_handle->SessionHandle[0]));
            status = UMS_CDS_CB_STATUS_FAILED;
            break;
        }

#ifdef PPVR_SERIES_SUPPORTED
        if (DVR_SYSTEM_MODE_PVR == DBP_GetCurrentSystemMode())
        {
            status = PVRDB_Prepared_Stmt_GetHandle(PVRDB_DB_TYPE_SIGNUP,
                                            SIGNUPDB_SQL_PREPARE_STMT_GET_SIGNUP_CONTENT_BY_AUTO_ID,
                                            &(object_handle->SessionHandle[1]));
            if ( DP_API_STATUS_OK != status )
            {
                /* Free the Planner Handle in-case get-sign-up handle fails */
                PVRDB_Prepared_Stmt_DestroyResultHndl(PVRDB_DB_TYPE_PLANNER, object_handle->SessionHandle[0]);
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                    "PrepSignupPropsQuery",
                                    "status = %lu, PrepStmtReadHandle %p",
                                     status, object_handle->SessionHandle[1]));
               status = UMS_CDS_CB_STATUS_FAILED;
               break;
           }
        }
#endif

        status = UMS_CDS_CB_STATUS_OK;
    }while(0);

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                         "PrepItemPropsQuery",
                         "status = %lu, PrepStmtReadHandle %p",
                         status, object_handle->SessionHandle[0]));

    return status;
}

#ifdef PPVR_SERIES_SUPPORTED
/* BIND query statement with given programm id and STEP */
SYSTEM_STATUS RetrvSgnupPropsQuery(UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle)
{
    SYSTEM_STATUS           status      = UMS_CDS_CB_STATUS_FAILED;
    DBP_CONTENT_ELEMENT     filter;
    DBP_CONTENT_PROPERTY    content_property = {EMD_PLANNER_PROP_SIGNUP_HDL_ID,{0}};

    /* 1. Read seriesID corresponding to program_id */
    filter.num_of_properties = 1;
    filter.content_property = &content_property;

    do
    {
        status = ReadItemProperty(object_handle,&filter);
        if (status != DP_API_STATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                 "RetrvSgnuppropsQuery",
                                 "Read seriesId Failed status = %lu, program id:[%d]",
                                 status, object_handle->program_id));
            status = UMS_CDS_CB_STATUS_FAILED;
            break;
        }

        content_property.pvr_property_id = EMD_SIGNUP_PROP_AUTO_ID;
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "RetrvSgnuppropsQuery",
                             " Series:%u , program id:[%d]",
                             content_property.property_value.integer_value, object_handle->program_id));

        /*2. bind seriesId with prepared statement */
        status = PVRDB_Prepared_Stmt_Bind(PVRDB_DB_TYPE_SIGNUP,
                                            &filter,
                                            object_handle->SessionHandle[1]);
        if ( DP_API_STATUS_OK != status )
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                 "RetrvSgnuppropsQuery",
                                 " Bind Failed status = %lu, program id:[%d]",
                                 status, object_handle->program_id));
            status = UMS_CDS_CB_STATUS_FAILED;
            break;
        }

        /*3. step the prepared stmt to get first(and only) record */
        status = PVRDB_Prepared_Stmt_Step(PVRDB_DB_TYPE_SIGNUP, object_handle->SessionHandle[1]);
        if ( DP_API_STATUS_CONTINUE != status )
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                 "RetrvSgnuppropsQuery",
                                 " Step Failed status = %lu, program id:[%d]",
                                 status, object_handle->program_id));
            //Don't return error, as non-series items will not have entry in signup
        }

        status = UMS_CDS_CB_STATUS_OK;
    }while(0);
    return status;
}

SYSTEM_STATUS ReadSgnupProperty(UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle,DBP_CONTENT_ELEMENT *res_data)
{
    SYSTEM_STATUS           status      = UMS_CDS_CB_STATUS_FAILED;

    /* Read any req. prop for prepared SignupId */
    status = PVRDB_Prepared_Stmt_GetResult(PVRDB_DB_TYPE_SIGNUP, obj_handle->SessionHandle[1],res_data);
    if ( DP_API_STATUS_OK != status )
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "ReadItemProperty",
                             "status = %lu, res_hndl %p",
                             status, (void *)obj_handle->SessionHandle[1]));
    }

    return status;
}
#endif

/* BIND query statement with given programm id and STEP */
SYSTEM_STATUS RetrvItemPropsQuery(UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle)
{
    SYSTEM_STATUS           status      = UMS_CDS_CB_STATUS_FAILED;
    DBP_CONTENT_ELEMENT     filter;
    DBP_CONTENT_PROPERTY    content_property = {EMD_PLANNER_PROP_PROGRAMID,{0}};

    filter.num_of_properties = 1; /* where is only for program id*/
    content_property.property_value.integer_value = object_handle->program_id;
    filter.content_property = &content_property;
    do
    {
    /*1. bind progId with prepared statement */
    status = PVRDB_Prepared_Stmt_Bind(PVRDB_DB_TYPE_PLANNER,
                                        &filter,
                                            object_handle->SessionHandle[0]);
        if ( DP_API_STATUS_OK != status )
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                 "RetrvItemPropsQuery",
                                 " Bind Failed status = %lu, program id:[%d]",
                                 status, object_handle->program_id));
                status = UMS_CDS_CB_STATUS_FAILED;
                break;
        }

    /*2. step the prepared stmt to get first(and only) record */
        status = PVRDB_Prepared_Stmt_Step(PVRDB_DB_TYPE_PLANNER, object_handle->SessionHandle[0]);
        if ( DP_API_STATUS_CONTINUE != status )
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                             "RetrvItemPropsQuery",
                                 " Step Failed status = %lu, program id:[%d]",
                                 status, object_handle->program_id));
            status = UMS_CDS_CB_STATUS_NO_OBJECTS;
            break;
        }

#ifdef PPVR_SERIES_SUPPORTED
		if (DVR_SYSTEM_MODE_PVR == DBP_GetCurrentSystemMode())
		{
	        /* 3. Step & Bind SignupDB */
	        status = RetrvSgnupPropsQuery(object_handle);
	        if ( UMS_CDS_CB_STATUS_OK != status )
	        {
	            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
	                                 "RetrvItemPropsQuery",
	                                     " RetrvSgnupPropsQuery Failed status = %lu, program id:[%d]",
	                                 status, object_handle->program_id));
	            status = UMS_CDS_CB_STATUS_FAILED;
	            break;
	        }
		}
#endif

        status = UMS_CDS_CB_STATUS_OK;
    }while(0);
    return status;
}

/* Read requested property for given program id */
SYSTEM_STATUS ReadItemProperty(UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle,DBP_CONTENT_ELEMENT *res_data)
{
    SYSTEM_STATUS           status      = UMS_CDS_CB_STATUS_FAILED;

    /* Read any req. prop for prepared ProgId */
    status = DBP_GetCDSProperties(obj_handle->program_id,obj_handle->SessionHandle[0],res_data);
    if ( DP_API_STATUS_OK != status )
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "ReadItemProperty",
                             "status = %lu, res_hndl %p",
                             status, (void *)obj_handle->SessionHandle[0]));
    }

    return status;
}

/*******************************************************************************
 *  Common UMS Callback registered which Informs UMS client of start of an UpdateObject action.
 *  param [in] object - object to be updated.
 *  param [in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *  param [in] secure_key_buffer - buffer containing the equivalent binary version of the secure key
 *  param [in] secure_key_buffer_len- secure key length
 *
 *  Returns #upnp error code will be returned
 *
 ******************************************************************************/
uint32_t UMS_DM_PLANNER_PLUGIN_UpdateObjStartCB(UMS_CDS_OBJECT_HANDLE object,
                                                     void *priv,
                                                     const uint8_t *secure_key_buffer,
                                                     uint32_t secure_key_buffer_len)
{
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    uint32_t upnp_err = UMS_DM_SOAP_E_ACTION_FAILED;
    UMS_DM_PLANNER_UPDATE_OBJECT_INFO *update_obj_info = &(g_planner_plugin_master.update_obj_info);

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_UpdateObjStartCB",
                       "priv = 0X%x, object:%lu",
                       priv, object));

    if ((priv != NULL) && (priv == &g_planner_plugin_master) &&
        (IsValidObjectHandle(obj_handle)) == true)
    {
        if (update_obj_info->is_update_in_progress != true)
        {
            update_obj_info->is_update_in_progress = true;

            /* CQ:01709606, if the property being updated for content which is
            protected by a SecureKey, store it in a buffer and use in UpdateObjCommitCB */
            if((NULL != secure_key_buffer) && (secure_key_buffer_len > 0))
            {
                /* cache the secure key and length */
                update_obj_info->sec_key_buffer = (char *)UPNP_MGR_MemoryAllocate(secure_key_buffer_len);
                if(NULL != update_obj_info->sec_key_buffer)
                {
                    memset(update_obj_info->sec_key_buffer, 0u, (size_t)secure_key_buffer_len);

                    /* copy buffer to UMS_DM buffer */
                    memcpy((void*)update_obj_info->sec_key_buffer, (void *)secure_key_buffer,
                                                        (size_t)secure_key_buffer_len);
                    update_obj_info->sec_key_len = secure_key_buffer_len;

                    /* This is to say that, it is an act on secured object */
                    update_obj_info->is_secured_update_valid = true;
                    upnp_err = UMS_DM_SOAP_E_ACTION_SUCCESS;
                }
            }
            else
            {
                /* normal request */
                upnp_err = UMS_DM_SOAP_E_ACTION_SUCCESS;
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_UpdateObjStartCB",
                               "Another update is already in progress "));
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_UpdateObjStartCB",
                    "Invalid parameter passed"));
        upnp_err = UMS_DM_SOAP_E_INVALID_ARGS;
    }
    return upnp_err;
}

/*******************************************************************************
 *  Common UMS Callback registered to write a property value.
 *  param [in] client_prop_id - client property id that identifies property to read.
 *  param [in] instance - specifies instance of multi-valued independent property.
 *  param [in] object - to read property from.
 *  param [in] priv - private data supplied in UMS_CDS_RegisterContainer().
 *  param [in] prop_value_str - property value string to write.
 *  Returns #UMS_CDS_CB_STATUS_OK - If successful
 *  Returns #UMS_CDS_CB_STATUS_FAILED - If failed
 *  Returns #UMS_CDS_CB_STATUS_INVALID_PARAM - If invalid param was passed
 *  Returns #UMS_CDS_CB_STATUS_SKIP - If property should be skipped for some object
 *
 ******************************************************************************/
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_WritePropVal(void *client_prop_id,
                                      uint32_t instance,
                                      UMS_CDS_OBJECT_HANDLE object,
                                      void *priv,
                                      const UMS_String prop_value_str)
{

    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property = NULL;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    STATUS status;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_WritePropVal",
       "client_prop_id = 0X%x, instance = %u,object:%lu",
       client_prop_id, instance, object));
    if ((client_prop_id != NULL) && (object != UMS_CDS_NULL_OBJECT_HANDLE) &&
        ((IsValidObjectHandle(obj_handle)) == true) && (priv != NULL) &&
        (priv == &g_planner_plugin_master) && (prop_value_str != NULL))
    {
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;

        if (IsPropertyUpdatable(property->global_table_prop_id) == true)
        {
            status = AddPropertyToUpdateList(property->global_table_prop_id,
                                             instance,
                                             prop_value_str);

            if (status == OK)
            {
                ret_status = UMS_CDS_CB_STATUS_OK;
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                   "UMS_DM_PLANNER_PLUGIN_WritePropVal",
                   "AddPropertyToUpdateList failed "));
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
               "UMS_DM_PLANNER_PLUGIN_WritePropVal",
               "Property %u is not updatable ",property->global_table_prop_id ));

            ret_status = UMS_CDS_CB_STATUS_READ_ONLY;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_WritePropVal",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  Common UMS Callback registered which Informs UMS client of end of an UpdateObject action.
 *  param [in] object - object to be updated.
 *  param [in] priv - private data supplied in call to UMS_CDS_RegisterContainer().
 *
 *
 *  Returns : upnp error code returned
 *
 ******************************************************************************/
uint32_t UMS_DM_PLANNER_PLUGIN_UpdateObjCommitCB(UMS_CDS_OBJECT_HANDLE object,
                                     void *priv, bool commit)
{
    uint32_t commit_upnp_err = UMS_DM_SOAP_E_ACTION_FAILED;
    STATUS status = NOT_OK;
    UBYTE err;
    UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    UMS_DM_PLANNER_UPDATE_OBJECT_INFO *upd_obj_info = &(g_planner_plugin_master.update_obj_info);
    char *secure_key_buffer = upd_obj_info->sec_key_buffer;
    bool is_valid_secure_update = upd_obj_info->is_secured_update_valid;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_UpdateObjCommitCB",
                       "priv = 0X%x, object:%lu ,commit =%s",
                       priv, object, ((commit == true)? "true":"false")));

    if ((priv != NULL) && (priv == &g_planner_plugin_master) &&
        (IsValidObjectHandle(object_handle)) == true)
    {
        if (commit == true)
        {
            /* CQ:01709606, if the property being updated for content which is
            protected by a SecureKey, send Update with Secure Key event to engine */
            if(true == is_valid_secure_update)
            {
                status = X_NDS_SendUpdateObjectReqToApp(object_handle->program_id ,
                                                        upd_obj_info,
                                                        (const char *)secure_key_buffer,
                                                        (ULONG)(upd_obj_info->sec_key_len));
            }
            else
            {
                status = SendUpdateObjectReqToApp(object_handle->program_id ,
                                                upd_obj_info);
            }

            if (status == OK)
            {
                OSSemPend(upd_obj_info->update_obj_sem,
                          UPDATE_OBJ_RESP_TIMEOUT , &err);

                if (err == OS_NO_ERR)
                {
                    /* SUCCESS */
                    commit_upnp_err = upd_obj_info->error_code;
                }
                else
                {
                    /* Time out happened, ACTION_FAILED */
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                       "UMS_DM_PLANNER_PLUGIN_UpdateObjCommitCB",
                                        "Semaphore timed out "));
                }
            }
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_UpdateObjCommitCB",
                    "Invalid parameter passed"));
        commit_upnp_err = UMS_DM_SOAP_E_INVALID_ARGS;
    }

    /* reset the update object list irrespective of the status so that next
       update object is not affected */
    ResetUpdateObjPropList();
    upd_obj_info->is_update_in_progress = false;

    /* freeing the security buffer allocated in UpdateObjStartCB,
    whether we succeeded or failed */
    if((true == is_valid_secure_update) && (NULL != secure_key_buffer))
    {
        (void)UPNP_MGR_MemoryFree((void *)secure_key_buffer);
        upd_obj_info->sec_key_buffer = NULL;
    }

    upd_obj_info->is_secured_update_valid = false;

    return commit_upnp_err;
}

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadDownloadBookingStatus(void *client_prop_id,
                                                 uint32_t instance,
                                                 UMS_CDS_OBJECT_HANDLE object,
                                                 void *priv,
                                                 uint8_t *prop_value_buffer,
                                                 uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT  *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    DBP_CONTENT_ELEMENT res_data;
    DBP_CONTENT_PROPERTY ppvr_res_content[4] = {INITIALIZE_DBP_CONTENT_PROPERTY};
    UMS_DM_PLANNER_DOWNLOAD_STATUS download_status = UMS_DM_PLANNER_DOWNLOAD_STATUS_ILLEGAL;
    DBP_MEDIA_SESSION_STATE msp_session_state = DBP_SESSION_STATE_UNDEF;
    XBOOL is_failed = XFALSE;
    XBOOL is_download_event = XFALSE;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
     "UMS_DM_PLANNER_PLUGIN_ReadDownloadBookingStatus",
     "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
     client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property    = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 , buffer_length);

        ppvr_res_content[0].pvr_property_id = property->db_prob_id;
        ppvr_res_content[1].pvr_property_id = EMD_PLANNER_PROP_IS_FAILED;
        ppvr_res_content[2].pvr_property_id = EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT;
        ppvr_res_content[3].pvr_property_id = EMD_PLANNER_PROP_MSP_SESSION_STATE;

        res_data.num_of_properties = 4;
        res_data.content_property =  &ppvr_res_content[0];

        ret_status = ReadItemProperty(obj_handle, &res_data);
        if (ret_status == DP_API_STATUS_OK)
        {
            download_status    = ppvr_res_content[0].property_value.integer_value;
            is_failed          = ppvr_res_content[1].property_value.integer_value;
            is_download_event  = ppvr_res_content[2].property_value.integer_value;
            msp_session_state  = ppvr_res_content[3].property_value.integer_value;

            if ((XTRUE == is_failed) && (XTRUE == is_download_event))
            {
                download_status = UMS_DM_PLANNER_DOWNLOAD_STATUS_FAILED;
            }
            else if(DBP_SESSION_STATE_SUSPENDED == msp_session_state)
            {
                download_status = UMS_DM_PLANNER_DOWNLOAD_STATUS_SUSPENDED;
            }

            UMS_FMT_FormatUint32((uint32_t) download_status, prop_value_buffer);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadDownloadBookingStatus",
                             "dwld_st = %lu, is_failed:%u, is_dwld_evt:%d, msp_sess_st %lu prop_value_buffer %s",
                             download_status,is_failed, is_download_event, msp_session_state, (char *)prop_value_buffer));
            ret_status = UMS_CDS_CB_STATUS_OK;
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadDownloadBookingStatus",
                        "ReadItemProperty Failed "));
            ret_status = UMS_CDS_CB_STATUS_FAILED;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadDownloadBookingStatus",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}


