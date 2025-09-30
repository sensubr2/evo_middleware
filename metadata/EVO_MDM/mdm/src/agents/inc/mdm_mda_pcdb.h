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
*  Task/Module Name     : MDM PCDB Header File
*  File Name            : mdm_mda_pcdb.h
*  Author               : Mahind PG
*  Originated           : 21/11/12
*
*  Description          : This file will have all the defines & function
*                          prototypes for MDM PCDB Metadata Agent.
*
*******************************************************************************/
#ifndef __INC_MDM_MDA_PCDB__
#define __INC_MDM_MDA_PCDB__

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */
/*=======================================================================*/
/*============================ Defines =====================================*/
/*=======================================================================*/

#define MDM_IS_MULTI_COUNT_PCDB_PROPERTY(metadata_prop_type) \
                    ((API_MDM_METADATA_CREDITLIST == metadata_prop_type) || \
                     (API_MDM_METADATA_AUDIO_LANG_LIST == metadata_prop_type) || \
                     (API_MDM_METADATA_SUBTITLE_LANG_LIST == metadata_prop_type) || \
                     (API_MDM_METADATA_CRITICS_REVIEW_LIST == metadata_prop_type) || \
                     (API_MDM_METADATA_AWARDS_LIST == metadata_prop_type) || \
                     (API_MDM_METADATA_MARKETING_MSG == metadata_prop_type) || \
                     (API_MDM_METADATA_KEYWORDS_LIST == metadata_prop_type))


/*=======================================================================*/
/*============================ Enum & Structure ==================================*/
/*=======================================================================*/


/*
 * MDM Retrieve Type for configuring START & STOP the result with PCDB
 */
typedef enum _MDM_PCDB_RETRIEVE_TYPE_
{
    MDM_PCDB_START_RETRIEVE_TYPE,
    MDM_PCDB_STOP_RETRIEVE_TYPE

} MDM_PCDB_RETRIEVE_TYPE;


typedef struct _MDM_MRDVR_REQ_SLOTS_
{
    uint32_t            cm_session_handle;
    uint32_t            response_handle;
} MDM_MRDVR_REQ_SLOTS;

/*=======================================================================*/
/*===================Function Prototypes =========================*/
/*=======================================================================*/

MDM_INT_STATUS MDM_MDA_PCDB_Initialize(void);

MDM_INT_STATUS MDM_MDA_PCDB_CreateClient(void);

MDM_INT_STATUS MDM_MDA_PCDB_CreateSession(void);

MDM_INT_STATUS MDM_MDA_PCDB_GetNumberOfPropertyObjects(
                              void *                 object_in_params,
                              uint32_t *             p_num_objects);

MDM_INT_STATUS MDM_MDA_PCDB_GetDataSetSubHandles(
                              void*                       obj_handle_in_params,
                              uint32_t                    *p_num_handle_requested,
                              API_MDM_Object_Handle       *p_metadata_sub_handle);

MDM_INT_STATUS MDM_MDA_PCDB_PerformRequest(
                              uint32_t                     cm_session_handle,
                              MDM_CM_METADATA_CALLBACK     cm_callback_ptr,
                              void*                        client_src_data);

#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_PCDB_RetrieveMetadata(
                              uintptr_t    client_src_handle,
                              uint32_t*   num_of_assets,
                              void*       retrieval_in_params,
                              void*       retrieval_out_params);
#else
MDM_INT_STATUS MDM_MDA_PCDB_RetrieveMetadata(
                              uint32_t    client_src_handle,
                              uint32_t*   num_of_assets,
                              void*       retrieval_in_params,
                              void*       retrieval_out_params);
#endif /* ENABLE_LP64_SUPPORT */

MDM_INT_STATUS MDM_MDA_PCDB_RetrieveResultForProgID(
                              uint32_t               program_id,
                              MDM_PCDB_RETRIEVE_TYPE pcdb_ret_type);

void MDM_MDA_PCDB_AggregateBaseContentProp(
                              uint32_t *            pcdb_prop_type);

void MDM_MDA_PCDB_AggregateCreditProp(
                              uint32_t *            pcdb_prop_type);


MDM_INT_STATUS MDM_MDA_PCDB_GetUlongValue(
                              uint32_t              program_id,
                              uint32_t              start_index,
                              uint32_t              pcdb_prop_type,
                              uint32_t *            value);

MDM_INT_STATUS MDM_MDA_PCDB_GetUshortValue(
                              uint32_t              program_id,
                              uint32_t              start_index,
                              uint32_t              pcdb_prop_type,
                              uint16_t *            value,
                              bool                  count_flag);

MDM_INT_STATUS MDM_MDA_PCDB_GetBoolValue(
                              uint32_t              program_id,
                              uint32_t              start_index,
                              uint32_t              pcdb_prop_type,
                              bool *                value);

MDM_INT_STATUS MDM_MDA_PCDB_GetUCharValue(
                              uint32_t              program_id,
                              uint32_t              start_index,
                              uint32_t              pcdb_prop_type,
                              uint8_t *             value);

MDM_INT_STATUS MDM_MDA_PCDB_GetSysStringValue(
                              uint32_t              program_id,
                              uint32_t              start_index,
                              uint32_t              pcdb_prop_type,
                              SYSTEMSTRING_Handle * value);

MDM_INT_STATUS MDM_MDA_PCDB_GetStringValue(
                              uint32_t              program_id,
                              uint32_t              start_index,
                              uint32_t              pcdb_prop_type,
                              uint8_t **            value);

MDM_INT_STATUS MDM_MDA_PCDB_GetDataSysStringValue(
                              uint32_t              program_id,
                              uint32_t              start_index,
                              uint32_t              pcdb_prop_type,
                              SYSTEMSTRING_Handle * value,
                              bool                  b_hex_conversion);

MDM_INT_STATUS MDM_MDA_PCDB_GetBaseContentData(
                              API_MDM_Object_Handle   p_object_handle,
                              PCDB_REQUEST_INFO *     pcdb_info,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetContentDelieveryProperty(
                              API_MDM_Object_Handle   p_object_handle,
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetGenreList(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetContentDRMFlags(
                              API_MDM_Object_Handle   p_object_handle,
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetPurchaseInfo(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetBookingType(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetRecordStatus(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetRecordSize(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetLastPlaybackPosition(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetDiskQuotaName(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetProgramID(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetObjectID(
                              uint32_t                program_id,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetPDLAssetID(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetPDLGroupID(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetCreditMetadataList(
                              API_MDM_Object_Handle   p_object_handle,
                              uint32_t                program_id,
                              uint32_t                start_index,
                              uint32_t *              p_num_elements,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetMediaInfo(
                              API_MDM_Object_Handle   p_object_handle,
                              uint32_t                program_id,
                              uint32_t                start_index,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetSysStringMetadatList(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              uint32_t *              p_num_elements,
                              uint32_t                pcdb_prop_type,
                              API_MDM_DATA *          p_data);

MDM_INT_STATUS MDM_MDA_PCDB_GetUCharSysStringValue(
                              uint32_t                program_id,
                              uint32_t                start_index,
                              uint32_t                pcdb_prop_type,
                              SYSTEMSTRING_Handle *   sys_value,
                              bool                    b_hex_conversion);

#endif /* __INC_MDM_MDA_PCDB__ */


