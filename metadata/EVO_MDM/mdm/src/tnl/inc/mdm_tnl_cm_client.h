/*****************************************************************************
*  Copyright (c) 2010  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Broadcast Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Product Name         : MDM
*  Task/Module Name     : Cache Manager
*  File Name            : mdm_tnl_cm_client.h
*  Author               : Pooja S
*  Originated           : 11/12/2012
*
*  Description          : This file will have all the internal MDM implementation
*                         for cache manager - for downloading, managing downloads,
*                         storing to storage, updations, deletions of all cache
*                         management - images and data
******************************************************************************/

#ifndef __INC_MDM_TNL_CLIENT__
#define __INC_MDM_TNL_CLIENT__

#ifdef __cplusplus
extern "C" {
#endif

/* TNL state depending on the source status */
typedef enum _MDM_TNL_INT_STATE_
{
    MDM_TNL_INT_STATE_UNDEF    = 0,     /* invalid TNL state */
    MDM_TNL_INT_STATE_RUNNING  = 1,     /* TNL is runing */
    MDM_TNL_INT_STATE_SUSPEND  = 2,     /* TNL is in suspended state because of source being iactivel */
    MDM_TNL_INT_STATE_END      = 3      /* invalid TNL state */
} MDM_TNL_INT_STATE;

/* TNL metadata acquisition state depending on the source status */
typedef enum _MDM_TNL_METADATA_STATE_
{
    MDM_TNL_METADATA_STATE_UNDEF                        = 0,     /* invalid TNL metadata state */
    MDM_TNL_PENDING_FOR_CATALOGUE_ID_REQUEST            = 1,     /* TNL is pending for catalogue id request */
    MDM_TNL_REQ_FOR_CATALOGUE_ID_IN_PROGRESS            = 2,     /* catalogue id request in progress */
    MDM_TNL_PENDING_FOR_OOB_MEDIA_PATH_REQUEST          = 3,     /* TNL is in pending for OOB media path retrieval */
    MDM_TNL_REQ_FOR_OOB_MEDIA_PATH_IN_PROGRESS          = 4,     /* OOB media path request in progress */
    MDM_TNL_METADATA_STATE_COMPLETE                     = 5,     /* TNL request is completed */
    MDM_TNL_AWAITING_FOR_STORAGE_TO_BE_ON_FOR_UPDATES   = 6,     /* Request for metadata for Updates will be hold till the the Storage is Up */
    MDM_TNL_AWAITING_STORAGE_TO_BE_ON_FOR_CACHING       = 7,     /* Request for metadata for Caching due to change in config params
                                                                  * will be hold till the the Storage is Up
                                                                  */
    MDM_TNL_AWAITING_FOR_STORAGE_TO_BE_ON_FOR_CAT_REQ   = 8,     /* Request for catalogue Id will be hold till the the Storage is Up */
    MDM_TNL_AWAITING_FOR_STORAGE_TO_BE_ON_FOR_OOB_REQ   = 9,     /* Request for OOB will be hold till the the Storage is Up */

    MDM_TNL_METADATA_STATE_END                          = 32     /* invalid TNL state */
} MDM_TNL_METADATA_STATE;

typedef enum _MDN_TNL_TOC_GET_RECORD_STATE_
{
   MDN_TNL_TOC_GET_RECORD_STATE_START   =  0U,  /*!< Initial Value */
   MDN_TNL_TOC_GET_RECORD_STATE_HDD     =  1U,  /*!< Data to be retrieved form HDD */
   MDN_TNL_TOC_GET_RECORD_STATE_END     =  32U  /*!< End Value */
} MDN_TNL_TOC_GET_RECORD_STATE;

typedef enum _MDM_TNL_CONFIG_STATUS_
{
    MDM_CONFIG_ADDED                    = 1U,
    MDM_CONFIG_REMOVED                  = 2U,
    MDM_CONFIG_CHANGED_FOR_CATALOGUE_ID = 3U,
    MDM_CONFIG_CHANGED_FOR_BOUQUET_ID   = 4U,
    MDM_CONFIG_NO_CHANGES               = 5U,
    MDM_CONFIG_INVALID                  = 6U
} MDM_TNL_CONFIG_STATUS;

typedef enum _MDM_TNL_DOWNLOAD_STATUS_
{
    MDM_TNL_DOWNLOAD_STATUS_UNDEF          = 0U,
    MDM_TNL_DOWNLOAD_STATUS_NOT_STARTED    = 1U,
    MDM_TNL_DOWNLOAD_STATUS_INPROGRES      = 2U,
    MDM_TNL_DOWNLOAD_STATUS_COMPLETED      = 3U,
    MDM_TNL_DOWNLOAD_STATUS_END            = 4U
} MDM_TNL_DOWNLOAD_STATUS;
typedef struct _MDM_TNL_ALARM_
{
   uint32_t session_handle;
   uint32_t evt_msg;
} MDM_TNL_ALARM;

typedef struct _MDM_TNL_URL_INFO_
{
    uint8_t* url_buffer;
}MDM_TNL_URL_INFO;

typedef struct _MDM_TNL_DOWNLOAD_DATA_
{
    uint32_t        unique_row_id;
}MDM_TNL_DOWNLOAD_DATA;

typedef struct _MDM_TNL_CONTENT_DETAILS_
{
    uint8_t* download_url;
    uint8_t content_identifier[MDM_MAX_IDENTIFIER_LENGTH];
}MDM_TNL_CONTENT_DETAILS;

typedef struct _MDM_TNL_INT_PROGRESS_DETAILS_
{
    MDM_TNL_INT_STATE   tnl_source_status;
    uint32_t            data_error_retried_count;
    uint32_t            tnl_num_url_retrieval_value;
    bool                tnl_updated_cfg_params_available;
    bool                tnl_is_storage_spinned_down;
    bool                is_caching_inprogress;
    bool                db_validation_pending;
    bool                is_dir_del_in_progress;
}MDM_TNL_INT_PROGRESS_DETAILS;

typedef struct _MDM_TNL__ASSET_PROP_TYPE_CONFIG_DETAILS_
{
    MDM_ASSET_PROP_COMMON_CONFIG    common;
    MDM_RETRIEVAL_SOURCE_CONFIG     download_source;
    MDM_TNL_TOC_CONFIG              index_config;
} MDM_TNL_ASSET_PROP_TYPE_CONFIG_DETAILS;

typedef struct _MDM_TNL_CONFIG_PARAMS_
{
    MDM_TNL_ASSET_PROP_TYPE_CONFIG_DETAILS  thumbnail_config;
    SYSTEMALARM_ALARM_HANDLE                alarm_handle;
    MDM_ALARM_PAYLOAD                       alarm_payload;
    MDM_DBE_HANDLE                          tnl_dbe_handle ;
    MDM_DB_HANDLE                           tnl_toc_db_handle;
    MDM_DB_HANDLE                           tnl_cfg_db_handle;
    MDM_TNL_CFG_SCHEMA                      tnl_cg_schema;
    MDM_CLIENT_METADATA_SET_INFO*           mdm_metadata_set_info;
    MDM_HTTP_DATA_FOR_ASSET_REQ             media_url_data;
    MDM_HTTP_DATA_FOR_ASSET_REQ*            tnl_index_config_params;
    MDM_TNL_DOWNLOAD_DATA                   tnl_download_info;
    MDM_TNL_ASSET_CONFIG_INFO*              tnl_asset_config;
    MDM_STORAGE_STATE                       storage_state;
    MDM_CM_SESSION_HANDLE                   tnl_bg_session;
    MDM_CM_TOC_PARAM *                      toc_param_data;
    MDM_CM_BG_SESSION_INFO *                bg_session_info;
    uint32_t                                image_retry_cnt;
    uint32_t                                unique_row_id;
    uint32_t                                metadata_session_handle;
    uint32_t                                schema_version;
    uint32_t                                toc_version;
    uint32_t                                quota_available_size;
    bool                                    random_server_req;
}MDM_TNL_CONFIG_PARAMS;

typedef struct _MDM_TNL_CONFIG_FILE_PARAMS_
{
    uint32_t    file_format;
    uint32_t    file_version;
    uint32_t    total_num_of_urls;
    uint32_t    max_url_len;
    uint32_t    row_delimiter;
    uint32_t    file_size_in_bytes;
}MDM_TNL_CONFIG_FILE_PARAMS;

/* structure will give all information about downloading details of Thumbnail */
typedef struct _MDM_TNL_IMG_DOWNLOADED_DETAILS_
{
    uint32_t    total_image_count;      /* total image count */
    uint32_t    success_count;          /* no of images are downloaded successfully */
    uint32_t    failure_count;          /* no of images are failed to download */
    uint32_t    last_download_time;     /* It will tell you, when was last caching done */
    uint32_t                     download_start_time;    /* It will tell you, when caching started/will start */
    MDM_TNL_DOWNLOAD_STATUS      download_status; /* It will tell you, the download status completed/not completed/In_Progress */
} MDM_TNL_IMG_DOWNLOADED_DETAILS;

/* CSN -> Config Section Name */
#define MDM_TNL_CSN_FEATURE_CONFIG                  "MDM_THUMBNAIL_FEATURE_CONFIG"

#define MDM_TNL_CSN_ENABLED                         "MDM_THUMBNAIL_ENABLED"

#define MDM_TNL_CSN_MAX_CLIENT_REQUEST              "MDM_MAX_CLIENT_THUMBNAIL_REQUEST"

/* This one is required for backward compatibility where VOD_PHASE3 is not on*/
#define MDM_TNL_CSN_MAX_CLIENT_FILE_REQUEST              "MDM_MAX_CLIENT_FILE_REQUEST"

#define MDM_TNL_CSN_MAX_SIZE_OF_IMAGES              "MDM_MAX_SIZE_OF_IMAGES"

#define MDM_TNL_CSN_TOC_REQ_AT_TIME                 "MDM_MAX_INDEX_BUILD_REQUEST_AT_TIME"

#define MDM_TNL_CSN_UPDATE_TOC_REQ_AT_TIME          "MDM_MAX_INDEX_BUILD_UPDATE_REQUEST_AT_TIME"

#define MDM_TNL_CSN_MAX_DELETE_COUNT                "MDM_TNL_MAX_DELETE_CNT"

#define MDM_TNL_CSN_MAX_NUM_OF_IMAGES               "MDM_MAX_NUM_OF_IMAGES"

#define MDM_TNL_CSN_MAX_NUM_RETRY                   "MDM_MAX_NUM_RETRY"


#define MDM_TNL_CSN_REQ_AT_TIME                     "MDM_MAX_THUMBNAIL_REQUEST_AT_TIME"

#define MDM_TNL_CSN_STORAGE_TYPE                    "MDM_TNL_STORAGE_TYPE"

#define MDM_TNL_CSN_SCHEMA_VERSION                  "MDM_SCHEMA_VERSION"

#define MDM_TNL_CSN_SOURCE_TYPE                     "MDM_SOURCE_TYPE"

#define MDM_TNL_CSN_HTTP_TIMEOUT_VAL                "MDM_MDA_HTTP_TIMEOUT_VALUE"

#define MDM_TNL_CSN_HTTP_NUM_AUTOREDIRECTION        "MDM_MDA_HTTP_NUM_OF_AUTO_REDIRECTION"

#define MDM_TNL_CSN_HTTP_BUFFER_SIZE_IN_BYTES       "MDM_TNL_HTTP_BUFFER_SIZE_IN_BYTES"

#define MDM_TNL_CSN_HTTP_ALIGNMENT_SIZE             "MDM_TNL_HTTP_ALIGNMENT_SIZE"

#define MDM_TNL_CSN_RANDOM_SERVER_REQ_TIME          "MDM_RANDOM_SERVER_REQ_TIME"

#define MDM_TNL_CSN_INDEX_ERROR_TIMEOUT             "MDM_INDEX_ERROR_TIMEOUT"

#define MDM_TNL_CSN_MAX_INDEX_CMDC_RETRY            "MDM_MAX_INDEX_CMDC_RETRY"

#define MDM_TNL_CSN_MAX_INDEX_CMDC_RETRY_INTERVAL   "MDM_MAX_INDEX_CMDC_RETRY_INTERVAL"

#define MDM_TNL_CSN_INDEX_FILE_SOURCE_TYPE          "MDM_THUMBNAIL_INDEX_FILE_SOURCE_TYPE"

#define MDM_TNL_CSN_MAX_NUM_OF_DIRECTORIES          "MDM_MAX_NO_OF_DIRECTORIES"

#define MDM_MEDIA_CFG_FILE_INFO                     "FILE_INFO"

#define MDM_MEDIA_CFG_MEDIA_INFO                    "MEDIA_INFO"

#define MDM_MEDIA_CFG_DELIMETER                     "DELIMITERS"

#define MDM_MEDIA_CFG_FILE_FORMAT                   "FILE_FORMAT"

#define MDM_MEDIA_CFG_FILE_VERSION                  "FILE_VERSION"

#define MDM_MEDIA_CFG_NUM_URLS                      "TOTAL_NUM_OF_URLS"

#define MDM_MEDIA_CFG_URL_LENGTH                    "MAX_URL_LENGTH"

#define MDM_MEDIA_CFG_ROW_DELIMITER                 "ROW_DELIMITER"

#define MDM_TNL_CSN_BUFFER_SIZE_IN_KB              "MDM_BUFFER_SIZE_IN_KB"

#define MDM_MEDIA_FILE_SIZE_IN_KB                   "MEDIA_FILE_SIZE_IN_KB"

#define MDM_TNL_CSN_INDEX_MONITOR_TIMEOUT           "MDM_INDEX_MONITOR_TIMEOUT"

#define MDM_TNL_CSN_RETRY_PERCENTAGE_VALUE          "MDM_TNL_RETRY_PERCENTAGE_VALUE"

#define MDM_TNL_CSN_HOG_TIMEOUT                     "MDM_INDEX_FILE_HOG_TIMEOUT"

#define MDM_TNL_CSN_QUOTA_HIGH                      "MDM_CLIENT_HDD_QUOTA_HIGH_IN_BYTES"

#define MDM_TNL_CSN_QUOTA_LOW                       "MDM_CLIENT_HDD_QUOTA_LOW_IN_BYTES"

#define MDM_TNL_CSN_OOB_SERVER_TYPE                 "MDM_TNL_OOB_SERVER_TYPE"

#define MDM_TNL_IMAGE_DOWNLOAD_HOG_TIME             "MDM_TNL_IMAGE_DOWNLOAD_HOG_TIME"

#define MDM_TNL_CSN_INDEX_RETRIAL_MULTIPLIER_VAL     "MDM_TNL_INDEX_RETRIAL_MULTIPLIER_VAL"

/* Thumbnail Storage URL path length */
#define MDM_TNL_STROAGE_URL_LENGTH                  (30)

/* should be changed based on storage file name. like ofs://hdd://7//MDMTNL\\tnl_toc.db */
#define MDM_TNL_MAX_TOC_FILE_NAME_LENGTH            (36)

#define MDM_TNL_MAX_DIRECTORY_PATH_LENGTH           (30)

#define MDM_TNL_COMMON_DIRECTORY_NAME               ("MDMTNL")

#define MDM_TNL_MEDIA_LIST_NAME                     ("Mlist")

/* cfg file name */
#define MDM_TNL_CFG_DB_FILE_NAME                     "tnl_cfg.db"

/* toc file name */
#define MDM_TNL_TOC_DB_FILE_NAME                     "tnl_toc.db"



/* This represents the buffer to hold the url retrived from the medialist file*/
#define TNL_URL_RETRIEVAL_AT_TIME                   (1)

#define MDM_TNL_SIZE_OF_HASH                        (15)

#define MDM_TNL_NUM_OF_BINDS_FOR_ADD_RECORD         (7)

/* TO sector Align the allocated buffer for READ/WITE operation on to HDD*/
#define SAM_SECTOR_ALIGNMENT                        (4 * 1024)

#define URL_DELIMETER                               "\n"

#define MDM_TNL_EVENT_MASK                          (0xFFFF)

/* keep 15 mins for SOURCE INACIVE RETRY */
#define MDM_MAX_SOURCE_INACTIVE_RETRY_TIMER_VALUE   (15 * 60 * 1000)

/* keep 45 mins for TNL IDLE Timeout */
#define MDM_TNL_MAX_IDLE_TIMEOUT                    (45 * 60)



/*The toc db size on disk*/
#define  MDM_DB_TOC_FILE_SIZE                       (6 * 1024 * 1024)

/*The cfg db size on disk*/
#define  MDM_DB_CFG_FILE_SIZE                       (1 * 1024)


/*The extra buffer reserved*/
#define MDM_RESERVED_QUOTA_BUFFER                   (10 * 1024 * 1024)

/* TNL client id with SAM */
#define MDM_TNL_SAM_CLIENT_ID                       7

/* default time delay between each image download */
#define MDM_TNL_DEFAULT_IMAGE_DOWNLOAD_HOG_TIME     300

MDM_INT_STATUS  MDM_TNL_Init(void);

MDM_INT_STATUS MDM_TNL_ReadConfiguration(
                            SYSTEMCONFIG_HANDLE         config_handle,
                            API_MDM_RETRIEVAL_SOURCE*   index_source_type,
                            API_MDM_RETRIEVAL_SOURCE*   image_source_type);

MDM_INT_STATUS MDM_TNL_ProcessMsg(
                            uint32_t    event,
                            void *      event_payload);

bool MDM_TNL_IsDataCollected(void);
MDM_INT_STATUS MDM_TNL_GetQuotaStatus(
                            API_MDM_QUOTA_RESPONSE  * quota_status);

MDM_INT_STATUS MDM_TNL_GetDownloadedDetails(
                            uint8_t *   downloaded_buffer,
                            uint32_t    buffer_size );

MDM_INT_STATUS  MDM_TNL_GetMetaData(
                            API_MDM_METADATA_CONFIG *   data_config,
                            API_MDM_PL_DATA_ACQUIRED *  data_acq_info);

/*****************************************************************************
 *  Function Name : MDM_TNL_IsDataBaseLoaded
 *****************************************************************************/
 /*!
 *  \brief          This api will tell whether vod db is downloaded/not.
 *
 *  \param[in/out]  none
 *
 *  \return         TRUE/FALSE
 *****************************************************************************/
bool MDM_TNL_IsDataBaseLoaded(void);


/*****************************************************************************
 *  Function Name : MDM_TNL_RegisterDownloadStatusCallback
 *****************************************************************************/
 /*!
 *  \brief               Callback funtion registered for getting Download status.
 *
 *  \param[in]           db_clbk - callback function to be rgistered for download status.
 *
 *
 *  \return              MDM_INT_STATUS_OK/MDM_INT_STATUS_NOT_OK
 *  *
 *****************************************************************************/
MDM_INT_STATUS MDM_TNL_RegisterDownloadStatusCallback(MDM_NOTIFY_DOWNLOAD_STATUS_CALLBACK_FN db_clbk);


#ifdef MDM_MOCK_ENABLED

void Test_TNL_GetMonitorAlaramHandle(uint32_t *monitor_handle);
uint32_t MDM_TNL_GetCacheStatus(void);
void Test_TNL_CleanProcess( void);


#endif

#ifdef __cplusplus
}
#endif

#endif /* __INC_MDM_TNL_CLIENT__ */
