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
*  Project Name         : MDM
*  Task/Module Name     : Stubs for the functions & variables of http.
*  File Name            : mdm_mda_http_stubs.c
*  Author               : Mahind PG
*  Originated           : 17/04/13
*
*  Description          : This file will have all stubs of HTTP client, to avoid
*                           compilation errors while HTTP Disable.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI Includes */
#include <stdio.h>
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
#include "apimdm.h"

/* MDM External Includes */
#include "content_util.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_http.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/*****************************************************************************
 *  Function Name : MDM_MDA_RegisterHTTP
 *****************************************************************************/
 /*!
 *  \brief          This  register itself with the mda interface if any component
 *                  uses http.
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
    return (MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_MDA_HTTP_StartDownload
 *****************************************************************************/
 /*!
 *  \brief          This function takes the makes to request to OFS to
 *                  get URL given through the function. And returns Obj_tag
 *                  assigned with that URL to the Logo manager.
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
    return (MDM_INT_STATUS_NOT_OK);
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
    return (MDM_INT_STATUS_NOT_OK);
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
                uint32_t                                        cm_session_handle,
                MDM_MDA_ASSET_DOWNLOAD_STATUS_CALLBACK          file_status_callbk,
                void*                                           client_src_data)
{
    return (MDM_INT_STATUS_NOT_OK);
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
    return (MDM_INT_STATUS_NOT_OK);
}



MDM_INT_STATUS MDM_MDA_HTTP_RetrieveMediaListChunk(  
                                        uint32_t    client_src_handle,
                                        uint32_t    session_handle)
{
    return (MDM_INT_STATUS_NOT_OK);
}

