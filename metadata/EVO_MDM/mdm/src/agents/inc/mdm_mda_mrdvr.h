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
*  Task/Module Name     : MDM MRDVR Header File
*  File Name            : mdm_mda_mrdvr.h
*  Author               : Mahind PG
*  Originated           : 21/11/12
*
*  Description          : This file will have all the defines & function
*                          prototypes for MDM MRDVR Metadata Agent.
*
*******************************************************************************/
#ifndef __INC_MDM_MDA_MRDVR__
#define __INC_MDM_MDA_MRDVR__
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */

/*=======================================================================*/
/*============================ Enum & Structures ========================*/
/*=======================================================================*/

typedef struct _MDM_MRDVR_CALLBACK_USERTAG_
{
    uint32_t                    cm_session_handle;
    API_MDM_Response_Handle     mdm_req_handle;
    MDM_RMD_REQUEST_INFO *      request_info;
    MDM_CM_METADATA_CALLBACK    cm_callback_ptr;
} MDM_MRDVR_CALLBACK_USERTAG;

typedef struct _MDM_MRDVR_CALLBACK_INFO_
{
    API_MDM_NOTIFY_RESPONSE *   api_response;       /* Application Callback Structure */
    API_MDM_Response_Handle     response_handle;    /* Response handle from Navigator */
}MDM_MRDVR_CALLBACK_INFO;


/*=======================================================================*/
/*===================Function Prototypes =========================*/
/*=======================================================================*/

MDM_INT_STATUS MDM_MDA_PerformRequestToMRDVR(
                    uint32_t                    cm_session_handle,
                    MDM_CM_METADATA_CALLBACK    cm_callback_ptr,
                    void*                       client_src_data);

MDM_INT_STATUS MDM_MDA_GetNumberOfPropertyObjectsFromMRDVR(
                    void *                      client_src_data,
                    uint32_t *                  p_num_objects);

MDM_INT_STATUS MDM_MDA_GetDataSetSubHandlesFromMRDVR(
                    void*                       obj_handle_in_params,
                    uint32_t                    *p_num_handle_requested,
                    API_MDM_Object_Handle       *p_metadata_sub_handle);

#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_RetrieveMetadataFromMRDVR(
                    uintptr_t                    client_src_handle,
                    uint32_t*                   num_of_assets,
                    void*                       retrieval_in_params,
                    void*                       retrieval_out_params);

MDM_INT_STATUS MDM_MDA_ClearRequestResponseFromMRDVR(
                    uintptr_t                    client_src_handle,
                    MDM_MDA_DESTROY_TYPE        destroy_type);

#else
MDM_INT_STATUS MDM_MDA_RetrieveMetadataFromMRDVR(
                    uint32_t                    client_src_handle,
                    uint32_t*                   num_of_assets,
                    void*                       retrieval_in_params,
                    void*                       retrieval_out_params);

MDM_INT_STATUS MDM_MDA_ClearRequestResponseFromMRDVR(
                    uint32_t                    client_src_handle,
                    MDM_MDA_DESTROY_TYPE        destroy_type);
#endif /* ENABLE_LP64_SUPPORT */
                    
MDM_INT_STATUS MDM_MDA_MRDVR_DestroyResponse(uint32_t response_handle);

#endif /* __INC_MDM_MDA_MRDVR__ */


