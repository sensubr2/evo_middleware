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
*  Task/Module Name     : Channel logo client
*  File Name            : mdm_chl_cm_client.h
*  Author               : Sirajbabu S
*  Originated           : 11/12/2012
*
*  Description          : This file will have all the internal MDM implementation
*                         for cache manager - for downloading, managing downloads,
*                         storing to storage, updations, deletions of all cache
*                         management - images and data
******************************************************************************/

#ifndef __INC_MDM_CHL_CM_CLIENT__
#define __INC_MDM_CHL_CM_CLIENT__

#ifdef __cplusplus
extern "C" {
#endif

/* CSN -> Config Section Name */
#define MDM_CHL_CSN_ENABLED                         "MDM_CHL_ENABLED"

#define MDM_CHL_CSN_SOURCE_TYPE                     "MDM_CHL_SOURCE_TYPE"

#define MDM_CHL_CSN_REQ_AT_TIME                     "MDM_CHL_MAX_REQUEST_AT_TIME"

#define MDM_CHL_CSN_TOC_REQ_AT_TIME                 "MDM_CHL_MAX_TOC_REQUEST_AT_TIME"

#define MDM_CHL_CSN_MAX_DELETE_COUNT                "MDM_CHL_MAX_DELETE_CNT"

#define MDM_CHL_CSN_MAX_SIZE_OF_IMAGES              "MDM_CHL_MAX_SIZE_OF_IMAGES"

#define MDM_CHL_CSN_MAX_NUM_OF_IMAGES               "MDM_CHL_MAX_NUM_OF_IMAGES"

#define MDM_CHL_CSN_MAX_NUM_RETRY                   "MDM_CHL_MAX_NUM_RETRY"

#define MDM_CHL_CSN_INDEX_FILE_SOURCE_TYPE          "MDM_CHL_INDEX_FILE_SOURCE_TYPE"

#define MDM_CHL_CSN_INDEX_FILE_RETRIEVAL_TYPE       "MDM_CHL_INDEX_FILE_RETRIEVAL_TYPE"

#define MDM_CHL_CSN_RANDOM_SERVER_REQ_TIME          "MDM_CHL_RANDOM_SERVER_REQ_TIME"

#define MDM_CHL_CSN_INDEX_MONITOR_TIMEOUT           "MDM_CHL_INDEX_MONITOR_TIMEOUT"

#define MDM_CHL_CSN_INDEX_ERROR_TIMEOUT             "MDM_CHL_INDEX_ERROR_TIMEOUT"

#define MDM_CHL_CSN_HTTP_TIMEOUT_VAL                "MDM_CHL_MDA_HTTP_TIMEOUT_VALUE"

#define MDM_CHL_CSN_HTTP_NUM_AUTOREDIRECTION        "MDM_CHL_MDA_HTTP_NUM_OF_AUTO_REDIRECTION"

#define MDM_CHL_CSN_SCHEMA_VERSION                  "MDM_CHL_SCHEMA_VERSION"

#define MDM_CHL_CSN_FEATURE_CONFIG                  "MDM_CHL_FEATURE_CONFIG"

#define MDM_CHL_CSN_TOC_STORAGE_TYPE                "MDM_CHL_TOC_STORAGE_TYPE"

#define MDM_CHL_CSN_IMAGE_STORAGE_TYPE              "MDM_CHL_IMAGE_STORAGE_TYPE"

#define MDM_CHL_CSN_MAX_CLIENT_REQUEST              "MDM_CHL_MAX_CLIENT_CHL_REQUEST"

#define MDM_CHL_CSN_MAX_INDEX_CMDC_RETRY            "MDM_CHL_MAX_INDEX_CMDC_RETRY"

#define MDM_CHL_CSN_MAX_INDEX_CMDC_RETRY_INTERVAL   "MDM_CHL_MAX_INDEX_CMDC_RETRY_INTERVAL"

#define MDM_CHL_CSN_MAX_MIME_TYPE_COUNT             "MDM_CHL_MAX_MIME_TYPE_SUPPORT"

#define MDM_CHL_CSN_RETRY_PERCENTAGE_VALUE          "MDM_CHL_RETRY_PERCENTAGE_VALUE"

#define MDM_CHL_CSN_MIME_TYPE                       "MDM_CHL_MIME_TYPE"

#define MDM_CHL_CSN_CONFIG_QUOTA_HIGH               "MDM_CHL_CONFIG_QUOTA_HIGH_IN_BYTES"

#define MDM_CHL_CSN_CONFIG_QUOTA_LOW                "MDM_CHL_CONFIG_QUOTA_LOW_IN_BYTES"

#define MDM_CHL_CSN_BUILD_IN_AVAILABLE              "MDM_CHL_BUILT_IN_IMAGE"

#define MDM_CHL_CSN_BUFFER_SIZE_IN_KB               "MDM_CHL_BUFFER_SIZE_IN_KB"

#define MDM_CHL_CSN_HTTP_ALIGNMENT_SIZE             "MDM_CHL_HTTP_ALIGNMENT_SIZE"

#define MDM_CHL_CSN_HOG_TIMEOUT                     "MDM_CHL_INDEX_HOG_TIMEOUT"

#define MDM_CHL_CSN_ENHANCED_LOGO                   "MDM_CHL_ENHANCED_LOGO"

#define MDM_CHL_IMAGE_DOWNLOAD_HOG_TIME             "MDM_CHL_IMAGE_DOWNLOAD_HOG_TIME"

#define MDM_CHL_CSN_SERVICE_MEDIA_SERVER_HTTP_HOST_HEADER "MDM_CHL_SERVICE_MEDIA_SERVER_HTTP_HOST_HEADER"

#define MDM_CHL_CSN_DB_PATH                         "MDM_CHL_DB_PATH"

#define MDM_CHL_CSN_FILE_SCHEME_TAG                 "MDM_CHL_FILE_SCHEME_TAG"

#define MDM_CHL_CSN_MOUNT_FS_SIZE                    "MDM_CHL_MOUNT_FS_SIZE"

#define MDM_CHL_MAX_STROAGE_FILE_LENGTH             (40)

#define MDM_CHL_MAX_DIRECTORY_PATH_LENGTH           (20)

#define MDM_CHL_MAX_TOC_FILE_NAME_LENGTH            (30)

/* max size of toc in storage for ffs 300 Kb */
#define MDM_CHL_MAX_TOC_SIZE_IN_STORAGE             (307200)

/* max size of toc in storage for ffs 12 Kb */
#define MDM_CHL_MAX_CFG_SIZE_IN_STORAGE             (1024 * 12)

/* ofs:// */
#define MDM_OFS_TAG_LENGTH                          (6)

/* cfg file name */
#define MDM_CFG_DB_FILE_NAME                        ("chl_cfg.db")
/* toc file name */
#define MDM_TOC_DB_FILE_NAME                        ("chl_toc.db")

#define MDM_CHL_BFS_CONFIG_FILE                     "chl_cfg.db"
/* toc file name*/
#define MDM_CHL_BFS_TOC_FILE                        "chl_toc.db"

#define MDM_CHL_BFS_DEFAULT_PATH_PREFIX             "c:"

#define MDM_CHL_BFS_DEFAULT_FILE_SCHEME             "bfs://"

/* max size of hash key for channel logo */
#define MDM_CHL_SIZE_OF_HASH                        (11)

/* max length of MIME type in cfg */
#define MDM_MAX_MIME_TYPE_LENGTH_IN_CFG             (21)

/* max length of region id */
#define MDM_MAX_REGION_ID_STRING_LENGTH             (11)

/* keep 15 mins for SOURCE INACIVE RETRY */
#define MDM_CHL_MAX_SOURCE_INACTIVE_RETRY_TIMER_VALUE (15 * 60 * 1000)

/* spin up status */
#define MDM_CHL_STORAGE_SPIN_UP                     (false)

/* spin down status */
#define MDM_CHL_STORAGE_SPIN_DOWN                   (true)

/* the size of the toc file */
#define MDM_CHL_DB_TOC_FILE_SIZE                    (500 *1024)

/* the size of the cfg file */
#define MDM_CHL_DB_CFG_FILE_SIZE                    (3*1024)

/* the size of the extra buffer*/
/*Need this extra reserved buffer in the scenario when all the existing channel logo list is modified from the HE. In this case,
we need to hold all new + old service line up until delete the old service line up. To manage this worst case, we are holding this 1MB*/
#define MDM_CHL_RESERVED_QUOTA_BUFFER (1 * 1024 * 1024)

/* keep 45 mins for CHL IDLE Timeout */
#define MDM_CHL_MAX_IDLE_TIMEOUT                    (45 * 60)

/* keep 300 millisec for CHL IDLE Timeout */
#define MDM_CHL_MAX_RESCUE_TIMER_TIMEOUT            (300)

/* chennal logo client id with SAM */
#define MDM_CHL_SAM_CLIENT_ID                       8

/* chennal logo directory name */
#define MDM_CHL_COMMON_DIRECTORY_NAME               ("MDMCL")

/* default time delay between each image download */
#define MDM_CHL_DEFAULT_IMAGE_DOWNLOAD_HOG_TIME     300

/* Enum to list the status of region */
typedef enum _MDM_REGION_ID_STATUS_
{
    MDM_REGION_ID_UNDEF         = 0U,   /* invalid region id         */
    MDM_REGION_ID_ADDED         = 1U,   /* region added newly case   */
    MDM_REGION_ID_REMOVED       = 2U,   /* region removed case       */
    MDM_REGION_ID_CHANGED       = 3U,   /* region id changed case    */
    MDM_REGION_ID_NO_CHANGES    = 4U,   /* no change in given region */
    MDM_REGION_ID_END                   /* invalid region id         */
} MDM_REGION_ID_STATUS;

/* Enum to list the type of channel logo */
typedef enum _MDM_CHL_TYPE_
{
    MDM_CHL_TYPE_UNDEF     = 0U,   /* invalid channel logo type */
    MDM_CHL_TYPE_I_WAY     = 1U,   /* channel logo one way */
    MDM_CHL_TYPE_II_WAY    = 2U,   /* channel logo two way */
    MDM_CHL_TYPE_END               /* invalid channel logo type */
} MDM_CHL_TYPE;

/* struct will hold all information about xml details which will be
 * used for channel logo one way */
typedef struct _MDM_CHL_XML_DETAILS_
{
    uint32_t                    xml_version;            /* channel logo version in xml */

#ifdef CMCF_CHL_XML_PARSING
    uint32_t                    num_services_in_xml;    /* number of services in xml */
    uint32_t                    num_services_parsed;    /* number of services retrieved from xml */
    SYSTEMUTIL_CTX_Context      chl_context;            /* context of xml */
    SYSTEMUTIL_XML_Document_t   chl_doc;                /* document pointer of xml */
    SYSTEMUTIL_XML_NodeList_t   service_list;           /* all logo list pointer */
#else
    uint32_t                    xml_buffer_size;    /* size of xml buffer */
    uint32_t                    xml_parsed_size;    /* number of services retrieved from xml */
    uint8_t *                   xml_buffer;
#endif /* CMCF_CHL_XML_PARSING */
} MDM_CHL_XML_DETAILS;

/* Enum to list the status of region */
typedef enum _MDM_CHL_MASK_VALUE_
{
    MDM_CHL_MASK_VALUE_START    = 0U,   /* region added newly case   */
    MDM_CHL_CFG_READ_DONE       = 1U,   /* this will tell, whether chl cfg read is over or not */
    MDM_CHL_FIRST_BOX_BOOT_UP   = 2U,   /* this will tell, whether first box boot up or not */
    MDM_CHL_VALIDATE_DB_DONE    = 4U,   /* we have to do validation on db */
    MDM_CHL_DB_CORRUPTED        = 8U,   /* chl db corrupted & don't do any other work until MDM_CHL_VALIDATE_DB_DONE  */
    MDM_CHL_XML_PARSING_INPROGRESS = 16U, /* Parsing xml in progress for version */
    MDM_CHL_TIMER_SET           = 32U,  /* which will tell, whether Update timer has set or not  */
    MDM_CHL_MASK_VALUE_END              /* invalid region id         */
} MDM_CHL_MASK_VALUE;

/* CHL state depending on the source status */
typedef enum _MDM_CHL_SOURCE_STATE_
{
    MDM_CHL_SOURCE_STATE_UNDEF    = 0,     /* invalid CHL state */
    MDM_CHL_SOURCE_STATE_RUNNING  = 1,     /* CHL is runing */
    MDM_CHL_SOURCE_STATE_SUSPEND  = 2,     /* CHL is in suspended state because of source being inactive */
    MDM_CHL_SOURCE_STATE_END      = 3      /* invalid CHL state */
} MDM_CHL_SOURCE_STATE;

/* CHL state depending on the source status */
typedef enum _MDM_CHL_STORAGE_AWAITING_STATE_
{
    MDM_CHL_STORAGE_AWAITING_UNDEF                  = 0,     /* invalid CHL state */
    MDM_CHL_STORAGE_AWAITING_FOR_CONFIG             = 1,     /* need to do configuration with CM */
    MDM_CHL_STORAGE_AWAITING_FOR_DOWNLOAD_START     = 2,     /* waiting to start download once storage is active */
    MDM_CHL_STORAGE_AWAITING_TO_RESTART_COLLECTION  = 3,     /* waiting to re-start entire collection once storage is active */
    MDM_CHL_STORAGE_AWAITING_ACTION_ALARM_TIMER     = 4,     /* waiting to call action alarm handle once storage is active */
    MDM_CHL_STORAGE_AWAITING_END                    = 5      /* invalid CHL storage state */
} MDM_CHL_STORAGE_AWAITING;

/* structure will hold all information of channel logo which are present in mdm.cfg */
typedef struct _MDM_CHL_CONFIG_DETAILS_
{
    MDM_ASSET_PROP_COMMON_CONFIG common;            /* holding information about toc/image  which is present mdm.cfg */
    MDM_RETRIEVAL_SOURCE_CONFIG  download_source;   /* holding information about download which is present mdm.cfg */
    MDM_TOC_CONFIG               index_config;      /* holding information about toc  which is present mdm.cfg */
} MDM_CHL_CONFIG_DETAILS;

/* structure will hold information of client like instance */
typedef struct _MDM_CHL_CLIENT_DATA_
{
    API_MDM_INSTANCE    instance;       /* instance value */
} MDM_CHL_CLIENT_DATA;

/* structure will hold one time config information with CM */
typedef struct _MDM_CHL_ONE_TIME_CONFIG_PARAM_
{
    uint32_t *                          download_toc_info;
    MDM_CHL_TOC_SCHEMA *                toc_schema;
    MDM_DBE_RETRIVAL_INFO *             db_retrival_info;
    MDM_DBE_RETRIVAL_INFO *             image_retrival_info;
    MDM_HTTP_DATA_FOR_ASSET_DOWNLOAD *  http_info;
} MDM_CHL_ONE_TIME_CONFIG_PARAM;

/* structure will hold information of channel logo client*/
typedef struct _MDM_CHL_CONFIG_PARAMS_
{
    uint32_t                        image_retry_cnt;    /* how many time we have to retry for image incase of not meeting 'n'% */
    uint32_t                        row_unique_val;     /* this is file name */
    uint8_t                         random_server_req;  /* to avoid network congestion incase of all box booting at same time ( power off/ on case) */
    uint8_t                         collection_status;  /* whether BG image collection completed or not. application may ask this and do fast naviation if it is true */
    uint8_t                         is_box_boot;        /* if true, need to load cfg data and set it to CM */
    uint8_t                         spin_down_status;   /* true, if spinned down. Otherwise false */
    uint8_t*                        all_mime_type;      /* which will have all mime type from cfg */
    uint32_t                        boot_up_mask_value; /* this will have all boot up mask like DB validation done, cfg done ... */
    uint32_t                        is_update_timer;    /* whether update timer got registered or not */
    uint32_t                        is_storage_hdd;     /* do we have any access on hdd like toc/cfg/image. This is introduced for one way */
    uint32_t                        quota_available_size;/* the quota available at any point of time during processing*/
    uint8_t                         enhanced_channel_logo;/* if defined then enhanced channel logos will be loaded */
	MDM_STORAGE_STATUS              storage_state;      /* holding the status of storage */
    MDM_CM_SESSION_HANDLE           bg_session_handle;  /* it will have all data which required to collect BG images */
    MDM_DBE_HANDLE                  dbe_handle;         /* db engine handle which is retruned by database engine while registering */
    MDM_DB_HANDLE                   toc_db_handle;      /* toc file handle */
    MDM_DB_HANDLE                   cfg_db_handle;      /* cfg file handle */
    MDM_CHL_XML_DETAILS             xml_details;        /* in case of I way we required to keep all information about xml */
    MDM_CHL_TYPE                    chl_type;           /* this will tell, whether current config is I way or II way */
    MDM_ALARM_PAYLOAD               alarm_payload;      /* holding alarm information once BG completed and this is like monitoring timer */
    MDM_CHL_CONFIG_DETAILS          cfg_info;           /* holding all mdm.cfg information which are related to channel logo */
    SYSTEMALARM_ALARM_HANDLE        alarm_handle;       /* alaram handle which is returned by set timer */
    MDM_CHL_ASSET_CONFIG_INFO *     localization_info;  /* application information will be stored here.if corruption happend, App wont set all config. that time this buffer will be used */
    MDM_CHL_ONE_TIME_CONFIG_PARAM   one_time_config;    /* these are all one time configuration with CM */
    MDM_CM_DOWNLOAD_TYPE            chl_collection_status; /* collection status of channel logo */
    MDM_CHL_STORAGE_AWAITING        chl_awaiting_status; /* valid if CHL is waiting for storage to turn on */
} MDM_CHL_CONFIG_PARAMS;

/*****************************************************************************
 *  Function Name : MDM_CHL_IsBGCacheComplete
 *****************************************************************************/
 /*!
 *  \brief          This function will be called whenever application want to know
 *                  image collection completed or not. if image collection completed
 *                  then, they may do fast naviation.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  true  - if image collecton completed
 *                  false - if image collecton not completed
 *****************************************************************************/
bool MDM_CHL_IsBGCacheComplete(void);

/*****************************************************************************
 *  Function Name : MDM_CHL_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief          Action handler for channel Logo events. This api will call
 *                  corresponding function based on given  msg event
 *
 *  \param[in]      event           - message event value.
 *  \param[in]      event_payload   - event payload.
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CHL_ProcessMsg(
                            uint32_t    event,
                            void *      event_payload);

/*****************************************************************************
 *  Function Name : MDM_CHL_ReadConfiguration
 *****************************************************************************/
 /*!
 *  \brief          Read all config information from mdm.cfg which are
 *                  releated to channel logo.
 *
 *  \param[in]      config_handle     -> file handle of mdm.cfg
 *  \param[out]     index_source_type -> this value will be read from cfg and updated.
 *                                       based on this source, MDA will be initialized
 *  \param[out]     image_source_type -> this value will be read from cfg and updated.
 *                                       based on this source, MDA will be initialized
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - if failed to read value from cfg.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CHL_ReadConfiguration(
                            SYSTEMCONFIG_HANDLE         config_handle,
                            API_MDM_RETRIEVAL_SOURCE*   index_source_type,
                            API_MDM_RETRIEVAL_SOURCE*   image_source_type);

/*****************************************************************************
 *  Function Name : MDM_CHL_StorageCallback
 *****************************************************************************/
 /*!
 *  \brief          This function delete all logo information like Directory,
 *                  Index file & Config and proceed with set configuration
 *
 *  \param[in]       payload - which has asset property and it may be logo or thumbnail
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to delete/create directory
 *
 *****************************************************************************/
void  MDM_CHL_StorageCallback(
                    MDM_STORAGE_TYPE    storage_type,
                    MDM_STORAGE_STATE   storage_state,
                    MDM_STORAGE_EVENT   storage_event);

/*****************************************************************************
 *  Function Name : MDM_CHL_GetMetaData
 *****************************************************************************/
 /*!
 *  \brief          This API will return url/url list for the corresponding
 *                  service/service list which has given. Memory of the url will be
 *                  allocated by client and also caller responsiblity to
 *                  free the memory of URL( url size could be MAX_PATH_LEN).
 *
 *  \param[in]    : number_of_services      This will tell, no of services are present inside
 *                                          service_info reference
 *
 *  \param[in/out]: API_MDM_SERVICE_INFO    Reference will have service/service list
 *                                          to get url/url list
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - failed to delete/create directory
 *
 *****************************************************************************/
MDM_INT_STATUS  MDM_CHL_GetMetaData(
                            API_MDM_METADATA_CONFIG *   data_config,
                            API_MDM_PL_DATA_ACQUIRED *  data_acq_info);


/* For CUNIT */
#ifdef MDM_MOCK_ENABLED

typedef enum _MDM_FILE_TYPE_
{
    MDM_FILE_TYPE_UNDEF             = -1,
    MDM_FILE_TYPE_BFS_TOC           = 0U,
    MDM_FILE_TYPE_STORAGE_TOC       = 1U,
    MDM_FILE_TYPE_SQL_NVM_TOC       = 2U,
    MDM_FILE_TYPE_BFS_CONFIG        = 3U,
    MDM_FILE_TYPE_STORAGE_CONFIG    = 4U,
    MDM_FILE_TYPE_SQL_NVM_CONFIG    = 5U,
    MDM_FILE_TYPE_END
} MDM_FILE_TYPE;

void Test_CleanProcess( );
void Test_GetRowCount(uint32_t *row_count,MDM_FILE_TYPE file_type);
void Test_GetMonitorAlaramHandle(uint32_t *monitor_handle);
void Test_GetRetryAlaramHandle(uint32_t *retry_handle);
void Test_SetStorageStatus(uint8_t storage_status_value);
void Test_SetMaxRecordCount(uint32_t max_record);
void Test_CHL_SetBoxBootUpType(bool box_boot_up_type);
void Test_CHL_ChangeConfigParams(bool IsOneWay);
void Test_CHL_FreeXmlDocument(void);
void Test_CleanAllDB( );
#endif /* MDM_MOCK_ENABLED */

#ifdef __cplusplus
}
#endif

#endif /* __INC_MDM_CHL_CM_CLIENT__ */


