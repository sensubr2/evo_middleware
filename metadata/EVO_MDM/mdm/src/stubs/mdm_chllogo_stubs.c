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
*  File Name            : mdm_chllogo_stubs.c
*  Author               : Mahind PG
*  Originated           : 17/04/13
*
*  Description          : If channel logo feature is not enabled for compilation,
*                         then this file will go for compilation to avoid compilation
*                         errors
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>
#include <stdlib.h>

/* CMCF Includes */
#include "system_common.h"
#include "systemtime.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "systemitc_common.h"
#include "systemutil_thread.h"
#include "systemstring.h"
#include "systemalarm.h"
#include "systemlocator.h"
#include "diag_log.h"
#include "systemutil_xml.h"
#include "systemalarm.h"

/* MDM API Includes */
#include "apimdm.h"
#include "apiofs.h"

/* External includes */
/*lint -e760 */
#include "deviceman.h"
#include "content_util.h"
#include "sam.h"
/*lint +e760 */

/* Intermodule includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "dbengine_api.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "content_util.h"
#include "mdm_mda_interface.h"
#include "mdm_client_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_utils.h"
#include "x37_deviceman.h"
#include "mdm_storage.h"
#include "mdm_mda_http.h"
#include "mdm_chl_cm_client.h"
#include "mdm_log.h"
/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/*****************************************************************************
 *  Function Name : MDM_CHL_ReadConfiguration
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
MDM_INT_STATUS MDM_CHL_ReadConfiguration(
                            SYSTEMCONFIG_HANDLE         config_handle,
                            API_MDM_RETRIEVAL_SOURCE*   index_source_type,
                            API_MDM_RETRIEVAL_SOURCE*   image_source_type)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_IsBGCacheComplete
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
bool MDM_CHL_IsBGCacheComplete(void)
{
    return(false);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_StorageCallback
 *****************************************************************************/
 /*!
 *  \brief          This function delete all logo information like Directory,
 *                  Index file & Config and proceed with set configuration
 *
 *  \param[in]       payload - which has asset property and it may be logo or thumbnail
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to delete/create directory
 *
 *****************************************************************************/
void  MDM_CHL_StorageCallback(
                        MDM_STORAGE_TYPE    storage_type,
                        MDM_STORAGE_STATE   storage_state,
                        MDM_STORAGE_EVENT   storage_event)
{
}

/*****************************************************************************
 *  Function Name : MDM_DBE_CHL_GetData
 *****************************************************************************/
 /*!
 *  \brief          This Function will return the query data structure
 *
 *****************************************************************************/
MDM_DBE_SQLITE_INFO* MDM_DBE_CHL_GetData(void)
{
    return (NULL);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief          Action handler for channel Logo events. This api will call
 *                  corresponding function based on received  message event
 *
 *  \param[in]      event           - message event value.
 *  \param[in]      event_payload   - event payload.
 *  \param[in]      payload_size    - size of event payload.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CHL_ProcessMsg(
                            uint32_t    event,
                            void *      event_payload)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/*****************************************************************************
 *  Function Name : MDM_CHL_GetMetaData
 *****************************************************************************/
 /*!
 *  \brief          This API will return url/url list for the corresponding
 *                  service/service list which has given. Memory of the url will be
 *                  allocated by client and also caller responsiblity to
 *                  free the memory of URL( url size could be MAX_PATH_LEN).
 *
 *  \param[in]    : number_of_services      This will tell, no of services are present inside
 *                                          service_info reference
 *
 *  \param[in/out]: API_MDM_SERVICE_INFO    Reference will have service/service list
 *                                          to get url/url list
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to delete/create directory
 *
 *****************************************************************************/
MDM_INT_STATUS  MDM_CHL_GetMetaData(
                            API_MDM_METADATA_CONFIG *   data_config,
                            API_MDM_METADATA_INFO *     data_acq_info)
{
    return(MDM_INT_STATUS_NOT_OK);
}



