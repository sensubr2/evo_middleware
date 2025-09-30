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
*  Task/Module Name     : MDM Interface Defines
*  File Name            : mdm_interface.h
*  Author               : Shruthi G M
*  Originated           : 04/01/2012
*
*  Description          : MDM Interface Defines
*
*******************************************************************************/
#ifndef __INC_MDM_INTERFACE__
#define __INC_MDM_INTERFACE__

/*! \file mdm_internal.h
 *  \brief  Internal header file for MDM component. It provides all the
 *          exposed data structures and interfaces from mdm.
 */

#ifdef __cplusplus
extern "C" {
#endif


#define MDM_TNL_MAX_CLIENT                "MDM_MAX_CLIENT_THUMBNAIL_LOGO_TYPE"

#define MDM_TNL_MAX_CLIENT_REQ            "MDM_MAX_CLIENT_THUMBNAIL_REQUEST"

#define MDM_INT_MAX_LOCALIZATION_LEN      32

#define MDM_MAX_PROGRAM_ID_SIZE           29

#define API_MDM_DEFAULT_HANDLE            0xFFFE

#define MDM_INT_MAX_VERSION               32U

#define MDM_MRDVR_OFFSET                  1000U

#define MDM_MAX_METADATA_ARRAY_INDEX      4U

#define MDM_MRDVR_ARRAY_INDEX_OFFSET      2U

#define MDM_MRDVR_MAP_OFFSET              64U


#define MDM_MDA_FLAG_REQUEST_IN_USE         (0x001)
#define MDM_MDA_FLAG_CHANGE_CONFIG_PARAM    (0x002)
#define MDM_MDA_FLAG_CHANGE_FILTER_PARAM    (0x004)
#define MDM_MDA_FLAG_CHANGE_SORT_PARAM      (0x008)


#define MDM_GET_CLIENT_ASSET_PROP_TYPE(current_handle) (current_handle & 0xff)

typedef enum MDM_LOCATOR_TYPE
{
    MDM_LOCATOR_TYPE_UNDEF       = 0U,
    MDM_LOCATOR_TYPE_SERVICE_REF = 1U,
    MDM_LOCATOR_TYPE_IP_REF      = 2U,
    MDM_LOCATOR_TYPE_EVENT_REF   = 3U,
    MDM_LOCATOR_TYPE_END         = 32U
}MDM_LOCATOR_TYPE;

typedef enum _MDM_INT_STATE_
{
    MDM_INT_STATE_IDLE     = 0,
    MDM_INT_STATE_CREATE   = 1,
    MDM_INT_STATE_PREPARE  = 2,
    MDM_INT_STATE_DOWNLOAD = 3,
    MDM_INT_STATE_STORE    = 4,
    MDM_INT_STATE_SUSPEND  = 5,
    MDM_INT_STATE_MONITOR  = 6,
    MDM_INT_STATE_INVALID  = 0xff
}MDM_INT_STATE;

typedef enum _MDM_MASK_STATE_
{
    MDM_MASK_TYPE_UNDEF     = 0U,
    MDM_MASK_TYPE_SET       = 1U,
    MDM_MASK_TYPE_RESET     = 2U,
    MDM_MASK_TYPE_END
}MDM_MASK_STATE;

typedef struct  _MDM_REQUEST_ASSET_INFO_
{
    uint32_t              image_acquired_mask;
    uint32_t              acquistion_mask;      /* applicatiion can tell MDM to store this record into storage */
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t*              locator_details;
#else
    uint32_t*             locator_details;
#endif /* ENABLE_LP64_SUPPORT */
    uint32_t              num_locator;
    uint32_t              num_deleted_locator;
    API_MDM_LOCATOR_TYPE  locator_type;
    API_MDM_APP_LISTENER  listener;         /* user registered callback with MDM */
    uint32_t              req_complete;
    uint32_t              data_unavailable;
    uint32_t              user_context;     /* application user tag value */
    API_MDM_DATA_INFO    *data_payload;

    /* TODO: must be removed this variable */
    API_MDM_HANDLE        req_handle;
}MDM_REQUEST_ASSET_INFO;

typedef struct  _MDM_REQUEST_FILE_INFO_
{
    uint32_t            acquistion_mask;      /* applicatiion can tell MDM to store this record into storage */
    uint8_t*            path;
}MDM_REQUEST_FILE_INFO;

typedef enum _API_MDM_INSTANCE_COLLECTION_STATUS_
{
    API_MDM_INSTANCE_COLLECTION_UNDEF           = -1,
    API_MDM_INSTANCE_COLLECTION_NOT_STARTED     = 0x0U,
    API_MDM_INSTANCE_COLLECTION_STARTED         = 0x1U,
    API_MDM_INSTANCE_COLLECTION_INPROGRESS      = 0x2U,
    API_MDM_INSTANCE_COLLECTION_COMPLETED       = 0x3U,
    API_MDM_INSTANCE_COLLECTION_LAST
}API_MDM_INSTANCE_COLLECTION_STATUS;


typedef struct _MDM_REGION_IDENTIFIER_
{
    uint32_t                            region_id;
    API_MDM_INSTANCE                    instance;
    API_MDM_INSTANCE_COLLECTION_STATUS  collection_status;
}MDM_REGNION_IDENTIFIER;


typedef struct _MDM_REGN_INFO_
{
    MDM_REGNION_IDENTIFIER  reg_identifier[API_MDM_INSTANCE_LAST];
    uint8_t                 num_active_regn;
}MDM_REGN_INFO;

typedef struct _MDM_ASSET_INFO_
{
    API_MDM_ASSET_PROP_TYPE     asset_prop_type;
    API_MDM_RETRIEVAL_SOURCE    source_type;
    uint32_t                    image_mask;
    uint32_t                    region_id;
    uint32_t                    catalogue_id;
    uint8_t                     version[MDM_INT_MAX_VERSION];
    bool                        config_enabled;
    MDM_REGN_INFO               reg_info;
}MDM_ASSET_INFO;

typedef struct _MDM_REQUEST_INFO_
{
    API_MDM_ASSET_PROP_TYPE     asset_prop_type;
    uint32_t                    max_request;
    MDM_REQUEST_ASSET_INFO*     mdm_asset_request_info;
}MDM_REQUEST_INFO;


typedef struct MDM_SERVICE_REF
{
   uint16_t service_id;
   uint16_t ts_id;
   uint16_t network_id;
} MDM_SERVICE_REF;

typedef struct MDM_IP_REF
{
    uint32_t     content_id;
    uint32_t     content_inst_id;
    uint8_t      content_identifier[MDM_MAX_IDENTIFIER_LENGTH];
    uint8_t *    image_uri;
}MDM_IP_REF;

typedef struct _MDM_CONTENT_REF_
{
    uint32_t    content_id;
    uint8_t     content_identifier[MDM_MAX_IDENTIFIER_LENGTH];
    uint8_t *   image_uri;    
    uint8_t    *unaligned_data;
}MDM_CONTENT_REF;
typedef struct _MDM_EVENT_REF_
{
   uint16_t evet_id;
   uint16_t service_id;
   uint16_t ts_id;
   uint16_t network_id;
}MDM_EVENT_REF;

typedef struct MDM_LOCATOR_DETAILS
{
    MDM_LOCATOR_TYPE locator_type;
    union
    {
        MDM_SERVICE_REF serv_ref;
        MDM_IP_REF      ip_ref;
        MDM_EVENT_REF   event_ref;
    }type;

}MDM_LOCATOR_DETAILS;

typedef struct _MDM_INT_REGION_INFO_
{
    uint8_t    region_id[MDM_INT_MAX_LOCALIZATION_LEN];
    uint8_t    catalogue_id[MDM_INT_MAX_LOCALIZATION_LEN];
    uint8_t    bouquet_id[MDM_INT_MAX_LOCALIZATION_LEN];
    uint8_t    version[MDM_INT_MAX_LOCALIZATION_LEN];
}MDM_INT_REGION_INFO;

typedef struct _MDM_TNL_ASSET_CONFIG_INFO_
{
    uint32_t                        num_localization;
    MDM_INT_REGION_INFO *           region_config_info;
    API_MDM_MEDIA_CONFIG_PARAMS *   data_config;
    uint8_t                         is_rescue_timer;
} MDM_TNL_ASSET_CONFIG_INFO;

/*!
  *  config to pass the region id & instance /service desc
  */
typedef struct _MDM_CHL_CONFIG_INFO_
{
    API_MDM_INSTANCE                instance;
    API_MDM_LOCALIZATION_INFO_TYPE  type;

    union
    {
        uint32_t                region_id;
        API_MDM_SVC_DESC_INFO   svc_desc_info;
    }info;

} MDM_CHL_CONFIG_INFO;

typedef struct _MDM_CHL_ASSET_CONFIG_INFO_
{
    uint32_t                        num_localization;
    MDM_CHL_CONFIG_INFO *           config_info;
    API_MDM_MEDIA_CONFIG_PARAMS *   data_config;
} MDM_CHL_ASSET_CONFIG_INFO;

typedef struct _MDM_LOCALIZATION_INFO_
{
	struct _MDM_LOCALIZATION_INFO_ *    next;
    uint32_t                            num_localization;
    MDM_CHL_CONFIG_INFO *               config_info;
    API_MDM_MEDIA_CONFIG_PARAMS *       data_config;
} MDM_LOCALIZATION_INFO;

MDM_INT_STATUS MDM_CTRL_Init(void);

MDM_INT_STATUS MDM_RetrieveServiceRefFromLocator(
                                          uint32_t                num_locator,
                                          API_MDM_ASSET_LOCATOR  *locator_details,
                                          MDM_REQUEST_ASSET_INFO* req_info);

MDM_INT_STATUS MDM_IF_DecodeSystemString(
                                SYSTEMSTRING_Handle  param,
                                uint32_t*            value);

MDM_INT_STATUS MDM_RetrieveLocatorAndImageUriFromLocator(
                                          uint32_t                num_locator,
                                          API_MDM_ASSET_LOCATOR  *locator_details,
                                          MDM_REQUEST_ASSET_INFO* req_info);


#ifdef __cplusplus
}
#endif




#endif /*! __INC_MDM_INTERNAL__ */


