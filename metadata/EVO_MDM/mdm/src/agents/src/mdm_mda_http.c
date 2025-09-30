/*!******************************************************************************
*  Copyright (c) NDS Limited 2012-2013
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
*  Project Name         : MDM
*  Task/Module Name     : HTTP interface to MDA
*  File Name            : mdm_mda_http.c
*  Author               : Pooja S
*  Originated           : 18/02/13
*
*  Description          : This file will have all the internal MDM implementation
*                         for MDA(MetaDataAgent) functionality for
*                         HTTP.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI Includes */
#include <stdio.h>
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemalarm.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "diag_log.h"

/* MDM API Includes */
#include "apitype.h"
#include "apiofs.h"
#include "apievent.h"
#include "apimdm.h"

/* MDM External Includes */
#include "content_util.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_mda_interface.h"
#include "mdm_log.h"
#include "mdm_mda_http.h"
#include "mdm_utils.h"

static MDM_HTTP_ASSET_DOWNLOAD_DATA* f_http_asset_dwld_data = NULL;

static void MDM_MDA_HTTP_Callback(
                                uint32_t    event,
                                void *      payload,
                                uint8_t     payload_size);

static MDM_INT_STATUS MDM_MDA_ConvertHttpEvents(ULONG event, ULONG *mda_event);

static MDM_INT_STATUS MDM_MDA_HTTP_RetriveSessionNode(
                                                    OBJ_TAG                         object_tag,
                                                    MDM_HTTP_ASSET_DOWNLOAD_DATA**   asset_node);

static MDM_MDA_SOURCE_STATUS_CALLBACK f_http_callbk;

static MDM_INT_STATUS MDM_MDA_HTTP_DeleteAllChunksFromList(MDM_ASSET_CHUNK_DATA **chunk_data);
static MDM_INT_STATUS MDM_MDA_HTTP_CopyAllChunksIntoGivenBuffer(MDM_ASSET_CHUNK_DATA **chunk_data,
                                                                uint8_t  *content_buffer,
                                                                uint32_t buffer_length);
static MDM_INT_STATUS MDM_MDA_HTTP_GetProperty(
                                    uint32_t client_src_handle,
                                    uint32_t *value);
static void MDM_MDA_HTTP_RetrieveChunkNodeFromList(
                        MDM_ASSET_CHUNK_DATA **chunk_list,
                        uint8_t *chunk_data,
                        MDM_ASSET_CHUNK_DATA **retrieved_node);

static MDM_INT_STATUS MDM_MDA_HTTP_GetPropertyResponseCode(
                                    uint32_t client_src_handle,
                                    uint32_t *value);
static MDM_INT_STATUS MDM_MDA_HTTP_GetPropertyContentLength(
                                    uint32_t client_src_handle,
                                    uint32_t *value);
static MDM_INT_STATUS MDM_MDA_HTTP_RetrieveHeaderObjects(
                                    uint32_t client_src_handle,
                                    void *data);


/*****************************************************************************
 *  Function Name : MDM_MDA_ConvertHttpEvents
 *****************************************************************************/
 /*!
 *  \brief          This function OFS events to MDM events.Abstracting OFS calls to
 *                    other modules of MDM..
 *
 *  \param[in]      events  - ofs related events
 *  \param[out]     mdm_events  - mdm related events
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_ConvertHttpEvents(ULONG event, ULONG *mda_event)
{

    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_ConvertHttpEvents");
    MDM_LOG_FN_ENTRY();

    switch(event)
    {
        case EV_OFS_OBJECT_ACQUIRED:
        {
           *mda_event = MDM_INT_EV_FILE_DOWNLOAD_SUCCESS;
        }
        break;

        case EV_OFS_OBJECT_NOT_ACQUIRED:
        {

            *mda_event = MDM_INT_EV_FILE_DOWNLOAD_FAILED;
        }
        break;
        case EV_OFS_COMM_LINK_STATUS:
        {
            *mda_event = MDM_INT_EV_ETHERNET_STATUS;
        }
        break;

        case EV_OFS_OBJ_HEADER_ACQUIRED:
        {
            *mda_event = MDM_INT_EV_HTTP_HEADER_ACQUIRED;
        }
        break;

        case EV_OFS_OBJ_RESPONSE_RECEIVED:
        {
            *mda_event = MDM_INT_EV_CHUNK_RESPONSE;
        }
        break;

        case  EV_OFS_CHUNK_ACQUIRED:
        {
            *mda_event = MDM_INT_EV_CHUNK_ACQUIRED;
        }
        break;

        case  EV_OFS_REQUEST_ACK_NO_REPLY:
        {
            *mda_event = MDM_INT_EV_HTTP_RESPONSE_RECVD_WITH_OUT_PAYLOAD;
        }
        break;
        case EV_OFS_RTNPATH_CONFIG_STATUS:
        {
            *mda_event = MDM_INT_EV_RTNPATH_CONFIG_STATUS;
        }
        break;

        default:
        {
            MDM_LOG_WARN(("Unknown event", event));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
        break;
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_RetriveSessionNode
 *****************************************************************************/
 /*!
 *  \brief          Retrieves the session node corresponding the appropriate object_tag;
 *
 *  \param[in]      object_tag      - Object tag
 *  \param[out]     asset_node      - Asset info node corresponding to the tag
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_HTTP_RetriveSessionNode(
                                                    OBJ_TAG                         object_tag,
                                                    MDM_HTTP_ASSET_DOWNLOAD_DATA**   asset_node)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_HTTP_ASSET_DOWNLOAD_DATA* http_asset_dwld_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_RetriveSessionNode");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("Tag: 0x%X Asset Node: 0x%X",object_tag,asset_node));

    http_asset_dwld_data = f_http_asset_dwld_data;

    while(NULL != http_asset_dwld_data)
    {
        if(http_asset_dwld_data->object_tag == object_tag)
        {
            *asset_node = http_asset_dwld_data;

            MDM_LOG_INFO1(("Session handle 0x%X dwld_callbk 0x%X",
                    http_asset_dwld_data->cm_session_handle, http_asset_dwld_data->http_asset_download_callbk));
            mdm_status = MDM_INT_STATUS_OK;
            break;
        }
        http_asset_dwld_data = http_asset_dwld_data->next;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_Callback
 *****************************************************************************/
 /*!
 *  \brief          Handles the callback from HTTP
 *
 *  \param[in]     event            - event
 *  \param[in]     payload          - Payload for the event
 *  \param[in]     payload_size     - Payload size
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static void MDM_MDA_HTTP_Callback(
                                uint32_t    event,
                                void *      payload,
                                uint8_t     payload_size)
{
    MDM_INT_STATUS                      mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_HTTP_ASSET_DOWNLOAD_DATA*       asset_node;
    MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO pl_dwld_complete;
    PL_OFS_OBJECT_ACQUIRED *            pl_obj_acq;
    MDM_PL_ASSET_DOWNLOAD_FAILURE_INFO  pl_dwld_failure_info;
    PL_OFS_OBJECT_NOT_ACQUIRED*         pl_obj_not_acq;
    PL_OFS_REQUEST_ACK_NO_REPLY*        pl_obj_ack_no_reply;
    MDM_INT_SOURCE_STATUS               source_status = MDM_INT_SOURCE_STATUS_START;
    PL_OFS_COMM_LINK_STATUS*            ethernet_status;
    MDM_PL_CHUNK_ACQUIRED               pl_dl_chunk;
    PL_OFS_CHUNK_ACQUIRED*              pl_chunk_acq;
    PL_OFS_OBJ_RESPONSE_RECEIVED*       pl_chunk_resp_acq;
    MDM_PL_CHUNK_RESPONSE               pl_chunk_response;
    MDM_PL_HTTP_HEADER_ACQUIRED         pl_dl_header;
    PL_OFS_OBJ_HEADER_ACQUIRED*         pl_header_acq;
    PL_OFS_RTNPATH_CONFIG_STATUS*       pl_rtnpath_config_status;
    ULONG                               mda_event = 0U;
    uint32_t                            mdm_event;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_Callback");
    MDM_LOG_FN_ENTRY();

    /* To avoid PCLINT warning */
    payload_size = payload_size;

    mdm_status = MDM_MDA_ConvertHttpEvents(event,&mda_event);
    mdm_event = MDM_GET_EVENT(mda_event);

    MDM_LOG_INFO1(("HTTP event 0x%X MDM event 0x%X event:0x%x", event, mda_event,mdm_event));

    if((NULL != payload) && (MDM_INT_STATUS_OK == mdm_status))
    {
        switch(mdm_event)
        {

            /* Handle Oject Acquired Event */
            case MDM_INT_EV_FILE_DOWNLOAD_SUCCESS:
            {
                pl_obj_acq = (PL_OFS_OBJECT_ACQUIRED *)payload;

                pl_dwld_complete.size             = pl_obj_acq->object_size;
                pl_dwld_complete.data_ptr         = pl_obj_acq->obj_ptr;

                MDM_LOG_INFO1(("Payload: handle 0x%X Size 0x%X data_ptr 0x%X",
                    pl_obj_acq->object_tag, pl_obj_acq->object_size,pl_obj_acq->obj_ptr));

                mdm_status = MDM_MDA_HTTP_RetriveSessionNode(
                                                            pl_obj_acq->object_tag,
                                                            &asset_node);

                if(MDM_INT_STATUS_OK == mdm_status)
                {
                    if(false == asset_node->chunk_acquired)
                    {
                        MDM_LOG_INFO1(("Initiated callback for MDM_INT_EV_FILE_DOWNLOAD_SUCCESS "
                        "with cm_session_handle 0x%X", asset_node->cm_session_handle));

                        asset_node->http_asset_download_callbk(
                                asset_node->cm_session_handle,
                                pl_obj_acq->object_tag,
                                MDM_INT_EV_FILE_DOWNLOAD_SUCCESS,
                                (void *)&pl_dwld_complete,
                                sizeof(MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO),
                                API_MDM_RETRIEVAL_SOURCE_HTTP);
                    }
                    else
                    {
                        MDM_LOG_INFO1(("Ignore download status event"));
                    }
                }
                else
                {
                    MDM_LOG_ERROR(("Retrieving session Info failed. Status: 0x%X", mdm_status));
                }
            }
            break;

            case MDM_INT_EV_FILE_DOWNLOAD_FAILED:
            {

                pl_obj_not_acq = (PL_OFS_OBJECT_NOT_ACQUIRED *)payload;

                pl_dwld_failure_info.handle  = pl_obj_not_acq->object_tag;

                mdm_status = MDM_MDA_HTTP_RetriveSessionNode(
                                                            pl_dwld_failure_info.handle,
                                                            &asset_node);

                if((MDM_INT_STATUS_OK == mdm_status) && (asset_node->is_same_event_received == false))
                {
                    MDM_LOG_INFO1(("Initiated callback for MDM_INT_EV_FILE_DOWNLOAD_FAILED with cm_session_handle 0x%X error status %d",
                    asset_node->cm_session_handle,pl_dwld_failure_info.download_error_status));

                    /*for some reason OFS object is not acquired ( may be because of HTTP download failure due to NW issues or may be OFS internal issues)
                        then the allocated memory from f_mdm_mem_pool shall be freed. Otherwise this will result in to mdm_pool memory exhaustion */
                    if (asset_node->unaligned_buffer != NULL)
                    {
                        MDM_LOG_INFO1(("Asset download failed. Freeing the memory allocated during HTTP retrieve-header"));
                        MDM_CTRL_FreeMemory( asset_node->unaligned_buffer);
                        asset_node->unaligned_buffer = NULL;
                    }
                    pl_dwld_failure_info.download_error_status = pl_obj_not_acq->status;
                    asset_node->http_asset_download_callbk(
                            asset_node->cm_session_handle,
                            pl_dwld_failure_info.handle,
                            MDM_INT_EV_FILE_DOWNLOAD_FAILED,
                            (void *)&pl_dwld_failure_info,
                            sizeof(MDM_PL_ASSET_DOWNLOAD_FAILURE_INFO),
                            API_MDM_RETRIEVAL_SOURCE_HTTP);

                    asset_node->is_same_event_received = true;
                }
                else
                {
                    MDM_LOG_ERROR(("Retrieving session Info failed. Status: 0x%X, is_same_event_received %d", mdm_status, asset_node->is_same_event_received));
                }
            }
            break;

            case MDM_INT_EV_ETHERNET_STATUS:
            {
               ethernet_status = (PL_OFS_COMM_LINK_STATUS*)payload;

                if(MODEM_NOT_CONNECTED == ethernet_status->conx_state)
                {
                    source_status = MDM_INT_SOURCE_STATUS_INACTIVE;
                }
                else
                {
                    source_status = MDM_INT_SOURCE_STATUS_ACTIVE;
                }
                MDM_LOG_INFO1(("Initiated callback for Source status with status 0x%X",
                    source_status));

                if(NULL!= f_http_callbk)
                {
                    f_http_callbk(
                                  API_MDM_RETRIEVAL_SOURCE_HTTP,
                                  source_status);
                }
            }
            break;

            case MDM_INT_EV_RTNPATH_CONFIG_STATUS:
            {
                pl_rtnpath_config_status = (PL_OFS_RTNPATH_CONFIG_STATUS*)payload;

                if(RTNPATH_NOT_CONFIGURED == pl_rtnpath_config_status->rtnpath_status)
                {
                    source_status = MDM_INT_SOURCE_STATUS_INACTIVE;
                }
                else
                {
                    source_status = MDM_INT_SOURCE_STATUS_ACTIVE;
                }
                MDM_LOG_INFO1(("Initiated callback for MDM_INT_EV_RTNPATH_CONFIG_STATUS with status 0x%X",
                    source_status));

                if(NULL!= f_http_callbk)
                {
                    f_http_callbk(
                                  API_MDM_RETRIEVAL_SOURCE_HTTP,
                                  source_status);
                }
            }
            break;

            case MDM_INT_EV_HTTP_HEADER_ACQUIRED:
            {
                pl_header_acq = (PL_OFS_OBJ_HEADER_ACQUIRED *)payload;

                mdm_status = MDM_MDA_HTTP_RetriveSessionNode(
                                                         pl_header_acq->object_tag,
                                                         &asset_node);
                if (MDM_INT_STATUS_OK == mdm_status)
                {
                    MDM_LOG_INFO1(("asset_node_buffer:0x%X session_hndl:%x",
                                    asset_node, asset_node->cm_session_handle));

                    pl_dl_header.session_handle = asset_node->cm_session_handle;
                    pl_dl_header.client_src_handle = asset_node->object_tag;
                    pl_dl_header.header_size = pl_header_acq->header_size;
                    pl_dl_header.header_ptr = pl_header_acq->header_ptr;

                    MDM_LOG_INFO1((" Initiated callback for MDM_INT_EV_HTTP_HEADER_ACQUIRED"
                                   " with cm_session_handle 0x%X",asset_node->cm_session_handle));

                    mdm_event = MDM_INT_EV_HTTP_HEADER_ACQUIRED;
                    MDM_SET_SRC_TYPE(mdm_event,(uint32_t)API_MDM_RETRIEVAL_SOURCE_HTTP);

                    MDM_LOG_INFO1(("header event 0x%X session_handle 0x%X",
                                    MDM_GET_EVENT(mda_event),asset_node->cm_session_handle));

                    asset_node->http_asset_download_callbk(
                                            asset_node->cm_session_handle,
                                            pl_header_acq->object_tag,
                                            mdm_event,
                                            (void *)&pl_dl_header,
                                            sizeof(MDM_PL_HTTP_HEADER_ACQUIRED),
                                            API_MDM_RETRIEVAL_SOURCE_HTTP);
                }
                else
                {
                    MDM_LOG_ERROR(("Retrieving session Info failed. Status: 0x%X", mdm_status));
                }
            }
            break;
            case MDM_INT_EV_CHUNK_ACQUIRED:
            {
                pl_chunk_acq = (PL_OFS_CHUNK_ACQUIRED *)payload;

                mdm_status = MDM_MDA_HTTP_RetriveSessionNode(
                                                            pl_chunk_acq->object_tag,
                                                            &asset_node);
                if(MDM_INT_STATUS_OK == mdm_status)
                {
                    MDM_LOG_INFO1(("asset_node_buffer:0x%X session_hndl:%x",
                                asset_node, asset_node->cm_session_handle));

                    asset_node->chunk_acquired = true;

                    pl_dl_chunk.session_handle = asset_node->cm_session_handle;
                    pl_dl_chunk.client_src_handle = asset_node->object_tag;
                    pl_dl_chunk.chunk_start_address = pl_chunk_acq->chunk_start_address;
                    pl_dl_chunk.chunk_unaligned_buffer = asset_node->unaligned_buffer;
                    pl_dl_chunk.chunk_size = pl_chunk_acq->chunk_size;
                    pl_dl_chunk.flag = pl_chunk_acq->flag;

                    MDM_LOG_INFO1(("Initiated callback for MDM_INT_EV_CHUNK_ACQUIRED "
                                   "with cm_session_handle 0x%X flag:0x%x",
                                   asset_node->cm_session_handle,pl_dl_chunk.flag));

                    mdm_event = MDM_INT_EV_CHUNK_ACQUIRED;

                    MDM_SET_SRC_TYPE(mdm_event,(uint32_t)API_MDM_RETRIEVAL_SOURCE_HTTP);

                    asset_node->http_asset_download_callbk(
                                asset_node->cm_session_handle,
                                pl_chunk_acq->object_tag,
                                mdm_event,
                                (void *)&pl_dl_chunk,
                                sizeof(MDM_PL_CHUNK_ACQUIRED),
                                API_MDM_RETRIEVAL_SOURCE_HTTP);
                }
                else
                {
                    MDM_LOG_ERROR(("Retrieving session Info failed. Status: 0x%X", mdm_status));
                }
            }
            break;

            case MDM_INT_EV_CHUNK_RESPONSE:
            {
                pl_chunk_resp_acq = (PL_OFS_OBJ_RESPONSE_RECEIVED *)payload;
                mdm_status = MDM_MDA_HTTP_RetriveSessionNode(
                                                            pl_chunk_resp_acq->object_tag,
                                                            &asset_node);
                if(MDM_INT_STATUS_OK == mdm_status)
                {

                    pl_chunk_response.client_src_handle = asset_node->object_tag;
                    pl_chunk_response.session_handle = asset_node->cm_session_handle;
                    pl_chunk_response.handle = pl_chunk_resp_acq->object_tag;

                    mdm_event = MDM_INT_EV_CHUNK_RESPONSE;

                    MDM_SET_SRC_TYPE(mdm_event,(uint32_t)API_MDM_RETRIEVAL_SOURCE_HTTP);

                    MDM_LOG_INFO1(("Initiated callback for MDM_INT_EV_CHUNK_RESPONSE"
                                   " with cm_session_handle 0x%X", asset_node->cm_session_handle));
                    asset_node->http_asset_download_callbk(
                                                    asset_node->cm_session_handle,
                                                    pl_chunk_response.handle,
                                                    mdm_event,
                                                    &pl_chunk_response,
                                                    sizeof(MDM_PL_CHUNK_RESPONSE),
                                                    API_MDM_RETRIEVAL_SOURCE_HTTP);

                }
                else
                {
                    MDM_LOG_ERROR(("Retrieving session Info failed. Status: 0x%X", mdm_status));
                }
            }
            break;

            case MDM_INT_EV_HTTP_RESPONSE_RECVD_WITH_OUT_PAYLOAD:
                {
                    pl_obj_ack_no_reply = (PL_OFS_REQUEST_ACK_NO_REPLY *)payload;

                    pl_dwld_failure_info.handle  = pl_obj_ack_no_reply->object_tag;

                    mdm_status = MDM_MDA_HTTP_RetriveSessionNode(
                                                                pl_dwld_failure_info.handle,
                                                                &asset_node);

                    if((MDM_INT_STATUS_OK == mdm_status) && (asset_node->is_same_event_received == false))
                    {
                        MDM_LOG_INFO1(("Initiated callback for MDM_INT_EV_FILE_DOWNLOAD_FAILED with cm_session_handle 0x%X", asset_node->cm_session_handle));

                        /* When we receive HTTP response with no body then the allocated memory from f_mdm_mem_pool shall be freed.*/
                        if (asset_node->unaligned_buffer != NULL)
                        {
                            MDM_LOG_INFO1(("Asset download failed. Freeing the memory allocated during HTTP retrieve-header"));
                            MDM_CTRL_FreeMemory( asset_node->unaligned_buffer);
                            asset_node->unaligned_buffer = NULL;
                        }
                        asset_node->http_asset_download_callbk(
                                asset_node->cm_session_handle,
                                pl_dwld_failure_info.handle,
                                MDM_INT_EV_FILE_DOWNLOAD_FAILED,
                                (void *)&pl_dwld_failure_info,
                                sizeof(MDM_PL_ASSET_DOWNLOAD_FAILURE_INFO),
                                API_MDM_RETRIEVAL_SOURCE_HTTP);

                        asset_node->is_same_event_received = true;
                    }
                    else
                    {
                        MDM_LOG_ERROR(("Retrieving session Info failed. Status: 0x%X, is_same_event_received %d", mdm_status, asset_node->is_same_event_received));
                    }
                }
                break;

            default:
            {
                /* To avoid PCLINT warning */
            }
            break;
        }
    }
    else
    {
            MDM_LOG_FATAL(("payload in Callback is NULL"));
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_RegisterHTTP
 *****************************************************************************/
 /*!
 *  \brief          This function is used to register callback with HTTP
 *
 *  \param[in]      mdm_http  -   http related fucntion pointers

 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_HTTP_Init(MDM_MDA_SOURCE_STATUS_CALLBACK  source_status_callbk)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    IP_NETWK_IFACE      ip_network_interface;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_Init");
    MDM_LOG_FN_ENTRY();

    f_http_callbk = source_status_callbk;

    memset(&ip_network_interface,0,sizeof(IP_NETWK_IFACE));

    ip_network_interface.ifType = IP_IF_ETHERNET;

    /* Register Open Function callback with OFS */
    if(OK != APIOfsConfigReturnPathEx(
                        &ip_network_interface,
                        (OFSFNCLBK )MDM_MDA_HTTP_Callback))
    {
        MDM_LOG_FATAL(("Failed to Config Return path with OFS."
                        "Status: 0x%X", mdm_status));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_StartDownload
 *****************************************************************************/
 /*!
 *  \brief          This function is used to make a request to OFS to
 *                  retrieve the data for the given URL
 *
 *  \param[in]      cm_session_handle: Session handle
 *  \param[in]      asset_download_status_callbk - Callbk to be invoked onec the
 *                          file is downloaded successfully or download fails
 *  \param[in]      data_to_be_acquired - data that needs to be acquired
 *  \param[in]      client_src_data - based on the client data the extra params need to be set with HTTP
 *  \param[in]      image_priority_type - will tell on which prioriy we have to download the requesting content
 *                                        (LOW,MEDIUM,HIGH)
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_HTTP_DownloadAsset(
                                    uint32_t                                cm_session_handle,
                                    MDM_MDA_ASSET_DOWNLOAD_STATUS_CALLBACK  asset_download_status_callbk,
                                    int8_t*                                 data_to_be_acquired,
                                    void*                                   client_src_data,
                                    MDM_IMAGE_PRIORITY_TYPE                 image_priority_type)
{
    MDM_INT_STATUS                      mdm_status = MDM_INT_STATUS_OK;
    STATUS                              ofs_status = OK;
    MDM_HTTP_ASSET_DOWNLOAD_DATA*       asset_data;
    MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD*   asset_dwld_data = (MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD*)client_src_data;
    OFS_OBJ_PROPERTY                    obj_property;
    OFS_OBJ_DOWNLOAD_PRIORITY           download_priority;
    uint32_t valueLen = 0U;
    uint8_t             entry_buffer[MDM_HTTP_HEADER_HOST_FIELD_LENGTH] = MDM_HTTP_HEADER_HOST_FIELD;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_DownloadAsset");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(NULL == data_to_be_acquired)
        {
            MDM_LOG_FATAL(("object_name is NULL"));
            mdm_status = MDM_INT_STATUS_INVALID_PARAM;
            break;
        }

        mdm_status = MDM_CTRL_AllocateMemory(
                        sizeof(MDM_HTTP_ASSET_DOWNLOAD_DATA),
                        (void **)&asset_data);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Failed to Allocate memory for asset_data"));
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

        /* Memset the Structure */
        memset(asset_data, 0, sizeof(MDM_HTTP_ASSET_DOWNLOAD_DATA));

        asset_data->cm_session_handle = cm_session_handle;
        asset_data->http_asset_download_callbk = asset_download_status_callbk;
        asset_data->object_tag = 0;
        asset_data->req_type = asset_dwld_data->req_type;
        asset_data->chunk_acquired = false;
        asset_data->max_buffer_size = asset_dwld_data->max_buffer_size;
        asset_data->alignment_size = asset_dwld_data->alignment_size;
        asset_data->chunk_size = 0;
        asset_data->next = NULL;
        asset_data->is_same_event_received = false;

        /* 1. Creating an object tag with OFS*/
        ofs_status = APIOfsCreateObjectTag (
                                    &asset_data->object_tag,
                                    (OFSFNCLBK)MDM_MDA_HTTP_Callback);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to Create Object Tag, Status: 0x%X", ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        MDM_LOG_INFO1(("ptr 0x%X object_tag: 0x%X", asset_data,asset_data->object_tag));

        /* 2. Set Object TIMEOUT properties */
        obj_property.type = OFS_OBJECT_TIMEOUT;
        obj_property.property.obj_timeout.timeout   = asset_dwld_data->timeout;

        ofs_status = APIOfsSetObjectProperty(
                                            asset_data->object_tag,
                                            &obj_property);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to set Oject Properties, Status: 0x%X",
                    ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

         /* 3. Set Object HTTP AUTO REDIRECTION properties */
        obj_property.type = OFS_HTTP_AUTO_REDIRECTION_SUPPORT;
        obj_property.property.ofs_http_redirection_prop.num_redirects =
                                            (uint8_t)  asset_dwld_data->num_auto_redirect;

        ofs_status = APIOfsSetObjectProperty(
                                    asset_data->object_tag,
                                    &obj_property);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to set Oject Properties, Status: 0x%X", ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

         /* 4. Set Object HTTP Low priority property */
        obj_property.type = OFS_OBJECT_DOWNLOAD_PRIORITY;

        if(MDM_CM_IMAGE_PRIORITY_TYPE_LOW == image_priority_type)
        {
            download_priority = OFS_OBJ_DOWNLOAD_PRIORITY_LOW;
        }
        else if(MDM_CM_IMAGE_PRIORITY_TYPE_MEDIUM == image_priority_type)
        {
            download_priority = OFS_OBJ_DOWNLOAD_PRIORITY_MEDIUM;
        }
        else if(MDM_CM_IMAGE_PRIORITY_TYPE_HIGH == image_priority_type)
        {
            download_priority = OFS_OBJ_DOWNLOAD_PRIORITY_HIGH;
        }
        else
        {
            MDM_LOG_WARN(("priority is not set from client", ofs_status));
            download_priority = OFS_OBJ_DOWNLOAD_PRIORITY_LOW;
        }

        obj_property.property.obj_download_priority.download_priority = download_priority;

        ofs_status = APIOfsSetObjectProperty(
                                asset_data->object_tag,
                                &obj_property);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to set Object priority Properties, Status: 0x%X", ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        MDM_LOG_INFO1(("asset_dwld_data->req_type %x", asset_dwld_data->req_type));

        if (MDM_IS_FLAG_SET(asset_dwld_data->req_type,MDM_MDA_HTTP_REQ_TYPE_HEADER))
        {
            obj_property.type = OFS_HTTP_RESPONSE_HEADER_REQUIRED;

            ofs_status = APIOfsSetObjectProperty(
                                       asset_data->object_tag,
                                       &obj_property);
            if(OK != ofs_status)
            {
                MDM_LOG_FATAL(("Failed to set header Object properties, Status: 0x%X", ofs_status));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
        }

        MDM_LOG_INFO1(("buffer_to_ofs:%u file_buffer:%u",asset_dwld_data->buffer_to_ofs,asset_dwld_data->file_buffer));

        if (true == asset_dwld_data->buffer_to_ofs)
        {
            obj_property.type = OFS_OBJECT_EXTRA_INFO;
            obj_property.property.obj_extra_info.client_provides_memory = TRUE;

            ofs_status = APIOfsSetObjectProperty(
                                        asset_data->object_tag,
                                        &obj_property);
            if(OK != ofs_status)
            {
                MDM_LOG_FATAL(("Failed to set chunk Object Properties, Status: 0x%X", ofs_status));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
            asset_data->data_buffer = asset_dwld_data->file_buffer;
        }
        if (MDM_IS_FLAG_SET(asset_dwld_data->req_type,MDM_MDA_HTTP_REQ_TYPE_DATA_HEADER))
        {
            if (true == asset_dwld_data->hostavail && NULL != asset_dwld_data->host &&
  		 (strlen((const char*)asset_dwld_data->host) > 0))
            {
                memset((void *)&obj_property, 0x0, sizeof(OFS_OBJ_PROPERTY));
                valueLen = strlen((const char*)asset_dwld_data->host);
                obj_property.type = OFS_HTTP_HEADER_ENTRY;
                obj_property.property.one_header_entry.entry = (UBYTE *)entry_buffer;
                obj_property.property.one_header_entry.entry_length = (ULONG)strlen((const char*)entry_buffer);
                obj_property.property.one_header_entry.value = (UBYTE *)asset_dwld_data->host;
                obj_property.property.one_header_entry.value_length = (ULONG *)(&valueLen);

                ofs_status = APIOfsSetObjectProperty(
                                            asset_data->object_tag,
                                            &obj_property);
                if(OK != ofs_status)
                {

                    MDM_LOG_FATAL(("Failed to set chunk Object Properties, Status: 0x%X", ofs_status));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                    break;
                }
            }
        }

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
        /*In case of co-existing network interfaces, set the preference of network interface to which MDM TNL and CNL traffic 
        should be bound to.
        [For Viasat, pref1 = Wifi, pref2 =Ethernet]*/
        obj_property.type = OFS_SOCKET_BINDING_PREFERENCE;
        obj_property.property.ofs_http_interface_preference.nw_pref[0] = WIFI_DEV;
        obj_property.property.ofs_http_interface_preference.nw_pref[1] = ETHERNET_DEV;

        ofs_status = APIOfsSetObjectProperty(
                                            asset_data->object_tag,
                                            &obj_property);

        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to set Binding Preference Object Property, Status: 0x%X", ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }
#endif
        /*lint -save -e740 */
        (void)MDM_Utils_AddNode(
                        (MDM_NODE **)&f_http_asset_dwld_data,
                        (MDM_NODE *)asset_data);
        /*lint -restore */
        MDM_LOG_INFO1(("0x%X 0x%X 0x%X",
            asset_data->cm_session_handle,asset_data->object_tag,asset_data->http_asset_download_callbk));

        /* Open object via the OFS */
        ofs_status = APIOfsObjectOpenEx(
                             (UBYTE*)data_to_be_acquired,
                             (UBYTE*)"w",
                             0,
                             asset_data->object_tag,
                             (OFSFNCLBK)MDM_MDA_HTTP_Callback);
        if(OK != ofs_status)
        {
            MDM_LOG_FATAL(("Failed to Open Object with OFS, Status: 0x%X",
                                    ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

    } while(false);


    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_CloseDownload
 *****************************************************************************/
 /*!
 *  \brief          This function request to OFS for release an object_tag.
 *
 *  \param[in]      cm_session_handle: object_tag to be release.
 *  \param[in]      client_src_handle - Client source handle which was returned
 *                  to CM in the asset_download_status_callbk
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_HTTP_CloseDownload(
                                            uint32_t cm_session_handle,
                                            uint32_t client_src_handle)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    STATUS              ofs_status = OK;
    MDM_HTTP_ASSET_DOWNLOAD_DATA* asset_node;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_CloseDownload");
    MDM_LOG_FN_ENTRY();

    if(0 == client_src_handle)
    {
        MDM_LOG_FATAL(("Invalid Object_tag"));
        mdm_status = MDM_INT_STATUS_INVALID_PARAM;
    }
    else
    {
        mdm_status = MDM_MDA_HTTP_RetriveSessionNode(
                                                    client_src_handle,
                                                    &asset_node);
        if((MDM_INT_STATUS_OK == mdm_status) &&
            (cm_session_handle == asset_node->cm_session_handle))
        {
            if (NULL != asset_node->chunk_data)
            {
                MDM_MDA_HTTP_DeleteAllChunksFromList(&asset_node->chunk_data);
            }

            /* Close object via the OFS */
            ofs_status = APIOfsObjectCloseEx(
                                            client_src_handle,
                                            (OFSFNCLBK)asset_node->http_asset_download_callbk);
            if(OK != ofs_status)
            {
                MDM_LOG_FATAL(("Failed to Close Object with OFS, Status: 0x%X",
                                    ofs_status));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }

            MDM_LOG_INFO1(("Node Removed 0x%X",asset_node));

            /* Clear the internal structure */
            /*lint -e740 */
            (void)MDM_Utils_RemoveNode(
                                (MDM_NODE **)&f_http_asset_dwld_data,
                                (MDM_NODE *)asset_node);
            /*lint -restore */
        }
        else
        {
            MDM_LOG_FATAL(("Failed to retrieve asset info, Status: 0x%X cm_session_handle 0x%X",
                mdm_status,cm_session_handle));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_HTTPRead
 *****************************************************************************/
 /*!
 *  \brief          This function request to OFS for for reading the data associated with the file tag
 *
 *  \param[in]      object_tag: object_tag to be get property.
 *  \param[in]      cm_session_handle: object_tag to be release.
 *  \param[in]      client_src_handle - Client source handle which was returned
 *                  to CM in the asset_download_status_callbk
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_HTTP_ReadData(uint32_t client_src_handle,
                                     uint32_t cm_session_handle)
{
    MDM_INT_STATUS                      mdm_status = MDM_INT_STATUS_OK;
    STATUS                              ofs_status = OK;
    MDM_HTTP_ASSET_DOWNLOAD_DATA*       asset_node;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_ReadData");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("object_tag:0x%X cm_session_handle:0x%X client_src_handle:0x%X\n",
            cm_session_handle,client_src_handle));


    do
    {
        if(0 == client_src_handle)
        {
            MDM_LOG_FATAL(("Invalid Object_tag"));
            mdm_status = MDM_INT_STATUS_INVALID_PARAM;
            break;
        }

        mdm_status = MDM_MDA_HTTP_RetriveSessionNode(
                                                    client_src_handle,
                                                    &asset_node);

        if((MDM_INT_STATUS_OK != mdm_status) &&
            (cm_session_handle != asset_node->cm_session_handle))
        {
            break;
        }

        asset_node->aligned_buffer = NULL;
        asset_node->unaligned_buffer = NULL;

        if (0 != asset_node->max_buffer_size)
        {
            MDM_LOG_INFO1(("size :%d,aligned_buffer:0x%x unaigned_bufferl:%x",
                              (asset_node->max_buffer_size + asset_node->alignment_size),
                              asset_node->aligned_buffer,
                              asset_node->unaligned_buffer));


            mdm_status = MDM_CTRL_AllocateMemory(
                                    (asset_node->max_buffer_size + asset_node->alignment_size),
                                    (void **)&asset_node->unaligned_buffer);

            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Memory Allocation failed size :%d,status:0x%x",
                              (  asset_node->chunk_size + asset_node->alignment_size),mdm_status));
                break;
            }
            if(asset_node->alignment_size)
            {
                asset_node->aligned_buffer = (uint8_t*)(uintptr_t)asset_node->unaligned_buffer + asset_node->alignment_size -
                           (((uintptr_t)asset_node->unaligned_buffer) % asset_node->alignment_size);
            }
            else
            {
                asset_node->aligned_buffer = asset_node->unaligned_buffer;
            }

            ofs_status = APIOfsReadObject(
                                      asset_node->object_tag,
                                      asset_node->aligned_buffer,
                                      asset_node->max_buffer_size);

            MDM_LOG_INFO1((" Read chunk, byters: %d tag:%x\n",
                            asset_node->max_buffer_size,asset_node->object_tag));
            if(OK != ofs_status)
            {
                MDM_LOG_FATAL(("Failed to Read chunk, Status: 0x%X",ofs_status));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
        }
    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_RetrieveHeader
 *****************************************************************************/
 /*!
 *  \brief        On header response read the file size.
 *                Allocate the memory based on files size.
 *                If the file size is 0 .. allocate 32k chunk and read data.
 *
 *  \param[in]          header_response - contains the payload with obj_tag
 *
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_HTTP_RetrieveHeader(MDM_PL_HTTP_HEADER_ACQUIRED *header_response)
{
    MDM_INT_STATUS                 mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t                       file_size = 0;
    MDM_HTTP_ASSET_DOWNLOAD_DATA*  asset_node;
    uint8_t *                      unaligned_buffer = NULL;
    uint8_t *                      aligned_buffer = NULL;
    STATUS                         ofs_status = OK;
    uint32_t                       alignment_size;
    uint32_t                       buffer_size;
    MDM_ASSET_CHUNK_DATA           *temp_chunk_data = NULL;
    bool                            error_occurance = false;
    MDM_PL_ASSET_DOWNLOAD_FAILURE_INFO pl_dwld_failure;
    MDM_PL_HTTP_HEADER_OBJECTS     pl_objects;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_RetrieveHeader");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("header resp object_tag:%x\n",header_response->client_src_handle));

    do
    {
        mdm_status = MDM_MDA_HTTP_RetriveSessionNode(
                                               header_response->client_src_handle,
                                               &asset_node);
        if((MDM_INT_STATUS_OK != mdm_status) ||
          (header_response->session_handle != asset_node->cm_session_handle))
        {
            error_occurance = true;
            break;
        }

        if (MDM_IS_FLAG_SET(asset_node->req_type,MDM_MDA_HTTP_REQ_TYPE_DATA_HEADER))
        {
            pl_objects.session_handle = header_response->session_handle;
            pl_objects.client_src_handle = header_response->client_src_handle;
            mdm_status = MDM_MDA_HTTP_RetrieveHeaderObjects(header_response->client_src_handle,&pl_objects);
            if (MDM_INT_STATUS_OK == mdm_status)
            {
                asset_node->http_asset_download_callbk(
                 asset_node->cm_session_handle,
                 header_response->client_src_handle,
                 MDM_INT_EV_HEADER_DATA_ACQUIRED,
                 (void *)&pl_objects,
                 sizeof(MDM_PL_HTTP_HEADER_OBJECTS),
                 API_MDM_RETRIEVAL_SOURCE_HTTP);
            }
        }

        if (!(MDM_IS_FLAG_SET(asset_node->req_type,MDM_MDA_HTTP_REQ_TYPE_CHUNK)))
        {
            /* get file size*/
            mdm_status = MDM_MDA_HTTP_GetProperty(
                                            header_response->client_src_handle,
                                            &file_size);

            if(MDM_INT_STATUS_OK != mdm_status)
            {
                break;
            }
        }
#if HEADER_ABSENSCE_DEBUG_SIMULATOR
        file_size = 0;
#endif
        /* If header length is valid and memory alignement required.allocate full size and get the data
          else allocate memory for predefined size and retrieve the data chunk wise*/

        if (MDM_IS_FLAG_SET(asset_node->req_type,MDM_MDA_HTTP_REQ_TYPE_MEMORY_ALIGNMENT))
        {
            alignment_size = asset_node->alignment_size;
        }
        else
        {
            alignment_size = 0;
        }

        if (!file_size)
        {
            buffer_size = asset_node->max_buffer_size;
            /* forcefuly set the alignment to 0 since its predefinded sliced buffer
               which would be copied to 4k aligned buffer after all
               chunks acquistion completion*/
            asset_node->file_size = file_size;
            alignment_size = 0;
        }
        else
        {
            buffer_size = file_size;
            asset_node->file_size = file_size;
        }

        MDM_LOG_INFO1(("filesize :%d,max_buffer_size:%d,buffer_size:%d,alignment_size:%d ,status:0x%x",
                        file_size ,asset_node->max_buffer_size,buffer_size, alignment_size, mdm_status));


        mdm_status = MDM_CTRL_AllocateMemory(
                            ( buffer_size + alignment_size),
                            (void **)&unaligned_buffer);

        if (MDM_INT_STATUS_OK != mdm_status)
        {
            error_occurance = true;
            MDM_LOG_FATAL(("Memory Allocation failed size :%d,status:0x%x",
                          ( file_size + alignment_size),mdm_status));
            break;
        }

        if (alignment_size)
        {
            aligned_buffer =  (uint8_t*)(uintptr_t)unaligned_buffer + alignment_size -
                                (((uintptr_t)unaligned_buffer) % alignment_size);
        }
        else
        {
            aligned_buffer = unaligned_buffer;

        }

        if ((0 != file_size))
        {
            asset_node->aligned_buffer = aligned_buffer;
            asset_node->unaligned_buffer = unaligned_buffer;
            ofs_status = APIOfsReadObject(
                             asset_node->object_tag,
                             asset_node->aligned_buffer,
                              ( buffer_size + alignment_size));
        }
        else
        {
            mdm_status = MDM_CTRL_AllocateMemory(
                                           sizeof(MDM_ASSET_CHUNK_DATA),
                                          (void **)&temp_chunk_data);
            if (MDM_INT_STATUS_OK != mdm_status)
            {
                error_occurance = true;
                MDM_LOG_FATAL(("Memory Allocation failed size :%d,status:0x%x",
                          ( file_size + alignment_size),mdm_status));
                break;
            }

            temp_chunk_data->length =  asset_node->max_buffer_size;
            temp_chunk_data->next = NULL;
            temp_chunk_data->chunk_buffer = unaligned_buffer;

            MDM_Utils_AddNodetoLast((MDM_NODE **)&asset_node->chunk_data,(MDM_NODE *)temp_chunk_data);
            ofs_status = APIOfsReadObject(
                            asset_node->object_tag,
                            temp_chunk_data->chunk_buffer,
                            ( buffer_size + alignment_size));
        }

        if(OK != ofs_status)
        {
            error_occurance = true;
            MDM_LOG_FATAL(("Failed to Read chunk, Status: 0x%X",ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }

    }while(false);


    if (error_occurance)
    {
        /*FREE ALL THE ALLOCATED MEMORY ON ERROR CASE*/
        if(NULL != temp_chunk_data)
        {
            MDM_CTRL_FreeMemory( temp_chunk_data);
        }
        if(NULL != unaligned_buffer)
        {
            MDM_CTRL_FreeMemory(unaligned_buffer);
        }
        pl_dwld_failure.handle = header_response->client_src_handle;
        asset_node->http_asset_download_callbk(
            asset_node->cm_session_handle,
            header_response->client_src_handle,
            MDM_INT_EV_FILE_DOWNLOAD_FAILED,
            (void *)&pl_dwld_failure,
            sizeof(MDM_PL_ASSET_DOWNLOAD_FAILURE_INFO),
            API_MDM_RETRIEVAL_SOURCE_HTTP);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}
/*****************************************************************************
 *  Function Name : MDM_MDXCIM_RetrieveMediaListChunk
 *****************************************************************************/
 /*!
 *  \brief              On chunk data retrieval(CHUNK_RESPONSE event),
 *                      Read the data in to MDM allocated memory.
 *                      This is a aysnc event. On copying into  the buffer,
 *                      CHUNK_AQUIRED event will be posted.
 *
 *  \param[in]          chunk_response - structure having the object handle details
 *                          and the session and client handle to extract the appropriate node
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_HTTP_RetrieveMediaListChunk(
                                        uint32_t    client_src_handle,
                                        uint32_t    session_handle)
{
    MDM_INT_STATUS        mdm_status = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_RetrieveMediaListChunk");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("chunk resp object_tag:%x\n",client_src_handle));

    /*Read data to MMD buffer async*/
    mdm_status = MDM_MDA_HTTP_ReadData(
                                    client_src_handle,session_handle);
    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Failed to read data"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_RetrieveChunk
 *****************************************************************************/
 /*!
 *  \brief              On chunk data retrieval(CHUNK_RESPONSE event),
 *                      Read the data in to MDM allocated memory.
 *                      This is a aysnc event. On copying into  the buffer,
 *                      CHUNK_AQUIRED event will be posted.If file size is not known
 *                      each time a configured size buffer is allocated and retrieved
 *                      until the flag is 2 which marks end of file.
 *
 *  \param[in]          chunk_Acquired - structure having the object handle details
 *                          and the session and client handle to extract the appropriate node
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_HTTP_RetrieveChunk(MDM_PL_CHUNK_ACQUIRED *pl_chunk_acq)
{
    MDM_INT_STATUS                 mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_HTTP_ASSET_DOWNLOAD_DATA*  asset_node;
    uint8_t *                      temp_buffer = NULL;
    MDM_ASSET_CHUNK_DATA *         temp_chunk_node = NULL;
    STATUS                         ofs_status = OK;
    MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO pl_dwld_complete;
    MDM_ASSET_CHUNK_DATA           *temp_chunk_data = NULL;
    bool                            error_occurance = false;
    MDM_PL_ASSET_DOWNLOAD_FAILURE_INFO pl_dwld_failure;


    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_RetrieveChunk");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS((" resp object_tag:%x",pl_chunk_acq->client_src_handle));

    do
    {
        mdm_status = MDM_MDA_HTTP_RetriveSessionNode(
                                          pl_chunk_acq->client_src_handle,
                                          &asset_node);

        if((MDM_INT_STATUS_OK != mdm_status) ||
            (pl_chunk_acq->session_handle != asset_node->cm_session_handle))
        {
            error_occurance = true;
            break;
        }

        MDM_LOG_INFO1(("resp_session_hndl:%x cm_session_hndl:%x",
        pl_chunk_acq->session_handle, asset_node->cm_session_handle ));

        asset_node->chunk_size += pl_chunk_acq->chunk_size;

        MDM_LOG_INFO1((" resp object_tag:%x fsize:%d flag:%d aligned_bf:%x "
                        "unaligne_bf:%x chunk_size:%d st_addr:0x%x",
                        pl_chunk_acq->client_src_handle,asset_node->file_size,
                        pl_chunk_acq->flag,asset_node->aligned_buffer,
                        asset_node->unaligned_buffer,asset_node->chunk_size,pl_chunk_acq->chunk_start_address));

        /* This is for heasder less http packet. The files size will not be known
         * to the client ,hence allocate 32k(configfured buffer) and keep acquiring data.
         * On last packet arrival.. calculate the whole size and allocate a full buffer and copy the data
         * acquired in chunks. The flag 2 speicify the last chunk arrival*/
        if ((0 == asset_node->file_size) && (pl_chunk_acq->flag != MDM_HTTP_LAST_CHUNK))
        {
            /*Allocate the another node and request for rest of the chunks unaquired.*/
            mdm_status = MDM_CTRL_AllocateMemory(
                                 asset_node->max_buffer_size,
                                (void **)&temp_buffer);

            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Memory Allocation failed size :%d,status:0x%x",
                               asset_node->max_buffer_size,mdm_status));
                error_occurance = true;
                break;
            }

            mdm_status = MDM_CTRL_AllocateMemory(
                                 sizeof(MDM_ASSET_CHUNK_DATA),
                                (void **)&temp_chunk_data);

            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Memory Allocation failed for MDM_ASSET_CHUNK_DATA size :%d,status:0x%x",
                               sizeof(MDM_ASSET_CHUNK_DATA),mdm_status));
                error_occurance = true;
                break;
            }

            temp_chunk_data->length =  asset_node->max_buffer_size;
            temp_chunk_data->next = NULL;
            temp_chunk_data->chunk_buffer = temp_buffer;

            MDM_Utils_AddNodetoLast((MDM_NODE **)&asset_node->chunk_data,(MDM_NODE *)temp_chunk_data);
            ofs_status = APIOfsReadObject(
                                asset_node->object_tag,
                                temp_buffer,
                                asset_node->max_buffer_size);

            if (OK != ofs_status)
            {
                MDM_LOG_FATAL(("Failed to Read chunk, Status: 0x%X size:0x%x tag:0x%x",
                    ofs_status,asset_node->max_buffer_size,asset_node->object_tag));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
        }
        else  if ((0 == asset_node->file_size) && (pl_chunk_acq->flag == MDM_HTTP_LAST_CHUNK))
        {
            MDM_MDA_HTTP_RetrieveChunkNodeFromList(&asset_node->chunk_data,
                                                   pl_chunk_acq->chunk_start_address,
                                                   &temp_chunk_node);

            if (temp_chunk_node)
            {
                temp_chunk_node->length = pl_chunk_acq->chunk_size;
                MDM_LOG_INFO1(("size :%d,chunk size:0x%x node:0x%x",
                             temp_chunk_node->length ,pl_chunk_acq->chunk_size,temp_chunk_node));
            }
            else
            {
                MDM_LOG_FATAL(("failed retrieval of chunk size:0x%x staddr:0x%x",
                         pl_chunk_acq->chunk_size,pl_chunk_acq->chunk_start_address));
                error_occurance = true;
                break;

            }

            /*All chunks are acquired. copy the chunks into main buffer*/
            mdm_status = MDM_CTRL_AllocateMemory(
                                        (asset_node->chunk_size + asset_node->alignment_size),
                                        (void **)&asset_node->unaligned_buffer);

            if (MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Memory Allocation failed size :%d,status:0x%x",
                              (  asset_node->chunk_size + asset_node->alignment_size),mdm_status));
                error_occurance = true;
                break;
            }
            if (asset_node->alignment_size)
            {
                asset_node->aligned_buffer = (uint8_t*)(uintptr_t)asset_node->unaligned_buffer + asset_node->alignment_size -
                             (((uintptr_t)asset_node->unaligned_buffer) % asset_node->alignment_size);
            }
            else
            {
                asset_node->aligned_buffer = asset_node->unaligned_buffer;
            }

            MDM_LOG_INFO1(("Final chunk acq: chunk total size :%d,status:0x%x alibuff:%x",
                           asset_node->chunk_size,mdm_status,asset_node->aligned_buffer));

            if(MDM_INT_STATUS_OK != (mdm_status = MDM_MDA_HTTP_CopyAllChunksIntoGivenBuffer
                                                                (&asset_node->chunk_data,
                                                                 asset_node->aligned_buffer,
                                                                 asset_node->chunk_size)))
            {
                MDM_LOG_FATAL(("Copy from  chunklist to the main buffer failed"));
                error_occurance = true;
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            else if(MDM_INT_STATUS_OK != (mdm_status = MDM_MDA_HTTP_DeleteAllChunksFromList(&asset_node->chunk_data)))
            {
                MDM_LOG_FATAL(("Chunk List free failed"));
                error_occurance = true;
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            else
            {
                pl_dwld_complete.size             = asset_node->chunk_size;
                pl_dwld_complete.data_ptr         = asset_node->aligned_buffer;
                pl_dwld_complete.unaligned_data_ptr = asset_node->unaligned_buffer;

                asset_node->http_asset_download_callbk(
                         asset_node->cm_session_handle,
                         pl_chunk_acq->client_src_handle,
                         MDM_INT_EV_FILE_DOWNLOAD_SUCCESS,
                         (void *)&pl_dwld_complete,
                         sizeof(MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO),
                         API_MDM_RETRIEVAL_SOURCE_HTTP);
            }

        }
        else if (0 != asset_node->file_size)
        {
            pl_dwld_complete.size               = asset_node->chunk_size;
            pl_dwld_complete.data_ptr           = asset_node->aligned_buffer;
            pl_dwld_complete.unaligned_data_ptr = asset_node->unaligned_buffer;

            asset_node->http_asset_download_callbk(
                            asset_node->cm_session_handle,
                            pl_chunk_acq->client_src_handle,
                            MDM_INT_EV_FILE_DOWNLOAD_SUCCESS,
                            (void *)&pl_dwld_complete,
                            sizeof(MDM_PL_ASSET_DOWNLOAD_COMPLETE_INFO),
                            API_MDM_RETRIEVAL_SOURCE_HTTP);
        }
        else
        {
            /*pclint warning*/
        }

    }while(false);


    if (error_occurance)
    {
       /*FREE ALL THE ALLOCATED MEMORY ON ERROR CASE*/
       if(NULL != temp_chunk_data)
       {
           MDM_CTRL_FreeMemory( temp_chunk_data);
       }
       if(NULL != temp_buffer)
       {
           MDM_CTRL_FreeMemory(temp_buffer);
       }
       if(NULL != asset_node->unaligned_buffer)
       {
           MDM_CTRL_FreeMemory( asset_node->unaligned_buffer);
       }
       if (asset_node->chunk_data)
       {
           MDM_MDA_HTTP_DeleteAllChunksFromList(&asset_node->chunk_data);
       }

       pl_dwld_failure.handle = pl_chunk_acq->client_src_handle;

       asset_node->http_asset_download_callbk(
           asset_node->cm_session_handle,
           pl_chunk_acq->client_src_handle,
           MDM_INT_EV_FILE_DOWNLOAD_FAILED,
           (void *)&pl_dwld_failure,
           sizeof(MDM_PL_ASSET_DOWNLOAD_FAILURE_INFO),
           API_MDM_RETRIEVAL_SOURCE_HTTP);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);

}


/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_DeleteAllChunksFromList
 *****************************************************************************/
 /*!
 *  \brief         This fucntion is used to free all the nodes accumlated for header less
 *                 chunk acquisition.
 *
 *  \param[in]      chunk data to be deleted.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_HTTP_DeleteAllChunksFromList(MDM_ASSET_CHUNK_DATA **chunk_data)
{
    MDM_INT_STATUS          mdm_status  = MDM_INT_STATUS_OK;
    MDM_ASSET_CHUNK_DATA   *trav_chunk  = NULL,
                           *temp_chunk  = NULL;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_DeleteAllChunksFromList");
    MDM_LOG_FN_ENTRY();

    if((chunk_data == NULL)||(*chunk_data == NULL))
    {
        MDM_LOG_INFO1(("recieved chunk_list is null, nothing to delate"));
        mdm_status  = MDM_INT_STATUS_NOT_OK;
    }
    else
    {
        trav_chunk = *chunk_data;
        while(trav_chunk)
        {
            temp_chunk = trav_chunk;
            trav_chunk = trav_chunk->next;
            MDM_LOG_INFO1(("temp_chunk:%x,temp_chunk->chunk_buffer:%x",
                    temp_chunk,temp_chunk->chunk_buffer));

            if(MDM_INT_STATUS_OK != MDM_CTRL_FreeMemory(temp_chunk->chunk_buffer))
            {
                MDM_LOG_ERROR(("Free memory failed"));
                mdm_status  = MDM_INT_STATUS_NOT_OK;
                break;
            }

            if(MDM_INT_STATUS_OK != MDM_CTRL_FreeMemory(temp_chunk))
            {
                MDM_LOG_ERROR(("Free memory failed"));
                mdm_status  = MDM_INT_STATUS_NOT_OK;
                break;
            }
        }
        *chunk_data = NULL;
    }
    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_CopyAllChunksIntoGivenBuffer
 *****************************************************************************/
 /*!
 *  \brief         This fucntion is used to copy all the nodes accumulated for header less
 *                 chunk acquisition to the main buffer given to the clients.
 *
 *  \param[in]      chunk data to be copied.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS  MDM_MDA_HTTP_CopyAllChunksIntoGivenBuffer(MDM_ASSET_CHUNK_DATA **chunk_data,
                                                      uint8_t  *content_buffer,
                                                      uint32_t buffer_length)
{
    MDM_INT_STATUS          mdm_status      = MDM_INT_STATUS_OK;
    uint32_t                chunk_offset    = 0;
    MDM_ASSET_CHUNK_DATA    *trav_chunk     = NULL;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_CopyAllChunksIntoGivenBuffer");
    MDM_LOG_FN_ENTRY();

    if((chunk_data == NULL) || (*chunk_data == NULL))
    {
        mdm_status = MDM_INT_STATUS_NOT_OK;
        MDM_LOG_INFO1(("recieved chunk_list is null, nothing to traverse"));
    }
    else
    {
        trav_chunk = *chunk_data;
        while(trav_chunk)
        {
            MDM_LOG_INFO1(("recv_length:%d buff_len:%d buff:%x next:%x *chunk_data:%x chunk_data:%x",
                    (chunk_offset + trav_chunk->length),buffer_length,
                    trav_chunk->chunk_buffer,trav_chunk->next,*chunk_data,chunk_data));

            if((chunk_offset + trav_chunk->length) > buffer_length)
            {
                MDM_LOG_ERROR(("recieved buffer length is incorrect, %d, %d",
                    (chunk_offset + trav_chunk->length),buffer_length));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
            else
            {
                memcpy(content_buffer + chunk_offset, trav_chunk->chunk_buffer, trav_chunk->length);
                chunk_offset = chunk_offset + trav_chunk->length;
            }
            trav_chunk = trav_chunk->next;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_GetProperty
 *****************************************************************************/
 /*!
 *  \brief          This fucntion gets the filesize for the obj tag requested.
 *
 *  \param[in]      chunk data to be copied.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_HTTP_GetProperty(
                                    uint32_t client_src_handle,
                                    uint32_t *value)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    STATUS              ofs_status = OK;
    OFS_OBJ_PROPERTY    obj_property;
    uint8_t             val_buffer[20] = {0};
    uint32_t            input_len = 20;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTPGetProperty");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(0 == client_src_handle)
        {
            MDM_LOG_FATAL(("Invalid Object_tag"));
            mdm_status = MDM_INT_STATUS_INVALID_PARAM;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

        obj_property.type = OFS_HTTP_RESPONSE_CODE;

        ofs_status = APIOfsGetObjectProperty(client_src_handle, &obj_property);

        if(OK == ofs_status)
        {
            if((obj_property.property.response_code.response_code == 200)
            || (obj_property.property.response_code.response_code == 206))
            {
                mdm_status = MDM_INT_STATUS_OK;
            }
            else
            {
                MDM_LOG_FATAL(("response_code %d", obj_property.property.response_code.response_code));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
        }
        else
        {
            MDM_LOG_FATAL(("ofs_status %d", ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        obj_property.type = OFS_HTTP_HEADER_ENTRY;
        obj_property.property.one_header_entry.entry = (UBYTE *)"Content-Length";
        obj_property.property.one_header_entry.entry_length = (ULONG)strlen("Content-Length");
        obj_property.property.one_header_entry.value = (UBYTE *)val_buffer;
        obj_property.property.one_header_entry.value_length = (ULONG *)&input_len;
        ofs_status =  APIOfsGetObjectProperty(client_src_handle,
                                              &obj_property);
        if(ERR_OFS_HEADER_ENTRY_NOT_FOUND == ofs_status)
        {
            *value = 0;
            MDM_LOG_INFO1(("No Header Entry, Status: 0x%X",
                            ofs_status));
            mdm_status = MDM_INT_STATUS_OK;
            break;
        }
        else if(OK != ofs_status)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            *value = 0;
            MDM_LOG_FATAL(("Failed to get the popoerty , Status: 0x%X",
                                ofs_status));
            break;
        }

        *value = MDM_Utils_Atoi((char*)val_buffer);
        MDM_LOG_INFO1(("get the popoerty , value: %d",
                *value));

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_RequestAssetInfo
 *****************************************************************************/
 /*!
 *  \brief          This function request to asset info file
 *
 *  \param[in]      cm_session_handle: Session handle
 *  \param[in]      asset_download_status_callbk - Callbk to be invoked onec the
 *                          file is downloaded successfully or download fails
 *  \param[in]      client_src_data - based on the client data the extra params need to be set with HTTP
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_HTTP_RequestAssetInfo(
                                        uint32_t                                cm_session_handle,
                                        MDM_MDA_ASSET_DOWNLOAD_STATUS_CALLBACK file_status_callbk,
                                        void*                                   client_src_data)
{
    MDM_INT_STATUS               mdm_status     = MDM_INT_STATUS_OK;
    MDM_HTTP_DATA_FOR_ASSET_REQ* asset_req_info = (MDM_HTTP_DATA_FOR_ASSET_REQ*)client_src_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_RequestAssetInfo");
    MDM_LOG_FN_ENTRY();

    mdm_status = MDM_MDA_HTTP_DownloadAsset(
                                            cm_session_handle,
                                            file_status_callbk,
                                            asset_req_info->data_to_be_acquired,
                                            &asset_req_info->asset_dwld_data,
                                            MDM_CM_IMAGE_PRIORITY_TYPE_MEDIUM);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_HTTP_EventHandler
 *****************************************************************************/
 /*!
 *  \brief            Event handler for HTTP events.
 *
 *  \param[in]        event - HTTP event
 *  \param[in]        event_payload  - event payload
 *  \param[in]        payload_size  event payload size
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_HTTP_EventHandler(
                                        uint32_t                    event,
                                        void *                      event_payload,
                                        uint32_t                    payload_size)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t http_event = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_EventHandler");
    MDM_LOG_FN_ENTRY();

    payload_size = payload_size;

    MDM_LOG_PARAMS(("event 0x%X event_payload 0x%X",event,event_payload));

    http_event = MDM_GET_EVENT(event);

    switch(http_event)
    {
        case MDM_INT_EV_HTTP_HEADER_ACQUIRED:
        {
            MDM_PL_HTTP_HEADER_ACQUIRED*  pl_chunk_response =
                                        (MDM_PL_HTTP_HEADER_ACQUIRED*)event_payload;

            mdm_status =  MDM_MDA_HTTP_RetrieveHeader(pl_chunk_response);

        }
        break;

        case MDM_INT_EV_CHUNK_ACQUIRED:
        {
            MDM_PL_CHUNK_ACQUIRED*  pl_chunk_response =
                                        (MDM_PL_CHUNK_ACQUIRED*)event_payload;

            mdm_status =  MDM_MDA_HTTP_RetrieveChunk(pl_chunk_response);

        }
        break;

        default:
        {

        }
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return mdm_status;
}

/******************************************************************************
 *  Function Name : MDM_MDA_HTTP_RetrieveChunkNodeFromList
 *****************************************************************************/
 /*!
 *  \brief            The last node is retrieved to update the size of it.
 *                     [This is due to unknown size of the file.]
 *
 *  \param[in]        chunk_list - the list of chunk
 *  \param[in]        chunk_data  - chunk node received
 *  \param[in]        retrieved_node - the matching node
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
void MDM_MDA_HTTP_RetrieveChunkNodeFromList(MDM_ASSET_CHUNK_DATA **chunk_list, uint8_t *chunk_data,MDM_ASSET_CHUNK_DATA **retrieved_node)
{
    MDM_ASSET_CHUNK_DATA    *trav_chunk = NULL;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_RetrieveChunkNodeFromList");
    MDM_LOG_FN_ENTRY();


    if((chunk_list == NULL) || (*chunk_list == NULL))  // check the 1st node
    {
      *retrieved_node = NULL;
        MDM_LOG_INFO1(("recieved chunk_list is null, nothing to delete"));
    }
    else
    {
        *retrieved_node = NULL;
        trav_chunk = *chunk_list;

        while(trav_chunk)
        {
            MDM_LOG_INFO1(("buf:0x%x chunk_data:0x%x",trav_chunk->chunk_buffer,chunk_data));
            if((uint32_t)trav_chunk->chunk_buffer == (uint32_t)chunk_data)
            {
                *retrieved_node = trav_chunk;
                break;
            }
            trav_chunk = trav_chunk->next;
        }
    }
    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_GetPropertyResponseCode
 *****************************************************************************/
 /*!
 *  \brief          This fucntion gets the filesize for the obj tag requested.
 *
 *  \param[in]      client_src_handle - Client source handle which was returned
 *                  to CM in the asset_download_status_callbk
 *  \param[in]      value - contains http response code
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_HTTP_GetPropertyResponseCode(
                                    uint32_t client_src_handle,
                                    uint32_t *value)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    STATUS              ofs_status = OK;
    OFS_OBJ_PROPERTY    obj_property;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_GetPropertyResponseCode");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(0 == client_src_handle)
        {
            MDM_LOG_FATAL(("Invalid Object_tag"));
            mdm_status = MDM_INT_STATUS_INVALID_PARAM;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));

        obj_property.type = OFS_HTTP_RESPONSE_CODE;
        ofs_status = APIOfsGetObjectProperty(client_src_handle, &obj_property);
        if(OK == ofs_status)
        {
                MDM_LOG_FATAL(("response_code %d", obj_property.property.response_code.response_code));
        }
        else
        {
            MDM_LOG_FATAL(("ofs_status %d", ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        *value = obj_property.property.response_code.response_code;
        MDM_LOG_INFO1(("get the popoerty , value: %d",
                *value));

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_GetPropertyContentLength
 *****************************************************************************/
 /*!
 *  \brief          This fucntion gets the filesize for the obj tag requested.
 *
 *  \param[in]      client_src_handle - Client source handle which was returned
 *                  to CM in the asset_download_status_callbk
 *  \param[in]      value - contains http content length
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_HTTP_GetPropertyContentLength(
                                    uint32_t client_src_handle,
                                    uint32_t *value)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    STATUS              ofs_status = OK;
    OFS_OBJ_PROPERTY    obj_property;
    uint8_t             val_buffer[20] = {0};
    uint32_t            input_len = 20;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_GetPropertyContentLength");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(0 == client_src_handle)
        {
            MDM_LOG_FATAL(("Invalid Object_tag"));
            mdm_status = MDM_INT_STATUS_INVALID_PARAM;
            break;
        }

        memset(&obj_property, 0, sizeof(OFS_OBJ_PROPERTY));
        obj_property.type = OFS_HTTP_RESPONSE_CODE;
        ofs_status = APIOfsGetObjectProperty(client_src_handle, &obj_property);

        if(OK == ofs_status)
        {
            if((obj_property.property.response_code.response_code == MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_OK)
            || (obj_property.property.response_code.response_code == MDM_MDA_HTTP_HEADER_RESPONSE_TYPE_PARTIAL_OK))
            {
                mdm_status = MDM_INT_STATUS_OK;
            }
            else
            {
                MDM_LOG_FATAL(("response_code %d", obj_property.property.response_code.response_code));
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
        }
        else
        {
            MDM_LOG_FATAL(("ofs_status %d", ofs_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        obj_property.type = OFS_HTTP_HEADER_ENTRY;
        obj_property.property.one_header_entry.entry = (UBYTE *)"Content-Length";
        obj_property.property.one_header_entry.entry_length = (ULONG)strlen("Content-Length");
        obj_property.property.one_header_entry.value = (UBYTE *)val_buffer;
        obj_property.property.one_header_entry.value_length = (ULONG *)&input_len;
        ofs_status =  APIOfsGetObjectProperty(client_src_handle,
                                              &obj_property);
        if(ERR_OFS_HEADER_ENTRY_NOT_FOUND == ofs_status)
        {
            *value = 0;
            MDM_LOG_INFO1(("No Header Entry, Status: 0x%X",
                            ofs_status));
            mdm_status = MDM_INT_STATUS_OK;
            break;
        }
        else if(OK != ofs_status)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            *value = 0;
            MDM_LOG_FATAL(("Failed to get the popoerty , Status: 0x%X",
                                ofs_status));
            break;
        }

        *value = MDM_Utils_Atoi((char*)val_buffer);
        MDM_LOG_INFO1(("get the popoerty , value: %d",
                *value));

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_RetrieveHeaderObjects
 *****************************************************************************/
 /*!
 *  \brief            Get the http objects
 *
 *  \param[in]      header_response - contains the payload with obj_tag
 *  \param[in]      reference to a http header objects
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_HTTP_RetrieveHeaderObjects(
                                    uint32_t client_src_handle,
                                    void *data)
{
    MDM_INT_STATUS                 mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_PL_HTTP_HEADER_OBJECTS*     pl_objects = NULL;
    uint32_t    value = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_HTTP_RetrieveHeaderObjects");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("header resp object_tag:%x\n",client_src_handle));

    do
    {
        pl_objects = (MDM_PL_HTTP_HEADER_OBJECTS*)data;
        mdm_status = MDM_MDA_HTTP_GetPropertyResponseCode(
                                        client_src_handle,
                                        &value);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            break;
        }

        pl_objects->response_code = value;
        value = 0;
        MDM_MDA_HTTP_GetPropertyContentLength(
                                        client_src_handle,
                                        &value);
        pl_objects->content_length = value;

    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

