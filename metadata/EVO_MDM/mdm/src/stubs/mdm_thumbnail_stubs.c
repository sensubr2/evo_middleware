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
*  Task/Module Name     : Stubs for the functions & variables of Thumbnail Code.
*  File Name            : mdm_thumbnail_stubs.c
*  Author               : Mahind PG
*  Originated           : 17/04/13
*
*  Description          : This file will have all the interface MDM implementation
*                         for Thumbnail.
*
*******************************************************************************/

/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "system_common.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "apiofs.h"
#include "systemutil_xml.h"
#include "systemalarm.h"
#include "dbengine_api.h"

/* External includes */
/*lint -e760 */
#include "deviceman.h"
#include "content_util.h"
#include "sam.h"
/*lint +e760 */


/* MDM API Includes */
#include "apimdm.h"

/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_http.h"
#include "mdm_storage.h"
#include "mdm_utils.h"
#include "mdm_tnl_cm_client.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/*****************************************************************************
 *  Function Name : MDM_TNL_Init
 *****************************************************************************/
 /*!
 *  \brief          This api used to init thumbnail. During this function call,
 *                  Thumbnail client it will register handle from db and using
 *                  that handle it will create TOC/CFG database files
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - unknown errors
 *
 *****************************************************************************/
MDM_INT_STATUS  MDM_TNL_Init(void)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief          Action handler for thumbnail events. This api will call
 *                  corresponding function based on given  msg event
 *
 *  \param[in]      event           - message event value.
 *  \param[in]      event_payload   - event payload.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_TNL_ProcessMsg(
                            uint32_t    event,
                            void *      event_payload)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_ReadConfiguration
 *****************************************************************************/
 /*!
 *  \brief          Read all config information from mdm.cfg which are
 *                  releated to channel logo.
 *
 *  \param[in]      config_handle     -> file handle of mdm.cfg
 *  \param[out]     index_source_type -> this value will be read from cfg and updated.
 *                                       based on this source, MDA will be initialized
 *  \param[out]     image_source_type -> this value will be read from cfg and updated.
 *                                       based on this source, MDA will be initialized
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - if failed to read value from cfg.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_TNL_ReadConfiguration(
                            SYSTEMCONFIG_HANDLE         config_handle,
                            API_MDM_RETRIEVAL_SOURCE*   index_source_type,
                            API_MDM_RETRIEVAL_SOURCE*   image_source_type)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_IsDataCollected
 *****************************************************************************/
 /*!
 *  \brief          This function will be called whenever application want to know
 *                  image collection completed or not. if image collection completed
 *                  then, they may do fast naviation.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  true  - if image collecton completed
 *                  false - if image collecton not completed
 *****************************************************************************/
bool MDM_TNL_IsDataCollected(void)
{
    return(false);
}


/*****************************************************************************
 *  Function Name : MDM_DBE_TNL_GetData
 *****************************************************************************/
 /*!
 *  \brief          This Function will return the query data structure
 *
 *****************************************************************************/
MDM_DBE_SQLITE_INFO* MDM_DBE_TNL_GetData(void)
{
    return (NULL);
}

MDM_INT_STATUS MDM_TNL_GetQuotaStatus(API_MDM_QUOTA_RESPONSE  * quota_status)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_GetDownloadedDetails
 *****************************************************************************/
 /*!
 *  \brief          This api will dump all downloaded details into given buffer.
 *
 *  \param[in/out]  downloaded_buffer - TNL downloaded details will be dumped into
 *                                      this buffer
 *
 *  \param[in]      buffer_size - size of downloaded_buffer
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_TNL_GetDownloadedDetails(
                            uint8_t *   downloaded_buffer,
                            uint32_t    buffer_size )
{
    return(MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_GetMetaData
 *****************************************************************************/
 /*!
 *  \brief          This API will return local url for the corresponding
 *                  server URL provided. Memory of the url will be
 *                  allocated by client and also caller responsiblity to
 *                  free the memory of URL( url size could be MAX_PATH_LEN).
 *
 *  \param[in]    : data_config - input data for URL retrieval
 *  \param[out]   : data_acq_info - output data
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to delete/create directory
 *
 *****************************************************************************/
MDM_INT_STATUS  MDM_TNL_GetMetaData(
                            API_MDM_METADATA_CONFIG *   data_config,
                            API_MDM_METADATA_INFO *     data_acq_info)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_IsDataBaseLoaded
 *****************************************************************************/
 /*!
 *  \brief          This api will tell whether vod db is downloaded/not
 *
 *  \param[in/out]  none
 *
 *  \return         TRUE/FALSE
 *****************************************************************************/
bool MDM_TNL_IsDataBaseLoaded(void)
{
    return (false);
}

/*****************************************************************************
 *  Function Name : MDM_TNL_RegisterDownloadStatusCallback
 *****************************************************************************/
 /*!
 *  \brief               Callback funtion registered for getting Download status.
 *
 *  \param[in]           db_clbk - callback function to be rgistered for download status.
 *
 *
 *  \return              MDM_INT_STATUS_NOT_OK
 *  *         
 *****************************************************************************/
MDM_INT_STATUS MDM_TNL_RegisterDownloadStatusCallback(MDM_NOTIFY_DOWNLOAD_STATUS_CALLBACK_FN db_clbk)
{
    db_clbk = db_clbk;
    
    return(MDM_INT_STATUS_NOT_OK);
}


