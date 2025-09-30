/*****************************************************************************
*  Copyright (c) 2011  : NDS Limited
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
*  File Name              : ums_dm_planner_plugin_cbs.c
*  Author                 : Madhusudhan Nagaraju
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

#include "systemtime.h"

#include "apitype.h"
#include "apigui.h"
#include "apievent.h"
#include "apixdbg.h"

#include "coredbg.h"
#include "coretask.h"
#include "upnp_mgr.h"

#include "pcdbif_ext.h"
#include "pcdbif.h"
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
#include "ums_dm_planner_plugin.h"
#include "ums_dm_planner_plugin_int.h"
#include "ums_dm_planner_callbacks.h"
#include "ums_dm_planner_plugin_if.h"
#ifdef ENABLE_SYNC_AND_GO
#include "ums_tfm_dm_plugin_cbs.h"
#include "ums_tfm_dm_plugin.h"
#endif
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e72 +e607*/

#define UNUSED_PARAMETER(x) (x = x)

#define MS_TO_SECS (1000)

#define MIN(a,b) ((a <= b) ? a : b)


#define CLOCK_TICKS_PER_SEC  (100) /* Number of system ticks per second
                                      assuming clock tick time is 10 MS. */

#define UPDATE_OBJ_RESP_TIMEOUT (10 * CLOCK_TICKS_PER_SEC)

/* CQ 1265874 */
#define DVB_RATING_TYPE           "nds.com_internal"
#define RES_PROTOCOL_INFO         "internal:%s:*:*"
#define EVENT_ID_TYPE             "SI_PROGRAMID"
#define SERIES_ID_TYPE            "nds.com_SID"
#define SERVICE_TYPE_DIGITAL      "DIGITAL"
#define SERVICE_TYPE_SI           "SI"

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

#define MAX_RES_ID_SIZE                    (64)

/* CQ1277031 */
#ifndef UMS_DM_ARA_PLAYBACK_PORT_NO
#define UMS_DM_ARA_PLAYBACK_PORT_NO    (38767u)
#endif

#define UMS_DM_OPTIONAL_URIS_START_INDEX        2
#define UMS_DM_RES_PROP_FILE_URI_INSTANCE       0
#define UMS_DM_RES_PROP_ARA_URI_INSTANCE        1
#define UMS_DM_CONTENT_STREAMING_URL_SCHEME             "http://"
#define UMS_DM_CONTENT_TRANSFER_URL_SCHEME              "http://"

#ifdef UMS_DM_DISABLE_4K_CONTENT_SHARING
#define CONTENT_BLOCK_4K_PARAM_BAGS (1)
#else
#define CONTENT_BLOCK_4K_PARAM_BAGS (0)
#endif /* UMS_DM_DISABLE_4K_CONTENT_SHARING */


typedef enum _dlna_org_flag
{
    DLNA_ORG_FLAG_TM_S = 0x00800000,
    DLNA_ORG_FLAG_TM_B = 0x00200000,
}DLNA_ORG_FLAG;


/** Transform resExt child properties */
#ifdef ENABLE_SYNC_AND_GO
#define PROP_RES_EXT_STR                                        "upnp:resExt"
#define PROP_RES_EXT_TRANFORM_INFO_STR                          "upnp:transformInfo"
#define PROP_RES_EXT_TRANFORM_INFO_INPUT_STR                    "upnp:input"
#define PROP_ATTR_OBJECT_ID_STR                                 "objectID"
#define PROP_ATTR_RES_ID_STR                                    "resID"
#define PROP_ATTR_COMPONENT_IDS_STR                             "componentIDs"
#define PROP_RES_EXT_TRANFORM_INFO_TRANFORM_NAME_STR            "upnp:transformName"
#define PROP_ATTR_FRIENDLY_NAME_STR                             "FriendlyName"
#define PROP_RES_EXT_TRANFORM_INFO_TRANFORM_TASK_ID_STR         "upnp:transformTaskID"
#define PROP_ATTR_TRANFORM_TASK_STATE_STR                       "transformTaskState"
typedef struct PLANNER_RES_EXT_DATA_
{
    UBYTE *res_id;
    UBYTE *object_id;
    ULONG transcode_id;
    enum UMS_TFM_TransformTaskState transform_task_state;
}PLANNER_RES_EXT_DATA;
#endif
extern UMS_DM_PLANNER_PLUGIN_MASTER  g_planner_plugin_master;
/* XML context used for reading xml configuration and also for forming resExt XML */
extern SYSTEMUTIL_CTX_Context g_ums_dm_xml_ctx_handle;

#ifdef PLANNER_TEST_USED
static void PrintParamBag(PCDB_PARAMETER_BAG_PARAMETER *sch_param_bag,
                          UBYTE num_of_parambag);
#endif

static STATUS ConvertPCDBPropIdToUMSDMPropId(PCDB_PROP pcdb_prop_id, uint32_t num_of_props,
                                    UMS_DM_PROPERTY_TABLE_INDEX *ums_dm_prop_list);
static void GetAssociatedUMSDMPropertyCount(PCDB_PROP pcdb_prop_id, USHORT *num_of_props);


static STATUS FormatResID(uint32_t instance,
                            UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle,
                            uint32_t buffer_length,
                            uint8_t *prop_value_buffer);
#ifdef ENABLE_SYNC_AND_GO
static const char *GetTranscodingProfileName(ULONG profile_id);

static bool IsTransformProperty(ULONG property);

static STATUS CreateResExtXML(PLANNER_RES_EXT_DATA *res_ext_data,
                                    SYSTEMUTIL_XML_Document_t *xml_doc);

static STATUS AddElementAndAttrToXML(SYSTEMUTIL_XML_Node_t parent_node,
                                                const DOMString ele_name,
                                                const DOMString ele_value,
                                                const DOMString attr_name,
                                                const DOMString attr_value,
                                                SYSTEMUTIL_XML_Element_t *newElement);
#endif /* ENABLE_SYNC_AND_GO */

#ifdef ENABLE_CONTENT_STREAMING
static STATUS UmsDmPlannerPluginParseContentStreamingUri(UBYTE *uri,
                                            UMS_DM_URI_EXTRACT *extract);
#endif /* ENABLE_CONTENT_STREAMING */
#ifdef ENABLE_SYNC_AND_GO
static STATUS UmsDmPlannerPluginParseSyncAndGoUri(UBYTE *uri,
                                            UMS_DM_URI_EXTRACT *extract);

#endif
static void UmsDmPlannerPluginFindURIsToGenerate(UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle, ULONG *uri_mask);
static uint32_t UmsDmPlannerPluginGetNumberOfURIsToGenerate(UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle);
static void UmsDmPlannerPluginGetURIDetailByInst(UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle,
                                                uint32_t instance,
                                                UMS_DM_PVR_URI_TYPE *uri_type,
                                                uint32_t *uri_instance);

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
    XSTATUS xstatus;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    PCDB_STRING_DATA property_value;
    XUCHAR folder_name[PCDB_MAX_DIR_PATH_LENGTH + 1] = {0};
    char ip_address[MAX_LEN_OF_IPV4_ADDRESS] = {0}; /* Only IPV4 supported */
    UMS_DM_PVR_URI_TYPE uri_type = UMS_DM_PVR_URI_TYPE_INVALID;
    uint32_t uri_instance = 0;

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
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        ret_status = UMS_CDS_CB_STATUS_OK;

        property_value.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
        property_value.string.plain_string.pString = (XUCHAR*)folder_name;
        property_value.string.plain_string.string_len = PCDB_MAX_DIR_PATH_LENGTH;

        xstatus = PCDB_GetPropString(obj_handle->session_handle,
                               obj_handle->program_id,
                               property->db_prob_id,
                               &property_value);

        if (xstatus == XSTATUS_OK)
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
#if 0
                    /* CQ:1736281- Removed IP address from the File URI */
                    /* the res property for local playback will take the format
                       "file://pvr/foldername" so format the same */
                    snprintf((char *)prop_value_buffer, buffer_length, "file://pvr/%s",
                             folder_name);
#else
                    /* CSCvn40319- Appended with prog id as per upnp spec */
                    /* Playback fails from voice app on SFRB content because of folder_name as RBS0
                       which would be same for all events in actively growing RB.
                       As per upnp spec, xtv prog id is used for url.
                       AppEngine/Clients also updated for not to use folder_name */
                    snprintf((char *)prop_value_buffer, buffer_length, "file://pvr/%lX",
                             obj_handle->program_id);
#endif
                        break;

                    case UMS_DM_PVR_URI_TYPE_ARA:
                    /* CQ1277031 Instance 2 of res property will be used for ARA playback in MRDVR
                       Format will be ara://STB-IP-address:port/pvr/foldername */
                    snprintf((char *)prop_value_buffer, buffer_length, "ara://%s:%u/pvr/%s",
                             ip_address,UMS_DM_ARA_PLAYBACK_PORT_NO,
                             folder_name);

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
 *  UMS Callback registered to read the value of property "resext@id"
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadResExtIdCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    ULONG transcode_id;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadResExtIdCB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        ret_status = UMS_CDS_CB_STATUS_OK;
        /* http:transcode_prog_id so format the same*/
        if(OK == UMS_TFM_DM_GetTranscodeID(obj_handle->session_handle,
                                    obj_handle->program_id,
                                    instance,
                                    &transcode_id))
        {
            snprintf((char *)prop_value_buffer, buffer_length, "http:%lu",transcode_id);
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadResExtIdCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
#endif /* ENABLE_SYNC_AND_GO */

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "vx:X_transcodingProfiles"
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTransProfilesCB(void *client_prop_id,
                                                        uint32_t instance,
                                                        UMS_CDS_OBJECT_HANDLE object,
                                                        void *priv,
                                                        uint8_t *prop_value_buffer,
                                                        uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *property = NULL;
    PCDB_GROUP_TYPE group_type = PCDB_GROUP_TYPE_UNDEF;
    XUSHORT profile_count = 0;
    XULONG profile_id = 0;
    XUSHORT indx = 0;
    PCDB_QUERY_DATA query_data;
    char *profile_name;
    uint32_t bytes_written = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadTransProfilesCB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        /* Get the Group Type property */
        PCDB_GetPropLong(obj_handle->session_handle,
                          obj_handle->program_id,
                          E_PCDB_PROP_GROUP_TYPE,
                          (XULONG *)&group_type);

        if ( PCDB_GROUP_TYPE_UNDEF != group_type)
        {
            property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;

            ret_status = UMS_CDS_CB_STATUS_OK;

            query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
            query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_COUNT;
            query_data.ref_type.program_id = obj_handle->program_id;
            query_data.prop_num = (XULONG)property->db_prob_id;

            PCDB_GetPropShortEx(obj_handle->session_handle,
                                &query_data,
                                &profile_count);

            /* Prepare a CSV list of profile names */
            for (indx = 0; indx < profile_count; indx++)
            {
                query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;
                query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
                query_data.ref_type.program_id = obj_handle->program_id;
                query_data.prop_num = (XULONG)property->db_prob_id;
                query_data.data.index = indx;

                PCDB_GetPropLongEx(obj_handle->session_handle,
                                    &query_data,
                                    &profile_id);

                profile_name = GetTranscodingProfileName(profile_id);

                if (NULL != profile_name)
                {
                    strncat((const char *)&(prop_value_buffer[bytes_written]),
                                              profile_name,
                                             (buffer_length - bytes_written));
                    bytes_written = strlen(prop_value_buffer);

                    strncat((const char *)&(prop_value_buffer[bytes_written]),
                                              ",",
                                             (buffer_length - bytes_written));
                    bytes_written += strlen((char*)",");
                }
                else
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                     "UMS_DM_PLANNER_PLUGIN_ReadTransProfilesCB",
                                     "Failed to find profile name for ID %u ", profile_id));
                }
            }

            /* Replace last "," with a NULL terminator */
            prop_value_buffer[bytes_written - 1]= (uint8_t)'\0';

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadTransProfilesCB",
                             "prop_value_buffer %s", (char *)prop_value_buffer));
        }
        else
        {
            ret_status = UMS_CDS_CB_STATUS_SKIP;

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadTransProfilesCB",
                             "Prog ID %u Not a group Item so skip this property",
                             obj_handle->program_id));
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadTransProfilesCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
#endif /* ENABLE_SYNC_AND_GO */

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
            ret_status = UMS_CDS_CB_STATUS_OK;

            /* CQ 1262685 : res@size has been modified from SHORT to LONG in PCDB */
            if (PCDB_GetPropLong(
                        obj_handle->session_handle,
                        obj_handle->program_id,
                        property->db_prob_id,
                        &property_value) == XSTATUS_OK)
            {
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
    UMS_DM_PLANNER_PLUGIN_OBJECT  *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    PCDB_STRING_DATA property_value;
    XUCHAR locator_str[PCDB_MAX_LOC_EVENT_LENGTH + 1] = {0};
    USHORT temp = 0;
    USHORT ser_id = 0;
    USHORT nw_id = 0;
    USHORT ts_id = 0;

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
        ret_status = UMS_CDS_CB_STATUS_OK;

        obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;

        /*Get the value for type "SI"*/
        if (instance == 0)
        {
            /* CQ1277031 */
            property_value.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
            property_value.string.plain_string.pString = (XUCHAR*)locator_str;
            property_value.string.plain_string.string_len = PCDB_MAX_LOC_EVENT_LENGTH;

            if (PCDB_GetPropString(
                                obj_handle->session_handle,
                                obj_handle->program_id,
                                E_PCDB_PROP_LOCATOR_EVENT,
                                &property_value) == XSTATUS_OK)
            {
               memset(prop_value_buffer, 0 , buffer_length);

               sscanf((char *)locator_str, "%hu,%hu,%hu,%hu",
                       &nw_id, &ts_id, &ser_id, &temp);

               snprintf((char *)prop_value_buffer, buffer_length, "%u,%u,%u",
                        nw_id, ts_id, ser_id);

               UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UMS_DM_PLANNER_PLUGIN_ReadServiceLocatorCB",
                                "locator_str = %s ServiceLocator data is %s",
                                locator_str, (char *)prop_value_buffer));
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                            "UMS_DM_PLANNER_PLUGIN_ReadServiceLocatorCB",
                            "Failed to get Property Data"));
            }
        }
        else if(instance == 1)/* CQ 1265874 : Get the value for type "DIGITAL"*/
        {
            XUSHORT l_channel_nr;

            if (PCDB_GetPropShort(
                                obj_handle->session_handle,
                                obj_handle->program_id,
                                E_PCDB_PROP_LOGICAL_CHANNEL,
                                &l_channel_nr) == XSTATUS_OK)
            {
                /* The format is LCN,0 as we don't have a major channel no. */
                snprintf((char *)prop_value_buffer,buffer_length,"%hu,0",
                          l_channel_nr);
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
 *  UMS Callback registered to read the value of property "upnp:payPerView"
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
    XBOOL ippv_value = XFALSE;
    XBOOL oppv_value = XFALSE;
    XBOOL prop_value = XFALSE;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_HIGH_REPORT, INS_FILE_LINE,
      "UMS_DM_PLANNER_PLUGIN_ReadIsPPVFlagCB",
      "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
      client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if(((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0) && (buffer_length >= STR_FORMATTED_UINT_STORAGE)))
    {
        memset(prop_value_buffer, 0 , buffer_length);

        PCDB_GetPropBool(
                    obj_handle->session_handle,
                    obj_handle->program_id,
                    E_PCDB_PROP_IPPV,
                    &ippv_value);

        PCDB_GetPropBool(
                    obj_handle->session_handle,
                    obj_handle->program_id,
                    E_PCDB_PROP_OPPV,
                    &oppv_value);

        if (ippv_value == XTRUE || oppv_value == XTRUE)
        {
            prop_value = XTRUE;
        }

        UMS_FMT_FormatUint32((uint32_t) prop_value, prop_value_buffer);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadIsPPVFlagCB",
                         "prop_value_buffer %s", (char *)prop_value_buffer));

        ret_status = UMS_CDS_CB_STATUS_OK;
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
 *  UMS Callback registered to read the value of property "vx:X_flags@hd"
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadStreamDefinitionTypeFlag(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT  *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    XSTREAM_DEFINITION_TYPE prop_value = XSTREAM_DEFINITION_TYPE_UNDEF;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property = NULL;
    XBOOL result = XFALSE;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
             "UMS_DM_PLANNER_PLUGIN_ReadStreamDefinitionTypeFlag",
             "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
             client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 , buffer_length);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
             "UMS_DM_PLANNER_PLUGIN_ReadStreamDefinitionTypeFlag",
             "property->global_table_prop_id = %u", property->global_table_prop_id));

        obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;

        if (PCDB_GetPropChar(
                            obj_handle->session_handle,
                            obj_handle->program_id,
                            E_PCDB_PROP_STREAM_DEFINITION_TYPE,
                            (XUCHAR *)&prop_value) == XSTATUS_OK)
        {
            if ((XSTREAM_DEFINITION_TYPE_VIDEO_SD == prop_value) &&
                (PROP_INDEX_FLAGS_SD == property->global_table_prop_id))
            {
                result = XTRUE;
            }
            else if ((XSTREAM_DEFINITION_TYPE_VIDEO_HD == prop_value) &&
                (PROP_INDEX_FLAGS_HD == property->global_table_prop_id))
            {
                result = XTRUE;
            }
            else if ((XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K == prop_value) &&
                (PROP_INDEX_FLAGS_UHD == property->global_table_prop_id))
            {
                result = XTRUE;
            }
            else if (((XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10 == prop_value) &&
                      (PROP_INDEX_FLAGS_UHD_HDR10 == property->global_table_prop_id)) ||
                     ((XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10_PLUS == prop_value) &&
                      (PROP_INDEX_FLAGS_UHD_HDR10_PLUS == property->global_table_prop_id)) ||
                     ((XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HLG == prop_value) &&
                      (PROP_INDEX_FLAGS_UHD_HLG == property->global_table_prop_id)))
            {
                result = XTRUE;
            }
            else if ((XSTREAM_DEFINITION_TYPE_VIDEO_3D == prop_value) &&
                (PROP_INDEX_FLAGS_IS_3D == property->global_table_prop_id))
            {
                result = XTRUE;
            }
            else
            {
                /* Will not come here */
            }
        }

        UMS_FMT_FormatUint32((uint32_t)result, prop_value_buffer);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadStreamDefinitionTypeFlag",
                         "prop_value = %d, prop_value_buffer %s, result = %d",
                         prop_value, (char *)prop_value_buffer, result));

        ret_status = UMS_CDS_CB_STATUS_OK;
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadStreamDefinitionTypeFlag",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "vx:X_bookingActive"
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadBookingActiveFlag(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT  *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    PCDB_RECORD_STATUS rec_status = E_PCDB_RECORD_STATUS_ILLEGAL;
    PCDB_DOWNLOAD_STATUS downld_status = E_PCDB_DOWNLOAD_STATUS_ILLEGAL;
    XULONG booking_type = 0;
    XBOOL result = XFALSE;


    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
     "UMS_DM_PLANNER_PLUGIN_ReadBookingActiveFlag",
     "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
     client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        memset(prop_value_buffer, 0 , buffer_length);

        /* CQ1277031 */
        PCDB_GetPropLong(obj_handle->session_handle,
                         obj_handle->program_id,
                         E_PCDB_PROP_BOOKING_TYPE,
                         (XULONG *)&booking_type);

        switch(booking_type)
        {
            case PCDB_BOOK_TYPE_RECORDING:
                PCDB_GetPropLong(obj_handle->session_handle,
                             obj_handle->program_id,
                             E_PCDB_PROP_RECORD_STATUS,
                             (XULONG *)&rec_status);

                 result = (rec_status == E_PCDB_RECORD_STATUS_RECORDING) ? XTRUE : XFALSE;
                 break;
            case PCDB_BOOK_TYPE_DOWNLOAD:
                PCDB_GetPropLong(obj_handle->session_handle,
                                 obj_handle->program_id,
                                 E_PCDB_PROP_PDL_DOWNLOAD_STATUS,
                                 (XULONG *)&downld_status);
                 result = (downld_status == E_PCDB_DOWNLOAD_STATUS_DOWNLOADING) ? XTRUE : XFALSE;
                 break;
            default:
                 break;
        }

        sprintf((char *)prop_value_buffer, "%u", result);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadBookingActiveFlag",
                         "booking_type = %lu, rec_status = %lu, downld_status = %lu, prop_value_buffer %s",
                         booking_type, rec_status, downld_status,(char *)prop_value_buffer));
        ret_status = UMS_CDS_CB_STATUS_OK;
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadBookingActiveFlag",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;

}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "vx:X_recStatus@failed"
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadRecFailedFlag(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT  *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    PCDB_RECORD_STATUS prop_value = E_PCDB_RECORD_STATUS_ILLEGAL;
    XBOOL result = XFALSE;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
     "UMS_DM_PLANNER_PLUGIN_ReadRecFailedFlag",
     "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
     client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        memset(prop_value_buffer, 0 , buffer_length);

        if (PCDB_GetPropLong(
                            obj_handle->session_handle,
                            obj_handle->program_id,
                            E_PCDB_PROP_RECORD_STATUS,
                            (XULONG *)&prop_value) == XSTATUS_OK)
        {
            /* CQ1277031 */
           result = ((prop_value == E_PCDB_RECORD_STATUS_FAILED) ?  XTRUE : XFALSE);
        }

        sprintf((char *)prop_value_buffer, "%u", result);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadRecFailedFlag",
                         "prop_value = %lu , prop_value_buffer %s",
                         prop_value, (char *)prop_value_buffer));
        ret_status = UMS_CDS_CB_STATUS_OK;
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadRecFailedFlag",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;

}

/*******************************************************************************
 *  Common UMS Callback registered to read a property vx:X_canonicalName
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadSortStringCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    XUCHAR title_str[PCDB_MAX_EVENT_NAME_LENGTH + 1] = {0};
    PCDB_STRING_DATA title;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadSortStringCB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        memset(prop_value_buffer, 0 , buffer_length);

        ret_status = UMS_CDS_CB_STATUS_OK;

        title.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
        title.string.plain_string.pString = (XUCHAR*)title_str;
        title.string.plain_string.string_len = PCDB_MAX_EVENT_NAME_LENGTH + 1;

        if (PCDB_GetPropString(obj_handle->session_handle,
                               obj_handle->program_id,
                               E_PCDB_PROP_EVENT_NAME,
                               &title) == XSTATUS_OK)
        {
            GetSortString(title_str, title.string.plain_string.string_len,
                          prop_value_buffer, buffer_length);
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadSortStringCB",
                             "PCDB_GetPropString failed"));
        }

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadSortStringCB",
                         "prop_value_buffer %s", (char *)prop_value_buffer));
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadSortStringCB",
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
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        if (PCDB_GetPropLong(
                    obj_handle->session_handle,
                    obj_handle->program_id,
                    property->db_prob_id,
                    &property_time) == XSTATUS_OK)
        {
            /* No need to Convert xtv time to system time as both are in timestamps  */
            if (property_time != 0)
            {
                UMS_FMT_FormatUtcTime(property_time, prop_value_buffer);
            }

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadTimeCB",
                             "property_time = %lu, prop_value_buffer %s",
                              property_time, (char *)prop_value_buffer));

        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadTimeCB",
                        "PCDB_GetPropLong Failed "));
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
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    XULONG property_duration = 0;
    XSTATUS pcdb_status = 0;
#if defined (ENABLE_CONTENT_STREAMING ) || defined(ENABLE_SYNC_AND_GO)
    UMS_DM_PVR_URI_TYPE uri_type = UMS_DM_PVR_URI_TYPE_INVALID;
    uint32_t uri_instance = 0;
#endif /* (ENABLE_CONTENT_STREAMING ) || defined(ENABLE_SYNC_AND_GO)*/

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
        ret_status = UMS_CDS_CB_STATUS_OK;
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;

#ifdef ENABLE_SYNC_AND_GO
       UmsDmPlannerPluginGetURIDetailByInst(obj_handle,
                                            instance,
                                            &uri_type,
                                            &uri_instance);

       if(uri_type == UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER)
       {
            pcdb_status = UMS_TFM_DM_GetTranscodeProgDuration(obj_handle->session_handle,
                                                              obj_handle->program_id,
                                                              uri_instance,
                                                              &property_duration);
       }
       else
#endif /* ENABLE_SYNC_AND_GO */
       {
           pcdb_status = PCDB_GetPropLong(obj_handle->session_handle,
                                      obj_handle->program_id,
                                      property->db_prob_id,
                                      &property_duration);
       }
       if(XSTATUS_OK == pcdb_status)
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
                    /* PCDB returns durations in milliseconds so convert it to seconds */
                    property_duration = property_duration/MS_TO_SECS;
                    (void)UMS_FMT_FormatDuration((uint32_t) property_duration, prop_value_buffer);
                }
            }

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadDurationCB",
                             "property_duration = %lu, prop_value_buffer %s",
                             property_duration, (char *)prop_value_buffer));
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadDurationCB",
                        "PCDB_GetPropLong Failed "));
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
    XULONG signup_id = 0;
    XBOOL is_sign_up = XFALSE;
    uint32_t record_id = 0;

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
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        /* CQ 1748051 */
        /* Check whether it is a signup or not */
        if (PCDB_GetPropBool(obj_handle->session_handle,
                             obj_handle->program_id,
                             E_PCDB_PROP_STRATEGY_SERIES,
                             &is_sign_up) == XSTATUS_OK)
        {
            if (is_sign_up == XTRUE)
            {
                if (PCDB_GetPropLong(
                            obj_handle->session_handle,
                            obj_handle->program_id,
                            E_PCDB_PROP_SIGNUP_ID,
                            &signup_id) == XSTATUS_OK)
                {
                    record_id = (uint32_t)signup_id;
                }
                else
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                      "UMS_DM_PLANNER_PLUGIN_ReadRecSchId",
                                      "Failed to get property E_PCDB_PROP_SIGNUP_ID"));
                }
            }
            else
            {
                record_id = (uint32_t)obj_handle->program_id;
            }

            /* Get the recorded schedule Id from UMS */
            (void)UMS_SRS_GetRecordScheduleID(record_id,
                                              (bool)is_sign_up,
                                              (char *)prop_value_buffer,
                                              buffer_length);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadRecSchId",
                             "prop_value_buffer %s",
                             (char *)prop_value_buffer));
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_ReadRecSchId",
                              "Failed to get property E_PCDB_PROP_STRATEGY_SERIES"));
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadRecSchId",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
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

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
         "UMS_DM_PLANNER_PLUGIN_ReadConstantString",
         "property->global_table_prop_id = %u", property->global_table_prop_id));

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
    XULONG property_value = 0;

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
        ret_status  = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        if (PCDB_GetPropLong(
                    obj_handle->session_handle,
                    obj_handle->program_id,
                    property->db_prob_id,
                    &property_value) == XSTATUS_OK)
        {
            if (property_value == XQUOTA_ID_USER) /* User Quata */
            {
                strncpy((char *)prop_value_buffer, "User", buffer_length);
            }
            else if(property_value == XQUOTA_ID_NETWORK)
            {
                strncpy((char *)prop_value_buffer, "Network", buffer_length);
            }
            else
            {
                /* Do Nothing */
            }

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadDiskQuotaNameCB",
                             "property_value = %lu, prop_value_buffer %s",
                             property_value, (char *)prop_value_buffer));
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadDiskQuotaNameCB",
                        "PCDB_GetPropLong Failed "));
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

    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    XULONG property_value = 0;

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
        property    = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        ret_status  = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        if (PCDB_GetPropLong(
                    obj_handle->session_handle,
                    obj_handle->program_id,
                    property->db_prob_id,
                    &property_value) == XSTATUS_OK)
        {

            property_value = ConvertXServTypeToUpnp((ULONG)property_value);

            UMS_FMT_FormatUint32(property_value, prop_value_buffer);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadServiceTypeCB",
                             "property_value = %lu, prop_value_buffer %s",
                             property_value, (char *)prop_value_buffer));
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
*  UMS Callback registered to read a property vx:X_EpgInfoBits and vx:X_PurchasePacket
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

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadHexStringCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    XDATA property_value = {NULL, 0};
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property = NULL;
    ULONG pcdb_prop_size = 0;
    ULONG max_prop_size = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
      "UMS_DM_PLANNER_PLUGIN_ReadHexStringCB",
      "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
      client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL))
    {
        memset(prop_value_buffer, 0 , buffer_length);

        /* CQ 1296894 */
        property    = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;

        pcdb_prop_size = GetPCDBPropMaxSize(property->db_prob_id);
        max_prop_size = (pcdb_prop_size * 2) + 1; /* Hex encoding needs 2 Bytes for each Byte of data + 1 for NULL terminator */

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
          "UMS_DM_PLANNER_PLUGIN_ReadHexStringCB",
          "pcdb_prop_size = %u, max_prop_size = %u",pcdb_prop_size ,max_prop_size));

        if((pcdb_prop_size > 0) && (buffer_length >= max_prop_size))
        {
            property_value.data = UPNP_MGR_MemoryAllocate(pcdb_prop_size);

            if(NULL != property_value.data)
            {
                property_value.length = pcdb_prop_size;

                if (PCDB_GetPropData(
                            obj_handle->session_handle,
                            obj_handle->program_id,
                            property->db_prob_id,
                            &property_value) == XSTATUS_OK)
                {
                    /* Make sure PCDB has retruned some data */
                    if(property_value.length > 0)
                    {
                        ret_status = UMS_CDS_CB_STATUS_OK;
                        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadHexStringCB",
                         "property_value.data %s",
                         (char *)property_value.data));
                        ConvertBytesToHexString(property_value.data,
                                                property_value.length,
                                                prop_value_buffer,
                                                buffer_length);

                        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                         "UMS_DM_PLANNER_PLUGIN_ReadHexStringCB",
                                         "prop_value_buffer %s",
                                         (char *)prop_value_buffer));
                    }
                }
                else
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                      "UMS_DM_PLANNER_PLUGIN_ReadHexStringCB",
                                      "PCDB_GetPropData Failed "));
                }
                UPNP_MGR_MemoryFree(property_value.data);
            }
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadHexStringCB",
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
    XULONG property_value = 0;
    xuint64_t size = 0;
    xuint64_t temp = 0;
    const xuint64_t multiplier = 1024u;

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
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        if (PCDB_GetPropLong(
                    obj_handle->session_handle,
                    obj_handle->program_id,
                    property->db_prob_id,
                    &property_value) == XSTATUS_OK)
        {
            /*CQ01912903 : Convert disk estimated size from KB to bytes.*/
            if (PROP_INDEX_DISK_ESTIMATED_SIZE == property->global_table_prop_id)
            {
                /* Convert the 32-bit value to a 64-bit value with higher word value as 0*/
                temp = u32_to_xuint64_t(0 , (uint32_t)property_value);

                /* Convert Kilobytes into bytes as the property is expected to be in terms of
                   bytes */
                size = xuint64_t_mult(&temp, &multiplier);

                UMS_FMT_FormatXuint64(size, prop_value_buffer);
            }
            else
            {
                UMS_FMT_FormatUint32((uint32_t) property_value, prop_value_buffer);
            }

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadLongCB",
                             "property_value = %lu, prop_value_buffer %s",
                             property_value, (char *)prop_value_buffer));
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadLongCB",
                        "PCDB_GetPropLong Failed "));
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
 *  Common UMS Callback registered to read a property which is of type BOOLEAN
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadBoolCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;

    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT                    *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    XBOOL property_value = XFALSE;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadBoolCB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        if (PCDB_GetPropBool(
                    obj_handle->session_handle,
                    obj_handle->program_id,
                    property->db_prob_id,
                    &property_value) == XSTATUS_OK)
        {
            UMS_FMT_FormatUint32((uint32_t) property_value, prop_value_buffer);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadBoolCB",
                             "property_value = %u prop_value_buffer %s",
                             property_value, (char *)prop_value_buffer));
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadBoolCB",
                        "PCDB_GetPropBool Failed "));
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadBoolCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*******************************************************************************
 *  Common UMS Callback registered to read a property which is of type SHORT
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadShortCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property = NULL;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    XUSHORT property_value = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadShortCB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        if (PCDB_GetPropShort(
                    obj_handle->session_handle,
                    obj_handle->program_id,
                    property->db_prob_id,
                    &property_value) == XSTATUS_OK)
        {
            UMS_FMT_FormatUint32((uint32_t) property_value, prop_value_buffer);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadShortCB",
                             "property_value = %u, prop_value_buffer %s",
                             property_value, (char *)prop_value_buffer));
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadShortCB",
                        "PCDB_GetPropShort Failed "));
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadShortCB",
                    "Invalid parameter passed"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

    return ret_status;
}

/*CQ1723942*/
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
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle = NULL;
    XI64 property_value = {{0}};
    xuint64_t property_val_xuint64 = {0};

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadXI64CB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE)
        && ((IsValidObjectHandle((UMS_DM_PLANNER_PLUGIN_OBJECT *)object)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        obj_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        if (PCDB_GetPropXI64(
                    obj_handle->session_handle,
                    obj_handle->program_id,
                    property->db_prob_id,
                    &property_value) == XSTATUS_OK)
        {

            property_val_xuint64 = u32_to_xuint64_t((uint32_t)property_value.DontUseIt[1],(uint32_t)property_value.DontUseIt[0]);
            UMS_FMT_FormatXuint64(property_val_xuint64, prop_value_buffer);


            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadXI64CB",
                             "prop_value_buffer %s",
                             (char *)prop_value_buffer));

        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadXI64CB",
                        "PCDB_GetPropXI64 Failed "));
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
    PCDB_STRING_DATA property_value;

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
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        property_value.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
        property_value.string.plain_string.pString = (XUCHAR*)prop_value_buffer;
        property_value.string.plain_string.string_len = buffer_length;

        PCDB_GetPropString(obj_handle->session_handle,
                           obj_handle->program_id,
                           property->db_prob_id,
                           &property_value);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadStringCB",
                         "prop_value_buffer %s", (char *)prop_value_buffer));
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

/*CQ1744146*/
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
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = NULL;
    PCDB_STRING_DATA property_value;
    uint8_t *ptr= NULL;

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
        obj_handle = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        property_value.string_type = PCDB_STRING_TYPE_PLAIN_STRING;
        property_value.string.plain_string.pString = (XUCHAR*)prop_value_buffer;
        property_value.string.plain_string.string_len = buffer_length - 1;

        /*The price and currency are stored as a single string in PCDB in the format "price_value currency_string"
         Eg: "2 EURO". So after retrieval of the string from PCDB, it has to be parsed for the price and currency.*/
        if (PCDB_GetPropString(obj_handle->session_handle,
                           obj_handle->program_id,
                           property->db_prob_id,
                           &property_value) == XSTATUS_OK )

        {
            ptr = (uint8_t *)strchr((char *)prop_value_buffer,' ');

            if (ptr != NULL)
            {
                if((PROP_INDEX_PRICE == property->global_table_prop_id))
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
                        "PCDB_GetPropString Improper Price string format "));
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadPriceStringCB",
                        "PCDB_GetPropString Failed "));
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
 *  Common UMS Callback registered to read a property which is raw data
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadDataCB(void *client_prop_id,
                                               uint32_t instance,
                                               UMS_CDS_OBJECT_HANDLE object,
                                               void *priv,
                                               uint8_t *prop_value_buffer,
                                               uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;

    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    XDATA property_value = {NULL, 0};

   UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
      "UMS_DM_PLANNER_PLUGIN_ReadDataCB",
      "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
      client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property    = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        property_value.data = (XUCHAR *)prop_value_buffer;
        property_value.length = buffer_length - 1; /* CQ 1296894 */

        if (PCDB_GetPropData(
                    obj_handle->session_handle,
                    obj_handle->program_id,
                    property->db_prob_id,
                    &property_value) == XSTATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadDataCB",
                             "prop_value_buffer %s",
                             (char *)prop_value_buffer));
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadDataCB",
                        "PCDB_GetPropData Failed for prob id %u",
                        property->db_prob_id));
        }
        ret_status = UMS_CDS_CB_STATUS_OK;

    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadDataCB",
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
    PCDB_BOOKING_TYPE property_value = PCDB_BOOK_TYPE_UNDEF;
    char *class_str = NULL;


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
        ret_status = UMS_CDS_CB_STATUS_OK;

        /* CQ 1482892 */
        PCDB_GetPropLong(obj_handle->session_handle,
                         obj_handle->program_id,
                         E_PCDB_PROP_BOOKING_TYPE,
                         (XULONG *)&property_value);

        if (property_value == PCDB_BOOK_TYPE_REMINDER)
        {
            class_str = UMS_DM_PLANNER_PLUGIN_REMINDER_ITEM_CLASS;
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
                         "prop_value_buffer %s", (char *)prop_value_buffer));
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
 *  Common UMS Callback registered to read a property of type Char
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadCharCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle   = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    XUCHAR property_value = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
       "UMS_DM_PLANNER_PLUGIN_ReadCharCB",
       "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
       client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL) && (instance == 0)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        memset(prop_value_buffer, 0 , buffer_length);
        property    = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        ret_status = UMS_CDS_CB_STATUS_OK;

        if(PCDB_GetPropChar(
                        obj_handle->session_handle,
                        obj_handle->program_id,
                        property->db_prob_id,
                        (XUCHAR *)&property_value) == XSTATUS_OK)
        {

            UMS_FMT_FormatUint32((uint32_t) property_value, prop_value_buffer);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadCharCB",
                             "property_value = %c, prop_value_buffer %s",
                             property_value, (char *)prop_value_buffer));
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadCharCB",
                        "PCDB_GetPropChar Failed "));
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadCharCB",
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
    ULONG disk_size = 0;
    XSTATUS stat = 0;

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
    ULONG disk_size = 0;
    XSTATUS stat = 0;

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
                snprintf((char *)prop_value_buffer,buffer_length,"%u", disk_size);
            }
            break;
            case PROP_INDEX_STORAGE_USED:
            {

                stat = XQUOTA_GetUsedSizeInKB (XQUOTA_ID_USER, &disk_size);

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_ReadContProp",
                                  "storage used size : %u",buffer_length,disk_size ));
                snprintf((char *)prop_value_buffer,buffer_length,"%u", disk_size);
            }
            break;
            case PROP_INDEX_STORAGE_FREE:
            {

                stat = XQUOTA_GetFreeSizeInKB (XQUOTA_ID_USER, &disk_size);

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_ReadContProp",
                                  "buff len = %u free space available %u",buffer_length,disk_size ));
                snprintf((char *)prop_value_buffer,buffer_length,"%u", disk_size);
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
    SYSTEM_STATUS ret_status = UMS_CDS_CB_STATUS_FAILED;

    if ((priv != NULL) && (priv == &g_planner_plugin_master) &&
        (NULL != db_is_available))
    {
        /* Check whether PCDB DB is ready */
        if (PCDB_IsDBReady((XBOOL *) db_is_available) == XSTATUS_OK)
        {
            ret_status  = UMS_CDS_CB_STATUS_OK;
        }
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
                /* noraml request */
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
    PCDB_SEARCH_PARAM search_param;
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

        memset(&search_param, 0 , sizeof(search_param));

        status = GetFreeSortOrder(&planner_sort_order);
        if (status != OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_SortCriteriaToSortOrderCB",
                              "No Free Sort Orders available [STATUS: %d]", status));
            break; /* Break DO-WHILE loop */
        }

        status = FormPCDBSortCriteria(&(planner_sort_order->sort_order), sort_criteria);
        if(status != OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_SortCriteriaToSortOrderCB",
                      "FormPCDBSortCriteria failed [Status:%d]", status));

            sys_status = UMS_CDS_CB_STATUS_INVALID_SORT;
            break; /* Break DO-WHILE loop */
        }


        search_param.sort_criteria = planner_sort_order->sort_order;

        if (PCDB_ValidateParam(&search_param) != XSTATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_SortCriteriaToSortOrderCB",
                      "PCDB_ValidateParam failed for sort criteria"));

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
    PCDB_SEARCH_PARAM p_searchParam;
    XSTATUS x_status = X_ERROR;
    ULONG req_size = 0;
    struct UMS_SCP_Tree *search_tree = NULL;
    PCDB_PARAMETER_BAG_PARAMETER *sch_param_bag;
#ifdef UMS_DM_DISABLE_4K_CONTENT_SHARING
    ULONG stream_filter_flags = 0U;
#endif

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
            memset(&p_searchParam, 0 , sizeof(p_searchParam));

            status = GetFreeSearchFilter(&search_filter);

            if(OK != status)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB",
                                  "GetFreeSearchFilter failed [status:%d]", status));
                break; /* Break DO-WHILE loop */
            }

            search_filter->num_of_params = (uint32_t)num_of_parambag_req;
#ifdef UMS_DM_DISABLE_4K_CONTENT_SHARING
            if(false == IsUMSPropertyFound(search_tree, PROP_INDEX_FLAGS_UHD))
            {
                stream_filter_flags |= PCDB_SEARCH_PROP_FLAG_UHD_4K_EVENT;
            }
            if(false == IsUMSPropertyFound(search_tree, PROP_INDEX_FLAGS_UHD_HDR10))
            {
                stream_filter_flags |= PCDB_SEARCH_PROP_FLAG_UHD_HDR10_EVENT;
            }
            if(false == IsUMSPropertyFound(search_tree, PROP_INDEX_FLAGS_UHD_HDR10_PLUS))
            {
                stream_filter_flags |= PCDB_SEARCH_PROP_FLAG_UHD_HDR10_PLUS_EVENT;
            }
            if(false == IsUMSPropertyFound(search_tree, PROP_INDEX_FLAGS_UHD_HLG))
            {
                stream_filter_flags |= PCDB_SEARCH_PROP_FLAG_UHD_HLG_EVENT;
            }
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB",
                              "stream_filter_flags : 0x%x", stream_filter_flags));
            if(0U != stream_filter_flags)
            {
                search_filter->num_of_params++;
            }
#endif
            req_size = (search_filter->num_of_params*sizeof(PCDB_PARAMETER_BAG_PARAMETER));

            search_filter->sch_param_bag = UPNP_MGR_MemoryAllocate(req_size);

            if(NULL == search_filter->sch_param_bag)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB",
                               " UPNP_MGR_MemoryAllocate failed"));
                sys_status = UMS_CDS_CB_STATUS_FAILED;

                break; /* Break DO-WHILE loop */
            }

            sch_param_bag = search_filter->sch_param_bag;
#ifdef UMS_DM_DISABLE_4K_CONTENT_SHARING
            if(0U != stream_filter_flags)
            {
                /* Avoid 4K / UHD_HDR content sharing */
                search_filter->sch_param_bag[0].type = PCDB_PARAM_TYPE_STREAM_DEFINITION;
                search_filter->sch_param_bag[0].mOperator =
                                        PCDB_PARAMETER_MATH_OPERATOR_NOT_EQUAL_TO;
                search_filter->sch_param_bag[0].data.int_value = stream_filter_flags;
                search_filter->sch_param_bag[0].lOperator =
                                            PCDB_PARAMETER_LOGIC_OPERATOR_AND;

                sch_param_bag = &search_filter->sch_param_bag[1];
            }
#endif /* UMS_DM_DISABLE_4K_CONTENT_SHARING */

            status = FormPCDBSearchCriteria(sch_param_bag,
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

            p_searchParam.pParam_bag = search_filter->sch_param_bag;
            p_searchParam.num_of_params = search_filter->num_of_params;

#ifdef PLANNER_TEST_USED
            PrintParamBag(search_filter->sch_param_bag, search_filter->num_of_params);
#endif
            x_status = PCDB_ValidateParam(&p_searchParam);

            if(XSTATUS_OK != x_status)
            {
                sys_status = UMS_CDS_CB_STATUS_INVALID_SEARCH;

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_CreateObjectFilterCB",
                               " PCDB_ValidateParam of Search Param failed [xstatus: %u]", x_status));
                break; /* Break DO-WHILE loop */
            }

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
        if (search_filter != NULL)
        {
            if (search_filter->sch_param_bag != NULL)
            {
                FreeSearchFilter(search_filter);
            }
        }
    }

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

static void PopulateSearchLanguageParam(PCDB_SEARCH_PARAM *search_param)
{
    PCDB_PARAMETER_BAG_PARAMETER    *param_bag = NULL;
    XULONG                          param_index = 0;
    USHORT                          difference = 0;
    SYSTEMSTRING_Encoding           str_encod = SYSTEMSTRING_ENCODING_UNDEF;
    USHORT                          dvb_charset = CHARSET_ANSI;

    search_param->resultLang = SYSTEMLANG_ANY;
    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                           "PopulateSearchLanguageParam",
                           " Entry"));

    for (param_index = 0; param_index < search_param->num_of_params; param_index ++)
    {
        param_bag = &(search_param->pParam_bag[param_index]);
        switch (param_bag->type)
        {
            case PCDB_PARAM_TYPE_EVENT_NAME:
            case PCDB_PARAM_TYPE_EVENT_SYNOPSIS:
            {
                if ((PCDB_STRING_TYPE_PLAIN_STRING == param_bag->data.string_data.string_type) &&
                    (NULL != param_bag->data.string_data.string.plain_string.pString))
                {
                    UMS_DM_Util_GetDVBCharsetAndSystemStringEncoding(
                        param_bag->data.string_data.string.plain_string.pString,
                        param_bag->data.string_data.string.plain_string.string_len,
                        &str_encod, &dvb_charset);

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_LOW_REPORT, INS_FILE_LINE,
                                         "PopulateSearchLanguageParam",
                                         "str_encod[%d] dvb_charset[%d]",
                                         str_encod, dvb_charset));

                    /*
                     * Currently only Hebrew is supported.
                     * Other search language can be mapped based on project.
                     */
                    if (CHARSET_HEBREW == dvb_charset)
                    {
                        search_param->resultLang = SYSTEMLANG_ISO639_hebrew;
                    }
                }
            }
                break;

            default:
                break;
        }
    }
    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,
                       "PopulateSearchLanguageParam",
                       " Exit"));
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
    STATUS status = OK;
    XSTATUS pcdb_status;
    PCDB_SESSION_HANDLE PcdbSessionHandle = PCDB_INVALID_SESSION_HANDLE;
    PCDB_SEARCH_PARAM SearchParam;
    UMS_DM_PLANNER_SORT_ORDER *planner_sort_order = NULL;
    UMS_DM_PLANNER_SEARCH_FILTER *search_filter = NULL;
    UMS_DM_PLANNER_LIST_HANDLE *list_handle = NULL;
    UMS_DM_PLANNER_PLUGIN_PCDB_SEARCH_INFO *handle = NULL;
    UBYTE sem_err = 0;
    PCDB_SESSION_DATA session_data;

    /* CQ 1482892 */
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

        planner_sort_order = (UMS_DM_PLANNER_SORT_ORDER *)get_list_params->sort_order;
        search_filter = (UMS_DM_PLANNER_SEARCH_FILTER *)get_list_params->filter;

        if(NULL == search_filter)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_GetListCB",
                               "Invalid search filter received "));

            ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
            break; /* Break DO-WHILE loop */
        }

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "UMS_DM_PLANNER_PLUGIN_GetListCB",
           "Entered filter = 0x%x sort_order = 0x%x start_index = %u req_num_items = %u priv = 0x%x",
            search_filter,planner_sort_order,get_list_params->start_index,
            get_list_params->req_num_objs,get_list_params->cont_priv));

        memset(&SearchParam, 0, sizeof(SearchParam));

        /* Consider only valid sort criteria */
        if ((get_list_params->sort_order != UMS_CDS_NULL_SORT_ORDER) &&
            ((IsValidSortOrder(planner_sort_order)) == true))
        {
            memcpy(&SearchParam.sort_criteria, &planner_sort_order->sort_order,
                   sizeof(planner_sort_order->sort_order));
        }

        /* Consider only valid search criteria */
        if ((get_list_params->filter != UMS_CDS_NULL_FILTER_HANDLE) &&
            ((IsValidSearchFIlter(search_filter))== true))
        {
            SearchParam.num_of_params = search_filter->num_of_params;

            SearchParam.pParam_bag = search_filter->sch_param_bag;
        }

        /* get a session handle which will be used as priv data PCDBStartSearch req */
        status = GetFreeSearchSessionHandle(&handle);
        if(OK != status)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_GetListCB",
                               " No free search sessions available [status: 0X%x]", status));
            break; /* Break DO-WHILE loop */
        }

       /*create a pcdb Search Session*/
        session_data.session_type = PCDB_SESSION_TYPE_SEARCH;
        pcdb_status = PCDB_CreateSessionEx(g_planner_plugin_master.pcdb_client.handle,
                                           session_data, &PcdbSessionHandle);

        if (XSTATUS_OK != pcdb_status)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_GetListCB",
                              " PCDB_CreateSessionEx failed [PCDB Status:0x%x]",
                              pcdb_status));
            break; /* Break DO-WHILE loop */
        }

        /* Store the session handle */
        handle->search_handle = PcdbSessionHandle;

        /* default language and encoding for result strings */
        SearchParam.resultEncoding = SYSTEMSTRING_ENCODING_UTF8;/*ULive01479441*/
        SearchParam.resultLang     = SYSTEMLANG_ANY;

        PopulateSearchLanguageParam(&SearchParam);

        SearchParam.partial_threshold = 0;
        /* This is because PCDB doesn't take start index we retrieve all
           and give UMS only what was requested */
        SearchParam.max_results_req = MAX_ULONG_VALUE;

        /* Start the search here */
        pcdb_status = PCDB_StartSearch(PcdbSessionHandle, &SearchParam,
                                      (PCDB_CLIENT_USER_DATA)handle);

        if (pcdb_status != XSTATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_GetListCB",
                              " PCDB_StartSearch failed [PCDB Status:0x%x]",
                              pcdb_status));
            break; /* Break DO-WHILE loop */
        }

        OSSemPend(g_planner_plugin_master.async_response, 0, &sem_err);

        if ((handle->search_status == PCDB_SEARCH_STATUS_COMPLETED) ||
            (handle->search_status == PCDB_SEARCH_STATUS_PARTIAL))
        {
            if ((handle->actual_num_results > 0) &&
                (handle->actual_num_results > get_list_params->start_index))
            {
                status = GetFreeListHandle(&list_handle);

                if (status == OK)
                {
                    list_handle->PcdbSessionHandle = PcdbSessionHandle;
                    list_handle->start_index = get_list_params->start_index;
                    list_handle->total_num_items = handle->actual_num_results;
                    list_handle->list_type = UMS_DM_LIST_TYPE_SEARCH_OR_BROWSE;
                    *list = (UMS_CDS_LIST_HANDLE)list_handle;
                    *total_num_objs = handle->actual_num_results;
                    *actual_num_objs = MIN(get_list_params->req_num_objs,
                               (handle->actual_num_results - get_list_params->start_index));
                    ret_status = UMS_CDS_CB_STATUS_OK;

                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                      "UMS_DM_PLANNER_PLUGIN_GetListCB",
                                       "Successful *list = 0x%x *total_num_items = %lu *actual_num_items = %lu",
                                       *list, *total_num_objs ,*actual_num_objs));
                }
                else
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                      "UMS_DM_PLANNER_PLUGIN_GetListCB",
                                       "GetFreeListHandle failed"));
                }
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_GetListCB",
                                   "No objects matching the criteria found"));

                /* If there are no objects matching the criteria then we should return
                   Ok with num of items as 0 */
                ret_status = UMS_CDS_CB_STATUS_OK;
                *total_num_objs = 0;
                *actual_num_objs = 0;
                *list = UMS_CDS_NULL_LIST_HANDLE;
                break;/* Break DO-WHILE loop */
            }
        }
    }while(false);

    /* Free resources either the callback failed or no matching objects were found */
    if ((ret_status != UMS_CDS_CB_STATUS_OK) ||
        (*list == UMS_CDS_NULL_LIST_HANDLE))
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_GetListCB",
                          " Callback operation failed "));

        /* If some failure happened and a PCDB session was created then release
           it here */
        if (PcdbSessionHandle != PCDB_INVALID_SESSION_HANDLE)
        {
            (void)PCDB_CloseSearch(PcdbSessionHandle);
            (void)PCDB_ReleaseSession(PcdbSessionHandle);
        }

        /* If some failure happened and a session handle was allocated free it here */
        if (handle != NULL)
        {
            FreeSearchSessionHandle(handle);
        }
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
    XSTATUS         pcdbStat = X_OK;
    UMS_DM_PLANNER_LIST_HANDLE *planner_list_handle = (UMS_DM_PLANNER_LIST_HANDLE *)list_handle;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_FreeListCB",
                       "Entered list_handle = 0x%x priv =0x%x ", list_handle, priv));

    /* for batch update session dont close the session */
    if ((list_handle != UMS_CDS_NULL_LIST_HANDLE) && (priv == &g_planner_plugin_master) &&
        (IsValidListHandle(planner_list_handle) == true))
    {
        if(UMS_DM_LIST_TYPE_SEARCH_OR_BROWSE == planner_list_handle->list_type)
        {
            pcdbStat = PCDB_CloseSearch(planner_list_handle->PcdbSessionHandle);
            if (pcdbStat == XSTATUS_OK)
            {
                (void)PCDB_ReleaseSession(planner_list_handle->PcdbSessionHandle);
            }
        }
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
    XSTATUS pcdbStat = X_OK;
    XPROGRAM_ID ProgId = 0;
    XULONG NumElems = 1;
    UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle = NULL;
    STATUS status = NOT_OK;
    UMS_DM_PLANNER_LIST_HANDLE *planner_list_handle = (UMS_DM_PLANNER_LIST_HANDLE *)list_handle;
    ULONG actual_index = 0;
    UMS_DM_BATCH_UPDATE_LIST *update_list = NULL;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_GetListObjectCB",
                      "Entered list_handle = 0x%x object_index = %u priv =0x%x ",
                      list_handle, object_index, priv));

    if ((list_handle != UMS_CDS_NULL_LIST_HANDLE) && (object != NULL) && (object_type != NULL) &&
        ((IsValidListHandle(planner_list_handle) == true)))
    {
        update_list = planner_list_handle->list.batch_update_list;
        /* Calculate the actual index with the start index stored while retrieving the
           list and the requested index */
        actual_index = planner_list_handle->start_index + object_index;

        if (actual_index < planner_list_handle->total_num_items)
        {
            status = GetFreeObjectHandle(&object_handle);
            if (status == OK)
            {
                if(planner_list_handle->list_type == UMS_DM_LIST_TYPE_SEARCH_OR_BROWSE)
                {
                    /* get the program ID for the required index in the list */
                    pcdbStat = PCDB_GetResultProgramIds(planner_list_handle->PcdbSessionHandle,
                                                            actual_index, &NumElems,
                                                            &ProgId, PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
                }
                else if((planner_list_handle->list_type == UMS_DM_LIST_TYPE_UPDATED) ||
                        (planner_list_handle->list_type == UMS_DM_LIST_TYPE_DELETED) ||
                        (planner_list_handle->list_type == UMS_DM_LIST_TYPE_ADDED))
                {
                    ProgId   = update_list[object_index].prog_id;
                    pcdbStat = XSTATUS_OK;
                }

                if (XSTATUS_OK == pcdbStat)
                {
                    object_handle->program_id = ProgId;
                    object_handle->session_handle = planner_list_handle->PcdbSessionHandle;

                    if((UMS_DM_LIST_TYPE_UPDATED == planner_list_handle->list_type) ||
                       (UMS_DM_LIST_TYPE_SEARCH_OR_BROWSE == planner_list_handle->list_type))
                    {
                        /* Notify PCDb that results will be retreived for the PROG id so
                           caches all the data for that object */
                        pcdbStat = PCDB_StartRetriveResultForProgId(
                                                    planner_list_handle->PcdbSessionHandle,
                                                    ProgId,
                                                    PCDB_CALLBACK_TYPE_CLIENT_CONTEX);
                        if (pcdbStat == XSTATUS_OK)
                        {
                            UmsDmPlannerPluginFindURIsToGenerate(object_handle, &object_handle->uris_required);
                        }
                    }
                    if (XSTATUS_OK == pcdbStat)
                    {
                        if(planner_list_handle->list_type == UMS_DM_LIST_TYPE_UPDATED)
                        {
                            object_handle->ums_dm_object_type = UMS_DM_OBJECT_TYPE_BATCH_UPDATE;
                            object_handle->object_list.object_data_list.num_of_prop =
                                    update_list[object_index].object_data_list.num_of_prop;
                            object_handle->object_list.object_data_list.pcdb_props =
                                    update_list[object_index].object_data_list.pcdb_props;
                            /* This property pointer will be freed while freeing
                             * the list handle. So once we copy the properties we
                             * should make it to NULL just to prevent double free.
                             */
                            update_list[object_index].object_data_list.pcdb_props = NULL;
                        }
                        else if(planner_list_handle->list_type == UMS_DM_LIST_TYPE_SEARCH_OR_BROWSE)
                        {
                            object_handle->ums_dm_object_type = UMS_DM_OBJECT_TYPE_SEARCH_OR_BROWSE;
                        }
                        *object = (UMS_CDS_OBJECT_HANDLE)object_handle;
                        *object_type = g_planner_plugin_master.cds_container.bound_item_type;

                        ret_status = UMS_CDS_CB_STATUS_OK;

                        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                              "UMS_DM_PLANNER_PLUGIN_GetListObjectCB",
                              "PCDB_StartRetriveResultForProgId success ProgId =%u ", ProgId));
                    }
                    else
                    {
                        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                          "UMS_DM_PLANNER_PLUGIN_GetListObjectCB",
                                          "PCDB_StartRetriveResultForProgId failed"));
                    }
                }
                else
                {
                    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                      "UMS_DM_PLANNER_PLUGIN_GetListObjectCB",
                                      "PCDB_GetResultProgramIds failed"));
                }

                if (ret_status != UMS_CDS_CB_STATUS_OK)
                {
                    FreeObjectHandle(object_handle);
                }
            }
            else
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                  "UMS_DM_PLANNER_PLUGIN_GetListObjectCB",
                                   "GetFreeObjectHandle failed"));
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
    XSTATUS pcdbStat = XSTATUS_OK;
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
            /* ULive01731007 */
            ret_status = UMS_CDS_CB_STATUS_OK;

            /* PCDB_StopRetriveResultForProgId will be called for OBJECT_TYPE
                 BATCH_UPDATE,SEARCH_OR_BROWSE, LOCATED_OBJECT */
            if(UMS_DM_OBJECT_TYPE_UNDEFINED != object_handle->ums_dm_object_type)
            {
                /* Notify PCDB that result retreival stops here */
                pcdbStat = PCDB_StopRetriveResultForProgId(object_handle->session_handle,
                                                                                         object_handle->program_id,
                                                                                         PCDB_CALLBACK_TYPE_CLIENT_CONTEX);

                if (XSTATUS_OK != pcdbStat)
                {
                     UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                                       "UMS_DM_PLANNER_PLUGIN_FreeObjectCB",
                                                         "PCDB_StopRetriveResultForProgId failed for search_handle =%u prog id = %u status = %u",
                                       object_handle->session_handle, object_handle->program_id,pcdbStat));
                }
            }
            /* If the object handle was allocated for a GetlocatedObject call then
               we have to release the search session here because normally this is
               done in FreeList callback which will not be done in this case */
            if (UMS_DM_OBJECT_TYPE_LOCATED_OBJECT == object_handle->ums_dm_object_type)
            {

                pcdbStat = PCDB_ReleaseSession(object_handle->session_handle);
                    if (XSTATUS_OK != pcdbStat)
                    {
                        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                          "UMS_DM_PLANNER_PLUGIN_FreeObjectCB",
                                           "PCDB_ReleaseSession failed"));
                    }
                }
        /* Free the object handle irrespective of the status */
        FreeObjectHandle(object_handle);
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                      "UMS_DM_PLANNER_PLUGIN_FreeObjectCB",
                       "status : %#X",ret_status));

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
    USHORT pcdb_prop_count = 0;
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
        pcdb_prop_count = data_list->num_of_prop;

        for(indx = 0;indx < pcdb_prop_count;indx ++)
        {
            /* Get the counts of ums_dm properties which corresponds with pcdb property */
            GetAssociatedUMSDMPropertyCount(data_list->pcdb_props[indx], &count);
            (*num_props) += count;
        }

        if(*num_props > 0)
        {
            data_list->ums_dm_props =
                (UMS_DM_PROPERTY_TABLE_INDEX *)UPNP_MGR_MemoryAllocate(sizeof(UMS_DM_PROPERTY_TABLE_INDEX) * (*num_props));

            if(NULL != data_list->ums_dm_props)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_NumOfObjProps",
                          "data_list.ums_dm_props : 0x%X",
                          data_list->ums_dm_props));

                memset(data_list->ums_dm_props, 0,(sizeof(UMS_DM_PROPERTY_TABLE_INDEX) * (*num_props)));
                for(indx = 0;indx < pcdb_prop_count;indx ++)
                {
                    /* Get the counts of ums_dm properties which corresponds with pcdb property */
                    GetAssociatedUMSDMPropertyCount(data_list->pcdb_props[indx], &count);
                    /* Convert pcdb property id to ums_dm property id */
                    status = ConvertPCDBPropIdToUMSDMPropId(data_list->pcdb_props[indx],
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
 *  Internal function which converts PCDB property value to UMS DM Property.
 *  param[in] pcdb_prop_id - pcdb property id, one of the members of PCDB_PROP.
 *  param[out] ums_prop_id - UMS property id of requested property.
 *
 *  Returns OK - If successful
 *  Returns NOT_OK - If failed
 *
 ******************************************************************************/

static STATUS ConvertPCDBPropIdToUMSDMPropId(PCDB_PROP pcdb_prop_id, uint32_t num_of_props,
                                    UMS_DM_PROPERTY_TABLE_INDEX *ums_dm_prop_list)
{
    STATUS ret_status = NOT_OK;
    UBYTE indx = 0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "ConvertPCDBPropIdToUMSDMPropId",
                      "Entered pcdb_prop_id = %d num_of_props = %d", pcdb_prop_id, num_of_props));

    for(indx = 0;((num_of_props) && (indx < UMS_DM_PLANNER_PLUGIN_MAX_CDS_ITEM_PROPERTY));indx ++)
    {
        if(g_planner_plugin_master.property[indx].db_prob_id == pcdb_prop_id)
        {
            *ums_dm_prop_list++ = g_planner_plugin_master.property[indx].global_table_prop_id;
            num_of_props--;
            ret_status = OK;
        }
    }

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_EXIT, INS_FILE_LINE,"ConvertPCDBPropIdToUMSDMPropId",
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
static void GetAssociatedUMSDMPropertyCount(PCDB_PROP pcdb_prop_id, USHORT *num_of_props)
{
    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "GetAssociatedUMSDMPropertyCount",
                      "entry pcdb_prop_id = %d", pcdb_prop_id));

    switch(pcdb_prop_id)
    {
        case E_PCDB_PROP_LOCATOR_EVENT:
        case E_PCDB_PROP_DURATION_REAL:
        case E_PCDB_PROP_PROP_FLAGS:
        case E_PCDB_PROP_UCRID:
            *num_of_props = 2;
        break;

        case E_PCDB_PROP_UNDEF:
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
    XPROGRAM_ID ProgId;
    STATUS status;
    XSTATUS pcdbStat;
    PCDB_SESSION_HANDLE PcdbSessionHandle = PCDB_INVALID_SESSION_HANDLE;
    UMS_DM_PLANNER_PLUGIN_OBJECT *object_handle = NULL;
    PCDB_SESSION_DATA session_data;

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

        session_data.session_type= PCDB_SESSION_TYPE_RETRIEVE;
        pcdbStat = PCDB_CreateSessionEx(g_planner_plugin_master.pcdb_client.handle,
                                        session_data, &PcdbSessionHandle);

        if (pcdbStat != XSTATUS_OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB",
                               "PCDB_CreateSessionEx failed pcdbStat = %u", pcdbStat));

            break; /* Break DO-WHILE loop */
        }

        status = GetFreeObjectHandle(&object_handle);

        if (status != OK)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                               "UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB",
                               "GetFreeObjectHandle failed "));

            break; /* Break DO-WHILE loop */
        }

        pcdbStat = PCDB_StartRetriveResultForProgId(
                                    PcdbSessionHandle,
                                    ProgId,
                                    PCDB_CALLBACK_TYPE_CLIENT_CONTEX);

        if (XSTATUS_OK == pcdbStat)
        {
            object_handle->program_id = ProgId;
            object_handle->session_handle = PcdbSessionHandle;
            object_handle->ums_dm_object_type = UMS_DM_OBJECT_TYPE_LOCATED_OBJECT;
            UmsDmPlannerPluginFindURIsToGenerate(object_handle, &object_handle->uris_required);
            *object = (UMS_CDS_OBJECT_HANDLE)object_handle;
            ret_status = UMS_CDS_CB_STATUS_OK;

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                  "UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB",
                   "PCDB_StartRetriveResultForProgId success ProgId =%u ",
                   ProgId));
            break;
        }
        else if(XSTATUS_PCDB_EVENT_NOT_FOUND == pcdbStat)
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                   "UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB",
                   "PCDB_StartRetriveResultForProgId failed as Object is not found!"));
            ret_status = UMS_CDS_CB_NO_SUCH_OBJECT;
            break;
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                   "UMS_DM_PLANNER_PLUGIN_GetLocatedObjectCB",
                   "PCDB_StartRetriveResultForProgId failed pcdbStat = %u ",pcdbStat));
            break;
        }
    }while(0);

    /* In case of any failure close the session with PCDB if it was created */
    if (UMS_CDS_CB_STATUS_OK != ret_status)
    {
        if (PcdbSessionHandle != PCDB_INVALID_SESSION_HANDLE)
        {
            (void)PCDB_ReleaseSession(PcdbSessionHandle);
        }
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
 *  UMS Callback registered to read the value of property "res@resolution"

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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPropResolution(void *client_prop_id,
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

#if defined (ENABLE_CONTENT_STREAMING ) || defined(ENABLE_SYNC_AND_GO)
    UMS_DM_TRANSCODER_CONFIG    *transcoder_config;
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */
#ifdef ENABLE_SYNC_AND_GO
    ULONG l_profile_id = 0;
    USHORT indx = 0;
#endif /* ENABLE_SYNC_AND_GO */

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
     "UMS_DM_PLANNER_PLUGIN_ReadPropResolution",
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
#if defined (ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
        transcoder_config   = UMS_DM_GetTranscoderConfig();
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */

        switch (uri_type)

        {
#ifdef ENABLE_CONTENT_STREAMING
            case UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING:
                sprintf((char *)prop_value_buffer, "%ux%u",
                        (unsigned int)transcoder_config->profiles[uri_instance].vid_resolution.width,
                        (unsigned int)transcoder_config->profiles[uri_instance].vid_resolution.height);

                ret_status = UMS_CDS_CB_STATUS_OK;
                break;
#endif /* ENABLE_CONTENT_STREAMING */
#ifdef ENABLE_SYNC_AND_GO
            case UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER:
            {
                if (UMS_TFM_DM_GetTranscodeProfileID(obj_handle->session_handle,
                                                     obj_handle->program_id,
                                                     uri_instance,
                                                     &l_profile_id) == OK)
                {
                    for(indx = 0; indx < transcoder_config->num_profiles; indx++)
                    {
                        if (transcoder_config->profiles[indx].profile_id == l_profile_id)
                        {
                            sprintf((char *)prop_value_buffer, "%ux%u",
                                    (unsigned int)transcoder_config->profiles[indx].vid_resolution.width,
                                    (unsigned int)transcoder_config->profiles[indx].vid_resolution.height);
                            ret_status = UMS_CDS_CB_STATUS_OK;
                            break;
                        }
                    }
                }
            }
            break;
#endif /* ENABLE_SYNC_AND_GO */

            default:
                ret_status = UMS_CDS_CB_STATUS_SKIP;
                break;

        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_ReadPropBitRate",
                           "Invalid Input Param"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "res@bitrate"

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

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPropBitRate(void *client_prop_id,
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

#if defined (ENABLE_CONTENT_STREAMING ) || defined(ENABLE_SYNC_AND_GO)
    UMS_DM_TRANSCODER_CONFIG    *transcoder_config;
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */
#ifdef ENABLE_SYNC_AND_GO
    ULONG l_profile_id = 0;
    USHORT indx = 0;
#endif /* ENABLE_SYNC_AND_GO */

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
     "UMS_DM_PLANNER_PLUGIN_ReadPropBitRate",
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
#if defined (ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
        transcoder_config   = UMS_DM_GetTranscoderConfig();
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */

        switch (uri_type)
        {
#ifdef ENABLE_CONTENT_STREAMING
            case UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING:

                sprintf((char *)prop_value_buffer,"%lu",
                        transcoder_config->profiles[uri_instance].output_max_bit_rate);
                ret_status = UMS_CDS_CB_STATUS_OK;
                break;
#endif /* ENABLE_CONTENT_STREAMING */
#ifdef ENABLE_SYNC_AND_GO
            case UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER:
            {
                if (UMS_TFM_DM_GetTranscodeProfileID(obj_handle->session_handle,
                                                     obj_handle->program_id,
                                                     uri_instance,
                                                     &l_profile_id) == OK)
                {
                    for(indx = 0; indx < transcoder_config->num_profiles; indx++)
                    {
                        if (transcoder_config->profiles[indx].profile_id == l_profile_id)
                        {
                            sprintf((char *)prop_value_buffer,"%lu",
                                    transcoder_config->profiles[indx].output_max_bit_rate);
                            ret_status = UMS_CDS_CB_STATUS_OK;
                            break;
                        }
                    }
                }
            }
            break;
#endif /* ENABLE_SYNC_AND_GO */

            default:
                ret_status= UMS_CDS_CB_STATUS_SKIP;
                break;
        }

    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_ReadPropBitRate",
                           "Invalid Input Param"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "res@samplefrequency"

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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPropSampleFreq(void *client_prop_id,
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
#if defined (ENABLE_CONTENT_STREAMING ) || defined(ENABLE_SYNC_AND_GO)
        UMS_DM_TRANSCODER_CONFIG    *transcoder_config;
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */
#ifdef ENABLE_SYNC_AND_GO
        ULONG l_profile_id = 0;
        USHORT indx = 0;
#endif /* ENABLE_SYNC_AND_GO */

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
     "UMS_DM_PLANNER_PLUGIN_ReadPropSampleFreq",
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
#if defined (ENABLE_CONTENT_STREAMING) || defined(ENABLE_SYNC_AND_GO)
        transcoder_config   = UMS_DM_GetTranscoderConfig();
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */

        switch (uri_type)
        {
#ifdef ENABLE_CONTENT_STREAMING
            case UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING:
                if (transcoder_config->profiles[uri_instance].sample_frequency > 0)
                {
                    snprintf(
                        (char *)prop_value_buffer,
                        buffer_length,
                        "%lu",
                        transcoder_config->profiles[uri_instance].sample_frequency);
                    ret_status = UMS_CDS_CB_STATUS_OK;
                }
                else
                {
                    ret_status = UMS_CDS_CB_STATUS_SKIP;
                }

                break;
#endif /* ENABLE_CONTENT_STREAMING */
#ifdef ENABLE_SYNC_AND_GO
            case UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER:
            {
                if (UMS_TFM_DM_GetTranscodeProfileID(obj_handle->session_handle,
                                                     obj_handle->program_id,
                                                     uri_instance,
                                                     &l_profile_id) == OK)
                {
                    for(indx = 0; indx < transcoder_config->num_profiles; indx++)
                    {
                        if (transcoder_config->profiles[indx].profile_id == l_profile_id)
                        {
                            if (transcoder_config->profiles[indx].sample_frequency > 0)
                            {
                                snprintf(
                                    (char *)prop_value_buffer,
                                    buffer_length,
                                    "%lu",
                                    transcoder_config->profiles[indx].sample_frequency);
                                ret_status = UMS_CDS_CB_STATUS_OK;
                            }
                            else
                            {
                                ret_status = UMS_CDS_CB_STATUS_SKIP;
                            }
                            break;
                        }
                    }
                }
            }
            break;
#endif /* ENABLE_SYNC_AND_GO */

            default:
                ret_status= UMS_CDS_CB_STATUS_SKIP;
                break;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_ReadPropSampleFreq",
                           "Invalid Input Param"));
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
 *  UMS Callback registered to read the value of property "res@usageInfo"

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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadPropUsageInfo(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
#if defined (ENABLE_CONTENT_STREAMING ) || defined(ENABLE_SYNC_AND_GO)
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    UMS_DM_PVR_URI_TYPE uri_type = UMS_DM_PVR_URI_TYPE_INVALID;
    uint32_t uri_instance = 0;

    /* Currently Usage information is added only for recorded Content streaming URLs. */
    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                 "UMS_DM_PLANNER_PLUGIN_ReadPropUsageInfo",
                 "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
                 client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        /* Get the URL type by the given URI instance */
        UmsDmPlannerPluginGetURIDetailByInst(
                obj_handle,
                instance,
                &uri_type,
                &uri_instance);

        memset(prop_value_buffer, 0 , buffer_length);

        switch (uri_type)
        {
#if defined (ENABLE_CONTENT_STREAMING ) || defined(ENABLE_SYNC_AND_GO)
            case UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING:
            case UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER:
                snprintf(
                    (char *)prop_value_buffer,
                    buffer_length,
                    RES_CONTENT_STREAMING_USAGE_INFO);
                 ret_status = UMS_CDS_CB_STATUS_OK;
                break;
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */

            default:
                ret_status = UMS_CDS_CB_STATUS_SKIP;
                break;
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_ReadPropUsageInfo",
                           "Invalid Input Param"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
#else
    ret_status = UMS_CDS_CB_STATUS_SKIP;
#endif /* ENABLE_CONTENT_STREAMING || ENABLE_SYNC_AND_GO */

    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "resExt"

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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadResExtCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO
    SYSTEM_STATUS   ums_status = UMS_CDS_STATUS_FAILED;
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    SYSTEMUTIL_XML_Document_t xml_doc = NULL;
    UBYTE res_id[MAX_RES_ID_SIZE];
    ULONG transcode_id = 0u;
    enum UMS_TFM_TransformTaskState transform_task_state = UMS_TFM_ST_UNDEF;
    uint32_t *cont_ids = NULL;
    uint32_t pvr_cont_id = 0u;
    UMS_String object_id = NULL;
    DOMString resExt_str = NULL;
    PLANNER_RES_EXT_DATA res_ext_data = {0};
    UBYTE loc_id[ITEM_TYPE_LOC_ID_LENGTH] = {0};
    uint32_t item_type = 0u;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadResExtCB",
                         "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
                         client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        /* formatting res id url */
        (void)FormatResID(instance, obj_handle, MAX_RES_ID_SIZE, res_id);

        /* get transcode id which represents this instance */
        if(OK == UMS_TFM_DM_GetTranscodeID(obj_handle->session_handle, obj_handle->program_id, instance, &transcode_id))
        {
            /* get transcode state */
            if(OK == UMS_TFM_DM_GetTranscodeState(obj_handle->session_handle, obj_handle->program_id, instance, &transform_task_state))
            {
                /* get container ID's */
                cont_ids = UMS_DM_CDS_GetContainerIds();

                /* access only PVR container id */
                pvr_cont_id = cont_ids[PVR_CONT_ID_INDEX];

                /* Get PVR item type */
                item_type = UMS_DM_PLANNER_GetPVRItemType();

                /* convert item type to string */
                snprintf((char *)loc_id, ITEM_TYPE_LOC_ID_LENGTH, "%u", (unsigned int)obj_handle->program_id);

                if(UMS_CDS_INVALID_CONTAINER_ID != pvr_cont_id)
                {
                    ums_status = UMS_CDS_CreateCdsObjId(pvr_cont_id,
                                                        NULL,
                                                        item_type,
                                                        (const UMS_String)loc_id,
                                                        &(object_id));
                    if(UMS_CDS_STATUS_OK == ums_status)
                    {
                        res_ext_data.res_id = res_id; /* assigning the pointer only */
                        res_ext_data.object_id = object_id; /* assigning the pointer only */
                        res_ext_data.transcode_id = transcode_id;
                        res_ext_data.transform_task_state = transform_task_state;

                        /* create resExt xml element */
                        if(OK == CreateResExtXML(&res_ext_data,
                                                &xml_doc))
                        {
                            /* escape the xml document */
                            resExt_str = SYSTEMUTIL_XML_NodetoString((SYSTEMUTIL_XML_Node_t)xml_doc, g_ums_dm_xml_ctx_handle);
                            strncpy((char *)prop_value_buffer, (char *)resExt_str, buffer_length);
                            SYSTEMUTIL_XML_Document_free(xml_doc);
                            ret_status = UMS_CDS_CB_STATUS_OK;
                        }
                    }
                    else
                    {
                        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                                             "UMS_DM_PLANNER_PLUGIN_ReadResExtCB",
                                             "UMS_CDS_CreateCdsObjId Failed: ums_status = 0x%x",
                                             ums_status));
                    }
                    UMS_CDS_FreeCdsObjId(object_id);
                }
            }
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                          "UMS_DM_PLANNER_PLUGIN_ReadResExtCB",
                           "Invalid Input Param"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
#endif /* ENABLE_SYNC_AND_GO */
    return (ret_status);
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "X_transformInfo"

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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadProfileNameCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO
    PCDB_QUERY_DATA query_data = {0};
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property = NULL;
    UMS_DM_TRANSCODER_CONFIG *transcoder_config = NULL;
    UMS_DM_TRANSCODER_PROFILE *profiles = NULL;
    XULONG profile_id = 0u;
    ULONG num_profiles = 0u;
    USHORT profile_indx = 0u;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadProfileNameCB",
                         "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
                         client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        /* reset property  value buffer */
        memset((void *)prop_value_buffer, 0u, buffer_length);

        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;

        /* prepare input arg */
        query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID;; /* need to change the names later */
        query_data.ref_type.program_id = obj_handle->program_id;
        query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
        query_data.data.index = instance;
        query_data.prop_num = (XULONG)property->db_prob_id;

        /* querying property value from PCDB */
        if(XSTATUS_OK == PCDB_GetPropLongEx(obj_handle->session_handle,
                                            &query_data,
                                            (XULONG *)&profile_id))
        {
            /* Get Transcoder config */
            transcoder_config = UMS_DM_GetTranscoderConfig();
            if(NULL != transcoder_config)
            {
                /* number of profiles configured for transcoder */
                num_profiles = transcoder_config->num_profiles;

                /* configured profiles */
                profiles = transcoder_config->profiles;

                /* loop through all configured profiles */
                for(profile_indx = 0u; profile_indx < num_profiles; profile_indx++)
                {
                    if(profile_id == profiles[profile_indx].profile_id)
                    {
                        /* profile found */
                        strncpy((char *)prop_value_buffer, (char *)(profiles[profile_indx].profile_name),buffer_length);
                        break;
                    }
                }

                ret_status = UMS_CDS_CB_STATUS_OK;

                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                 "UMS_DM_PLANNER_PLUGIN_ReadProfileNameCB",
                                 "profile ID = %u, prop_value_buffer %s",
                                 profile_id, (char *)prop_value_buffer));
            }
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadProfileNameCB",
                        "PCDB_GetPropLongEx Failed "));
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadProfileNameCB",
                    "Invalid parameter"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
#endif /* ENABLE_SYNC_AND_GO */
    return (ret_status);
}


/*******************************************************************************
 *  UMS Callback registered to read the value of property "vx:X_transformInfo@transformPercentage"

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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTfmPercentageCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    xuint64_t percent = u64zero;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadTfmPercentageCB",
                         "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
                         client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
       ret_status = UMS_CDS_CB_STATUS_OK;

       /* reset property  value buffer */
       memset((void *)prop_value_buffer, 0u, buffer_length);

       if (UMS_TFM_DM_GetTranscodePercentage(obj_handle->session_handle,
                                             obj_handle->program_id,
                                             (USHORT)instance,
                                             &percent) == OK)
            {
            UMS_FMT_FormatXuint64(percent, prop_value_buffer);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadTfmPercentageCB",
                              "Percentage = %s ", prop_value_buffer));
       }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadTfmPercentageCB",
                    "Invalid parameter"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
#endif /* ENABLE_SYNC_AND_GO */
    return (ret_status);
}


/*******************************************************************************
 *  UMS Callback registered to read the value of property "vx:X_transformInfo@listPosition"
            "vx:X_transformInfo@errorReason", "vx:X_transformInfo@listPosition"
            "vx:X_transformInfo@contentStatus"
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadLongExCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO
    PCDB_QUERY_DATA query_data = {0};
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY  *property = NULL;
    XULONG prop_value = 0u;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadLongExCB",
                         "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
                         client_prop_id, instance, object, prop_value_buffer, buffer_length));

    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        property = (UMS_DM_PLANNER_PLUGIN_CDS_PROPERTY_TABLE_ENTRY *)client_prop_id;
        memset(prop_value_buffer, 0 ,buffer_length);

        /* prepare input arg */
        query_data.content_ref_type = E_PCDB_CONTENT_REF_TYPE_PROGRAM_ID; /* need to change the names later */
        query_data.ref_type.program_id = obj_handle->program_id;
        query_data.pcdb_query_type = E_PCDB_QUERY_DATA_TYPE_INDEX;
        /* instance itself is the index in to pcdb */
        query_data.data.index = instance;

        /* property to be queried from pcdb */
        query_data.prop_num = (XULONG *)property->db_prob_id;

        /* even if property query failed we say success to UMS */
        ret_status = UMS_CDS_CB_STATUS_OK;

        /* querying property value from PCDB */
        if(XSTATUS_OK == PCDB_GetPropLongEx(obj_handle->session_handle,
                                            &query_data,
                                            (XULONG *)&prop_value))
        {
            UMS_FMT_FormatUint32((uint32_t)prop_value, prop_value_buffer);

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                             "UMS_DM_PLANNER_PLUGIN_ReadLongExCB",
                             "property_value = %u, prop_value_buffer %s",
                             prop_value, (char *)prop_value_buffer));
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadCharCB",
                        "PCDB_GetPropChar Failed "));
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadCharCB",
                    "Invalid parameter"));

        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
#endif /* ENABLE_SYNC_AND_GO */
    return (ret_status);
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "vx:X_transformInfo@transformTaskID"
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskIDCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    uint32_t transcode_id=0;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskIDCB",
                         "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
                         client_prop_id, instance, object, prop_value_buffer, buffer_length));
    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        if(OK == UMS_TFM_DM_GetTranscodeID(obj_handle->session_handle, obj_handle->program_id, instance, &transcode_id))
        {
            if (OK == UMS_TFM_DM_CreateTransformID(transcode_id,(BYTE*)prop_value_buffer))
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                   "UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskIDCB",
                                   "Task ID: %s",prop_value_buffer));
            }
            else
            {
               UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                           "UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskIDCB",
                           "Invalid transform ID"));
            }
        }
        else
        {
           UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                       "UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskIDCB",
                       "UMS_TFM_DM_GetTranscodeID Failed "));
        }
    }
    else
    {
       UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                   "UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskIDCB",
                   "Invalid parameter"));

       ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
#endif /* ENABLE_SYNC_AND_GO */
    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "vx:X_transformInfo@transformState"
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskStateCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{

    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    enum UMS_TFM_TransformTaskState tfm_state=UMS_TFM_ST_UNDEF;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskIDCB",
                         "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
                         client_prop_id, instance, object, prop_value_buffer, buffer_length));
    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);
        if( OK == UMS_TFM_DM_GetTranscodeState(obj_handle->session_handle,
                                             obj_handle->program_id,
                                             instance,
                                             &tfm_state))
        {
            if(OK == UMS_DM_MapTfmTaskStateToString(tfm_state,prop_value_buffer,buffer_length))
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskStateCB",
                        "Invalid task state"));
            }
            else
            {
               UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                           "UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskStateCB",
                           "Invalid task state"));
            }

        }
    }
    else
    {
       UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                   "UMS_DM_PLANNER_PLUGIN_ReadTranscodeTaskStateCB",
                   "Invalid parameter"));

       ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
#endif /* ENABLE_SYNC_AND_GO */
    return ret_status;
}

/*******************************************************************************
 *  UMS Callback registered to read the value of property "vx:X_transformInfo@progressMsg"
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
SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTransProgressMsgCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadTransProgressMsgCB",
                         "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
                         client_prop_id, instance, object, prop_value_buffer, buffer_length));
    if((client_prop_id != NULL)
        && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
        && ((IsValidObjectHandle(obj_handle)) == true)
        && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
        && (buffer_length != 0))
    {
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        if(OK == UMS_DM_PrepareProgressMsg(obj_handle->session_handle,
                                           obj_handle->program_id,
                                           instance,
                                           (char *)prop_value_buffer,
                                           buffer_length))
        {

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_ReadTransProgressMsgCB",
                    "Progress Msg: %s",prop_value_buffer));
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                        "UMS_DM_PLANNER_PLUGIN_ReadTransProgressMsgCB",
                        "Invalid session state"));
        }
    }
    else
    {
       UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                   "UMS_DM_PLANNER_PLUGIN_ReadTransProgressMsgCB",
                   "Invalid parameter"));

       ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }

#endif /* ENABLE_SYNC_AND_GO */
    return ret_status;
}

SYSTEM_STATUS UMS_DM_PLANNER_PLUGIN_ReadTransBookingStatusCB(void *client_prop_id,
                                             uint32_t instance,
                                             UMS_CDS_OBJECT_HANDLE object,
                                             void *priv,
                                             uint8_t *prop_value_buffer,
                                             uint32_t buffer_length)
{
    SYSTEM_STATUS   ret_status = UMS_CDS_CB_STATUS_FAILED;
#ifdef ENABLE_SYNC_AND_GO
    UMS_DM_PLANNER_PLUGIN_OBJECT *obj_handle  = (UMS_DM_PLANNER_PLUGIN_OBJECT *)object;
    PCDB_TRANSCODE_BOOKING_STATUS booking_status = PCDB_TRANSCODE_BOOKING_STATUS_ILLEGAL;

    UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                         "UMS_DM_PLANNER_PLUGIN_ReadTransBookingStatusCB",
                         "client_prop_id = 0X%x, instance = %u,object:%ld, prop_value_buffer:0X%x, buffer_length:%ld",
                         client_prop_id, instance, object, prop_value_buffer, buffer_length));
    if((client_prop_id != NULL)
            && (object != UMS_CDS_NULL_OBJECT_HANDLE) && (obj_handle != NULL)
            && ((IsValidObjectHandle(obj_handle)) == true)
            && (priv == &g_planner_plugin_master) && (prop_value_buffer != NULL)
            && (buffer_length != 0))
    {
        ret_status = UMS_CDS_CB_STATUS_OK;
        memset(prop_value_buffer, 0 , buffer_length);

        if(OK == UMS_DM_GetTranscodeBookingStatus(obj_handle->session_handle,
                                         obj_handle->program_id,
                                         instance,
                                         &booking_status))
        {
            sprintf((char *)prop_value_buffer, "%u",(unsigned int )booking_status);
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                       "UMS_DM_PLANNER_PLUGIN_ReadTransBookingStatusCB",
                       "vx:X_transformInfo@bookingStatus: %d",booking_status));
        }
        else
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                       "UMS_DM_PLANNER_PLUGIN_ReadTransBookingStatusCB",
                       "Invalid booking Status"));
        }
    }
    else
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_WARNING, INS_FILE_LINE,
                   "UMS_DM_PLANNER_PLUGIN_ReadTransBookingStatusCB",
                   "Invalid parameter"));
        ret_status = UMS_CDS_CB_STATUS_INVALID_PARAM;
    }
#endif /* ENABLE_SYNC_AND_GO */
    return ret_status;
}
#ifdef ENABLE_SYNC_AND_GO
/*******************************************************************************
 *  function generates Profile name
 *  param [in] profile_id - ID of trnascoder profile .

 *  Returns #NULL profile name if valid else profile name
 *
 ******************************************************************************/

static const char *GetTranscodingProfileName(ULONG profile_id)
{
    UMS_DM_TRANSCODER_CONFIG *transcoder_config;
    int i = 0;
    char *profile_name = NULL;

    transcoder_config = UMS_DM_GetTranscoderConfig();
    for (i=0;i<transcoder_config->num_profiles;i++)
    {
        if (transcoder_config->profiles[i].profile_id == profile_id)
        {
            profile_name = (char *)transcoder_config->profiles[i].profile_name;
            break;
        }
    }

    return profile_name;
}

/*******************************************************************************
 *  function name: AddResExtTfmInfoInputElementToXML
 *  brief   : Creates an element with two attributes and adds it to parent element
 *  param [in] parent_node - parent node.
 *  param [in] res_id - resource id of the transcode object.
 *  param [in] object_id - object id of an transcode item.

 *  Returns #OK - If successful
 *  Returns #NOT_OK - If failed
 *
 ******************************************************************************/
static STATUS AddResExtTfmInfoInputElementToXML(SYSTEMUTIL_XML_Node_t parent_node,
                                                UBYTE *res_id,
                                                UBYTE *object_id)
{
    STATUS status = NOT_OK;
    SYSTEMUTIL_XML_Element_t tfmInputElement = NULL;

    if(SYSTEMUTIL_STATUS_OK != UMS_DM_AppendNewChildElement(
                                                (SYSTEMUTIL_XML_Node_t)parent_node,
                                                (const DOMString)PROP_RES_EXT_TRANFORM_INFO_INPUT_STR,
                                                &tfmInputElement))
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AddResExtTfmInfoInputElementToXML",
                           "UMS_DM_AppendNewChildElement failed !"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute(
                                                    tfmInputElement,
                                                    (const DOMString)PROP_ATTR_OBJECT_ID_STR,
                                                    (const DOMString)object_id))
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AddResExtTfmInfoInputElementToXML",
                           "SYSTEMUTIL_XML_Element_setAttribute failed !"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute(
                                                    tfmInputElement,
                                                    (const DOMString)PROP_ATTR_RES_ID_STR,
                                                    (const DOMString)res_id))
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AddResExtTfmInfoInputElementToXML",
                           "SYSTEMUTIL_XML_Element_setAttribute failed !"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute(
                                                    tfmInputElement,
                                                    (const DOMString)PROP_ATTR_COMPONENT_IDS_STR,
                                                    (const DOMString)" "))
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AddResExtTfmInfoInputElementToXML",
                           "SYSTEMUTIL_XML_Element_setAttribute failed !"));
    }
    else
    {
        /* upnp:input created and added to parent node */
        status = OK;
    }

    /* free the element, frees the attributes and siblings */
    if(OK != status)
    {
        SYSTEMUTIL_XML_Element_free(tfmInputElement);
    }

    return (status);
}

/*******************************************************************************
 *  function name: AddElementAndAttrToXML
 *  brief       : appends a child element with with value and an attributes
 *  param [in] parent_node - parent node.
 *  param [in] ele_name - child element name.
 *  param [in] ele_value - child element value
 *  param [in] attr_name - attribute name.
 *  param [in] attr_value - attribute value.

 *  Returns #OK - If successful
 *  Returns #NOT_OK - If failed
 *
 ******************************************************************************/
static STATUS AddElementAndAttrToXML(SYSTEMUTIL_XML_Node_t parent_node,
                                                const DOMString ele_name,
                                                const DOMString ele_value,
                                                const DOMString attr_name,
                                                const DOMString attr_value,
                                                SYSTEMUTIL_XML_Element_t *newElement)
{
    STATUS status = NOT_OK;
    SYSTEMUTIL_XML_Element_t l_newElement = NULL;

    if(SYSTEMUTIL_STATUS_OK != UMS_DM_AppendChildElementAndTextNode(
                                                            parent_node,
                                                            ele_name,
                                                            ele_value,
                                                            &l_newElement))
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AddElementAndAttrToXML",
                           "UMS_DM_AppendNewChildElement failed !"));
    }
    else if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Element_setAttribute(
                                                                l_newElement,
                                                                attr_name,
                                                                attr_value))
    {

        SYSTEMUTIL_XML_Element_free(l_newElement);

        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "AddElementAndAttrToXML",
                           "SYSTEMUTIL_XML_Element_setAttribute failed !"));
    }
    else
    {
        *newElement = l_newElement;
        status = OK;
    }

    return(status);
}

/*******************************************************************************
 *  function name: CreateResExtXML
 *  brief       : creating a composite xml object "resExt"
 *  param [in] res_ext_data - res ext details
 *  param [in] xml_doc - xml document node.

 *  Returns #OK - If successful
 *  Returns #NOT_OK - If failed
 *
 ******************************************************************************/
static STATUS CreateResExtXML(PLANNER_RES_EXT_DATA *res_ext_data,
                                    SYSTEMUTIL_XML_Document_t *xml_doc)
{
    STATUS status = NOT_OK;
    SYSTEMUTIL_XML_Document_t res_ext_xml_doc = NULL;
    SYSTEMUTIL_XML_Element_t newElement = NULL;
    SYSTEMUTIL_XML_Element_t resExtTfmInfoElement = NULL;
    UBYTE transform_task_id[TFM_MAX_TRANSFORM_ID_LEN];
    UBYTE tfm_task_state[TFM_MAX_TRANSFORM_STATE_LEN];

    /* format tfm task state value to string */
    UMS_DM_MapTfmTaskStateToString((unsigned int)res_ext_data->transform_task_state,
                                    (UBYTE *)tfm_task_state,
                                    TFM_MAX_TRANSFORM_STATE_LEN);

    /* create a transform id */
    if(OK == UMS_TFM_DM_CreateTransformID(res_ext_data->transcode_id, (char *)transform_task_id))
    {
        /* create document */
        if(SYSTEMUTIL_STATUS_OK != SYSTEMUTIL_XML_Document_createDocument(&res_ext_xml_doc,
                                                                        g_ums_dm_xml_ctx_handle))
        {
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CreateResExtXML",
                               "SYSTEMUTIL_XML_Document_createDocument failed !"));
        }
        /* upnp:transformInfo element */
        else if(SYSTEMUTIL_STATUS_OK != UMS_DM_AppendNewChildElement(
                                                    (SYSTEMUTIL_XML_Node_t)res_ext_xml_doc,
                                                    (const DOMString)PROP_RES_EXT_TRANFORM_INFO_STR,
                                                    &resExtTfmInfoElement))
        {
            SYSTEMUTIL_XML_Document_free(res_ext_xml_doc);
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CreateResExtXML",
                               "UMS_DM_AppendNewChildElement failed !"));
        }
        /* upnp:input element with attributes */
        else if(OK != AddResExtTfmInfoInputElementToXML((SYSTEMUTIL_XML_Node_t)resExtTfmInfoElement,
                                                            res_ext_data->res_id,
                                                            res_ext_data->object_id))
        {
            SYSTEMUTIL_XML_Document_free(res_ext_xml_doc);
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CreateResExtXML",
                               "Adding upnp:resExt::transformInfo::input failed !"));

        }
        /* upnp:transformName element with attributes */
        else if(OK != AddElementAndAttrToXML((SYSTEMUTIL_XML_Node_t)resExtTfmInfoElement,
                                            (const DOMString)PROP_RES_EXT_TRANFORM_INFO_TRANFORM_NAME_STR,
                                            (const DOMString)UMS_TFM_DM_TRANSFORM_NAME,
                                            (const DOMString)PROP_ATTR_FRIENDLY_NAME_STR,
                                            (const DOMString)UMS_TFM_DM_TRANSFORM_FRIENDLY_NAME,
                                            &newElement))
        {
            SYSTEMUTIL_XML_Document_free(res_ext_xml_doc);
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CreateResExtXML",
                               "Adding upnp:resExt::transformInfo::transformName failed !"));

        }
        /* upnp:transformTaskID element with attributes */
        else if(OK != AddElementAndAttrToXML((SYSTEMUTIL_XML_Node_t)resExtTfmInfoElement,
                                            (const DOMString)PROP_RES_EXT_TRANFORM_INFO_TRANFORM_TASK_ID_STR,
                                            (const DOMString)transform_task_id,
                                            (const DOMString)PROP_ATTR_TRANFORM_TASK_STATE_STR,
                                            (const DOMString)tfm_task_state,
                                            &newElement))
        {
            SYSTEMUTIL_XML_Document_free(res_ext_xml_doc);
            UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE, "CreateResExtXML",
                               "Adding upnp:resExt::transformInfo::transformTaskID failed !"));
        }
        else
        {
            /* successfully created the resExt element */
            status = OK;
            *xml_doc = res_ext_xml_doc;
        }
    }

    return (status);
}

/*******************************************************************************
 *  function check whether property is a transcode item property
 *  param [in] property - property value.
 *  Returns #true/false
 *
 ******************************************************************************/
static bool IsTransformProperty(ULONG property)
{
    bool is_tfm_prop = false;

    switch(property)
    {
        case PROP_INDEX_RES_EXT:
        case PROP_INDEX_RES_EXT_ID:
        case PROP_INDEX_TRANSCODING_PROFILES:
        case PROP_INDEX_TRANSFORM_INFO:
        case PROP_INDEX_TRANSFORM_INFO_TFM_PERCENTAGE:
        case PROP_INDEX_TRANSFORM_INFO_LIST_POSITION:
        case PROP_INDEX_TRANSFORM_INFO_CONTENT_STATUS:
        case PROP_INDEX_TRANSFORM_INFO_TASK_ID:
        case PROP_INDEX_TRANSFORM_INFO_TASK_STATE:
        case PROP_INDEX_TRANSFORM_INFO_PROGRESS_MSG:
        case PROP_INDEX_TRANSFORM_INFO_BOOKING_STATUS:
            is_tfm_prop = true;
        break;

        default:
            /* not a transform property */
        break;
    }

    return (is_tfm_prop);
}

/*******************************************************************************
 *  UmsDmPlannerPluginParseSyncAndGoUri
 *  Description: To parse a given URI. This function scans the given URI
 *               and if it matches the format of Recorded Content streaming uri,
 *               then it extracts the details from the uri.

 *  param[in] uri - the uri to be parsed.
 *  param[out] extract - the extracts from the given uri.
 *
 *  Returns #OK, NOT_OK
 ******************************************************************************/
static STATUS UmsDmPlannerPluginParseSyncAndGoUri(UBYTE *uri,
                                                  UMS_DM_URI_EXTRACT *extract)
{
    STATUS  status = NOT_OK;
    char temp_buffer[UMS_DM_TRANSCODING_URI_PARSER_BUFFER_LENGTH] = {0};
    char *temp_ptr = NULL;
    char *uri_parser = NULL;
    int i = 0;
    UMS_DM_TRANSCODER_CONFIG *transcoder_config = NULL;

    transcoder_config = UMS_DM_GetTranscoderConfig();

    if (uri != NULL)
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "UmsDmPlannerPluginParseSyncAndGoUri",
                            "%s",
                            uri));

        /* http://ip_addr:port<Read from cofig>/uri_prefix<Read from cofig>/PVR:foldername<maps to prog_id>:profile<profilenameString>.ts */
        uri_parser  = (char *)uri;
        do
        {
            if (UPNP_MGR_GetIPv4AddressAsString(temp_buffer) != OK)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseSyncAndGoUri",
                                "Getting IP Address Failed"));
                break;
            }

            /* 1. Sync And Go URL Scheme verification */
            temp_ptr = strstr((char *)uri_parser, UMS_DM_CONTENT_TRANSFER_URL_SCHEME);

            if (temp_ptr != uri_parser)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseSyncAndGoUri",
                                "URL Scheme Mismatch"));
                break;
            }
            uri_parser += strlen (UMS_DM_CONTENT_TRANSFER_URL_SCHEME);

            /* 2. IP Address verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseSyncAndGoUri",
                                "IP ADDRESS Mismatch"));
                break;
            }

            uri_parser += strlen (temp_buffer);

            /* 3. IP Address:Port No delimiter Verification */
            if (*uri_parser != ':')
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseSyncAndGoUri",
                                "IP ADDRESS: Port delimiter Mismatch"));
                break;
            }
            uri_parser += 1;

            sprintf (temp_buffer, "%lu/", transcoder_config->content_transfer.port_no);
            /* 4. Sync and GO Port No Verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseSyncAndGoUri",
                                "Port No. Mismatch"));
                break;
            }
            uri_parser += strlen (temp_buffer);

            /* 5. Sync and GO URI Prefix Verification */
            temp_ptr = strstr((char *)uri_parser, (char *)transcoder_config->content_transfer.uri_prefix);
            if (temp_ptr != uri_parser)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseSyncAndGoUri",
                                "Transcode URI Prefix Mismatch"));
                break;
            }
            uri_parser += strlen ((char *)transcoder_config->content_transfer.uri_prefix);

            sprintf (temp_buffer, "/pvr:");
            /* 6. PVR Verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseSyncAndGoUri",
                                "/PVR: Missing or Misplaced"));
                break;
            }
            uri_parser += strlen (temp_buffer);

            if (extract == NULL)
            {
                status = OK;
                break;
            }

            /* 7. Folder Name extraction */

            temp_ptr = strstr((char *)uri_parser, ":");
            /* Extract folder name and ID */
            if ((temp_ptr == NULL) || ((((ULONG)temp_ptr) - ((ULONG)uri_parser)) >= UMS_DM_TRANSCODING_URI_PARSER_BUFFER_LENGTH))
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseSyncAndGoUri",
                                "Unknown Program Name"));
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

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "UmsDmPlannerPluginParseSyncAndGoUri",
                            "Program id %u",
                            extract->extract.content_transfer.program_id));

            uri_parser = temp_ptr + 1;

            /* 8. Profile name extraction */
            temp_ptr = strstr((char *)uri_parser, ".ts");

            /* Extract folder name and ID */
            if ((temp_ptr == NULL) || ((((ULONG)temp_ptr) - ((ULONG)uri_parser)) >= UMS_DM_TRANSCODER_PROFILE_NAME_MAX_LENGTH))
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseSyncAndGoUri",
                                "Unknown Profile Name"));
                break;
            }
            for (i=0;i<transcoder_config->num_profiles;i++)
            {
                if (strncmp(uri_parser,
                            (char *)transcoder_config->profiles[i].profile_name,
                            transcoder_config->profiles[i].profile_name_len) == 0)
                {
                    break;
                }
            }

            if (i>=transcoder_config->num_profiles)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseSyncAndGoUri",
                                "Unknown Profile Name"));
                break;
            }

            extract->uri_type       = UMS_DM_PVR_URI_TYPE_CONTENT_TRANSFER;
            extract->container_type = UMS_DM_CONTAINER_TYPE_PVR;

            status = OK;
        }while (0);
    }
    return status;
}
#endif /* ENABLE_SYNC_AND_GO */

#ifdef ENABLE_CONTENT_STREAMING
/*******************************************************************************
 *  UmsDmPlannerPluginParseContentStreamingUri
 *  is to parse a given URI.
 *  This function scans the given URI and if it matches the format of
 *  Recorded Content streaming uri, then it extracts the
 *  details from the uri.
 *  param[in] uri - the uri to be parsed.
 *  param[out] extract - the extracts from the given uri.
 *
 *  Returns #OK, NOT_OK
 ******************************************************************************/
static STATUS UmsDmPlannerPluginParseContentStreamingUri(UBYTE *uri,
                                        UMS_DM_URI_EXTRACT *extract)
{
    STATUS  status = NOT_OK;
    char temp_buffer[UMS_DM_TRANSCODING_URI_PARSER_BUFFER_LENGTH] = {0};
    char *temp_ptr;
    char *uri_parser;
    int i;
    UMS_DM_TRANSCODER_CONFIG *transcoder_config;

    transcoder_config = UMS_DM_GetTranscoderConfig();

    if (uri != NULL)
    {
        UMS_DM_PVR_DEBUG((CORE_SEVERITY_ENTRY, INS_FILE_LINE,
                            "UmsDmPlannerPluginParseContentStreamingUri",
                            "%s",
                            uri));

        /* http://ip_addr:port<Read from cofig>/uri_prefix<Read from cofig>/PVR:foldername<maps to prog_id>:profile<profilenameString>.ts */
        uri_parser  = (char *)uri;
        do
        {
            if (UPNP_MGR_GetIPv4AddressAsString(temp_buffer) != OK)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_CRITICAL, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "Getting IP Address Failed"));
                break;
            }

            /* 1. URL Scheme verification */
            temp_ptr = strstr((char *)uri_parser, UMS_DM_CONTENT_STREAMING_URL_SCHEME);

            if (temp_ptr != uri_parser)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "URL Scheme Mismatch"));
                break;
            }
            uri_parser += strlen (UMS_DM_CONTENT_STREAMING_URL_SCHEME);

            /* 2. IP Address verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "IP ADDRESS Mismatch"));
                break;
            }

            uri_parser += strlen (temp_buffer);

            /* 3. IP Address:Port No delimiter Verification */
            if (*uri_parser != ':')
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "IP ADDRESS: Port delimiter Mismatch"));
                break;
            }
            uri_parser += 1;

            sprintf (temp_buffer, "%lu/", transcoder_config->content_streaming.port_no);
            /* 4. Port No Verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "Port No. Mismatch"));
                break;
            }
            uri_parser += strlen (temp_buffer);

            /* 5. URI Prefix Verification */
            temp_ptr = strstr((char *)uri_parser, (char *)transcoder_config->content_streaming.uri_prefix);
            if (temp_ptr != uri_parser)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "Transcode URI Prefix Mismatch"));
                break;
            }
            uri_parser += strlen ((char *)transcoder_config->content_streaming.uri_prefix);

            sprintf (temp_buffer, "/pvr:");
            /* 6. PVR Verification */
            temp_ptr = strstr((char *)uri_parser, temp_buffer);

            if (temp_ptr != uri_parser)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "/PVR: Missing or Misplaced"));
                break;
            }

            uri_parser += strlen (temp_buffer);


            if (extract == NULL)
            {
                status = OK;
                break;
            }

            /* 7. Folder Name extraction */

            temp_ptr = strstr((char *)uri_parser, ":");
            /* Extract folder name and ID */
            if ((temp_ptr == NULL) || ((((ULONG)temp_ptr) - ((ULONG)uri_parser)) >= UMS_DM_TRANSCODING_URI_PARSER_BUFFER_LENGTH))
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "Unknown Program Name"));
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

            UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                            "UmsDmPlannerPluginParseContentStreamingUri",
                            "Program id %u",
                            extract->extract.content_streaming.program_id));

            uri_parser = temp_ptr + 1;

            /* 8. Profile name extraction */
            temp_ptr = strstr((char *)uri_parser, ".ts");

            /* Extract folder name and ID */
            if ((temp_ptr == NULL) || ((((ULONG)temp_ptr) - ((ULONG)uri_parser)) >= UMS_DM_TRANSCODER_PROFILE_NAME_MAX_LENGTH))
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "Unknown Profile Name"));
                break;
            }

            /* Convert Profile name to Profile ID */
            for (i=0;i<transcoder_config->num_profiles;i++)
            {
                if (strncmp(uri_parser,
                            (char *)transcoder_config->profiles[i].profile_name,
                            transcoder_config->profiles[i].profile_name_len) == 0)
                {
                    extract->extract.content_streaming.profile_id = transcoder_config->profiles[i].profile_id;
                    break;
                }
            }

            if (i>=transcoder_config->num_profiles)
            {
                UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                                "UmsDmPlannerPluginParseContentStreamingUri",
                                "Unknown Profile Name"));
                break;
            }

            extract->uri_type       = UMS_DM_PVR_URI_TYPE_CONTENT_STREAMING;
            extract->container_type = UMS_DM_CONTAINER_TYPE_PVR;

            status = OK;
        }while (0);
    }

    return status;
}
#endif /* ENABLE_CONTENT_STREAMING */

/*******************************************************************************
 *  UMS_DM_PLANNER_PLUGIN_ParseUri
 *  is to parse a given URI.
 *  This function scans the given URI and if it matches the format of any
 *  pvr container related uri, then it parses the uri and extracts
 *  the details in the given uri
 *  param[in] uri - the uri to be parsed.
 *  param[out] extract - the extracts from the given uri.
 *
 *  Returns #OK, NOT_OK
 ******************************************************************************/
STATUS UMS_DM_PLANNER_PLUGIN_ParseUri(UBYTE *uri,
                                        UMS_DM_URI_EXTRACT *extract)
{
    STATUS  status = NOT_OK;
    int i = 0;

    /* List of URI Parsers */
    UMS_DM_PARSE_URI    uri_parsers[] =
    {
#ifdef ENABLE_CONTENT_STREAMING
        UmsDmPlannerPluginParseContentStreamingUri, /* Recorded Content Streaming URI Parser */
#endif /* ENABLE_CONTENT_STREAMING */
#ifdef ENABLE_SYNC_AND_GO
        UmsDmPlannerPluginParseSyncAndGoUri,
#endif
        NULL
    };

    /* Try till one of the parser successfully completes parsing of the given uri. */
    while ((uri_parsers[i] != NULL) && (status != OK))
    {
        status = uri_parsers[i](uri, extract);
        i++;
    }

    return status;
}

/*******************************************************************************
 *  UMS_DM_PLANNER_PLUGIN_FeatureChangeNotifyCB
 *  is to handle change in feature state.
 *  This function handles change in features' state
 *  takes action based on the feature
 *  param[in] feature - feature in which the state is changed.
 *  param[in] enabled - change of state.
 *
 *  Returns #OK, NOT_OK
 ******************************************************************************/
STATUS UMS_DM_PLANNER_PLUGIN_FeatureChangeNotifyCB(ULONG feature,
                                                    BOOLEAN enabled)
{
    STATUS status = NOT_OK;

#ifdef ENABLE_CONTENT_STREAMING

    uint32_t pvr_container_id;
    /*
     * Update UMS CDS as container update,
     * so that UMS shall retry to reflect the list of URIs
     * based on current feature state
     */
    UMS_DM_PVR_DEBUG((CORE_SEVERITY_NONE, INS_FILE_LINE,
                    "UMS_DM_PLANNER_PLUGIN_FeatureChangeNotifyCB",
                    "Feature %u, State %u",
                    feature,
                    enabled));


    if (feature == UMS_DM_FEATURE_CONTENT_STREAMING)
    {
        if (UMS_DM_PLANNER_PLUGIN_GetContainerID(&pvr_container_id) == OK)
        {
        	/* Sending Container Update will make UMS to retrieve the update. */
        	/* ULive01755443: [CONTENT STREAMING] Container searches needs to consistent during feature enabling/ Disabling */
            (void)UMS_CDS_ContainerUpdate(pvr_container_id);
            status = OK;
        }
    }
#endif /* ENABLE_CONTENT_STREAMING */

    return status;
}

#ifdef PLANNER_TEST_USED
void PrintParamBag(PCDB_PARAMETER_BAG_PARAMETER *sch_param_bag,
                          UBYTE num_of_parambag)
{
    UBYTE i;
    for (i=0; i<num_of_parambag; i++)
    {
        printf("\n PCDB Param Type for [%d] = %u\n",i, sch_param_bag[i].type);
        printf("\n PCDB moperator for [%d] = %u\n",i, sch_param_bag[i].mOperator);
        printf("\n PCDB loperator for [%d] = %u\n",i, sch_param_bag[i].lOperator);
    }
}
#endif

