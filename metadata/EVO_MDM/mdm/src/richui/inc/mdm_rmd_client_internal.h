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
*  Task/Module Name     : MDM Rich Metadata Internal Defines & Prototypes
*  File Name            : mdm_rmd_client_interla.h
*  Author               : Mahind PG
*  Originated           : 29/03/2013
*
*  Description          : MDM Rich Metadata Internal Defines & Prototypes
*
*******************************************************************************/
#ifndef __INC_MDM_RMD_CLIENT_INTERNAL__
#define __INC_MDM_RMD_CLIENT_INTERNAL__


/*!==============================================================*/
/*  ==================Defines ===================================*/
/*  =============================================================*/

/*===========================================================================*/
/*========================== Static Function =================================*/
/*===========================================================================*/

#define MDM_INT_EV_METADATA_CANCEL_REQUEST                 (MDM_INT_EV_MDM_BASE + 0x34)
#define MDM_INT_EV_METADATA_DESTROY_REQUEST                (MDM_INT_EV_MDM_BASE + 0x35)

#define MDM_INT_EV_METADATA_DESTROY_RESPONSE               (MDM_INT_EV_MDM_BASE + 0x36)
#define MDM_INT_EV_METADATA_SELF_DESTROY_RESPONSE          (MDM_INT_EV_MDM_BASE + 0x37)
   

typedef struct _MDM_PL_EV_METADATA_CANCEL_REQUEST_
{
    uint32_t request_handle;
} MDM_PL_EV_METADATA_CANCEL_REQUEST;


typedef struct _MDM_PL_EV_METADATA_DESTROY_REQUEST_
{
    uint32_t request_handle;
} MDM_PL_EV_METADATA_DESTROY_REQUEST;

typedef struct _MDM_PL_EV_METADATA_DESTROY_RESPONSE_
{
    uint32_t response_handle;
} MDM_PL_EV_METADATA_DESTROY_RESPONSE;

typedef struct _MDM_PL_EV_METADATA_SELF_DESTROY_RESPONSE_
{
    uint32_t response_handle;
    API_MDM_RETRIEVAL_SOURCE source;
} MDM_PL_EV_METADATA_SELF_DESTROY_RESPONE;


void MDM_RMD_GetMaxRequest(uint32_t *    max_requests_at_time);

MDM_RMD_REQUEST_INFO * MDM_RMD_GetRequestInfoFromSessionHandle(
                                uint32_t                     session_handle);

MDM_INT_STATUS MDM_RMD_VerifyRequestHandle(
                                API_MDM_Request_Handle      request_handle);

void MDM_RMD_ResetRequestInfoSlot(
                                MDM_RMD_REQUEST_INFO *      request_info);

MDM_INT_STATUS MDM_RMD_GetRequestResponseInfoFromResponseHandle(
                                API_MDM_Response_Handle *   response_handle,
                                MDM_RMD_REQUEST_INFO **     ret_request_info,
                                MDM_RMD_RESPONSE_INFO **    ret_response_info,
                                MDM_RMD_RETRIEVAL_MODE      retrival_mode);

MDM_INT_STATUS MDM_RMD_ParseContentIdentifier(
                                uint8_t*                    content_identifier,
                                MDM_RMD_REQUEST_INFO *      request_info);

void MDM_RMD_FreeReconfigureMemory(
                                MDM_RMD_REQUEST_INFO*       request_info);

void MDM_RMD_FreeRePerformCMDCMemory(
                                MDM_RMD_REQUEST_INFO*   request_info);

MDM_INT_STATUS MDM_RMD_CreateMetadataParamsForRMD(
                                MDM_RMD_REQUEST_INFO *      request_info);

MDM_INT_STATUS MDM_RMD_CreateMetaDataParamsForCMDC(
                                MDM_METADATA_INFO *         metadata_params,
                                MDM_RMD_REQUEST_INFO *      request_info);

MDM_INT_STATUS MDM_RMD_CreateMetaDataParamsForMRDVR(
                                MDM_METADATA_INFO *         metadata_params,
                                MDM_RMD_REQUEST_INFO *      request_info);

MDM_INT_STATUS MDM_RMD_CreateMetaDataParamsForPCDB(
                                MDM_METADATA_INFO *         metadata_params,
                                MDM_RMD_REQUEST_INFO *      request_info);

void MDM_RMD_Callback(
                                uint32_t                    session_handle,
                                uint32_t                    client_src_handle,
                                API_MDM_NOTIFY_RESPONSE*    app_response);

MDM_INT_STATUS MDM_RMD_RequestDataSubHandles(
                                API_MDM_Object_Handle         object_handle,
                                MDM_RMD_REQUEST_INFO *        mdm_request_info,
                                API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                                API_MDM_METADATA_PROPERTIES   metadata_property,
                                uint32_t                      start_index,
                                uint32_t                      *p_num_handle_requested,
                                API_MDM_Object_Handle         *p_metadata_sub_handle);

MDM_INT_STATUS MDM_RMD_RequestNumberOfPropertyObject(
                                API_MDM_Object_Handle         object_handle,
                                MDM_RMD_REQUEST_INFO *        mdm_request_info,
                                API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                                API_MDM_METADATA_PROPERTIES   metadata_prop_type,
                                uint32_t                      *p_num_objects);

MDM_INT_STATUS MDM_RMD_RequestRetrieveMetadata(
                                API_MDM_Object_Handle         *object_handle,
                                MDM_RMD_REQUEST_INFO          *mdm_request_info,
                                uint32_t                      start_index,
                                uint32_t                      *p_num_elements,
                                API_MDM_DATA                  *p_data);

MDM_INT_STATUS MDM_RMD_GetMetaDataSetInfoStruct(
                                API_MDM_MetadataSet_Handle      metadata_handle,
                                MDM_CLIENT_METADATA_SET_INFO ** ret_meta_req_info);

MDM_INT_STATUS MDM_RMD_ParseSystemLangString(
                                SYSTEMLANG_ISO639       syslang_handle,
                                uint8_t *               lang_string);

void MDM_RMD_AddDataInResponseInfo(
                                MDM_RMD_REQUEST_INFO*   request_info,
                                MDM_RMD_RESPONSE_INFO*  response_info);

void MDM_RMD_RemoveResponseHandle(
                                MDM_RMD_RESPONSE_INFO * mdm_response_info);

MDM_INT_STATUS MDM_RMD_CacheResponseObjectHandles(
                                MDM_RMD_RESPONSE_INFO *     mdm_response_info,
                                uint32_t                    num_elements,
                                uint32_t *                  res_obj_handle);

MDM_RMD_RESPONSE_INFO * MDM_RMD_GetResponseInfoFromRequestHandle(
                                API_MDM_Request_Handle  request_handle,
                                bool *                  is_response_available);

MDM_RMD_RESPONSE_INFO * MDM_RMD_GetResponseInfoFromSessionHandle(
                                uint32_t              cm_session_handle);

void MDM_RMD_FreeCM_CMDCMemory(
                                API_MDM_RETRIEVAL_SOURCE                mdm_ret_src,
                                MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ * cmdc_req_params);

void MDM_RMD_ResetMRDVRInfoSlot(
                                MRDVR_REQUEST_INFO *  mrdvr_info);

MDM_INT_STATUS MDM_RMD_FreeMRDVRInfoSlot(
                                MRDVR_REQUEST_INFO *  mrdvr_req_info);


#endif /* __INC_MDM_RMD_CLIENT_INTERNAL__ */


