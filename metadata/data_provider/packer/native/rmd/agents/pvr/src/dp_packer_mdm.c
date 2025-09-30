/*******************************************************************************
 *  Copyright (c) CISCO Limited
 *
 *  P R O P R I E T A R Y    &    C O N F I D E N T I A L
 *
 *  The copyright of this code and related documentation together with
 *  any other associated intellectual property rights are vested in
 *  CISCO Limited and may not be used except in accordance with the terms
 *  of the license that you have entered into with NDS Limited.
 *  Use of this material without an express license from NDS Limited
 *  shall be an infringement of copyright and any other intellectual
 *  property rights that may be incorporated with this material.
 ********************************************************************************
 *
 *  Project Name         : Rich Metadata
 *  Task/Module Name     : Rich Metadata
 *  File Name            : dp_packer_mdm.c
 *  Author               :
 *  Originated           :
 *
 *  Description          : DP source file for PCDB rich metadata module
 *
 *******************************************************************************/
/* Std includes */
#include "type.h"

#ifdef FEATURE_RICH_METADATA
#include <string.h>
#include <stdlib.h>
#include <stdbool.h>
#include <nds/xstd.h>
#include <semaphore.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* Middleware specific headers */
#include "apitype.h"
#include "api_cmm.h"
#include "content_util.h"
#include "locator.h"
#include "system_common.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemtime.h"
#include "applog.h"

#include "dp_api.h"
#include "db_client_api.h"
#include "dp_internal.h"
#include "dp_db_planner.h"
#include "pvrqueryutil.h"
#include "pkr_task.h"
#include "dp_event.h"
#include "dp_mdm.h"
#include "pvr_internal.h"
#include "pvr_db.h"
#include "pvrquery.h"
#include "dp_mdm_internal.h"
#include "apiinit.h"
#include "appevent.h"


#if (defined _DEBUG  || defined WIN32)
    #define EPGE_DBG(params) EPGE_METADATA_DBG(params)
#else
    #define EPGE_DBG(params)
#endif


/* Max supported properties */
#define MAX_METADATA_FILTER_PROPS  (128)

#define MOVE_READ_POSITION(current_pos, item_size)\
{\
current_pos = ((*current_pos) == 0) ? (current_pos +1) : (current_pos + item_size);\
}

static void HandlePerformRequest(_in_ const void *payload);

static void SetExtendedMetadataPropValues(DP_RMD_METADATA_PROPERTIES mdm_prop_id,
                                            DBP_CONTENT_REQUEST *content_request,
                                            DP_METADATA_EXTENDED_INT *data,
                                            ULONG *record_size,
                                            DBP_CONTENT_RES_PROP_VALUE *ppvr_result_prop,
                                            void *data_buffer);

static void ExtractCreditsInfoFromBuffer(_in_ UBYTE * credit_ptr, _out_ DP_METADATA_EXTENDED_INT * data);

static SYSTEM_STATUS MetadataExtendedRetrieve(_in_ DP_RMD_REQUEST_INFO_NODE *request_node,
                                            _in_ DP_RMD_RESULT_INFO_NODE *result_node,
                                            _in_ ULONG num_of_elements,
                                            _in_ ULONG start_index,
                                            _out_ ULONG *num_of_rows_available);

#if (defined _DEBUG  || defined WIN32)
static void printExtendedMetadata(DP_METADATA_EXTENDED_INT *data);
#endif

static void HandleDestroyRequest(_in_ const void *payload);

void MDM_PKR_Handler(
                _in_ uint32_t       event,
                _in_ const void *   payload,
                _in_ uint32_t       payload_length)
{
    EPGE_ENTRY_DBG(("MDM_PKR_Handler"));
    EPGE_DBG(("MDM_PKR_Handler : event[%u]", event));

    if ((payload != NULL) && payload_length)
    {
        switch(event)
        {
            case DP_EVENT_MDM_START:
                HandlePerformRequest(payload);
                break;
            case DP_EVENT_MDM_DESTROY:
                HandleDestroyRequest(payload);
                break;
            default:
                break;
        }
    }

    EPGE_EXIT_DBG(("MDM_PKR_Handler"));
}

static void HandlePerformRequest(_in_ const void *payload)
{
    DP_PKR_PAYLOAD *pl                      = (DP_PKR_PAYLOAD *)payload;
    DP_RMD_REQUEST_INFO_NODE *request_node  = (DP_RMD_REQUEST_INFO_NODE *)pl->request_param;
    DP_RMD_RESULT_INFO_NODE *result_node    = (DP_RMD_RESULT_INFO_NODE *)pl->response_param;
    SYSTEM_STATUS status                    = DP_API_STATUS_NOT_OK;

    /* In Perform request query will be executed and cached */
    if (request_node && result_node)
    {
        status = MetadataExtendedRetrieve(request_node,
                                              result_node,
                                              1 /* num_of_elements */,
                                              0 /* start_index */,
                                              &result_node->num_of_rows);

        request_node->config_params.config_details.request_params.res_callback(
            request_node, result_node,
            (status == DP_API_STATUS_OK) && (result_node->num_of_rows) ? DP_RMD_STATUS_OK : DP_RMD_STATUS_NOT_OK);
    }
}

static void HandleDestroyRequest(_in_ const void *payload)
{
    DP_PKR_PAYLOAD *pl                      = (DP_PKR_PAYLOAD *)payload;
    DP_RMD_REQUEST_INFO_NODE *request_node  = (DP_RMD_REQUEST_INFO_NODE *)pl->request_param;
    AP_PL_METADATA_EVENT    md_event = {0};

    EPGE_DBG(("HandleDestroyRequest called in PVR"));
    /* In Perform request query will be executed and cached */
    if (request_node)
    {
        md_event.event                              = MDM_EV_DESTROYED;
        md_event.data.pl_md_resp.response_handle    = 0U;
        md_event.data.pl_md_resp.error_response     = NULL;
        md_event.data.pl_md_resp.request_handle     = request_node->request_handle;
        md_event.data.pl_md_resp.user_tag           = request_node->response_handle;

        EPGE_DBG(("Message posted to PVR-->APP task to destroy request_handle:0x%X", request_node->request_handle));

        APISendSelfEvent(AP_EV_MISC_RICH_METADATA_EVENT,
                          &md_event,
                          sizeof(AP_PL_METADATA_EVENT));
    }
}


static SYSTEM_STATUS MetadataExtendedRetrieve(_in_ DP_RMD_REQUEST_INFO_NODE *request_node,
                                            _in_ DP_RMD_RESULT_INFO_NODE *result_node,
                                            _in_ ULONG num_of_elements,
                                            _in_ ULONG start_index,
                                            _out_ ULONG *num_of_rows_available)
{
    SYSTEM_STATUS sstatus               = DP_API_STATUS_NOT_OK;
    SERVICE_REF serv_ref                = {0};
    STATUS status                       = ERROR;
    ULONG record_size                   = 0;
    const xuint64_t multiplier          = DP_RMD_KB_IN_BYTES;
    DBP_CONTENT_REQUEST content_request = {{0,}};
    DBP_CONTENT_RESULT  content_result  = {0};
    DP_METADATA_EXTENDED_INT *data      = (DP_METADATA_EXTENDED_INT *)result_node->data;
    DBP_CONTENT_PROPERTY ppvr_property[1] = {{0}};
    DBP_CONTENT_RES_PROP_VALUE ppvr_result_prop[MAX_METADATA_FILTER_PROPS] = {{0}};
    EMD_PLANNER_PROP pvr_prop_id[MAX_METADATA_FILTER_PROPS] = {0};
    DP_RMD_METADATA_PROPERTIES mdm_prop_id = DP_RMD_METADATA_UNDEF;
    DP_RMD_METADATA_INFO_NODE *metadata = request_node->config_params.config_details.request_params.metadata_node;
    UBYTE                       *data_buffer = NULL;
    UBYTE                       *credit_buffer = NULL;
    UBYTE                       *media_buffer = NULL;
    ULONG                       property_index = 0,
                                    arr_index = 0,
                                    metadata_cnt = 0;

    EPGE_DBG(("MetadataExtendedRetrieve"));
    /* Initialize the request properties */
    content_request.content_req_prop.prop_id_list = (ULONG *)&pvr_prop_id[0];

    /* Initialize the filter properties */
    ppvr_property[0].pvr_property_id                = EMD_PLANNER_PROP_PROGRAMID;
    ppvr_property[0].property_value.integer_value   = request_node->agent_req_info.pvr_req_params.program_id;
    content_request.filter_content.num_of_properties= 1;
    content_request.filter_content.content_property = &ppvr_property[0];

    content_request.num_of_req_results  = num_of_elements;
    /* Assign output memory in result prop */
    for(arr_index = 0; arr_index < DP_RMD_MAX_METADATA_ARRAY_INDEX; arr_index++)
    {
        property_index = 0U;
        while (property_index != DP_RMD_BITS_IN_UINT)
        {
            if (((metadata->metadata_property_list[arr_index]) & (1 << property_index)))
            {
                if(arr_index < DP_RMD_MRDVR_ARRAY_INDEX_OFFSET)
                {
                    mdm_prop_id = (DP_RMD_METADATA_PROPERTIES)((arr_index * DP_RMD_BITS_IN_UINT) + property_index);
                }
                else
                {
                    mdm_prop_id = (DP_RMD_METADATA_PROPERTIES)((((arr_index - DP_RMD_MRDVR_ARRAY_INDEX_OFFSET)
                                        * DP_RMD_BITS_IN_UINT) + property_index) + DP_RMD_MRDVR_OFFSET);
                }

                if(mdm_prop_id == DP_RMD_METADATA_CREDITLIST)
                {
                    data_buffer = (UBYTE *)DP_Malloc(DP_RMD_CREDIT_BUFFER_MAX_LEN);
                    credit_buffer = data_buffer;
                }
                if(mdm_prop_id == DP_RMD_METADATA_MEDIA_INFO_LIST)
                {
                    data_buffer = (UBYTE *)DP_Malloc(DP_RMD_MEDIA_BUFFER_MAX_LEN);
                    media_buffer= data_buffer;
                }
                EPGE_DBG(("MetadataExtendedRetrieve mdm_prop_id[%d]", mdm_prop_id));

                /* Initialize the result properties */
                SetExtendedMetadataPropValues(mdm_prop_id, &content_request, data, &record_size, &ppvr_result_prop[0],data_buffer);

                metadata_cnt++;
                if (metadata_cnt == metadata->num_of_metadata_properties)
                {
                    arr_index = DP_RMD_MAX_METADATA_ARRAY_INDEX; /* Quit outter loop */
                    break;
                }
            }
            property_index++;
        }
    }

    content_result.content_res_props = &ppvr_result_prop[0];

    /* Find the Program ID by providing Locator and Start time */
    sstatus = DBP_GetContent(&content_request, &content_result);

    *num_of_rows_available = content_result.num_of_results_filled;

    /********************************************************/
    /* Create the CHANNEL IDENTFIER for given Source & Data */
    /********************************************************/
    serv_ref.service_id = data->dvb_event_ref.service_id;
    serv_ref.transport_stream_id = data->dvb_event_ref.transport_stream_id;
    serv_ref.original_network_id = data->dvb_event_ref.original_network_id;

    status = CU_CreateContentIdentifier(
                                CU_CONTENT_SOURCE_LOCAL,
                                CU_CONTENT_TYPE_SERVICE,
                                (void *)&serv_ref,
                                data->base_content_data.channel_identifier,
                                DP_RMD_MAX_IDENTIFIER_LENGTH);

    /* Copy the Contnet Identifier which will be used while retrieval */
    if (NULL != data->base_content_data.content_identifier)
    {
        strncpy_s(
                (char *)request_node->agent_req_info.pvr_req_params.content_identifier,
                sizeof(request_node->agent_req_info.pvr_req_params.content_identifier),
                (const char *)data->base_content_data.content_identifier,
                DP_RMD_MAX_IDENTIFIER_LENGTH);
    }

    data->base_content_data.event_id        = data->dvb_event_ref.event_id;
    data->program_id                        = request_node->agent_req_info.pvr_req_params.program_id;
    data->base_content_data.content_type    = DP_RMD_CONTENT_TYPE_INSTANCE;
    data->base_content_data.content_source  = DP_RMD_CONTENT_SOURCE_TYPE_PVR;
    data->content_instance.deliverytype     = DP_RMD_CONTENT_DELIVERY_TYPE_DVB;

    /* Convert the 32-bit value to a 64-bit value with higher word value as 0*/
    data->extended_content_data.record_size = u32_to_xuint64_t(0U , record_size);

    /* Convert Kilobytes into bytes */
    data->extended_content_data.record_size = xuint64_t_mult(&data->extended_content_data.record_size, &multiplier);

    /* Check for Disk Quota */
    if (data->extended_content_data.disk_quota_name[0] == XQUOTA_ID_USER)
    {
        strncpy((char *)&data->extended_content_data.disk_quota_name, "User", DP_RMD_MAX_DISK_QUOTA_NAME);
    }
    else if (data->extended_content_data.disk_quota_name[0] == XQUOTA_ID_NETWORK)
    {
        strncpy((char *)&data->extended_content_data.disk_quota_name, "Network", DP_RMD_MAX_DISK_QUOTA_NAME);
    }
    else
    {
        EPGE_DBG(("Invalid DISK_QUOTA_ID: 0x%X", data->extended_content_data.disk_quota_name[0]));
    }

    if (0 != data->base_content_data.series_id)
    {
        data->base_content_data.group_type = DP_RMD_CONTENT_GROUP_SERIES;
    }

    if (!(data->content_drm_flags.is_ippv) &&
        !(data->content_drm_flags.is_oppv))
    {
        data->content_drm_flags.is_drmFree = true;
    }

    /*Extract data from credit_buffer and populate data to the struct DP_RMD_CREDIT*/
    if(NULL != credit_buffer)
    {
        ExtractCreditsInfoFromBuffer(credit_buffer, data);
        DP_Free(credit_buffer);
        credit_buffer = NULL;
    }
    if(NULL != media_buffer)
    {
        ExtractMediaInfoFromBuffer(media_buffer, &(data->credit_media_list));
        DP_Free(media_buffer);
        media_buffer = NULL;
    }

    /*
     * Video format is retreived from stream definition and mapped to ICD148
     * standard which will be converted to client standard ie., Native layer
     */
    data->base_content_data.video_format =
        (data->base_content_data.video_format == XSTREAM_DEFINITION_TYPE_UNDEF) ? DP_RMD_CONTENT_VIDEO_FORMAT_UNDEF :
        (data->base_content_data.video_format == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_4K) ? DP_RMD_CONTENT_VIDEO_FORMAT_UHD_4K :
        (data->base_content_data.video_format == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10) ? DP_RMD_CONTENT_VIDEO_FORMAT_UHD_HDR10 :
        (data->base_content_data.video_format == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HDR10_PLUS) ? DP_RMD_CONTENT_VIDEO_FORMAT_UHD_HDR10_PLUS :
        (data->base_content_data.video_format == XSTREAM_DEFINITION_TYPE_VIDEO_UHD_HLG) ? DP_RMD_CONTENT_VIDEO_FORMAT_UHD_HLG :
        (data->base_content_data.video_format == XSTREAM_DEFINITION_TYPE_VIDEO_3D) ? DP_RMD_CONTENT_VIDEO_FORMAT_3D :
        (data->base_content_data.video_format == XSTREAM_DEFINITION_TYPE_VIDEO_HD) ? DP_RMD_CONTENT_VIDEO_FORMAT_HD :
                                                          DP_RMD_CONTENT_VIDEO_FORMAT_SD;

    /*
     * Since MDM request from diff sources format is common and PCDB is responcible to
     * fill in MDM format. This may be changed when OD is integrated
     */
     if(!(data->content_genre.genre))
    {
        data->content_genre.genre = (data->base_content_data.user_nibbles[0] >> 4) & 0x0000000F;
        data->content_genre.sub_genre = data->base_content_data.user_nibbles[0] & 0x0000000F;
    }

#if (defined _DEBUG  || defined WIN32)
    printExtendedMetadata(data);
#endif

    EPGE_DBG(("MetadataExtendedRetrieve STATUS[%u] SSTATUS[%u]", status, sstatus));
    return sstatus;
}

/* PDL is unsupported */
static void SetExtendedMetadataPropValues(DP_RMD_METADATA_PROPERTIES mdm_prop_id,
                                            DBP_CONTENT_REQUEST *content_request,
                                            DP_METADATA_EXTENDED_INT *data,
                                            ULONG *record_size,
                                            DBP_CONTENT_RES_PROP_VALUE *ppvr_result_prop,
                                            void *data_buffer)
{
    EMD_PLANNER_PROP *prop_id_list = (EMD_PLANNER_PROP *)content_request->content_req_prop.prop_id_list;
    ULONG *offset = &content_request->content_req_prop.num_props;

    EPGE_DBG(("SetExtendedMetadataPropValues"));

    switch (mdm_prop_id)
    {
        case DP_RMD_METADATA_BASE_CONTENT_DATA:
        {
            /* Retrieve Channel Indentifier & Event ID from PCDB */
            prop_id_list[*offset] = EMD_PLANNER_PROP_EVENT_REF;
            DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                &data->dvb_event_ref,
                sizeof(data->dvb_event_ref),
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_SERIES_ID;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->base_content_data.series_id,
                *offset);

            data->base_content_data.title = (UBYTE *)
                    DP_Malloc(sizeof(UBYTE) * DP_RMD_MAX_EVENT_NAME_LENGTH + 1);
            if (NULL != data->base_content_data.title)
            {
                prop_id_list[*offset] = EMD_PLANNER_PROP_TITLE;
                DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
                    data->base_content_data.title,
                    DP_RMD_MAX_EVENT_NAME_LENGTH,
                    *offset);
            }

            prop_id_list[*offset] = EMD_PLANNER_PROP_GENRE;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->base_content_data.user_nibbles[0],
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_PARENTAL_RATING;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->base_content_data.parental_rating_info.parental_rating,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_EVENT_RESOLUTION_TYPE;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->base_content_data.video_format,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_EVENT_START_TIME;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->base_content_data.broadcast_date_time,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_EXPIRATION_TIME;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->base_content_data.end_availability,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_DURATION;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->base_content_data.duration,
                *offset);

            data->base_content_data.production_location = (UBYTE *)
                    DP_Malloc(sizeof(UBYTE) * DP_RMD_COUNTRY_RELEASE_LEN + 1);
            if (NULL != data->base_content_data.production_location)
            {
                prop_id_list[*offset] = EMD_PLANNER_PROP_COUNTRYOFPRODUCTION;
                DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
                    data->base_content_data.production_location,
                    DP_RMD_COUNTRY_RELEASE_LEN,
                    *offset);
            }

            prop_id_list[*offset] = EMD_PLANNER_PROP_AUDIO_TYPE;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->base_content_data.audio_type,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_ASPECT_RATIO;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->base_content_data.aspect_ratio,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_SEASON_NUMBER;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->base_content_data.season_number,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_EPISODE_NUMBER;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->base_content_data.episode_number,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_YEAROFRELEASE;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->base_content_data.production_year,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_STAR_RATING;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->base_content_data.star_rating,
                *offset);
        }
        break;

        case DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY:
        {
            /* xtv folder name is file name */
            prop_id_list[*offset] = EMD_PLANNER_PROP_FILE_NAME;
            DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
                &data->content_instance.uri[0],
                DP_RMD_MAX_EVENT_FILE_NAME,
                *offset);
        }
        break;

        case DP_RMD_METADATA_GENRE_LIST:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_GENRE;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->content_genre.genre,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_SUBGENRE;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->content_genre.sub_genre,
                *offset);
        }
        break;

        case DP_RMD_METADATA_DRM_FLAGS:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_CONTENT_DRM_IS_IPPV;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->content_drm_flags.is_ippv,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_CONTENT_DRM_IS_OPPV;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->content_drm_flags.is_oppv,
                *offset);
        }
        break;

        case DP_RMD_METADATA_PURCHASE_INFO:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_IS_PURCHASE_PACKET_VALID;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->purchase_info.is_purchase_packet_valid,
                *offset);

            data->purchase_info.purchase_packet = (UBYTE *)
                    DP_Malloc(sizeof(UBYTE) * DP_RMD_MW_MAX_PURCHASE_DATA_SIZE + 1);
            if (NULL != data->purchase_info.purchase_packet)
            {
                prop_id_list[*offset] = EMD_PLANNER_PROP_PURCHASE_PACKET;
                DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
                    &data->purchase_info.purchase_packet,
                    DP_RMD_MW_MAX_PURCHASE_DATA_SIZE,
                    *offset);
            }
        }
        break;

        case DP_RMD_METADATA_BOOKING_TYPE:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_BOOKING_TYPE;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->booking_details.booking_type,
                *offset);

            /* YTI : call PVRQUERY_Util_PopulateBookingDetails */
        }
        break;

        case DP_RMD_METADATA_RECORD_STATUS:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_RECORD_BOOKING_STATUS;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->record_details.record_status,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_CONTENT_STATUS;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->record_details.content_status,
                *offset);
        }
        break;

        case DP_RMD_METADATA_RECORD_SIZE:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_PROGRAM_SIZE_KB;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                record_size,
                *offset);
        }
        break;

        case DP_RMD_METADATA_LAST_PLAYBACK_POSITION:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_LAST_PLAYED_POSITION;
            DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.last_played_position,
                sizeof(data->extended_content_data.last_played_position),
                *offset);
        }
        break;

        // Re-Check Endian
        case DP_RMD_METADATA_DISK_QUOTA_NAME:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_DISK_QUOTA_ID;

            /* Get Disk ID and convert to String */
            DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.disk_quota_name[0],
                1,
                *offset);
        }
        break;

        /*
         * - Program ID, DP_RMD_METADATA_OBJECT_ID is filled from input
         */

        case DP_RMD_METADATA_PDL_ASSET_ID:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_XTV_S_ASSET_ID;
            DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.pdl_asset_id[0],
                DP_RMD_XTV_S_ASSET_ID_LEN,
                *offset);
        }
        break;

        case DP_RMD_METADATA_PDL_GROUP_ID:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_GROUP_PROGRAMME_ID;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.pdl_group_id,
                *offset);
        }
        break;

        case DP_RMD_METADATA_CREDITLIST:
        {
            if(NULL != data_buffer)
            {
                prop_id_list[*offset] = EMD_PLANNER_PROP_CREDIT;
                DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                    data_buffer,DP_RMD_CREDIT_BUFFER_MAX_LEN, *offset);
            }
        }
        break;

        case DP_RMD_METADATA_MEDIA_INFO_LIST:
        {
            if(NULL != data_buffer)
            {
                prop_id_list[*offset] = EMD_PLANNER_PROP_MEDIA_INFO;
                DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                data_buffer,DP_RMD_MEDIA_BUFFER_MAX_LEN,*offset);
            }
        }
        break;

        case DP_RMD_METADATA_AUDIO_LANG_LIST:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_AUDIO_LANGUAGE;
            DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                &data->audio_lang,
                sizeof(data->audio_lang),
                *offset);
        }
        break;

        case DP_RMD_METADATA_SUBTITLE_LANG_LIST:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_SUBTITLE_LANGUAGE;
            DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                &data->subtitle_lang,
                sizeof(data->subtitle_lang),
                *offset);
        }
        break;

        case DP_RMD_METADATA_CRITICS_REVIEW_LIST:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_CRITICS_REVIEW;
            DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                &data->critics_review,
                sizeof(data->critics_review),
                *offset);
        }
        break;

        case DP_RMD_METADATA_AWARDS_LIST:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_AWARDS;
            DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                &data->awards_info,
                sizeof(data->awards_info),
                *offset);
        }
        break;

        case DP_RMD_METADATA_MARKETING_MSG:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_MARKETING_MSG;
            DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.marketing_message[0],
                DP_RMD_MARKET_MSG_MAX_LEN,
                *offset);
        }
        break;

        case DP_RMD_METADATA_KEYWORDS_LIST:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_KEYWORDS;
            DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                &data->keywords,
                sizeof(data->keywords),
                *offset);
        }
        break;

        case DP_RMD_METADATA_SYNOPSIS:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_SYNOPSIS;
            DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.short_synopsis[0],
                DP_RMD_MAX_EVENT_SYNOPSIS,
                *offset);
        }
        break;

        case DP_RMD_METADATA_LONG_SYNOPSIS:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_EXTENDED_INFO;
            DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.long_synopsis[0],
                DP_RMD_MAX_LONG_SYNOPSIS,
                *offset);
        }
        break;

        case DP_RMD_METADATA_CHANNEL_NUMBER:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_CHANNEL_NUMBER;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.channel_number,
                *offset);
        }
        break;

        case DP_RMD_METADATA_CHANNEL_NAME:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_CHANNEL_NAME;
            DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.channel_name[0],
                DP_RMD_CHANNEL_NAME,
                *offset);
        }
        break;

        case DP_RMD_METADATA_RECORDED_START_DATE_TIME:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_RECORDING_START_TIME;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.record_start_time,
                *offset);
        }
        break;

        case DP_RMD_METADATA_BOOKING_TIME:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_BOOKING_START_TIME;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.booking_start_time,
                *offset);
        }
        break;

        case DP_RMD_METADATA_DISK_ESTIMATED_SIZE:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_PROGRAM_DOWNLOAD_SIZE_BYTES;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.disk_estimated_size,
                *offset);
        }
        break;

        case DP_RMD_METADATA_RECORDED_DURATION:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_RECORD_DURATION;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.record_duration,
                *offset);
        }
        break;

        case DP_RMD_METADATA_DOWNLOAD_EXCEPTION_CODE:
        case DP_RMD_METADATA_RECORD_EXCEPTION_CODE:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_RECORD_REASON;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.record_reason_code,
                *offset);
        }
        break;

        case DP_RMD_METADATA_CONTENT_STATUS:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_CONTENT_STATUS;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.content_status,
                *offset);
        }
        break;

        case DP_RMD_METADATA_REMINDER_STATUS:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_STRATEGY_REMIND;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.reminder_status,
                *offset);
        }
        break;

        case DP_RMD_METADATA_PLAYING_FLAG:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_PLAYING_FLAG;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.is_playing,
                *offset);
        }
        break;

        case DP_RMD_METADATA_KEEP_FLAG:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_KEEP_FLAG;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.keep_flag,
                *offset);
        }
        break;

        case DP_RMD_METADATA_LOCKED_FLAG:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_EVENT_BLOCKED_FLAG;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.is_blocked,
                *offset);
        }
        break;

        case DP_RMD_METADATA_VIEWED_FLAG:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_IS_VIEWED;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.is_viewed,
                *offset);
        }
        break;

        case DP_RMD_METADATA_DOWNLOAD_STATUS:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_IS_DOWNLOAD_EVENT;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.download_status,
                *offset);
        }
        break;

        case DP_RMD_METADATA_CONTENT_URI:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_CONTENT_URI;
            DBP_UPDATE_CHAR_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.content_uri[0],
                DP_RMD_MAX_CONTENT_SRC_URL_LEN,
                *offset);
        }
        break;

        case DP_RMD_METADATA_IS_FULLY_VIEWED:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_FULLY_VIEWED_FLAG;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.is_fully_viewed,
                *offset);
        }
        break;

        case DP_RMD_METADATA_OPPV_OPCODE:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_OPPV_OPCODE;
            DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.oppv_opcode[0],
                DP_RMD_OPPV_CODE_DATA_MAX_LEN,
                *offset);
        }
        break;

        case DP_RMD_METADATA_SERVICE_TYPE:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_SERVICE_TYPE;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.service_type,
                *offset);
        }
        break;

        case DP_RMD_METADATA_PDL_CONTENT_TYPE:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_IS_HELP_VIDEO;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.is_help_video,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_IS_TRAILER;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.is_trailer,
                *offset);

            prop_id_list[*offset] = EMD_PLANNER_PROP_IS_MARKETING_VIDEO;
            DBP_UPDATE_INT_CONTENT_RES_PROP(ppvr_result_prop,
                &data->extended_content_data.is_marketing_video,
                *offset);
        }
        break;

        case DP_RMD_METADATA_LOCATOR:
        {
            prop_id_list[*offset] = EMD_PLANNER_PROP_EVENT_REF;
            DBP_UPDATE_PRIV_CONTENT_RES_PROP(ppvr_result_prop,
                &data->dvb_event_ref,
                sizeof(data->dvb_event_ref),
                *offset);
        }
        break;

        default:
            EPGE_DBG(("SetExtendedMetadataPropValues Unsupported [%d]", mdm_prop_id));
            break;

    }
}

static void ExtractCreditsInfoFromBuffer(_in_ UBYTE *credit_ptr, _out_ DP_METADATA_EXTENDED_INT *data)
{
    SHORT dataset = 0;

    data->credit_list.num_credits = atoi(credit_ptr);
    credit_ptr += sizeof(USHORT);
    for(dataset = 0; dataset < data->credit_list.num_credits; dataset++)
    {
        data->credit_list.credit[dataset].classification = atoi(credit_ptr);
        credit_ptr += sizeof(DP_RMD_CREDIT_TYPE);

        data->credit_list.credit[dataset].person_title = credit_ptr;
        MOVE_READ_POSITION(credit_ptr, DP_RMD_PERSON_TITLE_MAX_LEN);

        data->credit_list.credit[dataset].person_given_name= credit_ptr;
        MOVE_READ_POSITION(credit_ptr, DP_RMD_PERSON_GIVEN_NAME_MAX_LEN);

        data->credit_list.credit[dataset].person_family_name= credit_ptr;
        MOVE_READ_POSITION(credit_ptr, DP_RMD_PERSON_FAMILY_NAME_MAX_LEN);

        data->credit_list.credit[dataset].organisation= credit_ptr;
        MOVE_READ_POSITION(credit_ptr, DP_RMD_PERSON_ORGANISATION_NAME_MAX_LEN);
    }
}

void ExtractMediaInfoFromBuffer(_in_ UBYTE *media_ptr, _out_ DP_RMD_MEDIA_LIST *credit_media_list)
{
/* Num of medai is hardcoded to one as only one instance of Media_data is being stord/extracted from PVR DB
  * This should be modified further to hanlde multiple instances of media_data.*/

    credit_media_list->num_of_media = 1;
    credit_media_list->media_list[0].media_type= atoi(media_ptr);
    media_ptr += sizeof(DP_RMD_MEDIA_TYPE);
    /* Media_type should be compared against CLIENT_EVENT_MEDIA_TYPE_STORAGE_METADATA defined in client.h file.
    Needs to be modified later.*/
    if(DP_RMD_MEDIA_TYPE_THUMBNAIL == credit_media_list->media_list[0].media_type)
    {
        credit_media_list->media_list[0].uri= media_ptr;
        MOVE_READ_POSITION(media_ptr, DP_RMD_MEDIA_POSTER_URI_MAX_LEN);
    }
}

#if (defined _DEBUG  || defined WIN32)
static void printExtendedMetadata(DP_METADATA_EXTENDED_INT *data)
{
    if( NULL != data  )
    {
        EPGE_DBG(("MetadataExtendedRetrieve Result START -------->"));
        EPGE_DBG(("credit_list 0x%x", data->credit_list));
        EPGE_DBG(("awards_info 0x%x", data->awards_info));
        EPGE_DBG(("critics_review 0x%x", data->critics_review));
        EPGE_DBG(("keywords 0x%x", data->keywords));
        EPGE_DBG(("num_of_lang[%d]", data->audio_lang.num_of_lang));
        {
            ULONG cnt = 0;
            for (; cnt < data->audio_lang.num_of_lang; cnt++)
            {
                EPGE_DBG(("audio_lang_list[%s]", data->audio_lang.audio_lang_list[cnt]));
            }
        }
        EPGE_DBG(("num_of_lang[%d]", data->subtitle_lang.num_of_lang));
        {
            ULONG cnt = 0;
            for (; cnt < data->subtitle_lang.num_of_lang; cnt++)
            {
                EPGE_DBG(("audio_lang_list[%s]", data->subtitle_lang.subtitle_lang_list[cnt]));
            }
        }
        EPGE_DBG(("Evt ref[E: 0x%x, S: 0x%x, T: 0x%x, N: 0x%x]", data->dvb_event_ref.event_id,
            data->dvb_event_ref.service_id, data->dvb_event_ref.transport_stream_id,
            data->dvb_event_ref.original_network_id));
        EPGE_DBG(("content_status[0x%x]", data->extended_content_data.content_status));
        EPGE_DBG(("short_synopsis[%s]", data->extended_content_data.short_synopsis));
        EPGE_DBG(("long_synopsis[%s]", data->extended_content_data.long_synopsis));
        EPGE_DBG(("marketing_message[%s]", data->extended_content_data.marketing_message));
        EPGE_DBG(("content_uri[%s]", data->extended_content_data.content_uri));
        EPGE_DBG(("channel_name[%s]", data->extended_content_data.channel_name));
        EPGE_DBG(("disk_quota_name[%s]", data->extended_content_data.disk_quota_name));
        EPGE_DBG(("oppv_opcode[%s]", data->extended_content_data.oppv_opcode));
        EPGE_DBG(("pdl_asset_id[%s]", data->extended_content_data.pdl_asset_id));
        EPGE_DBG(("pdl_group_id[0x%x]", data->extended_content_data.pdl_group_id));
        EPGE_DBG(("pdl_content_type[0x%x]", data->extended_content_data.pdl_content_type));
        EPGE_DBG(("record_reason_code[0x%x]", data->extended_content_data.record_reason_code));
        EPGE_DBG(("reminder_status[0x%x]", data->extended_content_data.reminder_status));
        EPGE_DBG(("download_status[0x%x]", data->extended_content_data.download_status));
        EPGE_DBG(("service_type[0x%x]", data->extended_content_data.service_type));
        EPGE_DBG(("last_played_position[0x%x]", data->extended_content_data.last_played_position));
        EPGE_DBG(("record_start_time[0x%x]", data->extended_content_data.record_start_time));
        EPGE_DBG(("booking_start_time[0x%x]", data->extended_content_data.booking_start_time));
        EPGE_DBG(("record_duration[0x%x]", data->extended_content_data.record_duration));
        EPGE_DBG(("disk_estimated_size[0x%x]", data->extended_content_data.disk_estimated_size));
        EPGE_DBG(("keep_flag[0x%x]", data->extended_content_data.keep_flag));
        EPGE_DBG(("is_blocked[0x%x]", data->extended_content_data.is_blocked));
        EPGE_DBG(("is_viewed[0x%x]", data->extended_content_data.is_viewed));
        EPGE_DBG(("is_fully_viewed[0x%x]", data->extended_content_data.is_fully_viewed));
        EPGE_DBG(("is_restricted[0x%x]", data->extended_content_data.is_restricted));
        EPGE_DBG(("is_playing[0x%x]", data->extended_content_data.is_playing));
        EPGE_DBG(("is_hep_purchased[0x%x]", data->extended_content_data.is_hep_purchased));
        EPGE_DBG(("channel_number[0x%x]", data->extended_content_data.channel_number));
        EPGE_DBG(("production_location[%s]", data->base_content_data.production_location));
        EPGE_DBG(("title[%s]", data->base_content_data.title));
        EPGE_DBG(("episode_title[%s]", data->base_content_data.episode_title));
        EPGE_DBG(("user_nibbles[0x%x, 0x%x]", data->base_content_data.user_nibbles[0], data->base_content_data.user_nibbles[1]));
        EPGE_DBG(("series_id[0x%x]", data->base_content_data.series_id));
        EPGE_DBG(("audio_type[0x%x]", data->base_content_data.audio_type));
        EPGE_DBG(("aspect_ratio[0x%x]", data->base_content_data.aspect_ratio));
        EPGE_DBG(("video_format[0x%x]", data->base_content_data.video_format));
        EPGE_DBG(("event_id[0x%x]", data->base_content_data.event_id));
        EPGE_DBG(("parental_rating[0x%x]", data->base_content_data.parental_rating_info.parental_rating));
        EPGE_DBG(("duration[0x%x]", data->base_content_data.duration));
        EPGE_DBG(("season_number[0x%x]", data->base_content_data.season_number));
        EPGE_DBG(("episode_number[0x%x]", data->base_content_data.episode_number));
        EPGE_DBG(("num_of_members[0x%x]", data->base_content_data.num_of_members));
        EPGE_DBG(("broadcast_date_time[0x%x]", data->base_content_data.broadcast_date_time));
        EPGE_DBG(("end_availability[0x%x]", data->base_content_data.end_availability));
        EPGE_DBG(("production_year[0x%x]", data->base_content_data.production_year));
        EPGE_DBG(("star_rating[0x%x]", data->base_content_data.star_rating));
        EPGE_DBG(("genre[0x%x]", data->content_genre.genre));
        EPGE_DBG(("sub_genre[0x%x]", data->content_genre.sub_genre));
        EPGE_DBG(("is_ippv[0x%x]", data->content_drm_flags.is_ippv));
        EPGE_DBG(("is_oppv[0x%x]", data->content_drm_flags.is_oppv));
        EPGE_DBG(("is_subscription[0x%x]", data->content_drm_flags.is_subscription));
        EPGE_DBG(("booking_type[0x%x]", data->booking_details.booking_type));
        EPGE_DBG(("base_type[0x%x]", data->booking_details.base_type));
        EPGE_DBG(("booking_source[0x%x]", data->booking_details.booking_source));
        EPGE_DBG(("record_status[0x%x]", data->record_details.record_status));
        EPGE_DBG(("purchase_packet[%s]", data->purchase_info.purchase_packet));
        EPGE_DBG(("is_purchase_packet_valid[0x%x]", data->purchase_info.is_purchase_packet_valid));
        EPGE_DBG(("MetadataExtendedRetrieve Result END -------->"));
    }

}
#endif

#endif /* FEATURE_RICH_METADATA */

