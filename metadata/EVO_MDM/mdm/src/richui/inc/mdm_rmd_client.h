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
*  Task/Module Name     : MDM Rich Metadata Defines
*  File Name            : mdm_rmd_client.h
*  Author               : Mahind PG
*  Originated           : 29/03/2013
*
*  Description          : MDM Rich Metadata Defines
*
*******************************************************************************/
#ifndef __INC_MDM_RMD_CLIENT__
#define __INC_MDM_RMD_CLIENT__

#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */

/*!==============================================================*/
/*  ==================Defines ===================================*/
/*  =============================================================*/

/*!
 * Source Type
 */
#define SOURCE_CONFIG               ("MDM_SOURCE_CONFIG")

/*!
 * Max Request Config
 */
#define REQUEST_CONFIG              ("MDM_REQUEST_CONFIG")

#define MDM_MAX_REQUESTS_AT_TIME    ("MDM_MAX_REQUESTS_AT_TIME")


/* Handle value 0 and 0xFFF are reserved */
#define MDM_RMD_UNIQUE_HANDLE_COUNT_MIN_VALUE     (0x1)
#define MDM_RMD_UNIQUE_HANDLE_COUNT_MAX_VALUE     (0xFFE)

#define MDM_RMD_GET_NEXT_UNIQUE_REQ_HANDLE(current_handle) \
            if (current_handle == MDM_RMD_UNIQUE_HANDLE_COUNT_MAX_VALUE) \
            { \
                current_handle = MDM_RMD_UNIQUE_HANDLE_COUNT_MIN_VALUE; \
            } \
            else \
            { \
                current_handle += 1; \
            }

#define MDM_RMD_CREATE_REQ_HANDLE(array_index, unique_number) \
            ( 0xC0000000 | ((unique_number & 0xFFF) << 16) | array_index )

#define MDM_RMD_GET_ARRAY_INDEX(request_handle) \
            ( request_handle & 0xFF )



/*!==============================================================*/
/*  ==================Structure Defines =========================*/
/*  =============================================================*/


typedef enum _MDM_RMD_RETRIEVAL_MODE_
{
    MDM_RMD_RETRIEVAL_MODE_UNDEF         = -1, /*!<  Undefined value */
    MDM_RMD_RETRIEVAL_MODE_REQ_INFO      = 0U, /*! Retrieve Request Info */
    MDM_RMD_RETRIEVAL_MODE_RES_INFO      = 1U, /*! Retrieve Response Info */
    MDM_RMD_RETRIEVAL_MODE_BOTH          = 2U, /*! Retrieve Both Request & Response Info */

    MDM_RMD_RETRIEVAL_MODE_LAST_VALUE    = 64U /*!<  Last value */
}MDM_RMD_RETRIEVAL_MODE;


typedef struct _MRDVR_REQUEST_INFO_
{
    uint8_t                     content_identifier[MDM_MAX_IDENTIFIER_LENGTH];     /* Content Identifier */
    uint8_t                     language[SYSTEMLANG_BYTES_IN_ISO639_CODE + 1]; /* language to be set in the param bag */
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t                    param_bag_handle;           /* Instance of Param Bag handle */
    uintptr_t                    nav_usr_tag;                /* User tag passed in NAV_BROWSE */
#else
    uint32_t                    param_bag_handle;       /* Instance of Param Bag handle */
    uint32_t                    nav_usr_tag;                /* User tag passed in NAV_BROWSE */
#endif /* ENABLE_LP64_SUPPORT */
}MRDVR_REQUEST_INFO;

typedef struct _PCDB_REQUEST_INFO_
{
    uint8_t                     content_identifier[MDM_MAX_IDENTIFIER_LENGTH];     /* Content Identifier */
    uint32_t                    program_id;           /* PCDB Program ID */
}PCDB_REQUEST_INFO;


/*
 * Filter Param Structure
 */
typedef struct _MDM_RMD_METADATA_FILTER_SORT_PARAMS_
{
    uint32_t                        num_filters;
    uint32_t                        num_sort_params;
    API_MDM_FILTER_CONFIG_PARAMS *  p_filter_params;
    API_MDM_SORT_CONFIG_PARAMS *    p_sort_params;
} MDM_RMD_METADATA_FILTER_SORT_PARAMS;

/*
 * Object Handle Info Structure
 */
typedef struct _MDM_RMD_OBJECT_HANDLE_INFO_
{
    struct _MDM_RMD_OBJECT_HANDLE_INFO_ *   next;                       /* Pointer to the Next Response Info Node */
    uint32_t                                num_elements;               /* Number of Elements */
    API_MDM_Response_Handle *               response_handle_ptr;        /* List Pointer to the Handles To the Response & Object Set Created */
}MDM_RMD_OBJECT_HANDLE_INFO;

/*
 * Response Info Structure
 */
typedef struct _MDM_RMD_RESPONSE_INFO_
{
    struct _MDM_RMD_RESPONSE_INFO_ *        next;                           /* Pointer to the Next Response Info Node */
    API_MDM_RETRIEVAL_SOURCE                mdm_ret_src;                /* Input source Configuration */
    API_MDM_RETRIEVAL_TYPE                  mdm_retrieval_type;         /* Retrieval Type */
    API_MDM_Request_Handle                  mdm_rmd_request_handle;     /* Handle To the Request Set Created */
    MDM_RMD_OBJECT_HANDLE_INFO *            object_handle_ptr;          /* List Pointer to the Response & Object Handles */
    MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ * cmdc_req_params;            /* CMDC Parameters required for requesting MetaData */
    API_MDM_ResponseListenerCb              mdm_calback;                /* Appln callback to invoke when the request is complete OR response is received */
    API_MDM_UserTag                         user_tag;                   /* Appln User Tag */
    uint32_t                                cm_session_handle;          /* Cache Manager Session Handle */
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t                                client_src_handle;          /* Client Source Data used for storing User Tag value of source Callback */
#else
    uint32_t                                client_src_handle;          /* Client Source Data used for storing User Tag value of source Callback */
#endif /* ENABLE_LP64_SUPPORT */
}MDM_RMD_RESPONSE_INFO;

/*
 * Request Info Structure
 */
typedef struct _MDM_RMD_REQUEST_INFO_
{
    MDM_RMD_METADATA_FILTER_SORT_PARAMS     filter_sort_params;     /* Structure contains Filter parameter set by the Application */
    API_MDM_RETRIEVAL_TYPE                  mdm_ret_type;           /* what sort of request: maps to the field set in the outgoing request  */
    API_MDM_RETRIEVAL_SOURCE                mdm_ret_src;            /* Input source Configuration */
    API_MDM_REQUEST_CONFIG_TYPE             config_type;            /* Config Type set by the Application */
    API_MDM_Request_Handle                  mdm_rmd_request_handle; /* Unique Request Handle */
    MDM_CLIENT_METADATA_SET_INFO *          metadata_set_info;      /* Poiner To the Metadata Info Structure */
    MDM_CMDC_IN_PARAMS_FOR_ASSET_INFO_REQ * cmdc_req_params;        /* CMDC Parameters required for requesting MetaData */
    API_MDM_ResponseListenerCb              mdm_calback;            /* Appln callback to invoke when the request is complete OR response is received */
    API_MDM_UserTag                         user_tag;               /* Appln User Tag */
    uint8_t *                               p_dataset_id;           /* Null-terminated string: In case Client already knows the property set ID - NULL for invalid */
    uint32_t                                config_flag;            /* Flag to for Configuration in FilterParam */
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t                             client_src_handle;      /* Client Source Data used for storing User Tag value of source Callback */
    uint32_t                                cm_session_handle;      /* Cache Manager Session Handle */
#else
    uint32_t                                client_src_handle;      /* Client Source Data used for storing User Tag value of source Callback */
    uint32_t                                cm_session_handle;      /* Cache Manager Session Handle */
#endif /* ENABLE_LP64_SUPPORT */

    union
    {
        MRDVR_REQUEST_INFO *                    mrdvr_req_info;      /* MRDVR Request Info */
        PCDB_REQUEST_INFO *                     pcdb_req_info;       /* PCDB Request Info */
    }req_info;
}MDM_RMD_REQUEST_INFO;


MDM_INT_STATUS MDM_RMD_CreateDatasetHandle(
                        uint32_t                     num_of_items,
                        API_MDM_METADATA_PROPERTIES  *p_metadata_list,
                        uint32_t                     num_strings,
                        uint8_t                      **p_metadata_property_name,
                        API_MDM_MetadataSet_Handle   *p_metadata_handle);

MDM_INT_STATUS MDM_RMD_DestroyMetadataSet(
                        API_MDM_MetadataSet_Handle metadata_handle);

MDM_INT_STATUS MDM_RMD_CreateRequestHandle(
                        API_MDM_Request_Handle *p_request_handle);

MDM_INT_STATUS MDM_RMD_ConfigureFilterParams(
                        API_MDM_Request_Handle       request_handle,
                        uint32_t                     num_filters,
                        API_MDM_FILTER_CONFIG_PARAMS *p_filter_params);

MDM_INT_STATUS MDM_RMD_ConfigureSortParams(
                        API_MDM_Request_Handle       request_handle,
                        uint32_t                     num_sort_params,
                        API_MDM_SORT_CONFIG_PARAMS   *p_sort_params);

MDM_INT_STATUS MDM_RMD_PerformRequest(
                        API_MDM_Request_Handle request_handle);

MDM_INT_STATUS MDM_RMD_CancelRequest(
                        API_MDM_Request_Handle request_handle);

MDM_INT_STATUS MDM_RMD_DestroyRequest(
                        API_MDM_Request_Handle request_handle);

MDM_INT_STATUS  MDM_RMD_GetNumberOfPropertyObjects(
                        API_MDM_Object_Handle         generic_handle,
                        API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                        API_MDM_METADATA_PROPERTIES   metadata_prop_type,
                        uint32_t                      *p_num_objects);

MDM_INT_STATUS MDM_RMD_GetDataSetSubHandles(
                        API_MDM_Object_Handle         parent_handle,
                        API_MDM_RETRIEVAL_TYPE        metadata_retrieval_type,
                        API_MDM_METADATA_PROPERTIES   metadata_sub_property,
                        uint32_t                      start_index,
                        uint32_t                      *p_num_handle_requested,
                        API_MDM_Object_Handle         *p_metadata_sub_handle);

MDM_INT_STATUS MDM_RMD_RetrieveMetadata(
                        API_MDM_Object_Handle  *p_object_handle,
                        uint32_t                start_index,
                        uint32_t                *p_num_elements,
                        API_MDM_DATA            *p_data);

MDM_INT_STATUS MDM_RMD_RetrieveMetadataByName(
                        API_MDM_Object_Handle   object_handle,
                        uint8_t                 *p_property_name,
                        API_MDM_DATA_TYPE       property_type,
                        void                    *p_data);

MDM_INT_STATUS MDM_RMD_ClearResponse(
                        API_MDM_Response_Handle response_handle);

MDM_INT_STATUS MDM_RMD_ConfigureRequest(
                        API_MDM_Request_Handle              request_handle,
                        API_MDM_REQUEST_CONFIG_PARAMS_INFO  *p_config_params);


#endif /* __INC_MDM_RMD_CLIENT__ */




