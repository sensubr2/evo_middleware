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
*  Task/Module Name     : MDM MRDVR interface with Navigator
*  File Name            : mdm_mda_mrdvr_stubs.c
*  Author               : Mahind PG
*  Originated           : 17/04/13
*
*  Description          : This file will have all the interface MDM implementation
*                         for MRDVR.
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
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

/* External includes */
#include "content_util.h"
#include "parambagtypes.h"
#include "parambagapi.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_mda_mrdvr.h"
#include "mdm_rmd_client_internal.h"


/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

#if 0
/******************************************************************************
 *  Function Name : MDM_MDA_InitializeMRDVR
 *****************************************************************************/
 /*!
 *  \brief            Initialising the MRDVR:
 *                    This Function creates the browse session with the
 *                    Navigator. Store the browse session handle globally.
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_InitializeMRDVR(void)
{
    return(MDM_INT_STATUS_NOT_OK);
}
#endif /* #if 0 */

/******************************************************************************
 *  Function Name : MDM_MDA_PerformRequestToMRDVR
 *****************************************************************************/
 /*!
 *  \brief            This function is used to data acquisition for the data set
 *                    created and configured to the server
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *
 *  \param[in]        cm_callback_ptr - CM callback that needs to be invoked
 *                                      once Navigator gives the ResponseCallback.
 *
 *  \param[in]        client_src_data - Contains the Pointer to the request_info
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PerformRequestToMRDVR(
                    uint32_t                     cm_session_handle,
                    MDM_CM_METADATA_CALLBACK     cm_callback_ptr,
                    void*                        client_src_data)
{
    return(MDM_INT_STATUS_NOT_OK);
}



/******************************************************************************
 *  Function Name : MDM_MDA_RetrieveMetadataFromMRDVR
 *****************************************************************************/
 /*!
 *  \brief            The data corresponding to the object handle can be retrieved
 *                    for the num_elements specified from the start index.
 *                    can be retrieved
 *
 *  \param[in]        client_src_handle   - Pointer to MDM_RMD_REQUEST_INFO
 *
 *  \param[in]        num_of_assets       - Number of assets for which the data
 *                                          should be retrieved
 *  \param[in]       retrieval_in_params  - Pointer to the
 *                                              MDM_MDA_IN_METADATA_RETRIEVAL
 *
 *  \param[out]       retrieval_in_params - Pointer to the
 *                                             MDM_MDA_OUT_METADATA_RETRIEVAL
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_RetrieveMetadataFromMRDVR(
                                uintptr_t    client_src_handle,
                                uint32_t*   num_of_assets,
                                void*       retrieval_in_params,
                                void*       retrieval_out_params)
#else
MDM_INT_STATUS MDM_MDA_RetrieveMetadataFromMRDVR(
                                uint32_t    client_src_handle,
                                uint32_t*   num_of_assets,
                                void*       retrieval_in_params,
                                void*       retrieval_out_params)
#endif /* ENABLE_LP64_SUPPORT */
{
    return(MDM_INT_STATUS_NOT_OK);
}



/******************************************************************************
 *  Function Name : MDM_MDA_GetNumberOfPropertyObjectsFromMRDVR
 *****************************************************************************/
 /*!
 *  \brief            Based on the response handle from the response callback,
 *                    the appropriate number of object count of the required property.
 *                    can be retrieved
 *
 *  \param[in]        object_in_params - Pointer to the MDM_MDA_METADATA_OBJECT_INFO
 *
 *  \param[out]       num_of_objects  - Number of Object Handles.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_GetNumberOfPropertyObjectsFromMRDVR(
                        void *                 object_in_params,
                        uint32_t *             p_num_objects)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_ClearResponseFromMRDVR
 *****************************************************************************/
 /*!
 *  \brief            This function is used to clear the response data associated
 *                    with a request
 *
 *  \param[in]        destroy_type       - For Destroy request & Clear the Response
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_ClearRequestResponseFromMRDVR(
                            uintptr_t                client_src_handle,
                            MDM_MDA_DESTROY_TYPE    destroy_type)

#else
MDM_INT_STATUS MDM_MDA_ClearRequestResponseFromMRDVR(
                            uint32_t                client_src_handle,
                            MDM_MDA_DESTROY_TYPE    destroy_type)
#endif /* ENABLE_LP64_SUPPORT */
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_GetDataSetSubHandlesFromMRDVR
 *****************************************************************************/
 /*!
 *  \brief            Based on the response handle from the response callback,
 *                    the appropriate number of MetaData Subhandles
 *                    of the required property can be retrieved.
 *
 *                    For MRDVR always No. of Object count should be ONE. So, need
 *                    to pass same parent_handle(Resonse handle) as a
 *                    p_metadata_sub_handle & p_num_handle_requested as a ONE.
 *
 *                    If Application gives p_num_handle_requested more than ONE,
 *                    still p_num_handle_requested return count will be ONE.
 *
 *  \param[in]        obj_handle_in_params - Pointer to the
 *                                          MDM_MDA_METADATA_OBJECT_HANDLE_INFO
 *  \param[out]        p_num_handle_requested  - Number ot Handles filled by
 *                              the CMDC Source.
 *  \param[out]        p_metadata_sub_handle - Pointer to the List of Metadata
 *                                      Sub-Handles.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_GetDataSetSubHandlesFromMRDVR(
                    void*                       obj_handle_in_params,
                    uint32_t                    *p_num_handle_requested,
                    API_MDM_Object_Handle       *p_metadata_sub_handle)
{
        return(MDM_INT_STATUS_NOT_OK);
}

/*******************************************************************************
*
*  Function Name : MDM_RMD_FreeMRDVRInfoSlot
*
******************************************************************************/
/*!
*  \brief    - This API is used to destroy a parameter bag specified.
*
*  \param[in]  param_bag - unique handle for the param bag.
*
*  \return           Returns the status of the request as MDM_INT_STATUS.
*                    Possible values are
*                    MDM_INT_STATUS_OK - Request executed successfully.
*                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
*
******************************************************************************/
MDM_INT_STATUS MDM_RMD_FreeMRDVRInfoSlot(
                        MRDVR_REQUEST_INFO *  mrdvr_req_info)
{
        return(MDM_INT_STATUS_NOT_OK);
}

/*******************************************************************************
*
*  Function Name : MDM_MDA_MRDVR_DestroyResponse
*
******************************************************************************/
/*!
*  \brief    - This API is used to destroy RESPONSE.
*
*  \param[in]  response_handle - unique handle for the response.
*
*  \return           Returns the status of the request as MDM_INT_STATUS.
*                    Possible values are
*                    MDM_INT_STATUS_OK - Request executed successfully.
*                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
*
******************************************************************************/
MDM_INT_STATUS MDM_MDA_MRDVR_DestroyResponse(uint32_t response_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}

