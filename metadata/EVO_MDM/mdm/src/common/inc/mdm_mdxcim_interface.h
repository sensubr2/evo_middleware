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
*  Task/Module Name     : MDM Image Manager Interface Defines
*  File Name            : mdm_mdxcim_interface.h
*  Author               : Shruthi G M
*  Originated           : 04/01/2012
*
*  Description          : MDM Image Manager Interface Defines
*
*******************************************************************************/
#ifndef __INC_MDM_MDXCIM_INTERFACE__
#define __INC_MDM_MDXCIM_INTERFACE__


#define MDM_INVALID_REGION_ID              0U
#define MDM_INVALID_CATALOGUE_ID           0U
#define MDM_INVALID_VERSION                0U
#define MDM_INVALID_BOUQUET_ID             0U
#define MDM_INVALID_HANDLE                 0xff

/* storage path length like hdd/flash/file */
#define MDM_MAX_STORAGE_TYPE_LEN                    (8)
#define MDM_MAX_HTTP_HOST_HEADER_STR_LEN            (32)
#define MDM_MAX_DB_PATH_LEN                         (64)
#define MDM_MAX_FILE_SCHEME_LEN                     (20)

#define MDM_THUMBNAIL_ENABLED             "MDM_THUMBNAIL_ENABLED"
#define MDM_SORUCE_DC_TYPE                "MDM_SOURCE_TYPE"

#define MDM_POOL_SIZE                     "MDM_THUMBNAIL_POOL_SIZE"
#define MDM_SOURCE_TYPE                  ("MDM_SOURCE_TYPE")


#define MDM_PERSISTANCE_STORE             "MDM_THUMBNAIL_PERSISTANCE_STORE"

#define MDM_REQ_AT_TIME                   "MDM_MAX_THUMBNAIL_REQUEST_AT_TIME"

#define MDM_INDEX_REQ_AT_TIME             "MDM_MAX_INDEX_BUILD_REQUEST_AT_TIME"

#define MDM_INDEX_FILE_SOURCE_TYPE        "MDM_THUMBNAIL_INDEX_FILE_SOURCE_TYPE"

#define MDM_RANDOM_SERVER_REQ_TIME        "MDM_RANDOM_SERVER_REQ_TIME"

#define MDM_INDEX_FILE_HOG_TIMEOUT        "MDM_INDEX_FILE_HOG_TIMEOUT"

#define MDM_INDEX_MONITOR_TIMEOUT         "MDM_INDEX_MONITOR_TIMEOUT"

#define MDM_INDEX_ERROR_TIMEOUT           "MDM_INDEX_ERROR_TIMEOUT"

#define MDM_HTTP_TIMEOUT_VAL              "MDM_MDA_HTTP_TIMEOUT_VALUE"

#define MDM_HTTP_NUM_AUTOREDIRECTION      "MDM_MDA_HTTP_NUM_OF_AUTO_REDIRECTION"

#define MDM_MAX_NUM_OF_IMAGES             "MDM_MAX_NUM_OF_IMAGES"

#define MDM_MAX_SIZE_OF_IMAGES            "MDM_MAX_SIZE_OF_IMAGES"

#define MDM_SCHEMA_VERSION                "MDM_SCHEMA_VERSION"

#define MDM_MAX_SIZE_OF_IMAGE             "MDM_MAX_SIZE_OF_IMAGES"

#define MDM_MAX_NUM_RETRY                 "MDM_MAX_NUM_RETRY"

#define MDM_THUMBNAIL_FEATURE_CONFIG      "MDM_THUMBNAIL_FEATURE_CONFIG"

#define MDM_TNL_STORAGE_TYPE              "MDM_TNL_STORAGE_TYPE"

#define MDM_MAX_CLIENT_THUMBNAIL_LOGO_TYPE "MDM_MAX_CLIENT_THUMBNAIL_LOGO_TYPE"
#define MDM_MAX_CLIENT_THUMBNAIL_REQUEST   "MDM_MAX_CLIENT_THUMBNAIL_REQUEST"

#define MDM_INDEX_FILE_CMDC_MAX_REQUEST    "MDM_THUMBNAIL_INDEX_FILE_SOURCE_TYPE"

#define MDM_MAX_INDEX_CMDC_RETRY           "MDM_MAX_INDEX_CMDC_RETRY"

#define MDM_MAX_INDEX_CMDC_RETRY_INTERVAL  "MDM_MAX_INDEX_CMDC_RETRY_INTERVAL"


#define MDM_DEFAULT_OOB_SERVER_TYPE        (24)

typedef enum _MDM_INT_PERSISTANCE_STORE_
{
    MDM_INT_PERSISTANCE_STORE_START = 0,
    MDM_INT_PERSISTANCE_STORE_FLASH = 1,
    MDM_INT_PERSISTANCE_STORE_HDD   = 2,
    MDM_INT_PERSISTANCE_STORE_USB   = 3,
    MDM_INT_PERSISTANCE_STORE_END   = 0xff
}MDM_INT_PERSISTANCE_STORE;

typedef enum _MDM_EVENT_PRIORITY_TYPE_
{
    MDM_EVENT_PRIORITY_TYPE_START   = 0U,
    MDM_EVENT_PRIORITY_TYPE_LOW     = 1U,
    MDM_EVENT_PRIORITY_TYPE_HIGH    = 2U,
    MDM_EVENT_PRIORITY_TYPE_END     = 3U
} MDM_EVENT_PRIORITY_TYPE;

typedef enum  {
    MDM_TIMER_EVENTS_UNDEF                              = 0,
    MDM_TIMER_EVENTS_RETRY_IMAGES                       = 1,
    MDM_TIMER_EVENTS_CHECK_FOR_UPDATES                  = 2,
    MDM_TIMER_EVENTS_FOR_RANDOM_SERVER                  = 3,
    MDM_TIMER_EVENTS_CHECK_FOR_CATALOGUE_DATA_ERROR     = 4,
    MDM_TIMER_EVENTS_CHECK_FOR_OOB_DATA_ERROR           = 5,
    MDM_TIMER_EVENTS_CHECK_FOR_INDEX_DATA_RETRIEVAL     = 6,
    MDM_TIMER_EVENTS_CHECK_FOR_INDEX_DATA_FAILURE_RETRIEVAL     = 7,
    MDM_TIMER_EVENTS_CONTINUE_IMAGE_DOWNLOADING         = 8,
    MDM_TIMER_EVENTS_CHECK_FOR_ONDEMAND_VOD_DB_REQUEST = 9,
    MDM_TIMER_EVENTS_LAST
} MDM_TIMER_EVENTS;

typedef enum _MDM_DB_NAME_INDEX_
{
    MDM_DB_NAME_UNDEF               = -1,
    MDM_DB_NAME_START               = 0U,
    MDM_DB_NAME_THUMBNAIL           = 1U,
    MDM_DB_NAME_THUMBNAIL_CONFIG    = 2U,
    MDM_DB_NAME_CHL_TOC             = 3U,
    MDM_DB_NAME_CHL_CONFIG          = 4U,
    MDM_DB_NAME_LAST                = 32U
}MDM_DB_NAME_INDEX;

typedef enum _MDM_TNL_INDEX_FILE_TYPE_
{
    MDM_TNL_INDEX_FILE_TYPE_UNDEF  = -1,
    MDM_TNL_INDEX_FILE_TYPE_CTRL   = 0U,
    MDM_TNL_INDEX_FILE_TYPE_VOD    = 1U,
    MDM_TNL_INDEX_FILE_TYPE_LAST   = 32U
}MDM_TNL_INDEX_FILE_TYPE;


typedef struct _MDM_TNL_UPDATE_STRUCT_
{
    uint32_t        content_id;
    uint32_t        content_inst_id;
    char *          download_url;
    uint32_t        asset_size;
    uint32_t        status_flags;
    uint32_t        row_id;
    ULONG           download_handle;
}MDM_TNL_UPDATE_STRUCT;

typedef struct _MDM_TNL_CONFIG_INDEX_FILE_
{
    uint32_t    schema_version;
    uint32_t    region_id;
    uint32_t    catalogue_id;
    uint8_t     version[MDM_INT_MAX_VERSION];
    uint32_t    download_status;
}MDM_TNL_CONFIG_INDEX_FILE;


typedef struct _MDM_TNL_REQ_ON_DEMAND_STRUCT_
{
    MDM_TNL_UPDATE_STRUCT       update_struct;
    bool                        acquire_on_demand;
    bool                        to_be_stored;
    API_MDM_APP_LISTENER        listener;
    MDM_REQUEST_ASSET_INFO *    req_info;
}MDM_TNL_REQ_ON_DEMAND_STRUCT;

typedef struct _MDM_DB_RETRIVAL_INFO_
{
    API_MDM_ASSET_PROP_TYPE     feature_supported;
    void *                      index_table_data;
    MDM_DB_NAME_INDEX           db_name_index;
}MDM_DB_RETRIVAL_INFO;


typedef struct _MDM_TNL_DB_RETRIVE_PARAM_
{
    uint32_t    content_id;
    uint32_t    content_inst_id;
    uint32_t *  start_index;
    uint32_t    status_flags;
}MDM_TNL_DB_RETRIVE_PARAM;

typedef struct _MDM_TNL_DB_UPDATE_PARAM_
{
    uint32_t    old_status_flags;
    uint32_t    new_status_flags;
}MDM_TNL_DB_UPDATE_PARAM;

typedef struct _MDM_TNL_DB_DELETE_PARAM_
{
    uint32_t    content_id;
    uint32_t    content_inst_id;
    uint32_t    status_flags;
}MDM_TNL_DB_DELETE_PARAM;


typedef struct _MDM_TNL_PRIMARY_KEY_
{
    uint32_t    content_id;
    uint32_t    content_inst_id;
}MDM_TNL_PRIMARY_KEY;



typedef struct _MDM_MDA_CMDC_CFG_INFO_
{
    uint32_t  max_requests_at_time;

}MDM_MDA_CMDC_CFG_INFO;

typedef struct _MDM_MDA_HTTP_CFG_INFO_
{
    uint32_t  timeout;
    uint32_t  num_auto_redirect;
    uint32_t  max_buffer_size;
    uint32_t  alignment_size;
}MDM_MDA_HTTP_CFG_INFO;


typedef struct MDM_RETRIEVAL_SOURCE_CONFIG
{
    API_MDM_RETRIEVAL_SOURCE    download_source_type;
    union
    {
        MDM_MDA_CMDC_CFG_INFO mda_cmdc_cfg_info;
        MDM_MDA_HTTP_CFG_INFO mda_http_cfg_info;
    }source_info;
}MDM_RETRIEVAL_SOURCE_CONFIG;


typedef struct _MDM_ASSET_PROP_COMMON_CONFIG_
{
    uint32_t                    max_size_of_image;
    uint32_t                    max_image_req_cnt;
    uint32_t                    max_record_del_cnt;
    uint32_t                    max_toc_req_cnt;
    uint32_t                    max_toc_update_req_cnt;
    uint32_t                    max_on_deman_request;
    uint8_t*                    toc_storage_type;
    uint8_t*                    image_storage_type;
    uint32_t                    schema_version;
    uint32_t                    db_schema_version;
    uint32_t                    mime_type_cnt;
    uint32_t                    retrieval_mode;
    uint32_t                    max_num_of_retry;
    uint32_t                    max_num_of_images;
    uint32_t                    image_dwld_hog_timeout;
    uint32_t                    *mime_type;
    uint32_t                    max_no_of_directories;
    xuint64_t                   config_quota;
    uint32_t                    oob_server_type;
    uint8_t                     db_path[MDM_MAX_DB_PATH_LEN + 1];
    uint8_t                     file_scheme[MDM_MAX_FILE_SCHEME_LEN + 1];
}MDM_ASSET_PROP_COMMON_CONFIG;

typedef struct _MDM_ASSET_PROP_SERVICE_LOGO_TYPE_
{
    MDM_ASSET_PROP_COMMON_CONFIG common;
    MDM_INT_STATE                state;
    uint32_t                     service_image_mask;
    MDM_RETRIEVAL_SOURCE_CONFIG  download_source_type;
}MDM_ASSET_PROP_SERVICE_LOGO_TYPE;


typedef struct _MDM_TOC_CONFIG_
{
    uint32_t                     max_index_file_request;
    API_MDM_RETRIEVAL_SOURCE     index_source_type;
    uint32_t                     index_monitor_timeout;
    uint32_t                     index_error_timeout;
    uint32_t                     random_server_reqtime;
    uint32_t                     avoid_hog_timeout;
    uint32_t                     cmdc_retry_count;
    uint32_t                     cmdc_retry_interval;
    uint32_t                     retry_percentage_value;
    bool                         built_in_image_available;
}MDM_TOC_CONFIG;

typedef struct _MDM_TNL_TOC_CONFIG_
{
    uint32_t                     max_index_file_request;
    API_MDM_RETRIEVAL_SOURCE     index_source_type;
    uint32_t                     index_monitor_timeout;
    uint32_t                     index_error_timeout;
    uint32_t                     random_server_reqtime;
    uint32_t                     avoid_hog_timeout;
    uint32_t                     retry_count;
    uint32_t                     retry_interval;
    uint32_t                     medialist_retrial_count;
    uint32_t                     retry_percentage_value;
    uint8_t                      delimiter_buffer[1];
    uint32_t                     media_file_size_in_KB;
    uint32_t                     max_buffer_size;
    uint32_t                     indx_retrial_multiplier_value;
    uint8_t*                     mediainfo_path;
    bool                         built_in_image_available;
}MDM_TNL_TOC_CONFIG;

typedef struct _MDM_ASSET_PROP_THUMBNAIL_DETAILS_
{
    MDM_INT_STATE                state;
    API_MDM_Response_Handle      response_handle;
    uint32_t                     tnl_bfs_toc_index;
    uint32_t                     tnl_hdd_toc_index;
    uint32_t                     tnl_hdd_cfg_index;
    uint32_t                     tnl_bfs_cfg_index;
    uint32_t                     thumbnail_mask_config;
    uint32_t                     region_id;
    uint32_t                     catalogue_id;
    uint8_t                      version[MDM_INT_MAX_VERSION];
    uint32_t                     index_flag;
    uint32_t                     alarm_monitor_handle;
    uint32_t                     alarm_err_timeout_handle;
    uint32_t                     alarm_random_req_handle;
    uint32_t                     alarm_self_posting;
    uint32_t                     alarm_cmdc_retry_handle;
    uint32_t                     cmdc_retry_count;
    uint32_t                     count;
    uint32_t                     present_chunk;
    uint32_t                     num_assets_in_chunk;
    uint32_t                     cnt_index;
    uint32_t                     collection_status;
    uint32_t                     region_id_handle;
    bool                         download_status;
    bool                         hdd_active;
}MDM_ASSET_PROP_THUMBNAIL_DETAILS;


typedef struct _MDM_ASSET_PROP_TYPE_THUMBNAIL_CONFIG_DETAILS_
{
    MDM_ASSET_PROP_COMMON_CONFIG common;
    MDM_RETRIEVAL_SOURCE_CONFIG  download_source;
    MDM_TOC_CONFIG               index_config;
}MDM_ASSET_PROP_TYPE_THUMBNAIL_CONFIG_DETAILS;


typedef struct _MDM_ASSET_PROP_TYPE_LOGO_
{
    API_MDM_ASSET_PROP_TYPE     asset_prop_type;
    union
    {
        MDM_ASSET_PROP_SERVICE_LOGO_TYPE   service_logo;
        MDM_ASSET_PROP_THUMBNAIL_DETAILS thumbnail_logo;
    }asset_type;
}MDM_ASSET_PROP_TYPE_LOGO;

typedef struct _MDM_PL_EV_ALARM_
{
#ifdef ENABLE_LP64_SUPPORT
   uintptr_t                 user_tag;
#else
   uint32_t                 user_tag;
#endif
   SYSTEMALARM_ALARM_HANDLE handle;
} MDM_PL_EV_ALARM;

#define MDM_INT_EVENT_BASE                          (0x0)

/******************************************************************************
##############################################################
#                  MDM Events
##############################################################
******************************************************************************/

/*
 * last byte should be used for client type & message priority
 *
 * |---4 bits --------4 bits------ 2 bits -----6 bits--------- 16 bits ------|
 *    client type      source     priority    Reserved         event value
 *
 * Client type --> TNL,CHL...
 * Source      --> MHC,CMDC,HTTP...
 * priority    --> LOW,HIGH
 * Event       --> Image downloaded/....
 */
#define MDM_INT_EV_MDM_BASE (0x00001000)

/* dummy event */
#define MDM_INT_EV_DUMMY_MESSAGE                0x1FFF

#define MDM_INT_EV_ASSET_CONFIG                         (MDM_INT_EV_MDM_BASE + 1)
#define MDM_INT_EV_ONDEMAND_REQUEST                     (MDM_INT_EV_MDM_BASE + 2)
#define MDM_INT_EV_RESUME                               (MDM_INT_EV_MDM_BASE + 3)
#define MDM_INT_EV_ALARM                                (MDM_INT_EV_MDM_BASE + 4)
#define MDM_INT_EV_DELETE_DIR_COMPLETE                  (MDM_INT_EV_MDM_BASE + 5)
#define MDM_INT_EV_SUSPEND_DISK                         (MDM_INT_EV_MDM_BASE + 6)
#define MDM_INT_EV_INITIALIZE                           (MDM_INT_EV_MDM_BASE + 7)
#define MDM_INT_EV_ETHERNET_STATUS                      (MDM_INT_EV_MDM_BASE + 8)
#define MDM_INT_EV_VALIDATE_DB_FILE                     (MDM_INT_EV_MDM_BASE + 9)
#define MDM_INT_EV_CATALOGUE_ID_AVAILABLE               (MDM_INT_EV_MDM_BASE + 0x0A)
#define MDM_INT_EV_TOC_ACQUIRED                         (MDM_INT_EV_MDM_BASE + 0x0B)
#define MDM_INT_EV_PARTIAL_RECORDS_DELETED              (MDM_INT_EV_MDM_BASE + 0x0C)
#define MDM_INT_EV_ALL_RECORDS_DELETED                  (MDM_INT_EV_MDM_BASE + 0x0D)
#define MDM_INT_EV_FILE_DOWNLOAD_SUCCESS                (MDM_INT_EV_MDM_BASE + 0x0E)
#define MDM_INT_EV_FILE_DOWNLOAD_FAILED                 (MDM_INT_EV_MDM_BASE + 0x0F)
#define MDM_INT_EV_TOC_IMAGE_DOWNLOAD_COMPLETED         (MDM_INT_EV_MDM_BASE + 0x10)
#define MDM_INT_EV_TOC_ERROR                            (MDM_INT_EV_MDM_BASE + 0x11)
#define MDM_INT_EV_OOB_DATA_ACQUIRED                    (MDM_INT_EV_MDM_BASE + 0x12)
#define MDM_INT_EV_OOB_DATA_ERROR                       (MDM_INT_EV_MDM_BASE + 0x13)
#define MDM_INT_EV_CATALOGUE_ERROR                      (MDM_INT_EV_MDM_BASE + 0x14)
#define MDM_INT_EV_DESTROY_ONDEMAND_REQUEST             (MDM_INT_EV_MDM_BASE + 0x15)
#define MDM_INT_EV_STORAGE_STATUS                       (MDM_INT_EV_MDM_BASE + 0x16)
#define MDM_INT_EV_SOURCE_ACTIVE_STATUS                 (MDM_INT_EV_MDM_BASE + 0x17)
#define MDM_INT_EV_TOC_RETRY_ERROR                      (MDM_INT_EV_MDM_BASE + 0x18)
#define MDM_INT_EV_HTTP_HEADER_ACQUIRED                 (MDM_INT_EV_MDM_BASE + 0x19)
#define MDM_INT_EV_CHUNK_RESPONSE                       (MDM_INT_EV_MDM_BASE + 0x1A)
#define MDM_INT_EV_CHUNK_ACQUIRED                       (MDM_INT_EV_MDM_BASE + 0x1B)
#define MDM_INT_EV_TOC_FILE_ACQUIRED                    (MDM_INT_EV_MDM_BASE + 0x1C)
#define MDM_INT_EV_CLEAR_DATA_FOR_TOC_ERROR             (MDM_INT_EV_MDM_BASE + 0x1D)
#define MDM_INT_EV_FILE_ACQUIRED                        (MDM_INT_EV_MDM_BASE + 0x1E)
#define MDM_INT_EV_RESUME_DEL_DIR                       (MDM_INT_EV_MDM_BASE + 0x1F)
#define MDM_INT_EV_ACK_SUSPEND                          (MDM_INT_EV_MDM_BASE + 0x20)
#define MDM_INT_EV_HANDLE_UPDATES                       (MDM_INT_EV_MDM_BASE + 0x21)
#define MDM_INT_EV_HANDLE_CHANGE_IN_CFG_PARAMS          (MDM_INT_EV_MDM_BASE + 0x22)
#define MDM_INT_EV_REQ_CATALOGUE_ID                     (MDM_INT_EV_MDM_BASE + 0x23)
#define MDM_INT_EV_REQ_OOB_DATA                         (MDM_INT_EV_MDM_BASE + 0x24)
#define MDM_INT_EV_RESCUE_TIMER                         (MDM_INT_EV_MDM_BASE + 0x25)
#define MDM_INT_EV_MEDIA_CHUNK_ACQUIRED                 (MDM_INT_EV_MDM_BASE + 0x26)
#define MDM_INT_EV_STORAGE_PENDING_ACTIVITES            (MDM_INT_EV_MDM_BASE + 0x27)
#define MDM_INT_EV_START_IMAGE_COLLECTION               (MDM_INT_EV_MDM_BASE + 0x28)
#define MDM_INT_EV_SET_SI_LANG                          (MDM_INT_EV_MDM_BASE + 0x29)
#define MDM_INT_EV_REQUEST_DB_DOWNLOAD                  (MDM_INT_EV_MDM_BASE + 0x30)
#define MDM_INT_EV_HTTP_RESPONSE_RECVD_WITH_OUT_PAYLOAD (MDM_INT_EV_MDM_BASE + 0x31)
#define MDM_INT_EV_HEADER_DATA_ACQUIRED                 (MDM_INT_EV_MDM_BASE + 0x32)
#define MDM_INT_EV_TOT_AVAILABLE                        (MDM_INT_EV_MDM_BASE + 0x33)
#define MDM_INT_EV_RTNPATH_CONFIG_STATUS                (MDM_INT_EV_MDM_BASE + 0x34)
#define MDM_INT_EV_MHC_ENC_HANDLING                     (MDM_INT_EV_MDM_BASE + 0x35)
#define MDM_INT_EV_MHC_ENC_START                        (MDM_INT_EV_MDM_BASE + 0x36)
#define MDM_INT_EV_MHC_ENC_SIGNAL_STATUS                (MDM_INT_EV_MDM_BASE + 0x37)
#define MDM_INT_EV_MHC_ENC_XCONN_CHANGE                 (MDM_INT_EV_MDM_BASE + 0x38)
#define MDM_INT_EV_MHC_ENC_SECTION_ACQUIRED             (MDM_INT_EV_MDM_BASE + 0x39)
#define MDM_INT_EV_ENC_HDD_INIT                         (MDM_INT_EV_MDM_BASE + 0x40)
#define MDM_INT_EV_ENC_SET_POSTER_ACQ_INFO              (MDM_INT_EV_MDM_BASE + 0x41)
#define MDM_INT_EV_ENC_DELETE_POSTER                    (MDM_INT_EV_MDM_BASE + 0x42)
#define MDM_INT_EV_RMDIR_ON_BOOTUP                      (MDM_INT_EV_MDM_BASE + 0x43)
#define MDM_INT_EV_RMDIR_BOOTUP_DELETION_STATUS         (MDM_INT_EV_MDM_BASE + 0x44)


typedef struct _MDM_PL_MHC_ENC_START_
{
    uint32_t data;
} MDM_PL_MHC_ENC_START;

typedef struct _MDM_PL_MHC_ENC_SIGNAL_STATUS_
{
    uint32_t xconn;
    uint32_t signal_status;
} MDM_PL_MHC_ENC_SIGNAL_STATUS;

typedef struct _MDM_PL_MHC_ENC_XCONN_CHANGE_
{
    uint32_t xconn;
} MDM_PL_MHC_ENC_XCONN_CHANGE;

typedef struct _MDM_PL_MHC_ENC_SECTION_ACQUIRED_
{
    uint32_t session_handle;
    uint32_t section_data;
    uint16_t pid;
} MDM_PL_MHC_ENC_SECTION_ACQUIRED;

typedef struct _MDM_PL_MHC_ENC_HANDLING_
{
    uint32_t handle_type;
    uint32_t handle;
    uint32_t event;
    uintptr_t data;
} MDM_PL_MHC_ENC_HANDLING;


typedef struct _MDM_PL_EV_ONDEMAND_REQUEST_
{
    MDM_REQUEST_ASSET_INFO  req_info;
    uint32_t                session_handle;
} MDM_PL_EV_ONDEMAND_REQUEST;

#define MDM_INT_EV_DELETE_TNL_CACHE                (MDM_INT_EV_MDM_BASE + 4)
typedef struct _MDM_PL_EV_DELETE_TNL_CACHE_
{
    API_MDM_ASSET_PROP_TYPE  asset_prop_type;
    uint32_t                 region_id;
    uint32_t                 catalogue_id;
    uint8_t                 version[MDM_INT_MAX_VERSION];
}MDM_PL_EV_DELETE_TNL_CACHE;


#define MDM_INT_EV_BUILDTNLINDEX                    (MDM_INT_EV_MDM_BASE + 5)
typedef struct _MDM_PL_EV_BUILDTNLINDEX_
{
    API_MDM_ASSET_PROP_TYPE asset_prop_type;

}MDM_PL_EV_BUILDTNLINDEX;


#define MDM_INT_EV_CML_ACQUIRED                     (MDM_INT_EV_MDM_BASE + 6)

typedef struct _MDM_PL_EV_CMLACQUIRED_
{
    API_MDM_ASSET_PROP_TYPE asset_prop_type;
    API_MDM_Response_Handle response_handle;
    uint32_t                asset_count;
}MDM_PL_EV_CMLACQUIRED;


#define MDM_INT_EV_TOC_COMPLETE                      (MDM_INT_EV_MDM_BASE + 7)
typedef struct _MDM_PL_EV_TOC_COMPLETE_
{
    API_MDM_ASSET_PROP_TYPE asset_prop_type;

}MDM_PL_EV_TOC_COMPLETE;


typedef struct _MDM_PL_EV_RESUME_
{
    API_MDM_ASSET_PROP_TYPE asset_prop_type;

}MDM_PL_EV_RESUME;


#define MDM_INT_EV_HOUSEKEEP_TOC_COMPLETE               (MDM_INT_EV_MDM_BASE + 9)

typedef struct _MDM_PL_HOUSEKEEP_TOC_COMPLETE_
{
    API_MDM_ASSET_PROP_TYPE     asset_prop_type;
}MDM_PL_HOUSEKEEP_TOC_COMPLETE;


#define MDM_INT_EV_TOC_DOWNLOAD_COMPLETE                (MDM_INT_EV_MDM_BASE + 10)

typedef struct _MDM_PL_TOC_DL_COMPLETE_
{

    API_MDM_ASSET_PROP_TYPE asset_prop_type;
    uint32_t                no_of_asset;
}MDM_PL_TOC_DL_COMPLETE;

#define MDM_INT_EV_HOUSEKEEP_TOC_DOWNLOAD_COMPLETE      (MDM_INT_EV_MDM_BASE + 11)

typedef struct _MDM_PL_HOUSEKEEP_TOC_DL_COMPLETE_
{
    API_MDM_ASSET_PROP_TYPE     asset_prop_type;
}MDM_PL_HOUSEKEEP_TOC_DL_COMPLETE;


typedef struct _MDM_PL_EV_CATALOGUE_ID_
{
    API_MDM_ASSET_PROP_TYPE asset_prop_type;
    API_MDM_Response_Handle response_handle;
}MDM_PL_EV_CATALOGUE_ID;

#define MDM_INT_EV_VALIDATE_FILE                        (MDM_INT_EV_MDM_BASE + 13)
typedef struct _MDM_PL_EV_VALIDATE_FILE_
{
    API_MDM_ASSET_PROP_TYPE asset_prop_type;
}MDM_PL_EV_VALIDATE_FILE;

#define MDM_INT_EV_RESUME_ONDEMAND_REQ                  (MDM_INT_EV_MDM_BASE + 14)
typedef struct _MDM_PL_EV_RESUME_ONDEMAND_REQ_
{
    API_MDM_ASSET_PROP_TYPE asset_prop_type;
}MDM_PL_EV_RESUME_ONDEMAND_REQ;


#define MDM_INT_EV_ASSET_DELETE                         (MDM_INT_EV_MDM_BASE + 15)
typedef struct _MDM_PL_EV_ASSET_DELETE_
{
   API_MDM_ASSET_PROP_TYPE  asset_prop_type;
   MDM_REQUEST_ASSET_INFO*  req_info;
   uint8_t *                data_ptr;
} MDM_PL_EV_ASSET_DELETE;

#define MDM_INT_EV_CML_ERROR                            (MDM_INT_EV_MDM_BASE + 17)
typedef struct _MDM_PL_EV_CML_ERROR_
{
   API_MDM_ASSET_PROP_TYPE  asset_prop_type;
} MDM_PL_EV_CML_ERROR;

typedef struct MDM_PL_EV_CATALOGUE_ERROR
{
   API_MDM_ASSET_PROP_TYPE  asset_prop_type;
} MDM_PL_EV_CATALOGUE_ERROR;

#define MDM_INT_EV_IMAGE_REQUEST                      (MDM_INT_EV_MDM_BASE + 19)
typedef struct _MDM_PL_EV_IMAGE_REQUEST_
{
   API_MDM_ASSET_PROP_TYPE  asset_prop_type;
} MDM_PL_EV_IMAGE_REQUEST;

#define MDM_INT_EV_DOWNLOAD_BASE                        (MDM_INT_EVENT_BASE + 0x100)

typedef struct _MDM_PL_DOWNLOAD_COMPLETE_
{
    API_MDM_ASSET_PROP_TYPE asset_prop_type;
    OBJ_TAG                 handle;
    ULONG                   size;
    UBYTE *                 data_ptr;
} MDM_PL_DOWNLOAD_COMPLETE;

typedef struct _MDM_PL_DOWNLOAD_FAILED_
{
    API_MDM_ASSET_PROP_TYPE asset_prop_type;
    OBJ_TAG                 handle;
    STATUS                  status;
} MDM_PL_DOWNLOAD_FAILED;

typedef struct _MDM_PL_TOC_FILE_ACQUIRED_
{
    uint32_t    session_handle;
    uint8_t*    file_name;
} MDM_PL_TOC_FILE_ACQUIRED;

typedef struct _MDM_PL_DATA_CLEAR_FOR_TOC_ERROR_
{
    uint32_t    session_handle;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t    client_src_handle;
#else
    uint32_t    client_src_handle;
#endif /* ENABLE_LP64_SUPPORT */
} MDM_PL_DATA_CLEAR_FOR_TOC_ERROR;

typedef struct _MDM_IP_SERVICE_REF_
{
    uint16_t    onid;
    uint16_t    tsid;
    uint16_t    sid;
    uint32_t    image_mask;
    uint8_t     content_identifier[MDM_MAX_IDENTIFIER_LENGTH];
    uint8_t     *unaligned_data;
} MDM_IP_SERVICE_REF;

typedef struct _MDM_CHL_ALARM_
{
   uint32_t session_handle;
   uint32_t evt_msg;
} MDM_CHL_ALARM;

#define MDM_INT_ASSET_PROP_TYPE_CONFIG_FLAG_SET     (0x0001)
#define MDM_INT_ASSET_PROP_TYPE_CONFIG_FLAG_RESET   (0x0002)
#define MDM_INT_ASSET_PROP_TYPE_CONFIG_FLAG_CLEAR   (0x0004)

#define MDM_SET_FLAG(flag, bit_mask)    ((flag) |= (bit_mask))
#define MDM_RESET_FLAG(flag, bit_mask)  ((flag) &= ~(bit_mask))
#define MDM_IS_FLAG_SET(flag, bit_mask) ((flag) & (bit_mask))


/* Flag which is a char variable of Update Status structure */
#define MDM_TNL_FLAG_STATUS_DOWNLOADED     (0x01)        /* When Download Done by the HTTP */
#define MDM_TNL_FLAG_STATUS_PERSISTENT     (0x02)        /* When Storing Gets Completed */
#define MDM_TNL_FLAG_STATUS_TOC_UPDATE     (0x04)        /* This Flag tells whether data has to Store in TOC */
#define MDM_TNL_FLAG_STATUS_COMPLETE       (0x08)        /* When Full Process Completed */


#define MDM_SET_PRIORITY(msg_event,priority)    ( msg_event |= ((uint32_t)priority << 22))
#define MDM_GET_PRIORITY(msg_event)             (( msg_event & 0x00C00000) >> 22)

MDM_INT_STATUS MDM_PostEventToMDM (
                    uint32_t event,
                    void * payload,
                    uint16_t payload_size );

MDM_INT_STATUS MDM_MDXCIM_Initialize(void);

MDM_INT_STATUS MDM_MDXCIM_Thumbnail_ProcessMsg(
                                        uint32_t    event,
                                        void *      event_payload,
                                        uint32_t    payload_size );

MDM_INT_STATUS MDM_MDXCIM_TNLReadSetConfiguration(
                        uint32_t                    config_handle,
                        API_MDM_RETRIEVAL_SOURCE*   index_source_type,
                        API_MDM_RETRIEVAL_SOURCE*   image_source_type);

MDM_INT_STATUS MDM_MDXCIM_UpdateEthernetStatus(void *payload);

MDM_INT_STATUS MDM_MDXCIM_ProcessMsg(
                            uint32_t    event,
                            void *      event_payload,
                            uint32_t    payload_size);

void MDM_MDXCIM_GetCollectionStatus(bool *col_status);

MDM_INT_STATUS MDM_MDXCIM_TNLProcessSpinUp(bool power_state);

MDM_INT_STATUS MDM_MDXCIM_OpenClient(void);
MDM_INT_STATUS MDM_MDXCIM_TNLProcessFormat(void);

void MDM_CTRL_PostTimerMsg(void);

MDM_INT_STATUS MDM_ENC_ProcessMsg( uint32_t event, void *event_payload, uint32_t payload_size);

#ifdef ENABLE_ENC_POSTER_FILTERING_SUPPORT
MDM_INT_STATUS MDM_ENC_StartAcquisition(void);
#endif

#ifdef MDM_MOCK_ENABLED
MDM_INT_STATUS MDM_MOCK_GetTNLProperty(
                MDM_ASSET_PROP_THUMBNAIL_DETAILS * asset_tnl_property);

MDM_INT_STATUS MDM_MOCK_ResetTNLProperty(void);
#endif

#endif /* __MDM_MDXCIM_INTERFACE__ */



