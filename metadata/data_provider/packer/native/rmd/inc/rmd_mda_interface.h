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
*  File Name            : rmd_mda_interface.h
*  Author               : Dharmendra Patel
*  Originated           :
*
*  Description          :  Internal MDA Defines
*
*******************************************************************************/
#ifndef __RMD_MDA_INTERFACE_H__
#define __RMD_MDA_INTERFACE_H__

/*! \file rmd_mda_interface.h
 *  \brief  Internal header file for RMD - MDA component. It provides all the
 *          exposed data structures and interfaces for CM - MDA inetraction.
 */

typedef struct _RMD_CONTENT_DETAIL_
{
    SYSTEMLOCATOR_Handle content_id;
    SYSTEMLOCATOR_Handle content_instance_id;
    void *               other_identifier;
} RMD_CONTENT_DETAIL;

DP_RMD_STATUS RMD_MDA_RetrieveMetaData(_in_ DP_RMD_RETRIEVAL_SOURCE    retrieval_source,
                                            _in_ DP_RMD_Object_Handle*      object_handle,
                                            _in_out_ DP_RMD_DATA *          p_req_metadata,
                                            _in_ ULONG                      start_index,
                                            _in_ ULONG                      num_elements);

DP_RMD_STATUS RMD_MDA_GetDataSetSubHandles(
                    DP_RMD_Object_Handle         object_handle,
                    DP_RMD_RETRIEVAL_TYPE        metadata_retrieval_type,
                    DP_RMD_METADATA_PROPERTIES   metadata_sub_property,
                    uint32_t                      start_index,
                    uint32_t                      *p_num_handle_requested,
                    DP_RMD_Object_Handle         *p_metadata_sub_handle);

DP_RMD_STATUS RMD_MDA_DestroyMetadataSet(
                    DP_RMD_MetadataSet_Handle               metadata_handle,
                    DP_RMD_RETRIEVAL_SOURCE                 mdm_ret_src);

DP_RMD_STATUS RMD_MDA_CancelMetadataRequest(
                                uint32_t                  cm_session_handle,
                                DP_RMD_RETRIEVAL_SOURCE   retrieval_source);

DP_RMD_STATUS RMD_MDA_CreateContentIdentifierForChannel(
                                CU_CONTENT_SOURCE     content_source,
                                SYSTEMLOCATOR_Handle  channel_handle,
                                uint8_t               **content_idenifier);

DP_RMD_STATUS RMD_MDA_DestroyResponse(
                        DP_RMD_RETRIEVAL_SOURCE     retrieval_source,
                        DP_RMD_Response_Handle      response_handle);

DP_RMD_STATUS  RMD_MDA_APIMdmGetNumDataSet(
                                    DP_RMD_Object_Handle         generic_handle,
                                    DP_RMD_RETRIEVAL_TYPE        metadata_retrieval_type,
                                    DP_RMD_METADATA_PROPERTIES   metadata_prop_type,
                                    uint32_t                     *p_num_objects);

DP_RMD_STATUS RMD_MDA_DestroyMetadataRequest(
                                DP_RMD_RETRIEVAL_SOURCE     retrieval_source,
                                DP_RMD_REQUEST_INFO_NODE *  request_node);

/*******************************************************************************
 *
 *  Function Name : RMD_MDA_InitAgent
 *  Description   : This function invokes various agent interface for requesting
 *                  metadata based on agent selectd. Currently supported agent
 *                  is CMDC, in future this shall support local-PVR as well.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - if request to agent is succesful.
 *                  DP_RMD_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
extern DP_RMD_STATUS RMD_MDA_RequestMetadata(
                                DP_RMD_REQUEST_INFO_NODE       *request_node);

/*******************************************************************************
 *
 *  Function Name : RMD_MDA_InitAgent
 *  Description   : This function initializes various agents required for RMD.
 *                  Currently supported agents are CMDC, Local PVR.
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - if atleast one agent init succesful.
 *                  DP_RMD_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
extern DP_RMD_STATUS RMD_MDA_InitAgent(void);

#endif /*! __RMD_MDA_INTERFACE_H__ */

