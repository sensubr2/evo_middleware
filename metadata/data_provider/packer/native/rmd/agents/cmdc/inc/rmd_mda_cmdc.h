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
*  Project Name         : RMD
*  Task/Module Name     : Internal RMD - MDA defines
*  File Name            : rmd_mda_cmdc.h
*  Author               : Pooja S
*  Originated           :
*
*  Description          :  Internal MDA-CMDC Defines
*
*******************************************************************************/
#ifndef __INC_MDA_CMDC_INTERNAL__
#define __INC_MDA_CMDC_INTERNAL__

/*! \file rmd_mda_cmdc.h
 *  \brief  Internal header file for RMD - MDA CMDC component. It provides all the
 *          exposed data structures and interfaces for CM - MDA CMDC inetraction.
 */

#ifdef __cplusplus
extern "C" {
#endif

/*!======================================================*/
/*  ==================Structures =========================*/
/*  ======================================================*/

typedef struct _RMD_MDA_IN_METADATA_RETRIEVAL_INFO_
{
    DP_RMD_Object_Handle *  p_object_handle;
    uint32_t                start_index;
    uint32_t*              num_of_elements;
    DP_RMD_DATA*          p_req_metadata;
} RMD_MDA_IN_METADATA_RETRIEVAL_INFO;

/*!======================================================*/
/*  ==================Internal Functions =========================*/
/*  ======================================================*/
DP_RMD_STATUS RMD_MDA_CMDC_RetrieveAssetObjectCount(
                                                        DP_RMD_Object_Handle         object_handle,
                                                        DP_RMD_RETRIEVAL_TYPE        metadata_retrieval_type,
                                                        DP_RMD_METADATA_PROPERTIES   metadata_prop_type,
                                                        uint32_t                     *p_num_objects);

DP_RMD_STATUS RMD_MDA_CMDC_RetrieveAssetObjectHandles(
                                        DP_RMD_Object_Handle         object_handle,
                                        DP_RMD_RETRIEVAL_TYPE        metadata_retrieval_type,
                                        DP_RMD_METADATA_PROPERTIES   metadata_sub_property,
                                        uint32_t                      start_index,
                                            uint32_t                    *p_num_handle_requested,
                                            DP_RMD_Object_Handle       *p_metadata_sub_handle);

DP_RMD_STATUS RMD_MDA_CMDC_CancelRequest(DP_RMD_Request_Handle request_handle);

DP_RMD_STATUS RMD_MDA_CMDC_DestroyResponse(DP_RMD_Response_Handle response_handle);

DP_RMD_STATUS RMD_MDA_CMDC_DestroyMetadataSet(DP_RMD_MetadataSet_Handle metadata_handle);

DP_RMD_STATUS RMD_MDA_CMDC_DestroyRequest(
                                    DP_RMD_REQUEST_INFO_NODE *  request_node);

/*******************************************************************************
 *
 *  Function Name : RMD_MDA_CMDC_RequestMetaData
 *  Description   : This function initiates the request to CMDC-C for fetching
 *                  rich metadata from CMDC. A callback function will be registered
 *                  with CMDC-C, which gets invoked once CMDC-C fetches the data
 *                  from CMDC server asynchronously.
 *  Parameters    : [in]request_node - request node containing various request
 *                  filter info.
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - when able to initiate request with CMDC.
 *                  DP_RMD_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
extern DP_RMD_STATUS RMD_MDA_CMDC_RequestMetaData(
                                    DP_RMD_REQUEST_INFO_NODE    *request_node
                                   );

extern DP_RMD_STATUS RMD_MDA_CMDC_RetrieveMetadata(
                            RMD_MDA_IN_METADATA_RETRIEVAL_INFO * retrieval_info
                           );

/*******************************************************************************
 *
 *  Function Name : RMD_MDA_CMDCAgentInit
 *  Description   : This function initializes RMD CMDC Agent, which is required
 *                  for fetching rich metadata on-demand from CMDC.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - if CMDC Agent init succesful.
 *                  DP_RMD_STATUS_NOT_OK - incase of failure.
 *
 ******************************************************************************/
extern DP_RMD_STATUS RMD_MDA_CMDCAgentInit(void);

/*******************************************************************************
 *
 *  Function Name : RMD_MDA_CMDC_GetContentInstanceDeliveryData
 *  Description   : This function iterates through list of function pointers
 *                  that are registered for retrieveing various delivery parameters
 *                  of a content. Failure to retrieve a property will break the
 *                  parsing chain.
 *
 *  Parameters    : [in]delivery_obj_hndl - list of object handle of 'deliveries'
 *                  object, received from CMDC-C.
 *                  [in]start_index - start index from which to retrieve.
 *                  [in]num_elements - number fo elements to retrieve from start
 *                  index.
 *                  [in-out]rmd_data - list of properties in which data needs to
 *                  be filled and given back.
 *  Changes       :
 *  Returns       : DP_API_STATUS_OK - always, even when failed to retrieve some
 *                  properties.
 *
 ******************************************************************************/
extern DP_RMD_STATUS RMD_MDA_CMDC_GetContentInstanceDeliveryData(
                                        DP_RMD_Object_Handle    *object_handles,
                                        uint32_t                start_index,
                                        uint32_t                *num_elements,
                                        DP_RMD_DATA             *rmd_data
                                       );

#ifdef __cplusplus
}
#endif

#endif /*! __INC_MDA_CMDC_INTERNAL__ */

