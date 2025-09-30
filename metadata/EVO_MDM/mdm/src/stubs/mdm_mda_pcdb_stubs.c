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
*  Task/Module Name     : Stubs for the functions & variables of PCDB.
*  File Name            : mdm_mda_pcdb_stubs.c
*  Author               : Mahind PG
*  Originated           :
*
*  Description          :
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

/* MDM External Includes */
#include "content_util.h"
/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_client_interface.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_mda_pcdb.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/


/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_Initialize
 *****************************************************************************/
 /*!
 *  \brief            Initialising the PCDB:
 *                    This Function creates the Client & Session with the PCDB.
 *
 *  \param[in]        None
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
                               MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_Initialize(void)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetDataSetSubHandles
 *****************************************************************************/
 /*!
 *  \brief            Based on the response handle from the response callback,
 *                    the appropriate number of MetaData Subhandles
 *                    of the required property can be retrieved.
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
MDM_INT_STATUS MDM_MDA_PCDB_GetDataSetSubHandles(
                            void*                       obj_handle_in_params,
                            uint32_t                    *p_num_handle_requested,
                            API_MDM_Object_Handle       *p_metadata_sub_handle)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_GetNumberOfPropertyObjects
 *****************************************************************************/
 /*!
 *  \brief            Based on the response handle from the response callback,
 *                    the appropriate number of object count of the required property
 *                    can be retrieved.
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
MDM_INT_STATUS MDM_MDA_PCDB_GetNumberOfPropertyObjects(
                                void *                 object_in_params,
                                uint32_t *             p_num_objects)
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_RetrieveMetadata
 *****************************************************************************/
 /*!
 *  \brief            The data corresponding to the object handle has to be
 *                    retrieved from the PCDB.
 *
 *                    This function START the PCDB RetriveResult & then request
 *                    PCDB for respective PDDB Property. After retreval of
 *                    result, need to STOP the PCDB RetriveResult.
 *
 *  \param[in]        client_src_handle   - Pointer to MDM_RMD_REQUEST_INFO
 *  \param[in]        num_of_assets       - Number of assets for which the data
 *                                          should be retrieved
 *  \param[in]       retrieval_in_params  - Pointer to the
 *                                              MDM_MDA_IN_METADATA_RETRIEVAL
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
MDM_INT_STATUS MDM_MDA_PCDB_RetrieveMetadata(
                                uintptr_t    client_src_handle,
                                uint32_t*   num_of_assets,
                                void*       retrieval_in_params,
                                void*       retrieval_out_params)
#else
MDM_INT_STATUS MDM_MDA_PCDB_RetrieveMetadata(
                                uint32_t    client_src_handle,
                                uint32_t*   num_of_assets,
                                void*       retrieval_in_params,
                                void*       retrieval_out_params)
#endif /* ENABLE_LP64_SUPPORT */
{
    return(MDM_INT_STATUS_NOT_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_PCDB_PerformRequest
 *****************************************************************************/
 /*!
 *  \brief            This function gives the callback to the CM with proper
 *                    values.
 *
 *  \param[in]        cm_session_handle - CM session handle
 *
 *  \param[in]        cm_callback_ptr   - CM callback that needs to be invoked.
 *
 *  \param[in]        client_src_data   - Contains the Pointer to the request_info
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_PCDB_PerformRequest(
                    uint32_t                     cm_session_handle,
                    MDM_CM_METADATA_CALLBACK     cm_callback_ptr,
                    void*                        client_src_data)
{
    return(MDM_INT_STATUS_NOT_OK);
}

