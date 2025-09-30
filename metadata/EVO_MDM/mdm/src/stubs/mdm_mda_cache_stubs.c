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
*  Task/Module Name     : Stubs for the functions & variables of Metadata Aggreator.
*  File Name            : mdm_mda_cache_stubs.c
*  Author               : Mahind PG
*  Originated           :
*
*  Description          :
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830 -e607*/

/* ANSI Includes */
#include <string.h>
#include <stdbool.h>
#include <nds/xstd.h>

/* CMCF Inc */
#include "diag_log.h"
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemutil_xml.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "dbengine_api.h"

/* MDM API Includes  */
#include "apiofs.h"
#include "apimdm.h"

/* MDM External Includes */
#include "content_util.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_log.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_utils.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_mda_interface.h"
#include "mdm_utils.h"
#include "mdm_mda_internal.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830 +e607*/


/*=======================================================================*/
/*===============Static Global Defines & Structures =====================*/
/*=======================================================================*/


/*=======================================================================*/
/*============================= Function Definitions ====================*/
/*=======================================================================*/


/******************************************************************************
 *  Function Name : MDM_MDA_CACHE_Initialize
 *****************************************************************************/
 /*!
 *  \brief          This function Initialize Media Aggregator DataBase.
 *
 *  \param          None.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CACHE_Initialize(void)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CACHE_RequestResponseHandle
 *****************************************************************************/
 /*!
 * @Brief   This function is used for getting the response handle for
 *          retrieving the Cache MetaData.
 *
 *          MDM client shall use this function to retrieve the MetaData for
 *          given Filter Params. MDM will request to the Source of Cache MetaData
 *          to get the response_handle for requested Filter Params.
 *
 * @Params:
 *             [IN] :  cache_request_info   Pointer to the  Cache Request Info
 *                                          i.e., API_MDM_CACHE_REQUEST_INFO.
 *
 *             [OUT]:  response_handle      Response Handle which will be used for
 *                                          retrieving the Cache MetaData.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CACHE_RequestResponseHandle(
                    API_MDM_CACHE_REQUEST_INFO *    cache_request_info,
                    API_MDM_Response_Handle *       response_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CACHE_RetrieveCacheInfo
 *****************************************************************************/
 /*!
 * @Brief   This function is useful to retrieve the Cache MetaData for
 *          given response handle.
 *
 * @Params:
 *             [IN]     :  response_handle     Response Handle.
 *             [IN]     :  start_index         starting index from which handle
 *                                                  is required
 *             [IN/OUT] :  p_num_elements      Total number of elements.
 *             [IN/OUT] :  p_data              Data pointer in which Data has
 *                                             to be filled.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CACHE_RetrieveCacheInfo(
                    API_MDM_Response_Handle         response_handle,
                    uint32_t                        start_index,
                    uint32_t *                      p_num_elements,
                    API_MDM_DATA *                  p_data)
{
    return(MDM_INT_STATUS_NOT_OK);
}



/******************************************************************************
 *  Function Name : MDM_MDA_CACHE_DestroyCacheResponse
 *****************************************************************************/
 /*!
 * @Brief   The functionality of this fuction is clear the response data
 *          associated with the request done to retrieve the Cache Info.
 *          This must be called after every data retrieval and the
 *          data is no more needed by MDM Caller.
 *
 * @Params:
 *             [IN]:  response_handle     Handle to the response which has
 *                                        to be cleared
 *
 *@return:
 *          API_MDM_STATUS_OK                 - All is Well
 *          API_MDM_STATUS_NOT_OK             - Failed to Clear the Response.
 *          API_MDM_STATUS_INVALID_PARAMETER  - Invalid Input Parameters
 *          API_MDM_STATUS_NOT_INITIALISED    - MDM not Initialized.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CACHE_DestroyCacheResponse(
                    API_MDM_Response_Handle         response_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}

