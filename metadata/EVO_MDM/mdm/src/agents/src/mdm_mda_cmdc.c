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
*  Task/Module Name     : MDA interface to internal CMDC agent
*  File Name            : mdm_mda_cmdc.c
*  Author               : Pooja S/Mahind PG
*  Originated           :
*  Description          : This file will have all the internal MDM implementation
*                         for CMDC MetaData Agent - Request and Retrieval of data
*                         for Servicelist object and other metadata properties
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* ANSI Includes */
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <stdlib.h>
#include <stdio.h>

#include <nds/xstd.h>

/* CMCF Inc */
#include "system_common.h"
#include "systemtime.h"
#include "systemutil_ctx.h"
#include "systemutil_thread.h"
#include "systemitc_api.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "systemconfig_common.h"
#include "systemconfig.h"
#include "memman_api.h"
#include "systemalarm.h"
#include "diag_log.h"
#include "dbengine_api.h"

#include "sam.h"

/* MDM External Includes */
#include "apiofs.h"
#include "apitype.h"

/* MDM API Includes  */
#include "apimdm.h"

/* External includes */
#include "http_api.h"
#include "content_util.h"
#include "cmdc_api_pb.h"
#include "cmdc_property.h"
#include "cmdc_filter_sort.h"
#include "cmdc_api.h"

/* MDM Internal Includes */
#include "mdm_internal.h"
#include "mdm_interface.h"
#include "mdm_mdxcim_interface.h"
#include "mdm_dbe_sqlite.h"
#include "mdm_cache_mgr.h"
#include "mdm_log.h"
#include "mdm_client_interface.h"
#include "mdm_cache_mgr.h"
#include "mdm_mda_interface.h"
#include "mdm_mda_cmdc.h"
#include "mdm_rmd_client.h"
#include "mdm_rmd_client_internal.h"
#include "mdm_utils.h"
#include "x37_deviceman.h"
#include "mdm_storage.h"
#include "mdm_mda_http.h"
#include "mdm_chl_cm_client.h"


/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/*!============================================================================*/
/*!====================Static Definitions and Macros===========================*/
/*!============================================================================*/

#define MDM_CMDC_MAX_METADATA_PROPERTIES                        (128U)

#define MDM_CMDC_MAX_BASE_CONTENT_METADATA_PROPERTIES           (27U)

#define MDM_CMDC_MAX_CONTENT_DRM_METADATA_PROPERTIES            (9U)

#define MDM_CMDC_MAX_OFFER_DRM_METADATA_PROPERTIES              (10U)

#define MDM_CMDC_MAX_MEDIA_METADATA_PROPERTIES                  (2U)

#define MDM_CMDC_MAX_CREDIT_METADATA_PROPERTIES                 (5U)

#define MDM_CMDC_MAX_CONTENT_DELIVERY_PROPERTIES                (8U)

#define MDM_CMDC_MAX_MATERIAL_PROPERTIES                        (5U)

#define MDM_CMDC_MAX_PARENTAL_RATING_PROPERTIES                 (3U)

#define MDM_MAX_FILTER_PARAMS                                   (128U)

#define MDM_MAX_SORT_PARAMS                                     (2U)

#define MDM_MAX_SORT_ORDER                                      (2U)

#define MDM_MAX_NAME_OBJECTS                                    (128U)

#define MDM_MAX_CLASSIFICATION_PROPERTIES                       (9)

#define MDM_MAX_FILTER_PROPERTIES                               (27 + 1) /* adding 1 to correct the index calculation */

#define MAX_GENRE_BUF_LEN                                       (32)

#define BASE_16                                                 (16)

#define MDM_WILD_CHAR                                           '~'

#define MDM_MAX_ERROR_DESC                                      (10)

#define MDM_MAX_CONTENT_BUF_LEN                                 (32U)

#define MDM_EVENT_REF_PARAMS                                    (4U)

#define MDM_UPID_STRING                                         "upid~"

#define MDM_UPID_STR_LEN                                        5

#define MDM_DVB_STRING                                          "dvb~dvb://"

#define MDA_CMDC_INVALID_TAG                                    (0xFFFF)

#ifndef MDM_MAX_SVC_COUNT_TO_REQUEST
#define MDM_MAX_SVC_COUNT_TO_REQUEST                            (5U)
#endif

#define MDM_CMDC_MAX_CLASSIFICATION_ID_MAP_PROPERTIES           (1U)

#define MDM_CMDC_MAX_CLASSIFICATION_NODE_PROPERTIES             (3U)

#define MDM_MAX_RETRIEVAL_TYPE                                  (12U)


static uint32_t f_mdm_prop_mapped_cmdc_prop[MDM_CMDC_MAX_METADATA_PROPERTIES];

static uint32_t f_mdm_rettype_mapped_rettype[MDM_MAX_RETRIEVAL_TYPE];

static CMDC_API_Filter_Params_t f_mdm_filterprop_mapped_cmdcfilterprop[MDM_MAX_FILTER_PROPERTIES];

static MDM_CMDC_ASSET_INFO* f_mdm_cmdc_asset_info;

static uint32_t f_mdm_cmdc_max_sessions = 0;

static uint32_t f_cmdc_client_handle = API_MDM_INVALID_HANDLE;

static uint32_t f_total_individual_prop = 0U;

static CMDC_API_PB_Sort_Type_t f_mdm_sortparam_mapped_cmdcsortparam[MDM_MAX_SORT_PARAMS];

static CMDC_API_PB_Direction_t f_mdm_sortorder_mapped_cmdcdirection[MDM_MAX_SORT_ORDER];



/*!============================================================================*/
/*!====================Static Functions========================================*/
/*!============================================================================*/

static void MDM_MDA_AggregateCMDCBaseContentProp(uint32_t *cmdc_metatdata_property);

static void MDM_MDA_AggregateCMDCContentDrmProp(uint32_t *cmdc_drm_property);

static void MDM_MDA_AggregateCMDCOfferDrmProp(uint32_t *cmdc_offer_drm_property);

static void MDM_MDA_AggregateCMDCMediaProp(uint32_t *cmdc_media_property);

static void MDM_MDA_AggregateCMDCCreditProp(uint32_t *cmdc_credit_property);

static void MDM_MDA_AggregateCMDCParentalRatingProperties(uint32_t *cmdc_parental_rating_property);

static void MDM_MDA_AggregateCMDCInstanceDeliveryProp(uint32_t *cmdc_instance_delivery_property);

static void MDM_MDA_AggregateCMDCOfferProp(uint32_t *cmdc_offer_property);

static void MDM_MDA_AggregateCMDCBaseClassificationProp(uint32_t *cmdc_classification_property);

static void MDM_MDA_AggregateCMDCMaterialProp(uint32_t *cmdc_material_property);

static void MDM_MDA_AggregateCMDCClassificationIdMapProp(
                                                uint32_t *cmdc_cid_map_property);

static void MDM_MDA_AggregateCMDCClassificationNodeProp(
                                                uint32_t *cmdc_cnode_property);

static MDM_INT_STATUS MDM_MDA_MapMDMMetadataPropToCMDCProp(
                                          uint32_t                    num_of_metadata_prop,
                                          API_MDM_METADATA_PROPERTIES *mdm_metatdata_property,
                                          uint32_t                    *cmdc_metadata_property,
                                          uint32_t                    *num_of_metadata_properties);

#ifdef ENABLE_LP64_SUPPORT
static MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetDetailsForSvcList(
                                          MDM_CMDC_ASSET_INFO*    cmdc_asset_info,
                                          uint32_t*               num_of_assets,
                                          uintptr_t*               data_ptr);
#else
static MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetDetailsForSvcList(
                                          MDM_CMDC_ASSET_INFO*    cmdc_asset_info,
                                          uint32_t*               num_of_assets,
                                          uint32_t*               data_ptr);
#endif /* ENABLE_LP64_SUPPORT */

static void MDM_MDA_ConvertCMDCStatusToMDMStatus(
                                          SYSTEM_STATUS   cmdc_status,
                                          API_MDM_STATUS* mdm_status);

static MDM_INT_STATUS MDM_MDA_CreateMetadataPropertyForCMDC(
                                          uint32_t    num_strings,
                                          uint8_t     **p_metadata_property_name,
                                          uint32_t    num_of_metadata_properties,
                                          uint32_t    *p_cmdc_propIDList);

#ifdef ENABLE_LP64_SUPPORT
static MDM_INT_STATUS MDM_MDA_CMDC_CreateDatasetBasedOnRequestType(
                                          uintptr_t                                user_tag,
                                          MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  asset_info_req_params,
                                          MDM_CMDC_ASSET_INFO_REQ_INFO*           asset_info_details);

static MDM_INT_STATUS MDM_MDA_CMDC_RetrieveDataInfoPtrForTag(
                                          uintptr_t                cmdc_tag,
                                          MDM_CMDC_ASSET_INFO**   cmdc_asset_info);

#else
static MDM_INT_STATUS MDM_MDA_CMDC_CreateDatasetBasedOnRequestType(
                                          uint32_t                                user_tag,
                                          MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  asset_info_req_params,
                                          MDM_CMDC_ASSET_INFO_REQ_INFO*           asset_info_details);

static MDM_INT_STATUS MDM_MDA_CMDC_RetrieveDataInfoPtrForTag(
                                          uint32_t                cmdc_tag,
                                          MDM_CMDC_ASSET_INFO**   cmdc_asset_info);
#endif /* ENABLE_LP64_SUPPORT */

static MDM_INT_STATUS MDM_MDA_RetrieveMetadataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *p_num_elements,
                                          API_MDM_DATA            *p_data);

static bool MDM_CheckIfValidMimeType(
                                          MDM_CMDC_DATA_FOR_SERVICE_LIST* mime_type_info,
                                          SYSTEMSTRING_Handle             mime_type);

static MDM_INT_STATUS MDM_MDA_GetBaseContentDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_GetContentDrmMetaDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_GetParentalRatingInfo(
                            API_MDM_Object_Handle  *        p_object_handle,
                            API_MDM_PARENTAL_RATING_INFO *  parental_rating_data,
                            uint32_t                        parental_rating_prop);

static MDM_INT_STATUS MDM_MDA_GetOfferDrmMetaDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_GetMediaDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_GetCreditMetadataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_GetContentInstanceDeliveryMetadataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);


static MDM_INT_STATUS MDM_MDA_GetBaseOfferMetadataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_GetBaseClassificationMetadataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_GetMaterialMetadataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_CreateMaterialContentIdentifier(
                                          SYSTEMLOCATOR_Handle    content_id_hdl,
                                          SYSTEMLOCATOR_Handle    content_instance_id_hdl,
                                          SYSTEMSTRING_Handle     other_identifier_hdl,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_GetMetadataListFromCMDC(
                                          uint32_t                cmdc_metadata_property,
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_Get64BitMetaDataFromCMDC(
                                          uint32_t                cmdc_metadata_property,
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_RetrieveGenreDataFromString (
                                          SYSTEMSTRING_Handle             *genre_handle,
                                          API_MDM_CONTENT_GENRE_DETAILS   *p_genre_data);

static MDM_INT_STATUS MDM_MDA_GetGenreMetaDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_GetExtendedDescMetaDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_GetStarRatingsMetaDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_GetMetaDataFromCMDC(
                                          uint32_t                cmdc_metadata_property,
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static void MDM_MDA_ConvertCMDCRetrievalTypeToMDMRetrievalType(
                                          CMDC_API_Retrieval_Type_t   cmdc_retrieval_type,
                                          API_MDM_RETRIEVAL_TYPE*     mdm_retrieval_type);

static void MDM_MDA_ConvertCMDCErrorIdToMDMErrorId(
                                          API_MDM_ERROR_ID*   mdm_errorid,
                                          CMDC_API_Error_Id_t cmdc_errorid);

static void MDM_MDA_ConvertHTTPCommErrToMDMStatus(
                                            SYSTEM_STATUS httpStatus,
                                            API_MDM_ERROR_ID*   mdm_errorid);

static void MDM_MDA_ConvertCMDCErrorSourceToMDMErrorSource(
                                          API_MDM_ERROR_SOURCE*   mdm_error_source,
                                          CMDC_API_Error_Source_t cmdc_error_source);

static inline void MDM_MDA_ConvertCMDCBoolToMDMBool(
                                          CMDC_API_Boolean_Type_t cmdc_bool_val,
                                          bool                    *p_mdm_bool_val);

static MDM_INT_STATUS MDM_MDA_CreateContentIdentifierFromLocator(
                                          CU_CONTENT_TYPE     content_type,
                                          void*               content_data,
                                          uint8_t*              content_idenifier);

static MDM_INT_STATUS MDM_MDA_CreateContentLocatorFromContentIdentifier(
                                          CU_GET_CONTENT_REF_TYPE  content_type,
                                          uint8_t*                 content_identifier,
                                          SYSTEMLOCATOR_Handle*    content_handle);

static MDM_INT_STATUS MDM_MDA_CreateContentIdentifierForInstanceDelivery(
                                          API_MDM_CONTENT_DELIVERY_TYPE   delivery_type,
                                          SYSTEMLOCATOR_Handle            instance_handle,
                                          uint8_t*                        content_identifier);

static MDM_INT_STATUS MDM_MDA_CreateContentIdentifierForEventLocator(
                                          MDM_CONTENT_DETAIL    content_detail,
                                          SYSTEMLOCATOR_Handle  channel_handle,
                                          uint32_t              event_id,
                                          uint8_t*              content_idenifier);

static MDM_INT_STATUS MDM_MDA_CMDC_CheckForLinearLinkIdentifier(
                                          uint32_t                        num_filters,
                                          API_MDM_FILTER_CONFIG_PARAMS *  filter_params,
                                          bool *                          b_linearlink_identifier);

static MDM_INT_STATUS MDM_MDA_CreateSysStringForLinearLocalIdentifier(
                                          uint8_t*                 content_identifier,
                                          SYSTEMSTRING_Handle*     content_string_handle);

static MDM_INT_STATUS MDM_MDA_CreateSysStringForLinkIdentifier(
                                          uint8_t*                 content_identifier,
                                          SYSTEMSTRING_Handle*     content_string_handle);

static MDM_INT_STATUS MDM_MDA_CMDC_ConfigureFilterParams(
                                        API_MDM_Request_Handle       request_handle,
                                        uint32_t                     num_filters,
                                        API_MDM_FILTER_CONFIG_PARAMS *p_filter_params);

static MDM_INT_STATUS MDM_MDA_GetOOBMetaDataFromCMDC(
                                          uint32_t                  cmdc_metadata_property,
                                          API_MDM_Object_Handle*    p_object_handle,
                                          uint32_t                  start_index,
                                          uint32_t*                 num_elements,
                                          API_MDM_DATA*             p_data);

#ifdef ENABLE_LP64_SUPPORT
static MDM_INT_STATUS MDM_MDA_CMDC_ConfigureParamsAndPerformRequest(
                                uintptr_t                                user_tag,
                                bool                                    create_property_collection,
                                MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  asset_info_req,
                                MDM_CMDC_ASSET_INFO_REQ_INFO*           asset_info_details);
#else
static MDM_INT_STATUS MDM_MDA_CMDC_ConfigureParamsAndPerformRequest(
                                          uint32_t                                user_tag,
                                          bool                                    create_property_collection,
                                          MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  asset_info_req,
                                          MDM_CMDC_ASSET_INFO_REQ_INFO*           asset_info_details);
#endif /* ENABLE_LP64_SUPPORT */

void MDM_MDA_CMDC_Callback(CMDC_API_Notify_Response_t *response);

static MDM_INT_STATUS MDM_MDA_CMDC_DestroyCMDCRequest(
                                    API_MDM_Request_Handle request_handle);

static void MDM_MDA_ConvertCMDCDeliveryTypeToMDMDeliveryType(
                                          uint32_t* cmdc_delivery_type,
                                          API_MDM_CONTENT_DELIVERY_TYPE* mdm_delivery_type);

static MDM_INT_STATUS MDM_MDA_GetClassificationIdMapFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static MDM_INT_STATUS MDM_MDA_GetClassificationNodeFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data);

static void MDM_MDA_SetServiceMediaServerCommParams(
                                        API_MDM_Request_Handle request_handle);

/******************************************************************************
 *  Function Name : MDM_MDA_MapMDMPropertiesToCMDCProperties
 *****************************************************************************/
 /*!
 *  \brief            Mapping the MDM properties with CMDC
 *
 *  \param[out]       None
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_MDA_MapMDMPropertiesToCMDCProperties()
{
    MDM_DECLARE_FUNCTION("MDM_MDA_MapMDMPropertiesToCMDCProperties");
    MDM_LOG_FN_ENTRY();

    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_SYNOPSIS]                      = CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_SHORT_SYNOPSIS]                = CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_LONG_SYNOPSIS]                 = CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_MARKETING_MSG]                 = CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_BROADCASTER]                   = CMDC_API_PROPERTY_CONTENT_S_BROADCASTER;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_SUBTITLE_LANG_LIST]            = CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_KEYWORDS_LIST]                 = CMDC_API_PROPERTY_CONTENT_S_KEYWORDS;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_AWARDS_LIST]                   = CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CRITICS_REVIEW_LIST]           = CMDC_API_PROPERTY_CONTENT_S_CRITICS_REVIEW;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_COPY_PROTECTION]               = CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_HDCP]                          = CMDC_API_PROPERTY_CONTENT_B_HDCP;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_MACROVISION]                   = CMDC_API_PROPERTY_CONTENT_B_MACRO_VISION;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_AUDIO_LANG_LIST]               = CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_DRM_FLAGS]                     = CMDC_API_PROPERTY_CONTENT_OBJECT_NDS_DRM_ATTRIBUTES;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_AUDIO_DECRIPTION]              = CMDC_API_PROPERTY_CONTENT_B_AUDIO_DESCRIPTION;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CREDIT_MEDIALIST]              = CMDC_API_PROPERTY_CREDIT_OBJECT_MEDIA;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_SCORE]                         = CMDC_API_PROPERTY_CONTENT_I_SCORE;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_LOCATOR]                       = CMDC_API_PROPERTY_CONTENT_S_LOCATOR;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CONTENT_ID_EXPIRY]             = CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_SERIES_ID_EXPIRY]              = CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_MIXSOURCE]                     = CMDC_API_PROPERTY_CONTENT_B_MIX_SOURCE;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_MIXCONTENTID]                  = CMDC_API_PROPERTY_CONTENT_B_MIX_CONTENT_ID;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CREDITLIST]                    = CMDC_API_PROPERTY_CONTENT_OBJECT_CREDIT;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_MEDIA_INFO_LIST]               = CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_COLLAPSING_LOCATOR]            = CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_GENRE_LIST]                    = CMDC_API_PROPERTY_CONTENT_S_GENRE;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_RELATED_MATERIAL_LIST]         = CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_ORDERNUM]                      = CMDC_API_PROPERTY_CONTENT_I_ORDER_NUM;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_SUBTITLE_HOH]                  = CMDC_API_PROPERTY_CONTENT_B_HOH_SUBTITLE;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CONTENT_USAGE]                 = CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY]     = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_BASE_OFFER]                    = CMDC_API_PROPERTY_OFFER_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_OFFER_FECM]                    = CMDC_API_PROPERTY_OFFER_S_OFFER_PAYLOAD;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_BASE_CLASSIFICATION]           = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CLASSIFICATION_DESCRIPTION]    = CMDC_API_PROPERTY_CLASSIFICATION_S_DESCRIPTION;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CLASSIFICATION_SOFT_KEY_NAME]  = CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_OFFER_DRM_FLAGS]               = CMDC_API_PROPERTY_OFFER_OBJECT_NDS_DRM_ATTRIBUTES;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_OFFER_FECM_LENGTH]             = CMDC_API_PROPERTY_OFFER_I_OFFER_PAYLOAD_SIZE;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CONTENT_URI]                   = CMDC_API_PROPERTY_CONTENT_S_URI;

    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CLASSIFICATION_ID]             = CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CLASSIFICATION_NUM_OF_CONTENTS] = CMDC_API_PROPERTY_CLASSIFICATION_I_NUMOFCONTENT;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CLASSIFICATION_LEAF_INFORMATION]  = CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CATALOGUE_ID]                  = CMDC_API_PROPERTY_CATALOGUE_ID_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CLASSIFICATION_ROOT_TYPE]      = CMDC_API_PROPERTY_CLASSIFICATION_S_ROOT_TYPE;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_EXTENDED_DESCRIPTION]          = CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_DESCRIPTION;

    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_OFFER_NAME]                    = CMDC_API_PROPERTY_OFFER_S_NAME;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_OFFER_PRIORITY]                = CMDC_API_PROPERTY_OFFER_I_PRIORITY;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS]   = CMDC_API_PROPERTY_CONTENT_S_CLASSIFICATION_KEY;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CLASSIFICATION_OBJECT]         = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_CLASSIFICATION;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_ONDEMAND_SERVER_OBJECT]        = CMDC_API_PROPERTY_ON_DEMAND_SERVER_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_ONDEMAND_OOB_CONFIG_SERVER]    = CMDC_API_PROPERTY_OOB_CONFIG_OBJECT_ON_DEMAND_SERVER;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_SERVICE_OBJECT]                = CMDC_API_PROPERTY_SERVICE_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_VOD_ASSET_PROVIDER_NAME]       = CMDC_API_PROPERTY_CONTENT_S_PROVIDER;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_OFFER_LASTBUY_DATETIME]        = CMDC_API_PROPERTY_OFFER_SYSTIME_LASTBUY_DATETIME;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CLASSIFICATION_ID_MAP]         = CMDC_API_PROPERTY_CLASSIFICATION_ID_MAPPING_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_CLASSIFICATION_NODE]           = CMDC_API_PROPERTY_CLASSIFICATION_ID_MAPPING_OBJECT_NODE_MAPPING;

    f_mdm_prop_mapped_cmdc_prop[API_MDM_METADATA_STAR_RATINGS]                  = CMDC_API_PROPERTY_CONTENT_OBJECT_STAR_RATINGS;

    f_total_individual_prop = (uint32_t)API_MDM_METADATA_STAR_RATINGS;

   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MapMDMRetrievalTypeToCMDCRetrievalType
 *****************************************************************************/
 /*!
 *  \brief            Mapping MDM Retrieval types with CMDC
 *
 *  \param            None
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_MDA_MapMDMRetrievalTypeToCMDCRetrievalType(void)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_MapMDMRetrievalTypeToCMDCRetrievalType");
    MDM_LOG_FN_ENTRY();

    f_mdm_rettype_mapped_rettype[API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL]
                            = (uint32_t)CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL;
    f_mdm_rettype_mapped_rettype[API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY]
                            = (uint32_t)CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;
    f_mdm_rettype_mapped_rettype[API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL]
                            = (uint32_t)CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL;
    f_mdm_rettype_mapped_rettype[API_MDM_RETRIEVAL_TYPE_CONTENT_DELIVERY]
                            = (uint32_t)CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY;
    f_mdm_rettype_mapped_rettype[API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER]
                            = (uint32_t)CMDC_API_RETRIEVAL_TYPE_OFFER_PROPERTIES;
    f_mdm_rettype_mapped_rettype[API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER_LIST]
                            = (uint32_t)CMDC_API_RETRIEVAL_TYPE_CONTENT_OFFER_LIST;
    f_mdm_rettype_mapped_rettype[API_MDM_RETRIEVAL_TYPE_CATALOGUE_ID]
                            = (uint32_t)CMDC_API_RETRIEVAL_TYPE_CATALOGUE;
    f_mdm_rettype_mapped_rettype[API_MDM_RETRIEVAL_TYPE_CONTENT_LIST]
                            = (uint32_t)CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
    f_mdm_rettype_mapped_rettype[API_MDM_RETRIEVAL_TYPE_SERVICE_LIST]
                            = (uint32_t)CMDC_API_RETRIEVAL_TYPE_SERVICE_LIST;
    f_mdm_rettype_mapped_rettype[API_MDM_RETRIEVAL_TYPE_OOB_TUNNEL]
                            = (uint32_t)CMDC_API_RETRIEVAL_TYPE_OOB_TUNNEL;
    f_mdm_rettype_mapped_rettype[API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_ID_LOOKUP]
                            = (uint32_t)CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_ID_LOOKUP;
    f_mdm_rettype_mapped_rettype[API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH]
                            = (uint32_t)CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MapMDMFilterPropToCMDCFilterProp
 *****************************************************************************/
 /*!
 *  \brief            Mapping the MDM filter properties to CMDC Filter prop
 *
 *  \param[out]       None
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_MDA_MapMDMFilterPropToCMDCFilterProp()
{
    MDM_DECLARE_FUNCTION("MDM_MDA_MapMDMFilterPropToCMDCFilterProp");
    MDM_LOG_FN_ENTRY();

    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_CONTENT_ID]
                                                    = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_CONTENT_INSTANCE_ID]
                                                    = CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_OFFER_ID]
                                                    = CMDC_API_FILTER_I_OFFER_ID;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_GROUP_ID]
                                                    = CMDC_API_FILTER_SYSLOC_CONTENT_GROUP_ID;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_LANGUAGE]
                                                    = CMDC_API_FILTER_SYSLNG_LANGUAGE;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_CURRENCY]
                                                    = CMDC_API_FILTER_S_CURRENCY;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_CA_SYSTEMID]
                                                    = CMDC_API_FILTER_I_CA_SYSTEM_ID;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_CLASSIFICATION_ID]
                                                    = CMDC_API_FILTER_SYSLOC_PARENT_CLASSIFICATION_ID;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_SKIP_INDEX]
                                                    = CMDC_API_FILTER_I_SKIP_INDEX;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_COUNT]
                                                    = CMDC_API_FILTER_I_COUNT;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_LOCATOR]
                                                    = CMDC_API_FILTER_S_LOCATOR;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_ADULT_FLAG]
                                                    = CMDC_API_FILTER_B_ADULT;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_PARENTALRATING]
                                                    = CMDC_API_FILTER_I_PARENTAL_RATING;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_CATALOGUE_ID]
                                                    = CMDC_API_FILTER_S_CATALOGUE_ID;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_EXPAND_LEVELS]
                                                    = CMDC_API_FILTER_I_EXPANDED;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_PROFILE_ID]
                                                    = CMDC_API_FILTER_S_PROFILE_ID;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_REGION_ID]
                                                    = CMDC_API_FILTER_S_REGION_ID;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_CLASSIFICATION_KEY]
                                                    = CMDC_API_FILTER_S_CLASSIFICATION_KEY;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_VERSION]
                                                    = CMDC_API_FILTER_S_VERSION;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_OTHER_IDENTIFIER]
                                                    = CMDC_API_FILTER_S_OTHER_IDENTIFIER;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_CLASSIFICATION_TYPE]
                                                    = CMDC_API_FILTER_I_CLASSIFICATION_TYPE;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_IS_PURCHASABLE]
                                                    = CMDC_API_FILTER_B_IS_PURCHASABLE;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_LOCATION_ID]
                                                    = CMDC_API_FILTER_S_LOCATION_ID;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_STRING]
                                                    = CMDC_API_FILTER_S_CLASSIFICATION_SEARCH;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_FIELD]
                                                    = CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_FIELD_TYPE;
    f_mdm_filterprop_mapped_cmdcfilterprop[API_MDM_FILTER_TYPE_CLASSIFICATION_SEARCH_PREFIX]
                                                    = CMDC_API_FILTER_I_CLASSIFICATION_SEARCH_PREFIX_MATCH_TYPE;
    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_Init
 *****************************************************************************/
 /*!
 *  \brief            This function is used to initialise CMDC and internal MDM
 *                    structures for the Asset Info
 *
 *  \param[in]        num_of_cmdc_clients  -  Number of features requiring CMDC as source
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_Init(uint32_t num_of_cmdc_clients)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t count = 0;
    SYSTEM_STATUS           system_status    = CMDC_API_STATUS_FAILED;
    static bool             init_complete    = false;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_Init");
    MDM_LOG_FN_ENTRY();

    do
    {
        if (!init_complete)
        {
            /* Initialising CMDC */
            system_status = CMDC_API_PB_Init();
            if(CMDC_API_STATUS_OK != system_status)
            {
                MDM_LOG_FATAL(("Failed To Init CMDC  - status 0x%X",system_status));
                break;
            }

            /* Registering Client with CMDC */
            system_status = CMDC_API_Register_Client(
                               (char *)MDM_COMPONENT_NAME,
                               &f_cmdc_client_handle);
            if(CMDC_API_STATUS_OK != system_status)
            {
                MDM_LOG_FATAL(("Failed To Register client with CMDC  - status 0x%X",system_status));
                break;
            }

            init_complete = true;

            f_mdm_cmdc_max_sessions = num_of_cmdc_clients;

            /* Allocate memory for the data structure per session(feature) for CMDC */
            mdm_status = MDM_CTRL_AllocateMemory(
                                                (num_of_cmdc_clients *
                                                sizeof(MDM_CMDC_ASSET_INFO)),
                                                (void **)&f_mdm_cmdc_asset_info);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_FATAL(("Failed To allocate mem for Internal Data Struct for size 0x%X",
                                (num_of_cmdc_clients * sizeof(MDM_CMDC_ASSET_INFO))));
                break;
            }

            MDM_LOG_INFO1(("Internal Data Struct: Size is %u req %u Total size req %u",
                            sizeof(MDM_CMDC_ASSET_INFO),
                            num_of_cmdc_clients,
                            (num_of_cmdc_clients * sizeof(MDM_CMDC_ASSET_INFO))));

            /* Initialise the data structure */
            for(count = 0; count < num_of_cmdc_clients; count++)
            {
                MDM_LOG_INFO1(("Init data ptr 0x%X",&f_mdm_cmdc_asset_info[count]));
                f_mdm_cmdc_asset_info[count].cmdc_data_tag = MDA_CMDC_INVALID_TAG;
                f_mdm_cmdc_asset_info[count].cm_session_handle = MDA_CMDC_INVALID_TAG;
                f_mdm_cmdc_asset_info[count].file_status_callbk = NULL;
                f_mdm_cmdc_asset_info[count].asset_info_acq_status = MDM_ASSET_INFO_ACQ_STATUS_IDLE;
                f_mdm_cmdc_asset_info[count].asset_info_req_params = NULL;

                memset(&f_mdm_cmdc_asset_info[count].asset_info_req_info, 0, sizeof(MDM_CMDC_ASSET_INFO_REQ_INFO));
                f_mdm_cmdc_asset_info[count].asset_info_req_info.metadata_handle = API_MDM_INVALID_HANDLE;
            }

            mdm_status = MDM_INT_STATUS_OK;
        }

    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}



/******************************************************************************
 *  Function Name : MDM_MDA_RegisterClientInfoToCMDC
 *****************************************************************************/
 /*!
 *  \brief            Registering of the client info with CMDC
 *
 *  \param[in]        client_info - client information to be registered with
 *                                  CMDC
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_RegisterClientInfoToCMDC(API_MDM_CLIENT_INFO client_info)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;

    MDM_DECLARE_FUNCTION("MDM_MDA_RegisterClientInfoToCMDC");
    MDM_LOG_FN_ENTRY();

   system_status = CMDC_API_PB_SetClientInfo(
                                       client_info.stb_id,
                                       client_info.household_id);

    if(CMDC_API_STATUS_OK == system_status)
    {
        mdm_status = MDM_INT_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_AggregateCMDCBaseContentProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Base content properties
 *
 *  \param[out]       mdm_metatdata_property  - MDM Base content metadata property
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateCMDCBaseContentProp(uint32_t *cmdc_metatdata_property)
{
   uint16_t count = 0U;
   MDM_DECLARE_FUNCTION("MDM_MDA_AggregateCMDCBaseContentProp");
   MDM_LOG_FN_ENTRY();

   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_S_PRODUCTION_LOCATION;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_S_TITLE;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_TYPE;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_SOURCE;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_DURATION;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_SYSTIME_END_AVAILABILITY;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_SERIES_ID;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_I_STAR_RATING;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_B_CATCH_UP;
   cmdc_metatdata_property[count++] = CMDC_API_PROPERTY_CONTENT_B_ADULT;

   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_AggregateCMDCContentDrmProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the CMDC Content DRM Properties
 *
 *  \param[out]       cmdc_drm_property  - MDM DRM metadata property
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateCMDCContentDrmProp(uint32_t *cmdc_drm_property)
{
   MDM_DECLARE_FUNCTION("MDM_MDA_AggregateCMDCContentDrmProp");
   MDM_LOG_FN_ENTRY();

   cmdc_drm_property[0] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV;
   cmdc_drm_property[1] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV;
   cmdc_drm_property[2] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION;
   cmdc_drm_property[3] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE;
   cmdc_drm_property[4] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE;
   cmdc_drm_property[5] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL;
   cmdc_drm_property[6] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_ISU;
   cmdc_drm_property[7] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_LAST_OFFER_ENDDATETIME;
   cmdc_drm_property[8] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION;

   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_AggregateCMDCOfferDrmProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the CMDC Offer DRM Properties
 *
 *  \param[out]       cmdc_offer_drm_property  - MDM DRM metadata property
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateCMDCOfferDrmProp(uint32_t *cmdc_offer_drm_property)
{
   MDM_DECLARE_FUNCTION("MDM_MDA_AggregateCMDCOfferDrmProp");
   MDM_LOG_FN_ENTRY();

   cmdc_offer_drm_property[0] = CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_IPPV;
   cmdc_offer_drm_property[1] = CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_OPPV;
   cmdc_offer_drm_property[2] = CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION;
   cmdc_offer_drm_property[3] = CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_DRM_FREE;
   cmdc_offer_drm_property[4] = CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_HAS_FECM;
   cmdc_offer_drm_property[5] = CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE;
   cmdc_offer_drm_property[6] = CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL;
   cmdc_offer_drm_property[7] = CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_ISU;
   cmdc_offer_drm_property[8] = CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_BUNDLE;
   cmdc_offer_drm_property[9] = CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION;

   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_AggregateCMDCMediaProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Media properties
 *
 *  \param[out]       cmdc_media_property  - CMDC Media propert list
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateCMDCMediaProp(uint32_t *cmdc_media_property)
{
   MDM_DECLARE_FUNCTION("MDM_MDA_AggregateCMDCMediaProp");
   MDM_LOG_FN_ENTRY();

   cmdc_media_property[0] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
   cmdc_media_property[1] = CMDC_API_PROPERTY_MEDIA_S_URI;

   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_AggregateCMDCCreditProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Credit properties
 *
 *  \param[out]       cmdc_credit_property  - CMDC Credit propert list
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateCMDCCreditProp(uint32_t *cmdc_credit_property)
{
   uint16_t count = 0U;

   MDM_DECLARE_FUNCTION("MDM_MDA_AggregateCMDCCreditProp");
   MDM_LOG_FN_ENTRY();

   cmdc_credit_property[count++] = CMDC_API_PROPERTY_CREDIT_I_CLASSIFICATION;
   cmdc_credit_property[count++] = CMDC_API_PROPERTY_CREDIT_S_PERSON_TITLE;
   cmdc_credit_property[count++] = CMDC_API_PROPERTY_CREDIT_S_PERSON_GIVEN_NAME;
   cmdc_credit_property[count++] = CMDC_API_PROPERTY_CREDIT_S_PERSON_FAMILY_NAME;
   cmdc_credit_property[count++] = CMDC_API_PROPERTY_CREDIT_S_ORGANISATION;

   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_AggregateCMDCParentalRatingProperties
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the parental rating properties
 *
 *  \param[out]       cmdc_parental_rating_property  - CMDC Parental Rating property list
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateCMDCParentalRatingProperties(uint32_t *cmdc_parental_rating_property)
{
   uint16_t count = 0U;

   MDM_DECLARE_FUNCTION("MDM_MDA_AggregateCMDCParentalRatingProperties");
   MDM_LOG_FN_ENTRY();

   cmdc_parental_rating_property[count++] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME;
   cmdc_parental_rating_property[count++] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING;
   cmdc_parental_rating_property[count++] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_ADVISORIES;

   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_AggregateCMDCInstanceDeliveryProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the content instance delivery properties
 *
 *  \param[out]       cmdc_instance_delivery_property  - CMDC instance property list
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateCMDCInstanceDeliveryProp(uint32_t *cmdc_instance_delivery_property)
{
   uint16_t count = 0U;

   MDM_DECLARE_FUNCTION("MDM_MDA_AggregateCMDCInstanceDeliveryProp");
   MDM_LOG_FN_ENTRY();

   cmdc_instance_delivery_property[count++] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_SYSLOC_INSTANCE_ID;
   cmdc_instance_delivery_property[count++] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_URI;
   cmdc_instance_delivery_property[count++] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE;
   cmdc_instance_delivery_property[count++] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_PHYSICAL_CONTENT_ID;
   cmdc_instance_delivery_property[count++] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_KEY_FILE_URL;
   cmdc_instance_delivery_property[count++] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I64_FILE_SIZE;
   cmdc_instance_delivery_property[count++] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_DRM_TOKEN;
   cmdc_instance_delivery_property[count++] = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_B_DRM_FREE;

   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_AggregateCMDCOfferProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the web key properties
 *
 *  \param[out]       cmdc_offer_property  - CMDC offer property list
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateCMDCOfferProp(uint32_t *cmdc_offer_property)
{
   uint16_t count = 0U;

   MDM_DECLARE_FUNCTION("MDM_MDA_AggregateCMDCOfferProp");
   MDM_LOG_FN_ENTRY();

   cmdc_offer_property[count++] = CMDC_API_PROPERTY_OFFER_I_ID;
   cmdc_offer_property[count++] = CMDC_API_PROPERTY_OFFER_SYSTIME_START_DATETIME;
   cmdc_offer_property[count++] = CMDC_API_PROPERTY_OFFER_SYSTIME_EXPIRY_DATETIME;
   cmdc_offer_property[count++] = CMDC_API_PROPERTY_OFFER_I_PLANNER_RETENTION_DAYS;
   cmdc_offer_property[count++] = CMDC_API_PROPERTY_OFFER_S_DESCRIPTION;

   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_AggregateCMDCBaseClassificationProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the classification properties
 *
 *  \param[out]       cmdc_classification_property  - CMDC classification property list
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateCMDCBaseClassificationProp(uint32_t *cmdc_classification_property)
{
   uint16_t count = 0U;

   MDM_DECLARE_FUNCTION("MDM_MDA_AggregateCMDCBaseClassificationProp");
   MDM_LOG_FN_ENTRY();

   cmdc_classification_property[count++] = CMDC_API_PROPERTY_CLASSIFICATION_S_NAME;
   cmdc_classification_property[count++] = CMDC_API_PROPERTY_CLASSIFICATION_S_KEY;
   cmdc_classification_property[count++] = CMDC_API_PROPERTY_CLASSIFICATION_S_SHORT_NAME;
   cmdc_classification_property[count++] = CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE;
   cmdc_classification_property[count++] = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_EXTENDED_PARENTAL_RATING;
   cmdc_classification_property[count++] = CMDC_API_PROPERTY_CLASSIFICATION_B_ADULT;
   cmdc_classification_property[count++] = CMDC_API_PROPERTY_CLASSIFICATION_B_HIDDEN;
   cmdc_classification_property[count++] = CMDC_API_PROPERTY_CLASSIFICATION_B_DEFAULT;
   cmdc_classification_property[count++] = CMDC_API_PROPERTY_CLASSIFICATION_S_RENG_ATTRIBUTES;


   //TBD: CMD needs to add shortname
   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_AggregateCMDCMaterialProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the material properties
 *
 *  \param[out]       cmdc_material_property  - CMDC material property list
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateCMDCMaterialProp(uint32_t *cmdc_material_property)
{
   uint16_t count = 0U;

   MDM_DECLARE_FUNCTION("MDM_MDA_AggregateCMDCMaterialProp");
   MDM_LOG_FN_ENTRY();

   cmdc_material_property[count++] = CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE;
   cmdc_material_property[count++] = CMDC_API_PROPERTY_MATERIAL_I_TYPE;
   cmdc_material_property[count++] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID;
   cmdc_material_property[count++] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID;
   cmdc_material_property[count++] = CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER;

   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_AggregateCMDCClassificationIdMapProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the classification ID map properites
 *
 *  \param[out]       cmdc_cid_map_property  - CMDC classification ID map 
 *                    property
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateCMDCClassificationIdMapProp(
                                                uint32_t *cmdc_cid_map_property)
{
   uint16_t count = 0U;

   MDM_DECLARE_FUNCTION("MDM_MDA_AggregateCMDCClassificationIdMapProp");
   MDM_LOG_FN_ENTRY();

   cmdc_cid_map_property[count] = CMDC_API_PROPERTY_CLASSIFICATION_ID_MAPPING_S_CLASSIFICATION_KEY;

   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_AggregateCMDCClassificationNodeProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the classification node properites
 *
 *  \param[out]       cmdc_cnode_property  - CMDC clasification node 
 *                    property
 *
 *  \return           None
 *
 *****************************************************************************/
static void MDM_MDA_AggregateCMDCClassificationNodeProp(
                                                uint32_t *cmdc_cnode_property)
{
   uint16_t count = 0U;

   MDM_DECLARE_FUNCTION("MDM_MDA_AggregateCMDCClassificationNodeProp");
   MDM_LOG_FN_ENTRY();

   cmdc_cnode_property[count++] = CMDC_API_PROPERTY_NODE_MAPPING_SYSLOC_CLASSIFICATION_ID;
   cmdc_cnode_property[count++] = CMDC_API_PROPERTY_NODE_MAPPING_S_PATH;
   cmdc_cnode_property[count++] = CMDC_API_PROPERTY_NODE_MAPPING_S_NODE_ID_PATH;

   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_MapMDMSortParamToCMDCSortParam
 *****************************************************************************/
 /*!
 *  \brief            Mapping the MDM Sort params to CMDC sort params
 *
 *  \param[out]       None
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_MDA_MapMDMSortParamToCMDCSortParam(void)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_MapMDMSortParamToCMDCSortParam");
    MDM_LOG_FN_ENTRY();

    f_mdm_sortparam_mapped_cmdcsortparam[API_MDM_SORT_TYPE_PRIORITY]
                                                    = CMDC_API_PB_SORT_TYPE_PRIORITY;
    f_mdm_sortparam_mapped_cmdcsortparam[API_MDM_SORT_TYPE_EXPIRY_DATE_TIME]
                                                    = CMDC_API_PB_SORT_TYPE_EXPIRY_DATE_TIME;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_MapMDMSortOrderToCMDCSortDirection
 *****************************************************************************/
 /*!
 *  \brief            Mapping the MDM Sort Order to CMDC Sotr direction
 *
 *  \param[out]       None
 *
 *  \return           None
 *
 *****************************************************************************/
void MDM_MDA_MapMDMSortOrderToCMDCSortDirection(void)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_MapMDMSortOrderToCMDCSortDirection");
    MDM_LOG_FN_ENTRY();

    f_mdm_sortorder_mapped_cmdcdirection[API_MDM_SORT_ORDER_ASCENDING]
                                                    = CMDC_API_PB_DIRECTION_FORWARD;
    f_mdm_sortorder_mapped_cmdcdirection[API_MDM_SORT_ORDER_DESCENDING]
                                                    = CMDC_API_PB_DIRECTION_BACKWARD;

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_ConvertCMDCStatusToMDMStatus
 *****************************************************************************/
 /*!
 *  \brief            This function is used to convert CMDC status to MDM
 *                    status
 *
 *  \param[in]        cmdc_status  -  cmdc status
 *
 *  \param[out]       mdm_status  -  mdm status
 *
 *****************************************************************************/
static void MDM_MDA_ConvertCMDCStatusToMDMStatus(
                                                SYSTEM_STATUS   cmdc_status,
                                                API_MDM_STATUS* mdm_status)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_ConvertCMDCStatusToMDMStatus");
    MDM_LOG_FN_ENTRY();

    switch(cmdc_status)
    {
        case CMDC_API_STATUS_OK:
        {
            *mdm_status = API_MDM_STATUS_OK;
        }
        break;

        case CMDC_API_STATUS_INVALID_PARAMETER:
        {
            *mdm_status = API_MDM_STATUS_INVALID_PARAMETER;
        }
        break;

        case CMDC_API_STATUS_NOT_SUPPORTED:
        {
            *mdm_status = API_MDM_STATUS_NOT_SUPPORTED;
        }
        break;

        case CMDC_API_STATUS_TIMEOUT:
        {
            *mdm_status = API_MDM_STATUS_TIMEOUT;
        }
        break;

        case CMDC_API_STATUS_FAILED:
        {
            *mdm_status = API_MDM_STATUS_NOT_OK;
        }
        break;

        case CMDC_API_STATUS_PARTIAL:
        {
            *mdm_status = API_MDM_STATUS_PARTIAL;
        }
        break;

        case CMDC_API_STATUS_REQUEST_IN_PROGRESS:
        {
            *mdm_status = API_MDM_STATUS_REQUEST_IN_PROGRESS;
        }
        break;

        case CMDC_API_STATUS_MEMORY_UNAVAILABLE:
        {
            *mdm_status = API_MDM_STATUS_MEMORY_UNAVAILABLE;
        }
        break;

        case CMDC_API_STATUS_PARSER_ERROR:
        {
            *mdm_status = API_MDM_STATUS_PARSER_ERROR;
        }
        break;

        case CMDC_API_STATUS_HTTP_COMM_ERROR:
        {
            *mdm_status = API_MDM_STATUS_HTTP_COMM_ERROR;
        }
        break;

        case CMDC_API_STATUS_SERVER_ERROR:
        {
            *mdm_status = API_MDM_STATUS_SERVER_ERROR;
        }
        break;

        case CMDC_API_STATUS_UNAVAILABLE:
        {
            *mdm_status = API_MDM_STATUS_UNAVAILABLE;
        }
        break;  
        
        default:
        {
            /* Default Status should be NOT_OK */
            *mdm_status = API_MDM_STATUS_NOT_OK;
            MDM_LOG_ERROR(("Invalid Status 0x%X", cmdc_status));
        }
        break;
    }

    MDM_LOG_INFO1(("Status: CMDC[0x%X] MDM[0x%X]", cmdc_status, *mdm_status));
    
    MDM_LOG_FN_EXIT((MDM_INT_STATUS_OK));
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_Callback
 *****************************************************************************/
 /*!
 *  \brief            Once the CMDC server response is available, this callback will be
 *                    invoked.
 *
 *  \param[in]        response -> reference will hold the status of request
 *                                response handle,no of response
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
void MDM_MDA_CMDC_Callback(CMDC_API_Notify_Response_t *response)
{
    API_MDM_STATUS                      mdm_status = API_MDM_STATUS_NOT_OK;
    SYSTEM_STATUS                       system_status = CMDC_API_STATUS_FAILED;
    MDM_INT_STATUS                      mdm_int_status = MDM_INT_STATUS_NOT_OK;
    MDM_CMDC_ASSET_INFO*                asset_info_user_tag;
    SYSTEMSTRING_Handle                 error_desc_handle = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle                 error_desc[MDM_MAX_ERROR_DESC] = {0};
    MDM_PL_EV_TOC_ACQUIRED              toc_acquired_payload;
    MDM_PL_EV_TOC_ERROR                 toc_error_payload;
    MDM_PL_EV_METADATA_AVAILABLE        metadata_avaialble_payload;
    MDM_PL_EV_METADATA_ERROR            metadata_error_payload;
    MDM_PL_EV_TOC_RETRY_ERROR           toc_retry_err_payload;
    API_MDM_ERROR_RESPONSE              error_response;
    uint32_t                            mdm_event = 0U;
    uint32_t                            error_count = 0U, num_of_error_desc = 0U;
    MDM_PL_DATA_CLEAR_FOR_TOC_ERROR     toc_data_clear_payload;
    uint32_t                            msg_event = 0u;
    MDM_PL_EV_METADATA_SELF_DESTROY_RESPONE payload;
    CMDC_API_Extended_Error_Response_t*     extnd_err_info = NULL;
    SYSTEM_STATUS                           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Extnd_Error_Communication_t*   com_error = NULL;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_Callback");
    MDM_LOG_FN_ENTRY();

    if(NULL != response)
    {
        MDM_MDA_ConvertCMDCStatusToMDMStatus(
                                              response->status,
                                              &mdm_status);

        MDM_LOG_INFO1(("Response -> error response 0x%X status 0x%X",
                    response->error_response,mdm_status));

        MDM_LOG_INFO1(("Response -> responseTag: 0x%X request_handle 0x%X response_handle 0x%X 0x%X",
                response->user_tag,response->request_handle,
                response->response_handle,&(response->user_tag)));

        mdm_int_status = MDM_MDA_CMDC_RetrieveDataInfoPtrForTag(
                                          response->user_tag,
                                          &asset_info_user_tag);
        if(MDM_INT_STATUS_OK == mdm_int_status)
        {
            if(asset_info_user_tag->asset_info_req_info.request_handle != response->request_handle)
            {
                MDM_LOG_INFO1(("SUSPECIOUS: Handle is mismatching expected:0x%x got:0x%x",
                                asset_info_user_tag->asset_info_req_info.request_handle,
                                response->request_handle));
                /*
                 * Get the Request Info From Request Handle Tag
                 * If Request Tag not found in the Request Info Node, then request is already
                 * Cancelled by Application, so give callback to appliation with INVALID request handle
                 * to destroy the Response Handle given by the CMDC
                 */
                if(MDM_MDA_REQUEST_TYPE_METADATA_INFO ==
                        asset_info_user_tag->asset_info_req_info.asset_info_request_type)
                {
                    metadata_avaialble_payload.session_handle       = asset_info_user_tag->cm_session_handle;
                    metadata_avaialble_payload.client_src_handle    = asset_info_user_tag->cmdc_data_tag;
                    metadata_avaialble_payload.request_handle       = API_MDM_INVALID_HANDLE;
                    metadata_avaialble_payload.response_handle      = response->response_handle;

                    if(asset_info_user_tag->file_status_callbk)
                    {
                        asset_info_user_tag->file_status_callbk(
                                                        asset_info_user_tag->cm_session_handle,
                                                        asset_info_user_tag->cmdc_data_tag,
                                                        (uint32_t)MDM_MDA_RESPONSE_TYPE_INVALID_REQUEST,
                                                        &metadata_avaialble_payload,
                                                        sizeof(MDM_PL_EV_METADATA_AVAILABLE));
                    }
                }
                /* Need to Handle for TNL/CNL */
            }
            else
            {
                asset_info_user_tag->asset_info_req_info.response_handle = response->response_handle;

                MDM_LOG_INFO1(("Request Type:0x%x", asset_info_user_tag->asset_info_req_params->asset_info_request_type));

                if(MDM_MDA_REQUEST_TYPE_SERVICE_MEDIA_INFO ==
                            asset_info_user_tag->asset_info_req_params->asset_info_request_type)
                {
                    if (((NULL == response->error_response) &&
                         (API_MDM_STATUS_OK == mdm_status)))
                    {
                        toc_acquired_payload.total_available_assets     = response->total;
                        toc_acquired_payload.session_handle             = asset_info_user_tag->cm_session_handle;
                        toc_acquired_payload.client_src_handle          = asset_info_user_tag->cmdc_data_tag;

                        MDM_LOG_INFO1(("MDM_INT_EV_TOC_ACQUIRED cmdc_data_tag:0x%x",asset_info_user_tag->cmdc_data_tag));

                        /* Resetting the retry_enabled flag & num_of_retries count to default to make sure skip_index 
                           will be incremented based on the value of MDM_MAX_SVC_COUNT_TO_REQUEST*/
                        asset_info_user_tag->asset_info_req_info.info.svc_list_indx_info.num_of_retries = 0U;
                        asset_info_user_tag->asset_info_req_info.info.svc_list_indx_info.retry_enabled  = false;

                        asset_info_user_tag->file_status_callbk(
                                                        asset_info_user_tag->cm_session_handle,
                                                        asset_info_user_tag->cmdc_data_tag,
                                                        MDM_INT_EV_TOC_ACQUIRED,
                                                        &toc_acquired_payload,
                                                        sizeof(toc_acquired_payload));

                        asset_info_user_tag->asset_info_acq_status = MDM_ASSET_INFO_ACQ_STATUS_IN_PROGRESS;
                    }
                    /* For any of the CMDC errors, retry mechanism is initiated. */
                    else 
                    {
                        if(asset_info_user_tag->asset_info_req_info.info.svc_list_indx_info.num_of_retries ==
                            asset_info_user_tag->asset_info_req_params->info.svc_list_data->retry_count)
                        {
                            MDM_LOG_INFO1(("Maximum retries reachexxd for svc count"));
                            asset_info_user_tag->asset_info_req_info.info.svc_list_indx_info.num_of_retries = 0U;
                            asset_info_user_tag->asset_info_req_info.info.svc_list_indx_info.retry_enabled  = false;

                            MDM_LOG_INFO1(("MDM_INT_EV_TOC_RETRY_ERROR callbk"));

                            toc_retry_err_payload.total_available_assets    = 0U;
                            toc_retry_err_payload.session_handle            = asset_info_user_tag->cm_session_handle;
                            toc_retry_err_payload.client_src_handle         = asset_info_user_tag->cmdc_data_tag;

                            asset_info_user_tag->file_status_callbk(
                                                    asset_info_user_tag->cm_session_handle,
                                                    asset_info_user_tag->cmdc_data_tag,
                                                    MDM_INT_EV_TOC_RETRY_ERROR,
                                                    &toc_retry_err_payload,
                                                    sizeof(MDM_PL_EV_TOC_RETRY_ERROR));
                        }
                        else if(asset_info_user_tag->asset_info_req_params->info.svc_list_data->retry_count != 0)
                        {
                            toc_data_clear_payload.session_handle = asset_info_user_tag->cm_session_handle;
                            toc_data_clear_payload.client_src_handle = asset_info_user_tag->cmdc_data_tag;

                            mdm_event = MDM_INT_EV_CLEAR_DATA_FOR_TOC_ERROR;

                            MDM_LOG_INFO1(("session handle for MDM_INT_EV_CLEAR_DATA_FOR_TOC_ERROR 0x%X",toc_data_clear_payload.session_handle));

                            MDM_SET_SRC_TYPE(mdm_event,(uint32_t)API_MDM_RETRIEVAL_SOURCE_CMDC);

                            asset_info_user_tag->file_status_callbk(
                                                            asset_info_user_tag->cm_session_handle,
                                                            asset_info_user_tag->cmdc_data_tag,
                                                            mdm_event,
                                                            &toc_data_clear_payload,
                                                            sizeof(MDM_PL_DATA_CLEAR_FOR_TOC_ERROR));

                                toc_error_payload.cm_session_handle = asset_info_user_tag->cm_session_handle;
                                toc_error_payload.file_status_callbk = asset_info_user_tag->file_status_callbk;
                                toc_error_payload.retrieval_mode = MDM_TOC_RETRIEVAL_MODE_CHUNK;
                            toc_error_payload.client_src_data = (MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*)asset_info_user_tag->asset_info_req_params;

                            asset_info_user_tag->asset_info_req_info.info.svc_list_indx_info.retry_enabled = true;
                            asset_info_user_tag->asset_info_req_info.info.svc_list_indx_info.num_of_retries++;

                            MDM_LOG_INFO1(("MDM_INT_EV_TOC_ERROR callbk"));

                            mdm_event = MDM_INT_EV_TOC_ERROR;

                            MDM_SET_SRC_TYPE(mdm_event, (uint32_t)API_MDM_RETRIEVAL_SOURCE_CMDC);

                            asset_info_user_tag->file_status_callbk(
                                                        asset_info_user_tag->cm_session_handle,
                                                        asset_info_user_tag->cmdc_data_tag,
                                                        mdm_event,
                                                        &toc_error_payload,
                                                        sizeof(toc_error_payload));

                            MDM_LOG_INFO1(("Retry svc list for the count %u total %u",
                                    asset_info_user_tag->asset_info_req_info.info.svc_list_indx_info.num_of_retries,
                                    asset_info_user_tag->asset_info_req_params->info.svc_list_data->retry_count));
                        }
                        else
                        {
                            /* Under this case, channel-logo client does not wake up! Configuration needs to be defined. */
                            MDM_LOG_WARN(("No retrial count set for svc list."));
                        }
                    }
                }
                else if(MDM_MDA_REQUEST_TYPE_METADATA_INFO ==
                        asset_info_user_tag->asset_info_req_params->asset_info_request_type)
                {
                    if (((NULL == response->error_response) &&
                            (API_MDM_STATUS_OK == mdm_status)))
                    {
                        metadata_avaialble_payload.session_handle       = asset_info_user_tag->cm_session_handle;
                        metadata_avaialble_payload.client_src_handle    = asset_info_user_tag->cmdc_data_tag;
                        metadata_avaialble_payload.request_handle       = response->request_handle;
                        metadata_avaialble_payload.response_handle      = response->response_handle;

                        /* Retrieve Metadata Retrival Type */
                        MDM_MDA_ConvertCMDCRetrievalTypeToMDMRetrievalType(
                                                    response->responseType,
                                                    &(metadata_avaialble_payload.metadata_retrieval_type));

                        if(MDM_CMDC_METADATA_REQUEST_TYPE_CATALOGUE_ID_FOR_TNL ==
                            asset_info_user_tag->asset_info_req_params->info.metadata_info->metadata_req_type)
                        {
                            MDM_LOG_INFO1(("MDM_INT_EV_CATALOGUE_ID_AVAILABLE callbk"));

                            mdm_event = (uint32_t)MDM_INT_EV_CATALOGUE_ID_AVAILABLE;
                        }
                        else if(MDM_CMDC_METADATA_REQUEST_TYPE_OOB_INFO_FOR_TNL ==
                            asset_info_user_tag->asset_info_req_params->info.metadata_info->metadata_req_type)
                        {
                            MDM_LOG_INFO1(("MDM_INT_EV_OOB_DATA_ACQUIRED callbk"));

                            mdm_event = (uint32_t)MDM_INT_EV_OOB_DATA_ACQUIRED;
                        }
                        else if(MDM_CMDC_METADATA_REQUEST_TYPE_RMD ==
                            asset_info_user_tag->asset_info_req_params->info.metadata_info->metadata_req_type)
                        {
                            mdm_event = (uint32_t)MDM_MDA_RESPONSE_TYPE_OK;
                        }

                        asset_info_user_tag->file_status_callbk(
                                                            asset_info_user_tag->cm_session_handle,
                                                            asset_info_user_tag->cmdc_data_tag,
                                                            mdm_event,
                                                            &metadata_avaialble_payload,
                                                            sizeof(MDM_PL_EV_METADATA_AVAILABLE));
                    }
                    else
                    {
                        metadata_error_payload.session_handle       = asset_info_user_tag->cm_session_handle;
                        metadata_error_payload.request_handle       = response->request_handle;
                        metadata_error_payload.client_src_handle    = asset_info_user_tag->cmdc_data_tag;
                        metadata_error_payload.mdm_status           = mdm_status;
                        metadata_error_payload.total_errors         = response->total;
                        metadata_error_payload.error_response       = NULL;

                        if(MDM_CMDC_METADATA_REQUEST_TYPE_CATALOGUE_ID_FOR_TNL ==
                            asset_info_user_tag->asset_info_req_params->info.metadata_info->metadata_req_type)
                        {
                            MDM_LOG_INFO1(("MDM_INT_EV_CATALOGUE_ERROR callbk"));

                            mdm_event = (uint32_t)MDM_INT_EV_CATALOGUE_ERROR;
                        }
                        else if(MDM_CMDC_METADATA_REQUEST_TYPE_OOB_INFO_FOR_TNL ==
                            asset_info_user_tag->asset_info_req_params->info.metadata_info->metadata_req_type)
                        {
                            MDM_LOG_INFO1(("MDM_INT_EV_OOB_DATA_ERROR callbk"));
                            mdm_event = (uint32_t)MDM_INT_EV_OOB_DATA_ERROR;
                        }
                        /* Handle Error status for RMD */ /* TNL/CHL need to handle this ERROR Status */
                        else if(MDM_CMDC_METADATA_REQUEST_TYPE_RMD ==
                            asset_info_user_tag->asset_info_req_params->info.metadata_info->metadata_req_type)
                        {
                            if(NULL != response->error_response)
                            {
                                MDM_LOG_INFO1(("Error response is Received"));

                                MDM_MDA_ConvertCMDCErrorIdToMDMErrorId((&error_response.error_id),
                                                                         response->error_response->errorId);
                                MDM_MDA_ConvertCMDCErrorSourceToMDMErrorSource(&(error_response.error_source),
                                                                               response->error_response->errorSource);
                                if(response->error_response->description)
                                {
                                    MDM_LOG_INFO1(("Error description is Received"));

                                    error_response.p_description = error_desc;

                                    error_response.num_descriptions = response->error_response->num_of_description;
                                    if(error_response.num_descriptions > MDM_MAX_ERROR_DESC)
                                    {
                                        error_response.num_descriptions = MDM_MAX_ERROR_DESC;
                                    }

                                    for(error_count = 0; error_count < error_response.num_descriptions; error_count++)
                                    {
                                        error_desc_handle = SYSTEMSTRING_NULL_HANDLE;

                                        system_status = SYSTEMSTRING_Clone(
                                                            response->error_response->description[error_count],
                                                            &error_desc_handle);
                                        if(SYSTEMSTRING_STATUS_OK == system_status)
                                        {
                                            error_response.p_description[num_of_error_desc] = error_desc_handle;
                                            num_of_error_desc++;
                                        }
                                        else
                                        {
                                            MDM_LOG_ERROR(("Cloning of Response Desc handle 0x%X failed with status 0x%X",
                                                        response->error_response->description[error_count],system_status));
                                        }
                                    }
                                }
                                else
                                {
                                    MDM_LOG_INFO1(("Error description is NULL"));
                                    error_response.p_description = NULL;
                                }
                                /* Update the actual num of error descriptions */
                                error_response.num_descriptions = num_of_error_desc;

                                metadata_error_payload.error_response = &error_response;

                                mdm_event = (uint32_t)MDM_MDA_RESPONSE_TYPE_NOT_OK;
                            }
                            /*
                             * Get the Extended Error code from CMDC and populate the same in the error_response struct. 
                             * Any change in CMDC will impact the fusion component, so it is being modified in the MDM.
                             */
                            else if (API_MDM_STATUS_HTTP_COMM_ERROR == mdm_status)
                            {                 
                                mdm_event = (uint32_t)MDM_MDA_RESPONSE_TYPE_NOT_OK;
                                cmdc_status = CMDC_API_Get_ExtendedErrorInfo(response->request_handle, &extnd_err_info);
                                if((CMDC_API_STATUS_OK == cmdc_status) && 
                                            (extnd_err_info != NULL) &&
                                            (CMDC_API_EXTND_ERROR_GROUP_COMMUNICATION == extnd_err_info->errorGroup))
                                {

                                    com_error = extnd_err_info->extndError.comErr;
                                    MDM_MDA_ConvertHTTPCommErrToMDMStatus(com_error->status, &error_response.error_id);

                                    error_response.num_descriptions = 0;
                                    error_response.p_description = NULL;

                                    metadata_error_payload.error_response = &error_response;
                                    
                                    MDM_LOG_INFO1(("cmdcStatus[0x%X] ReqHandle[0x%X] ErrGroup[0x%X] comErrStatus[0x%X]", 
                                                        cmdc_status, response->request_handle, extnd_err_info->errorGroup, com_error->status));
                                    
                                }
                                else
                                {
                                    mdm_status = mdm_status;
                                    MDM_LOG_INFO1(("cmdcStatus[0x%X] ReqHandle[0x%X] ExtndErrGroup[0x%X]", 
                                            cmdc_status, response->request_handle, extnd_err_info));
                                }

                                if(NULL != extnd_err_info)
                                {
                                    cmdc_status = CMDC_API_Free_ExtendedErrorInfo(extnd_err_info);
                                    MDM_LOG_INFO1(("CMDC_API_Free_ExtendedErrorInfo cmdcStatus[0x%X] extnd_err_info[0x%X]", 
                                                            cmdc_status, extnd_err_info));
                                    extnd_err_info = NULL;
                                }
                            }
                        }
                        asset_info_user_tag->file_status_callbk(
                                                            asset_info_user_tag->cm_session_handle,
                                                            asset_info_user_tag->cmdc_data_tag,
                                                            mdm_event,
                                                            &metadata_error_payload,
                                                            sizeof(MDM_PL_EV_METADATA_ERROR));
                    }
                }
            }
        }
        else
        {
            msg_event = MDM_INT_EV_METADATA_SELF_DESTROY_RESPONSE;

            /* set the client type in mda_event */
            MDM_SET_CLIENT_TYPE(
                    msg_event,MDM_CM_CLIENT_TYPE_METADATA);

            /* set the priority */
            MDM_SET_PRIORITY(msg_event, MDM_EVENT_PRIORITY_TYPE_HIGH);

            payload.response_handle = response->response_handle;            
            payload.source = API_MDM_RETRIEVAL_SOURCE_CMDC;

            MDM_PostEventToMDM( msg_event,
                                &payload,
                                sizeof(MDM_PL_EV_METADATA_SELF_DESTROY_RESPONE));
          
            MDM_LOG_INFO1(("Cannot find appropriate user tag for the CMDC callback"));
        }
    }
    MDM_LOG_FN_EXIT(mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_MapMDMMetadataPropToCMDCProp
 *****************************************************************************/
 /*!
 *  \brief            Mapping of MDM Metadata properties with CMDC Properties
 *
 *  \param[in]        num_of_metadata_prop    - number of metadata properties
 *  \param[in]        mdm_metatdata_property  - MDM metadata property
 *  \param[out]       cmdc_metatdata_property  - CMDC metadata property
 *  \param[out]       num_of_metadata_properties  - Number of metadata properties
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_MapMDMMetadataPropToCMDCProp(
                                        uint32_t                    num_of_metadata_prop,
                                        API_MDM_METADATA_PROPERTIES *mdm_metatdata_property,
                                        uint32_t                    *cmdc_metadata_property,
                                        uint32_t                    *num_of_metadata_properties)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_OK;
    uint32_t metadata_count = 0U;
    uint32_t property_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_MapMDMMetadataPropToCMDCProp");
    MDM_LOG_FN_ENTRY();

    while(num_of_metadata_prop != 0)
    {
        if(metadata_count >= MDM_CMDC_MAX_METADATA_PROPERTIES)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        switch(mdm_metatdata_property[property_count])
        {
            case API_MDM_METADATA_BASE_CONTENT_DATA:
            {
                MDM_MDA_AggregateCMDCBaseContentProp(cmdc_metadata_property);
                metadata_count += MDM_CMDC_MAX_BASE_CONTENT_METADATA_PROPERTIES;
            }
            break;

            case API_MDM_METADATA_CONTENT_USAGE:
            case API_MDM_METADATA_SYNOPSIS:
            case API_MDM_METADATA_SHORT_SYNOPSIS:
            case API_MDM_METADATA_LONG_SYNOPSIS:
            case API_MDM_METADATA_MARKETING_MSG:
            case API_MDM_METADATA_BROADCASTER:
            case API_MDM_METADATA_SUBTITLE_LANG_LIST:
            case API_MDM_METADATA_KEYWORDS_LIST:
            case API_MDM_METADATA_AWARDS_LIST:
            case API_MDM_METADATA_CRITICS_REVIEW_LIST:
            case API_MDM_METADATA_COPY_PROTECTION:
            case API_MDM_METADATA_HDCP:
            case API_MDM_METADATA_MACROVISION:
            case API_MDM_METADATA_AUDIO_LANG_LIST:
            case API_MDM_METADATA_DRM_FLAGS:
            case API_MDM_METADATA_AUDIO_DECRIPTION:
            case API_MDM_METADATA_CREDIT_MEDIALIST:
            case API_MDM_METADATA_SCORE:
            case API_MDM_METADATA_LOCATOR:
            case API_MDM_METADATA_CONTENT_ID_EXPIRY:
            case API_MDM_METADATA_MIXSOURCE:
            case API_MDM_METADATA_MIXCONTENTID:
            case API_MDM_METADATA_CREDITLIST:
            case API_MDM_METADATA_MEDIA_INFO_LIST:
            case API_MDM_METADATA_COLLAPSING_LOCATOR:
            case API_MDM_METADATA_GENRE_LIST:
            case API_MDM_METADATA_RELATED_MATERIAL_LIST:
            case API_MDM_METADATA_SUBTITLE_HOH:
            case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
            case API_MDM_METADATA_BASE_OFFER:
            case API_MDM_METADATA_OFFER_FECM:
            case API_MDM_METADATA_BASE_CLASSIFICATION:
            case API_MDM_METADATA_CLASSIFICATION_DESCRIPTION:
            case API_MDM_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
            case API_MDM_METADATA_SERIES_ID_EXPIRY:
            case API_MDM_METADATA_ORDERNUM:
            case API_MDM_METADATA_OFFER_DRM_FLAGS:
            case API_MDM_METADATA_CONTENT_URI:
            case API_MDM_METADATA_CLASSIFICATION_ID:
            case API_MDM_METADATA_CLASSIFICATION_NUM_OF_CONTENTS:
            case API_MDM_METADATA_CLASSIFICATION_LEAF_INFORMATION:
            case API_MDM_METADATA_CATALOGUE_ID:
            case API_MDM_METADATA_CLASSIFICATION_ROOT_TYPE:
            case API_MDM_METADATA_EXTENDED_DESCRIPTION:
            case API_MDM_METADATA_OFFER_NAME:
            case API_MDM_METADATA_OFFER_PRIORITY:
            case API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS:
            case API_MDM_METADATA_CLASSIFICATION_OBJECT:
            case API_MDM_METADATA_ONDEMAND_OOB_CONFIG_SERVER:
            case API_MDM_METADATA_ONDEMAND_SERVER_OBJECT:
            case API_MDM_METADATA_SERVICE_OBJECT:
            case API_MDM_METADATA_VOD_ASSET_PROVIDER_NAME:
            case API_MDM_METADATA_OFFER_LASTBUY_DATETIME:
            case API_MDM_METADATA_CLASSIFICATION_ID_MAP:
            case API_MDM_METADATA_CLASSIFICATION_NODE:
            case API_MDM_METADATA_STAR_RATINGS:
            {
                cmdc_metadata_property[metadata_count] =
                        f_mdm_prop_mapped_cmdc_prop[mdm_metatdata_property[property_count]];
                metadata_count++;

                /* Create the property set for both Content and Classification Matertal List
                 * During Retrieval,depending on the retrieval_type, retrieve
                 * the appropriate data
                 */
                if(API_MDM_METADATA_RELATED_MATERIAL_LIST == mdm_metatdata_property[property_count])
                {
                    cmdc_metadata_property[metadata_count] = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_RELATED_MATERIAL;
                    metadata_count++;
                }

                /* Create the property set for Content, Classification and Offer Media List
                 * During Retrieval,depending on the retrieval_type, retrieve
                 * the appropriate data
                 */
                if(API_MDM_METADATA_MEDIA_INFO_LIST == mdm_metatdata_property[property_count])
                {
                    cmdc_metadata_property[metadata_count] = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_MEDIA;
                    metadata_count++;
                    cmdc_metadata_property[metadata_count] = CMDC_API_PROPERTY_OFFER_OBJECT_MEDIA;
                    metadata_count++;
                }
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Property not handled 0x%X", mdm_metatdata_property));
            }
            break;
        }
        num_of_metadata_prop--;
        property_count++;
    }

    *num_of_metadata_properties = metadata_count;

    MDM_LOG_INFO1(("Number of metadata properties 0x%X", *num_of_metadata_properties));

   MDM_LOG_FN_EXIT(mdm_status);

   return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_ConfigureFilterParams
 *****************************************************************************/
 /*!
 *  \brief            This function is used to configure the request that is to be
 *                    placed for each metadata handle/ dataset id for the specified
 *                    request handle .
 *                    An already created request handle can be re-configured with
 *                    new config params, if required..
 *
 *  \param[in]        request_handle   -  Request handle
 *  \param[in]        num_filters      -  number of filters to be configured
 *  \param[in]        p_filter_params  -  filter configuration parameters
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_ConfigureFilterParams(
                                    API_MDM_Request_Handle       request_handle,
                                    uint32_t                     num_filters,
                                    API_MDM_FILTER_CONFIG_PARAMS *p_filter_params)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t set_filter_info[MDM_MAX_FILTER_PARAMS];
    CMDC_API_Filter_Params_t clear_filter_params[MDM_MAX_FILTER_PARAMS];
    uint32_t filter_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_ConfigureFilterParams");
    MDM_LOG_FN_ENTRY();

    if(API_MDM_SET_TYPE_SET == p_filter_params[filter_count].config_info.type)
    {
        for(filter_count = 0U; filter_count < num_filters; filter_count++)
        {
            set_filter_info[filter_count].filter_param_id =
                        f_mdm_filterprop_mapped_cmdcfilterprop[p_filter_params[filter_count].filter_type];
            set_filter_info[filter_count].num_of_values = p_filter_params[filter_count].config_info.num_of_values;
            set_filter_info[filter_count].value.int_value = p_filter_params[filter_count].config_info.p_config_value;
        }

        MDM_LOG_INFO1(("Setting filter params for request_handle 0x%X",request_handle));

        system_status = CMDC_API_Set_FilterParams(
                                                request_handle,
                                                num_filters,
                                                set_filter_info);
    }
    else if (API_MDM_SET_TYPE_CLEAR == p_filter_params->config_info.type)
    {
        for(filter_count = 0U; filter_count < num_filters; filter_count++)
        {
            clear_filter_params[filter_count] =
                        f_mdm_filterprop_mapped_cmdcfilterprop[p_filter_params[filter_count].filter_type];
        }
        MDM_LOG_INFO1(("Clearing filter params for request_handle 0x%X",request_handle));

        system_status = CMDC_API_Clear_Filter(
                                            request_handle,
                                            num_filters,
                                            clear_filter_params);
    }

    if(CMDC_API_STATUS_OK != system_status)
    {
        mdm_status = MDM_INT_STATUS_NOT_OK;
        MDM_LOG_ERROR(("Configuring Filter Params Failed"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_ConfigureSortParamsToCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function is used to configure the sort params to request
 *                    that is to be placed for each metadata handle/ dataset id
 *                    for the specified request handle .
 *                    An already created request handle can be re-configured with
 *                    new sotr params, if required..
 *
 *  \param[in]        request_handle   -  Request handle
 *  \param[in]        num_filters      -  number of filters to be configured
 *  \param[in]        p_filter_params  -  filter configuration parameters
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_ConfigureSortParamsToCMDC(
                                    API_MDM_Request_Handle       request_handle,
                                    uint32_t                     num_sort_params,
                                    API_MDM_SORT_CONFIG_PARAMS   *p_sort_params)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Sort_Info_t set_sort_info[MDM_MAX_SORT_PARAMS];
    CMDC_API_PB_Sort_Type_t clear_sort_params[MDM_MAX_SORT_PARAMS];
    uint32_t sort_param_count = 0U;
    uint32_t set_count = 0U, clear_count = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_ConfigureSortParamsToCMDC");
    MDM_LOG_FN_ENTRY();

    for(sort_param_count = 0U; sort_param_count < num_sort_params; sort_param_count++)
    {
        if(API_MDM_SET_TYPE_SET == p_sort_params[sort_param_count].sort_config_info.type)
        {
            set_sort_info[set_count].sort_criteria =
                    f_mdm_sortparam_mapped_cmdcsortparam[p_sort_params[sort_param_count].sort_type];
            set_sort_info[set_count].sort_direction =
                    f_mdm_sortorder_mapped_cmdcdirection[p_sort_params[sort_param_count].sort_order];
            set_sort_info[set_count].num_of_values =
                    p_sort_params[sort_param_count].sort_config_info.num_of_values;
            set_sort_info[set_count].value.int_value =
                    (uint32_t *)p_sort_params[sort_param_count].sort_config_info.p_config_value;
            set_count++;
        }
        else if(API_MDM_SET_TYPE_CLEAR == p_sort_params[sort_param_count].sort_config_info.type)
        {
            clear_sort_params[clear_count] =
                    f_mdm_sortparam_mapped_cmdcsortparam[p_sort_params[sort_param_count].sort_type];
            clear_count++;
        }
        else
        {
            MDM_LOG_ERROR(("Invalid Sort Config type %u",p_sort_params[sort_param_count].sort_config_info.type));
        }
    }

    if(set_count > 0U)
    {
        MDM_LOG_INFO1(("Setting Sort params for request_handle 0x%X",request_handle));

        system_status = CMDC_API_Set_SortParams(
                                                request_handle,
                                                set_count,
                                                set_sort_info);

        if(CMDC_API_STATUS_OK != system_status)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_ERROR(("Configuring Sort Params Failed"));
        }
    }
    if (clear_count > 0U)
    {
        MDM_LOG_INFO1(("Clearing sort params for request_handle 0x%X",request_handle));

        system_status = CMDC_API_Clear_Sort(
                                            request_handle,
                                            clear_count,
                                            clear_sort_params);
        if(CMDC_API_STATUS_OK != system_status)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_ERROR(("Clearing Sort Params Failed"));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_ConfigureParamsAndPerformRequest
 *****************************************************************************/
 /*!
 *  \brief              Sets the parameters with CMDC and peforms the request
 *
 *  \param[in]          user_tag                    - Tag associated with the request
 *                      create_property_collection  - true if the property collection needs
 *                                                    to be created
 *                      asset_info_req              - parameters to be set with CMDC
 *                      asset_info_details          - CMDC handles for the reuest
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
static MDM_INT_STATUS MDM_MDA_CMDC_ConfigureParamsAndPerformRequest(
                                uintptr_t                                user_tag,
                                bool                                    create_property_collection,
                                MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  asset_info_req,
                                MDM_CMDC_ASSET_INFO_REQ_INFO*           asset_info_details)

#else
static MDM_INT_STATUS MDM_MDA_CMDC_ConfigureParamsAndPerformRequest(
                                uint32_t                                user_tag,
                                bool                                    create_property_collection,
                                MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  asset_info_req,
                                MDM_CMDC_ASSET_INFO_REQ_INFO*           asset_info_details)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS                      mdm_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS                       system_status = CMDC_API_STATUS_FAILED;
    STATUS                              status = ERROR;
    MDM_CMDC_DATA_FOR_METADATA_REQUEST* request_info;
    API_MDM_FILTER_CONFIG_PARAMS*       p_filter_params = NULL;
    API_MDM_SORT_CONFIG_PARAMS*         p_sort_params = NULL;
    SYSTEMLOCATOR_Handle                hdl[20] = {SYSTEMLOCATOR_NULL_HANDLE};
    SYSTEMSTRING_Handle                 linear_sys_string_hdl = SYSTEMSTRING_NULL_HANDLE;
    SYSTEMSTRING_Handle                 link_sys_string_hdl = SYSTEMSTRING_NULL_HANDLE;
    API_MDM_METADATA_PROPERTIES         metadata_list[MDM_CMDC_MAX_METADATA_PROPERTIES];
    CMDC_API_Request_Config_Params_t    request_params;
    API_MDM_FILTER_CONFIG_PARAMS        filter_values[MDM_MAX_FILTER_PARAMS];
    CU_CONTENT_TYPE                     content_type = CU_CONTENT_TYPE_INVALID;
    uint32_t                            indx;
    uint32_t                            count = 0U;
    uint32_t                            num_handles = 0U;
    uint32_t                            metadata_cnt = 0U;
    uint32_t                            property_index = 0U,arr_index = 0U;
    uint32_t                            num_filter_params = 0U;
    bool                                b_linearlink_identifier = false;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_ConfigureParamsAndPerformRequest");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("asset_info_req->asset_info_request_type 0x%X asset_info_details 0x%X",
        asset_info_req->asset_info_request_type,asset_info_details));

    request_info        = asset_info_req->info.metadata_info;
    p_filter_params     = request_info->p_filter_sort_params.p_filter_params;
    p_sort_params       = request_info->p_filter_sort_params.p_sort_params;

    do
    {
        /* create Metadata list */
        for(arr_index = 0; arr_index < MDM_MAX_METADATA_ARRAY_INDEX; arr_index++)
        {
            property_index = 0U;
            while(property_index != MDM_BITS_IN_UINT)
            {
                if(((request_info->metadata_set_info->metadata_property_list[arr_index]) &
                    (1 << property_index)))
                {
                    metadata_list[metadata_cnt] =
                    (API_MDM_METADATA_PROPERTIES)((uint32_t)((int32_t)arr_index * MDM_BITS_IN_UINT) + property_index);

                    metadata_cnt++;
                    if(metadata_cnt == request_info->metadata_set_info->num_of_metadata_properties)
                    {

                        break;
                    }
                }
                property_index++;
            }
        }

        /* Resume the CMDC Call */
        /* Requests CMDC to Create Metadata Handle, Request handle, Configure Request and
         * Configure Filter Params
         */
        if(metadata_cnt > 0)
        {
            /*
             * If request_handle is INVALID means need to Create the a request_handle
             * with CMDC. If Application wants to reuse the request_handle for new
             * ConfigureRequest / ConfigFilterParam, no need to Create again
             * request_handle with CMDC. At that time request_handle will have VALID value
             */
            if(API_MDM_INVALID_HANDLE == asset_info_details->request_handle)
            {
                /* Create Request Handle with CMDC */
                mdm_status = MDM_MDA_CreateRequestToCMDC(&asset_info_details->request_handle);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_ERROR(("Creating Request with CMDC failed"));
                    break;
                }

                MDM_LOG_INFO1(("request handle from CMDC 0x%X",
                                asset_info_details->request_handle));
            }

            if (MDM_MDA_REQUEST_TYPE_SERVICE_MEDIA_INFO == asset_info_details->asset_info_request_type)
            {
                MDM_MDA_SetServiceMediaServerCommParams(asset_info_details->request_handle);
            }

            /*
             * If metadata_handle is INVALID means need to Create the a metadata_handle
             * with CMDC.
             * (1). If Application wants to reuse the metadata_handle for new
             *      ConfigureRequest / ConfigFilterParam, no need to Create again
             *      metadata_handle with CMDC.
             * (2). If Application creates New metadata_handle & want to use old
             *      request_handle, then need to create metadata_handle with CMDC.
             */
            if((API_MDM_INVALID_HANDLE == request_info->metadata_set_info->metadata_handle[0]) &&
                (create_property_collection))
            {

                /* Create Meta Data Request with CMDC */
                mdm_status = MDM_MDA_CreateMetadataSetForCMDC(
                                             metadata_cnt,
                                             (API_MDM_METADATA_PROPERTIES *)metadata_list,
                                             0,
                                             NULL,
                                             &asset_info_details->metadata_handle);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_ERROR(("Creating Metadata set with CMDC failed"));
                    break;
                }

                /* Fill the data in the Client Structure */
                request_info->metadata_set_info->metadata_handle[0] = asset_info_details->metadata_handle;
            }

            MDM_LOG_INFO1(("Metadata handle from CMDC 0x%X", request_info->metadata_set_info->metadata_handle[0]));

            /*
             * Check that only Linear-Local(LEL)/CMDC-Link (LLC)Identifier Present in the Content Identifier.
             * If present MDM need to pass Retrieval type as API_MDM_RETRIEVAL_TYPE_CONTENT_LIST in
             * Configure Request & Also, the MDM need to set Filter type with CMDC as OTHER_IDENTIFIER
             * instead of CONTENT_INDETIFIER
             */
            mdm_status = MDM_MDA_CMDC_CheckForLinearLinkIdentifier(
                                                request_info->p_filter_sort_params.num_filters,
                                                request_info->p_filter_sort_params.p_filter_params,
                                                        &b_linearlink_identifier);
            if(MDM_INT_STATUS_OK != mdm_status)
            {
                MDM_LOG_ERROR(("Configuring request with CMDC failed"));
                break;
            }

            /*
             * If Application request Fresh ConfigureRequest(New Request Handle & MetaData Handle)
             * OR Just want to Configure with New Parameters, need to Configure the
             * request with CMDC
             */
            if (MDM_IS_FLAG_SET(request_info->config_flag, MDM_MDA_FLAG_CHANGE_CONFIG_PARAM))
            {
                /*
                 * Fill the p_config_params structure to Configure the Request with CMDC.
                 * If the Content Identifier format is Linear-Local(LEL)/CMDC-Link (LLC)
                 * then need to pass CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST
                 * as a retrival type to CMDC
                 */
                request_params.reqId                    = (b_linearlink_identifier ? CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST :
                                                                (CMDC_API_Retrieval_Type_t)f_mdm_rettype_mapped_rettype[request_info->p_config_params.config_details.config_params.retrieval_type]);
                request_params.prop_collection_handle   = request_info->metadata_set_info->metadata_handle[0];
                request_params.prop_set_id              = NULL;
                request_params.user_tag                 = user_tag;
                request_params.callback                 = (CMDC_API_ResponseListenerCb)MDM_MDA_CMDC_Callback;

                /* Create Configure Request with CMDC */
                system_status = CMDC_API_Configure_Request(
                                 asset_info_details->request_handle,
                                 (CMDC_API_Config_Parameter_Name_t)request_info->p_config_params.config_type,
                                 &request_params);
                if(CMDC_API_STATUS_OK != system_status)
                {
                    MDM_LOG_ERROR(("Configuring request with CMDC failed"));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                    break;
                }

                MDM_LOG_INFO1(("Configuring Request successfully for request handle 0x%X",
                           asset_info_details->request_handle));

            }

            /*
             * Some time Application can just Change the Sort param/ConfigRequest & want to
             * use old Filter params then no need to Config Filter again
             */
            if (MDM_IS_FLAG_SET(request_info->config_flag, MDM_MDA_FLAG_CHANGE_FILTER_PARAM))
            {
                MDM_LOG_INFO1(("Number of filters %u",request_info->p_filter_sort_params.num_filters));

                for(indx = 0; indx < request_info->p_filter_sort_params.num_filters; indx++)
                {
                    if(API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER == request_info->p_filter_sort_params.p_filter_params[indx].filter_type)
                    {
                        MDM_LOG_INFO1(("filter type API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER"));

                        status = CU_GetContentType(
                                (uint8_t *)p_filter_params[indx].config_info.p_config_value,
                                &content_type);
                        if(OK == status)
                        {
                            MDM_LOG_INFO1(("Type of locator 0x%X", content_type));

                            /* Based on the Content Source Type, the appropriate locator is created */

                            /* Create Content Locator for LINEAR Source Type */
                            if(CU_CONTENT_TYPE_LINEAR == content_type)
                            {
                                /*
                                 * If Content Identifier is LinearLocal(LEL)Identifier then MMD need to set
                                 * OTHER_IDENTIFIER as a filter along with Need to create system String for LEL Identifier
                                 */
                                if(b_linearlink_identifier)
                                {
                                    /* Create System String */
                                    mdm_status = MDM_MDA_CreateSysStringForLinearLocalIdentifier(
                                                                (uint8_t *)p_filter_params[indx].config_info.p_config_value,
                                                                &linear_sys_string_hdl);
                                    if(MDM_INT_STATUS_OK == mdm_status)
                                    {
                                        filter_values[num_filter_params].filter_type = API_MDM_FILTER_TYPE_OTHER_IDENTIFIER;
                                        filter_values[num_filter_params].config_info.type =  p_filter_params[indx].config_info.type;
                                        filter_values[num_filter_params].config_info.num_of_values = p_filter_params[indx].config_info.num_of_values;
                                        filter_values[num_filter_params].config_info.p_config_value = (void *)&linear_sys_string_hdl;
                                        num_filter_params +=1;
                                    }
                                    else
                                    {
                                        MDM_LOG_ERROR(("Creating Content locator for Other Idetifier failed 0x%X", mdm_status));
                                    }
                                }
                                else
                                {
                                    /* Create Content ID Locator */
                                    mdm_status = MDM_MDA_CreateContentLocatorFromContentIdentifier(
                                                                            CU_GET_REF_TYPE_CONTENT_ID,
                                                                            (uint8_t *)p_filter_params[indx].config_info.p_config_value,
                                                                            &hdl[num_handles]);
                                    if(MDM_INT_STATUS_OK == mdm_status)
                                    {
                                        filter_values[num_filter_params].filter_type = API_MDM_FILTER_TYPE_CONTENT_ID;
                                        filter_values[num_filter_params].config_info.type =  p_filter_params[indx].config_info.type;
                                        filter_values[num_filter_params].config_info.num_of_values = p_filter_params[indx].config_info.num_of_values;
                                        filter_values[num_filter_params].config_info.p_config_value = (void *)&hdl[num_handles];
                                        num_filter_params +=1;
                                        num_handles++;
                                    }
                                    else
                                    {
                                        MDM_LOG_ERROR(("Creating Content locator for Content Id failed 0x%X", mdm_status));
                                    }

                                    /* Create Content Instance ID Locator */
                                    mdm_status = MDM_MDA_CreateContentLocatorFromContentIdentifier(
                                                                            CU_GET_REF_TYPE_CONTENT_INST_ID,
                                                                            (uint8_t *)p_filter_params[indx].config_info.p_config_value,
                                                                            &hdl[num_handles]);
                                    if(MDM_INT_STATUS_OK == mdm_status)
                                    {
                                        filter_values[num_filter_params].filter_type = API_MDM_FILTER_TYPE_CONTENT_INSTANCE_ID;
                                        filter_values[num_filter_params].config_info.type =  p_filter_params[indx].config_info.type;
                                        filter_values[num_filter_params].config_info.num_of_values = p_filter_params[indx].config_info.num_of_values;
                                        filter_values[num_filter_params].config_info.p_config_value = (void *)&hdl[num_handles];
                                        num_filter_params +=1;
                                        num_handles++;
                                    }
                                    else
                                    {
                                        MDM_LOG_ERROR(("Creating Content locator for Content Instance Id failed 0x%X", mdm_status));
                                    }
                                }
                            }

                            /* Create Content Locator for VOD Source Type */
                            else if(CU_CONTENT_TYPE_VOD == content_type)
                            {
                                /* Create Content ID Locator */
                                mdm_status = MDM_MDA_CreateContentLocatorFromContentIdentifier(
                                                                        CU_GET_REF_TYPE_CONTENT_ID,
                                                                        (uint8_t *)p_filter_params[indx].config_info.p_config_value,
                                                                        &hdl[num_handles]);
                                if(MDM_INT_STATUS_OK == mdm_status)
                                {
                                    filter_values[num_filter_params].filter_type = API_MDM_FILTER_TYPE_CONTENT_ID;
                                    filter_values[num_filter_params].config_info.type =  p_filter_params[indx].config_info.type;
                                    filter_values[num_filter_params].config_info.num_of_values = p_filter_params[indx].config_info.num_of_values;
                                    filter_values[num_filter_params].config_info.p_config_value = (void *)&hdl[num_handles];
                                    num_filter_params +=1;
                                    num_handles++;
                                }
                                else
                                {
                                    MDM_LOG_ERROR(("Creating Content locator for Content Id failed 0x%X", mdm_status));
                                }

                                /* Create Content Instance ID Locator */
                                mdm_status = MDM_MDA_CreateContentLocatorFromContentIdentifier(
                                                                        CU_GET_REF_TYPE_CONTENT_INST_ID,
                                                                        (uint8_t *)p_filter_params[indx].config_info.p_config_value,
                                                                        &hdl[num_handles]);
                                if(MDM_INT_STATUS_OK == mdm_status)
                                {
                                    filter_values[num_filter_params].filter_type = API_MDM_FILTER_TYPE_CONTENT_INSTANCE_ID;
                                    filter_values[num_filter_params].config_info.type =  p_filter_params[indx].config_info.type;
                                    filter_values[num_filter_params].config_info.num_of_values = p_filter_params[indx].config_info.num_of_values;
                                    filter_values[num_filter_params].config_info.p_config_value = (void *)&hdl[num_handles];
                                    num_filter_params +=1;
                                    num_handles++;
                                }
                                else
                                {
                                    MDM_LOG_ERROR(("Creating Content locator for Content Instance Id failed 0x%X", mdm_status));
                                }
                            }
                            /* Create Content Locator for GROUP Source Type */
                            else if(CU_CONTENT_TYPE_GROUP == content_type)
                            {
                                /* Create Content ID Locator */
                                mdm_status = MDM_MDA_CreateContentLocatorFromContentIdentifier(
                                                                        CU_GET_REF_TYPE_CONTENT_ID ,
                                                                        (uint8_t *)p_filter_params[indx].config_info.p_config_value,
                                                                        &hdl[num_handles]);
                                if(MDM_INT_STATUS_OK == mdm_status)
                                {
                                    filter_values[num_filter_params].filter_type = API_MDM_FILTER_TYPE_CONTENT_ID;
                                    filter_values[num_filter_params].config_info.type =  p_filter_params[indx].config_info.type;
                                    filter_values[num_filter_params].config_info.num_of_values = p_filter_params[indx].config_info.num_of_values;
                                    filter_values[num_filter_params].config_info.p_config_value = (void *)&hdl[num_handles];
                                    num_filter_params +=1;
                                    num_handles++;
                                }
                                else
                                {
                                    MDM_LOG_ERROR(("Creating Content locator for Group failed 0x%X", mdm_status));
                                }

                                /* Create Content Instance ID Locator */
                                mdm_status = MDM_MDA_CreateContentLocatorFromContentIdentifier(
                                                                        CU_GET_REF_TYPE_CONTENT_INST_ID,
                                                                        (uint8_t *)p_filter_params[indx].config_info.p_config_value,
                                                                        &hdl[num_handles]);
                                if(MDM_INT_STATUS_OK == mdm_status)
                                {
                                    filter_values[num_filter_params].filter_type = API_MDM_FILTER_TYPE_CONTENT_INSTANCE_ID;
                                    filter_values[num_filter_params].config_info.type =  p_filter_params[indx].config_info.type;
                                    filter_values[num_filter_params].config_info.num_of_values = p_filter_params[indx].config_info.num_of_values;
                                    filter_values[num_filter_params].config_info.p_config_value = (void *)&hdl[num_handles];
                                    num_filter_params +=1;
                                    num_handles++;
                                }
                                else
                                {
                                    MDM_LOG_ERROR(("Creating Content locator for Group failed 0x%X", mdm_status));
                                }
                            }
                            /* Create Content Locator for LINK Source Type */
                            else if(CU_CONTENT_TYPE_LINK == content_type)
                            {
                                /* Create System String */
                                mdm_status = MDM_MDA_CreateSysStringForLinkIdentifier(
                                                                        (uint8_t *)p_filter_params[indx].config_info.p_config_value,
                                                                        &link_sys_string_hdl);
                                if(MDM_INT_STATUS_OK == mdm_status)
                                {
                                    filter_values[num_filter_params].filter_type = API_MDM_FILTER_TYPE_OTHER_IDENTIFIER;
                                    filter_values[num_filter_params].config_info.type =  p_filter_params[indx].config_info.type;
                                    filter_values[num_filter_params].config_info.num_of_values = p_filter_params[indx].config_info.num_of_values;
                                    filter_values[num_filter_params].config_info.p_config_value = (void *)&link_sys_string_hdl;
                                    num_filter_params +=1;
                                }
                                else
                                {
                                    MDM_LOG_ERROR(("Creating Content locator for Other Idetifier failed 0x%X", mdm_status));
                                }
                            }
                        }
                        else
                        {
                            MDM_LOG_ERROR(("Error in getting Type of locator 0x%X", status));
                        }
                    }
                    else
                    {
                        filter_values[num_filter_params].filter_type = p_filter_params[indx].filter_type;
                        filter_values[num_filter_params].config_info.type = p_filter_params[indx].config_info.type;
                        filter_values[num_filter_params].config_info.num_of_values = p_filter_params[indx].config_info.num_of_values;
                        filter_values[num_filter_params].config_info.p_config_value=p_filter_params[indx].config_info.p_config_value;
                        num_filter_params +=1;

                    }
                }

                if(MDM_INT_STATUS_OK == mdm_status)
                {
                    /* Configure Filter Parameters with CMDC */
                    mdm_status = MDM_MDA_CMDC_ConfigureFilterParams(
                                                asset_info_details->request_handle,
                                                num_filter_params,
                                                filter_values);
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        MDM_LOG_ERROR(("Configure Filter Param Failed with CMDC"));
                        break;
                    }
                }
            }

            /*
             * Configure Sort Params with CMDC
             * Some time Application can just Change the Filter param/ConfigRequest & want to
             * use old Sort params then no need to Config Sort again
             */
            if ((MDM_IS_FLAG_SET(request_info->config_flag, MDM_MDA_FLAG_CHANGE_SORT_PARAM)) &&
                (NULL != p_sort_params))
            {
                /* Configure Sort Parameters with CMDC */
                mdm_status = MDM_MDA_ConfigureSortParamsToCMDC(
                                            asset_info_details->request_handle,
                                            request_info->p_filter_sort_params.num_sort_params,
                                            p_sort_params);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_ERROR(("Configure Soert Param Failed with CMDC"));
                    break;
                }
            }
            else
            {
                MDM_LOG_INFO1(("Sort Params NOT Set"));
            }

            /* Perform Request with CMDC */
           system_status = CMDC_API_Perform_Request(asset_info_details->request_handle);
           if(CMDC_API_STATUS_OK != system_status)
           {
              mdm_status = MDM_INT_STATUS_NOT_OK;
              MDM_LOG_ERROR(("Performing Request Failed"));
           }
        }
        else
        {
            MDM_LOG_ERROR(("Metadata properties not set"));
        }
    } while(false);

    for(count = 0U; count < num_handles; count++)
    {
        if(hdl[count]!= SYSTEMLOCATOR_NULL_HANDLE)
        {
            MDM_LOG_INFO1(("Handles to be deleted 0x%X", hdl[count]));
            (void)SYSTEMLOCATOR_Delete(hdl[count]);
        }
    }

    if(SYSTEMSTRING_NULL_HANDLE != linear_sys_string_hdl)
    {
        (void)SYSTEMSTRING_Destroy(linear_sys_string_hdl);
    }

    if(SYSTEMSTRING_NULL_HANDLE != link_sys_string_hdl)
    {
        (void)SYSTEMSTRING_Destroy(link_sys_string_hdl);
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CreateMetadataSetForCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function destroys the set of metadata created by CMDC
 *                    Destroying the dataset handle will release all the memory
 *                    used and associated with the dataset.
 *                    The dataset handle is invalid after this call.
 *
 *  \param[in]        p_request_handle  -  Request Handle To the Metadata Set
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
 MDM_INT_STATUS MDM_MDA_CreateRequestToCMDC(API_MDM_Request_Handle *p_request_handle)
{
   MDM_INT_STATUS mdm_status = MDM_INT_STATUS_OK;
   SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;

   MDM_DECLARE_FUNCTION("MDM_MDA_CreateRequestToCMDC");
   MDM_LOG_FN_ENTRY();

   system_status = CMDC_API_Create_RequestHandle(
                                                f_cmdc_client_handle,
                                                p_request_handle);
   if(CMDC_API_STATUS_OK != system_status)
   {
      mdm_status = MDM_INT_STATUS_NOT_OK;
      MDM_LOG_ERROR(("Creating Request failed"));
   }

   MDM_LOG_FN_EXIT(mdm_status);
   return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CreateMetadataSetForCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function creates a set of metadata properties to be
 *                    registered with  CMDC.
 *                    If any new property is added which is not a part of
 *                    API_MDM_METADATA_PROPERTIES, the dataset can be created by
 *                    querying CMDC the property id
 *                    The function returns the Metadata handle, which is the handle
 *                    to the data set created.
 *
 *  \param[in]        num_of_items                 -  Number Of Items in the Metadata List
 *  \param[in]        p_metadata_list              -  List Of Defined Properties
 *  \param[in]        num_strings                  -  Num Of strings
 *  \param[in]        p_metadata_property_name     -  String Property OR any new property
 *  \param[out]       p_metadata_handle            -  Handle To the Metadata Set Created
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CreateMetadataSetForCMDC(
                                        uint32_t                     num_of_items,
                                        API_MDM_METADATA_PROPERTIES  *p_metadata_list,
                                        uint32_t                     num_strings,
                                        uint8_t                      **p_metadata_property_name,
                                        API_MDM_MetadataSet_Handle   *p_metadata_handle)
{
   MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
   SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
   uint32_t cmdc_propIDList[MDM_CMDC_MAX_METADATA_PROPERTIES] = {0};
   uint32_t num_of_metadata_properties = 0U;
   uint32_t total_num_properties = 0U;

   MDM_DECLARE_FUNCTION("MDM_MDA_CreateMetadataSetForCMDC");
   MDM_LOG_FN_ENTRY();

    if(num_of_items > 0)
    {
        mdm_status = MDM_MDA_MapMDMMetadataPropToCMDCProp(
                                                   num_of_items,
                                                   p_metadata_list,
                                                   cmdc_propIDList,
                                                   &num_of_metadata_properties);
        total_num_properties = num_of_metadata_properties;
    }

    MDM_LOG_INFO1(("mdm_status 0x%X num_of_items 0x%X num_strings 0x%X",
                    mdm_status,num_of_items,num_strings));

    if(((num_of_items == 0)  || (MDM_INT_STATUS_OK == mdm_status)) &&
      (num_strings > 0))
    {
        /* If only strings are provided */
        mdm_status = MDM_MDA_CreateMetadataPropertyForCMDC(
                                                  num_strings,
                                                  p_metadata_property_name,
                                                  num_of_metadata_properties,
                                                  cmdc_propIDList);
        if(MDM_INT_STATUS_OK == mdm_status)
        {
            total_num_properties = num_of_metadata_properties + num_strings;
        }
    }

    if((MDM_INT_STATUS_OK == mdm_status) && ((num_of_items > 0) || (num_strings > 0)))
    {
        /* If only metadata properties are provided */
        system_status  = CMDC_API_Create_PropertyCollection(
                                                   f_cmdc_client_handle,
                                                   total_num_properties,
                                                   cmdc_propIDList,
                                                   p_metadata_handle);
        if(CMDC_API_STATUS_OK != system_status)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;

            MDM_LOG_ERROR(("Metadata set creation failed"));
        }
        else
        {
            MDM_LOG_INFO1(("Metadata handle for metadata set 0x%X",*p_metadata_handle));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Metadata set creation failed"));
    }

   MDM_LOG_FN_EXIT(mdm_status);

   return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CreateMetadataPropertyForCMDC
 *****************************************************************************/
 /*!
 *  \brief          Creating the property id for the strings
 *
 *  \param[in]      num_strings              - number of strings
 *  \param[in]      p_metadata_property_name - list of strings
 *  \param[in]      p_cmdc_propIDList        - property id based on the strings
 *  \param[in]      num_of_metadata_properties - number of metatdata properties
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_CreateMetadataPropertyForCMDC(
                                          uint32_t    num_strings,
                                          uint8_t     **p_metadata_property_name,
                                          uint32_t    num_of_metadata_properties,
                                          uint32_t    *p_cmdc_propIDList)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS system_status = CMDC_API_STATUS_FAILED;
    uint32_t prop_id, total_prop_count;
    uint16_t str_count = 0U, obj_count = 0U, prop_count = 0U;
    uint8_t object_name[MDM_MAX_NAME_OBJECTS] = {0};
    uint8_t property_name[MDM_MAX_NAME_OBJECTS] = {0};

    MDM_DECLARE_FUNCTION("MDM_MDA_CreateMetadataPropertyForCMDC");
    MDM_LOG_FN_ENTRY();

    total_prop_count = num_of_metadata_properties;
    while(num_strings != 0U)
    {
        obj_count = 0U;
        prop_count = 0U;
        while(p_metadata_property_name[str_count][obj_count] != ':')
        {
            if(obj_count >= MDM_MAX_NAME_OBJECTS)
            {
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
            /* Return NOT_OK status if there is no delimiter specified */
            if(p_metadata_property_name[str_count][obj_count] == '\0')
            {
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
            object_name[obj_count] = p_metadata_property_name[str_count][obj_count];
            obj_count++;
        }

        if(mdm_status == MDM_INT_STATUS_NOT_OK)
        {
            break;
        }

      //MDM_LOG_INFO1(("Metadata Object Name %s",object_name));

      /* Discard the delimiter */
        obj_count++;
        while(p_metadata_property_name[str_count][obj_count] != '\0')
        {
            if(prop_count >= MDM_MAX_NAME_OBJECTS)
            {
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
            property_name[prop_count] = p_metadata_property_name[str_count][obj_count];
            obj_count++;
            prop_count++;
        }
        str_count++;

        if(mdm_status == MDM_INT_STATUS_NOT_OK)
        {
            break;
        }

      //MDM_LOG_INFO1(("Metadata Property Name %s",property_name));

        system_status = CMDC_API_Create_PropertyId(
                                                object_name,
                                                property_name,
                                                &prop_id);
        if(CMDC_API_STATUS_OK == system_status)
        {
             p_cmdc_propIDList[total_prop_count] = prop_id;
             total_prop_count++;
             MDM_LOG_INFO1(("Metadata Property ID 0x%X",prop_id));
        }
        else
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        num_strings--;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_CreateDatasetBasedOnRequestType
 *****************************************************************************/
 /*!
 *  \brief            Depending on the request type the dataset is created and the
 *                    request is made to the server with appropriate filter parameters
 *
 *  \param[in]        user_tag  - Unique tag to find the appropriate data structure corresponding to the
 *                                to the request type
 *  \param[in]        asset_info_req_params - Request parameter for req index file
 *  \param[in]        asset_info_details - Struct to hold the info about the request made to CMDC
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
static MDM_INT_STATUS MDM_MDA_CMDC_CreateDatasetBasedOnRequestType(
                                            uintptr_t                                user_tag,
                                            MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  asset_info_req_params,
                                            MDM_CMDC_ASSET_INFO_REQ_INFO*           asset_info_details)
#else
static MDM_INT_STATUS MDM_MDA_CMDC_CreateDatasetBasedOnRequestType(
                                            uint32_t                                user_tag,
                                            MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  asset_info_req_params,
                                            MDM_CMDC_ASSET_INFO_REQ_INFO*           asset_info_details)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS                          mdm_status = MDM_INT_STATUS_OK;
    API_MDM_FILTER_CONFIG_PARAMS            media_filter_info[4];
    MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ*  metadata_params_for_svc_media;
    MDM_CLIENT_METADATA_SET_INFO            metadata_set_info;
    SYSTEMSTRING_Handle                     sysstr_region_handle = SYSTEMSTRING_NULL_HANDLE;
    API_MDM_MetadataSet_Handle              metadata_handle = API_MDM_INVALID_HANDLE;
    uint32_t                                num_filters = 0;
    uint32_t                                total_svc_list_count = 0;
    uint8_t                                 region_id[30] = {0};
    static bool                             create_property_collection = true;
    uint32_t                                arr_index = 0,property_index;
    uint32_t                                svc_metadata_property = (uint32_t)API_MDM_METADATA_SERVICE_OBJECT;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_CreateDatasetBasedOnRequestType");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Info Req type 0x%X asset_info_details 0x%X user_tag 0x%X",
        asset_info_req_params->asset_info_request_type,asset_info_details,user_tag));

    switch(asset_info_req_params->asset_info_request_type)
    {
        case MDM_MDA_REQUEST_TYPE_SERVICE_MEDIA_INFO:
        {
            mdm_status = MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ),
                                            (void **)&(metadata_params_for_svc_media));
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                MDM_LOG_INFO1(("Asset Info Request Params Struct total_size %u",
                                                sizeof(MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ)));
                mdm_status = MDM_CTRL_AllocateMemory(
                                            sizeof(MDM_CMDC_DATA_FOR_METADATA_REQUEST),
                                            (void **)&(metadata_params_for_svc_media->info.metadata_info));
                if(MDM_INT_STATUS_OK == mdm_status)
                {
                    MDM_LOG_INFO1(("Asset Metadata Request total_size %u",
                                                    sizeof(MDM_CMDC_DATA_FOR_METADATA_REQUEST)));
                    memset(metadata_params_for_svc_media->info.metadata_info, 0x00, sizeof(MDM_CMDC_DATA_FOR_METADATA_REQUEST));
                }
                else
                {
                    MDM_LOG_FATAL(("Failed To allocate mem for Asset matadata request for size 0x%X",
                                    (sizeof(MDM_CMDC_DATA_FOR_METADATA_REQUEST))));
                    MDM_CTRL_FreeMemory(metadata_params_for_svc_media);
                }
            }
            else
            {
                MDM_LOG_FATAL(("Failed To allocate mem for Asset Info Data Struct for size 0x%X",
                                (sizeof(MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ))));
            }

            if(MDM_INT_STATUS_OK == mdm_status)
            {
                /* Set the request type */
                metadata_params_for_svc_media->asset_info_request_type = asset_info_req_params->asset_info_request_type;

                /* Set the Metadata Properties */

                memset(metadata_set_info.metadata_property_list, 0, sizeof(metadata_set_info.metadata_property_list));

                arr_index = (uint32_t)((int32_t)(svc_metadata_property)/MDM_BITS_IN_UINT);
                property_index = (uint32_t)((int32_t)(svc_metadata_property)%MDM_BITS_IN_UINT);

                metadata_set_info.metadata_property_list[arr_index] = 1 << property_index;

                metadata_set_info.num_of_metadata_properties = 1;
                metadata_set_info.metadata_handle[0] = metadata_handle;

                metadata_params_for_svc_media->info.metadata_info->metadata_set_info = &metadata_set_info;

                /* Set the configuration parameters */
                metadata_params_for_svc_media->info.metadata_info->p_config_params.config_type =
                                                API_MDM_REQUEST_CONFIG_TYPE_PARAM_DETAILS;
                metadata_params_for_svc_media->info.metadata_info->p_config_params.config_details.config_params.metadata_handle =
                                                        metadata_handle;
                metadata_params_for_svc_media->info.metadata_info->p_config_params.config_details.config_params.retrieval_type =
                                                            API_MDM_RETRIEVAL_TYPE_SERVICE_LIST;
                metadata_params_for_svc_media->info.metadata_info->p_config_params.config_details.config_params.p_dataset_id = NULL;
                metadata_params_for_svc_media->info.metadata_info->p_config_params.config_details.config_params.user_tag = user_tag;
                metadata_params_for_svc_media->info.metadata_info->p_config_params.config_details.config_params.res_callback =
                                                        (API_MDM_ResponseListenerCb)MDM_MDA_CMDC_Callback;

                num_filters = 0U;

                /* assume we have 10 result in server.
                 *
                 * Result in server : 1  2  3  4  5  6  7  8  9  10
                 *
                 * At very first time request, we should set region id and count filters. As a part of
                 * cmdc result response, we will get number of total count as well result records
                 * now we have to request cmdc like
                 *
                 * filter count:2 region id: xxxx
                 *
                 * we will get result 1 & 2. Once parsed two result we need another two results 3 & 4
                 * now we have to request cmdc like
                 *
                 *  filter count:2 & region id:xxxx & skip_index:1 & locator:locator of result 2
                 *
                 * skip_index: will skip the n results from the server
                 * locator : we must set this filter. then only server will give us proper value. otherwise
                 *           cmdc client will throws error
                 *
                 * skip_index is not equal to zero, then locator filter must be valid (this filters are pair)
                 */

                /* configuring Filter for locator and skip index */

                MDM_LOG_INFO1(("Filter: Service locator 0x%X add 0x%X",
                asset_info_details->info.svc_list_indx_info.service_locator,
                &asset_info_details->info.svc_list_indx_info.service_locator));

                asset_info_details->asset_info_request_type = asset_info_req_params->asset_info_request_type;

                if(SYSTEMSTRING_NULL_HANDLE != asset_info_details->info.svc_list_indx_info.service_locator)
                {
                    media_filter_info[num_filters].filter_type = API_MDM_FILTER_TYPE_LOCATOR;
                    media_filter_info[num_filters].config_info.type = API_MDM_SET_TYPE_SET;
                    media_filter_info[num_filters].config_info.num_of_values = 1;
                    media_filter_info[num_filters].config_info.p_config_value = (void*)
                                                                        &(asset_info_details->info.svc_list_indx_info.service_locator);
                    num_filters++;

                    /* For retry, skip_index should not be incremented */
                    if(!asset_info_details->info.svc_list_indx_info.retry_enabled)
                    {
                       /* CMDC Head End is supporting upto 255 for caching(skip index). so, we shout not
                        * increase the skip index. Now we are caching the service locator of first service in each response
                        * and making skip index as five always to get next set of response from CMDC */
                        asset_info_details->info.svc_list_indx_info.skip_index = MDM_MAX_SVC_COUNT_TO_REQUEST;
                    }
                    media_filter_info[num_filters].filter_type = API_MDM_FILTER_TYPE_SKIP_INDEX;
                    media_filter_info[num_filters].config_info.type = API_MDM_SET_TYPE_SET;
                    media_filter_info[num_filters].config_info.num_of_values = 1;
                    media_filter_info[num_filters].config_info.p_config_value = (void*)&(asset_info_details->info.svc_list_indx_info.skip_index);

                    num_filters++;
                }

                /* configuring Filter for total count */
                total_svc_list_count = MDM_MAX_SVC_COUNT_TO_REQUEST;
                media_filter_info[num_filters].filter_type = API_MDM_FILTER_TYPE_COUNT;
                media_filter_info[num_filters].config_info.type = API_MDM_SET_TYPE_SET;
                media_filter_info[num_filters].config_info.num_of_values = 1;
                media_filter_info[num_filters].config_info.p_config_value = (void*)&total_svc_list_count;

                num_filters++;

                /* Create locator for Region Id */
                sprintf((char *)region_id,"%d",asset_info_req_params->info.svc_list_data->region_id);

                MDM_LOG_INFO1(("region_id:%d %s",
                                                asset_info_req_params->info.svc_list_data->region_id,
                                                region_id));

                mdm_status  = MDM_Utils_CreateString(
                                                (uint8_t *)"eng",
                                                region_id,
                                                &sysstr_region_handle);

                if (MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_FATAL(("Failed to create catalogue id system string"));
                    break;
                }

                /* configuring Filter for region id */
                media_filter_info[num_filters].filter_type = API_MDM_FILTER_TYPE_REGION_ID;
                media_filter_info[num_filters].config_info.type = API_MDM_SET_TYPE_SET;
                media_filter_info[num_filters].config_info.num_of_values = 1;
                media_filter_info[num_filters].config_info.p_config_value = (void*)&sysstr_region_handle;

                num_filters++;

                metadata_params_for_svc_media->info.metadata_info->p_filter_sort_params.num_filters = num_filters;
                metadata_params_for_svc_media->info.metadata_info->p_filter_sort_params.p_filter_params = (API_MDM_FILTER_CONFIG_PARAMS *)media_filter_info;

                 MDM_LOG_INFO1(("filter params:%u",
                                                    sizeof(MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ)));

                MDM_SET_FLAG(metadata_params_for_svc_media->info.metadata_info->config_flag, MDM_MDA_FLAG_CHANGE_CONFIG_PARAM);
                MDM_SET_FLAG(metadata_params_for_svc_media->info.metadata_info->config_flag, MDM_MDA_FLAG_CHANGE_FILTER_PARAM);

                mdm_status= MDM_MDA_CMDC_ConfigureParamsAndPerformRequest(
                                                                    user_tag,
                                                                    create_property_collection,
                                                                    metadata_params_for_svc_media,
                                                                    asset_info_details);
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    MDM_LOG_ERROR(("Metadata set creation failed"));
                }
                create_property_collection = false;

                if(NULL != metadata_params_for_svc_media)
                {
                    if(NULL != metadata_params_for_svc_media->info.metadata_info)
                    {
                        MDM_CTRL_FreeMemory(metadata_params_for_svc_media->info.metadata_info);
                    }
                    MDM_CTRL_FreeMemory(metadata_params_for_svc_media);
                }
            }
        }
        break;

        case MDM_MDA_REQUEST_TYPE_METADATA_INFO:
        {
            mdm_status= MDM_MDA_CMDC_ConfigureParamsAndPerformRequest(
                                                    user_tag,
                                                    (bool)true,
                                                    asset_info_req_params,
                                                    asset_info_details);
        }
        break;

        default:
        {
            MDM_LOG_ERROR(("Unknown Metadata 0x%X",asset_info_req_params->asset_info_request_type));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return mdm_status;
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RetrieveDataPtrForSessionHandle
 *****************************************************************************/
 /*!
 *  \brief            Retrieving the appropriate data structure corresponding to the
 *                    CM session handle
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *  \param[out]       asset_info_ptr - Request info pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveDataPtrForSessionHandle(
                                            uint32_t            cm_session_handle,
                                            MDM_CMDC_ASSET_INFO** asset_info_ptr)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t indx = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_RetrieveDataPtrForSessionHandle");
    MDM_LOG_FN_ENTRY();

    for(indx = 0; indx < f_mdm_cmdc_max_sessions; indx++)
    {
        MDM_LOG_INFO1(("Session handle 0x%X 0x%X",
                    f_mdm_cmdc_asset_info[indx].cm_session_handle,cm_session_handle));

        if(f_mdm_cmdc_asset_info[indx].cm_session_handle == cm_session_handle)
        {
            mdm_status = MDM_INT_STATUS_SLOT_ALREADY_EXISTS;
            *asset_info_ptr = &f_mdm_cmdc_asset_info[indx];
            MDM_LOG_INFO1(("data ptr 0x%X",*asset_info_ptr));
            break;

        }
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return mdm_status;
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RetrieveDataInfoPtrForSessionHandle
 *****************************************************************************/
 /*!
 *  \brief            Retrieving the appropriate data structure corresponding to the
 *                    CM session handle
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *  \param[out]       asset_info_ptr - Request info pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveDataInfoPtrForSessionHandle(
                                            uint32_t            cm_session_handle,
                                            MDM_CMDC_ASSET_INFO** asset_info_ptr)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t indx = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_RetrieveDataInfoPtrForSessionHandle");
    MDM_LOG_FN_ENTRY();

    for(indx = 0; indx < f_mdm_cmdc_max_sessions; indx++)
    {
        MDM_LOG_INFO1(("seesion handle 0x%X 0x%X",
                    f_mdm_cmdc_asset_info[indx].cm_session_handle,cm_session_handle));

        if(f_mdm_cmdc_asset_info[indx].cm_session_handle == cm_session_handle)
        {
            mdm_status = MDM_INT_STATUS_SLOT_ALREADY_EXISTS;
            break;

        }
        if(MDA_CMDC_INVALID_TAG == f_mdm_cmdc_asset_info[indx].cm_session_handle)
        {
            mdm_status = MDM_INT_STATUS_OK;
            break;
        }
        else
        {
            /* */
        }
    }

    if(MDM_INT_STATUS_NOT_OK != mdm_status)
    {
        *asset_info_ptr = &f_mdm_cmdc_asset_info[indx];
        MDM_LOG_INFO1(("data ptr 0x%X",*asset_info_ptr));
    }
    MDM_LOG_FN_EXIT(mdm_status);

    return mdm_status;
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RetrieveDataInfoPtrForTag
 *****************************************************************************/
 /*!
 *  \brief            Retrieving the appropriate data structure corresponding to the
 *                    tag
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *  \param[out]       asset_info_ptr - Request info pointer
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
static MDM_INT_STATUS MDM_MDA_CMDC_RetrieveDataInfoPtrForTag(
                                                    uintptr_t cmdc_tag,
                                                    MDM_CMDC_ASSET_INFO** cmdc_asset_info)
#else
static MDM_INT_STATUS MDM_MDA_CMDC_RetrieveDataInfoPtrForTag(
                                                    uint32_t cmdc_tag,
                                                    MDM_CMDC_ASSET_INFO** cmdc_asset_info)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t indx = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_RetrieveDataInfoPtrForTag");
    MDM_LOG_FN_ENTRY();

    for(indx = 0; indx < f_mdm_cmdc_max_sessions; indx++)
    {
        MDM_LOG_INFO1(("CMDC tag 0x%X 0x%X",
                    f_mdm_cmdc_asset_info[indx].cmdc_data_tag,cmdc_tag));

        if(f_mdm_cmdc_asset_info[indx].cmdc_data_tag == cmdc_tag)
        {
            *cmdc_asset_info = &f_mdm_cmdc_asset_info[indx];
            MDM_LOG_INFO1(("data ptr 0x%X",*cmdc_asset_info));
            mdm_status = MDM_INT_STATUS_OK;
            break;
        }
        else
        {
            /* */
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return mdm_status;
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RetrieveAssetObjectCount
 *****************************************************************************/
 /*!
 *  \brief            Retrieves the Asset Object Count for the appropriate request type
 *
 *  \param[in]        cm_session_handle - CM Session handle
 *
 *  \param[in]        client_src_handle - Unique handle returned bt MDA once the index
 *                                          data was requested and available
 *
 *  \param[in]        object_in_params  - Pointer to the MDM_MDA_METADATA_OBJECT_INFO
 *
 *  \param[out]       num_of_objects    - Number of Object Handles.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetObjectCount(
                                                    uint32_t    cm_session_handle,
                                                    uintptr_t    client_src_handle,
                                                    void*       object_in_params,
                                                    uint32_t*   num_of_objects)
#else
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetObjectCount(
                                                    uint32_t    cm_session_handle,
                                                    uint32_t    client_src_handle,
                                                    void*       object_in_params,
                                                    uint32_t*   num_of_objects)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS                          mdm_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS                           system_status = CMDC_API_STATUS_FAILED;
    MDM_CMDC_ASSET_INFO*                    asset_info_ptr = (MDM_CMDC_ASSET_INFO*)client_src_handle;
    MDM_MDA_METADATA_OBJECT_INFO*           metadata_obj_info = (MDM_MDA_METADATA_OBJECT_INFO*)object_in_params;
    API_MDM_Object_Handle                   mdm_object_handle = 0U;
    CMDC_API_Object_Handle                  retrieval_metadata_hdl = CMDC_API_INVALID_HANDLE;
    API_MDM_METADATA_PROPERTIES             metadata_prop_type;
    API_MDM_RETRIEVAL_TYPE                  metadata_retrieval_type;
    uint32_t                                cmdc_property_id = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_RetrieveAssetObjectCount");
    MDM_LOG_FN_ENTRY();

    cm_session_handle = cm_session_handle;

    /* Copy values into Tempory variable for better code Optimization */
    metadata_prop_type      = metadata_obj_info->metadata_prop_type;
    metadata_retrieval_type = metadata_obj_info->metadata_retrieval_type;

    /*
     * For RMD CMDC cases need to use the actual Object handle & other than RMD,
     * need to use asset_info_ptr response_handle
     */

    /*
     * NOTE: This check is a temporary fix to avoid crash in the Astro Boxes
     * Need to investigate how asset_info_req_params becomes NULL.
     */
    if(NULL != asset_info_ptr->asset_info_req_params)
    {
        if(MDM_CMDC_METADATA_REQUEST_TYPE_RMD ==
                asset_info_ptr->asset_info_req_params->info.metadata_info->metadata_req_type)
        {
            mdm_object_handle = metadata_obj_info->object_handle;
        }
        else
        {
            mdm_object_handle = asset_info_ptr->asset_info_req_info.response_handle;
        }

        if(API_MDM_METADATA_BASE_CONTENT_DATA == metadata_obj_info->metadata_prop_type)
        {
            cmdc_property_id = CMDC_API_PROPERTY_CONTENT_OBJECT;
        }
        else
        {
            if(metadata_prop_type <= (API_MDM_METADATA_PROPERTIES)f_total_individual_prop)
            {
                if(API_MDM_METADATA_RELATED_MATERIAL_LIST == metadata_prop_type)
                {
                    if((API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL == metadata_retrieval_type) ||
                        (API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == metadata_retrieval_type) ||
                        (API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH == metadata_retrieval_type))
                    {
                        cmdc_property_id = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_RELATED_MATERIAL;
                    }
                    else if(API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL == metadata_retrieval_type)
                    {
                        /* By default Content Material List is mapped to CMDC property */
                        cmdc_property_id = f_mdm_prop_mapped_cmdc_prop[metadata_prop_type];
                    }
                    else
                    {
                        /* To avoid PC Lint */
                    }
                }
                else if(API_MDM_METADATA_MEDIA_INFO_LIST == metadata_prop_type)
                {
                    if((API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL == metadata_retrieval_type) ||
                        (API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == metadata_retrieval_type) ||
                        (API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH == metadata_retrieval_type))
                    {
                        cmdc_property_id = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_MEDIA;
                    }
                    else if ((API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER_LIST == metadata_retrieval_type) ||
                            (API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER == metadata_retrieval_type))
                    {
                        cmdc_property_id = CMDC_API_PROPERTY_OFFER_OBJECT_MEDIA;
                    }
                    else if(API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL == metadata_retrieval_type)
                    {
                        /* By default Content Media List is mapped to CMDC property */
                        cmdc_property_id = f_mdm_prop_mapped_cmdc_prop[metadata_prop_type];
                    }
                    else
                    {
                        MDM_LOG_ERROR(("Retrieval Type not valid 0x%X",metadata_retrieval_type));
                    }
                }
                else
                {
                    cmdc_property_id = f_mdm_prop_mapped_cmdc_prop[metadata_prop_type];

                    /*
                                    * For EXTENDED_DESCRIPTION or Star Ratings, need to pass the actual count of number of
                                    * count. As per new requirement, Extended Dscription and Star Ratings wont come as a Array of
                                    * Description. Previously CMDC was giving total number of KEY-VALUE pairs &
                                    * those many num or object Handles.
                                    * Now, only one handle come for Extended Dscription or Star Ratings
                                    */
                    if ((CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_DESCRIPTION == cmdc_property_id)
                          || (CMDC_API_PROPERTY_CONTENT_OBJECT_STAR_RATINGS == cmdc_property_id))
                    {
                        /* Get Property Count */
                        system_status = CMDC_API_Get_PropertyCount(
                                                      mdm_object_handle,
                                                      cmdc_property_id,
                                                      num_of_objects);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            /*
                                                  * If p_num_objects is non_zero, request to get
                                                  * Property Object Handle for EXTENDED_DESCRIPTION & STAR_RATINGS
                                                  */
                            if(0U != *num_of_objects)
                            {
                                /* Get Property Object Handle */
                                if(CMDC_API_STATUS_OK == CMDC_API_Get_PropertyObject(
                                                            mdm_object_handle,
                                                            cmdc_property_id,
                                                            0, /* Always this will be Zero */
                                                            num_of_objects,
                                                            &retrieval_metadata_hdl))
                                {
                                    /* To retrive the Actual count of KEY-VALUE Pair */
                                    mdm_object_handle       = retrieval_metadata_hdl;
                                    if (cmdc_property_id == CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_DESCRIPTION )
                                        cmdc_property_id        = CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_KEY;
                                    else 
                                        cmdc_property_id        = CMDC_API_PROPERTY_STAR_RATINGS_S_KEY;
                                }
                                else
                                {
                                    MDM_LOG_ERROR(("Get Property objects Failed for descriptor"));
                                    mdm_status = MDM_INT_STATUS_NOT_OK;
                                }
                            }
                        }
                        else
                        {
                            MDM_LOG_ERROR(("Get Property Count Failed"));
                            mdm_status = MDM_INT_STATUS_NOT_OK;
                        }
                    }
                }
            }
            else
            {
                MDM_LOG_ERROR(("Property Not Handled 0x%X",metadata_prop_type));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
        }
    }
    else
    {
        MDM_LOG_FATAL(("SUSPECIOUS: asset_info_ptr->asset_info_req_params is NULL"));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    /*
     * If status is OK but, & num_of_objects value ZERO for EXTENDED_DESCRIPTION and STAR RATINGS, 
     * no need to request to GetPropertyCount.
     */
    if((MDM_INT_STATUS_OK == mdm_status) &&
      (CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_DESCRIPTION != cmdc_property_id)  &&
      (CMDC_API_PROPERTY_CONTENT_OBJECT_STAR_RATINGS != cmdc_property_id))
    {
        system_status = CMDC_API_Get_PropertyCount(
                                      mdm_object_handle,
                                      cmdc_property_id,
                                      num_of_objects);
        if(CMDC_API_STATUS_OK != system_status)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_ERROR(("Retrieving Number of  property objects Failed"));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RetrieveAssetObjectHandles
 *****************************************************************************/
 /*!
 *  \brief            Retrieves the Asset Object Handles for the appropriate
 *                     Object Handle.
 *
 *  \param[in]        cm_session_handle    - CM Session handle
 *  \param[in]        client_src_handle    - Pointer to MDM_CMDC_ASSET_INFO.
 *  \param[in]        obj_handle_in_params - Pointer to the
 *                                              MDM_MDA_METADATA_OBJECT_HANDLE_INFO
 *  \param[out]        p_num_handle_requested - Number ot Handles filled by
 *                                              the CMDC Source.
 *  \param[out]        p_metadata_sub_handle - Pointer to the List of Metadata
 *                                              Sub-Handles.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetObjectHandles(
                                uint32_t    cm_session_handle,
                                uintptr_t                   client_src_handle,
                                void*                       obj_handle_in_params,
                                uint32_t                    *p_num_handle_requested,
                                API_MDM_Object_Handle       *p_metadata_sub_handle)
#else
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetObjectHandles(
                                uint32_t                    cm_session_handle,
                                uint32_t                    client_src_handle,
                                void*                       obj_handle_in_params,
                                uint32_t                    *p_num_handle_requested,
                                API_MDM_Object_Handle       *p_metadata_sub_handle)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS                                  mdm_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS                                   system_status = CMDC_API_STATUS_FAILED;
    MDM_CMDC_ASSET_INFO*                            asset_info_ptr = (MDM_CMDC_ASSET_INFO*)client_src_handle;
    MDM_MDA_METADATA_OBJECT_HANDLE_INFO*            metadata_obj_handle_info = NULL;
    API_MDM_Object_Handle                           mdm_object_handle;
    API_MDM_METADATA_PROPERTIES                     metadata_sub_property;
    API_MDM_RETRIEVAL_TYPE                          metadata_retrieval_type;
    uint32_t                                        cmdc_property_id = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_RetrieveAssetObjectHandles");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    cm_session_handle = cm_session_handle;

    metadata_obj_handle_info = (MDM_MDA_METADATA_OBJECT_HANDLE_INFO*)obj_handle_in_params;

    /* Copy values into Tempory variable for better code Optimization */
    metadata_sub_property       = metadata_obj_handle_info->metadata_property;
    metadata_retrieval_type     = metadata_obj_handle_info->metadata_retrieval_type;

    /*
     * For RMD CMDC cases need to use the actual Object handle & other than RMD,
     * need to use asset_info_ptr response_handle
     */
    if(MDM_CMDC_METADATA_REQUEST_TYPE_RMD ==
            asset_info_ptr->asset_info_req_params->info.metadata_info->metadata_req_type)
    {
        mdm_object_handle = metadata_obj_handle_info->object_handle;
    }
    else
    {
        mdm_object_handle = asset_info_ptr->asset_info_req_info.response_handle;
    }

    if(API_MDM_METADATA_BASE_CONTENT_DATA == metadata_sub_property)
    {
        cmdc_property_id = CMDC_API_PROPERTY_CONTENT_OBJECT;
    }
    else
    {
        if(metadata_sub_property <= (API_MDM_METADATA_PROPERTIES)f_total_individual_prop)
        {
            if(API_MDM_METADATA_RELATED_MATERIAL_LIST == metadata_sub_property)
            {
                if((API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL == metadata_retrieval_type) ||
                    (API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == metadata_retrieval_type) ||
                    (API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH == metadata_retrieval_type))
                {
                    cmdc_property_id = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_RELATED_MATERIAL;
                }
                else if(API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL == metadata_retrieval_type)
                {
                    /* By default Content Material List is mapped to CMDC property */
                    cmdc_property_id = f_mdm_prop_mapped_cmdc_prop[metadata_sub_property];
                }
                else
                {
                    /* To avoid PC Lint */
                }
            }
            else if(API_MDM_METADATA_MEDIA_INFO_LIST == metadata_sub_property)
            {
                if((API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL == metadata_retrieval_type) ||
                    (API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == metadata_retrieval_type) ||
                    (API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH == metadata_retrieval_type))
                {
                    cmdc_property_id = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_MEDIA;
                }
                else if ((API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER_LIST == metadata_retrieval_type) ||
                        (API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER == metadata_retrieval_type))
                {
                    cmdc_property_id = CMDC_API_PROPERTY_OFFER_OBJECT_MEDIA;
                }
                else if(API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL == metadata_retrieval_type)
                {
                    /* By default Content Media List is mapped to CMDC property */
                    cmdc_property_id = f_mdm_prop_mapped_cmdc_prop[metadata_sub_property];
                }
                else
                {
                    MDM_LOG_ERROR(("Invalid Retrieval Type %u",metadata_retrieval_type));
                }
            }
            else
            {
                    cmdc_property_id = f_mdm_prop_mapped_cmdc_prop[metadata_sub_property];
            }
        }
        else
        {
            MDM_LOG_ERROR(("Property Not Handled 0x%X",metadata_sub_property));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    if(MDM_INT_STATUS_OK == mdm_status)
    {
        system_status = CMDC_API_Get_PropertyObject(
                                    mdm_object_handle,
                                    cmdc_property_id,
                                    metadata_obj_handle_info->start_index,
                                    p_num_handle_requested,
                                    (CMDC_API_Object_Handle *)p_metadata_sub_handle);
        if(CMDC_API_STATUS_OK != system_status)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_ERROR(("Retrieving Subhandle for the dataset Failed"));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;

}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RequestAssetInfo
 *****************************************************************************/
 /*!
 *  \brief            Requesting the Metadata info based on the appropriate request type
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *  \param[in]        file_status_callbk - CM callback that needs to be invoked once
 *                    the index file is acquired/failed to be acquired
 *  \param[in]        client_src_data - data based on whivh the request will be made to CMDC
 *                          based on the request type
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_RequestAssetInfo(
                    uint32_t                     cm_session_handle,
                    MDM_CM_METADATA_CALLBACK     file_status_callbk,
                    void*                        client_src_data)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_CMDC_ASSET_INFO* asset_info_ptr;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_RequestAssetInfo");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("Session handle 0x%X Callbk 0x%X Client_src_data 0x%X",
                cm_session_handle, file_status_callbk, client_src_data));

    mdm_status = MDM_MDA_CMDC_RetrieveDataInfoPtrForSessionHandle(
                                                    cm_session_handle,
                                                    &asset_info_ptr);
    if(MDM_INT_STATUS_NOT_OK == mdm_status)
    {
        MDM_LOG_FATAL(("No more sessions possible with MDA-CMDC"));
    }
    else
    {
        /* If Session Handle is Fresh one Reset the Request Handle */
        if(MDM_INT_STATUS_OK == mdm_status)
        {
            asset_info_ptr->asset_info_req_info.request_handle = API_MDM_INVALID_HANDLE;
        }

        MDM_LOG_INFO1(("asset_info_ptr 0x%X",asset_info_ptr));

        asset_info_ptr->asset_info_req_params = client_src_data;

        asset_info_ptr->file_status_callbk = file_status_callbk;
        asset_info_ptr->cm_session_handle = cm_session_handle;
#ifdef ENABLE_LP64_SUPPORT
        asset_info_ptr->cmdc_data_tag = (uintptr_t)asset_info_ptr;
#else
        asset_info_ptr->cmdc_data_tag = (uint32_t)asset_info_ptr;
#endif /* ENABLE_LP64_SUPPORT */

        MDM_LOG_INFO1(("cmdc_data_tag 0x%X 0x%X 0x%X",
            asset_info_ptr->cmdc_data_tag,&asset_info_ptr,asset_info_ptr));

        mdm_status = MDM_MDA_CMDC_CreateDatasetBasedOnRequestType(
                                                asset_info_ptr->cmdc_data_tag,
                                                asset_info_ptr->asset_info_req_params,
                                                &asset_info_ptr->asset_info_req_info);
        if(MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("Creating Database failed Failed"));
            /* destroy the cmdc request handle incase of any failure with cmdc/filters */
            MDM_MDA_CMDC_DestroyCMDCRequest(asset_info_ptr->asset_info_req_info.request_handle);
            asset_info_ptr->asset_info_req_info.request_handle = API_MDM_INVALID_HANDLE;
        }
        else
        {
            asset_info_ptr->asset_info_acq_status = MDM_ASSET_INFO_ACQ_STATUS_IN_PROGRESS;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return mdm_status;

}


/******************************************************************************
 *  Function Name : MDM_MDA_RetrieveMetadataByNameFromCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function is used to retrieve metadata property by name
 *
 *  \param[in]        cm_session_handle        - CM Session handle
 *  \param[in]        client_src_handle    - Unique handle returned bt MDA once the index
 *                                           data was requested and available
 *  \param[in]       p_property_name   -  Property Name
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_RetrieveMetadataByNameFromCMDC(
                                uint32_t                    cm_session_handle,
                                uintptr_t                    client_src_handle,
                                void*                       name_medata_param)

#else
MDM_INT_STATUS MDM_MDA_RetrieveMetadataByNameFromCMDC(
                                uint32_t                    cm_session_handle,
                                uint32_t                    client_src_handle,
                                void*                       name_medata_param)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS                      mdm_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS                       system_status = CMDC_API_STATUS_FAILED;
    MDM_MDA_NAME_METADATA_RETRIEVAL *   name_medata_info = NULL;
    CMDC_API_Boolean_Type_t             bool_var = CMDC_API_BOOLEAN_UNDEF;
    API_MDM_Object_Handle               object_handle;
    uint8_t *                           p_property_name = NULL;
    API_MDM_DATA_TYPE                   property_type;
    void *                              p_data = NULL;
    uint32_t                            prop_id = 0U, start_index = 0U, num_of_elements = 0U;
    uint16_t                            str_count = 0U, obj_count = 0U;
    uint8_t                             object_name[MDM_MAX_NAME_OBJECTS] = {0};
    uint8_t                             property_name[MDM_MAX_NAME_OBJECTS] = {0};

    MDM_DECLARE_FUNCTION("MDM_MDA_RetrieveMetadataByNameFromCMDC");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    cm_session_handle = cm_session_handle;
    client_src_handle = client_src_handle;

    name_medata_info    = (MDM_MDA_NAME_METADATA_RETRIEVAL *)name_medata_param;
    object_handle       = name_medata_info->object_handle;
    p_property_name     = name_medata_info->p_property_name;
    property_type       = name_medata_info->property_type;
    p_data              = name_medata_info->p_data;

    while(p_property_name[str_count] != ':')
    {
        if(str_count >= MDM_MAX_NAME_OBJECTS)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }

        /* Return NOT_OK status if there is no delimiter specified */
        if(p_property_name[str_count] == '\0')
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            break;
        }
        object_name[obj_count] = p_property_name[str_count];
        str_count++;
        obj_count++;
    }

    if(mdm_status == MDM_INT_STATUS_OK)
    {
        /* Discard the first delimiter */
        str_count++;

        obj_count = 0U;
        while(p_property_name[str_count]!= '\0')
        {
            if(obj_count >= MDM_MAX_NAME_OBJECTS)
            {
                mdm_status = MDM_INT_STATUS_NOT_OK;
                break;
            }
            property_name[obj_count] = p_property_name[str_count];
            obj_count++;
            str_count++;
        }

        if(mdm_status == MDM_INT_STATUS_OK)
        {
            system_status = CMDC_API_Create_PropertyId(
                                                     object_name,
                                                     property_name,
                                                     &prop_id);
            if(CMDC_API_STATUS_OK == system_status)
            {
                switch(property_type)
                {
                    case API_MDM_DATA_TYPE_BOOL:
                    {
                        system_status = CMDC_API_Get_PropertyBool(
                                                                  object_handle,
                                                                  prop_id,
                                                                  start_index,
                                                                  &num_of_elements,
                                                                  &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,p_data);
                        }
                    }
                    break;

                    case API_MDM_DATA_TYPE_INT:
                    {
                        system_status = CMDC_API_Get_PropertyInt(
                                                          object_handle,
                                                          prop_id,
                                                          start_index,
                                                          &num_of_elements,
                                                          (uint32_t*)p_data);
                    }
                    break;

                    case API_MDM_DATA_TYPE_INT_64:
                    {
                        system_status = CMDC_API_Get_PropertyInt64(
                                                          object_handle,
                                                          prop_id,
                                                          start_index,
                                                          &num_of_elements,
                                                          (xuint64_t*)p_data);
                    }
                    break;

                    case API_MDM_DATA_TYPE_STRING:
                    {
                        system_status = CMDC_API_Create_PropertyString(
                                                             object_handle,
                                                             prop_id,
                                                             start_index,
                                                             &num_of_elements,
                                                             (SYSTEMSTRING_Handle)p_data);
                    }
                    break;

                    case API_MDM_DATA_TYPE_OBJECT:
                    {
                        system_status = CMDC_API_Get_PropertyObject(
                                                          object_handle,
                                                          prop_id,
                                                          start_index,
                                                          &num_of_elements,
                                                          (CMDC_API_Object_Handle*)p_data);
                    }
                    break;

                    case API_MDM_DATA_TYPE_LANG:
                    {
                    system_status = CMDC_API_Create_PropertyLang(
                                                             object_handle,
                                                             prop_id,
                                                             start_index,
                                                             &num_of_elements,
                                                             (SYSTEMLANG_ISO639*)p_data);
                    }
                    break;

                    case API_MDM_DATA_TYPE_TIME:
                    {
                        system_status = CMDC_API_Create_PropertyTime(
                                                             object_handle,
                                                             prop_id,
                                                             start_index,
                                                             &num_of_elements,
                                                             (SYSTEMTIME_TIMEDATE*)p_data);
                    }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid Data Type 0x%X", property_type));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }
            }
            else
            {
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/*lint -e826 */
/* To resolve PC Lint warning: Suspicious pointer-to-pointer conversion
(area too small) */
/******************************************************************************
 *  Function Name : MDM_MDA_GetBaseContentDataFromCMDC
 *****************************************************************************/
 /*!
 *  \brief            Based on the base content data, retrieve the metadata for the
 *                    the number of object handles specified
 *                    can be retrieved
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetBaseContentDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t               start_index,
                                          uint32_t               *num_elements,
                                          API_MDM_DATA           *p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS          mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS           system_status = CMDC_API_STATUS_FAILED;
    SYSTEMLOCATOR_Handle    content_id_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMLOCATOR_Handle    channel_handle = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMLOCATOR_Handle    parent_grp_handle = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMLOCATOR_Handle    content_instance_id_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    MDM_CONTENT_DETAIL      content_detail;
    CU_CONTENT_TYPE         content_source_type = CU_CONTENT_TYPE_INVALID;
    CMDC_API_Boolean_Type_t bool_var = CMDC_API_BOOLEAN_UNDEF;
    uint32_t                cmdc_base_content_prop[MDM_CMDC_MAX_BASE_CONTENT_METADATA_PROPERTIES];
    uint32_t                handle_cnt= 0U ,
                            max_handle_cnt = 0U,
                            total_valid_handles = 0U;
    uint32_t                obj_start_index = 0U,
                            num_of_elements = 1U,
                            data_index = 0U;
    uint16_t                base_content_count = 0U;
    uint32_t                group_type = CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF; /*0u*/


    MDM_DECLARE_FUNCTION("MDM_MDA_GetBaseContentDataFromCMDC");
    MDM_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    MDM_MDA_AggregateCMDCBaseContentProp(cmdc_base_content_prop);

    for(handle_cnt = start_index,data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        MDM_LOG_INFO1(("Object Handle 0x%X", p_object_handle[handle_cnt]));

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            for(base_content_count = 0; base_content_count < MDM_CMDC_MAX_BASE_CONTENT_METADATA_PROPERTIES; base_content_count++)
            {
                /* Need to reset the num_of_elements to default */
                num_of_elements = 1U;

                MDM_LOG_INFO1(("base_content_count %u", base_content_count));

                switch(cmdc_base_content_prop[base_content_count])
                {
                    case CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER:
                    {
                        system_status = CMDC_API_Create_PropertyLocator(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_base_content_prop[base_content_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                   (SYSTEMLOCATOR_Handle*)&content_id_hdl);
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER:
                    {
                        system_status = CMDC_API_Create_PropertyLocator(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_base_content_prop[base_content_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                   (SYSTEMLOCATOR_Handle*)&content_instance_id_hdl);
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_S_PRODUCTION_LOCATION:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_base_content_prop[base_content_count],
                                                                  obj_start_index,
                                                                  &num_of_elements,
                                                                  (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_base_content_data->production_location));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_S_TITLE:
                    {
                        system_status = CMDC_API_Create_PropertyString(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_base_content_prop[base_content_count],
                                                                  obj_start_index,
                                                                  &num_of_elements,
                                                                  (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_base_content_data->title));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE:
                    {
                        system_status = CMDC_API_Create_PropertyString(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_base_content_prop[base_content_count],
                                                                  obj_start_index,
                                                                  &num_of_elements,
                                                                  (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_base_content_data->episode_title));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL:
                    {
                        system_status = CMDC_API_Create_PropertyLocator(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_base_content_prop[base_content_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                   &channel_handle);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            /* Create the System Locator for Channel ID */
                            mdm_status = MDM_MDA_CreateContentIdentifierForChannel(
                                                        CU_CONTENT_SOURCE_CMDC,
                                                        channel_handle,
                                                        (p_data[data_index].request_data_ptr.p_base_content_data->channel_identifier));
                            if(MDM_INT_STATUS_NOT_OK== mdm_status)
                            {
                                system_status = CMDC_API_STATUS_FAILED;
                            }
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_SYSLOC_PARENT_GROUP_ID:
                    {
                        system_status = CMDC_API_Create_PropertyLocator(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_base_content_prop[base_content_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                   &parent_grp_handle);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            /* For Parent_Group ID, content ID should be the Parent Group ID */
                            content_detail.content_id           = parent_grp_handle;
                            content_detail.content_instance_id  = parent_grp_handle;
                            content_detail.other_identifier     = NULL;

                            mdm_status = MDM_MDA_CreateContentIdentifierFromLocator(
                                                        CU_CONTENT_TYPE_GROUP,
                                                        (MDM_CONTENT_DETAIL*)&content_detail,
                                                        (p_data[data_index].request_data_ptr.p_base_content_data->parent_group_identifier));
                            if(MDM_INT_STATUS_OK != mdm_status)
                            {
                                system_status = CMDC_API_STATUS_FAILED;
                            }
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_TYPE:
                    {
                        system_status = CMDC_API_Get_PropertyInt(
                                                p_object_handle[handle_cnt],
                                                cmdc_base_content_prop[base_content_count],
                                                obj_start_index,
                                                &num_of_elements,
                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_base_content_data->content_type));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_SOURCE:
                    {
                        system_status = CMDC_API_Get_PropertyInt(
                                                p_object_handle[handle_cnt],
                                                cmdc_base_content_prop[base_content_count],
                                                obj_start_index,
                                                &num_of_elements,
                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_base_content_data->content_source));
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            /* CQ:01462341 */
                            /* Based on the source Type, create the identifier from the locator */
                            MDM_LOG_INFO1(("Content Source %u",
                                p_data[data_index].request_data_ptr.p_base_content_data->content_source));

                            if((SYSTEMLOCATOR_NULL_HANDLE != content_id_hdl) &&
                                (SYSTEMLOCATOR_NULL_HANDLE != content_instance_id_hdl))
                            {
                                MDM_LOG_INFO1(("content_id_hdl: 0x%X content_instance_id_hdl: 0x%X",
                                        content_id_hdl, content_instance_id_hdl));

                                content_detail.content_id           = content_id_hdl;
                                content_detail.content_instance_id  = content_instance_id_hdl;
                                content_detail.other_identifier     = NULL;

                                /*
                                 * Based on the Content Source Type provided by CMDC, set Content Utility Source Type
                                 */
                                if(API_MDM_CONTENT_SOURCE_TYPE_VOD == p_data[data_index].request_data_ptr.p_base_content_data->content_source)
                                {
                                    content_source_type = CU_CONTENT_TYPE_VOD;
                                }
                                else if (API_MDM_CONTENT_SOURCE_TYPE_GROUP == p_data[data_index].request_data_ptr.p_base_content_data->content_source)
                                {
                                    content_source_type = CU_CONTENT_TYPE_GROUP;
                                }

                                /* Create Content Identifier */
                                if(CU_CONTENT_TYPE_INVALID != content_source_type)
                                {
                                    mdm_status = MDM_MDA_CreateContentIdentifierFromLocator(
                                                            content_source_type,
                                                            (MDM_CONTENT_DETAIL*)&content_detail,
                                                            (p_data[data_index].request_data_ptr.p_base_content_data->content_identifier));
                                    if(MDM_INT_STATUS_OK != mdm_status)
                                    {
                                        system_status = CMDC_API_STATUS_FAILED;
                                    }
                                }
                                else
                                {
                                    MDM_LOG_ERROR(("Invalid Content Source Type: 0x%X", content_source_type));
                                    system_status = CMDC_API_STATUS_FAILED;
                                }
                            }
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_GROUP_TYPE:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                &group_type);

                        /* Maping of CMDC group Type to MDM*/
                        switch(group_type)
                        {
                            case CMDC_API_PB_CONTENT_GROUP_TYPE_SHOW:
                                p_data[data_index].request_data_ptr.p_base_content_data->group_type= API_MDM_CONTENT_GROUP_SHOW;
                            break;

                            case CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES:
                                p_data[data_index].request_data_ptr.p_base_content_data->group_type= API_MDM_CONTENT_GROUP_SERIES;
                            break;

                            case CMDC_API_PB_CONTENT_GROUP_TYPE_PRESENTATION:
                                p_data[data_index].request_data_ptr.p_base_content_data->group_type= API_MDM_CONTENT_GROUP_PRESENTATION;
                            break;

                            case CMDC_API_PB_CONTENT_GROUP_TYPE_PUSH:
                                p_data[data_index].request_data_ptr.p_base_content_data->group_type= API_MDM_CONTENT_GROUP_PUSH;
                            break;

                            default:
                                p_data[data_index].request_data_ptr.p_base_content_data->group_type= API_MDM_CONTENT_GROUP_TYPE_UNDEF;
                            break;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_base_content_data->audio_type));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_base_content_data->aspect_ratio));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_base_content_data->video_format));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_base_content_prop[base_content_count],
                                                               obj_start_index,
                                                               &num_of_elements,
                                                               (uint32_t*)(&p_data[data_index].request_data_ptr.p_base_content_data->event_id));
                       if((CMDC_API_STATUS_OK == system_status) &&
                          (API_MDM_CONTENT_SOURCE_TYPE_LTV ==
                            p_data[data_index].request_data_ptr.p_base_content_data->content_source))
                       {
                            if(((SYSTEMLOCATOR_NULL_HANDLE != content_id_hdl) ||
                               (SYSTEMLOCATOR_NULL_HANDLE != content_instance_id_hdl)) ||
                                (SYSTEMLOCATOR_NULL_HANDLE != channel_handle))
                            {
                                content_detail.content_id = content_id_hdl;
                                content_detail.content_instance_id = content_instance_id_hdl;

                                mdm_status = MDM_MDA_CreateContentIdentifierForEventLocator(
                                                        content_detail,
                                                        channel_handle,
                                                        p_data[data_index].request_data_ptr.p_base_content_data->event_id,
                                                        (p_data[data_index].request_data_ptr.p_base_content_data->content_identifier));
                            }
                       }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING:
                    {
                        mdm_status = MDM_MDA_GetParentalRatingInfo(
                                                                &p_object_handle[handle_cnt],
                                                                &p_data[data_index].request_data_ptr.p_base_content_data->parental_rating_info,
                                                                CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING);
                        if(MDM_INT_STATUS_OK == mdm_status)
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_DURATION:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_base_content_prop[base_content_count],
                                                                  obj_start_index,
                                                                  &num_of_elements,
                                                                  (uint32_t*)(&p_data[data_index].request_data_ptr.p_base_content_data->duration));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_base_content_data->season_number));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_base_content_data->episode_number));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_base_content_data->num_of_members));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME:
                    {
                       system_status = CMDC_API_Create_PropertyTime(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_base_content_prop[base_content_count],
                                                                  obj_start_index,
                                                                  &num_of_elements,
                                                                  (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.p_base_content_data->broadcast_date_time));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_SYSTIME_END_AVAILABILITY:
                    {
                       system_status = CMDC_API_Create_PropertyTime(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_base_content_prop[base_content_count],
                                                                  obj_start_index,
                                                                  &num_of_elements,
                                                                  (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.p_base_content_data->end_availability));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_base_content_data->production_year));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_SERIES_ID:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_base_content_data->series_id));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_STAR_RATING:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_base_content_data->star_rating));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_base_content_prop[base_content_count],
                                                                  obj_start_index,
                                                                  &num_of_elements,
                                                                  (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_base_content_data->user_nibbles));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_B_CATCH_UP:
                    {
                       system_status = CMDC_API_Get_PropertyBool(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_base_content_prop[base_content_count],
                                                               obj_start_index,
                                                               &num_of_elements,
                                                               &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_base_content_data->is_catchup));
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_B_ADULT:
                    {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_base_content_prop[base_content_count],
                                                               obj_start_index,
                                                               &num_of_elements,
                                                               &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_base_content_data->is_adult_content));
                        }
                    }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid Base Content Data 0x%X", cmdc_base_content_prop[base_content_count]));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }
                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = MDM_INT_STATUS_OK;
                }
            }
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.p_base_content_data->self_handle =
                                                p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.p_base_content_data->self_handle =
                                          API_MDM_INVALID_HANDLE;
            }
        }
    }

    if(SYSTEMLOCATOR_NULL_HANDLE != content_id_hdl)
    {
        if(SYSTEMLOCATOR_Delete(content_id_hdl) != SYSTEMLOCATOR_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMLOCATOR_Delete failed for content id"));
        }
    }

    if(SYSTEMLOCATOR_NULL_HANDLE != channel_handle)
    {
        if(SYSTEMLOCATOR_Delete(channel_handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMLOCATOR_Delete failed for channel id"));
        }
    }

    if(SYSTEMLOCATOR_NULL_HANDLE != parent_grp_handle)
    {
        if(SYSTEMLOCATOR_Delete(parent_grp_handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMLOCATOR_Delete failed for parent_grp_handle"));
        }
    }

    if(SYSTEMLOCATOR_NULL_HANDLE != content_instance_id_hdl)
    {
        if(SYSTEMLOCATOR_Delete(content_instance_id_hdl) != SYSTEMLOCATOR_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMLOCATOR_Delete failed for content id"));
        }
    }

    *num_elements = total_valid_handles;
    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetParentalRatingInfo
 *****************************************************************************/
 /*!
 *  \brief            Retrieving the Parental Rating Data for the content ,
 *
 *  \param[in]       p_object_handle        -  Object Handle
 *  \param[out]      parental_rating_data   -  Parental Rating Data
 *  \param[out]      parental_rating_property - CMDC Ptoperty
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetParentalRatingInfo(
                            API_MDM_Object_Handle  *        p_object_handle,
                            API_MDM_PARENTAL_RATING_INFO *  parental_rating_data,
                            uint32_t                        parental_rating_prop)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS system_status= CMDC_API_STATUS_FAILED;
    API_MDM_Object_Handle metadata_sub_handle;
    uint32_t parental_rating_property[MDM_CMDC_MAX_PARENTAL_RATING_PROPERTIES] = {0};
    uint32_t num_parental_objects = 0U;
    uint32_t parental_rating_count = 0U;
    uint32_t start_index = 0, num_of_elements = 1;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetParentalRatingInfo");
    MDM_LOG_FN_ENTRY();

    system_status = CMDC_API_Get_PropertyCount(
                                        *p_object_handle,
                                        parental_rating_prop,
                                        &num_parental_objects);
    if(CMDC_API_STATUS_OK != system_status)
    {
       mdm_status = MDM_INT_STATUS_NOT_OK;
       MDM_LOG_ERROR(("Retrieving Number of  parental property objects Failed"));
    }
    else if(num_parental_objects > 0)
    {
        MDM_LOG_INFO1(("Number of Parental Objects 0x%X",num_parental_objects));

        system_status = CMDC_API_Get_PropertyObject(
                                                    *p_object_handle,
                                                    parental_rating_prop,
                                                    start_index,
                                                    &num_of_elements,
                                                    (CMDC_API_Object_Handle *)&metadata_sub_handle);
        if(CMDC_API_STATUS_OK != system_status)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_ERROR(("Retrieving Subhandle for the parental object Failed"));
        }
        else
        {
            MDM_LOG_INFO1(("Metadata Handle for Parental Info 0x%X",metadata_sub_handle));

            MDM_MDA_AggregateCMDCParentalRatingProperties(parental_rating_property);

            for(parental_rating_count = 0; parental_rating_count < MDM_CMDC_MAX_PARENTAL_RATING_PROPERTIES; parental_rating_count++)
            {
                 start_index = 0;
                 num_of_elements = 1;

                switch(parental_rating_property[parental_rating_count])
                {
                    case CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                metadata_sub_handle,
                                                                parental_rating_property[parental_rating_count],
                                                                start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)&parental_rating_data->parental_rating_scheme);
                    }
                    break;

                    case CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                metadata_sub_handle,
                                                                parental_rating_property[parental_rating_count],
                                                                start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)&parental_rating_data->parental_rating);
                    }
                    break;

                    case CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_ADVISORIES:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                metadata_sub_handle,
                                                                parental_rating_property[parental_rating_count],
                                                                start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)&parental_rating_data->parental_rating_advisories);
                    }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid Parental Rating Data 0x%X", parental_rating_property[parental_rating_count]));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }
                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = MDM_INT_STATUS_OK;
                }
            }
        }
    }
    else
    {
        MDM_LOG_INFO1(("num_parental_objects count is ZERO"));
        mdm_status = MDM_INT_STATUS_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetContentDrmMetaDataFromCMDC
 *****************************************************************************/
 /*!
 *  \brief            Based on the content id, retrieve the DRM
 *                    metadata for the the number of object handles specified
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total elements required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetContentDrmMetaDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Boolean_Type_t bool_var = CMDC_API_BOOLEAN_UNDEF;
    uint32_t cmdc_drm_prop[MDM_CMDC_MAX_CONTENT_DRM_METADATA_PROPERTIES];
    uint32_t handle_cnt= 0U , max_handle_cnt = 0U, total_valid_handles = 0U;
    uint32_t obj_start_index = 0U, num_of_elements = 1U, data_index = 0U;
    uint16_t drm_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetContentDrmMetaDataFromCMDC");
    MDM_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    MDM_MDA_AggregateCMDCContentDrmProp(cmdc_drm_prop);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            for(drm_count = 0; drm_count < MDM_CMDC_MAX_CONTENT_DRM_METADATA_PROPERTIES; drm_count++)
            {
                /* Need to reset the num_of_elements to default */
                num_of_elements = 1U;

                switch(cmdc_drm_prop[drm_count])
                {
                    case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV:
                    {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_drm_prop[drm_count],
                                                                  obj_start_index,
                                                                  &num_of_elements,
                                                                  &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_content_drm_flags->is_ippv));
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV:
                    {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_drm_prop[drm_count],
                                                                  obj_start_index,
                                                                  &num_of_elements,
                                                                  &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_content_drm_flags->is_oppv));
                        }
                    }
                    break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION:
                   {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                 p_object_handle[handle_cnt],
                                                                 cmdc_drm_prop[drm_count],
                                                                 obj_start_index,
                                                                 &num_of_elements,
                                                                 &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_content_drm_flags->is_subscription));
                        }
                   }
                   break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE:
                   {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                 p_object_handle[handle_cnt],
                                                                 cmdc_drm_prop[drm_count],
                                                                 obj_start_index,
                                                                 &num_of_elements,
                                                                 &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_content_drm_flags->is_drmFree));
                        }
                   }
                   break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE:
                   {
                        system_status = CMDC_API_Get_PropertyInt64(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_drm_prop[drm_count],
                                                                  obj_start_index,
                                                                  &num_of_elements,
                                                                  (xuint64_t*)(&p_data[data_index].request_data_ptr.p_content_drm_flags->price));
                   }
                   break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL:
                   {
                        system_status = CMDC_API_Create_PropertyString(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_drm_prop[drm_count],
                                                                  obj_start_index,
                                                                  &num_of_elements,
                                                                  (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_content_drm_flags->currency_symbol));
                   }
                   break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_ISU:
                   {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_drm_prop[drm_count],
                                                               obj_start_index,
                                                               &num_of_elements,
                                                               &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_content_drm_flags->isISU));
                        }
                   }
                   break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_LAST_OFFER_ENDDATETIME:
                   {
                        system_status = CMDC_API_Create_PropertyTime(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_drm_prop[drm_count],
                                                               obj_start_index,
                                                               &num_of_elements,
                                                               (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.p_content_drm_flags->last_offer_enddatetime));
                   }
                   break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION:
                    {
                        system_status = CMDC_API_Create_PropertyTime(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_drm_prop[drm_count],
                                                               obj_start_index,
                                                               &num_of_elements,
                                                               (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.p_content_drm_flags->rental_duration));
                   }
                   break;

                   default:
                   {
                        MDM_LOG_ERROR(("Invalid DRM Data 0x%X", cmdc_drm_prop[drm_count]));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                   }
                   break;
                }
                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = MDM_INT_STATUS_OK;
                }
            }
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.p_content_drm_flags->self_handle =
                                              p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.p_content_drm_flags->self_handle =
                                              API_MDM_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetOfferDrmMetaDataFromCMDC
 *****************************************************************************/
 /*!
 *  \brief            Based on the offer id, retrieve the DRM
 *                    metadata for the the number of object handles specified
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total elements required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetOfferDrmMetaDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS              mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS               system_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Boolean_Type_t     bool_var = CMDC_API_BOOLEAN_UNDEF;
    uint32_t                    cmdc_drm_prop[MDM_CMDC_MAX_OFFER_DRM_METADATA_PROPERTIES];
    uint32_t                    handle_cnt= 0U , max_handle_cnt = 0U, total_valid_handles = 0U;
    uint32_t                    obj_start_index = 0U,
                                num_of_elements = 1U,
                                data_index = 0U;
    uint16_t                    drm_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetOfferDrmMetaDataFromCMDC");
    MDM_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    MDM_MDA_AggregateCMDCOfferDrmProp(cmdc_drm_prop);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            for(drm_count = 0; drm_count < MDM_CMDC_MAX_OFFER_DRM_METADATA_PROPERTIES; drm_count++)
            {
                /* Need to reset the num_of_elements to default */
                num_of_elements = 1U;

                switch(cmdc_drm_prop[drm_count])
                {
                    case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_IPPV:
                    {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_drm_prop[drm_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_offer_drm_flags->is_ippv));
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_OPPV:
                    {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_drm_prop[drm_count],
                                                                  obj_start_index,
                                                                  &num_of_elements,
                                                                  &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_offer_drm_flags->is_oppv));
                        }
                    }
                    break;

                   case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION:
                   {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                 p_object_handle[handle_cnt],
                                                                 cmdc_drm_prop[drm_count],
                                                                 obj_start_index,
                                                                 &num_of_elements,
                                                                 &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_offer_drm_flags->is_subscription));
                        }
                   }
                   break;

                   case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_DRM_FREE:
                   {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                 p_object_handle[handle_cnt],
                                                                 cmdc_drm_prop[drm_count],
                                                                 obj_start_index,
                                                                 &num_of_elements,
                                                                 &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_offer_drm_flags->is_drmFree));
                        }
                   }
                   break;

                   case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_HAS_FECM :
                   {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                 p_object_handle[handle_cnt],
                                                                 cmdc_drm_prop[drm_count],
                                                                 obj_start_index,
                                                                 &num_of_elements,
                                                                 &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_offer_drm_flags->has_fecm));
                        }
                   }
                   break;

                   case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE:
                   {
                        system_status = CMDC_API_Get_PropertyInt64(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_drm_prop[drm_count],
                                                                  obj_start_index,
                                                                  &num_of_elements,
                                                                  (xuint64_t*)(&p_data[data_index].request_data_ptr.p_offer_drm_flags->price));
                   }
                   break;

                   case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                   p_object_handle[handle_cnt],
                                                                  cmdc_drm_prop[drm_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                  (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_offer_drm_flags->currency_symbol));
                   }
                   break;

                   case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_ISU:
                   {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_drm_prop[drm_count],
                                                               obj_start_index,
                                                               &num_of_elements,
                                                               &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_offer_drm_flags->isISU));
                        }
                    }
                    break;

                   case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_BUNDLE:
                   {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_drm_prop[drm_count],
                                                               obj_start_index,
                                                               &num_of_elements,
                                                               &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_offer_drm_flags->is_bundle));
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION:
                    {
                        system_status = CMDC_API_Create_PropertyTime(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_drm_prop[drm_count],
                                                               obj_start_index,
                                                               &num_of_elements,
                                                               (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.p_offer_drm_flags->rental_duration));
                    }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid DRM Data 0x%X", cmdc_drm_prop[drm_count]));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }
                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = MDM_INT_STATUS_OK;
                }
            }
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.p_offer_drm_flags->self_handle =
                                              p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.p_offer_drm_flags->self_handle =
                                              API_MDM_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_GetMediaDataFromCMDC
 *****************************************************************************/
 /*!
 *  \brief            Based on the media list, retrieve the media metadata for the
 *                    the number of object handles specified
 *                    can be retrieved
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetMediaDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
   MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
   MDM_INT_STATUS mdm_valid_handle_status = MDM_INT_STATUS_OK;
   SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
   uint32_t cmdc_media_property[MDM_CMDC_MAX_MEDIA_METADATA_PROPERTIES];
   uint32_t handle_cnt= 0U , max_handle_cnt = 0U, total_valid_handles = 0U;
   uint32_t obj_start_index = 0U, num_of_elements = 1U, data_index = 0U;
   uint16_t base_media_count = 0U;

   MDM_DECLARE_FUNCTION("MDM_MDA_GetMediaDataFromCMDC");
   MDM_LOG_FN_ENTRY();

   max_handle_cnt = *num_elements;

   MDM_MDA_AggregateCMDCMediaProp(cmdc_media_property);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            for(base_media_count = 0; base_media_count < MDM_CMDC_MAX_MEDIA_METADATA_PROPERTIES; base_media_count++)
            {
                /* Need to reset the num_of_elements to default */
                num_of_elements = 1U;

                switch(cmdc_media_property[base_media_count])
                {
                    case CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_media_property[base_media_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_media->media_type));
                    }
                    break;

                    case CMDC_API_PROPERTY_MEDIA_S_URI:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_media_property[base_media_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                   (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_media->uri));
                    }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid Media Data 0x%X", cmdc_media_property[base_media_count]));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }
                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = MDM_INT_STATUS_OK;
                }
            }
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.p_media->self_handle =
                                              p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.p_media->self_handle =
                                                          API_MDM_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetCreditMetadataFromCMDC
 *****************************************************************************/
 /*!
 *  \brief            Based on the credit list, retrieve the credit metadata for the
 *                   the number of object handles specified
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetCreditMetadataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
   uint32_t cmdc_credit_property[MDM_CMDC_MAX_CREDIT_METADATA_PROPERTIES];
    uint32_t handle_cnt= 0U , max_handle_cnt = 0U, total_valid_handles = 0U;
    uint32_t obj_start_index = 0U, num_of_elements = 1U, data_index = 0U;
   uint16_t credit_count = 0U;

   MDM_DECLARE_FUNCTION("MDM_MDA_GetCreditMetadataFromCMDC");
    MDM_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

   MDM_MDA_AggregateCMDCCreditProp(cmdc_credit_property);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++, data_index++)
    {
        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            for(credit_count = 0; credit_count < MDM_CMDC_MAX_CREDIT_METADATA_PROPERTIES; credit_count++)
            {
                /* Need to reset the num_of_elements to default */
                num_of_elements = 1U;

                switch(cmdc_credit_property[credit_count])
                {
                    case CMDC_API_PROPERTY_CREDIT_I_CLASSIFICATION:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_credit_property[credit_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_credit->classification));
                    }
                    break;

                    case CMDC_API_PROPERTY_CREDIT_S_PERSON_TITLE:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_credit_property[credit_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                   (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_credit->person_title));
                    }
                    break;

                    case CMDC_API_PROPERTY_CREDIT_S_PERSON_GIVEN_NAME:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_credit_property[credit_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                   (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_credit->person_given_name));
                    }
                    break;

                    case CMDC_API_PROPERTY_CREDIT_S_PERSON_FAMILY_NAME:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_credit_property[credit_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                   (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_credit->person_family_name));
                    }
                    break;

                    case CMDC_API_PROPERTY_CREDIT_S_ORGANISATION:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_credit_property[credit_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                   (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_credit->organisation));
                    }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid Credit Data 0x%X", cmdc_credit_property[credit_count]));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }
                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = MDM_INT_STATUS_OK;
                }
            }
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.p_credit->self_handle = p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.p_credit->self_handle =
                                                          API_MDM_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetContentInstanceDeliveryMetadataFromCMDC
 *****************************************************************************/
 /*!
 *  \brief           Based on the delivery list, retrieve the content instance
 *                   metadata for the the number of object handles specified
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetContentInstanceDeliveryMetadataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    SYSTEMLOCATOR_Handle content_instance_handle = SYSTEMLOCATOR_NULL_HANDLE;
    uint32_t cmdc_instance_delivery_property[MDM_CMDC_MAX_CONTENT_DELIVERY_PROPERTIES];
    uint32_t handle_cnt= 0U , max_handle_cnt = 0U, total_valid_handles= 0U;
    uint32_t obj_start_index = 0U, num_of_elements = 1U, data_index = 0U;
    uint32_t cmdc_delivery_type = CMDC_API_PB_CONTENT_DELIVERY_TYPE_UNDEF;
    uint16_t instance_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetContentInstanceDeliveryMetadataFromCMDC");
    MDM_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    MDM_MDA_AggregateCMDCInstanceDeliveryProp(cmdc_instance_delivery_property);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            for(instance_count = 0; instance_count < MDM_CMDC_MAX_CONTENT_DELIVERY_PROPERTIES; instance_count++)
            {
                /* Need to reset the num_of_elements to default */
                num_of_elements = 1U;

                switch(cmdc_instance_delivery_property[instance_count])
                {
                    case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I_DELIVERY_TYPE:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_instance_delivery_property[instance_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                &cmdc_delivery_type);

                       MDM_MDA_ConvertCMDCDeliveryTypeToMDMDeliveryType(&cmdc_delivery_type,
                                                                        (&p_data[data_index].request_data_ptr.p_content_instance->deliverytype));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_SYSLOC_INSTANCE_ID:
                    {
                        system_status = CMDC_API_Create_PropertyLocator(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_instance_delivery_property[instance_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                   (SYSTEMLOCATOR_Handle*)(&content_instance_handle));
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            mdm_status = MDM_MDA_CreateContentIdentifierForInstanceDelivery(
                                                        p_data[data_index].request_data_ptr.p_content_instance->deliverytype,
                                                        p_data[data_index].request_data_ptr.p_content_instance->instance_id,
                                                        (p_data[data_index].request_data_ptr.p_content_instance->instance_identifier));
                            if(MDM_INT_STATUS_NOT_OK == mdm_status)
                            {
                                system_status = CMDC_API_STATUS_FAILED;
                            }
                        }
                    }
                    break;


                    case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_URI:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_instance_delivery_property[instance_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_content_instance->uri));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_PHYSICAL_CONTENT_ID:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_instance_delivery_property[instance_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                   (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_content_instance->physical_content_id));
                    }
                    break;


                    case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_KEY_FILE_URL:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_instance_delivery_property[instance_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_content_instance->keyfileurl));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_I64_FILE_SIZE:
                    {
                       system_status = CMDC_API_Get_PropertyInt64(
                                                             p_object_handle[handle_cnt],
                                                             cmdc_instance_delivery_property[instance_count],
                                                             obj_start_index,
                                                             &num_of_elements,
                                                             (xuint64_t*)(void *)(&p_data[data_index].request_data_ptr.p_content_instance->file_size));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_S_DRM_TOKEN:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_instance_delivery_property[instance_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_content_instance->drm_token));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_B_DRM_FREE:
                    {
#if 0 /* To be discussed */
                        system_status = CMDC_API_Get_PropertyBool(
                                                                 p_object_handle[handle_cnt],
                                                                 cmdc_instance_delivery_property[instance_count],
                                                                 obj_start_index,
                                                                 &num_of_elements,
                                                                 (CMDC_API_Boolean_Type_t*)(&p_data[data_index].request_data_ptr.p_content_instance->drm_free));
#endif
                    }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid content instance Data 0x%X", cmdc_instance_delivery_property[instance_count]));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }

                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = MDM_INT_STATUS_OK;
                }
            }
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.p_content_instance->self_handle =
                                                        p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.p_content_instance->self_handle =
                                                    API_MDM_INVALID_HANDLE;
            }
        }
    }

    if(SYSTEMLOCATOR_NULL_HANDLE != content_instance_handle)
    {
        if(SYSTEMLOCATOR_Delete(content_instance_handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMLOCATOR_Delete failed for content instance id"));
        }
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetBaseOfferMetadataFromCMDC
 *****************************************************************************/
 /*!
 *  \brief           Based on the base offer list, retrieve the offer information
 *                   for the the number of object handles specified
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetBaseOfferMetadataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    uint32_t cmdc_offer_property[5];
    uint32_t handle_cnt= 0U , max_handle_cnt = 0U, total_valid_handles = 0U;
    uint32_t obj_start_index = 0U, num_of_elements = 1U, data_index = 0U;
    uint16_t offer_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetBaseOfferMetadataFromCMDC");
    MDM_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    MDM_MDA_AggregateCMDCOfferProp(cmdc_offer_property);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            for(offer_count = 0; offer_count < 5; offer_count++)
            {
                /* Need to reset the num_of_elements to default */
                num_of_elements = 1U;

                switch(cmdc_offer_property[offer_count])
                {
                    case CMDC_API_PROPERTY_OFFER_I_ID:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_offer_property[offer_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_offer_list->offer_id));
                    }
                    break;

                    case CMDC_API_PROPERTY_OFFER_SYSTIME_START_DATETIME:
                    {
                       system_status = CMDC_API_Create_PropertyTime(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_offer_property[offer_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                   (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.p_offer_list->start_date_time));
                    }
                    break;


                    case CMDC_API_PROPERTY_OFFER_SYSTIME_EXPIRY_DATETIME:
                    {
                       system_status = CMDC_API_Create_PropertyTime(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_offer_property[offer_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.p_offer_list->expiry_date_time));
                    }
                    break;

                    case CMDC_API_PROPERTY_OFFER_I_PLANNER_RETENTION_DAYS:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_offer_property[offer_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_offer_list->planner_retention));
                    }
                    break;

                    case CMDC_API_PROPERTY_OFFER_S_DESCRIPTION:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_offer_property[offer_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_offer_list->offer_description));
                    }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid Base Offer data 0x%X", cmdc_offer_property[offer_count]));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }
                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = MDM_INT_STATUS_OK;
                }
            }
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.p_offer_list->self_handle =
                                                    p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.p_offer_list->self_handle =
                                                API_MDM_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*lint -e826 */
/* To resolve PC Lint warning: Suspicious pointer-to-pointer conversion
(area too small) */
/******************************************************************************
 *  Function Name : MDM_MDA_GetBaseClassificationMetadataFromCMDC

 *****************************************************************************/
 /*!
 *  \brief           Based on the base classification list, retrieve the classification
 *                   for the the number of object handles specified
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetBaseClassificationMetadataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS          mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS           system_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Boolean_Type_t bool_var = CMDC_API_BOOLEAN_UNDEF;
    uint32_t                cmdc_classification_property[MDM_MAX_CLASSIFICATION_PROPERTIES];
    uint32_t                handle_cnt= 0U ,
                            max_handle_cnt = 0U,
                            total_valid_handles = 0U;
    uint32_t                obj_start_index = 0U,
                            num_of_elements = 1U,
                            data_index = 0U;
    uint16_t                classification_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetBaseClassificationMetadataFromCMDC");
    MDM_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    MDM_MDA_AggregateCMDCBaseClassificationProp(cmdc_classification_property);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            for(classification_count = 0; classification_count < MDM_MAX_CLASSIFICATION_PROPERTIES; classification_count++)
            {
                /* Need to reset the num_of_elements to default */
                num_of_elements = 1U;

                switch(cmdc_classification_property[classification_count])
                {
                    case CMDC_API_PROPERTY_CLASSIFICATION_S_NAME:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_classification_property[classification_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_classification_details->classification_name));
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_S_KEY:
                    {
                        system_status = CMDC_API_Create_PropertyString(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_classification_property[classification_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_classification_details->classification_key));
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_S_SHORT_NAME:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_classification_property[classification_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_classification_details->short_name));
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_classification_property[classification_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_classification_details->classification_type));
                    }
                    break;


                    case CMDC_API_PROPERTY_CLASSIFICATION_S_RENG_ATTRIBUTES:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_classification_property[classification_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_classification_details->recommend_attributes));
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_EXTENDED_PARENTAL_RATING:
                    {
                        mdm_status = MDM_MDA_GetParentalRatingInfo(
                                                                &p_object_handle[handle_cnt],
                                                                &p_data[data_index].request_data_ptr.p_classification_details->parental_rating_info,
                                                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_EXTENDED_PARENTAL_RATING);
                        if(MDM_INT_STATUS_OK == mdm_status)
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_B_HIDDEN:
                    {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_classification_property[classification_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_classification_details->hidden));
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_B_ADULT:
                    {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_classification_property[classification_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_classification_details->is_adult));
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_B_DEFAULT:
                    {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_classification_property[classification_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(&p_data[data_index].request_data_ptr.p_classification_details->default_peer_classification));
                        }
                    }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid Base Classification data 0x%X", cmdc_classification_property[classification_count]));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }
                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = MDM_INT_STATUS_OK;
                }
            }
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.p_classification_details->self_handle =
                                                    p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.p_classification_details->self_handle =
                                                API_MDM_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}
/*lint +e826 */


/******************************************************************************
 *  Function Name : MDM_MDA_GetMaterialMetadataFromCMDC

 *****************************************************************************/
 /*!
 *  \brief           Based on the material list, retrieve the material data
 *                   for the the number of object handles specified
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetMaterialMetadataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS          mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS           system_status = CMDC_API_STATUS_FAILED;
    SYSTEMLOCATOR_Handle    content_id_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMLOCATOR_Handle    content_instance_id_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMSTRING_Handle     other_identifier_hdl = SYSTEMSTRING_NULL_HANDLE;
    uint32_t                cmdc_material_property[MDM_CMDC_MAX_MATERIAL_PROPERTIES];
    uint32_t                handle_cnt= 0U ,
                            max_handle_cnt = 0U,
                            total_valid_handles = 0U;
    uint32_t                obj_start_index = 0U,
                            num_of_elements = 1U,
                            data_index = 0U;
    uint16_t                material_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetMaterialMetadataFromCMDC");
    MDM_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    MDM_MDA_AggregateCMDCMaterialProp(cmdc_material_property);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            /* Reset the Local Variables */
            content_id_hdl          = SYSTEMLOCATOR_NULL_HANDLE;
            content_instance_id_hdl = SYSTEMLOCATOR_NULL_HANDLE;
            other_identifier_hdl    = SYSTEMSTRING_NULL_HANDLE;

            for(material_count = 0; material_count < MDM_CMDC_MAX_MATERIAL_PROPERTIES; material_count++)
            {
                /* Need to reset the num_of_elements to default */
                num_of_elements = 1U;

                switch(cmdc_material_property[material_count])
                {
                    case CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_material_property[material_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.p_material->classification_type));
                    }
                    break;

                    case CMDC_API_PROPERTY_MATERIAL_I_TYPE:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_material_property[material_count],
                                                                   obj_start_index,
                                                                   &num_of_elements,
                                                                   (uint32_t*)(&p_data[data_index].request_data_ptr.p_material->content_type));
                    }
                    break;

                    case CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID:
                    {
                       system_status = CMDC_API_Create_PropertyLocator(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_material_property[material_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                &content_id_hdl);
                    }
                    break;

                    case CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID:
                    {
                       system_status = CMDC_API_Create_PropertyLocator(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_material_property[material_count],
                                                                obj_start_index,
                                                                &num_of_elements,
                                                                &content_instance_id_hdl);
                    }
                    break;

                    case CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER:
                    {
                        system_status = CMDC_API_Create_PropertyString(
                                                                 p_object_handle[handle_cnt],
                                                                 cmdc_material_property[material_count],
                                                                 obj_start_index,
                                                                 &num_of_elements,
                                                                 &other_identifier_hdl);
                    }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid Material data 0x%X", cmdc_material_property[material_count]));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }

                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = MDM_INT_STATUS_OK;
                }
            }

            if(MDM_INT_STATUS_OK == mdm_status)
            {
                /* Create Material Content Identifier */
                (void)MDM_MDA_CreateMaterialContentIdentifier(
                                       content_id_hdl,
                                       content_instance_id_hdl,
                                       other_identifier_hdl,
                                       &p_data[data_index]);
                p_data[data_index].request_data_ptr.p_material->self_handle =
                                                p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.p_material->self_handle =
                                            API_MDM_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetCatalogueMetaDataFromCMDC
 *****************************************************************************/
 /*!
 *  \brief           Based on the metadata property retrieve the data from CMDC
 *
 *  \param[in]       cmdc_metadata_property  -  cmdc metadat property
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetCatalogueMetaDataFromCMDC(
                                      uint32_t                cmdc_metadata_property,
                                      API_MDM_Object_Handle  *p_object_handle,
                                      uint32_t                start_index,
                                      uint32_t                *num_elements,
                                      API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    uint32_t handle_cnt= 0U , max_handle_cnt = 0U, num_of_elements = 1U;
    uint32_t data_index = 0U, total_valid_handles = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetCatalogueMetaDataFromCMDC");
    MDM_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    for(handle_cnt = 0U, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            /* Need to reset the num_of_elements to default */
            num_of_elements = 1U;

            switch(cmdc_metadata_property)
            {
                case CMDC_API_PROPERTY_CATALOGUE_ID_OBJECT:
               {
                    system_status = CMDC_API_Create_PropertyString(
                                         p_object_handle[handle_cnt],
                                         CMDC_API_PROPERTY_CATALOGUE_S_ID,
                                         start_index,
                                         &num_of_elements,
                                         &(p_data[data_index].request_data_ptr.p_catalogue_id->catalogue_id));
                }
                break;

                default:
                {
                    MDM_LOG_ERROR(("Invalid Metadata Property 0x%X",
                                                cmdc_metadata_property));
                }
                break;
            }
        }

        if(CMDC_API_STATUS_OK == system_status)
        {
            p_data[data_index].request_data_ptr.p_catalogue_id->self_handle = *p_object_handle;

            mdm_status = MDM_INT_STATUS_OK;
            total_valid_handles++;
        }
        else
        {
            p_data[data_index].request_data_ptr.p_catalogue_id->self_handle = API_MDM_INVALID_HANDLE;
        }
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_GetMetadataListFromCMDC
 *****************************************************************************/
 /*!
 *  \brief           Based on the list property, retrieve the material data
 *                   for the the number of object handles specified
 *                   API_MDM_METADATA_AWARDS_LIST,.API_MDM_METADATA_CRITICS_REVIEW_LIST
 *                   API_MDM_METADATA_KEYWORDS_LIST , API_MDM_METADATA_AUDIO_LANG_LIST
 *                   API_MDM_METADATA_SUBTITLE_LANG_LIST, API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS
 *
 *  \param[in]       cmdc_metadata_property  -  cmdc metadat property
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetMetadataListFromCMDC(
                                          uint32_t                cmdc_metadata_property,
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    uint32_t handle_cnt= 0U , max_handle_cnt = 1U;
    uint32_t data_index = 0U, num_of_elements =0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetMetadataListFromCMDC");
    MDM_LOG_FN_ENTRY();

    /* For List Properties No paging Support */
    for(handle_cnt = 0U, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        /* Copy given num_elements to tempory variable */
        num_of_elements = *num_elements;

        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            switch(cmdc_metadata_property)
            {
                case CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO:
                {
                    system_status = CMDC_API_Create_PropertyString(
                                                      p_object_handle[handle_cnt],
                                                      cmdc_metadata_property,
                                                      start_index,
                                                      &num_of_elements,
                                                      (SYSTEMSTRING_Handle*)(p_data[data_index].request_data_ptr.p_awards_info));
                }
                break;

                case CMDC_API_PROPERTY_CONTENT_S_CRITICS_REVIEW:
                {
                    system_status = CMDC_API_Create_PropertyString(
                                                          p_object_handle[handle_cnt],
                                                          cmdc_metadata_property,
                                                          start_index,
                                                          &num_of_elements,
                                                          (SYSTEMSTRING_Handle*)(p_data[data_index].request_data_ptr.p_critics_review));
                }
                break;

                case CMDC_API_PROPERTY_CONTENT_S_KEYWORDS:
                {
                    system_status = CMDC_API_Create_PropertyString(
                                                          p_object_handle[handle_cnt],
                                                          cmdc_metadata_property,
                                                          start_index,
                                                          &num_of_elements,
                                                          (SYSTEMSTRING_Handle*)(p_data[data_index].request_data_ptr.p_keywords));
                }
                break;

                case CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS:
                {
                    system_status = CMDC_API_Create_PropertyString(
                                                      p_object_handle[handle_cnt],
                                                      cmdc_metadata_property,
                                                      start_index,
                                                      &num_of_elements,
                                                      (SYSTEMSTRING_Handle*)(p_data[data_index].request_data_ptr.p_audio_lang));
                }
                break;

                case CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS:
                {
                    system_status = CMDC_API_Create_PropertyString(
                                                      p_object_handle[handle_cnt],
                                                      cmdc_metadata_property,
                                                      start_index,
                                                      &num_of_elements,
                                                      (SYSTEMSTRING_Handle*)(p_data[data_index].request_data_ptr.p_subtitle_lang));
                }
                break;

                case CMDC_API_PROPERTY_CONTENT_S_CLASSIFICATION_KEY:
                {
                    system_status = CMDC_API_Create_PropertyString(
                                                      p_object_handle[handle_cnt],
                                                      cmdc_metadata_property,
                                                      start_index,
                                                      &num_of_elements,
                                                      (SYSTEMSTRING_Handle*)(p_data[data_index].request_data_ptr.p_content_classfication_keys));
                }
                break;

                default:
                {
                    MDM_LOG_ERROR(("Invalid Metadata Property 0x%X", cmdc_metadata_property));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }
                break;
            }
            if(CMDC_API_STATUS_OK != system_status)
            {
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }
            }
            else
            {
                mdm_status = MDM_INT_STATUS_OK;
            }
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_Get64BitMetaDataFromCMDC
 *****************************************************************************/
 /*!
 *  \brief           Based on the 64 bit property retrieve the data from CMDC
 *                   for the the number of object handles specified
 *                   API_MDM_METADATA_CONTENT_ID_EXPIRY , API_MDM_METADATA_SERIES_ID_EXPIRY
 *
 *  \param[in]       cmdc_metadata_property  -  cmdc metadat property
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_Get64BitMetaDataFromCMDC(
                                          uint32_t                cmdc_metadata_property,
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    uint32_t handle_cnt= 0U , max_handle_cnt = 0U, total_valid_handles = 0U;
    uint32_t obj_start_index = 0U , num_of_elements = 1U, data_index = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_Get64BitMetaDataFromCMDC");
    MDM_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        /* Need to reset the num_of_elements to default */
        num_of_elements = 1U;

        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            total_valid_handles++;

            switch(cmdc_metadata_property)
            {
                case CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME:
                case CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME:
                {
                    system_status = CMDC_API_Get_PropertyInt64(
                                                      p_object_handle[handle_cnt],
                                                      cmdc_metadata_property,
                                                      obj_start_index,
                                                      &num_of_elements,
                                                      (xuint64_t*)(void *)(p_data[data_index].request_data_ptr.p_id_expiry));
                 }
                 break;

                 default:
                 {
                    MDM_LOG_ERROR(("Invalid 64 Bit Metadata Property 0x%X", cmdc_metadata_property));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                 }
                 break;
            }
            if(CMDC_API_STATUS_OK != system_status)
            {
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }
            }
            else
            {
                mdm_status = MDM_INT_STATUS_OK;
            }
        }
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetGenreMetaDataFromCMDC

 *****************************************************************************/
 /*!
 *  \brief           Retrieving the Genre based on the content handle
 *                   for the the number of object handles specified
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetGenreMetaDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle genre_data_handle = SYSTEMSTRING_NULL_HANDLE;
    uint32_t handle_cnt= 0U , max_handle_cnt = 1U, data_index = 0U, max_genre_handle = 1;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetGenreMetaDataFromCMDC");
    MDM_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            max_genre_handle = 1U;
            genre_data_handle = NULL;

            system_status = CMDC_API_Create_PropertyString(
                                                  p_object_handle[0],
                                                  CMDC_API_PROPERTY_CONTENT_S_GENRE,
                                                  handle_cnt,
                                                  &max_genre_handle,
                                                 (SYSTEMSTRING_Handle*)(&genre_data_handle));
            if(CMDC_API_STATUS_OK != system_status)
            {
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }
            }
            else
            {
                /* Retrieve the Integer values from the System String */
                mdm_status = MDM_MDA_RetrieveGenreDataFromString(
                                                            &genre_data_handle,
                                                            (p_data[data_index].request_data_ptr.p_content_genre));
            }
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetExtendedDescMetaDataFromCMDC

 *****************************************************************************/
 /*!
 *  \brief           Retrieving the extended description based on the content handle
 *                   for the the number of object handles specified
 *                   MDM expects the number of object_handle is equals to ONE.
 *
 *                  KEY_VALUE always comes as a pair.
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_elements           -  no of element required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetExtendedDescMetaDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS           system_status = CMDC_API_STATUS_FAILED;
    uint32_t                num_of_elements= 0U , temp_num_of_elements = 1U,
                            data_index = 0U, total_valid_handles = 0U;
    SYSTEMSTRING_Handle *   sys_handle_ptr = SYSTEMSTRING_NULL_HANDLE;
    API_MDM_Object_Handle   obj_handle;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetExtendedDescMetaDataFromCMDC");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Copy the parameter to the local variables */
        num_of_elements     = *num_elements;

        if(API_MDM_INVALID_HANDLE == *p_object_handle)
        {
            MDM_LOG_FATAL(("Invalid Object Handle"));
            break;
        }

        /* Get Property Object Handle */
        if(CMDC_API_STATUS_OK != CMDC_API_Get_PropertyObject(
                                    *p_object_handle,
                                    CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_DESCRIPTION,
                                    0, /* Always this will be Zero */
                                    &temp_num_of_elements, /* Default count is 1 */
                                    &obj_handle))
        {
             MDM_LOG_ERROR(("CMDC_API_Get_PropertyObject for EXTENDED_DESCRIPTION"));
            break;
        }

        /* Allocate a memory for System String Handles */
        mdm_status = MDM_CTRL_AllocateMemory(
                        (num_of_elements * sizeof(SYSTEMSTRING_Handle)),
                        (void **)&sys_handle_ptr);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Allocation for max request array failed"));
            break;
        }

        /* make default self_handle in p_data as API_MDM_INVALID_HANDLE */
        for(data_index = 0;
            data_index < num_of_elements;
            data_index++)
        {
            p_data->request_data_ptr.p_extended_desc_data[data_index].self_handle =
                                                API_MDM_INVALID_HANDLE;
        }

        /* memset the System String Pointer for reuse */
        memset((void *)sys_handle_ptr, 0, (num_of_elements * sizeof(SYSTEMSTRING_Handle)));

        /* Retrieve KEY System Strings for Extended Description */
        system_status = CMDC_API_Create_PropertyString(
                            obj_handle,
                            CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_KEY,
                            start_index,
                            &num_of_elements,
                            sys_handle_ptr);
        if(CMDC_API_STATUS_OK == system_status)
        {
            /* Fill the System String values in the p_data pointer of Application */
            for(data_index = 0;
                data_index < num_of_elements;
                data_index++)
            {
                p_data->request_data_ptr.p_extended_desc_data[data_index].desc_key =
                                    sys_handle_ptr[data_index];
            }

            /* memset the System String Pointer for reuse */
            memset((void *)sys_handle_ptr, 0, (num_of_elements * sizeof(SYSTEMSTRING_Handle)));

            /* Retrieve VALUE System Strings for Extended Description */
            system_status = CMDC_API_Create_PropertyString(
                            obj_handle,
                            CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_VALUE,
                            start_index,
                            &num_of_elements,
                            sys_handle_ptr);
            if(CMDC_API_STATUS_OK == system_status)
            {
                /* Fill the System String values in the p_data pointer of Application */
                for(data_index = 0;
                    data_index < num_of_elements;
                    data_index++)
                {
                    p_data->request_data_ptr.p_extended_desc_data[data_index].desc_handle =
                                        sys_handle_ptr[data_index];
                    p_data->request_data_ptr.p_extended_desc_data[data_index].self_handle =
                                                *p_object_handle;
                    total_valid_handles++;
                }
            }
            else
            {
                MDM_LOG_ERROR(("CMDC_API_Create_PropertyString failed for VALUE"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
        }
        else
        {
            MDM_LOG_ERROR(("CMDC_API_Create_PropertyString failed for KEY"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    } while(false);

    /* Free the System String Pointer Memory */
    if(NULL != sys_handle_ptr)
    {
        (void)MDM_CTRL_FreeMemory(sys_handle_ptr);
        sys_handle_ptr = NULL;
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_GetStarRatingsMetaDataFromCMDC

 *****************************************************************************/
 /*!
 *  \brief           Retrieving the star ratings based on the content handle
 *                   for the the number of object handles specified
 *                   MDM expects the number of object_handle is equals to ONE.
 *
 *                  KEY_VALUE always comes as a pair.
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_elements           -  no of element required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetStarRatingsMetaDataFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS           system_status = CMDC_API_STATUS_FAILED;
    uint32_t                num_of_elements= 0U , temp_num_of_elements = 1U,
                            data_index = 0U, total_valid_handles = 0U,values=0U;
    SYSTEMSTRING_Handle *   sys_handle_ptr = SYSTEMSTRING_NULL_HANDLE;
    API_MDM_Object_Handle   obj_handle;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetStarRatingsMetaDataFromCMDC");
    MDM_LOG_FN_ENTRY();

    do
    {
        /* Copy the parameter to the local variables */
        num_of_elements     = *num_elements;

        if(API_MDM_INVALID_HANDLE == *p_object_handle)
        {
            MDM_LOG_FATAL(("Invalid Object Handle"));
            break;
        }

        /* Get Property Object Handle */
        if(CMDC_API_STATUS_OK != CMDC_API_Get_PropertyObject(
                                    *p_object_handle,
                                    CMDC_API_PROPERTY_CONTENT_OBJECT_STAR_RATINGS,
                                    0, /* Always this will be Zero */
                                    &temp_num_of_elements, /* Default count is 1 */
                                    &obj_handle))
        {
            MDM_LOG_ERROR(("CMDC_API_Get_PropertyObject for STAR_RATINGS"));
            break;
        }

        /* Allocate a memory for System String Handles */
        mdm_status = MDM_CTRL_AllocateMemory(
                        (num_of_elements * sizeof(SYSTEMSTRING_Handle)),
                        (void **)&sys_handle_ptr);
        if (MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_FATAL(("Allocation for max request array failed"));
            break;
        }

       /* make default self_handle in p_data as API_MDM_INVALID_HANDLE */
        for(data_index = 0;
            data_index < num_of_elements;
            data_index++)
        {
            p_data->request_data_ptr.p_star_ratings_data[data_index].self_handle =
                                                API_MDM_INVALID_HANDLE;
        }

        /* memset the System String Pointer for reuse */
        memset((void *)sys_handle_ptr, 0, (num_of_elements * sizeof(SYSTEMSTRING_Handle)));

        /* Retrieve KEY System strings for star ratings */
        system_status = CMDC_API_Create_PropertyString(
                            obj_handle,
                            CMDC_API_PROPERTY_STAR_RATINGS_S_KEY,
                            start_index,
                            &num_of_elements,
                            sys_handle_ptr);

        if(CMDC_API_STATUS_OK == system_status)
        {
            /* Fill the System String values in the p_data pointer of Application */
            for(data_index = 0;
                data_index < num_of_elements;
                data_index++)
            {
                p_data->request_data_ptr.p_star_ratings_data[data_index].desc_key =
                                    sys_handle_ptr[data_index];
            }
            /* memset the System String Pointer for reuse */
            memset((void *)sys_handle_ptr, 0, (num_of_elements * sizeof(SYSTEMSTRING_Handle)));

            /* Retrieve VALUE System Strings for Extended Description */

            system_status = CMDC_API_Get_PropertyInt(obj_handle,
                                              CMDC_API_PROPERTY_STAR_RATINGS_I_VALUE,
                                              start_index,
                                              &num_of_elements,
                                              &values);

            if(CMDC_API_STATUS_OK == system_status)
            {
                /* Fill the System String values in the p_data pointer of Application */
                for(data_index = 0;
                    data_index < num_of_elements;
                    data_index++)
                {
                    p_data->request_data_ptr.p_star_ratings_data[data_index].desc_value=
                                        values;
                    p_data->request_data_ptr.p_star_ratings_data[data_index].self_handle =
                                                *p_object_handle;
                    total_valid_handles++;
                }
            }
            else
            {
                MDM_LOG_ERROR(("CMDC_API_Create_PropertyLocator failed for VALUE"));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
        }
        else
        {
            MDM_LOG_ERROR(("CMDC_API_Create_PropertyString failed for KEY"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    } while(false);

    /* Free the System String Pointer Memory */
    if(NULL != sys_handle_ptr)
    {
        (void)MDM_CTRL_FreeMemory(sys_handle_ptr);
        sys_handle_ptr = NULL;
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetMetaDataFromCMDC
 *****************************************************************************/
 /*!
 *  \brief           Based on the metadata property retrieve the data from CMDC
 *
 *  \param[in]       cmdc_metadata_property  -  cmdc metadat property
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetMetaDataFromCMDC(
                                          uint32_t                cmdc_metadata_property,
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Boolean_Type_t bool_var = CMDC_API_BOOLEAN_UNDEF;
    uint32_t handle_cnt= 0U , max_handle_cnt = 0U, num_of_elements = 1U;
    uint32_t data_index = 0U, total_valid_handles = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetMetaDataFromCMDC");
    MDM_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

/*
 * API_MDM_METADATA_CLASSIFICATION_FILTERS
 */
    for(handle_cnt = 0U, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        /* Need to reset the num_of_elements to default */
        num_of_elements = 1U;

        if(API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            switch(cmdc_metadata_property)
            {
                case CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS:
                case CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS:
                case CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS:
                case CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG:
                case CMDC_API_PROPERTY_CONTENT_S_BROADCASTER:
                case CMDC_API_PROPERTY_CONTENT_S_LOCATOR:
                case CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR:
                case CMDC_API_PROPERTY_CLASSIFICATION_S_DESCRIPTION:
                case CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME:
                case CMDC_API_PROPERTY_OFFER_S_OFFER_PAYLOAD:
                case CMDC_API_PROPERTY_CONTENT_S_URI:
                case CMDC_API_PROPERTY_CLASSIFICATION_S_ROOT_TYPE:
                case CMDC_API_PROPERTY_OFFER_S_NAME:
                case CMDC_API_PROPERTY_CONTENT_S_PROVIDER:
                {
                    system_status = CMDC_API_Create_PropertyString(
                                                 p_object_handle[handle_cnt],
                                                 cmdc_metadata_property,
                                                 start_index,
                                                 &num_of_elements,
                                                 (SYSTEMSTRING_Handle*)(p_data[data_index].request_data_ptr.p_extended_content_data));
                }
                break;

                case CMDC_API_PROPERTY_CONTENT_B_HDCP:
                case CMDC_API_PROPERTY_CONTENT_B_MACRO_VISION:
                case CMDC_API_PROPERTY_CONTENT_B_AUDIO_DESCRIPTION:
                case CMDC_API_PROPERTY_CONTENT_B_MIX_SOURCE:
                case CMDC_API_PROPERTY_CONTENT_B_MIX_CONTENT_ID:
                case CMDC_API_PROPERTY_CONTENT_B_HOH_SUBTITLE:
                case CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF:
                {
                    bool_var = CMDC_API_BOOLEAN_UNDEF;
                    system_status = CMDC_API_Get_PropertyBool(
                                                 p_object_handle[handle_cnt],
                                                 cmdc_metadata_property,
                                                 start_index,
                                                 &num_of_elements,
                                                 &bool_var);
                    if(CMDC_API_STATUS_OK == system_status)
                    {
                        MDM_MDA_ConvertCMDCBoolToMDMBool(bool_var,(p_data[data_index].request_data_ptr.p_extended_content_data));
                    }
                }
                break;


                case CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION:
                case CMDC_API_PROPERTY_CONTENT_I_SCORE:
                case CMDC_API_PROPERTY_CONTENT_I_ORDER_NUM:
                case CMDC_API_PROPERTY_CLASSIFICATION_I_NUMOFCONTENT:
                case CMDC_API_PROPERTY_OFFER_I_PRIORITY:
                {
                    system_status = CMDC_API_Get_PropertyInt(
                                                 p_object_handle[handle_cnt],
                                                 cmdc_metadata_property,
                                                 start_index,
                                                 &num_of_elements,
                                                 (uint32_t*)(p_data[data_index].request_data_ptr.p_extended_content_data));
                }
                break;

                case CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME:
                case CMDC_API_PROPERTY_OFFER_SYSTIME_LASTBUY_DATETIME:
                {
                    system_status = CMDC_API_Create_PropertyTime(
                                                 p_object_handle[handle_cnt],
                                                 cmdc_metadata_property,
                                                 start_index,
                                                 &num_of_elements,
                                                 (SYSTEMTIME_TIMEDATE*)(p_data[data_index].request_data_ptr.p_extended_content_data));
                }
                break;

                case CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER:
                {
                       system_status = CMDC_API_Create_PropertyLocator(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_metadata_property,
                                                                   start_index,
                                                                   &num_of_elements,
                                                                   (SYSTEMLOCATOR_Handle*)(p_data[data_index].request_data_ptr.p_extended_content_data));
                }
                break;

                 default:
                 {
                    MDM_LOG_ERROR(("Invalid Metadata Property 0x%X", cmdc_metadata_property));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                 }
                 break;
            }
            if(CMDC_API_STATUS_OK != system_status)
            {
                if(MDM_INT_STATUS_OK != mdm_status)
                {
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }
            }
            else
            {
                mdm_status = MDM_INT_STATUS_OK;
                total_valid_handles++;
            }
        }
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_GetOOBMetaDataFromCMDC
 *****************************************************************************/
 /*!
 *  \brief           Retrieves OOB metadata properties from CMDC
 *
 *  \param[in]       cmdc_metadata_property  -  cmdc metadat property
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetOOBMetaDataFromCMDC(
                                          uint32_t                cmdc_metadata_property,
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    uint32_t handle_cnt= 0U , max_handle_cnt = 0U, num_of_elements = 1U;
    uint32_t temp_media_type = 0U, data_index = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetOOBMetaDataFromCMDC");
    MDM_LOG_FN_ENTRY();

    /* To remove PCLINT warning */
    cmdc_metadata_property = cmdc_metadata_property;
    start_index            = start_index;

    max_handle_cnt = *num_elements;

    for(handle_cnt = 0U; handle_cnt < max_handle_cnt; handle_cnt++)
    {
        num_of_elements = 1;
        system_status = CMDC_API_Get_PropertyInt(
                                                p_object_handle[handle_cnt],
                                                CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TYPE ,
                                                0,
                                                &num_of_elements,
                                                (uint32_t*)(&temp_media_type));
        if (CMDC_API_STATUS_OK != system_status)
        {
            MDM_LOG_ERROR(("Retrieving CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TYPE failed with status 0x%X",system_status ));
            break;
        }

        if (temp_media_type == p_data[data_index].request_data_ptr.p_oob_info->server_type)
        {
            MDM_LOG_INFO1(("OOB server type of %d is getting copied",temp_media_type));

            num_of_elements = 1;
            system_status = CMDC_API_Create_PropertyString(
                                                        p_object_handle[handle_cnt],
                                                        CMDC_API_PROPERTY_ON_DEMAND_SERVER_S_URI,
                                                        0,
                                                        &num_of_elements,
                                                        (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_oob_info->url_path));

            num_of_elements = 1;

            system_status = CMDC_API_Get_PropertyInt(
                                                    p_object_handle[handle_cnt],
                                                    CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TIMEOUT,0,
                                                    &num_of_elements,
                                                    &p_data[data_index].request_data_ptr.p_oob_info->retry_timeout);


            num_of_elements = 1;

            system_status = CMDC_API_Get_PropertyInt(
                                                p_object_handle[handle_cnt],
                                                CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_RETRIES,0,
                                                &num_of_elements,
                                                &p_data[data_index].request_data_ptr.p_oob_info->retry_count);

            mdm_status = MDM_INT_STATUS_OK;
            break;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_GetClassificationIdMapFromCMDC
 *****************************************************************************/
 /*!
 *  \brief           Retrieves classification lookup ID properties from CMDC
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetClassificationIdMapFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    uint32_t cmdc_cid_map_property[MDM_CMDC_MAX_CLASSIFICATION_ID_MAP_PROPERTIES];
    uint32_t handle_cnt= 0U , total_valid_handles = 0U;
    uint32_t obj_start_index = 0U, num_of_elements = 1U, data_index = 0U;
    uint16_t cid_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetClassificationIdMapFromCMDC");
    MDM_LOG_FN_ENTRY();

    MDM_MDA_AggregateCMDCClassificationIdMapProp(cmdc_cid_map_property);

    for (handle_cnt = start_index, data_index = 0U; handle_cnt < *num_elements; handle_cnt++, data_index++)
    {
        if (API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if (mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            for (cid_count = 0; cid_count < MDM_CMDC_MAX_CLASSIFICATION_ID_MAP_PROPERTIES; cid_count++)
            {
                /* Need to reset the num_of_elements to default */
                num_of_elements = 1U;

                switch (cmdc_cid_map_property[cid_count])
                {
                    case CMDC_API_PROPERTY_CLASSIFICATION_ID_MAPPING_S_CLASSIFICATION_KEY:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                           p_object_handle[handle_cnt],
                                           cmdc_cid_map_property[cid_count],
                                           obj_start_index,
                                           &num_of_elements,
                                           (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.p_cid_map->classification_key));
                    }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid Classification ID Map Data 0x%X", cmdc_cid_map_property[cid_count]));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }
                if (CMDC_API_STATUS_OK != system_status)
                {
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = MDM_INT_STATUS_OK;
                }
            }
            if (MDM_INT_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.p_cid_map->self_handle = p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.p_cid_map->self_handle =
                                                          API_MDM_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);   
}

/******************************************************************************
 *  Function Name : MDM_MDA_GetClassificationNodeFromCMDC
 *****************************************************************************/
 /*!
 *  \brief           Retrieves classification Node properties from CMDC
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_GetClassificationNodeFromCMDC(
                                          API_MDM_Object_Handle  *p_object_handle,
                                          uint32_t                start_index,
                                          uint32_t                *num_elements,
                                          API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS mdm_valid_handle_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    uint32_t cmdc_cnode_property[MDM_CMDC_MAX_CLASSIFICATION_NODE_PROPERTIES];
    uint32_t handle_cnt= 0U , total_valid_handles = 0U;
    uint32_t obj_start_index = 0U, num_of_elements = 1U, data_index = 0U;
    uint16_t cid_count = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_GetClassificationNodeFromCMDC");
    MDM_LOG_FN_ENTRY();

    MDM_MDA_AggregateCMDCClassificationNodeProp(cmdc_cnode_property);

    for (handle_cnt = start_index, data_index = 0U; handle_cnt < *num_elements; handle_cnt++, data_index++)
    {
        if (API_MDM_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = MDM_INT_STATUS_NOT_OK;
        }

        if (mdm_valid_handle_status == MDM_INT_STATUS_OK)
        {
            for (cid_count = 0; cid_count < MDM_CMDC_MAX_CLASSIFICATION_NODE_PROPERTIES; cid_count++)
            {
                /* Need to reset the num_of_elements to default */
                num_of_elements = 1U;

                switch (cmdc_cnode_property[cid_count])
                {
                    case CMDC_API_PROPERTY_NODE_MAPPING_SYSLOC_CLASSIFICATION_ID:
                    {
                       system_status = CMDC_API_Create_PropertyLocator(
                                           p_object_handle[handle_cnt],
                                           cmdc_cnode_property[cid_count],
                                           obj_start_index,
                                           &num_of_elements,
                                           (SYSTEMLOCATOR_Handle*)&(p_data[data_index].request_data_ptr.p_cnode->classification_id)
                                           );
                    }
                    break;
                    
                    case CMDC_API_PROPERTY_NODE_MAPPING_S_PATH:
                    {
                         system_status = CMDC_API_Create_PropertyString(
                                           p_object_handle[handle_cnt],
                                           cmdc_cnode_property[cid_count],
                                           obj_start_index,
                                           &num_of_elements,
                                           (SYSTEMSTRING_Handle*)&(p_data[data_index].request_data_ptr.p_cnode->path_name)
                                           );
                    } 
                    break;

                    case CMDC_API_PROPERTY_NODE_MAPPING_S_NODE_ID_PATH:
                    {
                       system_status = CMDC_API_Create_PropertyString(
                                           p_object_handle[handle_cnt],
                                           cmdc_cnode_property[cid_count],
                                           obj_start_index,
                                           &num_of_elements,
                                           (SYSTEMSTRING_Handle*)&(p_data[data_index].request_data_ptr.p_cnode->node_id_path)
                                           );
                     }
                    break;

                    default:
                    {
                        MDM_LOG_ERROR(("Invalid Classification Node Data 0x%X", cmdc_cnode_property[cid_count]));
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                    break;
                }
                if (CMDC_API_STATUS_OK != system_status)
                {
                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        mdm_status = MDM_INT_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = MDM_INT_STATUS_OK;
                }
            }
            if (MDM_INT_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.p_cnode->self_handle = p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.p_cnode->self_handle =
                                                          API_MDM_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);   
}

/******************************************************************************
 *  Function Name : MDM_MDA_RetrieveMetadataFromCMDC
 *****************************************************************************/
 /*!
 *  \brief            Retrieves the Metadata  Info based on the given property
 *
 *  \param[in]       p_object_handle    -  Object handle
 *  \param[in]       start_index        -  Start index to retrieve the handle from
 *  \param[in/out]   *p_num_elements    -  total elements required
 *  \param[out]      p_data             -  base content data corresponding to the
 *                                          object handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_RetrieveMetadataFromCMDC(
                                    API_MDM_Object_Handle  *p_object_handle,
                                    uint32_t                start_index,
                                    uint32_t                *p_num_elements,
                                    API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS              mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t                    cmdc_metadata_property;
    API_MDM_METADATA_PROPERTIES mdm_total_properties;

    mdm_total_properties = (API_MDM_METADATA_PROPERTIES)f_total_individual_prop;

    MDM_DECLARE_FUNCTION("MDM_MDA_RetrieveMetadataFromCMDC");
    MDM_LOG_FN_ENTRY();

    if(p_data->metadata_property_type <= (API_MDM_METADATA_PROPERTIES)f_total_individual_prop)
    {
        switch(p_data->metadata_property_type)
        {
            case API_MDM_METADATA_BASE_CONTENT_DATA:
            {
                mdm_status = MDM_MDA_GetBaseContentDataFromCMDC(
                                                       p_object_handle,
                                                       start_index,
                                                       p_num_elements,
                                                       p_data);
            }
            break;

            case API_MDM_METADATA_DRM_FLAGS:
            {
                mdm_status = MDM_MDA_GetContentDrmMetaDataFromCMDC(
                                                       p_object_handle,
                                                       start_index,
                                                       p_num_elements,
                                                       p_data);
            }
            break;

            case API_MDM_METADATA_OFFER_DRM_FLAGS:
            {
                mdm_status = MDM_MDA_GetOfferDrmMetaDataFromCMDC(
                                                       p_object_handle,
                                                       start_index,
                                                       p_num_elements,
                                                       p_data);
            }
            break;

            case API_MDM_METADATA_MEDIA_INFO_LIST:
            case API_MDM_METADATA_CREDIT_MEDIALIST:
            {
                mdm_status = MDM_MDA_GetMediaDataFromCMDC(
                                                       p_object_handle,
                                                       start_index,
                                                       p_num_elements,
                                                       p_data);
            }
            break;

            case API_MDM_METADATA_CREDITLIST:
            {
                mdm_status = MDM_MDA_GetCreditMetadataFromCMDC(
                                                       p_object_handle,
                                                       start_index,
                                                       p_num_elements,
                                                       p_data);
            }
            break;

            case API_MDM_METADATA_CONTENT_INSTANCE_DELIVERY:
            {
                mdm_status = MDM_MDA_GetContentInstanceDeliveryMetadataFromCMDC(
                                                       p_object_handle,
                                                       start_index,
                                                       p_num_elements,
                                                       p_data);
            }
            break;

            case API_MDM_METADATA_BASE_OFFER:
            {
                mdm_status = MDM_MDA_GetBaseOfferMetadataFromCMDC(
                                                       p_object_handle,
                                                       start_index,
                                                       p_num_elements,
                                                       p_data);
            }
            break;

            case API_MDM_METADATA_BASE_CLASSIFICATION:
            case API_MDM_METADATA_CLASSIFICATION_OBJECT:
            {
                mdm_status = MDM_MDA_GetBaseClassificationMetadataFromCMDC(
                                                       p_object_handle,
                                                       start_index,
                                                       p_num_elements,
                                                       p_data);
            }
            break;

            case API_MDM_METADATA_RELATED_MATERIAL_LIST:
            {
                mdm_status = MDM_MDA_GetMaterialMetadataFromCMDC(
                                                       p_object_handle,
                                                       start_index,
                                                       p_num_elements,
                                                       p_data);
            }
            break;

            case API_MDM_METADATA_CATALOGUE_ID:
            {
                cmdc_metadata_property =
                        f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];

                mdm_status = MDM_MDA_GetCatalogueMetaDataFromCMDC(
                                                       cmdc_metadata_property,
                                                       p_object_handle,
                                                       start_index,
                                                       p_num_elements,
                                                       p_data);
            }
            break;

            case API_MDM_METADATA_AWARDS_LIST:
            case API_MDM_METADATA_CRITICS_REVIEW_LIST:
            case API_MDM_METADATA_KEYWORDS_LIST:
            case API_MDM_METADATA_AUDIO_LANG_LIST:
            case API_MDM_METADATA_SUBTITLE_LANG_LIST:
            case API_MDM_METADATA_CONTENT_CLASSIFICATION_KEYS:
            {
                if(p_data->metadata_property_type <= mdm_total_properties)
                {
                    cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];
                    mdm_status = MDM_MDA_GetMetadataListFromCMDC(
                                                           cmdc_metadata_property,
                                                           p_object_handle,
                                                           start_index,
                                                           p_num_elements,
                                                           p_data);
                }
            }
            break;

            case API_MDM_METADATA_CONTENT_ID_EXPIRY:
            case API_MDM_METADATA_SERIES_ID_EXPIRY:
            {
                if(p_data->metadata_property_type <= mdm_total_properties)
                {
                    cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];
                    mdm_status = MDM_MDA_Get64BitMetaDataFromCMDC(
                                                           cmdc_metadata_property,
                                                           p_object_handle,
                                                           start_index,
                                                           p_num_elements,
                                                           p_data);
                }
            }
            break;

            case API_MDM_METADATA_GENRE_LIST:
            {
                if(p_data->metadata_property_type <= mdm_total_properties)
                {
                    cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];

                    mdm_status = MDM_MDA_GetGenreMetaDataFromCMDC(
                                                                   p_object_handle,
                                                                   start_index,
                                                                   p_num_elements,
                                                                   p_data);
                }
            }
            break;

            case API_MDM_METADATA_EXTENDED_DESCRIPTION:
            {
                if(p_data->metadata_property_type <= mdm_total_properties)
                {
                    cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];

                    mdm_status = MDM_MDA_GetExtendedDescMetaDataFromCMDC(
                                                                       p_object_handle,
                                                                       start_index,
                                                                       p_num_elements,
                                                                       p_data);
                }
            }
            break;

            case API_MDM_METADATA_STAR_RATINGS:
            {
               if(p_data->metadata_property_type <= mdm_total_properties)
               {
                   cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];
            
                   mdm_status = MDM_MDA_GetStarRatingsMetaDataFromCMDC(
                                                                     p_object_handle,
                                                                     start_index,
                                                                     p_num_elements,
                                                                     p_data);
                }
            }
            break;

            case API_MDM_METADATA_SYNOPSIS:
            case API_MDM_METADATA_SHORT_SYNOPSIS:
            case API_MDM_METADATA_LONG_SYNOPSIS:
            case API_MDM_METADATA_MARKETING_MSG:
            case API_MDM_METADATA_BROADCASTER:
            case API_MDM_METADATA_LOCATOR:
            case API_MDM_METADATA_COLLAPSING_LOCATOR:
            case API_MDM_METADATA_CLASSIFICATION_DESCRIPTION:
            case API_MDM_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
            case API_MDM_METADATA_SCORE:
            case API_MDM_METADATA_ORDERNUM:
            case API_MDM_METADATA_HDCP:
            case API_MDM_METADATA_MACROVISION:
            case API_MDM_METADATA_AUDIO_DECRIPTION:
            case API_MDM_METADATA_MIXSOURCE:
            case API_MDM_METADATA_MIXCONTENTID:
            case API_MDM_METADATA_SUBTITLE_HOH:
            case API_MDM_METADATA_OFFER_FECM:
            case API_MDM_METADATA_COPY_PROTECTION:
            case API_MDM_METADATA_CONTENT_URI:
            case API_MDM_METADATA_CLASSIFICATION_ID:
            case API_MDM_METADATA_CLASSIFICATION_NUM_OF_CONTENTS:
            case API_MDM_METADATA_CLASSIFICATION_LEAF_INFORMATION:
            case API_MDM_METADATA_CLASSIFICATION_ROOT_TYPE:
            case API_MDM_METADATA_OFFER_NAME:
            case API_MDM_METADATA_OFFER_PRIORITY:
            case API_MDM_METADATA_VOD_ASSET_PROVIDER_NAME:
            case API_MDM_METADATA_OFFER_LASTBUY_DATETIME:
            {
                if(p_data->metadata_property_type <= mdm_total_properties)
                {
                    cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];
                    mdm_status = MDM_MDA_GetMetaDataFromCMDC(
                                                               cmdc_metadata_property,
                                                               p_object_handle,
                                                               start_index,
                                                               p_num_elements,
                                                               p_data);
                }
            }
            break;

            case API_MDM_METADATA_ONDEMAND_OOB_CONFIG_SERVER:
            {
                cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];

                mdm_status = MDM_MDA_GetOOBMetaDataFromCMDC(
                                               cmdc_metadata_property,
                                                p_object_handle,
                                                start_index,
                                                p_num_elements,
                                                p_data);
            }
            break;

            case API_MDM_METADATA_CLASSIFICATION_ID_MAP:
            {
                cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];

                mdm_status = MDM_MDA_GetClassificationIdMapFromCMDC(
                                                p_object_handle,
                                                start_index,
                                                p_num_elements,
                                                p_data);
            }
            break;

            case API_MDM_METADATA_CLASSIFICATION_NODE:
            {
                cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];

                mdm_status = MDM_MDA_GetClassificationNodeFromCMDC(
                                                p_object_handle,
                                                start_index,
                                                p_num_elements,
                                                p_data);
            }
            break;

            default:
            {
                MDM_LOG_ERROR(("Invalid Metadata Property 0x%X",
                    p_data->metadata_property_type));
                mdm_status = MDM_INT_STATUS_NOT_OK;
            }
            break;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;

}


/******************************************************************************
 *  Function Name : MDM_MDA_ConvertCMDCErrorIdToMDMErrorId
 *****************************************************************************/
 /*!
 *  \brief            This function is used to convert CMDC error id to MDM
 *                      error id
 *
 *  \param[in]        cmdc_errorid  -  cmdc error id
 *  \param[out]       mdm_errorid  -  mdm error id
 *
 *****************************************************************************/
static void MDM_MDA_ConvertCMDCErrorIdToMDMErrorId(
                                            API_MDM_ERROR_ID*   mdm_errorid,
                                            CMDC_API_Error_Id_t cmdc_errorid)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_ConvertCMDCErrorIdToMDMErrorId");
    MDM_LOG_FN_ENTRY();

    switch(cmdc_errorid)
    {
        case CMDC_API_ERROR_ID_GENERAL:
        {
            *mdm_errorid = API_MDM_ERROR_ID_GENERAL;
        }
        break;

        case CMDC_API_ERROR_ID_BAD_REQUEST:
        {
            *mdm_errorid = API_MDM_ERROR_ID_BAD_REQUEST;
        }
        break;

        case CMDC_API_ERROR_ID_DATA_COMMS_ERROR:
        {
            *mdm_errorid = API_MDM_ERROR_ID_DATA_COMMS_ERROR;
        }
        break;

        case CMDC_API_ERROR_ID_DATA_UNAVAILABLE:
        {
            *mdm_errorid = API_MDM_ERROR_ID_DATA_UNAVAILABLE;
        }
        break;

        case CMDC_API_ERROR_ID_REDEEM_COUPON_GENERAL_ERROR:
        {
            *mdm_errorid = API_MDM_ERROR_ID_REDEEM_COUPON_GENERAL_ERROR;
        }
        break;

        case CMDC_API_ERROR_ID_OFFER_EXPIRED:
        {
            *mdm_errorid = API_MDM_ERROR_ID_OFFER_EXPIRED;
        }
        break;

        case CMDC_API_ERROR_ID_OFFER_ALREADY_RESERVED:
        {
            *mdm_errorid = API_MDM_ERROR_ID_OFFER_ALREADY_RESERVED;
        }
        break;

        case CMDC_API_ERROR_ID_OFFER_ALREADY_ENTITLED:
        {
            *mdm_errorid = API_MDM_ERROR_ID_OFFER_ALREADY_ENTITLED;
        }
        break;

        case CMDC_API_ERROR_ID_SERVER_TOO_BUSY:
        {
            *mdm_errorid = API_MDM_ERROR_ID_CMDC_SERVER_BUSY;
        }
        break;

        default:
        {
//            *mdm_errorid = API_MDM_ERROR_ID_UNDEF;
        }
        break;
    }
    MDM_LOG_INFO1(("ERRORID CMDC[0x%X] MDM[0x%X]", cmdc_errorid, *mdm_errorid));

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}



/******************************************************************************
 *  Function Name : MDM_MDA_ConvertCMDCErrorSourceToMDMErrorSource
 *****************************************************************************/
 /*!
 *  \brief            This function is used to convert CMDC error source to MDM
 *                      error source
 *
 *  \param[in]        cmdc_error_source  -  cmdc error source
 *  \param[out]       mdm_error_source  -  mdm error source
 *
 *****************************************************************************/
static void MDM_MDA_ConvertCMDCErrorSourceToMDMErrorSource(
                                            API_MDM_ERROR_SOURCE*   mdm_error_source,
                                            CMDC_API_Error_Source_t cmdc_error_source)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_ConvertCMDCErrorSourceToMDMErrorSource");
    MDM_LOG_FN_ENTRY();

    switch(cmdc_error_source)
    {
        case CMDC_API_ERROR_SOURCE_CMDC:
        {
            *mdm_error_source = API_MDM_ERROR_SOURCE_CDMC;
        }
        break;

        case CMDC_API_ERROR_SOURCE_TWC:
        {
            *mdm_error_source = API_MDM_ERROR_SOURCE_TWC;
        }
        break;

        case CMDC_API_ERROR_SOURCE_PENG:
        {
            *mdm_error_source = API_MDM_ERROR_SOURCE_P_ENGINE;
        }
        break;

        case CMDC_API_ERROR_SOURCE_RENG:
        {
            *mdm_error_source = API_MDM_ERROR_SOURCE_R_ENGINE;
        }
        break;

        case CMDC_API_ERROR_SOURCE_TRAXIS_WEB:
        {
            *mdm_error_source = API_MDM_ERROR_SOURCE_TRAXIS_WEB;
        }
        break;

        default:
        {
            *mdm_error_source = API_MDM_ERROR_SOURCE_UNDEF;
        }
        break;
    }
    MDM_LOG_INFO1(("SOURCE ERROR CMDC[0x%X] MDM[0x%X]", cmdc_error_source, *mdm_error_source));


    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

/******************************************************************************
 *  Function Name : MDM_MDA_ConvertHTTPCommErrToMDMStatus
 *****************************************************************************/
 /*!
 *  \brief            This function is used to convert CMDC HTTP error id to MDM
 *                      error id
 *
 *  \param[in]        httpStatus  -  cmdc http error id
 *  \param[out]       mdm_errorid  -  mdm error id
 *
 *****************************************************************************/
static void MDM_MDA_ConvertHTTPCommErrToMDMStatus(
                                            SYSTEM_STATUS httpStatus,
                                            API_MDM_ERROR_ID*   mdm_errorid)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_ConvertCMDCErrorIdToMDMErrorId");
    MDM_LOG_FN_ENTRY();

    switch(httpStatus)
    {
        case HTTP_API_E_COULDNT_RESOLVE_HOST:
        {
            *mdm_errorid = API_MDM_ERROR_ID_EXT_HTTP_COULDNT_RESOLVE_HOST;
        }
        break;

        case HTTP_API_E_COULDNT_CONNECT:
        {
            *mdm_errorid = API_MDM_ERROR_ID_EXT_HTTP_COULDNT_CONNECT;
        }
        break;

        default:
        {
            *mdm_errorid = API_MDM_ERROR_ID_UNDEF;
        }
        break;
        
    }
    MDM_LOG_INFO1((" httpStatus[0x%X] MDM[0x%X]", httpStatus, *mdm_errorid));

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_ConvertCMDCRetrievalTypeToMDMRetrievalType
 *****************************************************************************/
 /*!
 *  \brief            This function is used to convert CMDC retrieval type to MDM
 *                    retrieval type
 *
 *  \param[in]        cmdc_retrieval_type  -  cmdc retrieval type
 *  \param[out]       mdm_retrieval_type  -  mdm retrieval type
 *
 *****************************************************************************/
static void MDM_MDA_ConvertCMDCRetrievalTypeToMDMRetrievalType(
                                        CMDC_API_Retrieval_Type_t   cmdc_retrieval_type,
                                        API_MDM_RETRIEVAL_TYPE*     mdm_retrieval_type)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_ConvertCMDCRetrievalTypeToMDMRetrievalType");
    MDM_LOG_FN_ENTRY();

    switch(cmdc_retrieval_type)
    {
        case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL:
        {
            *mdm_retrieval_type = API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL;
        }
        break;

        case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY:
        {
            *mdm_retrieval_type = API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;
        }
        break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST:
        case CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL:
        {
            *mdm_retrieval_type = API_MDM_RETRIEVAL_TYPE_CONTENT_DETAIL;
        }
        break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY:
        {
            *mdm_retrieval_type = API_MDM_RETRIEVAL_TYPE_CONTENT_DELIVERY;
        }
        break;

        case CMDC_API_RETRIEVAL_TYPE_OFFER_PROPERTIES:
        {
            *mdm_retrieval_type = API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER;
        }
        break;

        case CMDC_API_RETRIEVAL_TYPE_CONTENT_OFFER_LIST:
        {
            *mdm_retrieval_type = API_MDM_RETRIEVAL_TYPE_CONTENT_OFFER_LIST;
        }
        break;

        case CMDC_API_RETRIEVAL_TYPE_CATALOGUE:
        {
            *mdm_retrieval_type = API_MDM_RETRIEVAL_TYPE_CATALOGUE_ID;
        }
        break;

        case CMDC_API_RETRIEVAL_TYPE_OOB_TUNNEL:
        {
            *mdm_retrieval_type = API_MDM_RETRIEVAL_TYPE_OOB_TUNNEL;
        }
        break;

        case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_ID_LOOKUP:
        {
            *mdm_retrieval_type = API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_ID_LOOKUP;
        }
        break;

        case CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH:
        {
            *mdm_retrieval_type = API_MDM_RETRIEVAL_TYPE_CLASSIFICATION_SEARCH;
        }
        break;

        default:
        {
            /* Default Retrieval Type should be UNDEF */
            *mdm_retrieval_type = API_MDM_RETRIEVAL_TYPE_UNDEF;
            MDM_LOG_ERROR(("Invalid retrieval type 0x%X", cmdc_retrieval_type));
        }
        break;
    }
    MDM_LOG_FN_EXIT((MDM_INT_STATUS_OK));
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RequestAssetInfo
 *****************************************************************************/
 /*!
 *  \brief            Retrieves the Asset Info for for Channel logo
 *
 *  \param[in]        asset_info_ptr  - asset Info Ptr
 *  \param[in/out]    num_of_assets - Number of assets for which the data should be retrieved
 *  \param[out]       svc_data_retrieval - list of service details for channel logo
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
static MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetDetailsForSvcList(
                                            MDM_CMDC_ASSET_INFO*    asset_info_ptr,
                                            uint32_t*               num_of_assets,
                                            uintptr_t*               data_ptr)

#else
static MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetDetailsForSvcList(
                                            MDM_CMDC_ASSET_INFO*    asset_info_ptr,
                                            uint32_t*               num_of_assets,
                                            uint32_t*               data_ptr)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS                                  mdm_status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS                                   system_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle                          service_list_handle[MDM_MAX_SVC_COUNT_TO_REQUEST];
    API_MDM_Object_Handle*                          media_list_handle;
    API_MDM_MEDIA_TYPE                              available_media_type;
    MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL*  list_svc_info;
    uint32_t                                        num_of_elements = 1U;
    uint32_t                                        handle_cnt = 0;
    uint32_t                                        num_media_objects = 0U,
                                                    media_handle_cnt = 0U;
    uint32_t                                        data_index = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_RetrieveAssetDetailsForSvcList");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("data_ptr 0x%X num_of_assets 0x%X data_ptr 0x%X",
                                    asset_info_ptr,*num_of_assets,data_ptr));

    do
    {

        /* get handles for all services */
        system_status = CMDC_API_Get_PropertyObject(
                                    asset_info_ptr->asset_info_req_info.response_handle,
                                    CMDC_API_PROPERTY_SERVICE_OBJECT,
                                    0U,
                                    num_of_assets,
                                    service_list_handle);

        /* if cmdc returns as failed, free allocated memory */
        if(CMDC_API_STATUS_OK != system_status)
        {
            mdm_status = MDM_INT_STATUS_NOT_OK;
            MDM_LOG_ERROR(("failed to retrieve handles for service status:%d",system_status));
            break;
        }

        /* CMDC Head End is supporting upto 255 caching(skip index). So, MDA shold not hold the service locator
         * of first service. Now we are caching the service locator of first service in each response and
         * making skip index as five always to get next set of response from CMDC */
        if(SYSTEMSTRING_NULL_HANDLE != asset_info_ptr->asset_info_req_info.info.svc_list_indx_info.service_locator)
        {
            /* free the service locator which we got in previous response */
            SYSTEMSTRING_Destroy(asset_info_ptr->asset_info_req_info.info.svc_list_indx_info.service_locator);
            asset_info_ptr->asset_info_req_info.info.svc_list_indx_info.service_locator = SYSTEMSTRING_NULL_HANDLE;
        }

        /* Retrieve the first service locator handle for requesting the next set of data */
        if(SYSTEMSTRING_NULL_HANDLE == asset_info_ptr->asset_info_req_info.info.svc_list_indx_info.service_locator)
        {
            /* Retrieve first service locator */
            system_status = CMDC_API_Create_PropertyString(
                           service_list_handle[0],
                           CMDC_API_PROPERTY_SERVICE_S_LOCATOR,
                           0U,
                           &num_of_elements,
                           (SYSTEMSTRING_Handle*)(&asset_info_ptr->asset_info_req_info.info.svc_list_indx_info.service_locator));
            if(CMDC_API_STATUS_OK != system_status)
            {
                mdm_status = MDM_INT_STATUS_NOT_OK;
                MDM_LOG_ERROR(("Retrieving service locator failed:0x%x",system_status));
                break;
            }
        }


        /* allocate memory for all medias for particular service */
        mdm_status = MDM_CTRL_AllocateMemory(
                        ((*num_of_assets) * sizeof(MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL)),
                        (void **)&list_svc_info);
        if(MDM_INT_STATUS_OK == mdm_status)
        {
            MDM_LOG_INFO1(("Service List Data Struct size %u total_items %u total_size %u",
                                sizeof(MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL),
                                *num_of_assets,
                                ((*num_of_assets) * sizeof(MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL))));

            memset(list_svc_info,0x00, ((*num_of_assets) * sizeof(MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL)));
        }
        else
        {
            MDM_LOG_FATAL(("Failed To allocate mem for Service List Data Struct for size 0x%X",
                            ((*num_of_assets) * sizeof(MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL))));
            break;
        }

        asset_info_ptr->asset_info_req_info.info.svc_list_indx_info.list_of_svc_data_ptr = list_svc_info;

        /* assign no of asset value. because we need to free all SYSTEM string and locator handles during destroy */
        asset_info_ptr->asset_info_req_info.info.svc_list_indx_info.num_of_services = *num_of_assets;

        for(handle_cnt = 0U; handle_cnt < *num_of_assets; handle_cnt++)
        {
            media_list_handle = NULL;

            /* get number of medias for particular service */
            system_status = CMDC_API_Get_PropertyCount(
                                  service_list_handle[handle_cnt],
                                  CMDC_API_PROPERTY_SERVICE_OBJECT_MEDIA,
                                  &num_media_objects);

            MDM_LOG_INFO1(("num of media objects 0x%X",num_media_objects));

            if(CMDC_API_STATUS_OK != system_status)
            {
                mdm_status = MDM_INT_STATUS_NOT_OK;
                MDM_LOG_ERROR(("Retrieving Number of  media property objects Failed"));
                break;
            }
            else if(num_media_objects)
            {
                /* allocate memory for all medias for particular service */
                mdm_status = MDM_CTRL_AllocateMemory(
                                  num_media_objects * sizeof(CMDC_API_Object_Handle),
                                 (void **)&media_list_handle);

                if(MDM_INT_STATUS_OK != mdm_status)
                {
                     MDM_LOG_ERROR(("Failed to allocate logo mem for media info"));
                     break;
                }
                MDM_LOG_INFO1(("Media Info size %u total_items %u total_size %u",
                                    sizeof(CMDC_API_Object_Handle),
                                    num_media_objects,
                                    (num_media_objects * sizeof(CMDC_API_Object_Handle))));

                /* get all media information for particular service */
                system_status = CMDC_API_Get_PropertyObject(
                                        service_list_handle[handle_cnt],
                                        CMDC_API_PROPERTY_SERVICE_OBJECT_MEDIA,
                                        0,
                                        &num_media_objects,
                                        (CMDC_API_Object_Handle *)media_list_handle);

                if(CMDC_API_STATUS_OK != system_status)
                {
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                    MDM_LOG_ERROR(("Retrieving medaia list handled Failed"));
                }

                for(media_handle_cnt = 0U; media_handle_cnt < num_media_objects; media_handle_cnt++)
                {
                    num_of_elements = 1U;
                    available_media_type = API_MDM_MEDIA_TYPE_UNDEF;

                    MDM_LOG_INFO1(("media handle 0x%X",media_list_handle[media_handle_cnt]));

                    /* get classification type */
                    system_status = CMDC_API_Get_PropertyInt(
                                        media_list_handle[media_handle_cnt],
                                        CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE,
                                        0,
                                        &num_of_elements,
                                        (uint32_t*)(&available_media_type));

                    MDM_LOG_INFO1(("Available Media type:%d\n",available_media_type));

                    /* MIME type should be channel logo */
                    if (available_media_type == asset_info_ptr->asset_info_req_params->info.svc_list_data->reqd_media_type)
                    {
                        num_of_elements = 1U;

                        /* get MIME TYPE */
                        system_status = CMDC_API_Create_PropertyString(
                                            media_list_handle[media_handle_cnt],
                                            CMDC_API_PROPERTY_MEDIA_S_MIME_TYPE,
                                            0U,
                                            &num_of_elements,
                                            (SYSTEMSTRING_Handle*)(&(list_svc_info[handle_cnt].media_info[0].mime_type)));

                        if(MDM_CheckIfValidMimeType(
                                                asset_info_ptr->asset_info_req_params->info.svc_list_data,
                                                list_svc_info[handle_cnt].media_info[0].mime_type))
                        {
                            num_of_elements = 1U;

                            /* get dvb channel/triplet */
                            system_status = CMDC_API_Create_PropertyLocator(
                                               service_list_handle[handle_cnt],
                                               CMDC_API_PROPERTY_SERVICE_SYSLOC_CHANNEL,
                                               0U,
                                               &num_of_elements,
                                               (SYSTEMLOCATOR_Handle*)(&(list_svc_info[handle_cnt].dvb_triplet)));

                            if(CMDC_API_STATUS_OK != system_status)
                            {
                                mdm_status = MDM_INT_STATUS_NOT_OK;
                                MDM_LOG_ERROR(("Retrieving dvb_triplet failed:0x%x",system_status));
                            }

                            num_of_elements = 1U;
                            /* get URI */
                            system_status = CMDC_API_Create_PropertyString(
                                                media_list_handle[media_handle_cnt],
                                                CMDC_API_PROPERTY_MEDIA_S_URI,
                                                0,
                                                &num_of_elements,
                                                (SYSTEMSTRING_Handle*)(&(list_svc_info[handle_cnt].media_info[0].uri)));

                            list_svc_info[handle_cnt].media_info[0].media_type = available_media_type;

#ifdef ENABLE_LP64_SUPPORT
                            data_ptr[data_index] = (uintptr_t)&list_svc_info[handle_cnt];
#else
                            data_ptr[data_index] = (uint32_t)&list_svc_info[handle_cnt];
#endif /* ENABLE_LP64_SUPPORT */

                            ++data_index;

                            break;
                        }
                        else
                        {
                            /* if MIME type not matched, destroy the allocated memory */
                            system_status = SYSTEMSTRING_Destroy(list_svc_info->media_info[0].mime_type);
                            if (SYSTEMSTRING_STATUS_OK != system_status )
                            {
                                MDM_LOG_ERROR(("failed to destroy MIME type %x",system_status));
                                list_svc_info->media_info[0].mime_type = SYSTEMSTRING_NULL_HANDLE;
                            }
                        }
                    }
                }
            }
            if(NULL != media_list_handle)
            {
                MDM_CTRL_FreeMemory(media_list_handle);
                media_list_handle = NULL;
            }
        }
    }while(false);

    *num_of_assets = data_index;

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}


/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RequestAssetInfo
 *****************************************************************************/
 /*!
 *  \brief            Retrieves the Metadata info for given Metadata Property.
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *
 *  \param[in]        client_src_handle  - Client source handle which was
 *                                          returned to CM in the file_status_callbk
 *  \param[in/out]    num_of_assets - Number of assets for which the data
 *                                          should be retrieved
 *  \param[in]       retrieval_in_params - Pointer to the
 *                                              MDM_MDA_IN_METADATA_RETRIEVAL
 *
 *  \param[out]       retrieval_out_params - Pointer to the
 *                                             MDM_MDA_OUT_METADATA_RETRIEVAL
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetInfo(
                                            uint32_t    cm_session_handle,
                                            uintptr_t    client_src_handle,
                                            uint32_t*   num_of_assets,
                                            void*       retrieval_in_params,
                                            void*       retrieval_out_params)

#else
MDM_INT_STATUS MDM_MDA_CMDC_RetrieveAssetInfo(
                                            uint32_t    cm_session_handle,
                                            uint32_t    client_src_handle,
                                            uint32_t*   num_of_assets,
                                            void*       retrieval_in_params,
                                            void*       retrieval_out_params)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS                   mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_CMDC_ASSET_INFO*             asset_info_ptr;
    MDM_MDA_IN_METADATA_RETRIEVAL*   metadata_in_params;
    MDM_MDA_OUT_METADATA_RETRIEVAL*  metadata_out_params;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t*                        svc_data_retrieval;
#else
    uint32_t*                        svc_data_retrieval;
#endif /* ENABLE_LP64_SUPPORT */

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_RetrieveAssetInfo");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("Session handle 0x%X client_src_handle 0x%X "
                    "retrieval_in_params 0x%X retrieval_out_params 0x%X",
                    cm_session_handle, client_src_handle,
         retrieval_out_params));
    

    mdm_status = MDM_MDA_CMDC_RetrieveDataInfoPtrForTag(
                                              client_src_handle,
                                              &asset_info_ptr);

    MDM_LOG_INFO1(("asset_info_ptr 0x%X",asset_info_ptr));

    if((MDM_INT_STATUS_OK == mdm_status) && (NULL != asset_info_ptr))
    {
        MDM_LOG_INFO1(("Session handle 0x%X 0x%X",
            asset_info_ptr->cm_session_handle,cm_session_handle));

        if(asset_info_ptr->cm_session_handle == cm_session_handle)
        {
            switch(asset_info_ptr->asset_info_req_params->asset_info_request_type)
            {
                case MDM_MDA_REQUEST_TYPE_SERVICE_MEDIA_INFO:
                {
#ifdef ENABLE_LP64_SUPPORT
                    svc_data_retrieval = (uintptr_t*)retrieval_out_params;
#else
                    svc_data_retrieval = (uint32_t *)retrieval_out_params;
#endif /* ENABLE_LP64_SUPPORT */

                    mdm_status = MDM_MDA_CMDC_RetrieveAssetDetailsForSvcList(
                                                        asset_info_ptr,
                                                        num_of_assets,
                                                        svc_data_retrieval);

                    if(MDM_INT_STATUS_OK != mdm_status)
                    {
                        MDM_LOG_ERROR(("Retrieving Asset details failed"));
                    }
                }
                break;

                case MDM_MDA_REQUEST_TYPE_METADATA_INFO:
                {
                    metadata_in_params =
                        (MDM_MDA_IN_METADATA_RETRIEVAL*)retrieval_in_params;
                    metadata_out_params =
                        (MDM_MDA_OUT_METADATA_RETRIEVAL*)retrieval_out_params;

                    mdm_status = MDM_MDA_RetrieveMetadataFromCMDC(
                                            metadata_in_params->p_object_handle,
                                            metadata_in_params->start_index,
                                            metadata_out_params->num_of_assets,
                                            metadata_out_params->p_data);
                }
                break;

                default:
                {
                    MDM_LOG_ERROR(("Unknown req type 0x%X",
                        asset_info_ptr->asset_info_req_params->asset_info_request_type));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }
                break;
            }
        }
        else
        {
            MDM_LOG_ERROR(("Session handle mismatch: input 0x%X data_struct 0x%X",
                                                cm_session_handle,
                                                asset_info_ptr->cm_session_handle));
        }
    }
    else
    {
        MDM_LOG_ERROR(("data_info_ptr ids NULL"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RequestAssetInfo
 *****************************************************************************/
 /*!
 *  \brief            Destroys the response for the appropriate request type
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *  \param[in]        client_src_handle  - Client source handle which was returned to CM in the file_status_callbk
 *  \param[in]        destroy_type       - For Destroy request & Clear the Response
 *
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_MDA_CMDC_DestroyAssetInfoResponse(
                                    uint32_t                cm_session_handle,
                                    uintptr_t                client_src_handle,
                                    MDM_MDA_DESTROY_TYPE    destroy_type)

#else
MDM_INT_STATUS MDM_MDA_CMDC_DestroyAssetInfoResponse(
                                    uint32_t                cm_session_handle,
                                    uint32_t                client_src_handle,
                                    MDM_MDA_DESTROY_TYPE    destroy_type)
#endif /* ENABLE_LP64_SUPPORT */
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    SYSTEM_STATUS       system_status = CMDC_API_STATUS_FAILED;
    MDM_CMDC_ASSET_INFO* asset_info_ptr = (MDM_CMDC_ASSET_INFO*)client_src_handle;
    uint32_t            service_count = 0;
    MDM_CMDC_OUT_DATA_FOR_SVC_LIST_INDX_RETRIEVAL *  svc_data_ptr = NULL;
    bool                is_property_hdl_valid = false;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_DestroyAssetInfoResponse");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("Session handle 0x%X client_src_handle 0x%X",cm_session_handle,client_src_handle));

    /* channel logo case, client_src_handle would be API_MDM_INVALID_HANDLE. But value
     * of API_MDM_INVALID_HANDLE is not null. so avoiding invalid address access here */
    if((NULL != asset_info_ptr) && ( client_src_handle != API_MDM_INVALID_HANDLE))
    {
        if(asset_info_ptr->cm_session_handle == cm_session_handle)
        {
            /* Destroy Request Handle */
            if((MDM_MDA_DESTROY_TYPE_REQUEST == destroy_type) ||
               (MDM_MDA_DESTROY_TYPE_BOTH == destroy_type))
            {
                 system_status = CMDC_API_Destroy_Request(
                                    asset_info_ptr->asset_info_req_info.request_handle);
                if(CMDC_API_STATUS_OK != system_status)
                {
                    MDM_LOG_ERROR(("cmdc destroy req failed status:0x%x",system_status));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }

                asset_info_ptr->asset_info_req_info.request_handle = API_MDM_INVALID_HANDLE;
            }

            /* Clear Response Handle */
            if((MDM_MDA_DESTROY_TYPE_RESPONSE == destroy_type) ||
               (MDM_MDA_DESTROY_TYPE_BOTH == destroy_type))
            {
                system_status = CMDC_API_Destroy_Response(
                                     f_cmdc_client_handle,
                                     asset_info_ptr->asset_info_req_info.response_handle);
                if(CMDC_API_STATUS_OK != system_status)
                {
                    MDM_LOG_ERROR(("cmdc destroy response failed status:0x%x",system_status));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                }

                asset_info_ptr->asset_info_req_info.response_handle = API_MDM_INVALID_HANDLE;
            }

            if((MDM_MDA_REQUEST_TYPE_SERVICE_MEDIA_INFO ==
                asset_info_ptr->asset_info_req_params->asset_info_request_type) &&
                (NULL !=
                asset_info_ptr->asset_info_req_info.info.svc_list_indx_info.list_of_svc_data_ptr))
            {
                svc_data_ptr = asset_info_ptr->asset_info_req_info.info.svc_list_indx_info.list_of_svc_data_ptr;

                /* destroy the all allocated memory during retrieve results */
                for(service_count = 0;
                            service_count < asset_info_ptr->asset_info_req_info.info.svc_list_indx_info.num_of_services; ++service_count)
                {
                    if( (SYSTEMLOCATOR_NULL_HANDLE != svc_data_ptr[service_count].dvb_triplet) &&
                        (SYSTEMLOCATOR_ILLEGAL_HANDLE != svc_data_ptr[service_count].dvb_triplet))
                    {
                        SYSTEMLOCATOR_Delete(svc_data_ptr[service_count].dvb_triplet);
                        svc_data_ptr[service_count].dvb_triplet = SYSTEMLOCATOR_NULL_HANDLE;
                    }

                    if(SYSTEMSTRING_NULL_HANDLE != svc_data_ptr[service_count].media_info[0].mime_type)
                    {
                        SYSTEMSTRING_Destroy(svc_data_ptr[service_count].media_info[0].mime_type);
                        svc_data_ptr[service_count].media_info[0].mime_type = SYSTEMSTRING_NULL_HANDLE;
                    }

                    if(SYSTEMSTRING_NULL_HANDLE != svc_data_ptr[service_count].media_info[0].uri)
                    {
                        SYSTEMSTRING_Destroy(svc_data_ptr[service_count].media_info[0].uri);
                        svc_data_ptr[service_count].media_info[0].uri = SYSTEMSTRING_NULL_HANDLE;
                    }
                }

                MDM_CTRL_FreeMemory(asset_info_ptr->asset_info_req_info.info.svc_list_indx_info.list_of_svc_data_ptr);
                asset_info_ptr->asset_info_req_info.info.svc_list_indx_info.list_of_svc_data_ptr = NULL;

                /* Destroying CMDC propery handles for Channel logo */
                is_property_hdl_valid = true;
            }

            if(MDM_MDA_REQUEST_TYPE_METADATA_INFO == asset_info_ptr->asset_info_req_params->asset_info_request_type)
            {
                /* Destroying CMDC propery handles for Thumbnail */
                if( ( (MDM_CMDC_METADATA_REQUEST_TYPE_CATALOGUE_ID_FOR_TNL ==
                            asset_info_ptr->asset_info_req_params->info.metadata_info->metadata_req_type) ||
                      (MDM_CMDC_METADATA_REQUEST_TYPE_OOB_INFO_FOR_TNL ==
                            asset_info_ptr->asset_info_req_params->info.metadata_info->metadata_req_type)) &&
                      ( API_MDM_INVALID_HANDLE != asset_info_ptr->asset_info_req_info.metadata_handle))
                {
                    MDM_LOG_INFO1(("destroy dataset:0x%X type:%u",
                                    asset_info_ptr->asset_info_req_info.metadata_handle,
                                    asset_info_ptr->asset_info_req_params->info.metadata_info->metadata_req_type));

                    /* Destroying CMDC propery handles for Thumbnail */
                    is_property_hdl_valid = true;
                }
            }

            /* free the CMDC property collection handle */
            if( (is_property_hdl_valid) &&
                (API_MDM_INVALID_HANDLE != asset_info_ptr->asset_info_req_info.metadata_handle))
            {
                system_status = CMDC_API_Destroy_PropertyCollection(
                                       f_cmdc_client_handle,
                                       asset_info_ptr->asset_info_req_info.metadata_handle);
                if(CMDC_API_STATUS_OK != system_status)
                {
                   mdm_status = MDM_INT_STATUS_NOT_OK;
                   MDM_LOG_ERROR(("Destroying Metadata set failed"));
                }
                asset_info_ptr->asset_info_req_info.metadata_handle = API_MDM_INVALID_HANDLE;
            }
        }
        else
        {
            MDM_LOG_ERROR(("Session handle mismatch: input 0x%X data_struct 0x%X",
                                                            cm_session_handle,
                                                            asset_info_ptr->cm_session_handle));
        }
    }
    else
    {
        MDM_LOG_ERROR(("data_info_ptr is NULL"));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}


/******************************************************************************
 *  Function Name : MDM_MDA_CancelRequesttoCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function cancels the data acquisition initiated already.
 *                    Also, this has to be called before response callback is initiated from MDM.
 *                    After cancelling the request, the request handle will be retained with the MDM,
 *                    so that the caller can initiate the request later.
 *                    If the cancel request is made after the response, the function will fail.
 *
 *  \param[in]       cm_session_handle  -  Cache Manager Session Handle.
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CancelRequesttoCMDC(uint32_t cm_session_handle)
{
   MDM_INT_STATUS           mdm_status = MDM_INT_STATUS_OK;
   SYSTEM_STATUS            system_status = CMDC_API_STATUS_FAILED;
   MDM_CMDC_ASSET_INFO*     asset_info_ptr;

   MDM_DECLARE_FUNCTION("MDM_MDA_CancelRequesttoCMDC");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("Session handle 0x%x", cm_session_handle));

   mdm_status = MDM_MDA_CMDC_RetrieveDataInfoPtrForSessionHandle(
                                        cm_session_handle,
                                        &asset_info_ptr);
   if(MDM_INT_STATUS_SLOT_ALREADY_EXISTS == mdm_status)
   {
       system_status = CMDC_API_Cancel_Request(
                asset_info_ptr->asset_info_req_info.request_handle);
       if(CMDC_API_STATUS_OK != system_status)
       {
          mdm_status = MDM_INT_STATUS_NOT_OK;
          MDM_LOG_ERROR(("Cancelling Request Failed"));
       }
       else
       {
            /* All is Well */
            mdm_status = MDM_INT_STATUS_OK;
       }
    }
    else
    {
        mdm_status = MDM_INT_STATUS_NOT_OK;
        MDM_LOG_FATAL(("Invalid Session Handle"));
    }

   MDM_LOG_FN_EXIT(mdm_status);
   return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_ClearData
 *****************************************************************************/
 /*!
 *  \brief            Clears the data structures associated with the handle
 *
 *  \param[in]        cm_session_handle  - CM session handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_ClearData(uint32_t cm_session_handle)
{
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t indx = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_ClearData");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("Session handle 0x%X",cm_session_handle));

    for(indx = 0; indx < f_mdm_cmdc_max_sessions; indx++)
    {
        MDM_LOG_INFO1(("seesion handle 0x%X 0x%X",
                    f_mdm_cmdc_asset_info[indx].cm_session_handle,cm_session_handle));

        if(f_mdm_cmdc_asset_info[indx].cm_session_handle == cm_session_handle)
        {
            f_mdm_cmdc_asset_info[indx].cmdc_data_tag = MDA_CMDC_INVALID_TAG;
            f_mdm_cmdc_asset_info[indx].cm_session_handle = MDA_CMDC_INVALID_TAG;
            f_mdm_cmdc_asset_info[indx].file_status_callbk = NULL;
            f_mdm_cmdc_asset_info[indx].asset_info_acq_status = MDM_ASSET_INFO_ACQ_STATUS_IDLE;
            f_mdm_cmdc_asset_info[indx].asset_info_req_params = NULL;

            /* destroy the service locator which is allocated for SERVICE LIST query */
            if( (MDM_MDA_REQUEST_TYPE_SERVICE_MEDIA_INFO == f_mdm_cmdc_asset_info[indx].asset_info_req_info.asset_info_request_type) &&
                 (SYSTEMSTRING_NULL_HANDLE != f_mdm_cmdc_asset_info[indx].asset_info_req_info.info.svc_list_indx_info.service_locator))
            {
                SYSTEMSTRING_Destroy(f_mdm_cmdc_asset_info[indx].asset_info_req_info.info.svc_list_indx_info.service_locator);
                f_mdm_cmdc_asset_info[indx].asset_info_req_info.info.svc_list_indx_info.service_locator = SYSTEMSTRING_NULL_HANDLE;
            }

            memset(&f_mdm_cmdc_asset_info[indx].asset_info_req_info, 0x00, sizeof(MDM_CMDC_ASSET_INFO_REQ_INFO));
            f_mdm_cmdc_asset_info[indx].asset_info_req_info.metadata_handle = API_MDM_INVALID_HANDLE;
            mdm_status = MDM_INT_STATUS_OK;
            break;
        }
    }

    if(MDM_INT_STATUS_OK != mdm_status)
    {
        MDM_LOG_ERROR(("Session handle not found 0x%X",cm_session_handle));
    }
    MDM_LOG_FN_EXIT(mdm_status);

    return mdm_status;
}


/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_EventHandler
 *****************************************************************************/
 /*!
 *  \brief            Event handler for CMDC events
 *
 *  \param[in]        event - CMDC event
 *  \param[in]        event_payload  - event payload
 *  \param[in]        payload_size  event payload size
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_EventHandler(
                                        uint32_t                    event,
                                        void *                      event_payload,
                                        uint32_t                    payload_size)
{
    MDM_INT_STATUS  mdm_status = MDM_INT_STATUS_NOT_OK;
    uint32_t        cmdc_event = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_EventHandler");
    MDM_LOG_FN_ENTRY();

    payload_size = payload_size;

    MDM_LOG_PARAMS(("event 0x%X event_payload 0x%X",event,event_payload));

    cmdc_event = MDM_GET_EVENT(event);

    switch(cmdc_event)
    {
        case MDM_INT_EV_TOC_ERROR:
        {
            MDM_PL_EV_TOC_ERROR* asset_info = (MDM_PL_EV_TOC_ERROR*)event_payload;

            mdm_status =  MDM_MDA_CMDC_RequestAssetInfo(
                                                    asset_info->cm_session_handle,
                                                    asset_info->file_status_callbk,
                                                    asset_info->client_src_data);
        }
        break;

        case MDM_INT_EV_CLEAR_DATA_FOR_TOC_ERROR:
        {
            MDM_PL_DATA_CLEAR_FOR_TOC_ERROR* asset_info = (MDM_PL_DATA_CLEAR_FOR_TOC_ERROR*)event_payload;

            MDM_MDA_CMDC_DestroyAssetInfoResponse(
                                    asset_info->session_handle,
                                    asset_info->client_src_handle,
                                    MDM_MDA_DESTROY_TYPE_BOTH);

        }
        break;

        default:
        {

        }
        break;
    }

    MDM_LOG_FN_EXIT(mdm_status);

    return mdm_status;
}


/******************************************************************************
 *  Function Name : MDM_MDA_ConvertCMDCBoolToMDMBool
 *****************************************************************************/
 /*!
 *  \brief          Converts CMDC Bool value(4 bytes)  to MDM Bool Value(1 byte)
 *
 *  \param[in]      cmdc_bool_val  - CMDC Bool value
 *  \param[out]      p_mdm_bool_val - MDM Bool value
 *
 *  \return           None
 *
 *****************************************************************************/
static inline void MDM_MDA_ConvertCMDCBoolToMDMBool(
                                    CMDC_API_Boolean_Type_t cmdc_bool_val,
                                    bool *p_mdm_bool_val)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_ConvertCMDCBoolToMDMBool");
    MDM_LOG_FN_ENTRY();


    if(CMDC_API_BOOLEAN_FALSE == cmdc_bool_val)
    {
        *p_mdm_bool_val = false;
    }
    else if(CMDC_API_BOOLEAN_TRUE == cmdc_bool_val)
    {
        *p_mdm_bool_val = true;
    }
    else
    {
        MDM_LOG_WARN(("Bool value not available 0x%X", cmdc_bool_val));
    }

   MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}


/******************************************************************************
 *  Function Name : MDM_MDA_RetrieveGenreDataFromString

 *****************************************************************************/
 /*!
 *  \brief           Retrieving the Genre and Subgenre from the String
 *
 *  \param[in]       genre_handle          - Genre handle
 *  \param[out]      *p_genre_data          - Genre Data extracted from the String
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_RetrieveGenreDataFromString (
                                                SYSTEMSTRING_Handle             *genre_handle,
                                                API_MDM_CONTENT_GENRE_DETAILS   *p_genre_data)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    MDM_INT_STATUS mdm_return_status = MDM_INT_STATUS_NOT_OK;
    uint32_t actualLength= 0U;
    uint8_t buffer[MAX_GENRE_BUF_LEN] = {0};
    uint8_t  genre_buffer[MAX_GENRE_BUF_LEN] = "";
    uint8_t* genre_buff = NULL;
    uint8_t sub_genre_buffer[MAX_GENRE_BUF_LEN] = "";
    uint8_t* sub_genre_buff = NULL;
    uint8_t genre_index = 0U;
    uint32_t num_genre_elements = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_RetrieveGenreDataFromString");
    MDM_LOG_FN_ENTRY();

    genre_buff = genre_buffer;
    sub_genre_buff = sub_genre_buffer;

    memset(buffer,0,MAX_GENRE_BUF_LEN);
    memset(genre_buffer,0,MAX_GENRE_BUF_LEN);
    memset(sub_genre_buffer,0,MAX_GENRE_BUF_LEN);
    mdm_status = MDM_INT_STATUS_OK;

    MDM_LOG_INFO1(("Index %u Genre_handle 0x%X", num_genre_elements,genre_handle[num_genre_elements]));

    status = SYSTEMSTRING_GetBytes(
                                genre_handle[num_genre_elements],
                                SYSTEMSTRING_ENCODING_UTF8,
                                MAX_GENRE_BUF_LEN,
                                &actualLength,
                                buffer);

    if(SYSTEMSTRING_STATUS_OK == status)
    {
        /*
         * Destroying the SystemString as Application gets Integer values
         */
        status = SYSTEMSTRING_Destroy(genre_handle[num_genre_elements]);
        if(SYSTEMSTRING_STATUS_OK != status)
        {
            MDM_LOG_ERROR(("SYSTEMSTRING_Destroy failed for Genre Handle"));
        }

        MDM_LOG_INFO1(("Genre - Subgenre String %s",buffer));

        /* Extracting Genre String */
        while(MDM_WILD_CHAR != buffer[genre_index])
        {
            if(buffer[genre_index] == '\0')
            {
                MDM_LOG_ERROR(("Genre and SubGenre not separated by TILDE char"));
                if(MDM_INT_STATUS_OK != mdm_return_status)
                {
                    mdm_return_status = MDM_INT_STATUS_NOT_OK;
                }
                mdm_status = MDM_INT_STATUS_NOT_OK;

                p_genre_data[0].genre = API_MDM_INVALID_GENRE_VALUE;
                p_genre_data[0].sub_genre = API_MDM_INVALID_SUB_GENRE_VALUE;
                p_genre_data[0].genre_name = NULL;
                break;
            }
            genre_buff[genre_index] = buffer[genre_index];
            genre_index++;
        }

        if(MDM_INT_STATUS_OK == mdm_status)
        {
            genre_buff[genre_index] = '\0';

            p_genre_data[0].genre = (uint32_t)strtol((const char*)genre_buff,NULL,BASE_16);

            MDM_LOG_INFO1(("Genre String %s",genre_buff));

            /* Extracting Sub Genre String */
            sub_genre_buff = (uint8_t*)strchr((const char*)buffer,MDM_WILD_CHAR);

            if(NULL != sub_genre_buff)
            {
                MDM_LOG_INFO1(("Sub Genre String %s",(sub_genre_buff+1)));

                /* extracting Genre and Subgenre Integer values */
                p_genre_data[0].sub_genre = (uint32_t)strtol((const char*)(sub_genre_buff+1),NULL,BASE_16);
            }

            /* Genre Name is not in use */
            p_genre_data[0].genre_name = NULL;

            MDM_LOG_INFO1(("Genre 0x%X Sub_Genre 0x%X",
                        p_genre_data[0].genre,
                        p_genre_data[0].sub_genre));

            mdm_return_status = MDM_INT_STATUS_OK;
        }
    }

    MDM_LOG_FN_EXIT(mdm_return_status);

    return (mdm_return_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CreateContentIdentifierFromLocator
 *****************************************************************************/
 /*!
 *  \brief            Based on the content_type & content data,
 *                      the content identifier is created
 *
 *  \param[in]       content_type       -  CU_CONTENT_TYPE
 *  \param[in]       content_data       -  content_data for creating the
 *                                         content Identifier
 *  \param[out]      content_idenifier  -  content_idenifier creating by using
 *                                         content_data
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_CreateContentIdentifierFromLocator(
                                            CU_CONTENT_TYPE     content_type,
                                            void*               content_data,
                                            uint8_t*            content_idenifier)
{
    STATUS                  status = ERROR;
    SYSTEM_STATUS           system_status = SYSTEMLOCATOR_STATUS_OK;
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_NOT_OK;
    CU_CONTENT_REFERENCE    cu_content_ref = {0};
    unsigned char           content_id_str[MDM_MAX_CONTENT_BUF_LEN];
    unsigned char           content_inst_id_str[MDM_MAX_CONTENT_BUF_LEN];
    MDM_CONTENT_DETAIL*     content_detail = (MDM_CONTENT_DETAIL*)content_data;

    MDM_DECLARE_FUNCTION("MDM_MDA_CreateContentIdentifierFromLocator");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("content Type %u",content_type));

    memset(content_id_str,0,MDM_MAX_CONTENT_BUF_LEN);
    memset(content_inst_id_str,0,MDM_MAX_CONTENT_BUF_LEN);

    /* Based on the content type the systemlocators are created */
    if((CU_CONTENT_TYPE_VOD == content_type) ||
       (CU_CONTENT_TYPE_LINK == content_type) ||
       (CU_CONTENT_TYPE_LINEAR == content_type) ||
       (CU_CONTENT_TYPE_GROUP == content_type))
    {
        MDM_LOG_INFO1(("Content Id: 0x%X Content Instance ID: 0x%X",
                    content_detail->content_id, content_detail->content_instance_id));

        if(SYSTEMLOCATOR_NULL_HANDLE != content_detail->content_id)
        {
            system_status = SYSTEMLOCATOR_GetStringProperty(
                                           content_detail->content_id,
                                           SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                           MDM_MAX_CONTENT_BUF_LEN,
                                               content_id_str);
            if(SYSTEMLOCATOR_STATUS_OK != system_status)
            {
                MDM_LOG_ERROR(("Extracting string from content_id Id failed"));
            }
        }

        if(SYSTEMLOCATOR_NULL_HANDLE != content_detail->content_instance_id)
        {
            system_status = SYSTEMLOCATOR_GetStringProperty(
                                            content_detail->content_instance_id,
                                            SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                            MDM_MAX_CONTENT_BUF_LEN,
                                            content_inst_id_str);
            if(SYSTEMLOCATOR_STATUS_OK != system_status)
                {
                MDM_LOG_ERROR(("Extracting string from content_instance_id Id failed"));
            }
        }

        cu_content_ref.content_id           = content_id_str;
        cu_content_ref.content_instance_id  = content_inst_id_str;
        cu_content_ref.other_identifier     = content_detail->other_identifier;

        /* Create Cotent Identifier */
        status = CU_CreateContentIdentifier(
                                CU_CONTENT_SOURCE_CMDC,
                                content_type,
                                (CU_CONTENT_REFERENCE*)&cu_content_ref,
                                content_idenifier,
                                MDM_MAX_IDENTIFIER_LENGTH);
        if(OK == status)
        {
            MDM_LOG_INFO1(("content Identifier %s",content_idenifier));
            mdm_status = MDM_INT_STATUS_OK;
        }
        else
        {
            MDM_LOG_ERROR(("Creating CU for VOD Content failed with status 0x%X",status));
        }
    }
    else
    {
        MDM_LOG_ERROR(("Content type not supported"));
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CreateContentIdentifierForEventLocator
 *****************************************************************************/
 /*!
 *  \brief            Based on the channel locator the content
 *                    identifier is created
 *
 *  \param[in]       content_detail      -  Content Detail - Content/Instance Id
 *  \param[in]       channel_handle      -  channel locator handle
 *  \param[in]       event_id            -  event id
 *  \param[out]      content_idenifier   -  content identifier
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_CreateContentIdentifierForEventLocator(
                                            MDM_CONTENT_DETAIL    content_detail,
                                            SYSTEMLOCATOR_Handle  channel_handle,
                                            uint32_t              event_id,
                                            uint8_t*              content_idenifier)
{
    STATUS status = ERROR;
    SYSTEM_STATUS  system_status = SYSTEMLOCATOR_STATUS_FAILED;
    MDM_INT_STATUS mdm_status = MDM_INT_STATUS_NOT_OK;
    CU_DVB_EVENT_REF event_ref;
    CU_CONTENT_REFERENCE    content_ref;
    unsigned char content_id[MDM_MAX_CONTENT_BUF_LEN];
    unsigned char content_inst_id[MDM_MAX_CONTENT_BUF_LEN];


    uint32_t cmdc_property = 0U;

    MDM_DECLARE_FUNCTION("MDM_MDA_CreateContentIdentifierForEventLocator");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("content detail %u %u channel_handle %u  event_id %u",
        content_detail.content_id,content_detail.content_instance_id,channel_handle, event_id));

    memset(&event_ref, 0x0U, sizeof(CU_DVB_EVENT_REF));

    memset(&content_ref, 0x0U, sizeof(CU_CONTENT_REFERENCE));

    do
    {
        system_status = SYSTEMLOCATOR_GetStringProperty(
                                           content_detail.content_id,
                                           SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                           MDM_MAX_CONTENT_BUF_LEN,
                                           content_id);

        system_status = SYSTEMLOCATOR_GetStringProperty(
                                            content_detail.content_instance_id,
                                            SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                            MDM_MAX_CONTENT_BUF_LEN,
                                            content_inst_id);

        content_ref.content_id = content_id;
        content_ref.content_instance_id = content_inst_id;

        /* Extract the service triplet from the locator and create the contnet identifier */
        system_status = SYSTEMLOCATOR_GetIntegerProperty(
                                                    channel_handle,
                                                    SYSTEMLOCATOR_PROPID_I_SERVICE_ID,
                                                    &cmdc_property);
        if(SYSTEMLOCATOR_STATUS_OK != system_status)
        {
            MDM_LOG_ERROR(("Retrieving Service Id failed with status %u",system_status));
            break;
        }

        event_ref.service_id = (USHORT)cmdc_property;

        system_status = SYSTEMLOCATOR_GetIntegerProperty(
                                                        channel_handle,
                                                        SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                                        &cmdc_property);
        if(SYSTEMLOCATOR_STATUS_OK != system_status)
        {
            MDM_LOG_ERROR(("Retrieving Transport Id failed with status %u",system_status));
            break;
        }
        event_ref.transport_stream_id = (USHORT)cmdc_property;

        system_status = SYSTEMLOCATOR_GetIntegerProperty(
                                                        channel_handle,
                                                        SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                                        &cmdc_property);
        if(SYSTEMLOCATOR_STATUS_OK != system_status)
        {
            MDM_LOG_ERROR(("Retrieving Network Id failed with status %u",system_status));
            break;
        }
        event_ref.original_network_id = (USHORT)cmdc_property;

        event_ref.event_id = (uint16_t)event_id;

        content_ref.other_identifier    = (void *)&event_ref;

        status = CU_CreateContentIdentifier(
                                    CU_CONTENT_SOURCE_CMDC,
                                    CU_CONTENT_TYPE_LINEAR,
                                    (CU_CONTENT_REFERENCE*)&content_ref,
                                    content_idenifier,
                                    MDM_MAX_IDENTIFIER_LENGTH);
        if(OK != status)
        {
            MDM_LOG_ERROR(("Creating Content Identifier failed"));
            break;
        }

        MDM_LOG_INFO1(("Content Identifier for channel locator %s",content_idenifier));
        mdm_status = MDM_INT_STATUS_OK;

    }while(false);

    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}

/******************************************************************************
 *  Function Name : MDM_MDA_CreateContentIdentifierForInstanceDelivery
 *****************************************************************************/
 /*!
 *  \brief            Based on the delivery type and the instance id, the content
 *                    identifier is created
 *
 *  \param[in]       delivery_type      -  delivery type
 *  \param[in]       instance_handle    -  instance handle
 *  \param[out]      content_idenifier  -  content identifier
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_CreateContentIdentifierForInstanceDelivery(
                                                    API_MDM_CONTENT_DELIVERY_TYPE   delivery_type,
                                                    SYSTEMLOCATOR_Handle            instance_handle,
                                                    uint8_t*                        content_identifier)
{
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    CU_CONTENT_TYPE     content_type = CU_CONTENT_TYPE_INVALID;
    MDM_CONTENT_DETAIL  content_detail;

    MDM_DECLARE_FUNCTION("MDM_MDA_CreateContentIdentifierForInstanceDelivery");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("delivery_type %u instance_handle %u",delivery_type,instance_handle));

    content_detail.content_id = SYSTEMLOCATOR_NULL_HANDLE;
    content_detail.content_instance_id = instance_handle;
    content_detail.other_identifier     = NULL;

    switch(delivery_type)
    {
        case API_MDM_CONTENT_DELIVERY_TYPE_DVB:
        {
            content_type = CU_CONTENT_TYPE_LINEAR;
        }
        break;

        case API_MDM_CONTENT_DELIVERY_TYPE_PDL:
        case API_MDM_CONTENT_DELIVERY_TYPE_VODRTSP:
        {
            content_type = CU_CONTENT_TYPE_VOD;
        }
        break;

        default:
        {
            MDM_LOG_ERROR(("delivery_type: %u not available",delivery_type));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
        break;
    }

    if(MDM_INT_STATUS_OK == mdm_status)
    {
        mdm_status = MDM_MDA_CreateContentIdentifierFromLocator(
                                             content_type,
                                            (MDM_CONTENT_DETAIL*)&content_detail,
                                            content_identifier);
        if(MDM_INT_STATUS_OK == mdm_status)
        {
            MDM_LOG_INFO1(("content_identifier: %s",content_identifier));
        }
        else
        {
            MDM_LOG_ERROR(("Creating CU for Instance delivery failed"));
        }
    }
    MDM_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CreateMaterialContentIdentifier

 *****************************************************************************/
 /*!
 *  \brief          This function create the Content Identifier for Related
 *                  Material by using Content ID, Content Instance ID & Other
 *                  Identifier.
 *
 *  \param[in]      content_id_hdl          - Content ID Locator Handle
 *  \param[in]      content_instance_id_hdl - Content Instance ID Locator Handle
 *  \param[in]      other_identifier_hdl    - Other Identifier System String
 *  \param[out]      p_data                 -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as API_MDM_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_CreateMaterialContentIdentifier(
                                SYSTEMLOCATOR_Handle    content_id_hdl,
                                SYSTEMLOCATOR_Handle    content_instance_id_hdl,
                                SYSTEMSTRING_Handle     other_identifier_hdl,
                                API_MDM_DATA            *p_data)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    MDM_CONTENT_DETAIL      content_detail = {SYSTEMLOCATOR_NULL_HANDLE, SYSTEMLOCATOR_NULL_HANDLE, NULL};
    CU_DVB_EVENT_REF        dvb_event_info;
    CU_CONTENT_TYPE         cu_content_type = CU_CONTENT_TYPE_INVALID;
    ULONG                   upid_value;
    uint8_t*                other_id_str = NULL;
    char *                  start_ptr = NULL;
    UBYTE                   event_ref_params_read = 0;

    MDM_DECLARE_FUNCTION("MDM_MDA_CreateMaterialContentIdentifier");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_PARAMS(("content_id_hdl: 0x%X content_instance_id_hdl: 0x%X other_identifier_hdl: 0x%X",
                   content_id_hdl, content_instance_id_hdl, other_identifier_hdl));


    /* For Linked_PVOD & Alternate_PVOD the Content type is LINK else it should be VOD */
    if((API_MDM_MATERIAL_CLASSIFICATION_TYPE_LINKED_PVOD ==
        p_data->request_data_ptr.p_material->classification_type) ||
      (API_MDM_MATERIAL_CLASSIFICATION_TYPE_ALTERNATE_PVOD ==
        p_data->request_data_ptr.p_material->classification_type))
    {
        cu_content_type = CU_CONTENT_TYPE_LINK;
    }
    else
    {
        cu_content_type = CU_CONTENT_TYPE_VOD;
    }

    /*
     * If Other Identifier is present, then parse the Identifier as per the
     * Format of Other Identifier.
     */
    if(other_identifier_hdl != SYSTEMSTRING_NULL_HANDLE)
    {
        /* Decode the other_identifier_hdl */
        if(MDM_INT_STATUS_OK == MDM_Utils_DecodeSystemString(
                                                        other_identifier_hdl,
                                                        &other_id_str))
        {
            /* If Identifier contain the UPID string, then Parse the UPID_value */
            start_ptr = (char*)strstr((const char*)other_id_str,(const char*)MDM_UPID_STRING);
            if(NULL == start_ptr)
            {
                /* If Identifier contains DVB string, then fill the dvb_event_info */
                start_ptr = (char*)strstr((const char*)other_id_str,(const char*)MDM_DVB_STRING);
                if(NULL != start_ptr)
                {
                    /*lint -save -e734 */
                    event_ref_params_read =
                        sscanf((char *)start_ptr,MDM_DVB_STRING"%hu.%hu.%hu.%hu",
                                &dvb_event_info.original_network_id,
                                &dvb_event_info.transport_stream_id,
                                &dvb_event_info.service_id,
                                &dvb_event_info.event_id);
                    if(MDM_EVENT_REF_PARAMS == event_ref_params_read)
                    {
                        content_detail.other_identifier = (void *)&dvb_event_info;
                        cu_content_type                 = CU_CONTENT_TYPE_LINEAR;
                    }
                    /*lint -restore */
                }
                else
                {
                    MDM_LOG_ERROR(("other_id_str is format not proper, "
                        "other_id_str: %s", other_id_str));
                }
            }
            else
            {
                content_detail.other_identifier = (void *)start_ptr;
                cu_content_type                 = CU_CONTENT_TYPE_LINK;
            }

            /* Free the memory allocated for System String */
            (void)MDM_CTRL_FreeMemory((void *)other_id_str);
            other_id_str = NULL;
        }
    }

    /* Fill the Content ID & Content Instace ID */
    content_detail.content_id           = content_id_hdl;
    content_detail.content_instance_id  = content_instance_id_hdl;

    if(MDM_INT_STATUS_OK != MDM_MDA_CreateContentIdentifierFromLocator(
                            cu_content_type,
                            (MDM_CONTENT_DETAIL*)&content_detail,
                            (p_data->request_data_ptr.p_material->content_identifier)))
    {
        MDM_LOG_ERROR(("Failed to Create Content Identifier"));
    }

    /* Delete the Content ID Locator */
    if(SYSTEMLOCATOR_NULL_HANDLE != content_id_hdl)
    {
        if(SYSTEMLOCATOR_Delete(content_id_hdl) != SYSTEMLOCATOR_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMLOCATOR_Delete failed for content id"));
        }
    }

    /* Delete the Content Instance ID Locator */
    if(SYSTEMLOCATOR_NULL_HANDLE != content_instance_id_hdl)
    {
        if(SYSTEMLOCATOR_Delete(content_instance_id_hdl) != SYSTEMLOCATOR_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMLOCATOR_Delete failed for content_instance_id_hdl"));
        }
    }

    /* Destroy the Other Identifier System String */
    if(SYSTEMSTRING_NULL_HANDLE != other_identifier_hdl)
    {
        if(SYSTEMSTRING_Destroy(other_identifier_hdl) != SYSTEMSTRING_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMSTRING_Destroy failed for other_identifier_hdl"));
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_CheckForLinearLinkIdentifier
 *****************************************************************************/
 /*!
 *  \brief          This function check for the Linear Event Local Identifier
 *                  present in the content Identifier.
 *                  Other Identifier in (LEL)/(LLC) is Event Reference.
 *                  If:
                    content_source is CU_CONTENT_SOURCE_LOCAL/CU_CONTENT_SOURCE_CMDC &
 *                  content_type is CU_CONTENT_TYPE_LINEAR/CU_CONTENT_TYPE_LINK
 *                  then the request come for the Local SI events.
 *
 *  \param[in]       num_filters        - number of filters to be configured
 *
 *  \param[in]       p_filter_params    - filter parameters for configuratio
 *
 *  \param[out]      b_linearlink_identifier - Flag to find that Content Identifier is
 *                                       for LEL(Linear Event Local)
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_CMDC_CheckForLinearLinkIdentifier(
                                uint32_t                        num_filters,
                                API_MDM_FILTER_CONFIG_PARAMS *  filter_params,
                                bool *                          b_linearlink_identifier)
{
    MDM_INT_STATUS          mdm_status = MDM_INT_STATUS_OK;
    STATUS                  status = ERROR;
    uint8_t *               temp_content_idendifier = NULL;
    CU_CONTENT_SOURCE       content_source = CU_CONTENT_SOURCE_INVALID;
    CU_CONTENT_TYPE         content_type = CU_CONTENT_TYPE_INVALID;
    uint32_t                indx;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_CheckForLinearLinkIdentifier");
    MDM_LOG_FN_ENTRY();

    do
    {
        for(indx = 0; indx < num_filters; indx++)
        {
            if(API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER == filter_params[indx].filter_type)
            {
                MDM_LOG_INFO1(("filter type API_MDM_FILTER_TYPE_CONTENT_IDENTIFIER"));

                temp_content_idendifier = (uint8_t *)filter_params[indx].config_info.p_config_value;

                /* Retrieve the content source */
                status = CU_GetContentSource(temp_content_idendifier, &content_source);
                if(OK != status)
                {
                    MDM_LOG_ERROR(("Failed to Get Content Source"));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                    break;
                }

                /* Retrieve the content Type */
                status = CU_GetContentType(temp_content_idendifier, &content_type);
                if(OK != status)
                {
                    MDM_LOG_ERROR(("Failed to Get Content Source"));
                    mdm_status = MDM_INT_STATUS_NOT_OK;
                    break;
                }

                MDM_LOG_INFO1(("Source of the content Source %u Content Type: %u",
                    content_source, content_type));

                /* Based on the Content Source &  Type, Linear Local Flag is Set */
                if(((CU_CONTENT_SOURCE_LOCAL == content_source) && (CU_CONTENT_TYPE_LINEAR == content_type)) ||
                   ((CU_CONTENT_SOURCE_CMDC  == content_source) && (CU_CONTENT_TYPE_LINK   == content_type)))
                {
                     /* All is Well */
                    *b_linearlink_identifier = true;
                }
            }
        }

    } while(false);

    MDM_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CreateSysStringForLinearLocalIdentifier
 *****************************************************************************/
 /*!
 *  \brief          This function Create System String.
 *                  First Event Reference from the Content Identifier & then
 *                  it is converted into CMDC Broadcast Event ID format as
 *                  dvb~dvb://AA.BB.CC.DD
 *
 *  \param[in]        content_identifier - content identifier
 *  \param[out]       content_string_handle - System String
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_CreateSysStringForLinearLocalIdentifier(
                                    uint8_t*                 content_identifier,
                                    SYSTEMSTRING_Handle*     content_string_handle)
{
    STATUS              status = ERROR;
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;
    DVB_EVENT_REF       event_ref = {0};
    uint8_t             other_identifier[MDM_MAX_CONTENT_BUF_LEN] = {0};
    SYSTEMLANG_ISO639   language;

    MDM_DECLARE_FUNCTION("MDM_MDA_CreateSysStringForLinearLocalIdentifier");
    MDM_LOG_FN_ENTRY();

    /* Get Event Reference from the Content Identifier */
    status = CU_GetContentReference(
                                content_identifier,
                                CU_GET_REF_TYPE_EVENT_REF,
                                (uint8_t *)&event_ref,
                                MDM_MAX_CONTENT_BUF_LEN);
    if(OK == status)
    {
        MDM_LOG_INFO1(("content_id %s", other_identifier));

        /* Create CMDC Broadcast Event ID format as dvb~dvb://AA.BB.CC.DD */
        sprintf((char *)other_identifier,"%s%04X.%04X.%04X.%04X",
                                      MDM_DVB_STRING,event_ref.original_network_id,
                                      event_ref.transport_stream_id,
                                      event_ref.service_id,
                                      event_ref.event_id);

        MDM_LOG_INFO1(("other_identifier: %s",other_identifier));

        /*lint -save -e778 */
        if(SYSTEMLANG_MapIso639((const uint8_t *)"eng", &language) != SYSTEMLANG_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }
        /*lint -restore */
        /* Create System String */
        else if(SYSTEMSTRING_Create(other_identifier,
                                      (uint8_t)strlen((const char *)other_identifier),
                                      SYSTEMSTRING_ENCODING_UTF8,
                                      language,
                                      (bool)true,
                                      content_string_handle) != SYSTEMSTRING_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMSTRING_Create failed"));
        }
        else
        {
            /* All is Well */
            mdm_status = MDM_INT_STATUS_OK;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CreateSysStringForLinkIdentifier
 *****************************************************************************/
 /*!
 *  \brief          This function Create System String for Link Identifier
 *                  "upid~<UPID>"
 *
 *  \param[in]        content_identifier - content identifier
 *  \param[out]       content_string_handle - System String
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_CreateSysStringForLinkIdentifier(
                                    uint8_t*                 content_identifier,
                                    SYSTEMSTRING_Handle*     content_string_handle)
{
    STATUS              status = ERROR;
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_NOT_OK;
    uint8_t             other_identifier[MDM_MAX_CONTENT_BUF_LEN] = {0};
    uint32_t            upid_value = 0;
    SYSTEMLANG_ISO639   language;

    MDM_DECLARE_FUNCTION("MDM_MDA_CreateSysStringForLinkIdentifier");
    MDM_LOG_FN_ENTRY();

    /* Get Other Identifer from the Content Identifier */
    
    status = CU_GetContentReference(content_identifier,
                           CU_GET_REF_TYPE_OTHER_IDENTIFIER,
                           other_identifier,
                           MDM_MAX_CONTENT_BUF_LEN);
    if(OK == status)
    {
        MDM_LOG_INFO1(("content_identifier %s, other_identifier: %s", content_identifier, other_identifier));

        if(SYSTEMLANG_MapIso639((const uint8_t *)"eng", &language) != SYSTEMLANG_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMLANG_MapIso639 failed"));
        }
        /* Create System String */
        else if(SYSTEMSTRING_Create(other_identifier,
                                      (uint8_t)strlen((const char *)other_identifier),
                                      SYSTEMSTRING_ENCODING_UTF8,
                                      language,
                                      true,
                                      content_string_handle) != SYSTEMSTRING_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMSTRING_Create failed"));
        }
        else
        {
            /* All is Well */
            mdm_status = MDM_INT_STATUS_OK;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CreateContentLocatorFromContentIdentifier
 *****************************************************************************/
 /*!
 *  \brief           Creates and Return Sysetmlocator handles for the appropriate
 *                   content
 *
 *  \param[in]        content_type          - content type
 *  \param[in]        content_identifier    - content identifier
 *  \param[out]       content_handle        - content handle
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_CreateContentLocatorFromContentIdentifier(
                                                    CU_GET_CONTENT_REF_TYPE  content_type,
                                                    uint8_t*                 content_identifier,
                                                    SYSTEMLOCATOR_Handle*    content_handle)
{
    STATUS              status = ERROR;
    MDM_INT_STATUS      mdm_status = MDM_INT_STATUS_OK;
    uint8_t             content_id[MDM_MAX_CONTENT_BUF_LEN];

    MDM_DECLARE_FUNCTION("MDM_MDA_CreateContentLocatorFromContentIdentifier");
    MDM_LOG_FN_ENTRY();

    MDM_LOG_INFO1(("Type of content 0x%X", content_type));

    if(CU_GET_REF_TYPE_CONTENT_ID == content_type)
    {
        status = CU_GetContentReference(
                                    content_identifier,
                                    CU_GET_REF_TYPE_CONTENT_ID,
                                    (uint8_t *)content_id,
                                    MDM_MAX_CONTENT_BUF_LEN);

    }
    else if(CU_GET_REF_TYPE_CONTENT_INST_ID == content_type)
    {
        status = CU_GetContentReference(
                                    content_identifier,
                                    CU_GET_REF_TYPE_CONTENT_INST_ID,
                                    (uint8_t *)content_id,
                                    MDM_MAX_CONTENT_BUF_LEN);
    }
    if(OK == status)
    {
        MDM_LOG_INFO1(("content_id %s", content_id));
        if (SYSTEMLOCATOR_CreateEmpty(
                            SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                            SYSTEMLOCATOR_TYPE_GENERIC_ID,
                            content_handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed"));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
        else if (SYSTEMLOCATOR_SetStringProperty(
                                *content_handle,
                                SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                (uint8_t *)content_id) !=
                                SYSTEMLOCATOR_STATUS_OK)
        {
            MDM_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed "));

            /* Delete the handle */
            if(SYSTEMLOCATOR_Delete(*content_handle) != SYSTEMLOCATOR_STATUS_OK)
            {
                MDM_LOG_ERROR(("SYSTEMLOCATOR_Delete failed"));
            }
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_DestroyMetadataSetForCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function destroys the set of metadata created by CMDC
 *                    Destroying the dataset handle will release all the memory
 *                    used and associated with the dataset.
 *                    The dataset handle is invalid after this call.
 *
 *  \param[in]        metadata_handle  -  Handle To the Metadata Set that has to be destroyed
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_DestroyMetadataSetForCMDC(API_MDM_MetadataSet_Handle metadata_handle)
{
   MDM_INT_STATUS mdm_status = MDM_INT_STATUS_OK;
   SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;

   MDM_DECLARE_FUNCTION("MDM_MDA_DestroyMetadataSetForCMDC");
   MDM_LOG_FN_ENTRY();

   MDM_LOG_PARAMS(("CMDC MetaData Handle: 0x%X", metadata_handle));

   system_status = CMDC_API_Destroy_PropertyCollection(
                                          f_cmdc_client_handle,
                                          metadata_handle);
   if(CMDC_API_STATUS_OK != system_status)
   {
      mdm_status = MDM_INT_STATUS_NOT_OK;
      MDM_LOG_ERROR(("Destroying Metadata set failed"));
   }

   MDM_LOG_FN_EXIT(mdm_status);

   return (mdm_status);
}


/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_RequestAssetInfo
 *****************************************************************************/
 /*!
 *  \brief            Checks if the mime type set by client matches with the available is server
 *
 *  \param[in]        mime_type_info  - Mime type info set by client
 *  \param[in]        mime_type - Mime type available is Server
 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static bool MDM_CheckIfValidMimeType(
                                MDM_CMDC_DATA_FOR_SERVICE_LIST* mime_type_info,
                                SYSTEMSTRING_Handle mime_type)
{
    MDM_INT_STATUS  mdm_status;
    uint8_t *       org_mime_type = NULL;
    uint32_t        mime_type_index = 0U;
    uint8_t         mime_type_matched = false;

    MDM_DECLARE_FUNCTION("MDM_CheckIfValidMimeType");
    MDM_LOG_FN_ENTRY();

    do
    {
        if(NULL == mime_type)
        {
            break;
        }

        mdm_status = MDM_Utils_DecodeSystemString(
                                mime_type,
                                &org_mime_type);

        if( MDM_INT_STATUS_OK != mdm_status)
        {
            MDM_LOG_ERROR(("MDM image uri decoding failed return status %d",mdm_status));
            break;
        }

        MDM_LOG_INFO1(("org_mime_type:%s  mime_type_info_cnt %u",
            org_mime_type, mime_type_info->mime_type_cnt));

        for(mime_type_index = 0U; mime_type_index < mime_type_info->mime_type_cnt; mime_type_index++)
        {
             MDM_LOG_INFO1(("mime_type:%s  mime_type %s",
            (int8_t *)org_mime_type,mime_type_info->mime_type[mime_type_index]));

            if(0U == strcasecmp((char *)org_mime_type,(const char *)mime_type_info->mime_type[mime_type_index]))
            {
                mime_type_matched = true;
                break;
            }
        }

    }while(false);

    /* free the allocated memory for image uri by MDM_UTIL */
    if (NULL != org_mime_type)
    {
        MDM_CTRL_FreeMemory(org_mime_type);
        org_mime_type = NULL;
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return mime_type_matched;
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_DestroyCMDCRequest
 *****************************************************************************/
 /*!
 *  \brief            This function used to destroy the CMDC request handle
 *
 *  \param[in]        request_handle  - request handle of cmdc

 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - failed to destroy with cmdc/invalid param.
 *
 *****************************************************************************/
static MDM_INT_STATUS MDM_MDA_CMDC_DestroyCMDCRequest(
                                        API_MDM_Request_Handle request_handle)
{
    SYSTEM_STATUS   system_status   = CMDC_API_STATUS_FAILED;
    MDM_INT_STATUS  mdm_status      = MDM_INT_STATUS_NOT_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_DestroyCMDCRequest");
    MDM_LOG_FN_ENTRY();

    if(API_MDM_INVALID_HANDLE != request_handle)
    {
        mdm_status = MDM_INT_STATUS_OK;
        /* destroy the cmdc request handle */
        system_status = CMDC_API_Destroy_Request(request_handle);
        if(CMDC_API_STATUS_OK != system_status)
        {
            MDM_LOG_ERROR(("cmdc destroy req failed status:0x%x",system_status));
            mdm_status = MDM_INT_STATUS_NOT_OK;
        }
    }

    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

/******************************************************************************
 *  Function Name : MDM_MDA_CMDC_DestroyResponse
 *****************************************************************************/
 /*!
 *  \brief            This function used to destroy the CMDC response handle.
 *                    On application calling free response this function is invoked.
 *                    This is a async call .
 *
 *  \param[in]        response_handle  - response handle of cmdc

 *
 *  \return           Returns the status of the request as MDM_INT_STATUS.
 *                    Possible values are
 *                    MDM_INT_STATUS_OK - Request executed successfully.
 *                    MDM_INT_STATUS_NOT_OK - failed to destroy with cmdc/invalid param.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_MDA_CMDC_DestroyResponse(API_MDM_Response_Handle response_handle)
{
    SYSTEM_STATUS   system_status   = CMDC_API_STATUS_FAILED;
    MDM_INT_STATUS  mdm_status      = MDM_INT_STATUS_OK;

    MDM_DECLARE_FUNCTION("MDM_MDA_CMDC_DestroyResponse");
    MDM_LOG_FN_ENTRY();

    system_status = CMDC_API_Destroy_Response(
                                       f_cmdc_client_handle,
                                       response_handle);
    if(CMDC_API_STATUS_OK != system_status)
    {
        MDM_LOG_ERROR(("cmdc destroy response failed status:0x%x response_handle:0x%x",system_status,response_handle));
        mdm_status = MDM_INT_STATUS_NOT_OK;
    }
    
    MDM_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

static void MDM_MDA_ConvertCMDCDeliveryTypeToMDMDeliveryType(
                                          uint32_t* cmdc_delivery_type,
                                          API_MDM_CONTENT_DELIVERY_TYPE* mdm_delivery_type)
{
    MDM_DECLARE_FUNCTION("MDM_MDA_ConvertCMDCDeliveryTypeToMDMDeliveryType");
    MDM_LOG_FN_ENTRY();

    switch(*cmdc_delivery_type)
    {
        case CMDC_API_PB_CONTENT_DELIVERY_TYPE_DVB:
            *mdm_delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_DVB;
            break;

        case CMDC_API_PB_CONTENT_DELIVERY_TYPE_NDS_ABR:
            *mdm_delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_NDSABR;
            break;
        case CMDC_API_PB_CONTENT_DELIVERY_TYPE_PDL:
            *mdm_delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_PDL;
            break;

        case CMDC_API_PB_CONTENT_DELIVERY_TYPE_VOD_RTSP:
            *mdm_delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_VODRTSP;
            break;

        case CMDC_API_PB_CONTENT_DELIVERY_TYPE_HLS_ABR:
            *mdm_delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_HLSABR;
            break;
            
        case CMDC_API_PB_CONTENT_DELIVERY_TYPE_SMOOTH_ABR:
            *mdm_delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_SMOOTHABR;
            break;          

        default:
            MDM_LOG_INFO1(("Unhandled CMDC delivery type : %d",cmdc_delivery_type));
            break;          
    }

    MDM_LOG_FN_EXIT(MDM_INT_STATUS_OK);
}

static void MDM_MDA_SetServiceMediaServerCommParams(API_MDM_Request_Handle request_handle)
{
    MDM_INT_STATUS status = MDM_INT_STATUS_NOT_OK;
    SYSTEM_STATUS sys_status = SYSTEM_STATUS_NOT_OK;
    CMDC_API_Comm_Options_t cmdc_comm_options = {0};
    CMDC_API_Comm_Option_value_t option_value;
    SYSTEMSTRING_Handle string_handle;
    SYSTEMCONFIG_HANDLE file_hdl;
    uint8_t host_header[MDM_MAX_HTTP_HOST_HEADER_STR_LEN + 1] = {0};
    uint32_t host_header_len = MDM_MAX_HTTP_HOST_HEADER_STR_LEN;
    SYSTEMLANG_ISO639 default_lang = SYSTEMLANG_TO_NUMBER('e','n','g');

    MDM_DECLARE_FUNCTION("MDM_MDA_ConvertCMDCDeliveryTypeToMDMDeliveryType");
    MDM_LOG_FN_ENTRY();

    sys_status = SYSTEMCONFIG_OpenFile(MDM_CONFIG_FILE,&file_hdl);

    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        sys_status = SYSTEMCONFIG_GetStringValue(file_hdl, MDM_CHL_CSN_FEATURE_CONFIG,
                    MDM_CHL_CSN_SERVICE_MEDIA_SERVER_HTTP_HOST_HEADER,
                    &host_header_len,(char *)host_header);
        SYSTEMCONFIG_CloseFile(file_hdl);
    }

    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        MDM_LOG_INFO1(("MDM_MDA_SetServiceMediaServerCommParams: host_header = %s",host_header));
        sys_status = SYSTEMSTRING_Create((const uint8_t*)host_header, host_header_len, 
                    SYSTEMSTRING_ENCODING_UTF8, default_lang, true, &string_handle);
    }
    if(SYSTEM_STATUS_IS_OK(sys_status))
    {
        cmdc_comm_options.option = CMDC_API_COMM_S_HTTP_REQ_HOST_HEADER;
        cmdc_comm_options.num_values = 1;
        option_value.string_value = string_handle;
        cmdc_comm_options.option_value = &option_value;

        sys_status = CMDC_API_Set_CommunicationParams(request_handle,1,&cmdc_comm_options);
        if(SYSTEM_STATUS_IS_OK(sys_status))
        {
            status = MDM_INT_STATUS_OK;
        }

        SYSTEMSTRING_Destroy(string_handle);
    }

    MDM_LOG_FN_EXIT(status);
}
