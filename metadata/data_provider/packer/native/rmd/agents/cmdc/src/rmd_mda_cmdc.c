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
*  Task/Module Name     : MDA interface to internal CMDC agent
*  File Name            : rmd_mda_cmdc.c
*  Author               : Pooja S/Mahind PG
*  Originated           :
*  Description          : This file will have all the internal RMD implementation
*                         for CMDC MetaData Agent - Request and Retrieval of data
*                         for Servicelist object and other metadata properties
*
*******************************************************************************/
/*lint -e19 -e612 -e49 -e601 -e10 -e652 -e129 -e101 -e132 -e830*/
/* Std includes */
#include "type.h"

/* ANSI Includes */
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <stdbool.h>
#include <stdlib.h>
#include <nds/xstd.h>

/* System common headers */
#include "device.h"
#include "xtv1_037.h"

/* API includes */
#include "apitype.h"
#include "apiinit.h"
#include "apiprov.h"
#include "apisvm.h"
#include "apisienq.h"
#include "apigui.h"
#include "api_ffs.h"
#include "api_cmm.h"
#include "apiofs.h"
#include "sqlite3.h"
#include "apiofs.h"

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
#include "appevent.h"

/* External includes */
#include "content_util.h"
#include "cmdc_api_pb.h"
#include "cmdc_property.h"
#include "cmdc_filter_sort.h"
#include "cmdc_api.h"
#include "dp_internal.h"

/* RMD Internal Includes */
#include "rmd_log.h"
#include "dp_mdm.h"
#include "dp_mdm_internal.h"
#include "rmd_mda_interface.h"
#include "rmd_mda_cmdc.h"

/*lint +e19 +e612 +e49 +e601 +e10 +e652 +e129 +e101 +e132 +e830*/

/*!============================================================================*/
/*!====================Static Definitions and Macros===========================*/
/*!============================================================================*/

#define RMD_MDA_CMDC_MAX_METADATA_PROPERTIES                    (128U)

#define RMD_MDA_CMDC_MAX_BASE_CONTENT_METADATA_PROPERTIES       (27U)

#define RMD_MDA_CMDC_MAX_CONTENT_DRM_METADATA_PROPERTIES        (9U)

#define RMD_MDA_CMDC_MAX_OFFER_DRM_METADATA_PROPERTIES          (10U)

#define RMD_MDA_CMDC_MAX_MEDIA_METADATA_PROPERTIES              (2U)

#define RMD_MDA_CMDC_MAX_CREDIT_METADATA_PROPERTIES             (5U)

#define RMD_MDA_CMDC_MAX_MATERIAL_PROPERTIES                    (5U)

#define RMD_MDA_CMDC_MAX_PARENTAL_RATING_PROPERTIES             (3U)

#define RMD_MDA_CMDC_MAX_CLASSIFICATION_PROPERTIES              (9)

#define MAX_GENRE_BUF_LEN                                       (32)

#define BASE_16                                                 (16)

#define RMD_MDA_CMDC_WILD_CHAR                                  '~'

#define RMD_MDA_CMDC_EVENT_REF_PARAMS                           (4U)

#define RMD_MDA_CMDC_UPID_STRING                                "upid~"

#define RMD_MDA_CMDC_DVB_STRING                                 "dvb~dvb://"

static uint32_t f_mdm_prop_mapped_cmdc_prop[RMD_MDA_CMDC_MAX_METADATA_PROPERTIES];

static uint32_t f_cmdc_client_handle = DP_RMD_INVALID_HANDLE;

static uint32_t f_total_individual_prop = 0U;


/*!============================================================================*/
/*!========================== Static Functions =======================================*/
/*!============================================================================*/

static void mapRMDPropertiesToCMDC(void);

static void mapRMDRetrievalTypeToCMDCRetrievalType(
                    DP_RMD_RETRIEVAL_TYPE       rmd_retrieval_type,
                    CMDC_API_Retrieval_Type_t * cmdc_retrieval_type);

static DP_RMD_STATUS createMetadataSetForCMDC(
                            uint32_t                    num_of_items,
                            ULONG                       *p_metadata_list,
                            DP_RMD_MetadataSet_Handle   *p_metadata_handle);

static void aggregateCMDCBaseContentProp(
                uint32_t * cmdc_metatdata_property);

static void aggregateCMDCContentDrmProp(
                uint32_t * cmdc_drm_property);

static void aggregateCMDCOfferProp(
                uint32_t * cmdc_offer_property);

static void aggregateCMDCOfferDrmProp(
                uint32_t * cmdc_offer_drm_property);

static void aggregateCMDCMediaProp(
                uint32_t * cmdc_media_property);

static void aggregateCMDCCreditProp(
                uint32_t * cmdc_credit_property);

static void aggregateCMDCParentalRatingProperties(
                uint32_t * cmdc_parental_rating_property);

static void aggregateCMDCBaseClassificationProp(
                uint32_t * cmdc_classification_property);

static void aggregateCMDCMaterialProp(
                uint32_t * cmdc_material_property);

static DP_RMD_STATUS mapRMDMetadataPropToCMDCProp(
                              uint32_t  num_of_metadata_prop,
                              ULONG     *metadata_property_list,
                              uint32_t  *cmdc_metadata_property,
                              uint32_t  *num_of_metadata_properties);

static DP_RMD_STATUS getBaseContentDataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data);

static DP_RMD_STATUS getContentDrmMetaDataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data);

static DP_RMD_STATUS getParentalRatingInfo(
                            DP_RMD_Object_Handle  *         p_object_handle,
                            DP_RMD_PARENTAL_RATING_INFO *   parental_rating_data,
                            uint32_t                        parental_rating_prop);

static DP_RMD_STATUS getMediaDataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data);

static DP_RMD_STATUS getCreditMetadataFromCMDC(
                                DP_RMD_Object_Handle *  p_object_handle,
                                uint32_t                start_index,
                                uint32_t *              num_elements,
                                DP_RMD_DATA *           p_data);

static DP_RMD_STATUS getBaseOfferMetadataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data);

static DP_RMD_STATUS getOfferDrmMetaDataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data);

static DP_RMD_STATUS getBaseClassificationMetadataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data);

static DP_RMD_STATUS getMaterialMetadataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data);

static DP_RMD_STATUS createMaterialContentIdentifier(
                              SYSTEMLOCATOR_Handle  content_id_hdl,
                              SYSTEMLOCATOR_Handle  content_instance_id_hdl,
                              SYSTEMSTRING_Handle   other_identifier_hdl,
                              DP_RMD_DATA *         p_data);

static DP_RMD_STATUS getMetadataListFromCMDC(
                              uint32_t                  cmdc_metadata_property,
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data);

static DP_RMD_STATUS get64BitMetaDataFromCMDC(
                              uint32_t                  cmdc_metadata_property,
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data);

static DP_RMD_STATUS retrieveGenreDataFromString(
                              SYSTEMSTRING_Handle *             genre_handle,
                              DP_RMD_CONTENT_GENRE_DETAILS *    p_genre_data);

static DP_RMD_STATUS getGenreMetaDataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data);

static DP_RMD_STATUS getExtendedDescMetaDataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data);

static DP_RMD_STATUS getMetaDataFromCMDC(
                              uint32_t                  cmdc_metadata_property,
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data);

static inline void convertCMDCBoolToRMDBool(
                          CMDC_API_Boolean_Type_t   cmdc_bool_val,
                          bool *                    p_mdm_bool_val);

static DP_RMD_STATUS createContentIdentifierFromLocator(
                              CU_CONTENT_TYPE       content_type,
                              void                  *content_data,
                              uint8_t               **content_idenifier);

static DP_RMD_STATUS createGenericSystemLocator(
                                uint8_t                 *string_property_value,
                                SYSTEMLOCATOR_Handle    *locator_handle
                               );

static DP_RMD_STATUS createContentLocatorFromContentIdentifier(
                              CU_GET_CONTENT_REF_TYPE  content_type,
                              uint8_t *                content_identifier,
                              SYSTEMLOCATOR_Handle *   content_handle);

static DP_RMD_STATUS createContentIdentifierForEventLocator(
                              RMD_CONTENT_DETAIL    content_detail,
                              SYSTEMLOCATOR_Handle  channel_handle,
                              uint32_t              event_id,
                              uint8_t               **content_idenifier);

static DP_RMD_STATUS createSystemStringForLinearLocalIdentifier(
                              uint8_t *                 content_identifier,
                              SYSTEMSTRING_Handle *     content_string_handle);

static DP_RMD_STATUS getOOBMetaDataFromCMDC(
                                  uint32_t                  cmdc_metadata_property,
                                  DP_RMD_Object_Handle *    p_object_handle,
                                  uint32_t                  start_index,
                                  uint32_t *                num_elements,
                                  DP_RMD_DATA *             p_data);

static DP_RMD_STATUS getCatalogueMetaDataFromCMDC(
                                  uint32_t                  cmdc_metadata_property,
                                  DP_RMD_Object_Handle *    p_object_handle,
                                  uint32_t                  start_index,
                                  uint32_t *                num_elements,
                                  DP_RMD_DATA *             p_data);

static DP_RMD_STATUS registerWithCMDC(void);

static DP_RMD_STATUS setRMDSystemLocatorFilterParam(
                                    CMDC_API_Request_Handle     request_handle,
                                    DP_RMD_FILTER_CONFIG_PARAMS *rmd_filter
                                   );

static DP_RMD_STATUS setRMDStringFilterParam(
                            CMDC_API_Request_Handle     request_handle,
                            CMDC_API_Filter_Params_t    cmdc_filter_param,
                            DP_RMD_FILTER_CONFIG_PARAMS *rmd_filter
                           );

static DP_RMD_STATUS setRMDFilterParameters(
                                USHORT                      num_of_filters,
                                DP_RMD_FILTER_CONFIG_PARAMS *filter_params,
                                CMDC_API_Request_Handle     cmdc_req_hndl,
                                DP_RMD_RETRIEVAL_TYPE       *rmd_retrieval_type
                               );

static DP_RMD_STATUS setRMDUint32FilterParam(
                                CMDC_API_Request_Handle     request_handle,
                                CMDC_API_Filter_Params_t    cmdc_filter_param,
                                DP_RMD_FILTER_CONFIG_PARAMS *rmd_filter
                               );

static DP_RMD_STATUS setRMDContentIdentifierFilterParam(
                                CMDC_API_Request_Handle          request_handle,
                                DP_RMD_FILTER_CONFIG_PARAMS      *rmd_filter,
                                DP_RMD_RETRIEVAL_TYPE            *rmd_retrieval_type
                                );

static DP_RMD_STATUS setLinearContentFilterParam(
                                CMDC_API_Request_Handle          request_handle,
                                DP_RMD_FILTER_CONFIG_PARAMS      *rmd_filter,
                                DP_RMD_RETRIEVAL_TYPE            *rmd_retrieval_type
                                );

static DP_RMD_STATUS setRMDLanguageFilterParam(
                                    CMDC_API_Request_Handle     request_handle,
                                    DP_RMD_FILTER_CONFIG_PARAMS *rmd_filter
                                    );

static void CMDCResponseCallback(
                    CMDC_API_Notify_Response_t *response);

static DP_RMD_STATUS GetStringFromSystemString(
                                        SYSTEMSTRING_Handle system_string_hndl,
                                        BOOLEAN             prefix_dvb_utf8,
                                        uint8_t             **string_buffer
                                       );

static DP_RMD_STATUS getMultiStringDataFromCMDC(
                                        CMDC_API_Object_Handle  object_handle,
                                        uint32_t                cmdc_property_id,
                                        uint32_t                start_index,
                                        uint32_t                num_of_elements,
                                        BOOLEAN                 prefix_dvb_utf8,
                                        uint8_t                 **string_buffer
                                       );

static DP_RMD_STATUS getClassificationIDFromCMDC(
                             CMDC_API_Object_Handle object_handle,
                             uint32_t               property_id,
                             UBYTE                  **string_ptr);

extern DP_RMD_STATUS RMD_MDA_CMDC_GetStringDataFromCMDC(
                                        CMDC_API_Object_Handle  object_handle,
                                        uint32_t                cmdc_property_id,
                                        BOOLEAN                 prefix_dvb_utf8,
                                        uint8_t                 **string_buffer
                                       );

extern DP_RMD_STATUS RMD_MDA_CMDC_GetStringDataFromCMDCToBuffer(
                                CMDC_API_Object_Handle  object_handle,
                                uint32_t                cmdc_property_id,
                                uint8_t                 *string_buffer,
                                uint32_t                buffer_size,
                                uint32_t                *actual_len
                               );


/******************************************************************************
 *  Function Name : mapRMDPropertiesToCMDC
 *****************************************************************************/
 /*!
 *  \brief            Mapping the RMD properties with CMDC
 *
 *  \param[out]       None
 *
 *  \return           None
 *
 *****************************************************************************/
static void mapRMDPropertiesToCMDC(void)
{
    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_SYNOPSIS]                      = CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_SHORT_SYNOPSIS]                = CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_LONG_SYNOPSIS]                 = CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_MARKETING_MSG]                 = CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_BROADCASTER]                   = CMDC_API_PROPERTY_CONTENT_S_BROADCASTER;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_SUBTITLE_LANG_LIST]            = CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_KEYWORDS_LIST]                 = CMDC_API_PROPERTY_CONTENT_S_KEYWORDS;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_AWARDS_LIST]                   = CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CRITICS_REVIEW_LIST]           = CMDC_API_PROPERTY_CONTENT_S_CRITICS_REVIEW;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_COPY_PROTECTION]               = CMDC_API_PROPERTY_CONTENT_I_COPY_PROTECTION;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_HDCP]                          = CMDC_API_PROPERTY_CONTENT_B_HDCP;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_MACROVISION]                   = CMDC_API_PROPERTY_CONTENT_B_MACRO_VISION;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_AUDIO_LANG_LIST]               = CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_DRM_FLAGS]                     = CMDC_API_PROPERTY_CONTENT_OBJECT_NDS_DRM_ATTRIBUTES;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_AUDIO_DECRIPTION]              = CMDC_API_PROPERTY_CONTENT_B_AUDIO_DESCRIPTION;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CREDIT_MEDIALIST]              = CMDC_API_PROPERTY_CREDIT_OBJECT_MEDIA;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_SCORE]                         = CMDC_API_PROPERTY_CONTENT_I_SCORE;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_LOCATOR]                       = CMDC_API_PROPERTY_CONTENT_S_LOCATOR;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CONTENT_ID_EXPIRY]             = CMDC_API_PROPERTY_CONTENT_SYSTIME_ID_EXPIRY_TIME;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_SERIES_ID_EXPIRY]              = CMDC_API_PROPERTY_CONTENT_SYSTIME_SERIES_ID_EXPIRY_TIME;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_MIXSOURCE]                     = CMDC_API_PROPERTY_CONTENT_B_MIX_SOURCE;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_MIXCONTENTID]                  = CMDC_API_PROPERTY_CONTENT_B_MIX_CONTENT_ID;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CREDITLIST]                    = CMDC_API_PROPERTY_CONTENT_OBJECT_CREDIT;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_MEDIA_INFO_LIST]               = CMDC_API_PROPERTY_CONTENT_OBJECT_MEDIA;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_COLLAPSING_LOCATOR]            = CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_GENRE_LIST]                    = CMDC_API_PROPERTY_CONTENT_S_GENRE;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_RELATED_MATERIAL_LIST]         = CMDC_API_PROPERTY_CONTENT_OBJECT_MATERIAL;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_ORDERNUM]                      = CMDC_API_PROPERTY_CONTENT_I_ORDER_NUM;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_SUBTITLE_HOH]                  = CMDC_API_PROPERTY_CONTENT_B_HOH_SUBTITLE;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CONTENT_USAGE]                 = CMDC_API_PROPERTY_CONTENT_I_USAGE_TYPE;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY]     = CMDC_API_PROPERTY_CONTENT_INSTANCE_DELIVERY_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_BASE_OFFER]                    = CMDC_API_PROPERTY_OFFER_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_OFFER_FECM]                    = CMDC_API_PROPERTY_OFFER_S_OFFER_PAYLOAD;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_BASE_CLASSIFICATION]           = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CLASSIFICATION_DESCRIPTION]    = CMDC_API_PROPERTY_CLASSIFICATION_S_DESCRIPTION;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CLASSIFICATION_SOFT_KEY_NAME]  = CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_OFFER_DRM_FLAGS]               = CMDC_API_PROPERTY_OFFER_OBJECT_NDS_DRM_ATTRIBUTES;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_OFFER_FECM_LENGTH]             = CMDC_API_PROPERTY_OFFER_I_OFFER_PAYLOAD_SIZE;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CONTENT_URI]                   = CMDC_API_PROPERTY_CONTENT_S_URI;

    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CLASSIFICATION_ID]             = CMDC_API_PROPERTY_CLASSIFICATION_SYSLOC_IDENTIFIER;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CLASSIFICATION_NUM_OF_CONTENTS] = CMDC_API_PROPERTY_CLASSIFICATION_I_NUMOFCONTENT;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CLASSIFICATION_LEAF_INFORMATION]  = CMDC_API_PROPERTY_CLASSIFICATION_B_LEAF;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CATALOGUE_ID]                  = CMDC_API_PROPERTY_CATALOGUE_ID_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CLASSIFICATION_ROOT_TYPE]      = CMDC_API_PROPERTY_CLASSIFICATION_S_ROOT_TYPE;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_EXTENDED_DESCRIPTION]          = CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_DESCRIPTION;

    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_OFFER_NAME]                    = CMDC_API_PROPERTY_OFFER_S_NAME;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_OFFER_PRIORITY]                = CMDC_API_PROPERTY_OFFER_I_PRIORITY;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CONTENT_CLASSIFICATION_KEYS]   = CMDC_API_PROPERTY_CONTENT_S_CLASSIFICATION_KEY;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_CLASSIFICATION_OBJECT]         = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_CLASSIFICATION;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_ONDEMAND_SERVER_OBJECT]        = CMDC_API_PROPERTY_ON_DEMAND_SERVER_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_ONDEMAND_OOB_CONFIG_SERVER]    = CMDC_API_PROPERTY_OOB_CONFIG_OBJECT_ON_DEMAND_SERVER;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_SERVICE_OBJECT]                = CMDC_API_PROPERTY_SERVICE_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_VOD_ASSET_PROVIDER_NAME]       = CMDC_API_PROPERTY_CONTENT_S_PROVIDER;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_OFFER_LASTBUY_DATETIME]        = CMDC_API_PROPERTY_OFFER_SYSTIME_LASTBUY_DATETIME;
    /* 4K IPMC added: To support retrieving offer payload/fecm for linear events */
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_OFFER_ID_LIST]                 = CMDC_API_PROPERTY_CONTENT_I_OFFER_IDS;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_LINEAR_OFFER]                  = CMDC_API_PROPERTY_LINEAR_OFFER_OBJECT;
    f_mdm_prop_mapped_cmdc_prop[DP_RMD_METADATA_LINEAR_OFFER_FECM]             = CMDC_API_PROPERTY_LINEAR_OFFER_S_OFFER_PAYLOAD;

    f_total_individual_prop = (uint32_t)DP_RMD_METADATA_LINEAR_OFFER_FECM;
    /* 4K IPMC added: To support retrieving offer payload/fecm for linear events */


   RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
}


/******************************************************************************
 *  Function Name : getCatalogueMetaDataFromCMDC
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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getCatalogueMetaDataFromCMDC(
                                  uint32_t                  cmdc_metadata_property,
                                  DP_RMD_Object_Handle *    p_object_handle,
                                  uint32_t                  start_index,
                                  uint32_t *                num_elements,
                                  DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS mdm_status = DP_RMD_STATUS_NOT_OK;
    uint32_t handle_cnt = 0U , max_handle_cnt = 0U, num_of_elements = 1U;
    uint32_t data_index = 0U, total_valid_handles = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;
    for(handle_cnt = 0U, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(DP_RMD_INVALID_HANDLE != p_object_handle[handle_cnt])
        {
            /* Need to reset the num_of_elements to default */
            num_of_elements = 1U;

            switch(cmdc_metadata_property)
            {
                case CMDC_API_PROPERTY_CATALOGUE_ID_OBJECT:
                {
                    mdm_status = RMD_MDA_CMDC_GetStringDataFromCMDC(p_object_handle[handle_cnt],
                                                       CMDC_API_PROPERTY_CATALOGUE_S_ID,
                                                       FALSE,
                                                       &(p_data[data_index].request_data_ptr.catalogue_id.catalogue_id)
                                                      );
                    if (DP_RMD_STATUS_OK == mdm_status)
                    {
                        total_valid_handles++;
                    }
                }
                break;

                default:
                {
                    RMD_LOG_ERROR(("Invalid Metadata Property 0x%X",cmdc_metadata_property));
                }
                break;
            }
        }
    }
    *num_elements = total_valid_handles;

    RMD_LOG_INFO2(("cmdc_metadata_property: %d *num_elements: %d mdm_status: 0x%08X",
        cmdc_metadata_property, *num_elements, mdm_status));

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : aggregateCMDCBaseContentProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Base content properties
 *
 *  \param[out]       mdm_metatdata_property  - MDM Base content metadata property
 *
 *  \return           None
 *
 *****************************************************************************/
static void aggregateCMDCBaseContentProp(
                uint32_t * cmdc_metatdata_property)
{
   uint16_t count = 0U;

   RMD_DECLARE_FUNCTION(__FUNCTION__);
   RMD_LOG_FN_ENTRY();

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

   RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
}

/******************************************************************************
 *  Function Name : aggregateCMDCContentDrmProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the CMDC Content DRM Properties
 *
 *  \param[out]       cmdc_drm_property  - MDM DRM metadata property
 *
 *  \return           None
 *
 *****************************************************************************/
static void aggregateCMDCContentDrmProp(
                uint32_t * cmdc_drm_property)
{
    RMD_DECLARE_FUNCTION(__FUNCTION__);
   RMD_LOG_FN_ENTRY();

   cmdc_drm_property[0] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_IPPV;
   cmdc_drm_property[1] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV;
   cmdc_drm_property[2] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION;
   cmdc_drm_property[3] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE;
   cmdc_drm_property[4] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE;
   cmdc_drm_property[5] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL;
   cmdc_drm_property[6] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_ISU;
   cmdc_drm_property[7] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_LAST_OFFER_ENDDATETIME;
   cmdc_drm_property[8] = CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION;

   RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
}


/******************************************************************************
 *  Function Name : aggregateCMDCOfferDrmProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the CMDC Offer DRM Properties
 *
 *  \param[out]       cmdc_offer_drm_property  - MDM DRM metadata property
 *
 *  \return           None
 *
 *****************************************************************************/
static void aggregateCMDCOfferDrmProp(
                uint32_t * cmdc_offer_drm_property)
{
    RMD_DECLARE_FUNCTION(__FUNCTION__);
   RMD_LOG_FN_ENTRY();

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

   RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
}


/******************************************************************************
 *  Function Name : aggregateCMDCMediaProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Media properties
 *
 *  \param[out]       cmdc_media_property  - CMDC Media propert list
 *
 *  \return           None
 *
 *****************************************************************************/
static void aggregateCMDCMediaProp(
                uint32_t * cmdc_media_property)
{
    RMD_DECLARE_FUNCTION(__FUNCTION__);
   RMD_LOG_FN_ENTRY();

   cmdc_media_property[0] = CMDC_API_PROPERTY_MEDIA_I_CLASSIFICATION_TYPE;
   cmdc_media_property[1] = CMDC_API_PROPERTY_MEDIA_S_URI;

   RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
}

/******************************************************************************
 *  Function Name : aggregateCMDCCreditProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the Credit properties
 *
 *  \param[out]       cmdc_credit_property  - CMDC Credit propert list
 *
 *  \return           None
 *
 *****************************************************************************/
static void aggregateCMDCCreditProp(
                uint32_t * cmdc_credit_property)
{
   uint16_t count = 0U;

   RMD_DECLARE_FUNCTION(__FUNCTION__);
   RMD_LOG_FN_ENTRY();

   cmdc_credit_property[count++] = CMDC_API_PROPERTY_CREDIT_I_CLASSIFICATION;
   cmdc_credit_property[count++] = CMDC_API_PROPERTY_CREDIT_S_PERSON_TITLE;
   cmdc_credit_property[count++] = CMDC_API_PROPERTY_CREDIT_S_PERSON_GIVEN_NAME;
   cmdc_credit_property[count++] = CMDC_API_PROPERTY_CREDIT_S_PERSON_FAMILY_NAME;
   cmdc_credit_property[count++] = CMDC_API_PROPERTY_CREDIT_S_ORGANISATION;

   RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
}


/******************************************************************************
 *  Function Name : aggregateCMDCParentalRatingProperties
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the parental rating properties
 *
 *  \param[out]       cmdc_parental_rating_property  - CMDC Parental Rating property list
 *
 *  \return           None
 *
 *****************************************************************************/
static void aggregateCMDCParentalRatingProperties(
                uint32_t * cmdc_parental_rating_property)
{
   uint16_t count = 0U;

   RMD_DECLARE_FUNCTION(__FUNCTION__);
   RMD_LOG_FN_ENTRY();

   cmdc_parental_rating_property[count++] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_SCHEME;
   cmdc_parental_rating_property[count++] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_RATING;
   cmdc_parental_rating_property[count++] = CMDC_API_PROPERTY_EXTENDED_PARENTAL_RATING_I_ADVISORIES;

   RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
}


/******************************************************************************
 *  Function Name : aggregateCMDCOfferProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the web key properties
 *
 *  \param[out]       cmdc_offer_property  - CMDC offer property list
 *
 *  \return           None
 *
 *****************************************************************************/
static void aggregateCMDCOfferProp(
                uint32_t * cmdc_offer_property)
{
   uint16_t count = 0U;

   RMD_DECLARE_FUNCTION(__FUNCTION__);
   RMD_LOG_FN_ENTRY();

   cmdc_offer_property[count++] = CMDC_API_PROPERTY_OFFER_I_ID;
   cmdc_offer_property[count++] = CMDC_API_PROPERTY_OFFER_SYSTIME_START_DATETIME;
   cmdc_offer_property[count++] = CMDC_API_PROPERTY_OFFER_SYSTIME_EXPIRY_DATETIME;
   cmdc_offer_property[count++] = CMDC_API_PROPERTY_OFFER_I_PLANNER_RETENTION_DAYS;
   cmdc_offer_property[count++] = CMDC_API_PROPERTY_OFFER_S_DESCRIPTION;

   RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
}

/******************************************************************************
 *  Function Name : aggregateCMDCBaseClassificationProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the classification properties
 *
 *  \param[out]       cmdc_classification_property  - CMDC classification property list
 *
 *  \return           None
 *
 *****************************************************************************/
static void aggregateCMDCBaseClassificationProp(
                uint32_t * cmdc_classification_property)
{
   uint16_t count = 0U;

   RMD_DECLARE_FUNCTION(__FUNCTION__);
   RMD_LOG_FN_ENTRY();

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
   RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
}

/******************************************************************************
 *  Function Name : aggregateCMDCMaterialProp
 *****************************************************************************/
 /*!
 *  \brief            Aggregating the material properties
 *
 *  \param[out]       cmdc_material_property  - CMDC material property list
 *
 *  \return           None
 *
 *****************************************************************************/
static void aggregateCMDCMaterialProp(
                uint32_t * cmdc_material_property)
{
   uint16_t count = 0U;

   RMD_DECLARE_FUNCTION(__FUNCTION__);
   RMD_LOG_FN_ENTRY();

   cmdc_material_property[count++] = CMDC_API_PROPERTY_MATERIAL_I_CLASSSIFICATION_TYPE;
   cmdc_material_property[count++] = CMDC_API_PROPERTY_MATERIAL_I_TYPE;
   cmdc_material_property[count++] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID;
   cmdc_material_property[count++] = CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID;
   cmdc_material_property[count++] = CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER;

   RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
}


static void CMDCResponseCallback(
                    CMDC_API_Notify_Response_t *response)
{
    STATUS                  status = NOT_OK;
    DP_RMD_STATUS           rmd_status = DP_RMD_STATUS_NOT_OK;
    AP_PL_METADATA_EVENT    md_event = {0};

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if(NULL != response)
    {
        rmd_status = ((CMDC_API_STATUS_OK == response->status) ?
                      DP_RMD_STATUS_OK :
                      DP_RMD_STATUS_NOT_OK
                     );

        RMD_LOG_INFO1(("CMDC Callback received for req_hndl = 0x%X, status = 0x%X",
                       response->user_tag, rmd_status));

        md_event.event = MDM_EV_REQUEST;
        md_event.data.pl_md_resp.user_tag = response->user_tag;
        md_event.data.pl_md_resp.retrieval_source = DP_RMD_RETRIEVAL_SOURCE_CMDC;
        md_event.data.pl_md_resp.request_handle = response->request_handle;
        md_event.data.pl_md_resp.response_handle = response->response_handle;
        md_event.data.pl_md_resp.total = response->total;
        md_event.data.pl_md_resp.status = rmd_status;
        md_event.data.pl_md_resp.error_response = NULL;

        status = APISendSelfEvent(AP_EV_MISC_RICH_METADATA_EVENT,
                                  &md_event,
                                  sizeof(AP_PL_METADATA_EVENT)
                                 );
        if(OK != status)
        {
            RMD_LOG_FATAL(("Failed to post AP_EV_MISC_RICH_METADATA_EVENT event, "
                           "status = %d", status));
        }
    }

    RMD_LOG_FN_EXIT(0);
    return;
}

/******************************************************************************
 *  Function Name : mapRMDMetadataPropToCMDCProp
 *****************************************************************************/
 /*!
 *  \brief            Mapping of MDM Metadata properties with CMDC Properties
 *
 *  \param[in]        num_of_metadata_prop    - number of metadata properties
 *  \param[in]        metadata_property_list  - DP_RMD_METADATA_PROPERTIES sets
 *                      as bits in array of DP_RMD_MAX_METADATA_ARRAY_INDEX
 *  \param[out]       cmdc_property_list  - CMDC metadata property
 *  \param[out]       num_of_metadata_properties  - Number of metadata properties
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS mapRMDMetadataPropToCMDCProp(
                              uint32_t  num_of_metadata_prop,
                              ULONG     *metadata_property_list,
                              uint32_t  *cmdc_property_list,
                              uint32_t  *num_of_metadata_properties)
{
    DP_RMD_STATUS               rmd_status = DP_RMD_STATUS_OK;
    DP_RMD_METADATA_PROPERTIES  rmd_property = DP_RMD_METADATA_UNDEF;
    uint32_t                    cmdc_property_count = 0U,
                                rmd_property_count = 0U,
                                property_index = 0U,
                                arr_index = 0U,
                                property_bits = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    for (arr_index = 0;
         (arr_index < DP_RMD_MAX_METADATA_ARRAY_INDEX) && (rmd_property_count < num_of_metadata_prop);
         arr_index++)
    {
        property_bits = metadata_property_list[arr_index];
        property_index = 0U;

        while ((property_bits > 0) && (property_index < DP_RMD_BITS_IN_UINT))
        {
            /* Check for RMD porperty bit set */
            if (property_bits & (1 << property_index))
            {
                /* Assign the RMD property to the property array */
                rmd_property = (DP_RMD_METADATA_PROPERTIES)\
                    ((uint32_t)((int32_t)arr_index * DP_RMD_BITS_IN_UINT) + property_index);
                rmd_property_count ++;

                /* Map RMD property to CMDC properties */
                switch(rmd_property)
                {
                    case DP_RMD_METADATA_BASE_CONTENT_DATA:
                    {
                        aggregateCMDCBaseContentProp(cmdc_property_list);
                        cmdc_property_count += RMD_MDA_CMDC_MAX_BASE_CONTENT_METADATA_PROPERTIES;
                    }
                    break;

                    case DP_RMD_METADATA_CONTENT_USAGE:
                    case DP_RMD_METADATA_SYNOPSIS:
                    case DP_RMD_METADATA_SHORT_SYNOPSIS:
                    case DP_RMD_METADATA_LONG_SYNOPSIS:
                    case DP_RMD_METADATA_MARKETING_MSG:
                    case DP_RMD_METADATA_BROADCASTER:
                    case DP_RMD_METADATA_SUBTITLE_LANG_LIST:
                    case DP_RMD_METADATA_KEYWORDS_LIST:
                    case DP_RMD_METADATA_AWARDS_LIST:
                    case DP_RMD_METADATA_CRITICS_REVIEW_LIST:
                    case DP_RMD_METADATA_COPY_PROTECTION:
                    case DP_RMD_METADATA_HDCP:
                    case DP_RMD_METADATA_MACROVISION:
                    case DP_RMD_METADATA_AUDIO_LANG_LIST:
                    case DP_RMD_METADATA_DRM_FLAGS:
                    case DP_RMD_METADATA_AUDIO_DECRIPTION:
                    case DP_RMD_METADATA_CREDIT_MEDIALIST:
                    case DP_RMD_METADATA_SCORE:
                    case DP_RMD_METADATA_LOCATOR:
                    case DP_RMD_METADATA_CONTENT_ID_EXPIRY:
                    case DP_RMD_METADATA_MIXSOURCE:
                    case DP_RMD_METADATA_MIXCONTENTID:
                    case DP_RMD_METADATA_CREDITLIST:
                    case DP_RMD_METADATA_MEDIA_INFO_LIST:
                    case DP_RMD_METADATA_COLLAPSING_LOCATOR:
                    case DP_RMD_METADATA_GENRE_LIST:
                    case DP_RMD_METADATA_RELATED_MATERIAL_LIST:
                    case DP_RMD_METADATA_SUBTITLE_HOH:
                    case DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY:
                    case DP_RMD_METADATA_BASE_OFFER:
                    case DP_RMD_METADATA_OFFER_FECM:
                    case DP_RMD_METADATA_BASE_CLASSIFICATION:
                    case DP_RMD_METADATA_CLASSIFICATION_DESCRIPTION:
                    case DP_RMD_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
                    case DP_RMD_METADATA_SERIES_ID_EXPIRY:
                    case DP_RMD_METADATA_ORDERNUM:
                    case DP_RMD_METADATA_OFFER_DRM_FLAGS:
                    case DP_RMD_METADATA_CONTENT_URI:
                    case DP_RMD_METADATA_CLASSIFICATION_ID:
                    case DP_RMD_METADATA_CLASSIFICATION_NUM_OF_CONTENTS:
                    case DP_RMD_METADATA_CLASSIFICATION_LEAF_INFORMATION:
                    case DP_RMD_METADATA_CATALOGUE_ID:
                    case DP_RMD_METADATA_CLASSIFICATION_ROOT_TYPE:
                    case DP_RMD_METADATA_EXTENDED_DESCRIPTION:
                    case DP_RMD_METADATA_OFFER_NAME:
                    case DP_RMD_METADATA_OFFER_PRIORITY:
                    case DP_RMD_METADATA_CONTENT_CLASSIFICATION_KEYS:
                    case DP_RMD_METADATA_CLASSIFICATION_OBJECT:
                    case DP_RMD_METADATA_ONDEMAND_OOB_CONFIG_SERVER:
                    case DP_RMD_METADATA_ONDEMAND_SERVER_OBJECT:
                    case DP_RMD_METADATA_SERVICE_OBJECT:
                    case DP_RMD_METADATA_VOD_ASSET_PROVIDER_NAME:
                    case DP_RMD_METADATA_OFFER_LASTBUY_DATETIME:
/* 4K IPMC added: To support retrieving offer payload/fecm for linear events */
                    case DP_RMD_METADATA_OFFER_ID_LIST:
                    case DP_RMD_METADATA_LINEAR_OFFER_FECM:
/* 4K IPMC added: To support retrieving offer payload/fecm for linear events */
                    {
                        cmdc_property_list[cmdc_property_count] =
                                f_mdm_prop_mapped_cmdc_prop[rmd_property];
                        cmdc_property_count++;

                        /* Create the property set for both Content and Classification Matertal List
                         * During Retrieval,depending on the retrieval_type, retrieve
                         * the appropriate data
                         */
                        if(DP_RMD_METADATA_RELATED_MATERIAL_LIST == rmd_property)
                        {
                            cmdc_property_list[cmdc_property_count] = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_RELATED_MATERIAL;
                            cmdc_property_count++;
                        }

                        /* Create the property set for Content, Classification and Offer Media List
                         * During Retrieval,depending on the retrieval_type, retrieve
                         * the appropriate data
                         */
                        if(DP_RMD_METADATA_MEDIA_INFO_LIST == rmd_property)
                        {
                            cmdc_property_list[cmdc_property_count] = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_MEDIA;
                            cmdc_property_count++;
                            cmdc_property_list[cmdc_property_count] = CMDC_API_PROPERTY_OFFER_OBJECT_MEDIA;
                            cmdc_property_count++;
                        }
                    }
                    break;

                    default:
                    {
                        RMD_LOG_ERROR(("Property not handled 0x%X", rmd_property));
                    }
                    break;
                }
                if (rmd_property_count == num_of_metadata_prop)
                {
                    break;
                }
            }
            /* Reset the property bit */
            property_bits &= ~(1 << property_index);

            property_index++;
        }
    }
    *num_of_metadata_properties = cmdc_property_count;

    RMD_LOG_INFO1(("Number of metadata properties 0x%X", *num_of_metadata_properties));

    RMD_LOG_FN_EXIT(rmd_status);

    return (rmd_status);
}


/******************************************************************************
 *  Function Name : createMetadataSetForCMDC
 *****************************************************************************/
 /*!
 *  \brief            This function creates a set of metadata properties to be
 *                    registered with  CMDC.
 *                    If any new property is added which is not a part of
 *                    DP_RMD_METADATA_PROPERTIES, the dataset can be created by
 *                    querying CMDC the property id
 *                    The function returns the Metadata handle, which is the handle
 *                    to the data set created.
 *
 *  \param[in]        num_of_items                 -  Number Of Items in the Metadata List
 *  \param[in]        p_metadata_list              -  List Of Defined Properties
 *  \param[out]       p_metadata_handle            -  Handle To the Metadata Set Created
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS createMetadataSetForCMDC(
                            uint32_t                    num_of_items,
                            ULONG                       *p_metadata_list,
                            DP_RMD_MetadataSet_Handle   *p_metadata_handle)
{
    DP_RMD_STATUS   mdm_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS   system_status = CMDC_API_STATUS_FAILED;
    uint32_t        cmdc_prop_list[RMD_MDA_CMDC_MAX_METADATA_PROPERTIES] = {0};
    uint32_t        num_of_metadata_properties = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if(num_of_items > 0)
    {
        mdm_status = mapRMDMetadataPropToCMDCProp(
                                                   num_of_items,
                                                   p_metadata_list,
                                                   cmdc_prop_list,
                                                   &num_of_metadata_properties);

        RMD_LOG_INFO1(("mdm_status 0x%X num_of_items 0x%X",
                        mdm_status,num_of_items));

        if(DP_RMD_STATUS_OK == mdm_status)
        {
            /* If only metadata properties are provided */
            system_status  = CMDC_API_Create_PropertyCollection(
                                                       f_cmdc_client_handle,
                                                       num_of_metadata_properties,
                                                       cmdc_prop_list,
                                                       (CMDC_API_PropertyCollection_Handle *)p_metadata_handle);
            if(CMDC_API_STATUS_OK != system_status)
            {
                mdm_status = DP_RMD_STATUS_NOT_OK;
                RMD_LOG_ERROR(("Metadata set creation failed"));
            }
            else
            {
                RMD_LOG_INFO1(("Metadata handle for metadata set 0x%X",*p_metadata_handle));
            }
        }
        else
        {
            RMD_LOG_ERROR(("Metadata set creation failed"));
        }
    }
    else
    {
        RMD_LOG_ERROR(("INVALID num_of_items passed"));
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/*lint -e826 */
/* To resolve PC Lint warning: Suspicious pointer-to-pointer conversion
(area too small) */
/******************************************************************************
 *  Function Name : getBaseContentDataFromCMDC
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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getBaseContentDataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS           mdm_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS           int_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS           mdm_valid_handle_status = DP_RMD_STATUS_OK;
    SYSTEM_STATUS           system_status = CMDC_API_STATUS_FAILED;
    SYSTEMLOCATOR_Handle    content_id_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMLOCATOR_Handle    channel_handle = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMLOCATOR_Handle    parent_grp_handle = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMLOCATOR_Handle    content_instance_id_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    RMD_CONTENT_DETAIL      content_detail;
    CU_CONTENT_TYPE         content_source_type = CU_CONTENT_TYPE_INVALID;
    CMDC_API_Boolean_Type_t bool_var = CMDC_API_BOOLEAN_UNDEF;
    uint16_t                base_content_count = 0U;
    uint32_t                cmdc_base_content_prop[RMD_MDA_CMDC_MAX_BASE_CONTENT_METADATA_PROPERTIES],
                            handle_cnt = 0U,
                            max_handle_cnt = 0U,
                            total_valid_handles = 0U,
                            num_of_elements = 1U,
                            data_index = 0U,
                            actual_len = 0U,
                            group_type = CMDC_API_PB_CONTENT_GROUP_TYPE_UNDEF; /*0u*/

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    aggregateCMDCBaseContentProp(cmdc_base_content_prop);

    for(handle_cnt = start_index,data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(DP_RMD_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = DP_RMD_STATUS_NOT_OK;
        }

        RMD_LOG_INFO1(("Object Handle 0x%X", p_object_handle[handle_cnt]));

        if(mdm_valid_handle_status == DP_RMD_STATUS_OK)
        {
            for(base_content_count = 0; base_content_count < RMD_MDA_CMDC_MAX_BASE_CONTENT_METADATA_PROPERTIES; base_content_count++)
            {
                /* Need to reset the num_of_elements to default */
                num_of_elements = 1U;

                RMD_LOG_INFO1(("base_content_count %u", base_content_count));

                switch(cmdc_base_content_prop[base_content_count])
                {
                    case CMDC_API_PROPERTY_CONTENT_SYSLOC_IDENTIFIER:
                    {
                        system_status = CMDC_API_Create_PropertyLocator(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_base_content_prop[base_content_count],
                                                                   0,
                                                                   &num_of_elements,
                                                                   (SYSTEMLOCATOR_Handle*)&content_id_hdl);
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_SYSLOC_INSTANCE_IDENTIFIER:
                    {
                        system_status = CMDC_API_Create_PropertyLocator(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_base_content_prop[base_content_count],
                                                                   0,
                                                                   &num_of_elements,
                                                                   (SYSTEMLOCATOR_Handle*)&content_instance_id_hdl);
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_S_PRODUCTION_LOCATION:
                    {
                        int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                              p_object_handle[handle_cnt],
                                              cmdc_base_content_prop[base_content_count],
                                              TRUE,
                                              &p_data[data_index].request_data_ptr.base_content_data.production_location);
                        if (DP_RMD_STATUS_OK != int_status)
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_S_TITLE:
                    {
                        int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                              p_object_handle[handle_cnt],
                                              cmdc_base_content_prop[base_content_count],
                                              TRUE,
                                              &p_data[data_index].request_data_ptr.base_content_data.title);
                        if (DP_RMD_STATUS_OK != int_status)
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_S_EPISODE_TITLE:
                    {
                        int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                              p_object_handle[handle_cnt],
                                              cmdc_base_content_prop[base_content_count],
                                              TRUE,
                                              &p_data[data_index].request_data_ptr.base_content_data.episode_title);
                        if (DP_RMD_STATUS_OK != int_status)
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_SYSLOC_CHANNEL:
                    {
                        system_status = CMDC_API_Create_PropertyLocator(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_base_content_prop[base_content_count],
                                                                   0,
                                                                   &num_of_elements,
                                                                   &channel_handle);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            /* Create the System Locator for Channel ID */
                            mdm_status = RMD_MDA_CreateContentIdentifierForChannel(
                                                        CU_CONTENT_SOURCE_CMDC,
                                                        channel_handle,
                                                        &p_data[data_index].request_data_ptr.base_content_data.channel_identifier);
                            if (DP_RMD_STATUS_NOT_OK == mdm_status)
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
                                               0,
                                               &num_of_elements,
                                               &parent_grp_handle);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            /* For Parent_Group ID, content ID should be the Parent Group ID */
                            content_detail.content_id           = parent_grp_handle;
                            content_detail.content_instance_id  = parent_grp_handle;
                            content_detail.other_identifier     = NULL;

                            mdm_status = createContentIdentifierFromLocator(
                                                        CU_CONTENT_TYPE_GROUP,
                                                        (RMD_CONTENT_DETAIL*)&content_detail,
                                                        &p_data[data_index].request_data_ptr.base_content_data.parent_group_identifier);
                            if(DP_RMD_STATUS_OK != mdm_status)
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
                                                0,
                                                &num_of_elements,
                                                (uint32_t*)(&p_data[data_index].request_data_ptr.base_content_data.content_type));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_SOURCE:
                    {
                        system_status = CMDC_API_Get_PropertyInt(
                                                p_object_handle[handle_cnt],
                                                cmdc_base_content_prop[base_content_count],
                                                0,
                                                &num_of_elements,
                                                (uint32_t*)(&p_data[data_index].request_data_ptr.base_content_data.content_source));
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            /* CQ:01462341 */
                            /* Based on the source Type, create the identifier from the locator */
                            RMD_LOG_INFO1(("Content Source %u",
                                p_data[data_index].request_data_ptr.base_content_data.content_source));

                            if((SYSTEMLOCATOR_NULL_HANDLE != content_id_hdl) &&
                                (SYSTEMLOCATOR_NULL_HANDLE != content_instance_id_hdl))
                            {
                                RMD_LOG_INFO1(("content_id_hdl: 0x%X content_instance_id_hdl: 0x%X",
                                        content_id_hdl, content_instance_id_hdl));

                                content_detail.content_id           = content_id_hdl;
                                content_detail.content_instance_id  = content_instance_id_hdl;
                                content_detail.other_identifier     = NULL;

                                /*
                                 * Based on the Content Source Type provided by CMDC, set Content Utility Source Type
                                 */
                                if(DP_RMD_CONTENT_SOURCE_TYPE_VOD == p_data[data_index].request_data_ptr.base_content_data.content_source)
                                {
                                    content_source_type = CU_CONTENT_TYPE_VOD;
                                }
                                else if (DP_RMD_CONTENT_SOURCE_TYPE_GROUP == p_data[data_index].request_data_ptr.base_content_data.content_source)
                                {
                                    content_source_type = CU_CONTENT_TYPE_GROUP;
                                }

                                /* Create Content Identifier */
                                if(CU_CONTENT_TYPE_INVALID != content_source_type)
                                {
                                    mdm_status = createContentIdentifierFromLocator(
                                                            content_source_type,
                                                            (RMD_CONTENT_DETAIL*)&content_detail,
                                                            &p_data[data_index].request_data_ptr.base_content_data.content_identifier);
                                    if(DP_RMD_STATUS_OK != mdm_status)
                                    {
                                        system_status = CMDC_API_STATUS_FAILED;
                                    }
                                }
                                else
                                {
                                    RMD_LOG_ERROR(("Invalid Content Source Type: 0x%X", content_source_type));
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
                                                                0,
                                                                &num_of_elements,
                                                                (uint32_t*)&group_type);

                        /* Maping of CMDC group Type to MDM*/
                        switch(group_type)
                        {
                            case CMDC_API_PB_CONTENT_GROUP_TYPE_SHOW:
                                p_data[data_index].request_data_ptr.base_content_data.group_type = DP_RMD_CONTENT_GROUP_SHOW;
                            break;

                            case CMDC_API_PB_CONTENT_GROUP_TYPE_SERIES:
                                p_data[data_index].request_data_ptr.base_content_data.group_type = DP_RMD_CONTENT_GROUP_SERIES;
                            break;

                            case CMDC_API_PB_CONTENT_GROUP_TYPE_PRESENTATION:
                                p_data[data_index].request_data_ptr.base_content_data.group_type = DP_RMD_CONTENT_GROUP_PRESENTATION;
                            break;

                            case CMDC_API_PB_CONTENT_GROUP_TYPE_PUSH:
                                p_data[data_index].request_data_ptr.base_content_data.group_type = DP_RMD_CONTENT_GROUP_PUSH;
                            break;

                            default:
                                p_data[data_index].request_data_ptr.base_content_data.group_type = DP_RMD_CONTENT_GROUP_TYPE_UNDEF;
                            break;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_AUDIO_TYPE:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                0,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.base_content_data.audio_type));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_ASPECT_RATIO:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                0,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.base_content_data.aspect_ratio));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_VIDEO_FORMAT:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                0,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.base_content_data.video_format));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_DVB_EVENT_ID:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_base_content_prop[base_content_count],
                                                               0,
                                                               &num_of_elements,
                                                               (uint32_t*)(&p_data[data_index].request_data_ptr.base_content_data.event_id));
                       if((CMDC_API_STATUS_OK == system_status) &&
                          (DP_RMD_CONTENT_SOURCE_TYPE_LTV ==
                            p_data[data_index].request_data_ptr.base_content_data.content_source))
                       {
                            if(((SYSTEMLOCATOR_NULL_HANDLE != content_id_hdl) ||
                               (SYSTEMLOCATOR_NULL_HANDLE != content_instance_id_hdl)) ||
                                (SYSTEMLOCATOR_NULL_HANDLE != channel_handle))
                            {
                                content_detail.content_id = content_id_hdl;
                                content_detail.content_instance_id = content_instance_id_hdl;

                                mdm_status = createContentIdentifierForEventLocator(
                                                        content_detail,
                                                        channel_handle,
                                                        p_data[data_index].request_data_ptr.base_content_data.event_id,
                                                        &p_data[data_index].request_data_ptr.base_content_data.content_identifier);
                            }
                       }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING:
                    {
                        mdm_status = getParentalRatingInfo(
                                                                &p_object_handle[handle_cnt],
                                                                &p_data[data_index].request_data_ptr.base_content_data.parental_rating_info,
                                                                CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_PARENTAL_RATING);
                        if(DP_RMD_STATUS_OK == mdm_status)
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
                                                                  0,
                                                                  &num_of_elements,
                                                                  (uint32_t*)(&p_data[data_index].request_data_ptr.base_content_data.duration));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_SEASON_NUMBER:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.base_content_data.season_number));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_EPISODE_NUMBER:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                start_index,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.base_content_data.episode_number));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_NO_OF_MEMBERS:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                0,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.base_content_data.num_of_members));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_SYSTIME_BROADCAST_DATETIME:
                    {
                       system_status = CMDC_API_Create_PropertyTime(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_base_content_prop[base_content_count],
                                                                  0,
                                                                  &num_of_elements,
                                                                  (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.base_content_data.broadcast_date_time));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_SYSTIME_END_AVAILABILITY:
                    {
                       system_status = CMDC_API_Create_PropertyTime(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_base_content_prop[base_content_count],
                                                                  0,
                                                                  &num_of_elements,
                                                                  (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.base_content_data.end_availability));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_PRODUCTION_YEAR:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                0,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.base_content_data.production_year));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_SERIES_ID:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                0,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.base_content_data.series_id));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_I_STAR_RATING:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_base_content_prop[base_content_count],
                                                                0,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.base_content_data.star_rating));
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_S_USER_NIBBLES:
                    {
                        int_status = RMD_MDA_CMDC_GetStringDataFromCMDCToBuffer(
                                        p_object_handle[handle_cnt],
                                        cmdc_base_content_prop[base_content_count],
                                        p_data[data_index].request_data_ptr.base_content_data.user_nibbles,
                                        DP_RMD_USER_NIBBLE,
                                        &actual_len);
                        if (DP_RMD_STATUS_OK != int_status)
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_B_CATCH_UP:
                    {
                       system_status = CMDC_API_Get_PropertyBool(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_base_content_prop[base_content_count],
                                                               0,
                                                               &num_of_elements,
                                                               &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.base_content_data.is_catchup));
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_B_ADULT:
                    {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_base_content_prop[base_content_count],
                                                               0,
                                                               &num_of_elements,
                                                               &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.base_content_data.is_adult_content));
                        }
                    }
                    break;

                    default:
                    {
                        RMD_LOG_ERROR(("Invalid Base Content Data 0x%X", cmdc_base_content_prop[base_content_count]));
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                    break;
                }

                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(DP_RMD_STATUS_OK != mdm_status)
                    {
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = DP_RMD_STATUS_OK;
                }
            }

            if(DP_RMD_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.base_content_data.self_handle =
                                                p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.base_content_data.self_handle =
                                          DP_RMD_INVALID_HANDLE;
            }
        }
    }

    if(SYSTEMLOCATOR_NULL_HANDLE != content_id_hdl)
    {
        if(SYSTEMLOCATOR_Delete(content_id_hdl) != SYSTEMLOCATOR_STATUS_OK)
        {
            RMD_LOG_ERROR(("SYSTEMLOCATOR_Delete failed for content id"));
        }
    }

    if(SYSTEMLOCATOR_NULL_HANDLE != channel_handle)
    {
        if(SYSTEMLOCATOR_Delete(channel_handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            RMD_LOG_ERROR(("SYSTEMLOCATOR_Delete failed for channel id"));
        }
    }

    if(SYSTEMLOCATOR_NULL_HANDLE != parent_grp_handle)
    {
        if(SYSTEMLOCATOR_Delete(parent_grp_handle) != SYSTEMLOCATOR_STATUS_OK)
        {
            RMD_LOG_ERROR(("SYSTEMLOCATOR_Delete failed for parent_grp_handle"));
        }
    }

    if(SYSTEMLOCATOR_NULL_HANDLE != content_instance_id_hdl)
    {
        if(SYSTEMLOCATOR_Delete(content_instance_id_hdl) != SYSTEMLOCATOR_STATUS_OK)
        {
            RMD_LOG_ERROR(("SYSTEMLOCATOR_Delete failed for content id"));
        }
    }

    *num_elements = total_valid_handles;
    RMD_LOG_FN_EXIT(mdm_status);

    return (mdm_status);
}


/******************************************************************************
 *  Function Name : getParentalRatingInfo
 *****************************************************************************/
 /*!
 *  \brief            Retrieving the Parental Rating Data for the content ,
 *
 *  \param[in]       p_object_handle        -  Object Handle
 *  \param[out]      parental_rating_data   -  Parental Rating Data
 *  \param[out]      parental_rating_property - CMDC Ptoperty
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getParentalRatingInfo(
                            DP_RMD_Object_Handle  *         p_object_handle,
                            DP_RMD_PARENTAL_RATING_INFO *   parental_rating_data,
                            uint32_t                        parental_rating_prop)
{
    DP_RMD_STATUS   mdm_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS system_status= CMDC_API_STATUS_FAILED;
    DP_RMD_Object_Handle metadata_sub_handle;
    uint32_t parental_rating_property[RMD_MDA_CMDC_MAX_PARENTAL_RATING_PROPERTIES] = {0};
    uint32_t num_parental_objects = 0U;
    uint32_t parental_rating_count = 0U;
    uint32_t start_index = 0, num_of_elements = 1;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    system_status = CMDC_API_Get_PropertyCount(
                                        *p_object_handle,
                                        parental_rating_prop,
                                        &num_parental_objects);
    if(CMDC_API_STATUS_OK != system_status)
    {
       mdm_status = DP_RMD_STATUS_NOT_OK;
       RMD_LOG_ERROR(("Retrieving Number of  parental property objects Failed"));
    }
    else if(num_parental_objects > 0)
    {
        RMD_LOG_INFO1(("Number of Parental Objects 0x%X",num_parental_objects));

        system_status = CMDC_API_Get_PropertyObject(
                                                    *p_object_handle,
                                                    parental_rating_prop,
                                                    start_index,
                                                    &num_of_elements,
                                                    (CMDC_API_Object_Handle *)&metadata_sub_handle);
        if(CMDC_API_STATUS_OK != system_status)
        {
            mdm_status = DP_RMD_STATUS_NOT_OK;
            RMD_LOG_ERROR(("Retrieving Subhandle for the parental object Failed"));
        }
        else
        {
            RMD_LOG_INFO1(("Metadata Handle for Parental Info 0x%X",metadata_sub_handle));

            aggregateCMDCParentalRatingProperties(parental_rating_property);

            for(parental_rating_count = 0; parental_rating_count < RMD_MDA_CMDC_MAX_PARENTAL_RATING_PROPERTIES; parental_rating_count++)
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
                        RMD_LOG_ERROR(("Invalid Parental Rating Data 0x%X", parental_rating_property[parental_rating_count]));
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                    break;
                }

                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(DP_RMD_STATUS_OK != mdm_status)
                    {
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = DP_RMD_STATUS_OK;
                }
            }
        }
    }
    else
    {
        RMD_LOG_INFO1(("num_parental_objects count is ZERO"));
        mdm_status = DP_RMD_STATUS_OK;
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : getContentDrmMetaDataFromCMDC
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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getContentDrmMetaDataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS           mdm_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS           int_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS           mdm_valid_handle_status = DP_RMD_STATUS_OK;
    SYSTEM_STATUS           system_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Boolean_Type_t bool_var = CMDC_API_BOOLEAN_UNDEF;
    uint16_t                drm_count = 0U;
    uint32_t                cmdc_drm_prop[RMD_MDA_CMDC_MAX_CONTENT_DRM_METADATA_PROPERTIES],
                            handle_cnt = 0U,
                            max_handle_cnt = 0U,
                            total_valid_handles = 0U,
                            num_of_elements = 1U,
                            data_index = 0U,
                            actual_len = 0;
    UBYTE   *temp_currency_symbol = NULL;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    aggregateCMDCContentDrmProp(cmdc_drm_prop);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(DP_RMD_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = DP_RMD_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == DP_RMD_STATUS_OK)
        {
            for(drm_count = 0; drm_count < RMD_MDA_CMDC_MAX_CONTENT_DRM_METADATA_PROPERTIES; drm_count++)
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
                                                                  0,
                                                                  &num_of_elements,
                                                                  &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.content_drm_flags.is_ippv));
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_OPPV:
                    {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_drm_prop[drm_count],
                                                                  0,
                                                                  &num_of_elements,
                                                                  &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.content_drm_flags.is_oppv));
                        }
                    }
                    break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION:
                   {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                 p_object_handle[handle_cnt],
                                                                 cmdc_drm_prop[drm_count],
                                                                 0,
                                                                 &num_of_elements,
                                                                 &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.content_drm_flags.is_subscription));
                        }
                   }
                   break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_DRM_FREE:
                   {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                                 p_object_handle[handle_cnt],
                                                                 cmdc_drm_prop[drm_count],
                                                                 0,
                                                                 &num_of_elements,
                                                                 &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.content_drm_flags.is_drmFree));
                        }
                   }
                   break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_I64_PRICE:
                   {
                        system_status = CMDC_API_Get_PropertyInt64(
                                                                  p_object_handle[handle_cnt],
                                                                  cmdc_drm_prop[drm_count],
                                                                  0,
                                                                  &num_of_elements,
                                                                  (xuint64_t*)(&p_data[data_index].request_data_ptr.content_drm_flags.price));
                   }
                   break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL:
                   {
                       int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(p_object_handle[handle_cnt], cmdc_drm_prop[drm_count], TRUE, &temp_currency_symbol);
                       if (temp_currency_symbol != NULL)
                       {
                            memcpy(p_data[data_index].request_data_ptr.content_drm_flags.currency_symbol,  temp_currency_symbol, DP_RMD_CURRENCY_SYMBOL_SIZE);
                            p_data[data_index].request_data_ptr.content_drm_flags.currency_symbol[DP_RMD_CURRENCY_SYMBOL_SIZE]='\0';
                            DP_Free(temp_currency_symbol);
                        }
                        if (DP_RMD_STATUS_OK != int_status)
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                   }
                   break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_B_ISU:
                   {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_drm_prop[drm_count],
                                                               0,
                                                               &num_of_elements,
                                                               &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.content_drm_flags.isISU));
                        }
                   }
                   break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_LAST_OFFER_ENDDATETIME:
                   {
                        system_status = CMDC_API_Create_PropertyTime(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_drm_prop[drm_count],
                                                               0,
                                                               &num_of_elements,
                                                               (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.content_drm_flags.last_offer_enddatetime));
                   }
                   break;

                   case CMDC_API_PROPERTY_CONTENT_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION:
                    {
                        system_status = CMDC_API_Create_PropertyTime(
                                                               p_object_handle[handle_cnt],
                                                               cmdc_drm_prop[drm_count],
                                                               0,
                                                               &num_of_elements,
                                                               (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.content_drm_flags.rental_duration));
                   }
                   break;

                   default:
                   {
                        RMD_LOG_ERROR(("Invalid DRM Data 0x%X", cmdc_drm_prop[drm_count]));
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                   }
                   break;
                }

                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(DP_RMD_STATUS_OK != mdm_status)
                    {
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = DP_RMD_STATUS_OK;
                }
            }

            if(DP_RMD_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.content_drm_flags.self_handle =
                                              p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.content_drm_flags.self_handle =
                                              DP_RMD_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : getMediaDataFromCMDC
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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getMediaDataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data)
{
   DP_RMD_STATUS        mdm_status = DP_RMD_STATUS_NOT_OK;
   DP_RMD_STATUS        int_status = DP_RMD_STATUS_NOT_OK;
   DP_RMD_STATUS        mdm_valid_handle_status = DP_RMD_STATUS_OK;
   SYSTEM_STATUS        system_status = CMDC_API_STATUS_FAILED;
   uint16_t             base_media_count = 0U;
   uint32_t             cmdc_media_property[RMD_MDA_CMDC_MAX_MEDIA_METADATA_PROPERTIES],
                        handle_cnt = 0U,
                        max_handle_cnt = 0U,
                        total_valid_handles = 0U,
                        num_of_elements = 1U,
                        data_index = 0U;

   RMD_DECLARE_FUNCTION(__FUNCTION__);
   RMD_LOG_FN_ENTRY();

   max_handle_cnt = *num_elements;

   aggregateCMDCMediaProp(cmdc_media_property);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(DP_RMD_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = DP_RMD_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == DP_RMD_STATUS_OK)
        {
            for(base_media_count = 0; base_media_count < RMD_MDA_CMDC_MAX_MEDIA_METADATA_PROPERTIES; base_media_count++)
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
                                                                   0,
                                                                   &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.media.media_type));
                    }
                    break;

                    case CMDC_API_PROPERTY_MEDIA_S_URI:
                    {
                        int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                               p_object_handle[handle_cnt],
                                               cmdc_media_property[base_media_count],
                                               FALSE,
                                               &p_data[data_index].request_data_ptr.media.uri);
                        if (DP_RMD_STATUS_OK != int_status)
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                    }
                    break;

                    default:
                    {
                        RMD_LOG_ERROR(("Invalid Media Data 0x%X", cmdc_media_property[base_media_count]));
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                    break;
                }

                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(DP_RMD_STATUS_OK != mdm_status)
                    {
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = DP_RMD_STATUS_OK;
                }
            }

            if(DP_RMD_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.media.self_handle =
                                              p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.media.self_handle =
                                                          DP_RMD_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : getCreditMetadataFromCMDC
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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getCreditMetadataFromCMDC(
                                DP_RMD_Object_Handle *  p_object_handle,
                                uint32_t                start_index,
                                uint32_t *              num_elements,
                                DP_RMD_DATA *           p_data)
{
    DP_RMD_STATUS       mdm_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS       int_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS       mdm_valid_handle_status = DP_RMD_STATUS_OK;
    SYSTEM_STATUS       system_status = CMDC_API_STATUS_FAILED;
    uint16_t            credit_count = 0U;
    uint32_t            cmdc_credit_property[RMD_MDA_CMDC_MAX_CREDIT_METADATA_PROPERTIES],
                        handle_cnt = 0U,
                        max_handle_cnt = 0U,
                        total_valid_handles = 0U,
                        num_of_elements = 1U,
                        data_index = 0U;

   RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

   aggregateCMDCCreditProp(cmdc_credit_property);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++, data_index++)
    {
        if(DP_RMD_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = DP_RMD_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == DP_RMD_STATUS_OK)
        {
            for(credit_count = 0; credit_count < RMD_MDA_CMDC_MAX_CREDIT_METADATA_PROPERTIES; credit_count++)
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
                                                                0,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.credit.classification));
                    }
                    break;

                    case CMDC_API_PROPERTY_CREDIT_S_PERSON_TITLE:
                    {
                       int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                            p_object_handle[handle_cnt],
                                            cmdc_credit_property[credit_count],
                                            TRUE,
                                            &p_data[data_index].request_data_ptr.credit.person_title);
                        if (DP_RMD_STATUS_OK != int_status)
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CREDIT_S_PERSON_GIVEN_NAME:
                    {
                       int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                        p_object_handle[handle_cnt],
                                        cmdc_credit_property[credit_count],
                                        TRUE,
                                        &p_data[data_index].request_data_ptr.credit.person_given_name);
                        if (DP_RMD_STATUS_OK != int_status)
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CREDIT_S_PERSON_FAMILY_NAME:
                    {
                        int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                            p_object_handle[handle_cnt],
                                            cmdc_credit_property[credit_count],
                                            TRUE,
                                            &p_data[data_index].request_data_ptr.credit.person_family_name);
                        if (DP_RMD_STATUS_OK != int_status)
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CREDIT_S_ORGANISATION:
                    {
                        int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                            p_object_handle[handle_cnt],
                                            cmdc_credit_property[credit_count],
                                            TRUE,
                                            &p_data[data_index].request_data_ptr.credit.organisation);
                        if (DP_RMD_STATUS_OK != int_status)
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                    }
                    break;

                    default:
                    {
                        RMD_LOG_ERROR(("Invalid Credit Data 0x%X", cmdc_credit_property[credit_count]));
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                    break;
                }

                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(DP_RMD_STATUS_OK != mdm_status)
                    {
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = DP_RMD_STATUS_OK;
                }
            }

            if(DP_RMD_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.credit.self_handle = p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.credit.self_handle =
                                                          DP_RMD_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : getBaseOfferMetadataFromCMDC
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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getBaseOfferMetadataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS           mdm_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS           int_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS           mdm_valid_handle_status = DP_RMD_STATUS_OK;
    SYSTEM_STATUS           system_status = CMDC_API_STATUS_FAILED;
    uint16_t                offer_count = 0U;
    uint32_t                cmdc_offer_property[5],
                            handle_cnt = 0U,
                            max_handle_cnt = 0U,
                            total_valid_handles = 0U,
                            num_of_elements = 1U,
                            data_index = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    aggregateCMDCOfferProp(cmdc_offer_property);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(DP_RMD_INVALID_HANDLE == p_object_handle[handle_cnt])
        {
            mdm_valid_handle_status = DP_RMD_STATUS_NOT_OK;
        }

        if(mdm_valid_handle_status == DP_RMD_STATUS_OK)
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
                                                                0,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.offer.offer_id));
                    }
                    break;

                    case CMDC_API_PROPERTY_OFFER_SYSTIME_START_DATETIME:
                    {
                       system_status = CMDC_API_Create_PropertyTime(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_offer_property[offer_count],
                                                                   0,
                                                                   &num_of_elements,
                                                                   (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.offer.start_date_time));
                    }
                    break;


                    case CMDC_API_PROPERTY_OFFER_SYSTIME_EXPIRY_DATETIME:
                    {
                       system_status = CMDC_API_Create_PropertyTime(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_offer_property[offer_count],
                                                                0,
                                                                &num_of_elements,
                                                                (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.offer.expiry_date_time));
                    }
                    break;

                    case CMDC_API_PROPERTY_OFFER_I_PLANNER_RETENTION_DAYS:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_offer_property[offer_count],
                                                                0,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.offer.planner_retention));
                    }
                    break;

                    case CMDC_API_PROPERTY_OFFER_S_DESCRIPTION:
                    {
                        int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                                p_object_handle[handle_cnt],
                                                cmdc_offer_property[offer_count],
                                                TRUE,
                                                &p_data[data_index].request_data_ptr.offer.offer_description);
                        if (DP_RMD_STATUS_OK != int_status)
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                    }
                    break;

                    default:
                    {
                        RMD_LOG_ERROR(("Invalid Base Offer data 0x%X", cmdc_offer_property[offer_count]));
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                    break;
                }

                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(DP_RMD_STATUS_OK != mdm_status)
                    {
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = DP_RMD_STATUS_OK;
                }
            }

            if(DP_RMD_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.offer.self_handle =
                                                    p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.offer.self_handle =
                                                DP_RMD_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : getOfferDrmMetaDataFromCMDC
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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getOfferDrmMetaDataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS               mdm_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS               int_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS               system_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Boolean_Type_t     bool_var = CMDC_API_BOOLEAN_UNDEF;
    uint16_t                    drm_count = 0U;
    uint32_t                    cmdc_drm_prop[RMD_MDA_CMDC_MAX_OFFER_DRM_METADATA_PROPERTIES],
                                handle_cnt = 0U,
                                max_handle_cnt = 0U,
                                total_valid_handles = 0U,
                                num_of_elements = 1U,
                                data_index = 0U,
                                actual_len = 0U;
    UBYTE   *temp_currency_symbol=NULL;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    aggregateCMDCOfferDrmProp(cmdc_drm_prop);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(DP_RMD_INVALID_HANDLE != p_object_handle[handle_cnt])
        {
            /* Get offer DRM object from main offer object */
            num_of_elements = 1U;
            if (CMDC_API_STATUS_OK != (system_status = CMDC_API_Get_PropertyObject(
                                                            p_object_handle[handle_cnt],
                                                            CMDC_API_PROPERTY_OFFER_OBJECT_NDS_DRM_ATTRIBUTES,
                                                            0,
                                                            &num_of_elements,
                                                            (CMDC_API_Object_Handle *)&p_object_handle[handle_cnt])))
            {
                RMD_LOG_ERROR(("CMDC_API_Get_PropertyObject() failed for p_object_handle[%d]: 0x%08X",
                    handle_cnt, p_object_handle[handle_cnt]));

                mdm_status = DP_RMD_STATUS_NOT_OK;
            }
            else
            {
                for(drm_count = 0; drm_count < RMD_MDA_CMDC_MAX_OFFER_DRM_METADATA_PROPERTIES; drm_count++)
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
                                                                    0,
                                                                    &num_of_elements,
                                                                    &bool_var);
                            if(CMDC_API_STATUS_OK == system_status)
                            {
                                convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.offer_drm_flags.is_ippv));
                            }
                        }
                        break;

                        case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_OPPV:
                        {
                            bool_var = CMDC_API_BOOLEAN_UNDEF;
                            system_status = CMDC_API_Get_PropertyBool(
                                                                      p_object_handle[handle_cnt],
                                                                      cmdc_drm_prop[drm_count],
                                                                      0,
                                                                      &num_of_elements,
                                                                      &bool_var);
                            if(CMDC_API_STATUS_OK == system_status)
                            {
                                convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.offer_drm_flags.is_oppv));
                            }
                        }
                        break;

                       case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_SUBSCRIPTION:
                       {
                            bool_var = CMDC_API_BOOLEAN_UNDEF;
                            system_status = CMDC_API_Get_PropertyBool(
                                                                     p_object_handle[handle_cnt],
                                                                     cmdc_drm_prop[drm_count],
                                                                     0,
                                                                     &num_of_elements,
                                                                     &bool_var);
                            if(CMDC_API_STATUS_OK == system_status)
                            {
                                convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.offer_drm_flags.is_subscription));
                            }
                       }
                       break;

                       case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_DRM_FREE:
                       {
                            bool_var = CMDC_API_BOOLEAN_UNDEF;
                            system_status = CMDC_API_Get_PropertyBool(
                                                                     p_object_handle[handle_cnt],
                                                                     cmdc_drm_prop[drm_count],
                                                                     0,
                                                                     &num_of_elements,
                                                                     &bool_var);
                            if(CMDC_API_STATUS_OK == system_status)
                            {
                                convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.offer_drm_flags.is_drmFree));
                            }
                       }
                       break;

                       case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_HAS_FECM :
                       {
                            bool_var = CMDC_API_BOOLEAN_UNDEF;
                            system_status = CMDC_API_Get_PropertyBool(
                                                                     p_object_handle[handle_cnt],
                                                                     cmdc_drm_prop[drm_count],
                                                                     0,
                                                                     &num_of_elements,
                                                                     &bool_var);
                            if(CMDC_API_STATUS_OK == system_status)
                            {
                                convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.offer_drm_flags.has_fecm));
                            }
                       }
                       break;

                       case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_I64_PRICE:
                       {
                            system_status = CMDC_API_Get_PropertyInt64(
                                                                      p_object_handle[handle_cnt],
                                                                      cmdc_drm_prop[drm_count],
                                                                      0,
                                                                      &num_of_elements,
                                                                      (xuint64_t*)(&p_data[data_index].request_data_ptr.offer_drm_flags.price));
                       }
                       break;

                       case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_S_CURRENCY_SYMBOL:
                       {
                           num_of_elements = 1;
                           int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(p_object_handle[handle_cnt], cmdc_drm_prop[drm_count], TRUE, &temp_currency_symbol);
                           if (temp_currency_symbol != NULL)
                           {
                                memcpy(p_data[data_index].request_data_ptr.content_drm_flags.currency_symbol,  temp_currency_symbol, DP_RMD_CURRENCY_SYMBOL_SIZE);
                                p_data[data_index].request_data_ptr.content_drm_flags.currency_symbol[DP_RMD_CURRENCY_SYMBOL_SIZE]='\0';
                                DP_Free(temp_currency_symbol);
                            }
                            if (DP_RMD_STATUS_OK != int_status)
                            {
                                system_status = CMDC_API_STATUS_FAILED;
                            }
                            else
                            {
                                system_status = CMDC_API_STATUS_OK;
                            }
                       }
                       break;

                       case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_ISU:
                       {
                            bool_var = CMDC_API_BOOLEAN_UNDEF;
                            system_status = CMDC_API_Get_PropertyBool(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_drm_prop[drm_count],
                                                                   0,
                                                                   &num_of_elements,
                                                                   &bool_var);
                            if(CMDC_API_STATUS_OK == system_status)
                            {
                                convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.offer_drm_flags.isISU));
                            }
                        }
                        break;

                       case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_B_BUNDLE:
                       {
                            bool_var = CMDC_API_BOOLEAN_UNDEF;
                            system_status = CMDC_API_Get_PropertyBool(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_drm_prop[drm_count],
                                                                   0,
                                                                   &num_of_elements,
                                                                   &bool_var);
                            if(CMDC_API_STATUS_OK == system_status)
                            {
                                convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.offer_drm_flags.is_bundle));
                            }
                        }
                        break;

                        case CMDC_API_PROPERTY_OFFER_NDS_DRM_ATTRIBUTES_SYSTIME_RENTAL_DURATION:
                        {
                            system_status = CMDC_API_Create_PropertyTime(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_drm_prop[drm_count],
                                                                   0,
                                                                   &num_of_elements,
                                                                   (SYSTEMTIME_TIMEDATE*)(&p_data[data_index].request_data_ptr.offer_drm_flags.rental_duration));
                        }
                        break;

                        default:
                        {
                            RMD_LOG_ERROR(("Invalid DRM Data 0x%X", cmdc_drm_prop[drm_count]));
                            mdm_status = DP_RMD_STATUS_NOT_OK;
                        }
                        break;
                    }

                    if(CMDC_API_STATUS_OK != system_status)
                    {
                        if(DP_RMD_STATUS_OK != mdm_status)
                        {
                            mdm_status = DP_RMD_STATUS_NOT_OK;
                        }
                    }
                    else
                    {
                        mdm_status = DP_RMD_STATUS_OK;
                    }
                }

                if(DP_RMD_STATUS_OK == mdm_status)
                {
                    p_data[data_index].request_data_ptr.offer_drm_flags.self_handle =
                                                  p_object_handle[handle_cnt];
                    total_valid_handles++;
                }
                else
                {
                    p_data[data_index].request_data_ptr.offer_drm_flags.self_handle =
                                                  DP_RMD_INVALID_HANDLE;
                }
            }
        }
    }

    *num_elements = total_valid_handles;

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/*lint -e826 */
/* To resolve PC Lint warning: Suspicious pointer-to-pointer conversion
(area too small) */
/******************************************************************************
 *  Function Name : getBaseClassificationMetadataFromCMDC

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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getBaseClassificationMetadataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS               mdm_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS               int_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS               system_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Boolean_Type_t     bool_var = CMDC_API_BOOLEAN_UNDEF;
    uint16_t                    classification_count = 0U;
    uint32_t                    cmdc_classification_property[RMD_MDA_CMDC_MAX_CLASSIFICATION_PROPERTIES],
                                handle_cnt = 0U,
                                max_handle_cnt = 0U,
                                total_valid_handles = 0U,
                                num_of_elements = 1U,
                                data_index = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    aggregateCMDCBaseClassificationProp(cmdc_classification_property);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(DP_RMD_INVALID_HANDLE != p_object_handle[handle_cnt])
        {
            for(classification_count = 0; classification_count < RMD_MDA_CMDC_MAX_CLASSIFICATION_PROPERTIES; classification_count++)
            {
                /* Need to reset the num_of_elements to default */
                num_of_elements = 1U;

                switch(cmdc_classification_property[classification_count])
                {
                    case CMDC_API_PROPERTY_CLASSIFICATION_S_NAME:
                    {
                        int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                p_object_handle[handle_cnt],
                                cmdc_classification_property[classification_count],
                                TRUE,
                                &(p_data[data_index].request_data_ptr.classification_details.classification_name));

                        RMD_LOG_INFO1(("int_status [0x%X] Classification Name : %s",
                            int_status, p_data[data_index].request_data_ptr.classification_details.classification_name));

                        if(DP_RMD_STATUS_OK == int_status)
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_S_KEY:
                    {
                        int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                p_object_handle[handle_cnt],
                                cmdc_classification_property[classification_count],
                                FALSE,
                                &(p_data[data_index].request_data_ptr.classification_details.classification_key));

                        RMD_LOG_INFO1(("int_status [0x%X] Classification Key : %s",
                            int_status, p_data[data_index].request_data_ptr.classification_details.classification_key));

                        if(DP_RMD_STATUS_OK == int_status)
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_S_SHORT_NAME:
                    {
                        int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                p_object_handle[handle_cnt],
                                cmdc_classification_property[classification_count],
                                TRUE,
                                &(p_data[data_index].request_data_ptr.classification_details.short_name));

                        RMD_LOG_INFO1(("int_status [0x%X] Short Name : %s",
                            int_status, p_data[data_index].request_data_ptr.classification_details.short_name));

                        if(DP_RMD_STATUS_OK == int_status)
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_I_TYPE:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_classification_property[classification_count],
                                                                0,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.classification_details.classification_type));
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_S_RENG_ATTRIBUTES:
                    {
                        int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                p_object_handle[handle_cnt],
                                cmdc_classification_property[classification_count],
                                FALSE,
                                &(p_data[data_index].request_data_ptr.classification_details.recommend_attributes));

                        RMD_LOG_INFO1(("int_status [0x%X] Recommendation Attr : %s",
                            int_status, p_data[data_index].request_data_ptr.classification_details.recommend_attributes));

                        if(DP_RMD_STATUS_OK == int_status)
                        {
                            system_status = CMDC_API_STATUS_OK;
                        }
                        else
                        {
                            system_status = CMDC_API_STATUS_FAILED;
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_EXTENDED_PARENTAL_RATING:
                    {
                        int_status = getParentalRatingInfo(
                                &p_object_handle[handle_cnt],
                                &p_data[data_index].request_data_ptr.classification_details.parental_rating_info,
                                CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_EXTENDED_PARENTAL_RATING);
                        if(DP_RMD_STATUS_OK == int_status)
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
                                0,
                                &num_of_elements,
                                &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.classification_details.hidden));
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_B_ADULT:
                    {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                p_object_handle[handle_cnt],
                                cmdc_classification_property[classification_count],
                                0,
                                &num_of_elements,
                                &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.classification_details.is_adult));
                        }
                    }
                    break;

                    case CMDC_API_PROPERTY_CLASSIFICATION_B_DEFAULT:
                    {
                        bool_var = CMDC_API_BOOLEAN_UNDEF;
                        system_status = CMDC_API_Get_PropertyBool(
                                p_object_handle[handle_cnt],
                                cmdc_classification_property[classification_count],
                                0,
                                &num_of_elements,
                                &bool_var);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            convertCMDCBoolToRMDBool(bool_var,(&p_data[data_index].request_data_ptr.classification_details.default_peer_classification));
                        }
                    }
                    break;

                    default:
                    {
                        RMD_LOG_ERROR(("Invalid Base Classification data 0x%X", cmdc_classification_property[classification_count]));
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                    break;
                }

                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(DP_RMD_STATUS_OK != mdm_status)
                    {
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = DP_RMD_STATUS_OK;
                }
            }

            if(DP_RMD_STATUS_OK == mdm_status)
            {
                p_data[data_index].request_data_ptr.classification_details.self_handle =
                                                    p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.classification_details.self_handle =
                                                DP_RMD_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}
/*lint +e826 */


/******************************************************************************
 *  Function Name : getMaterialMetadataFromCMDC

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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getMaterialMetadataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS           mdm_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS           system_status = CMDC_API_STATUS_FAILED;
    SYSTEMLOCATOR_Handle    content_id_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMLOCATOR_Handle    content_instance_id_hdl = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMSTRING_Handle     other_identifier_hdl = SYSTEMSTRING_NULL_HANDLE;
    uint16_t                material_count = 0U;
    uint32_t                cmdc_material_property[RMD_MDA_CMDC_MAX_MATERIAL_PROPERTIES],
                            handle_cnt = 0U,
                            max_handle_cnt = 0U,
                            total_valid_handles = 0U,
                            num_of_elements = 1U,
                            data_index = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    aggregateCMDCMaterialProp(cmdc_material_property);

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(DP_RMD_INVALID_HANDLE != p_object_handle[handle_cnt])
        {
            /* Reset the Local Variables */
            content_id_hdl          = SYSTEMLOCATOR_NULL_HANDLE;
            content_instance_id_hdl = SYSTEMLOCATOR_NULL_HANDLE;
            other_identifier_hdl    = SYSTEMSTRING_NULL_HANDLE;

            for(material_count = 0; material_count < RMD_MDA_CMDC_MAX_MATERIAL_PROPERTIES; material_count++)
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
                                                                0,
                                                                &num_of_elements,
                                                                (uint32_t*)(&p_data[data_index].request_data_ptr.material.classification_type));
                    }
                    break;

                    case CMDC_API_PROPERTY_MATERIAL_I_TYPE:
                    {
                       system_status = CMDC_API_Get_PropertyInt(
                                                                   p_object_handle[handle_cnt],
                                                                   cmdc_material_property[material_count],
                                                                   0,
                                                                   &num_of_elements,
                                                                   (uint32_t*)(&p_data[data_index].request_data_ptr.material.content_type));
                    }
                    break;

                    case CMDC_API_PROPERTY_MATERIAL_SYSLOC_ID:
                    {
                       system_status = CMDC_API_Create_PropertyLocator(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_material_property[material_count],
                                                                0,
                                                                &num_of_elements,
                                                                &content_id_hdl);
                    }
                    break;

                    case CMDC_API_PROPERTY_MATERIAL_SYSLOC_INSTANCE_ID:
                    {
                       system_status = CMDC_API_Create_PropertyLocator(
                                                                p_object_handle[handle_cnt],
                                                                cmdc_material_property[material_count],
                                                                0,
                                                                &num_of_elements,
                                                                &content_instance_id_hdl);
                    }
                    break;

                    case CMDC_API_PROPERTY_MATERIAL_S_OTHER_IDENTIFIER:
                    {
                        system_status = CMDC_API_Create_PropertyString(
                                                                 p_object_handle[handle_cnt],
                                                                 cmdc_material_property[material_count],
                                                                 0,
                                                                 &num_of_elements,
                                                                 &other_identifier_hdl);
                    }
                    break;

                    default:
                    {
                        RMD_LOG_ERROR(("Invalid Material data 0x%X", cmdc_material_property[material_count]));
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                    break;
                }

                if(CMDC_API_STATUS_OK != system_status)
                {
                    if(DP_RMD_STATUS_OK != mdm_status)
                    {
                        mdm_status = DP_RMD_STATUS_NOT_OK;
                    }
                }
                else
                {
                    mdm_status = DP_RMD_STATUS_OK;
                }
            }

            if(DP_RMD_STATUS_OK == mdm_status)
            {
                /* Create Material Content Identifier */
                (void)createMaterialContentIdentifier(
                                       content_id_hdl,
                                       content_instance_id_hdl,
                                       other_identifier_hdl,
                                       &p_data[data_index]);
                p_data[data_index].request_data_ptr.material.self_handle =
                                                p_object_handle[handle_cnt];
                total_valid_handles++;
            }
            else
            {
                p_data[data_index].request_data_ptr.material.self_handle =
                                            DP_RMD_INVALID_HANDLE;
            }
        }
    }

    *num_elements = total_valid_handles;

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/******************************************************************************
 *  Function Name : getMetadataListFromCMDC
 *****************************************************************************/
 /*!
 *  \brief           Based on the list property, retrieve the material data
 *                   for the the number of object handles specified
 *                   DP_RMD_METADATA_AWARDS_LIST,.DP_RMD_METADATA_CRITICS_REVIEW_LIST
 *                   DP_RMD_METADATA_KEYWORDS_LIST , DP_RMD_METADATA_AUDIO_LANG_LIST
 *                   DP_RMD_METADATA_SUBTITLE_LANG_LIST, DP_RMD_METADATA_CONTENT_CLASSIFICATION_KEYS
 *
 *  \param[in]       cmdc_metadata_property  -  cmdc metadat property
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getMetadataListFromCMDC(
                              uint32_t                  cmdc_metadata_property,
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS       mdm_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS       int_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS       system_status = CMDC_API_STATUS_FAILED;
    uint32_t            handle_cnt = 0U,
                        max_handle_cnt = 1U;
    uint32_t            data_index = 0U,
                        num_of_elements = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    /* For List Properties No paging Support */
    for(handle_cnt = 0U, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        /* Copy given num_elements to tempory variable */
        num_of_elements = *num_elements;

        if(DP_RMD_INVALID_HANDLE != p_object_handle[handle_cnt])
        {
            switch(cmdc_metadata_property)
            {
                case CMDC_API_PROPERTY_CONTENT_S_AWARDS_INFO:
                {
                    int_status = getMultiStringDataFromCMDC(
                                            p_object_handle[handle_cnt],
                                            cmdc_metadata_property,
                                            start_index,
                                            num_of_elements,
                                            TRUE,
                                            p_data[data_index].request_data_ptr.p_awards_info);
                    if (DP_RMD_STATUS_OK != int_status)
                    {
                        system_status = CMDC_API_STATUS_FAILED;
                    }
                    else
                    {
                        system_status = CMDC_API_STATUS_OK;
                    }
                }
                break;

                case CMDC_API_PROPERTY_CONTENT_S_CRITICS_REVIEW:
                {
                    int_status = getMultiStringDataFromCMDC(
                                            p_object_handle[handle_cnt],
                                            cmdc_metadata_property,
                                            start_index,
                                            num_of_elements,
                                            TRUE,
                                            p_data[data_index].request_data_ptr.p_critics_review);
                }
                break;

                case CMDC_API_PROPERTY_CONTENT_S_KEYWORDS:
                {
                    int_status = getMultiStringDataFromCMDC(
                                            p_object_handle[handle_cnt],
                                            cmdc_metadata_property,
                                            start_index,
                                            num_of_elements,
                                            TRUE,
                                            p_data[data_index].request_data_ptr.p_keywords);
                    if (DP_RMD_STATUS_OK != int_status)
                    {
                        system_status = CMDC_API_STATUS_FAILED;
                    }
                    else
                    {
                        system_status = CMDC_API_STATUS_OK;
                    }
                }
                break;

                case CMDC_API_PROPERTY_CONTENT_S_AUDIO_LANGS:
                {
                    int_status = getMultiStringDataFromCMDC(
                                            p_object_handle[handle_cnt],
                                            cmdc_metadata_property,
                                            start_index,
                                            num_of_elements,
                                            FALSE,
                                            p_data[data_index].request_data_ptr.p_audio_lang);
                    if (DP_RMD_STATUS_OK != int_status)
                    {
                        system_status = CMDC_API_STATUS_FAILED;
                    }
                    else
                    {
                        system_status = CMDC_API_STATUS_OK;
                    }
                }
                break;

                case CMDC_API_PROPERTY_CONTENT_S_SUBTITLE_LANGS:
                {
                    int_status = getMultiStringDataFromCMDC(
                                            p_object_handle[handle_cnt],
                                            cmdc_metadata_property,
                                            start_index,
                                            num_of_elements,
                                            FALSE,
                                            p_data[data_index].request_data_ptr.p_subtitle_lang);
                    if (DP_RMD_STATUS_OK != int_status)
                    {
                        system_status = CMDC_API_STATUS_FAILED;
                    }
                    else
                    {
                        system_status = CMDC_API_STATUS_OK;
                    }
                }
                break;

                case CMDC_API_PROPERTY_CONTENT_S_CLASSIFICATION_KEY:
                {
                    int_status = getMultiStringDataFromCMDC(
                                            p_object_handle[handle_cnt],
                                            cmdc_metadata_property,
                                            start_index,
                                            num_of_elements,
                                            FALSE,
                                            p_data[data_index].request_data_ptr.p_content_classfication_keys);
                    if (DP_RMD_STATUS_OK != int_status)
                    {
                        system_status = CMDC_API_STATUS_FAILED;
                    }
                    else
                    {
                        system_status = CMDC_API_STATUS_OK;
                    }
                }
                break;

                default:
                {
                    RMD_LOG_ERROR(("Invalid Metadata Property 0x%X", cmdc_metadata_property));
                    mdm_status = DP_RMD_STATUS_NOT_OK;
                }
                break;
            }
            if(CMDC_API_STATUS_OK != system_status)
            {
                if(DP_RMD_STATUS_OK != mdm_status)
                {
                    mdm_status = DP_RMD_STATUS_NOT_OK;
                }
            }
            else
            {
                mdm_status = DP_RMD_STATUS_OK;
            }
        }
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : get64BitMetaDataFromCMDC
 *****************************************************************************/
 /*!
 *  \brief           Based on the 64 bit property retrieve the data from CMDC
 *                   for the the number of object handles specified
 *                   DP_RMD_METADATA_CONTENT_ID_EXPIRY , DP_RMD_METADATA_SERIES_ID_EXPIRY
 *
 *  \param[in]       cmdc_metadata_property  -  cmdc metadat property
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS get64BitMetaDataFromCMDC(
                              uint32_t                  cmdc_metadata_property,
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS       mdm_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS       system_status = CMDC_API_STATUS_FAILED;
    uint32_t            handle_cnt = 0U,
                        max_handle_cnt = 0U,
                        total_valid_handles = 0U,
                        num_of_elements = 1U,
                        data_index = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        /* Need to reset the num_of_elements to default */
        num_of_elements = 1U;

        if(DP_RMD_INVALID_HANDLE != p_object_handle[handle_cnt])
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
                                                      0,
                                                      &num_of_elements,
                                                      (xuint64_t*)(void *)&(p_data[data_index].request_data_ptr.id_expiry));
                 }
                 break;

                 default:
                 {
                    RMD_LOG_ERROR(("Invalid 64 Bit Metadata Property 0x%X", cmdc_metadata_property));
                    mdm_status = DP_RMD_STATUS_NOT_OK;
                 }
                 break;
            }
            if(CMDC_API_STATUS_OK != system_status)
            {
                if(DP_RMD_STATUS_OK != mdm_status)
                {
                    mdm_status = DP_RMD_STATUS_NOT_OK;
                }
            }
            else
            {
                mdm_status = DP_RMD_STATUS_OK;
            }
        }
    }

    *num_elements = total_valid_handles;

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}

/* 4K IPMC added: To support retrieving offer payload/fecm for linear events */
/******************************************************************************
 *  Function Name : getOfferIdMetaDataFromCMDC

 *****************************************************************************/
 /*!
 *  \brief           Retrieving the offer Id based on the content handle
 *                   for the the number of object handles specified
 *
 *  \param[in]       p_object_handle         -  Object handle
 *  \param[in]       start_index             -  Start index to retrieve the handle from
 *  \param[in/out]   *num_handle_requested   -  total handles required
 *  \param[out]      p_data                  -  base content data corresponding to the
 *                                              object handle
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/

static DP_RMD_STATUS getOfferIdMetaDataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS       mdm_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS       system_status = CMDC_API_STATUS_FAILED;
    uint32_t            handle_cnt = 0U,
                        max_handle_cnt = 1U,
                        data_index = 0U,
                        num_of_elements = 1U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(DP_RMD_INVALID_HANDLE != p_object_handle[handle_cnt])
        {
            uint32_t offer_id = 0;

            system_status = CMDC_API_Get_PropertyInt(
                                                p_object_handle[handle_cnt],
                                                CMDC_API_PROPERTY_CONTENT_I_OFFER_IDS,
                                                handle_cnt/*0*/,
                                                &num_of_elements,
                                                (uint32_t*)(&p_data[data_index].request_data_ptr.offer.offer_id));
            RMD_LOG_INFO1(("getOfferIdMetaDataFromCMDC(): p_data[data_index].request_data_ptr.offer.offer_id = %u, num_of_elements = %d", p_data[data_index].request_data_ptr.offer.offer_id, num_of_elements));
            if(CMDC_API_STATUS_OK != system_status)
            {
                if(DP_RMD_STATUS_OK != mdm_status)
                {
                    mdm_status = DP_RMD_STATUS_NOT_OK;
                }
            }
            else
            {
                mdm_status = DP_RMD_STATUS_OK;
            }
        }
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}
/* 4K IPMC added: To support retrieving offer payload/fecm for linear events */

/******************************************************************************
 *  Function Name : getGenreMetaDataFromCMDC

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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getGenreMetaDataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS       mdm_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS       system_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle genre_data_handle = SYSTEMSTRING_NULL_HANDLE;
    uint32_t            handle_cnt = 0U,
                        max_handle_cnt = 1U,
                        data_index = 0U,
                        max_genre_handle = 1;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    for(handle_cnt = start_index, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        if(DP_RMD_INVALID_HANDLE != p_object_handle[handle_cnt])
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
                if(DP_RMD_STATUS_OK != mdm_status)
                {
                    mdm_status = DP_RMD_STATUS_NOT_OK;
                }
            }
            else
            {
                /* Retrieve the Integer values from the System String */
                mdm_status = retrieveGenreDataFromString(
                                    &genre_data_handle,
                                    &(p_data[data_index].request_data_ptr.content_genre));
            }
        }
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : getExtendedDescMetaDataFromCMDC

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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getExtendedDescMetaDataFromCMDC(
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS           mdm_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS           system_status = CMDC_API_STATUS_FAILED;
    uint32_t                num_of_elements = 0U, temp_num_of_elements = 1U,
                            data_index = 0U, total_valid_handles = 0U;
    SYSTEMSTRING_Handle     *sys_handle_ptr = SYSTEMSTRING_NULL_HANDLE;
    DP_RMD_Object_Handle    obj_handle;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    do
    {
        /* Copy the parameter to the local variables */
        num_of_elements     = *num_elements;

        if(DP_RMD_INVALID_HANDLE == *p_object_handle)
        {
            RMD_LOG_FATAL(("Invalid Object Handle"));
            break;
        }

        /* Get Property Object Handle */
        if(CMDC_API_STATUS_OK != CMDC_API_Get_PropertyObject(
                                    *p_object_handle,
                                    CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_DESCRIPTION,
                                    0, /* Always this will be Zero */
                                    &temp_num_of_elements, /* Default count is 1 */
                                    (CMDC_API_Object_Handle *)&obj_handle))
        {
             RMD_LOG_ERROR(("CMDC_API_Get_PropertyObject for EXTENDED_DESCRIPTION"));
            break;
        }

        /* Allocate a memory for System String Handles */
        sys_handle_ptr = (SYSTEMSTRING_Handle *)
            DP_Malloc(num_of_elements * sizeof(SYSTEMSTRING_Handle));
        if (NULL == sys_handle_ptr)
        {
            RMD_LOG_FATAL(("Allocation for max request array failed"));
            break;
        }

        /* make default self_handle in p_data as DP_RMD_INVALID_HANDLE */
        for(data_index = 0;
            data_index < num_of_elements;
            data_index++)
        {
            p_data->request_data_ptr.p_extended_desc_data[data_index].self_handle =
                                                DP_RMD_INVALID_HANDLE;
        }

        /* memset the System String Pointer for reuse */
        memset((void *)sys_handle_ptr,
                0,
                (num_of_elements * sizeof(SYSTEMSTRING_Handle)));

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
                GetStringFromSystemString(sys_handle_ptr[data_index],
                                          FALSE,
                                          &(p_data->request_data_ptr.p_extended_desc_data[data_index].desc_key)
                                         );
                SYSTEMSTRING_Destroy(sys_handle_ptr[data_index]);
            }

            /* memset the System String Pointer for reuse */
            memset((void *)sys_handle_ptr,
                    0,
                    (num_of_elements * sizeof(SYSTEMSTRING_Handle)));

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
                    GetStringFromSystemString(sys_handle_ptr[data_index],
                                              TRUE,
                                              &(p_data->request_data_ptr.p_extended_desc_data[data_index].desc_handle)
                                             );

                    p_data->request_data_ptr.p_extended_desc_data[data_index].self_handle =
                                                *p_object_handle;
                    total_valid_handles++;

                    SYSTEMSTRING_Destroy(sys_handle_ptr[data_index]);
                }
                mdm_status = DP_RMD_STATUS_OK;
            }
            else
            {
                RMD_LOG_ERROR(("CMDC_API_Create_PropertyString failed for VALUE"));
                mdm_status = DP_RMD_STATUS_NOT_OK;
            }
        }
        else
        {
            RMD_LOG_ERROR(("CMDC_API_Create_PropertyString failed for KEY"));
            mdm_status = DP_RMD_STATUS_NOT_OK;
        }
    } while(false);

    /* Free the System String Pointer Memory */
    if (NULL != sys_handle_ptr)
    {
        DP_Free(sys_handle_ptr);
    }

    *num_elements = total_valid_handles;

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : getMetaDataFromCMDC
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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getMetaDataFromCMDC(
                              uint32_t                  cmdc_metadata_property,
                              DP_RMD_Object_Handle *    p_object_handle,
                              uint32_t                  start_index,
                              uint32_t *                num_elements,
                              DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS               mdm_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS               int_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS               system_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Boolean_Type_t     bool_var = CMDC_API_BOOLEAN_UNDEF;
    uint32_t                    handle_cnt = 0U,
                                max_handle_cnt = 0U,
                                num_of_elements = 1U,
                                data_index = 0U,
                                total_valid_handles = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    max_handle_cnt = *num_elements;

    /* DP_RMD_METADATA_CLASSIFICATION_FILTERS */
    for(handle_cnt = 0U, data_index = 0U; handle_cnt < max_handle_cnt; handle_cnt++,data_index++)
    {
        /* Need to reset the num_of_elements to default */
        num_of_elements = 1U;

        if(DP_RMD_INVALID_HANDLE != p_object_handle[handle_cnt])
        {
            switch(cmdc_metadata_property)
            {
                case CMDC_API_PROPERTY_CONTENT_S_SYNOPSIS:
                case CMDC_API_PROPERTY_CONTENT_S_SHORT_SYNOPSIS:
                case CMDC_API_PROPERTY_CONTENT_S_LONG_SYNOPSIS:
                case CMDC_API_PROPERTY_CONTENT_S_MARKETING_MSG:
                case CMDC_API_PROPERTY_CONTENT_S_BROADCASTER:
                case CMDC_API_PROPERTY_CLASSIFICATION_S_DESCRIPTION:
                case CMDC_API_PROPERTY_CLASSIFICATION_S_SOFT_KEY_NAME:
                case CMDC_API_PROPERTY_OFFER_S_NAME:
                case CMDC_API_PROPERTY_CONTENT_S_PROVIDER:
                {
                    int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                    p_object_handle[handle_cnt],
                                    cmdc_metadata_property,
                                    TRUE,
                                    (UBYTE **)&(p_data[data_index].request_data_ptr.p_extended_content_data));
                    if (DP_RMD_STATUS_OK != int_status)
                    {
                        system_status = CMDC_API_STATUS_FAILED;
                    }
                    else
                    {
                        system_status = CMDC_API_STATUS_OK;
                    }
                }
                break;

                case CMDC_API_PROPERTY_CONTENT_S_LOCATOR:
                case CMDC_API_PROPERTY_CONTENT_S_COLLAPSING_LOCATOR:
                case CMDC_API_PROPERTY_OFFER_S_OFFER_PAYLOAD:
                case CMDC_API_PROPERTY_CONTENT_S_URI:
                case CMDC_API_PROPERTY_CLASSIFICATION_S_ROOT_TYPE:
/* 4K IPMC added: To support retrieving offer payload/fecm for linear events */
                case CMDC_API_PROPERTY_LINEAR_OFFER_S_OFFER_PAYLOAD:
/* 4K IPMC added: To support retrieving offer payload/fecm for linear events */
                {
                    int_status = RMD_MDA_CMDC_GetStringDataFromCMDC(
                                    p_object_handle[handle_cnt],
                                    cmdc_metadata_property,
                                    FALSE,
                                    (UBYTE **)&(p_data[data_index].request_data_ptr.p_extended_content_data));
                    if (DP_RMD_STATUS_OK != int_status)
                    {
                        system_status = CMDC_API_STATUS_FAILED;
                    }
                    else
                    {
                        system_status = CMDC_API_STATUS_OK;
                    }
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
                        convertCMDCBoolToRMDBool(bool_var,(p_data[data_index].request_data_ptr.p_extended_content_data));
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
                    int_status = getClassificationIDFromCMDC(
                                            p_object_handle[handle_cnt],
                                            cmdc_metadata_property,
                                            (UBYTE **)&p_data[data_index].request_data_ptr.p_extended_content_data);
                    if (DP_RMD_STATUS_OK != int_status)
                    {
                        system_status = CMDC_API_STATUS_FAILED;
                    }
                    else
                    {
                        system_status = CMDC_API_STATUS_OK;
                    }
                }
                break;

                 default:
                 {
                    RMD_LOG_ERROR(("Invalid Metadata Property 0x%X", cmdc_metadata_property));
                    mdm_status = DP_RMD_STATUS_NOT_OK;
                 }
                 break;
            }

            if(CMDC_API_STATUS_OK != system_status)
            {
                if(DP_RMD_STATUS_OK != mdm_status)
                {
                    mdm_status = DP_RMD_STATUS_NOT_OK;
                }
            }
            else
            {
                mdm_status = DP_RMD_STATUS_OK;
                total_valid_handles++;
            }
        }
    }

    *num_elements = total_valid_handles;

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : getOOBMetaDataFromCMDC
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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS getOOBMetaDataFromCMDC(
                                  uint32_t                  cmdc_metadata_property,
                                  DP_RMD_Object_Handle *    p_object_handle,
                                  uint32_t                  start_index,
                                  uint32_t *                num_elements,
                                  DP_RMD_DATA *             p_data)
{
    DP_RMD_STATUS   mdm_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS  system_status = CMDC_API_STATUS_FAILED;
    uint32_t handle_cnt = 0U, max_handle_cnt = 0U, num_of_elements = 1U;
    uint32_t temp_media_type = 0U, data_index = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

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
            RMD_LOG_ERROR(("Retrieving CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TYPE failed with status 0x%X",system_status ));
            break;
        }

        if (temp_media_type == 24)
        {
            num_of_elements = 1;
            system_status = CMDC_API_Create_PropertyString(
                                                        p_object_handle[handle_cnt],
                                                        CMDC_API_PROPERTY_ON_DEMAND_SERVER_S_URI,
                                                        0,
                                                        &num_of_elements,
                                                        (SYSTEMSTRING_Handle*)(&p_data[data_index].request_data_ptr.oob_info.url_path));

            num_of_elements = 1;

            system_status = CMDC_API_Get_PropertyInt(
                                                    p_object_handle[handle_cnt],
                                                    CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_TIMEOUT,0,
                                                    &num_of_elements,
                                                    &p_data[data_index].request_data_ptr.oob_info.retry_timeout);


            num_of_elements = 1;

            system_status = CMDC_API_Get_PropertyInt(
                                                p_object_handle[handle_cnt],
                                                CMDC_API_PROPERTY_ON_DEMAND_SERVER_I_RETRIES,0,
                                                &num_of_elements,
                                                &p_data[data_index].request_data_ptr.oob_info.retry_count);

            mdm_status = DP_RMD_STATUS_OK;
            break;
        }
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : convertCMDCBoolToRMDBool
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
static inline void convertCMDCBoolToRMDBool(
                          CMDC_API_Boolean_Type_t   cmdc_bool_val,
                          bool *                    p_mdm_bool_val)
{
    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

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
        RMD_LOG_WARN(("Bool value not available 0x%X", cmdc_bool_val));
    }

   RMD_LOG_FN_EXIT(DP_RMD_STATUS_OK);
}


/******************************************************************************
 *  Function Name : retrieveGenreDataFromString

 *****************************************************************************/
 /*!
 *  \brief           Retrieving the Genre and Subgenre from the String
 *
 *  \param[in]       genre_handle          - Genre handle
 *  \param[out]      *p_genre_data          - Genre Data extracted from the String
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS retrieveGenreDataFromString(
                              SYSTEMSTRING_Handle *             genre_handle,
                              DP_RMD_CONTENT_GENRE_DETAILS *    p_genre_data)
{
    SYSTEM_STATUS status = SYSTEMSTRING_STATUS_FAILED;
    DP_RMD_STATUS mdm_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS mdm_return_status = DP_RMD_STATUS_NOT_OK;
    uint32_t actualLength= 0U;
    uint8_t buffer[MAX_GENRE_BUF_LEN] = {0};
    uint8_t  genre_buffer[MAX_GENRE_BUF_LEN] = "";
    uint8_t* genre_buff = NULL;
    uint8_t sub_genre_buffer[MAX_GENRE_BUF_LEN] = "";
    uint8_t* sub_genre_buff = NULL;
    uint8_t genre_index = 0U;
    uint32_t num_genre_elements = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    genre_buff = genre_buffer;
    sub_genre_buff = sub_genre_buffer;

    memset(buffer,0,MAX_GENRE_BUF_LEN);
    memset(genre_buffer,0,MAX_GENRE_BUF_LEN);
    memset(sub_genre_buffer,0,MAX_GENRE_BUF_LEN);
    mdm_status = DP_RMD_STATUS_OK;

    RMD_LOG_INFO1(("Index %u Genre_handle 0x%X", num_genre_elements,genre_handle[num_genre_elements]));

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
            RMD_LOG_ERROR(("SYSTEMSTRING_Destroy failed for Genre Handle"));
        }

        RMD_LOG_INFO1(("Genre - Subgenre String %s",buffer));

        /* Extracting Genre String */
        while(RMD_MDA_CMDC_WILD_CHAR != buffer[genre_index])
        {
            if(buffer[genre_index] == '\0')
            {
                RMD_LOG_ERROR(("Genre and SubGenre not separated by TILDE char"));
                if(DP_RMD_STATUS_OK != mdm_return_status)
                {
                    mdm_return_status = DP_RMD_STATUS_NOT_OK;
                }
                mdm_status = DP_RMD_STATUS_NOT_OK;

                p_genre_data[0].genre = DP_RMD_INVALID_GENRE_VALUE;
                p_genre_data[0].sub_genre = DP_RMD_INVALID_SUB_GENRE_VALUE;
                p_genre_data[0].genre_name = NULL;
                break;
            }
            genre_buff[genre_index] = buffer[genre_index];
            genre_index++;
        }

        if(DP_RMD_STATUS_OK == mdm_status)
        {
            genre_buff[genre_index] = '\0';

            p_genre_data[0].genre = (uint32_t)strtol((const char*)genre_buff,NULL,BASE_16);

            RMD_LOG_INFO1(("Genre String %s",genre_buff));

            /* Extracting Sub Genre String */
            sub_genre_buff = (uint8_t*)strchr((const char*)buffer,RMD_MDA_CMDC_WILD_CHAR);

            if(NULL != sub_genre_buff)
            {
                RMD_LOG_INFO1(("Sub Genre String %s",(sub_genre_buff+1)));

                /* extracting Genre and Subgenre Integer values */
                p_genre_data[0].sub_genre = (uint32_t)strtol((const char*)(sub_genre_buff+1),NULL,BASE_16);
            }

            /* Genre Name is not in use */
            p_genre_data[0].genre_name = NULL;

            RMD_LOG_INFO1(("Genre 0x%X Sub_Genre 0x%X",
                        p_genre_data[0].genre,
                        p_genre_data[0].sub_genre));

            mdm_return_status = DP_RMD_STATUS_OK;
        }
    }

    RMD_LOG_FN_EXIT(mdm_return_status);
    return (mdm_return_status);
}


/******************************************************************************
 *  Function Name : createContentIdentifierFromLocator
 *****************************************************************************/
 /*!
 *  \brief            Based on the content_type & content data,
 *                      the content identifier is created.
 *                    Note that it is responsibilty of the caller to destroy the
 *                      *content_idenifier by using DP_Free().
 *
 *  \param[in]       content_type       -  CU_CONTENT_TYPE
 *  \param[in]       content_data       -  content_data for creating the
 *                                         content Identifier
 *  \param[out]      content_idenifier  -  content_idenifier creating by using
 *                                         content_data
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS createContentIdentifierFromLocator(
                              CU_CONTENT_TYPE       content_type,
                              void                  *content_data,
                              uint8_t               **content_idenifier)
{
    STATUS                  status = ERROR;
    SYSTEM_STATUS           system_status = SYSTEMLOCATOR_STATUS_OK;
    DP_RMD_STATUS           mdm_status = DP_RMD_STATUS_NOT_OK;
    CU_CONTENT_REFERENCE    cu_content_ref = {0};
    unsigned char           content_id_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    unsigned char           content_inst_id_str[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    RMD_CONTENT_DETAIL*     content_detail = (RMD_CONTENT_DETAIL*)content_data;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    RMD_LOG_INFO1(("content Type %u",content_type));

    memset(content_id_str,0,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);
    memset(content_inst_id_str,0,MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN);

    /* Based on the content type the systemlocators are created */
    if((CU_CONTENT_TYPE_VOD == content_type) ||
       (CU_CONTENT_TYPE_LINK == content_type) ||
       (CU_CONTENT_TYPE_LINEAR == content_type) ||
       (CU_CONTENT_TYPE_GROUP == content_type))
    {
        RMD_LOG_INFO1(("Content Id: 0x%X Content Instance ID: 0x%X",
                    content_detail->content_id, content_detail->content_instance_id));

        if(SYSTEMLOCATOR_NULL_HANDLE != content_detail->content_id)
        {
            system_status = SYSTEMLOCATOR_GetStringProperty(
                                           content_detail->content_id,
                                           SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                           MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                               content_id_str);
            if(SYSTEMLOCATOR_STATUS_OK != system_status)
            {
                RMD_LOG_ERROR(("Extracting string from content_id Id failed"));
            }
        }

        if(SYSTEMLOCATOR_NULL_HANDLE != content_detail->content_instance_id)
        {
            system_status = SYSTEMLOCATOR_GetStringProperty(
                                            content_detail->content_instance_id,
                                            SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                            content_inst_id_str);
            if(SYSTEMLOCATOR_STATUS_OK != system_status)
            {
                RMD_LOG_ERROR(("Extracting string from content_instance_id Id failed"));
            }
        }

        cu_content_ref.content_id           = content_id_str;
        cu_content_ref.content_instance_id  = content_inst_id_str;
        cu_content_ref.other_identifier     = content_detail->other_identifier;

        *content_idenifier = (UBYTE *)
            DP_Malloc(sizeof(UBYTE) * DP_RMD_MAX_IDENTIFIER_LENGTH);
        if (NULL != *content_idenifier)
        {
            memset(*content_idenifier,
                    0x00,
                    sizeof(UBYTE) * DP_RMD_MAX_IDENTIFIER_LENGTH);

            /* Create Cotent Identifier */
            status = CU_CreateContentIdentifier(
                                    CU_CONTENT_SOURCE_CMDC,
                                    content_type,
                                    (CU_CONTENT_REFERENCE*)&cu_content_ref,
                                    *content_idenifier,
                                    DP_RMD_MAX_IDENTIFIER_LENGTH);
            if(OK == status)
            {
                RMD_LOG_INFO1(("content Identifier %s",*content_idenifier));
                mdm_status = DP_RMD_STATUS_OK;
            }
            else
            {
                DP_Free(*content_idenifier);
                *content_idenifier = NULL;

                RMD_LOG_ERROR(("Creating CU for VOD Content failed with status 0x%X",status));
            }
        }
    }
    else
    {
        RMD_LOG_ERROR(("Content type not supported"));
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : createContentIdentifierForEventLocator
 *****************************************************************************/
 /*!
 *  \brief            Based on the channel locator the content
 *                    identifier is created.
 *                    Note that it is responsibilty of the caller to destroy the
 *                      *content_idenifier by using DP_Free().
 *
 *  \param[in]       content_detail      -  Content Detail - Content/Instance Id
 *  \param[in]       channel_handle      -  channel locator handle
 *  \param[in]       event_id            -  event id
 *  \param[out]      content_idenifier   -  content identifier
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS createContentIdentifierForEventLocator(
                              RMD_CONTENT_DETAIL    content_detail,
                              SYSTEMLOCATOR_Handle  channel_handle,
                              uint32_t              event_id,
                              uint8_t               **content_idenifier)
{
    STATUS status = ERROR;
    SYSTEM_STATUS  system_status = SYSTEMLOCATOR_STATUS_FAILED;
    DP_RMD_STATUS   mdm_status = DP_RMD_STATUS_NOT_OK;
    CU_DVB_EVENT_REF event_ref;
    CU_CONTENT_REFERENCE    content_ref;
    unsigned char content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    unsigned char content_inst_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN];
    uint32_t cmdc_property = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    RMD_LOG_INFO1(("content detail %u %u channel_handle %u  event_id %u",
        content_detail.content_id,content_detail.content_instance_id,channel_handle, event_id));

    memset(&event_ref, 0x0U, sizeof(CU_DVB_EVENT_REF));
    memset(&content_ref, 0x0U, sizeof(CU_CONTENT_REFERENCE));

    do
    {
        system_status = SYSTEMLOCATOR_GetStringProperty(
                                           content_detail.content_id,
                                           SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                           MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
                                           content_id);

        system_status = SYSTEMLOCATOR_GetStringProperty(
                                            content_detail.content_instance_id,
                                            SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                            MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN,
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
            RMD_LOG_ERROR(("Retrieving Service Id failed with status %u",system_status));
            break;
        }
        event_ref.service_id = (USHORT)cmdc_property;

        system_status = SYSTEMLOCATOR_GetIntegerProperty(
                                                        channel_handle,
                                                        SYSTEMLOCATOR_PROPID_I_TRANSPORT_STREAM_ID,
                                                        &cmdc_property);
        if(SYSTEMLOCATOR_STATUS_OK != system_status)
        {
            RMD_LOG_ERROR(("Retrieving Transport Id failed with status %u",system_status));
            break;
        }
        event_ref.transport_stream_id = (USHORT)cmdc_property;

        system_status = SYSTEMLOCATOR_GetIntegerProperty(
                                                        channel_handle,
                                                        SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID,
                                                        &cmdc_property);
        if(SYSTEMLOCATOR_STATUS_OK != system_status)
        {
            RMD_LOG_ERROR(("Retrieving Network Id failed with status %u",system_status));
            break;
        }
        event_ref.original_network_id = (USHORT)cmdc_property;

        event_ref.event_id = (uint16_t)event_id;
        content_ref.other_identifier    = (void *)&event_ref;

        *content_idenifier = (UBYTE *)
            DP_Malloc(sizeof(UBYTE) * DP_RMD_MAX_IDENTIFIER_LENGTH);
        if (NULL != *content_idenifier)
        {
            memset(*content_idenifier,
                    0x00,
                    sizeof(UBYTE) * DP_RMD_MAX_IDENTIFIER_LENGTH);

            status = CU_CreateContentIdentifier(
                                        CU_CONTENT_SOURCE_CMDC,
                                        CU_CONTENT_TYPE_LINEAR,
                                        (CU_CONTENT_REFERENCE*)&content_ref,
                                        *content_idenifier,
                                        DP_RMD_MAX_IDENTIFIER_LENGTH);
            if(OK != status)
            {
                DP_Free(*content_idenifier);
                *content_idenifier = NULL;

                RMD_LOG_ERROR(("Creating Content Identifier failed"));
                break;
            }

            RMD_LOG_INFO1(("Content Identifier for channel locator %s",*content_idenifier));
            mdm_status = DP_RMD_STATUS_OK;
        }
    }while(false);

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : createMaterialContentIdentifier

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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS createMaterialContentIdentifier(
                              SYSTEMLOCATOR_Handle  content_id_hdl,
                              SYSTEMLOCATOR_Handle  content_instance_id_hdl,
                              SYSTEMSTRING_Handle   other_identifier_hdl,
                              DP_RMD_DATA *         p_data)
{
    DP_RMD_STATUS           mdm_status = DP_RMD_STATUS_OK;
    RMD_CONTENT_DETAIL      content_detail = {SYSTEMLOCATOR_NULL_HANDLE, SYSTEMLOCATOR_NULL_HANDLE, NULL};
    CU_DVB_EVENT_REF        dvb_event_info;
    CU_CONTENT_TYPE         cu_content_type = CU_CONTENT_TYPE_INVALID;
    uint8_t*                other_id_str = NULL;
    char *                  start_ptr = NULL;
    UBYTE                   event_ref_params_read = 0;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    RMD_LOG_PARAMS(("content_id_hdl: 0x%X content_instance_id_hdl: 0x%X other_identifier_hdl: 0x%X",
                   content_id_hdl, content_instance_id_hdl, other_identifier_hdl));

    /* For Linked_PVOD & Alternate_PVOD the Content type is LINK else it should be VOD */
    if((DP_RMD_MATERIAL_CLASSIFICATION_TYPE_LINKED_PVOD ==
        p_data->request_data_ptr.material.classification_type) ||
      (DP_RMD_MATERIAL_CLASSIFICATION_TYPE_ALTERNATE_PVOD ==
        p_data->request_data_ptr.material.classification_type))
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
        if(DP_RMD_STATUS_OK == GetStringFromSystemString(other_identifier_hdl,
                                                             FALSE,
                                                             &other_id_str))
        {
            /* If Identifier contain the UPID string, then Parse the UPID_value */
            start_ptr = (char*)strstr((const char*)other_id_str,(const char*)RMD_MDA_CMDC_UPID_STRING);
            if(NULL == start_ptr)
            {
                /* If Identifier contains DVB string, then fill the dvb_event_info */
                start_ptr = (char*)strstr((const char*)other_id_str,(const char*)RMD_MDA_CMDC_DVB_STRING);
                if(NULL != start_ptr)
                {
                    /*lint -save -e734 */
                    event_ref_params_read =
                        sscanf((char *)start_ptr, RMD_MDA_CMDC_DVB_STRING "%hu.%hu.%hu.%hu",
                                &dvb_event_info.original_network_id,
                                &dvb_event_info.transport_stream_id,
                                &dvb_event_info.service_id,
                                &dvb_event_info.event_id);
                    if(RMD_MDA_CMDC_EVENT_REF_PARAMS == event_ref_params_read)
                    {
                        content_detail.other_identifier = (void *)&dvb_event_info;
                        cu_content_type                 = CU_CONTENT_TYPE_LINEAR;
                    }
                    /*lint -restore */
                }
                else
                {
                    RMD_LOG_ERROR(("other_id_str is format not proper, "
                        "other_id_str: %s", other_id_str));
                }
            }
            else
            {
                /* UPID value in otherIdentifier needs to be stored as string (earlier stored as integer)*/
                content_detail.other_identifier = (void *)start_ptr;
                cu_content_type                 = CU_CONTENT_TYPE_LINK;
            }

            DP_Free((void *)other_id_str);
            other_id_str = NULL;
        }
    }

    /* Fill the Content ID & Content Instace ID */
    content_detail.content_id           = content_id_hdl;
    content_detail.content_instance_id  = content_instance_id_hdl;

    if(DP_RMD_STATUS_OK != createContentIdentifierFromLocator(
                            cu_content_type,
                            (RMD_CONTENT_DETAIL*)&content_detail,
                            &p_data->request_data_ptr.material.content_identifier))
    {
        RMD_LOG_ERROR(("Failed to Create Content Identifier"));
    }

    /* Delete the Content ID Locator */
    if(SYSTEMLOCATOR_NULL_HANDLE != content_id_hdl)
    {
        if(SYSTEMLOCATOR_Delete(content_id_hdl) != SYSTEMLOCATOR_STATUS_OK)
        {
            RMD_LOG_ERROR(("SYSTEMLOCATOR_Delete failed for content id"));
        }
    }

    /* Delete the Content Instance ID Locator */
    if(SYSTEMLOCATOR_NULL_HANDLE != content_instance_id_hdl)
    {
        if(SYSTEMLOCATOR_Delete(content_instance_id_hdl) != SYSTEMLOCATOR_STATUS_OK)
        {
            RMD_LOG_ERROR(("SYSTEMLOCATOR_Delete failed for content_instance_id_hdl"));
        }
    }

    /* Destroy the Other Identifier System String */
    if(SYSTEMSTRING_NULL_HANDLE != other_identifier_hdl)
    {
        if(SYSTEMSTRING_Destroy(other_identifier_hdl) != SYSTEMSTRING_STATUS_OK)
        {
            RMD_LOG_ERROR(("SYSTEMSTRING_Destroy failed for other_identifier_hdl"));
        }
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : createSystemStringForLinearLocalIdentifier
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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS createSystemStringForLinearLocalIdentifier(
                              uint8_t *                 content_identifier,
                              SYSTEMSTRING_Handle *     content_string_handle)
{
    STATUS              status = ERROR;
    DP_RMD_STATUS       mdm_status = DP_RMD_STATUS_NOT_OK;
    DVB_EVENT_REF       event_ref = {0};
    uint8_t             other_identifier[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    /* Get Event Reference from the Content Identifier */
    status = CU_GetContentReference(
                                content_identifier,
                                CU_GET_REF_TYPE_EVENT_REF,
                                (uint8_t *)&event_ref,
                                sizeof(DVB_EVENT_REF));
    if(OK == status)
    {
        RMD_LOG_INFO1(("content_id %s", other_identifier));

        /* Create CMDC Broadcast Event ID format as dvb~dvb://AA.BB.CC.DD */
        sprintf((char *)other_identifier,"%s%04X.%04X.%04X.%04X",
                                      RMD_MDA_CMDC_DVB_STRING,event_ref.original_network_id,
                                      event_ref.transport_stream_id,
                                      event_ref.service_id,
                                      event_ref.event_id);

        RMD_LOG_INFO1(("other_identifier: %s",other_identifier));

        /* Create System String */
        if(SYSTEMSTRING_Create(other_identifier,
                                      (uint8_t)strlen((const char *)other_identifier),
                                      SYSTEMSTRING_ENCODING_UTF8,
                                      SYSTEMLANG_ANY,
                                      (bool)true,
                                      content_string_handle) != SYSTEMSTRING_STATUS_OK)
        {
            RMD_LOG_ERROR(("SYSTEMSTRING_Create failed"));
        }
        else
        {
            /* All is Well */
            mdm_status = DP_RMD_STATUS_OK;
        }
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return(mdm_status);
}


/*******************************************************************************
 *
 *  Function Name : createGenericSystemLocator
 *  Description   : Given a string, this function creates the locator with GENERIC
 *                  protocol, and sets the string property with string value.
 *
 *  Parameters    : [in]string_property_value - value to be set to string property.
 *                  [out]locator_handle - generated system-locator handle.
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - If able to create locator and set string
 *                  property.
 *                  DP_RMD_STATUS_NOT_OK - Otherwise.
 *
 ******************************************************************************/
static DP_RMD_STATUS createGenericSystemLocator(
                                uint8_t                 *string_property_value,
                                SYSTEMLOCATOR_Handle    *locator_handle
                               )
{
    DP_RMD_STATUS   ret_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS   sysloc_status = SYSTEMLOCATOR_STATUS_FAILED;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    sysloc_status = SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_GENERIC_ID,
                                              SYSTEMLOCATOR_TYPE_GENERIC_ID,
                                              locator_handle
                                             );
    if(SYSTEMLOCATOR_STATUS_OK == sysloc_status)
    {
        sysloc_status = SYSTEMLOCATOR_SetStringProperty(*locator_handle,
                                                        SYSTEMLOCATOR_PROPID_S_GENERIC_ID,
                                                        string_property_value
                                                       );
        if(SYSTEMLOCATOR_STATUS_OK == sysloc_status)
        {
            ret_status = DP_RMD_STATUS_OK;
        }
        else
        {
            SYSTEMLOCATOR_Delete(*locator_handle);
            *locator_handle = SYSTEMLOCATOR_NULL_HANDLE;

            RMD_LOG_ERROR(("SYSTEMLOCATOR_SetStringProperty failed, status = 0x%X",
                           sysloc_status));
        }
    }
    else
    {
        RMD_LOG_ERROR(("SYSTEMLOCATOR_CreateEmpty failed, status = 0x%X",
                       sysloc_status));
    }

    RMD_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/******************************************************************************
 *  Function Name : createContentLocatorFromContentIdentifier
 *****************************************************************************/
 /*!
 *  \brief           Creates and Return Sysetmlocator handles for the appropriate
 *                   content
 *
 *  \param[in]        content_type          - content type
 *  \param[in]        content_identifier    - content identifier
 *  \param[out]       content_handle        - content handle
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
static DP_RMD_STATUS createContentLocatorFromContentIdentifier(
                                    CU_GET_CONTENT_REF_TYPE content_type,
                                    uint8_t                 *content_identifier,
                                    SYSTEMLOCATOR_Handle    *content_handle
                                   )
{
    uint8_t             content_id[MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN] = {0};
    STATUS              cu_status = ERROR;
    DP_RMD_STATUS       int_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS       ret_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if((CU_GET_REF_TYPE_CONTENT_ID == content_type) ||
       (CU_GET_REF_TYPE_CONTENT_INST_ID == content_type)||
       (CU_GET_REF_TYPE_GROUP_ID == content_type)
       )
    {
        cu_status = CU_GetContentReference(content_identifier,
                                           content_type,
                                           content_id,
                                           MW_SERVICES_CONTENT_IDENTIFIER_MAX_LEN
                                          );
        if(OK == cu_status)
        {
            int_status = createGenericSystemLocator(content_id,
                                                    content_handle
                                                   );
            if(DP_RMD_STATUS_OK == int_status)
            {
                ret_status = DP_RMD_STATUS_OK;
            }
        }
        else
        {
            RMD_LOG_ERROR(("CU_GetContentReference failed, status = %d",
                           cu_status));
        }
    }

    RMD_LOG_FN_EXIT(ret_status);
    return(ret_status);
}


/*******************************************************************************
 *
 *  Function Name : registerWithCMDC
 *  Description   : This function initializes CMDC-C module and registers RMD
 *                  as one of the client to CMDC-C. RMD module uses the client
 *                  handle given by CMDC-C for further operations(e.g making
 *                  request to CMDC etc).
 *
 *  Parameters    : void
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_OK - when able to register with CMDC-C.
 *                  DP_RMD_STATUS_NOT_OK - otherwise.
 *
 ******************************************************************************/
static DP_RMD_STATUS registerWithCMDC(void)
{
    DP_RMD_STATUS   return_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS   cmdc_status = CMDC_API_STATUS_FAILED;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    cmdc_status = CMDC_API_PB_Init();
    if(CMDC_API_STATUS_OK == cmdc_status)
    {
        cmdc_status = CMDC_API_Register_Client(DP_RMD_COMPONENT_NAME,
                                               &f_cmdc_client_handle
                                              );
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            return_status = DP_RMD_STATUS_OK;
            RMD_LOG_INFO1(("RMD component is registered as client with CMDC-C"));
        }
        else
        {
            CMDC_API_PB_Terminate();
            RMD_LOG_FATAL(("CMDC_API_Register_Client failed, status = 0x%X", cmdc_status));
        }
    }
    else
    {
        RMD_LOG_FATAL(("CMDC_API_PB_Init failed, status = 0x%X", cmdc_status));
    }

    RMD_LOG_FN_EXIT(return_status);
    return return_status;
}

static DP_RMD_STATUS setRMDStringFilterParam(
                            CMDC_API_Request_Handle     request_handle,
                            CMDC_API_Filter_Params_t    cmdc_filter_param,
                            DP_RMD_FILTER_CONFIG_PARAMS *rmd_filter
                           )
{
    DP_RMD_STATUS           return_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS           system_status = SYSTEMSTRING_STATUS_FAILED;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMSTRING_Handle     sysstr_hndl = SYSTEMSTRING_NULL_HANDLE;
    CMDC_API_Filter_Info_t  cmdc_filter_info = {0};

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if((0U < rmd_filter->config_info.num_of_values) &&
       (NULL != rmd_filter->config_info.p_config_value) )
    {
        system_status = SYSTEMSTRING_CreateLong(
                            rmd_filter->config_info.p_config_value,
                            strlen(rmd_filter->config_info.p_config_value),
                            SYSTEMSTRING_ENCODING_UTF8,
                            SYSTEMLANG_ANY,
                            true,
                            &sysstr_hndl);
        if(SYSTEM_STATUS_IS_OK(system_status) && NULL != sysstr_hndl)
        {
            cmdc_filter_info.filter_param_id = cmdc_filter_param;
            cmdc_filter_info.num_of_values = 1U;
            cmdc_filter_info.value.str_handle = &sysstr_hndl;

            cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                    1U,
                                                    &cmdc_filter_info
                                                   );
            if(CMDC_API_STATUS_OK == cmdc_status)
            {
                return_status = DP_RMD_STATUS_OK;
                RMD_LOG_INFO1(("rmd_filter_type = %d, value = %s set with CMDC",
                               rmd_filter->filter_type,
                               rmd_filter->config_info.p_config_value));
            }
            else
            {
                RMD_LOG_ERROR(("CMDC_API_Set_FilterParams failed, status = 0x%X, "
                              "rmd_filter_type = %d",
                              cmdc_status, rmd_filter->filter_type));
            }
            if( NULL != sysstr_hndl )
            {
                SYSTEMSTRING_Destroy(sysstr_hndl);
            }
        }
    }
    else
    {
        RMD_LOG_ERROR(("Invalid config_info passed for rmd_filter_type = %d",
                        rmd_filter->filter_type));
    }

    RMD_LOG_FN_EXIT(return_status);
    return return_status;
}


static DP_RMD_STATUS setRMDSystemLocatorFilterParam(
                                    CMDC_API_Request_Handle     request_handle,
                                    DP_RMD_FILTER_CONFIG_PARAMS *rmd_filter)
{
    DP_RMD_STATUS           return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS           int_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    SYSTEMLOCATOR_Handle    sysloc_hndl = SYSTEMLOCATOR_NULL_HANDLE;
    CMDC_API_Filter_Info_t  cmdc_filter_info = {0};

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    int_status = createGenericSystemLocator(rmd_filter->config_info.p_config_value,
                                            &sysloc_hndl
                                           );
    if(DP_RMD_STATUS_OK == int_status)
    {
        cmdc_filter_info.filter_param_id = CMDC_API_FILTER_SYSLOC_PARENT_CLASSIFICATION_ID;
        cmdc_filter_info.num_of_values = 1U;
        cmdc_filter_info.value.sysloc_handle = &sysloc_hndl;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &cmdc_filter_info
                                               );
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            return_status = DP_RMD_STATUS_OK;
            RMD_LOG_INFO1(("rmd_filter_type = %d, value = %s set with CMDC",
                           rmd_filter->filter_type,
                           rmd_filter->config_info.p_config_value));
        }
        else
        {
            RMD_LOG_ERROR(("CMDC_API_Set_FilterParams failed, status = 0x%X, "
                           "rmd_filter_type = %d",
                           cmdc_status, rmd_filter->filter_type));
        }

        SYSTEMLOCATOR_Delete(sysloc_hndl);
    }

    RMD_LOG_FN_EXIT(return_status);
    return return_status;
}


static DP_RMD_STATUS setRMDUint32FilterParam(
                                CMDC_API_Request_Handle     request_handle,
                                CMDC_API_Filter_Params_t    cmdc_filter_param,
                                DP_RMD_FILTER_CONFIG_PARAMS *rmd_filter
                               )
{
    DP_RMD_STATUS           return_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  cmdc_filter_info = {0};

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if((0 < rmd_filter->config_info.num_of_values) &&
       (NULL != rmd_filter->config_info.p_config_value)
       )
    {

        cmdc_filter_info.filter_param_id = cmdc_filter_param;
        cmdc_filter_info.num_of_values = rmd_filter->config_info.num_of_values;
        cmdc_filter_info.value.int_value = (uint32_t *)rmd_filter->config_info.p_config_value;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &cmdc_filter_info
                                               );
        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            return_status = DP_RMD_STATUS_OK;
            RMD_LOG_INFO1(("rmd_filter_type = %d, value = %d set with CMDC",
                           rmd_filter->filter_type,
                           *((uint32_t *)rmd_filter->config_info.p_config_value)));
        }
        else
        {
            RMD_LOG_ERROR(("CMDC_API_Set_FilterParams failed, status = 0x%X, "
                          "rmd_filter_type = %d",
                          cmdc_status, rmd_filter->filter_type));
        }
    }
    else
    {
        RMD_LOG_ERROR(("Invalid config_info passed for rmd_filter_type = %d",
                        rmd_filter->filter_type));
    }

    RMD_LOG_FN_EXIT(return_status);
    return return_status;
}


static DP_RMD_STATUS setLinearContentFilterParam(
                                CMDC_API_Request_Handle          request_handle,
                                DP_RMD_FILTER_CONFIG_PARAMS *    rmd_filter,
                                DP_RMD_RETRIEVAL_TYPE       *rmd_retrieval_type)
{
    SYSTEMSTRING_Handle         linear_sys_string_hdl = SYSTEMSTRING_NULL_HANDLE;
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS               cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t      cmdc_filter_info = {0};
    DP_RMD_STATUS               mdm_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    *rmd_retrieval_type = DP_RMD_RETRIEVAL_TYPE_CONTENT_LIST;

    mdm_status = createSystemStringForLinearLocalIdentifier(
                                            (uint8_t *)rmd_filter->config_info.p_config_value,
                                            &linear_sys_string_hdl);

    if(DP_RMD_STATUS_OK == mdm_status)
    {
        cmdc_filter_info.filter_param_id = CMDC_API_FILTER_S_OTHER_IDENTIFIER;
        cmdc_filter_info.num_of_values = 1U;
        cmdc_filter_info.value.str_handle = &linear_sys_string_hdl;
        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                        1U,
                                                        &cmdc_filter_info
                                                        );

        if(CMDC_API_STATUS_OK == cmdc_status)
        {
            return_status = DP_RMD_STATUS_OK;
            RMD_LOG_INFO1(("rmd_filter_type = %d, value = %s set with CMDC",
                                    rmd_filter->filter_type,
                                    rmd_filter->config_info.p_config_value));
        }
        else
        {
                    RMD_LOG_ERROR(("CMDC_API_Set_FilterParams failed, status = 0x%X, "
                                   "rmd_filter_type = %d",
                                    cmdc_status, rmd_filter->filter_type));
        }

        (void)SYSTEMSTRING_Destroy(linear_sys_string_hdl);

    }
    else
    {
        RMD_LOG_ERROR(("Creating Content locator for Other Idetifier failed 0x%X", mdm_status));
    }

    RMD_LOG_FN_EXIT(return_status);
    return return_status;
}


static DP_RMD_STATUS setRMDContentIdentifierFilterParam(
                                CMDC_API_Request_Handle          request_handle,
                                DP_RMD_FILTER_CONFIG_PARAMS      *rmd_filter,
                                DP_RMD_RETRIEVAL_TYPE            *rmd_retrieval_type)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS               cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t      cmdc_filter_info = {0};
    STATUS                      status = ERROR;
    CU_CONTENT_TYPE             content_type = CU_CONTENT_TYPE_INVALID;
    CU_GET_CONTENT_REF_TYPE     content_ref_type = CU_GET_REF_TYPE_INVALID;
    CU_CONTENT_SOURCE           content_source = CU_CONTENT_SOURCE_INVALID;
    SYSTEMLOCATOR_Handle        system_locator_handle = SYSTEMLOCATOR_NULL_HANDLE;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    status = CU_GetContentType((uint8_t *)rmd_filter->config_info.p_config_value,&content_type);

    status |= CU_GetContentSource((uint8_t *)rmd_filter->config_info.p_config_value, &content_source);

    if (OK != status)
    {
        RMD_LOG_ERROR(("Error in getting content type or Source of locator 0x%X", status));
        return_status = DP_RMD_STATUS_NOT_OK;
    }
    else
    {
        RMD_LOG_INFO1(("Content type 0x%X, Content Source 0x%X",content_type,content_source));

        /* Based on the Content Source Type, the appropriate locator is created */
        if (CU_CONTENT_SOURCE_LOCAL == content_source)
        {
            content_ref_type = CU_GET_REF_TYPE_GROUP_ID;
        }
        else if (CU_CONTENT_SOURCE_CMDC == content_source)
        {
            content_ref_type = CU_GET_REF_TYPE_CONTENT_ID;
        }

        /* Create Content Locator for VOD Source Type */
        if( (CU_CONTENT_TYPE_VOD    == content_type) ||
            (CU_CONTENT_TYPE_GROUP  == content_type) ||
            ((CU_CONTENT_TYPE_LINEAR == content_type)&&(CU_CONTENT_SOURCE_CMDC == content_source)) )
        {
            /* Create Content ID Locator */
            return_status = createContentLocatorFromContentIdentifier(
                                                    content_ref_type,
                                                    (uint8_t *)rmd_filter->config_info.p_config_value,
                                                    &system_locator_handle);
            if(DP_RMD_STATUS_OK == return_status)
            {
                cmdc_filter_info.filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_ID;
                cmdc_filter_info.num_of_values = 1U;
                cmdc_filter_info.value.sysloc_handle = &system_locator_handle;

                cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                        1U,
                                                        &cmdc_filter_info
                                                       );
                if(CMDC_API_STATUS_OK == cmdc_status)
                {
                    return_status = DP_RMD_STATUS_OK;
                    RMD_LOG_INFO1(("rmd_filter_type = %d, value = %s set with CMDC",
                                   rmd_filter->filter_type,
                                   rmd_filter->config_info.p_config_value));
                }
                else
                {
                    RMD_LOG_ERROR(("CMDC_API_Set_FilterParams failed, status = 0x%X, "
                                  "rmd_filter_type = %d",
                                  cmdc_status, rmd_filter->filter_type));
                }

                SYSTEMLOCATOR_Delete(system_locator_handle);
            }
            else
            {
                RMD_LOG_ERROR(("Creating Content locator for Content Id failed 0x%X", return_status));
            }

            if (CU_CONTENT_SOURCE_CMDC == content_source)
            {
                content_ref_type = CU_GET_REF_TYPE_CONTENT_INST_ID;
            }
            /* Create Content Instance ID Locator */
            return_status = createContentLocatorFromContentIdentifier(
                                                    content_ref_type,
                                                    (uint8_t *)rmd_filter->config_info.p_config_value,
                                                    &system_locator_handle);
            if(DP_RMD_STATUS_OK == return_status)
            {
                cmdc_filter_info.filter_param_id = CMDC_API_FILTER_SYSLOC_CONTENT_INSTANCE_ID;
                cmdc_filter_info.num_of_values = 1U;
                cmdc_filter_info.value.sysloc_handle = &system_locator_handle;

                cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                        1U,
                                                        &cmdc_filter_info
                                                       );
                if(CMDC_API_STATUS_OK == cmdc_status)
                {
                    return_status = DP_RMD_STATUS_OK;
                    RMD_LOG_INFO1(("rmd_filter_type = %d, value = %s set with CMDC",
                                   rmd_filter->filter_type,
                                   rmd_filter->config_info.p_config_value));
                }
                else
                {
                    RMD_LOG_ERROR(("CMDC_API_Set_FilterParams failed, status = 0x%X, "
                                  "rmd_filter_type = %d",
                                  cmdc_status, rmd_filter->filter_type));
                }

                SYSTEMLOCATOR_Delete(system_locator_handle);
            }
            else
            {
                RMD_LOG_ERROR(("Creating Content locator for Content Instance Id failed 0x%X", return_status));
            }
        }
        /* Create Content Locator for LINEAR Source Type with Other Identifier*/
        else if(((CU_CONTENT_TYPE_LINEAR == content_type) && (CU_CONTENT_SOURCE_LOCAL == content_source))||
                ((CU_CONTENT_TYPE_LINK == content_type) && (CU_CONTENT_SOURCE_CMDC == content_source)))
        {
            return_status = setLinearContentFilterParam(request_handle,rmd_filter,rmd_retrieval_type);
        }

#if 0 /* Can be usefull in coming sprints */
        else if(CU_CONTENT_TYPE_LINK == content_type)
        {
            /* Create System String */
            mdm_status = MDM_MDA_CreateSysStringForLinkIdentifier(
                                                    (uint8_t *)p_filter_params[loop_index].config_info.p_config_value,
                                                    &link_sys_string_hdl);
            if(MDM_INT_STATUS_OK == mdm_status)
            {
                filter_values[num_filter_params].filter_type = API_MDM_FILTER_TYPE_OTHER_IDENTIFIER;
                filter_values[num_filter_params].config_info.type =  p_filter_params[loop_index].config_info.type;
                filter_values[num_filter_params].config_info.num_of_values = p_filter_params[loop_index].config_info.num_of_values;
                filter_values[num_filter_params].config_info.p_config_value = (void *)&link_sys_string_hdl;
                num_filter_params +=1;
            }
            else
            {
                RMD_LOG_ERROR(("Creating Content locator for Other Idetifier failed 0x%X", mdm_status));
            }
        }
#endif
        else
        {
            RMD_LOG_ERROR(("Invalid content type [0x%08X]", content_type));
            return_status = DP_RMD_STATUS_NOT_OK;
        }
    }

    RMD_LOG_FN_EXIT(return_status);
    return return_status;
}


static DP_RMD_STATUS setRMDLanguageFilterParam(
                                    CMDC_API_Request_Handle     request_handle,
                                    DP_RMD_FILTER_CONFIG_PARAMS *rmd_filter
                                    )
{
    DP_RMD_STATUS           return_status = DP_RMD_STATUS_NOT_OK;
    SYSTEMLANG_ISO639       language_handle = SYSTEMLANG_NONE;
    SYSTEM_STATUS           lang_status = SYSTEMLANG_STATUS_INVALIDPARAM;
    SYSTEM_STATUS           cmdc_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Filter_Info_t  filter_param = {0};

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    lang_status = SYSTEMLANG_MapIso639(
                        (uint8_t *)rmd_filter->config_info.p_config_value,
                        &language_handle);
    if (SYSTEMLANG_STATUS_OK == lang_status)
    {
        filter_param.filter_param_id = CMDC_API_FILTER_SYSLNG_LANGUAGE;
        filter_param.num_of_values = 1U;
        filter_param.value.syslang_handle = &language_handle;

        cmdc_status = CMDC_API_Set_FilterParams(request_handle,
                                                1U,
                                                &filter_param);
        if (CMDC_API_STATUS_OK == cmdc_status)
        {
            return_status = DP_RMD_STATUS_OK;
            RMD_LOG_INFO1(("language[%c%c%c] filter set with CMDC",
                            ((char *)rmd_filter->config_info.p_config_value)[0],
                            ((char *)rmd_filter->config_info.p_config_value)[1],
                            ((char *)rmd_filter->config_info.p_config_value)[2]));
        }
        else
        {
            RMD_LOG_ERROR(("CMDC_API_Set_FilterParams failed for "
                                "language filter, status = 0x%X", cmdc_status));
        }
    }
    else
    {
        RMD_LOG_ERROR(("SYSTEMLANG_MapIso639 failed, language[%c%c%c]",
                        ((char *)rmd_filter->config_info.p_config_value)[0],
                        ((char *)rmd_filter->config_info.p_config_value)[1],
                        ((char *)rmd_filter->config_info.p_config_value)[2]));
    }

    RMD_LOG_FN_EXIT(return_status);
    return return_status;
}


static DP_RMD_STATUS setRMDFilterParameters(
                                USHORT                      num_of_filters,
                                DP_RMD_FILTER_CONFIG_PARAMS *filter_params,
                                CMDC_API_Request_Handle     cmdc_req_hndl,
                                DP_RMD_RETRIEVAL_TYPE       *rmd_retrieval_type
                               )
{
    USHORT          loop_index = 0U;
    DP_RMD_STATUS   return_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    for(loop_index = 0U; loop_index < num_of_filters; loop_index++)
    {
        switch(filter_params[loop_index].filter_type)
        {
            case DP_RMD_FILTER_TYPE_REGION_ID:
            {
                return_status = setRMDStringFilterParam(cmdc_req_hndl,
                                                        CMDC_API_FILTER_S_REGION_ID,
                                                        &(filter_params[loop_index])
                                                       );
                break;
            }

            case DP_RMD_FILTER_TYPE_VERSION:
            {
                return_status = setRMDStringFilterParam(cmdc_req_hndl,
                                                        CMDC_API_FILTER_S_VERSION,
                                                        &(filter_params[loop_index])
                                                       );
                break;
            }

            case DP_RMD_FILTER_TYPE_CATALOGUE_ID:
            {
                return_status = setRMDStringFilterParam(cmdc_req_hndl,
                                                        CMDC_API_FILTER_S_CATALOGUE_ID,
                                                        &(filter_params[loop_index])
                                                       );
                break;
            }

            case DP_RMD_FILTER_TYPE_CLASSIFICATION_KEY:
            {
                return_status = setRMDStringFilterParam(cmdc_req_hndl,
                                                        CMDC_API_FILTER_S_CLASSIFICATION_KEY,
                                                        &(filter_params[loop_index])
                                                       );
                break;
            }

            case DP_RMD_FILTER_TYPE_CURRENCY:
            {
                return_status = setRMDStringFilterParam(cmdc_req_hndl,
                                                        CMDC_API_FILTER_S_CURRENCY,
                                                        &(filter_params[loop_index])
                                                       );
                break;
            }

            case DP_RMD_FILTER_TYPE_CLASSIFICATION_ID:
            {
                return_status = setRMDSystemLocatorFilterParam(cmdc_req_hndl,
                                                            &(filter_params[loop_index])
                                                           );
                break;
            }

            case DP_RMD_FILTER_TYPE_CONTENT_IDENTIFIER:
            {
                return_status = setRMDContentIdentifierFilterParam(
                                    cmdc_req_hndl,
                                    &(filter_params[loop_index]),
                                    rmd_retrieval_type);
                break;
            }

            case DP_RMD_FILTER_TYPE_OFFER_ID:
            {
                return_status = setRMDUint32FilterParam(
                                    cmdc_req_hndl,
                                    CMDC_API_FILTER_I_OFFER_ID,
                                    &(filter_params[loop_index]));
                break;
            }

            case DP_RMD_FILTER_TYPE_CA_SYSTEMID:
            {
                return_status = setRMDUint32FilterParam(
                                    cmdc_req_hndl,
                                    CMDC_API_FILTER_I_CA_SYSTEM_ID,
                                    &(filter_params[loop_index]));
                break;
            }

            case DP_RMD_FILTER_TYPE_LANGUAGE:
            {
                return_status = setRMDLanguageFilterParam(
                                    cmdc_req_hndl,
                                    &(filter_params[loop_index]));
                break;
            }

            case DP_RMD_FILTER_TYPE_CLASSIFICATION_TYPE:
            {
                return_status = setRMDUint32FilterParam(
                                    cmdc_req_hndl,
                                    CMDC_API_FILTER_I_CLASSIFICATION_TYPE,
                                    &(filter_params[loop_index]));
                break;
            }

            case DP_RMD_FILTER_TYPE_EXPAND_LEVELS:
            {
                return_status = setRMDUint32FilterParam(
                                    cmdc_req_hndl,
                                    CMDC_API_FILTER_I_EXPANDED,
                                    &(filter_params[loop_index]));
                break;
            }

            case DP_RMD_FILTER_TYPE_IS_PURCHASABLE:
            {
                return_status = setRMDUint32FilterParam(
                                    cmdc_req_hndl,
                                    CMDC_API_FILTER_B_IS_PURCHASABLE,
                                    &(filter_params[loop_index]));
                break;
            }

            default:
            {
                RMD_LOG_ERROR(("Unsupported/Invalid filter = %d is passed",
                               filter_params[loop_index].filter_type));
                break;
            }
        }
    }

    RMD_LOG_FN_EXIT(return_status);
    return return_status;
}


static void mapRMDRetrievalTypeToCMDCRetrievalType(
                    DP_RMD_RETRIEVAL_TYPE       rmd_retrieval_type,
                    CMDC_API_Retrieval_Type_t * cmdc_retrieval_type)
{
    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    switch(rmd_retrieval_type)
    {
        case DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL:
        {
            *cmdc_retrieval_type = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL;
            break;
        }

        case DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY:
        {
            *cmdc_retrieval_type = CMDC_API_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY;
            break;
        }

        case DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL:
        {
            *cmdc_retrieval_type = CMDC_API_RETRIEVAL_TYPE_CONTENT_DETAIL;
            break;
        }

        case DP_RMD_RETRIEVAL_TYPE_CONTENT_DELIVERY:
        {
            *cmdc_retrieval_type = CMDC_API_RETRIEVAL_TYPE_CONTENT_DELIVERY;
            break;
        }

        case DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER:
        {
            *cmdc_retrieval_type = CMDC_API_RETRIEVAL_TYPE_OFFER_PROPERTIES;
            break;
        }

        case DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER_LIST:
        {
            *cmdc_retrieval_type = CMDC_API_RETRIEVAL_TYPE_CONTENT_OFFER_LIST;
            break;
        }

        case DP_RMD_RETRIEVAL_TYPE_CATALOGUE_ID:
        {
            *cmdc_retrieval_type = CMDC_API_RETRIEVAL_TYPE_CATALOGUE;
            break;
        }

        case DP_RMD_RETRIEVAL_TYPE_CONTENT_LIST:
        {
            *cmdc_retrieval_type = CMDC_API_RETRIEVAL_TYPE_CONTENT_LIST;
            break;
        }

        default:
        {
            *cmdc_retrieval_type = CMDC_API_RETRIEVAL_TYPE_UNDEF;
            break;
        }
    }

    RMD_LOG_FN_EXIT(0);
    return;
}


/*******************************************************************************
 *
 *  Function Name : getMultiStringDataFromCMDC
 *  Description   : Given the CMDC-C object handle, and property id, this function
 *                  fetches particular string property present under an object.
 *                  Note that it is responsibilty of the caller to destroy the
 *                  string buffer using DP_Free().
 *  Parameters    : [in]object_handle - Object handle given by CMDC-C.
 *                  [in]cmdc_property_id - CMDC-C property ID.
 *                  [in]start_index - start index of the data.
 *                  [in]num_of_elements - number of string to be copied.
 *                  [in]prefix_dvb_utf8 - whether first byte of string prefixed
 *                      with DVB UTF8 character.
 *                  [in/out]string_buffer - valid double pointer to the string buffer.
 *  Changes       :
 *  Note          : Note that not all properties are returned from CMDC server.
 *                  It is treated as failure when tried to retrieve a property
 *                  which is not returned from server.
 *  Returns       : DP_RMD_STATUS_OK - If able to retrieve the property.
 *                  DP_RMD_STATUS_NOT_OK - Otherwise.
 *
 ******************************************************************************/
static DP_RMD_STATUS getMultiStringDataFromCMDC(
                                        CMDC_API_Object_Handle  object_handle,
                                        uint32_t                cmdc_property_id,
                                        uint32_t                start_index,
                                        uint32_t                num_of_elements,
                                        BOOLEAN                 prefix_dvb_utf8,
                                        uint8_t                 **string_buffer
                                       )
{
    uint32_t            data_indx = 0U;
    uint32_t            free_indx = 0U;
    SYSTEM_STATUS       system_status = SYSTEMSTRING_STATUS_FAILED;
    DP_RMD_STATUS       ret_status = DP_RMD_STATUS_NOT_OK;
    SYSTEMSTRING_Handle *sys_handle_ptr = SYSTEMSTRING_NULL_HANDLE;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    sys_handle_ptr = (SYSTEMSTRING_Handle *)DP_Malloc(num_of_elements * sizeof(SYSTEMSTRING_Handle));
    if(NULL != sys_handle_ptr)
    {
        memset(sys_handle_ptr, 0x00, (num_of_elements * sizeof(SYSTEMSTRING_Handle)));

        system_status = CMDC_API_Create_PropertyString(object_handle,
                                                       cmdc_property_id,
                                                       start_index,
                                                       &num_of_elements,
                                                       sys_handle_ptr
                                                      );
        if(CMDC_API_STATUS_OK == system_status)
        {
            for(data_indx = 0U; data_indx < num_of_elements; ++data_indx)
            {
                ret_status = GetStringFromSystemString(sys_handle_ptr[data_indx],
                                                       prefix_dvb_utf8,
                                                       &(string_buffer[data_indx])
                                                      );
                if(DP_RMD_STATUS_OK != ret_status)
                {
                    RMD_LOG_ERROR(("GetStringFromSystemString failed, status = 0x%X",
                                   ret_status));
                    break;
                }
            }

            if(DP_RMD_STATUS_OK != ret_status)
            {
                for(free_indx = 0U; free_indx <= data_indx; ++free_indx)
                {
                    if (NULL != string_buffer[free_indx])
                    {
                        DP_Free(string_buffer[free_indx]);
                        string_buffer[free_indx] = NULL;
                    }
                }
            }

            for(data_indx = 0U; data_indx < num_of_elements; ++data_indx)
            {
                if(SYSTEMSTRING_NULL_HANDLE != sys_handle_ptr[data_indx])
                {
                    SYSTEMSTRING_Destroy(sys_handle_ptr[data_indx]);
                    sys_handle_ptr[data_indx] = SYSTEMSTRING_NULL_HANDLE;
                }
            }
        }

        DP_Free(sys_handle_ptr);
    }
    else
    {
        RMD_LOG_ERROR(("DP_Malloc failed, requesting for %u bytes",
                       (num_of_elements * sizeof(SYSTEMSTRING_Handle))));
    }

    RMD_LOG_FN_EXIT(ret_status);
    return ret_status;
}


static DP_RMD_STATUS getClassificationIDFromCMDC(
                             CMDC_API_Object_Handle object_handle,
                             uint32_t               property_id,
                             UBYTE                  **string_ptr)
{
    DP_RMD_STATUS               return_status = DP_RMD_STATUS_NOT_OK;
    SYSTEMLOCATOR_Handle        temp_locator = SYSTEMLOCATOR_NULL_HANDLE;
    SYSTEMLOCATOR_Protocol      locator_protocol = SYSTEMLOCATOR_PROTOCOL_INVALID;
    SYSTEM_STATUS               system_status = SYSTEMLOCATOR_STATUS_FAILED;
    SYSTEMLOCATOR_Propid        prop_id = SYSTEMLOCATOR_PROP_ID_INVALID;
    uint32_t                    locator_size = 0U;
    uint32_t                    number_of_elements = 1U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    system_status = CMDC_API_Create_PropertyLocator(
                                       object_handle,
                                       property_id,
                                       0,
                                       &number_of_elements,
                                       &temp_locator);
    if (system_status == CMDC_API_STATUS_OK)
    {
        system_status = SYSTEMLOCATOR_GetProtocol(temp_locator, &locator_protocol);
        if (system_status == SYSTEMLOCATOR_STATUS_OK)
        {
            if (locator_protocol == SYSTEMLOCATOR_PROTOCOL_TVA)
            {
                prop_id = SYSTEMLOCATOR_PROPID_S_CRID_URI;
            }
            else if (locator_protocol == SYSTEMLOCATOR_PROTOCOL_URI)
            {
                prop_id = SYSTEMLOCATOR_PROPID_S_URI;
            }

            /* Need to find the proper size */
            system_status = SYSTEMLOCATOR_GetSize(temp_locator, &locator_size);
            if (system_status == SYSTEMLOCATOR_STATUS_OK)
            {
                *string_ptr = (UBYTE *)DP_Malloc(locator_size * sizeof(UBYTE));
                if (NULL != *string_ptr)
                {
                    memset(*string_ptr, 0x00, locator_size * sizeof(UBYTE));

                    system_status = SYSTEMLOCATOR_GetStringProperty(
                            temp_locator, prop_id, locator_size, *string_ptr);
                    if (system_status == SYSTEMLOCATOR_STATUS_OK)
                    {
                        return_status = DP_RMD_STATUS_OK;
                    }
                    else
                    {
                        DP_Free(*string_ptr);
                        *string_ptr = NULL;
                        RMD_LOG_ERROR(("SYSTEMLOCATOR_GetStringProperty failed, system_status = 0x%X",
                                       system_status));
                    }
                }
            }
        }
    }

    if(SYSTEMLOCATOR_NULL_HANDLE != temp_locator)
    {
        SYSTEMLOCATOR_Delete(temp_locator);
    }

    RMD_LOG_FN_EXIT(return_status);
    return return_status;
}


/*******************************************************************************
 *
 *  Function Name : GetStringFromSystemString
 *  Description   : Given the SYSTEMSTRING handle, this function retries the
 *                  plain string. String can be prfixed with DVB UTF8 one-byte
 *                  prefix if the caller wishes to.
 *  Parameters    : [in]system_string_hndl - SystemString handle.
 *                  [in]prefix_dvb_utf8 - whether first byte of string prefixed
 *                      with DVB UTF8 character.
 *                  [out]string_buffer - pointer to the string buffer.
 *  Changes       :
 *  Returns       : DP_RMD_STATUS_NOT_OK - If internal error occured.
 *                  DP_RMD_STATUS_OK - Otherwise.
 *
 ******************************************************************************/
static DP_RMD_STATUS GetStringFromSystemString(
                                        SYSTEMSTRING_Handle system_string_hndl,
                                        BOOLEAN             prefix_dvb_utf8,
                                        uint8_t             **string_buffer
                                       )
{
    uint8_t         prefix_len = 0U;
    uint8_t         *str_buf_ptr = NULL;
    uint32_t        byte_length = 0U;
    uint32_t        actual_length = 0U;
    DP_RMD_STATUS   ret_status = DP_RMD_STATUS_NOT_OK;
    SYSTEM_STATUS   sysstr_status = SYSTEMSTRING_STATUS_FAILED;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    sysstr_status = SYSTEMSTRING_GetByteLength(system_string_hndl,
                                               SYSTEMSTRING_ENCODING_UNCHANGED,
                                               &byte_length
                                              );

    if((SYSTEMSTRING_STATUS_OK == sysstr_status) &&
       (0U != byte_length)
      )
    {
        prefix_len = ((TRUE == prefix_dvb_utf8) ? DP_UTF8_PREFIX_LEN : DP_INVALID_PREFIX_LEN);

        /* allocating extra prefix byte, extra 1byte for NULL termination */
        str_buf_ptr = (uint8_t *)DP_Malloc(byte_length + prefix_len + 1U);
        if(NULL != str_buf_ptr)
        {
            memset(str_buf_ptr, 0x00, (byte_length + prefix_len + 1U));

            if(TRUE == prefix_dvb_utf8)
            {
                str_buf_ptr[0] = DP_UTF8_PREFIX;
            }

            sysstr_status = SYSTEMSTRING_GetBytes(system_string_hndl,
                                                  SYSTEMSTRING_ENCODING_UNCHANGED,
                                                  byte_length,
                                                  &actual_length,
                                                  str_buf_ptr + prefix_len
                                                 );
            if(SYSTEMSTRING_STATUS_OK == sysstr_status)
            {
                actual_length += prefix_len;
                *string_buffer = str_buf_ptr;
                ret_status =DP_RMD_STATUS_OK;
            }
            else
            {
                DP_Free(str_buf_ptr);
                RMD_LOG_ERROR(("SYSTEMSTRING_GetBytes failed, status = 0x%X",
                               sysstr_status));
            }
        }
        else
        {
            RMD_LOG_ERROR(("DP_Malloc failed, requesting for %u bytes",
                           (byte_length + prefix_len + 1U)));
        }
    }
    else
    {
        RMD_LOG_ERROR(("SYSTEMSTRING_GetByteLength failed, status = 0x%X, "
                       "system_string_hndl = 0x%X, byte_length = %u",
                       sysstr_status, system_string_hndl, byte_length));
    }

    RMD_LOG_FN_EXIT(ret_status);
    return ret_status;
}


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
DP_RMD_STATUS RMD_MDA_CMDC_RequestMetaData(
                                    DP_RMD_REQUEST_INFO_NODE    *request_node
                                   )
{
    DP_RMD_STATUS                       return_status = DP_RMD_STATUS_NOT_OK;
    DP_RMD_STATUS                       rmd_int_status = DP_RMD_STATUS_NOT_OK;
    CMDC_API_Request_Handle             cmdc_req_hndl = CMDC_API_INVALID_HANDLE;
    CMDC_API_Retrieval_Type_t           cmdc_retrieval_type = CMDC_API_RETRIEVAL_TYPE_UNDEF;
    CMDC_API_Request_Config_Params_t    cmdc_config_params = {0};
    DP_RMD_REQUEST_CONFIG_PARAMS        *rmd_config_info = NULL;
    CMDC_API_PropertyCollection_Handle  property_collection_handle = CMDC_API_INVALID_PROPERTY_COLLECTION_HANDLE;
    DP_RMD_RETRIEVAL_TYPE               retrieval_type = DP_RMD_RETRIEVAL_TYPE_UNDEF;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    rmd_config_info = &(request_node->config_params.config_details.request_params);

    retrieval_type = rmd_config_info->retrieval_type;
    CMDC_API_Create_RequestHandle(f_cmdc_client_handle,&cmdc_req_hndl);

    request_node->agent_request_handle = cmdc_req_hndl;

    setRMDFilterParameters(request_node->num_of_filters,
                           request_node->filter_params,
                           cmdc_req_hndl,
                           &retrieval_type
                          );

    mapRMDRetrievalTypeToCMDCRetrievalType(retrieval_type,&cmdc_retrieval_type);
    cmdc_config_params.reqId = cmdc_retrieval_type;

    if (NULL != rmd_config_info->metadata_node)
    {
        if (DP_RMD_RETRIEVAL_SOURCE_UNDEF == rmd_config_info->metadata_node->mdm_ret_src)
        {
            if (rmd_config_info->metadata_node->num_of_metadata_properties > 0)
            {
                /* Create Meta Data Request with CMDC */
                rmd_int_status = createMetadataSetForCMDC(
                                             rmd_config_info->metadata_node->num_of_metadata_properties,
                                             rmd_config_info->metadata_node->metadata_property_list,
                                             &rmd_config_info->metadata_node->property_collection_handle);
                if(DP_RMD_STATUS_OK != rmd_int_status)
                {
                    RMD_LOG_ERROR(("Creating Metadata set with CMDC failed"));
                }
                else
                {
                    /* Updating the source to reuse next time */
                    rmd_config_info->metadata_node->mdm_ret_src = DP_RMD_RETRIEVAL_SOURCE_CMDC;
                }
            }
        }

        if (DP_RMD_RETRIEVAL_SOURCE_CMDC == rmd_config_info->metadata_node->mdm_ret_src)
        {
            RMD_LOG_INFO1(("property_collection_handle[%d]",
                rmd_config_info->metadata_node->property_collection_handle));

            property_collection_handle = (CMDC_API_PropertyCollection_Handle)
                        rmd_config_info->metadata_node->property_collection_handle;
        }
        else
        {
            RMD_LOG_ERROR(("Source[%d] not handled",
                    rmd_config_info->metadata_node->mdm_ret_src));
        }
    }

    cmdc_config_params.prop_collection_handle = property_collection_handle;
    cmdc_config_params.prop_set_id = NULL;
    cmdc_config_params.user_tag = request_node->response_handle;
    /* 4K IPMC added: To support retrieving offer payload/fecm for linear events */
    if(rmd_config_info->my_cmdc_callback == NULL)
    {
        RMD_LOG_INFO1(("RMD_MDA_CMDC_RequestMetaData(): rmd_config_info->my_cmdc_callback is NULL. so setting callback to CMDCResponseCallback"));
        cmdc_config_params.callback = CMDCResponseCallback;
    }
    else
    {
        RMD_LOG_INFO1(("RMD_MDA_CMDC_RequestMetaData(): rmd_config_info->my_cmdc_callback is NOT NULL. so setting callback to rmd_config_info->my_cmdc_callback: NewCMDCResponseCallback"));
        cmdc_config_params.callback = rmd_config_info->my_cmdc_callback;
    }
    /* 4K IPMC added: To support retrieving offer payload/fecm for linear events */

    CMDC_API_Configure_Request(cmdc_req_hndl,
                               CMDC_API_REQUEST_CONFIG_PARAMS,
                               &cmdc_config_params
                              );

    CMDC_API_Perform_Request(cmdc_req_hndl);

    return_status = DP_RMD_STATUS_OK;

    RMD_LOG_FN_EXIT(return_status);
    return return_status;
}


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
DP_RMD_STATUS RMD_MDA_CMDCAgentInit(void)
{
    DP_RMD_STATUS   return_status = DP_RMD_STATUS_NOT_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    return_status = registerWithCMDC();
    if(DP_RMD_STATUS_OK == return_status)
    {
        mapRMDPropertiesToCMDC();
    }

    RMD_LOG_FN_EXIT(return_status);
    return return_status;
}


/*******************************************************************************
 *
 *  Function Name : RMD_MDA_CMDC_GetStringDataFromCMDC
 *  Description   : Given the CMDC-C object handle, and property id, this function
 *                  fetches particular string property present under an object.
 *                  Note that it is responsibilty of the caller to destroy the
 *                  string buffer using DP_Free().
 *  Parameters    : [in]object_handle - Object handle given by CMDC-C.
 *                  [in]cmdc_property_id - CMDC-C property ID.
 *                  [in]prefix_dvb_utf8 - whether first byte of string prefixed
 *                      with DVB UTF8 character.
 *                  [out]string_buffer - pointer to the string buffer.
 *  Changes       :
 *  Note          : Note that not all properties are returned from CMDC server.
 *                  It is treated as failure when tried to retrieve a property
 *                  which is not returned from server.
 *  Returns       : DP_RMD_STATUS_OK - If able to retrieve the property.
 *                  DP_RMD_STATUS_NOT_OK - Otherwise.
 *
 ******************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_GetStringDataFromCMDC(
                                        CMDC_API_Object_Handle  object_handle,
                                        uint32_t                cmdc_property_id,
                                        BOOLEAN                 prefix_dvb_utf8,
                                        uint8_t                 **string_buffer
                                       )
{
    uint32_t            num_elements = 1U;
    SYSTEM_STATUS       system_status = SYSTEMSTRING_STATUS_FAILED;
    DP_RMD_STATUS       ret_status = DP_RMD_STATUS_NOT_OK;
    SYSTEMSTRING_Handle system_string_hndl = SYSTEMSTRING_NULL_HANDLE;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    system_status = CMDC_API_Create_PropertyString(object_handle,
                                         cmdc_property_id,
                                         0U,
                                         &num_elements,
                                         &system_string_hndl
                                        );
    if((CMDC_API_STATUS_OK == system_status) &&
       (SYSTEMSTRING_NULL_HANDLE != system_string_hndl)
       )
    {
        ret_status = GetStringFromSystemString(system_string_hndl,
                                               prefix_dvb_utf8,
                                               string_buffer
                                              );
        if(DP_RMD_STATUS_OK != ret_status)
        {
            RMD_LOG_ERROR(("GetStringFromSystemString failed, status = 0x%X",
                           ret_status));
        }

        SYSTEMSTRING_Destroy(system_string_hndl);
    }

    RMD_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/*******************************************************************************
 *
 *  Function Name : RMD_MDA_CMDC_GetStringDataFromCMDCToBuffer
 *  Description   : Given the CMDC-C object handle, and property id, this function
 *                  fetches particular string property present under an object.
 *                  Note that this API is litte different from RMD_MDA_CMDC_GetStringDataFromCMDC
 *                  where the former API, allocates the string buffer and returns
 *                  the pointer, and this API just copies the data into caller
 *                  supplied buffer.
 *  Parameters    : [in]object_handle - Object handle given by CMDC-C.
 *                  [in]cmdc_property_id - CMDC-C property ID.
 *                  [in-out]string_buffer - caller supplied buffer.
 *                  [in]buffer_size - size of the string buffer.
 *                  [out]actual_len - number of bytes copied.
 *  Changes       :
 *  Note          : Not all properties under an object are returned from CMDC
 *                  server. It is not treated as failure when tried to retrieve
 *                  a property which is not returned from server. String buffer
 *                  will be pointing to NULL in that case.
 *  Returns       : DP_RMD_STATUS_NOT_OK - If internal error occured.
 *                  DP_RMD_STATUS_OK - Otherwise.
 *
 ******************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_GetStringDataFromCMDCToBuffer(
                                        CMDC_API_Object_Handle  object_handle,
                                        uint32_t                cmdc_property_id,
                                        uint8_t                 *string_buffer,
                                        uint32_t                buffer_size,
                                        uint32_t                *actual_len
                                       )
{
    uint32_t            num_elements = 1U;
    SYSTEM_STATUS       system_status = SYSTEMSTRING_STATUS_FAILED;
    DP_RMD_STATUS       ret_status = DP_RMD_STATUS_NOT_OK;
    SYSTEMSTRING_Handle system_string_hndl = SYSTEMSTRING_NULL_HANDLE;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    system_status = CMDC_API_Create_PropertyString(object_handle,
                                         cmdc_property_id,
                                         0U,
                                         &num_elements,
                                         &system_string_hndl
                                        );
    if((CMDC_API_STATUS_OK == system_status) &&
       (SYSTEMSTRING_NULL_HANDLE != system_string_hndl)
       )
    {
        memset(string_buffer, 0x00, buffer_size);

        system_status = SYSTEMSTRING_GetBytes(system_string_hndl,
                                              SYSTEMSTRING_ENCODING_UNCHANGED,
                                              buffer_size,
                                              actual_len,
                                              string_buffer
                                             );
        if(SYSTEMSTRING_STATUS_OK == system_status)
        {
            ret_status = DP_RMD_STATUS_OK;
        }
        else
        {
            RMD_LOG_ERROR(("SYSTEMSTRING_GetBytes failed, system_status = 0x%X",
                           system_status));
        }

        SYSTEMSTRING_Destroy(system_string_hndl);
    }

    RMD_LOG_FN_EXIT(ret_status);
    return ret_status;
}


/******************************************************************************
 *  Function Name : RMD_MDA_CMDC_RetrieveAssetObjectCount
 *****************************************************************************/
 /*!
 *  \brief            Retrieves the Asset Object Count for the appropriate request type
 *
 *  \param[in]        cm_session_handle - CM Session handle
 *
 *  \param[in]        client_src_handle - Unique handle returned bt MDA once the index
 *                                          data was requested and available
 *
 *  \param[out]       num_of_objects    - Number of Object Handles.
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_RetrieveAssetObjectCount(
                                                DP_RMD_Object_Handle         object_handle,
                                                DP_RMD_RETRIEVAL_TYPE        metadata_retrieval_type,
                                                DP_RMD_METADATA_PROPERTIES   metadata_prop_type,
                                                uint32_t                     *p_num_objects)
{
    DP_RMD_STATUS           mdm_status = DP_RMD_STATUS_OK;
    SYSTEM_STATUS           system_status = CMDC_API_STATUS_FAILED;
    CMDC_API_Object_Handle  ext_metadata_hdl = CMDC_API_INVALID_HANDLE;
    uint32_t                cmdc_property_id = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if(DP_RMD_METADATA_BASE_CONTENT_DATA == metadata_prop_type)
        {
            cmdc_property_id = CMDC_API_PROPERTY_CONTENT_OBJECT;
        }
        else
        {
            if(metadata_prop_type <= (DP_RMD_METADATA_PROPERTIES)f_total_individual_prop)
            {
                if(DP_RMD_METADATA_RELATED_MATERIAL_LIST == metadata_prop_type)
                {
                    if((DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL == metadata_retrieval_type) ||
                        (DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == metadata_retrieval_type))
                    {
                        cmdc_property_id = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_RELATED_MATERIAL;
                    }
                    else if(DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == metadata_retrieval_type)
                    {
                        /* By default Content Material List is mapped to CMDC property */
                        cmdc_property_id = f_mdm_prop_mapped_cmdc_prop[metadata_prop_type];
                    }
                    else
                    {
                        /* To avoid PC Lint */
                    }
                }
                else if(DP_RMD_METADATA_MEDIA_INFO_LIST == metadata_prop_type)
                {
                    if((DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL == metadata_retrieval_type) ||
                        (DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == metadata_retrieval_type))
                    {
                        cmdc_property_id = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_MEDIA;
                    }
                    else if ((DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER_LIST == metadata_retrieval_type) ||
                            (DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER == metadata_retrieval_type))
                    {
                        cmdc_property_id = CMDC_API_PROPERTY_OFFER_OBJECT_MEDIA;
                    }
                    else if(DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == metadata_retrieval_type)
                    {
                        /* By default Content Media List is mapped to CMDC property */
                        cmdc_property_id = f_mdm_prop_mapped_cmdc_prop[metadata_prop_type];
                    }
                    else
                    {
                        RMD_LOG_ERROR(("Retrieval Type not valid 0x%X",metadata_retrieval_type));
                    }
                }
/* 4K IPMC added: To support retrieving offer payload/fecm for linear events */
                else if(DP_RMD_METADATA_OFFER_ID_LIST == metadata_prop_type)
                {
                    if(DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == metadata_retrieval_type)
                    {
                        cmdc_property_id = CMDC_API_PROPERTY_CONTENT_OBJECT;
                    }
                }
                else if(DP_RMD_METADATA_LINEAR_OFFER_FECM == metadata_prop_type)
                {
                    if(DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER == metadata_retrieval_type)
                    {
                        cmdc_property_id = CMDC_API_PROPERTY_LINEAR_OFFER_OBJECT;
                    }
                }
/* 4K IPMC added: To support retrieving offer payload/fecm for linear events */
                else
                {
                    cmdc_property_id = f_mdm_prop_mapped_cmdc_prop[metadata_prop_type];

                    /*
                     * For EXTENDED_DESCRIPTION, need to pass the actual count of number of
                     * Extended Dscription count.
                     * As per new requirement, Extended Dscription wont come as a Array of
                     * Description. Previously CMDC was giving total number of KEY-VALUE pairs &
                     * those many num or object Handles.
                     * Now, only one handle come for Extended Dscription
                     */
                    if(CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_DESCRIPTION == cmdc_property_id)
                    {
                        /* Get Property Count */
                    system_status = CMDC_API_Get_PropertyCount(object_handle,
                                                      cmdc_property_id,
                                                                p_num_objects);
                        if(CMDC_API_STATUS_OK == system_status)
                        {
                            /*
                             * If p_num_objects is non_zero, request to get
                             * Property Object Handle for EXTENDED_DESCRIPTION
                             */
                        if(0U != *p_num_objects)
                            {
                                /* Get Property Object Handle */
                            if(CMDC_API_STATUS_OK == CMDC_API_Get_PropertyObject(object_handle,
                                                            cmdc_property_id,
                                                            0, /* Always this will be Zero */
                                                                                    p_num_objects,
                                                            &ext_metadata_hdl))
                                {
                                    /* To retrive the Actual count of KEY-VALUE Pair */
                                object_handle       = ext_metadata_hdl;
                                    cmdc_property_id        = CMDC_API_PROPERTY_EXTENDED_DESCRIPTION_S_KEY;
                                }
                                else
                                {
                                    RMD_LOG_ERROR(("Get Property objects Failed for EXT_DESC"));
                                    mdm_status = DP_RMD_STATUS_NOT_OK;
                                }
                            }
                        }
                        else
                        {
                            RMD_LOG_ERROR(("Get Property Count Failed"));
                            mdm_status = DP_RMD_STATUS_NOT_OK;
                        }
                    }
                }
            }
            else
            {
                RMD_LOG_ERROR(("Property Not Handled 0x%X",metadata_prop_type));
                mdm_status = DP_RMD_STATUS_NOT_OK;
            }
        }
    /*
     * If status is OK but, & num_of_objects value ZERO for EXTENDED_DESCRIPTION,
     * no need to request to GetPropertyCount.
     */
    if((DP_RMD_STATUS_OK == mdm_status) &&
      (CMDC_API_PROPERTY_CONTENT_OBJECT_EXTENDED_DESCRIPTION != cmdc_property_id))
    {
        system_status = CMDC_API_Get_PropertyCount(object_handle,cmdc_property_id,
                                                                      p_num_objects);
        if(CMDC_API_STATUS_OK != system_status)
        {
            mdm_status = DP_RMD_STATUS_NOT_OK;
            RMD_LOG_ERROR(("Retrieving Number of  property objects Failed"));
        }
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}


/******************************************************************************
 *  Function Name : RMD_MDA_CMDC_RetrieveAssetObjectHandles
 *****************************************************************************/
 /*!
 *  \brief            Retrieves the Asset Object Handles for the appropriate
 *                     Object Handle.
 *
 *  \param[in]        cm_session_handle    - CM Session handle
 *  \param[out]        p_num_handle_requested - Number ot Handles filled by
 *                                              the CMDC Source.
 *  \param[out]        p_metadata_sub_handle - Pointer to the List of Metadata
 *                                              Sub-Handles.
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_RetrieveAssetObjectHandles(
                                                        DP_RMD_Object_Handle         object_handle,
                                                        DP_RMD_RETRIEVAL_TYPE        metadata_retrieval_type,
                                                        DP_RMD_METADATA_PROPERTIES   metadata_sub_property,
                                                        uint32_t                      start_index,
                                                        uint32_t                    *p_num_handle_requested,
                                                        DP_RMD_Object_Handle       *p_metadata_sub_handle)
{
    DP_RMD_STATUS   mdm_status = DP_RMD_STATUS_OK;
    SYSTEM_STATUS   system_status = CMDC_API_STATUS_FAILED;
    uint32_t        cmdc_property_id = 0U;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    /*
     * For RMD CMDC cases need to use the actual Object handle & other than RMD,
     * need to use asset_info_ptr response_handle
     */

    if(DP_RMD_METADATA_BASE_CONTENT_DATA == metadata_sub_property)
    {
        cmdc_property_id = CMDC_API_PROPERTY_CONTENT_OBJECT;
    }
    else
    {
        if(metadata_sub_property <= (DP_RMD_METADATA_PROPERTIES)f_total_individual_prop)
        {
            if(DP_RMD_METADATA_RELATED_MATERIAL_LIST == metadata_sub_property)
            {
                if((DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL == metadata_retrieval_type) ||
                    (DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == metadata_retrieval_type))
                {
                    cmdc_property_id = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_RELATED_MATERIAL;
                }
                else if(DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == metadata_retrieval_type)
                {
                    /* By default Content Material List is mapped to CMDC property */
                    cmdc_property_id = f_mdm_prop_mapped_cmdc_prop[metadata_sub_property];
                }
                else
                {
                    /* To avoid PC Lint */
                }
            }
            else if(DP_RMD_METADATA_MEDIA_INFO_LIST == metadata_sub_property)
            {
                if((DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_DETAIL == metadata_retrieval_type) ||
                    (DP_RMD_RETRIEVAL_TYPE_CLASSIFICATION_HIERARCHY == metadata_retrieval_type))
                {
                    cmdc_property_id = CMDC_API_PROPERTY_CLASSIFICATION_OBJECT_MEDIA;
                }
                else if ((DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER_LIST == metadata_retrieval_type) ||
                        (DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER == metadata_retrieval_type))
                {
                    cmdc_property_id = CMDC_API_PROPERTY_OFFER_OBJECT_MEDIA;
                }
                else if(DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == metadata_retrieval_type)
                {
                    /* By default Content Media List is mapped to CMDC property */
                    cmdc_property_id = f_mdm_prop_mapped_cmdc_prop[metadata_sub_property];
                }
                else
                {
                    RMD_LOG_ERROR(("Invalid Retrieval Type %u",metadata_retrieval_type));
                }
            }
/* 4K IPMC added: Start: To support retrieving offer payload/fecm for linear events */
            else if(DP_RMD_METADATA_OFFER_ID_LIST == metadata_sub_property)
            {
                    if(DP_RMD_RETRIEVAL_TYPE_CONTENT_DETAIL == metadata_retrieval_type)
                    {
                        cmdc_property_id = CMDC_API_PROPERTY_CONTENT_OBJECT;
                    }
            }
            else if(DP_RMD_METADATA_LINEAR_OFFER_FECM == metadata_sub_property)
            {
                if(DP_RMD_RETRIEVAL_TYPE_CONTENT_OFFER == metadata_retrieval_type)
                {
                    cmdc_property_id = CMDC_API_PROPERTY_LINEAR_OFFER_OBJECT;
                }
            }
/* 4K IPMC added: End: To support retrieving offer payload/fecm for linear events */
            else
            {
                    cmdc_property_id = f_mdm_prop_mapped_cmdc_prop[metadata_sub_property];
            }
        }
        else
        {
            RMD_LOG_ERROR(("Property Not Handled 0x%X",metadata_sub_property));
            mdm_status = DP_RMD_STATUS_NOT_OK;
        }
    }

    if(DP_RMD_STATUS_OK == mdm_status)
    {
        system_status = CMDC_API_Get_PropertyObject(object_handle,
                                    cmdc_property_id,
                                    start_index,
                                    p_num_handle_requested,
                                    (CMDC_API_Object_Handle *)p_metadata_sub_handle);
        if(CMDC_API_STATUS_OK != system_status)
        {
            mdm_status = DP_RMD_STATUS_NOT_OK;
            RMD_LOG_ERROR(("Retrieving Subhandle for the dataset Failed for metadata_retrieval_type: %d metadata_sub_property: %d cmdc_property_id: %d",
                metadata_retrieval_type, metadata_sub_property, cmdc_property_id));
        }
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}


/******************************************************************************
 *  Function Name : RMD_MDA_CMDC_RetrieveMetadata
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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_RetrieveMetadata(
                            RMD_MDA_IN_METADATA_RETRIEVAL_INFO * retrieval_info
                           )
{
    DP_RMD_STATUS               mdm_status = DP_RMD_STATUS_NOT_OK;
    uint32_t                    cmdc_metadata_property;
    DP_RMD_METADATA_PROPERTIES  mdm_total_properties;
    DP_RMD_DATA *               p_data = retrieval_info->p_req_metadata;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    mdm_total_properties = (DP_RMD_METADATA_PROPERTIES)f_total_individual_prop;

    if(p_data->metadata_property_type <= (DP_RMD_METADATA_PROPERTIES)f_total_individual_prop)
    {

        switch(p_data->metadata_property_type)
        {
            case DP_RMD_METADATA_BASE_CONTENT_DATA:
            {
                mdm_status = getBaseContentDataFromCMDC(
                                                       retrieval_info->p_object_handle,
                                                       retrieval_info->start_index,
                                                       retrieval_info->num_of_elements,
                                                       p_data);
            }
            break;

            case DP_RMD_METADATA_DRM_FLAGS:
            {
                mdm_status = getContentDrmMetaDataFromCMDC(
                                                        retrieval_info->p_object_handle,
                                                        retrieval_info->start_index,
                                                        retrieval_info->num_of_elements,
                                                       p_data);
            }
            break;

            case DP_RMD_METADATA_OFFER_DRM_FLAGS:
            {
                mdm_status = getOfferDrmMetaDataFromCMDC(
                                                        retrieval_info->p_object_handle,
                                                        retrieval_info->start_index,
                                                        retrieval_info->num_of_elements,
                                                       p_data);
            }
            break;

            case DP_RMD_METADATA_MEDIA_INFO_LIST:
            case DP_RMD_METADATA_CREDIT_MEDIALIST:
            {
                mdm_status = getMediaDataFromCMDC(
                                                retrieval_info->p_object_handle,
                                                retrieval_info->start_index,
                                                retrieval_info->num_of_elements,
                                                       p_data);
            }
            break;

            case DP_RMD_METADATA_CREDITLIST:
            {
                mdm_status = getCreditMetadataFromCMDC(
                                                    retrieval_info->p_object_handle,
                                                    retrieval_info->start_index,
                                                    retrieval_info->num_of_elements,
                                                       p_data);
            }
            break;

            case DP_RMD_METADATA_CONTENT_INSTANCE_DELIVERY:
            {
                RMD_MDA_CMDC_GetContentInstanceDeliveryData(
                                            retrieval_info->p_object_handle,
                                            retrieval_info->start_index,
                                            retrieval_info->num_of_elements,
                                            p_data
                                           );
                mdm_status = DP_RMD_STATUS_OK;
            }
            break;

            case DP_RMD_METADATA_BASE_OFFER:
            {
                mdm_status = getBaseOfferMetadataFromCMDC(
                                    retrieval_info->p_object_handle,
                                    retrieval_info->start_index,
                                    retrieval_info->num_of_elements,
                                    p_data);
            }
            break;

            case DP_RMD_METADATA_BASE_CLASSIFICATION:
            case DP_RMD_METADATA_CLASSIFICATION_OBJECT:
            {
                mdm_status = getBaseClassificationMetadataFromCMDC(
                                    retrieval_info->p_object_handle,
                                    retrieval_info->start_index,
                                    retrieval_info->num_of_elements,
                                    p_data);
            }
            break;

            case DP_RMD_METADATA_RELATED_MATERIAL_LIST:
            {
                mdm_status = getMaterialMetadataFromCMDC(
                                    retrieval_info->p_object_handle,
                                    retrieval_info->start_index,
                                    retrieval_info->num_of_elements,
                                    p_data);
            }
            break;

            case DP_RMD_METADATA_CATALOGUE_ID:
            {
                cmdc_metadata_property =
                        f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];

                mdm_status = getCatalogueMetaDataFromCMDC(cmdc_metadata_property,
                                                            retrieval_info->p_object_handle,
                                                            retrieval_info->start_index,
                                                            retrieval_info->num_of_elements,
                                                       p_data);
            }
            break;

            case DP_RMD_METADATA_AWARDS_LIST:
            case DP_RMD_METADATA_CRITICS_REVIEW_LIST:
            case DP_RMD_METADATA_KEYWORDS_LIST:
            case DP_RMD_METADATA_AUDIO_LANG_LIST:
            case DP_RMD_METADATA_SUBTITLE_LANG_LIST:
            case DP_RMD_METADATA_CONTENT_CLASSIFICATION_KEYS:
            {
                if(p_data->metadata_property_type <= mdm_total_properties)
                {
                    cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];
                    mdm_status = getMetadataListFromCMDC(
                                                           cmdc_metadata_property,
                                                    retrieval_info->p_object_handle,
                                                    retrieval_info->start_index,
                                                    retrieval_info->num_of_elements,
                                                           p_data);
                }
            }
            break;

            case DP_RMD_METADATA_CONTENT_ID_EXPIRY:
            case DP_RMD_METADATA_SERIES_ID_EXPIRY:
            {
                if(p_data->metadata_property_type <= mdm_total_properties)
                {
                    cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];
                    mdm_status = get64BitMetaDataFromCMDC(
                                                           cmdc_metadata_property,
                                                        retrieval_info->p_object_handle,
                                                        retrieval_info->start_index,
                                                        retrieval_info->num_of_elements,
                                                           p_data);
                }
            }
            break;

            case DP_RMD_METADATA_GENRE_LIST:
            {
                if(p_data->metadata_property_type <= mdm_total_properties)
                {
                    cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];

                    mdm_status = getGenreMetaDataFromCMDC(
                                                        retrieval_info->p_object_handle,
                                                        retrieval_info->start_index,
                                                        retrieval_info->num_of_elements,
                                                                   p_data);
                }
            }
            break;

/* 4K IPMC added: To support retrieving offer payload/fecm for linear events */
            case DP_RMD_METADATA_OFFER_ID_LIST:
            {
                if(p_data->metadata_property_type <= mdm_total_properties)
                {
                    cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];

                    mdm_status = getOfferIdMetaDataFromCMDC(
                                                        retrieval_info->p_object_handle,
                                                        retrieval_info->start_index,
                                                        retrieval_info->num_of_elements,
                                                                   p_data);
                }
            }
            break;
/* 4K IPMC added: To support retrieving offer payload/fecm for linear events */

            case DP_RMD_METADATA_EXTENDED_DESCRIPTION:
            {
                if(p_data->metadata_property_type <= mdm_total_properties)
                {
                    cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];

                    mdm_status = getExtendedDescMetaDataFromCMDC(
                                                            retrieval_info->p_object_handle,
                                                            retrieval_info->start_index,
                                                            retrieval_info->num_of_elements,
                                                                       p_data);
                }
            }
            break;

            case DP_RMD_METADATA_SYNOPSIS:
            case DP_RMD_METADATA_SHORT_SYNOPSIS:
            case DP_RMD_METADATA_LONG_SYNOPSIS:
            case DP_RMD_METADATA_MARKETING_MSG:
            case DP_RMD_METADATA_BROADCASTER:
            case DP_RMD_METADATA_LOCATOR:
            case DP_RMD_METADATA_COLLAPSING_LOCATOR:
            case DP_RMD_METADATA_CLASSIFICATION_DESCRIPTION:
            case DP_RMD_METADATA_CLASSIFICATION_SOFT_KEY_NAME:
            case DP_RMD_METADATA_SCORE:
            case DP_RMD_METADATA_ORDERNUM:
            case DP_RMD_METADATA_HDCP:
            case DP_RMD_METADATA_MACROVISION:
            case DP_RMD_METADATA_AUDIO_DECRIPTION:
            case DP_RMD_METADATA_MIXSOURCE:
            case DP_RMD_METADATA_MIXCONTENTID:
            case DP_RMD_METADATA_SUBTITLE_HOH:
            case DP_RMD_METADATA_OFFER_FECM:
            case DP_RMD_METADATA_COPY_PROTECTION:
            case DP_RMD_METADATA_CONTENT_URI:
            case DP_RMD_METADATA_CLASSIFICATION_ID:
            case DP_RMD_METADATA_CLASSIFICATION_NUM_OF_CONTENTS:
            case DP_RMD_METADATA_CLASSIFICATION_LEAF_INFORMATION:
            case DP_RMD_METADATA_CLASSIFICATION_ROOT_TYPE:
            case DP_RMD_METADATA_OFFER_NAME:
            case DP_RMD_METADATA_OFFER_PRIORITY:
            case DP_RMD_METADATA_VOD_ASSET_PROVIDER_NAME:
            case DP_RMD_METADATA_OFFER_LASTBUY_DATETIME:
/* 4K IPMC added: To support retrieving offer payload/fecm for linear events */
            case DP_RMD_METADATA_LINEAR_OFFER_FECM:
/* 4K IPMC added: To support retrieving offer payload/fecm for linear events */
            {
                if(p_data->metadata_property_type <= mdm_total_properties)
                {
                    cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];
                    mdm_status = getMetaDataFromCMDC(
                                                               cmdc_metadata_property,
                                                retrieval_info->p_object_handle,
                                                retrieval_info->start_index,
                                                retrieval_info->num_of_elements,
                                                               p_data);
                }
            }
            break;

            case DP_RMD_METADATA_ONDEMAND_OOB_CONFIG_SERVER:
            {
                cmdc_metadata_property = f_mdm_prop_mapped_cmdc_prop[p_data->metadata_property_type];

                mdm_status = getOOBMetaDataFromCMDC(
                                               cmdc_metadata_property,
                                                retrieval_info->p_object_handle,
                                                retrieval_info->start_index,
                                                retrieval_info->num_of_elements,
                                                p_data);
            }
            break;

            default:
            {
                RMD_LOG_ERROR(("Invalid Metadata Property 0x%X",
                    p_data->metadata_property_type));
                mdm_status = DP_RMD_STATUS_NOT_OK;
            }
            break;
        }
    }

    RMD_LOG_INFO2(("metadata_property_type: %d mdm_status: 0x%08X",
        p_data->metadata_property_type, mdm_status));

    RMD_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}


/******************************************************************************
 *  Function Name : RMD_MDA_CMDC_CancelRequest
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
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_CancelRequest(DP_RMD_Request_Handle cm_session_handle)
{
    DP_RMD_STATUS   mdm_status = DP_RMD_STATUS_OK;
    SYSTEM_STATUS   system_status = CMDC_API_STATUS_FAILED;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    system_status = CMDC_API_Cancel_Request(cm_session_handle);
    if(CMDC_API_STATUS_OK != system_status)
    {
        mdm_status = DP_RMD_STATUS_NOT_OK;
        RMD_LOG_INFO1(("Cancelling Request Failed, status[0x%X]\n", system_status));
    }
    else
    {
        mdm_status = DP_RMD_STATUS_OK;
        RMD_LOG_INFO1(("Cancelling Request success"));
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return (mdm_status);
}


/******************************************************************************
 *  Function Name : RMD_MDA_CMDC_DestroyRequest
 *****************************************************************************/
 /*!
 *  \brief            This function used to destroy the CMDC request handle
 *
 *  \param[in]        request_handle  - request handle of cmdc

 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - failed to destroy with cmdc/invalid param.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_DestroyRequest(
                                    DP_RMD_REQUEST_INFO_NODE *  request_node)
{
    SYSTEM_STATUS           system_status   = CMDC_API_STATUS_FAILED;
    DP_RMD_STATUS           mdm_status      = DP_RMD_STATUS_NOT_OK;
    AP_PL_METADATA_EVENT    rmd_event_payload = {0};

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    if(NULL != request_node)
    {
        mdm_status = DP_RMD_STATUS_OK;
        /* destroy the cmdc request handle */
        system_status = CMDC_API_Destroy_Request(request_node->agent_request_handle);
        if(CMDC_API_STATUS_OK != system_status)
        {
            RMD_LOG_ERROR(("cmdc destroy req failed status:0x%x",system_status));
        }

        request_node->agent_request_handle = 0U;

        rmd_event_payload.event = MDM_EV_DESTROYED;
        rmd_event_payload.data.pl_md_resp.response_handle = 0U;
        rmd_event_payload.data.pl_md_resp.error_response = NULL;
        rmd_event_payload.data.pl_md_resp.request_handle = request_node->request_handle;
        rmd_event_payload.data.pl_md_resp.user_tag = request_node->response_handle;

        /* destroy the result node in case of CMDC due to below use case.
           Application called perform and they called destroy_request.
           In this case, CMDC may not give call back since data provider
           called destroy request of cmdc. Here there will be leak of data provider result node.
           Hence we are calling destroy result node in case of cmdc only.
           The same use case is not applicable of local pvr since local pvr will give callback
           instantly and the same msg will be posted to APP task.*/
        if( (DP_RMD_REQUEST_STATUS_MARKED_AS_CANCEL == request_node->request_state) ||
            (DP_RMD_REQUEST_STATUS_IN_PROGRESS      == request_node->request_state))
        {
            /* sometimes application can hold only response and they are feel free to call only
               destroy request. In such a case, we should not delete the response node as well */
            destroyResultNode(request_node->response_handle);
        }

        RMD_LOG_INFO1(("Message posted to APP task to destroy request_handle:0x%X", request_node->request_handle));

        APISendSelfEvent(AP_EV_MISC_RICH_METADATA_EVENT,
                          &rmd_event_payload,
                          sizeof(AP_PL_METADATA_EVENT));
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}


/******************************************************************************
 *  Function Name : RMD_MDA_CMDC_DestroyMetadataSet
 *****************************************************************************/
 /*!
 *  \brief            This function destroys the set of metadata created by CMDC
 *                    Destroying the dataset handle will release all the memory
 *                    used and associated with the dataset.
 *                    The dataset handle is invalid after this call.
 *
 *  \param[in]        metadata_handle  -  Handle To the Metadata Set that has to be destroyed
 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_DestroyMetadataSet(DP_RMD_MetadataSet_Handle metadata_handle)
{
   DP_RMD_STATUS    mdm_status = DP_RMD_STATUS_OK;
   SYSTEM_STATUS    system_status = CMDC_API_STATUS_FAILED;

   RMD_DECLARE_FUNCTION(__FUNCTION__);
   RMD_LOG_FN_ENTRY();

   RMD_LOG_PARAMS(("CMDC MetaData Handle: 0x%X", metadata_handle));

   system_status = CMDC_API_Destroy_PropertyCollection(
                                          f_cmdc_client_handle,
                                          metadata_handle);
   if(CMDC_API_STATUS_OK != system_status)
   {
      mdm_status = DP_RMD_STATUS_NOT_OK;
      RMD_LOG_ERROR(("Destroying Metadata set failed"));
   }

   RMD_LOG_FN_EXIT(mdm_status);
   return (mdm_status);
}

/******************************************************************************
 *  Function Name : RMD_MDA_CMDC_DestroyResponse
 *****************************************************************************/
 /*!
 *  \brief            This function used to destroy the CMDC response handle.
 *                    On application calling free response this function is invoked.
 *                    This is a async call .
 *
 *  \param[in]        response_handle  - response handle of cmdc

 *
 *  \return           Returns the status of the request as DP_RMD_STATUS.
 *                    Possible values are
 *                    DP_RMD_STATUS_OK - Request executed successfully.
 *                    DP_RMD_STATUS_NOT_OK - failed to destroy with cmdc/invalid param.
 *
 *****************************************************************************/
DP_RMD_STATUS RMD_MDA_CMDC_DestroyResponse(DP_RMD_Response_Handle response_handle)
{
    SYSTEM_STATUS   system_status   = CMDC_API_STATUS_FAILED;
    DP_RMD_STATUS   mdm_status      = DP_RMD_STATUS_OK;

    RMD_DECLARE_FUNCTION(__FUNCTION__);
    RMD_LOG_FN_ENTRY();

    system_status = CMDC_API_Destroy_Response(
                                       f_cmdc_client_handle,
                                       response_handle);
    if(CMDC_API_STATUS_OK != system_status)
    {
        RMD_LOG_ERROR(("cmdc destroy response failed status:0x%x response_handle:0x%x",system_status,response_handle));
        mdm_status = DP_RMD_STATUS_NOT_OK;
    }

    RMD_LOG_FN_EXIT(mdm_status);
    return mdm_status;
}

