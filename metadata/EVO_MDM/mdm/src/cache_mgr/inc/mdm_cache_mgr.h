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
*  File Name            : mdm_cache_mgr.h
*  Author               : Sirajbabu S
*  Originated           : 11/12/2012
*
*  Description          : This file will have all the internal MDM implementation
*                         for cache manager - for downloading, managing downloads,
*                         storing to storage, updations, deletions of all cache
*                         management - images and data
******************************************************************************/

#ifndef __INC_MDM_CACHE_MANAGER__
#define __INC_MDM_CACHE_MANAGER__

#ifdef __cplusplus
extern "C" {
#endif
#ifdef ENABLE_LP64_SUPPORT
#include <stdint.h>
#endif /* ENABLE_LP64_SUPPORT */

/* Client Handle Specific for each feature */
typedef uint32_t MDM_TOC_CLIENT_HANDLE;

/* Session Handle */
typedef uint32_t MDM_CM_SESSION_HANDLE;

/* max file name lenght */
#define MDM_MAX_STORAGE_FILE_LENGTH             (30)

/* invalid session handle */
#define MDM_CM_INVALID_SESSION_HANDLE           (0xFFFFFFFF)

/* macro for MIN and MAX  value  used for handles */
#define MDM_UNIQUE_HANDLE_COUNT_MIN_VALUE       (1)
#define MDM_UNIQUE_HANDLE_COUNT_MAX_VALUE       (0xFF)

/* macro for unique handle increment for the handle */
#define MDM_GET_NEXT_UNIQUE_SESSION_HANDLE(handle) \
                                        if (handle == MDM_UNIQUE_HANDLE_COUNT_MAX_VALUE) \
                            { \
                                            handle = MDM_UNIQUE_HANDLE_COUNT_MIN_VALUE; \
                            } \
                            else \
                            { \
                                            handle += 1; \
                            }

/* macro for unique handle increment for the handle */
#define MDM_CM_SAME_SESSION_HANDLE(handle1, handle2) ((handle1 & 0xFFFFFF00) == (handle2 & 0xFFFFFF00))

/*  macro for creating the session handle
 *      from right
 *
 * |----- 4 bits ---------- 4 bits ------- 8 bits----------- 8 bits ------- 8 bits ---|
 *      Client_Type     Session_type    unique_number   Session_number  request_index
 *
 *         Client type      -> TNL CHL ,
 *         SessionType      -> TOC, FG, BG
 *         unique_value     -> 0-255
 *         session number   -> basically array index
 *         request index    -> corresponding index number which we requested for image
 */

/* generate session handle with user info */
#define MDM_GET_SESSION_HANDLE(client_Type,session_type,unique_handle,request_index,session_no ) \
                (((((client_Type & 0x0F) <<4) | (session_type & 0x0F)) << 24) | (unique_handle << 16) | (session_no << 8) | request_index )

/* define to extract the client type */
#define MDM_GET_CLIENT_TYPE(session_handle)                 ((session_handle & 0xF0000000) >> 28)

/* define to extract the session type */
#define MDM_GET_SESSION_TYPE(session_handle)                ((session_handle & 0x0F000000) >> 24)

/* define to extract the session number*/
#define MDM_GET_SESSION_NO(session_handle)                  ((session_handle & 0x0000FF00) >> 8)

/* define to extract the request index*/
#define MDM_GET_REQUEST_INDEX(session_handle)               (session_handle & 0x000000FF)

/* define to get the src type */
#define MDM_GET_SRC_TYPE(evt_msg)                           ((evt_msg & 0x0F000000) >> 24)

/* define to get the event */
#define MDM_GET_EVENT(evt_msg)                              (evt_msg & 0x0000FFFF)

/* define to extract the client type */
#define MDM_GET_CLIENT_TYPE_FROM_EVENT(evt_msg)             (evt_msg >> 28)

/* define to set the client type */
#define MDM_SET_CLIENT_TYPE(evt_msg,client_type)            ((evt_msg = (evt_msg & 0x0FFFFFFF) | (client_type << 28)))

/* define to set the src type */
#define MDM_SET_SRC_TYPE(evt_msg,src_type)                  ((evt_msg = (evt_msg & 0xF0FFFFFF) | (src_type << 24)))

/* define to set the storage type */
#define MDM_SET_STORAGE_TYPE(evt_msg,storage_type)          ((evt_msg = (evt_msg & 0xFFDFFFFF) | (storage_type << 21)))

/* define to get the storage type */
#define MDM_GET_STORAGE_TYPE(evt_msg)                       (((evt_msg & 0x00F00000)>> 21))


/* change session_handle */
#define MDM_SET_SESSION_TYPE(session_handle,session_type)   (session_handle = ((session_handle & 0xF0FFFFFF) | ((uint32_t)session_type) << 24))

/* reset the request index */
#define MDM_CM_RESET_REQUEST_INDEX(session_handle)          (session_handle = session_handle & 0xFFFFFF00)

/* number of ticker per second define */
#define NUMBER_OF_OS_TICKS_PER_SECOND                       (100)

/* Enum for toc/image status */
typedef enum _MDM_CM_FILE_STATE_
{
    MDM_CM_FILE_STATE_UNDEF                          = -1,
    MDM_CM_FILE_STATE_IDLE                           = 0U,
    MDM_CM_FILE_STATE_TOC_STARTED                    = 1U,
    MDM_CM_FILE_STATE_TOC_INPROGRESS                 = 2U,
    MDM_CM_FILE_STATE_TOC_COMPLETED                  = 4U,
    MDM_CM_FILE_STATE_IMAGE_COLLECTION_STARTED       = 8U,
    MDM_CM_FILE_STATE_IMAGE_COLLECTION_IN_PROGRESS   = 16U,
    MDM_CM_FILE_STATE_IMAGE_COLLECTION_COMPLETED     = 32U,
    MDM_CM_FILE_STATE_END
} MDM_CM_FILE_STATE;

/* Enum for the session type */
typedef enum _MDM_CM_SLOT_STATUS_
{
    MDM_CM_SLOT_UNDEF   = -1,
    MDM_CM_SLOT_FREE    = 0,        /* this cm slot is free */
    MDM_CM_SLOT_USED    = 1,         /* this is already in use */
    MDM_CM_SLOT_END
} MDM_CM_SLOT_STATUS;

/* Enum for the session type */
typedef enum _MDM_CM_SESSION_TYPE_
{
    MDM_CM_SESSION_TYPE_UNDEF       = 0,
    MDM_CM_SESSION_TYPE_FG          = 1,    /* only for OnDemand */
    MDM_CM_SESSION_TYPE_BG          = 2,    /* BG & TOC are pair. It means, downloading images */
    MDM_CM_SESSION_TYPE_TOC         = 3,    /* BG & TOC are pair. It means, downloading IndexFile */
    MDM_CM_SESSION_TYPE_METADATA    = 4,    /* only for Metadata */
    MDM_CM_SESSION_TYPE_FILE        = 5,    /* only for File Download */
    MDM_SESSION_TYPE_END            = 16    /* The 2 bits are supported in session_handle supporting max of 16 types*/
} MDM_CM_SESSION_TYPE;

/* Enum based on which the Events will be Processed by Indexer */
typedef enum _MDM_CM_EVENT_INFO_TYPE_
{
    MDM_CM_EVENT_INFO_TYPE_UNDEF      =  0U,  /*!< Initial Value */
    MDM_CM_EVENT_INFO_TYPE_SOURCE     =  1U,  /*!< Event related to Source status change*/
    MDM_CM_EVENT_INFO_TYPE_STORAGE    =  2U,  /*!< Event related to stroage status change*/
    MDM_CM_EVENT_INFO_TYPE_END        =  32U  /*!< End Value */
} MDM_CM_EVENT_INFO_TYPE;

/*  TOC <START> */

/* Enum to list the type of clients supported by TOC */
typedef enum _MDM_CM_CLIENT_TYPE_
{
   MDM_CM_CLIENT_TYPE_UNDEF     = 0x00000000U,   /* Invalid start value */
   MDM_CM_CLIENT_TYPE_TNL       = 0x00000001U,   /* Thumbnail client */
   MDM_CM_CLIENT_TYPE_CHL       = 0x00000002U,   /* Channel logo client */
   MDM_CM_CLIENT_TYPE_METADATA  = 0x00000003U,   /* Channel logo client */
   MDM_CM_CLIENT_TYPE_ENC       = 0x00000004U,
   MDM_CM_CLIENT_TYPE_END       = 0x000000032U   /* Invalid end value */
} MDM_CM_CLIENT_TYPE;

/* Enum to list the retrieval modes supported by TOC */
typedef enum _MDM_TOC_RETRIEVAL_MODE_
{
   MDM_TOC_RETRIEVAL_MODE_UNDEF    =  0U,  /*!< Initial Value */
   MDM_TOC_RETRIEVAL_MODE_CHUNK    =  1U,  /*!< Retrieve Chunk at a time */
   MDM_TOC_RETRIEVAL_MODE_FILE     =  2U,  /*!< Retrieve File by File */
   MDM_TOC_RETRIEVAL_MODE_RMD      =  3U,  /*!< Retrieve Rich MetaData */
   MDM_TOC_RETRIEVAL_MODE_END      =  32U  /*!< End Value */
} MDM_TOC_RETRIEVAL_MODE;

/* Enum to list the Update type */
typedef enum _MDM_CM_ACTION_TYPE_
{
    MDM_CM_ACTION_TYPE_UNDEF           =  0U,  /*!< Initial Value */
    MDM_CM_ACTION_TYPE_ADD             =  1U,  /*!< Adding Records */
    MDM_CM_ACTION_TYPE_REMOVE          =  2U,  /*!< Marking the records as To Be Removed */
    MDM_CM_ACTION_TYPE_UPDATE          =  3U,  /*!< Marking the records as To Be Removed */
    MDM_CM_ACTION_TYPE_DELETE          =  4U,  /*!< Marking the records as To Be Deleted  */
    MDM_CM_ACTION_TYPE_END             =  32U  /*!< End Value */
} MDM_CM_ACTION_TYPE;
/*  TOC <END> */

/* state of Cache Manager */
typedef enum _MDM_CM_INT_STATE_
{
    MDM_CM_INT_STATE_UNDEF    = 0,           /* invalid cm state */
    MDM_CM_INT_STATE_RUNNING  = 1,           /* cm is runing */
    MDM_CM_INT_STATE_SUSPEND  = 2,           /* cm is in suspended state because of source/storage removal */
    MDM_CM_INT_STATE_END      = 3            /* invalid cm state */
} MDM_CM_INT_STATE;

/* status of each image */
typedef enum _MDM_IMAGE_DOWNLOAD_STATUS_
{
    MDM_IMAGE_STATUS_UNDEF              = 0U,    /* invalid image download status */
    MDM_IMAGE_STATUS_NOT_DOWNLOADED     = 1U,    /* new records should have this flag */
    MDM_IMAGE_STATUS_DOWNLOADED         = 2U,    /* image downloaded successfully for that record */
    MDM_IMAGE_STATUS_REMOVED            = 4U,    /* before going to monitor, we will mark all record as this status */
    MDM_IMAGE_STATUS_DUPLICATE          = 8U,    /* two or more records are duplicate. i.e case thiw flag will be set */
    MDM_IMAGE_STATUS_DOWNLOAD_FAILED    = 16U,   /* record download failed */
    MDM_IMAGE_STATUS_TO_BE_DELETED      = 32U,   /* record entry will be deleted from TOC */
    MDM_IMAGE_STATUS_END
} MDM_IMAGE_DOWNLOAD_STATUS;

/* collection status of each filter */
typedef enum _MDM_COLLECTION_STATUS_
{
   MDM_COLLECTION_UNDEF           = -1,
   MDM_COLLECTION_NOT_STARTED     = 0x0U,       /* corresponding filter is not started for downloading */
   MDM_COLLECTION_INPROGRESS      = 0x1U,       /* corresponding filter is in progress */
   MDM_COLLECTION_COMPLETED       = 0x2U,       /* corresponding filter is completed */
   MDM_COLLECTION_END
} MDM_COLLECTION_STATUS;

/* toc/image need to be collected status */
typedef enum _MDM_TOC_IMAGE_COLLECTION_STATUS_
{
   MDM_TOC_IMAGE_COLLECTION_UNDEF   = 0U,       /* should not call MDM_CM_StartDownload ( ) */
   MDM_TOC_COLLECTION_REQUIRED      = 1U,       /* call api MDM_CM_StartDownload(,false) */
   MDM_IMAGE_COLLECTION_REQUIRED    = 2U,        /* call api MDM_CM_StartDownload(,true) */
   MDM_IMAGE_COLLECTION_END
} MDM_TOC_IMAGE_COLLECTION_STATUS;

typedef enum _MDM_EVENT_HANDLER_TYPE_
{
   MDM_EVENT_HANDLER_TYPE_UNDEF             = 0U,
   MDM_EVENT_HANDLER_TYPE_EVENT_POSTING     = 1U,
   MDM_EVENT_HANDLER_TYPE_CALLBACK          = 2U
} MDM_EVENT_HANDLER_TYPE;

/* Enum for Source Status */
typedef enum _MDM_SOURCE_STORAGE_STATUS_
{
   MDM_SOURCE_STORAGE_STATUS_UNDEF         =  0U,  /*!< Initial Value */
   MDM_SOURCE_STORAGE_STATUS_INACTIVE      =  1U,  /*!< Source/storage is inactive */
   MDM_SOURCE_STORAGE_STATUS_ACTIVE        =  2U,  /*!< Source/storage is active */
   MDM_SOURCE_STORAGE_STATUS_END           =  32U  /*!< End Value */
} MDM_SOURCE_STORAGE_STATUS;

/* Enumeration for Destroy request & Clear the Response */
typedef enum _MDM_MDA_DESTROY_TYPE_
{
    MDM_MDA_DESTROY_TYPE_UNDEF      = 0U,   /* Undefied value */
    MDM_MDA_DESTROY_TYPE_REQUEST    = 1U,   /* To Destroy request */
    MDM_MDA_DESTROY_TYPE_RESPONSE   = 2U,   /* To DClear the Response */
    MDM_MDA_DESTROY_TYPE_BOTH       = 3U,   /* Destroy both Destroy request & Clear the Response */
    MDM_MDA_DESTROY_TYPE_END        = 32U
} MDM_MDA_DESTROY_TYPE;

/* Enum for record remove set/reset Status */
typedef enum _MDM_CM_MARK_RECORD_
{
    MDM_CM_MARK_RECORD_UNDEF    =  0U,
    MDM_CM_SET_AS_REMOVE        =  1U,
    MDM_CM_RESET_REMOVE         =  2U,
    MDM_CM_SET_AS_END
} MDM_CM_MARK_RECORD;

/* Enum for record status like new/update/duplicate */
typedef enum _MDM_CM_RECORD_STATUS_
{
   MDM_CM_RECORD_STATUS_UNDEF       =   0U,     /* this is invalid record status */
   MDM_CM_RECORD_STATUS_NEW         =   1U,     /* new record */
   MDM_CM_RECORD_STATUS_UPDATE      =   2U,     /* some content would be changed.*/
   MDM_CM_RECORD_STATUS_DUPLICATE   =   4U,     /* duplicate record */
   MDM_CM_RECORD_STATUS_NO_CHANGE   =   8U,     /* this is invalid record status */
   MDM_CM_RECORD_STATUS_END
} MDM_CM_RECORD_STATUS;

/* Enum type for free */
typedef enum _MDM_CM_FREE_DATA_TYPE_
{
   MDM_CM_FREE_DATA_TYPE_UNDEF          =   0U,     /* this is invalid record status */
   MDM_CM_FREE_DATA_TYPE_URL            =   1U,     /* new record */
   MDM_CM_FREE_DATA_TYPE_CLIENT_DATA    =   2U,     /* some content would be changed.*/
   MDM_CM_FREE_DATA_TYPE_FG_DATA        =   3U,     /* Delete on demand data */
   MDM_CM_FREE_DATA_TYPE_FG_URL         =   4U,     /* Delete url data in ondemand case*/
   MDM_CM_FREE_DATA_TYPE_END
} MDM_CM_FREE_DATA_TYPE;

/* Enum type for downloading images/toc */
typedef enum _MDM_CM_DOWNLOAD_TYPE_
{
    MDM_CM_DOWNLOAD_TYPE_UNDEF                      =   0U,     /* invalid download type */
    MDM_CM_DOWNLOAD_TYPE_IMAGES                     =   1U,     /* download images only  */
    MDM_CM_DOWNLOAD_TYPE_TOC_AND_IMAGES             =   2U,     /* Download TOC & images */
    MDM_CM_DOWNLOAD_TYPE_CFG                        =   4U,     /* Download CFG with Secondary session for VOD client */
    MDM_CM_DOWNLOAD_TYPE_END
} MDM_CM_DOWNLOAD_TYPE;

/* Enum to describe about priority of image for downloading */
typedef enum _MDM_CM_IMAGE_PRIORITY_TYPE_
{
    MDM_CM_IMAGE_PRIORITY_TYPE_UNDEF    =  0U,  /*!< Invalid priority */
    MDM_CM_IMAGE_PRIORITY_TYPE_LOW      =  1U,  /*!< Image will be downloaded based on LOW priority (future use)*/
    MDM_CM_IMAGE_PRIORITY_TYPE_MEDIUM   =  2U,  /*!< Image will be downloaded based on MEDIUM priority (BG caching will use) */
    MDM_CM_IMAGE_PRIORITY_TYPE_HIGH     =  3U,  /*!< Image will be downloaded based on HIGH priority ( FG will use) */
    MDM_CM_IMAGE_PRIORITY_TYPE_END              /*!< End Value */
} MDM_IMAGE_PRIORITY_TYPE;

/* Enum to describe about priority of image for downloading */
typedef enum _MDM_CM_NOTIFY_CLIENT_TYPE_
{
    MDM_CM_NOTIFY_CLIENT_TYPE_UNDEF         =  0U,  /*!< Invalid priority */
    MDM_CM_NOTIFY_CLIENT_TYPE_RESCUE_TIMER  =  1U,  /*!< Image will be downloaded based on LOW priority (future use)*/
    MDM_CM_NOTIFY_CLIENT_TYPE_FILE_COMPLETE  =  2U,/*!< File Acquired notification to clients(currently using for VOD client) */
    MDM_CM_NOTIFY_CLIENT_TYPE_FILE_DWLD_FAILED  =  3U,/*!< File Acquired notification to clients(currently using for VOD client) */
    MDM_CM_NOTIFY_CLIENT_TYPE_HEADER_DATA_ACQUIRED  =  4U,/*!< Header Acquired notification to clients(currently using for VOD client) */
    MDM_CM_NOTIFY_CLIENT_TYPE_END                   /*!< End Value */
} MDM_CM_NOTIFY_CLIENT_TYPE;

/* structure will hold an information about record removal */
typedef struct _MDM_CM_PL_REMOVE_RECORD_
{
    MDM_CM_SESSION_HANDLE           session_handle;
    MDM_TOC_IMAGE_COLLECTION_STATUS image_collection_status;
} MDM_CM_PL_REMOVE_RECORD;

/* Once image collection completed, then CM use this strcuture to post msg to requested client */
typedef struct _MDM_CM_IMG_DL_COMPLETED_
{
    MDM_CM_SESSION_HANDLE   session_handle;
    uint32_t                total_image_cnt;
    uint32_t                downloaded_image_cnt;
} MDM_CM_IMG_DL_COMPLETED;

/* structure will hold all information about an image.
 * This structure will be used once we got an image from source */
typedef struct _MDM_PL_FILE_DOWNLOAD_INFO_
{
    API_MDM_RETRIEVAL_SOURCE retrieval_src;
    MDM_CM_SESSION_HANDLE   session_handle;
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t                response_handle;
#else
    uint32_t                response_handle;
#endif /* ENABLE_LP64_SUPPORT */
    uint32_t                download_error_status;
    OBJ_TAG                 handle;
    uint32_t                size;
    UBYTE *                 data_ptr;
    UBYTE *                 unaligned_data_ptr;
} MDM_PL_FILE_DOWNLOAD_INFO;

/* struct will be holding all ondemand data to destroy */
typedef struct _MDM_PL_DESTROY_ONDEMAND_
{
    MDM_CM_SESSION_HANDLE   session_handle;
    uint8_t *               data_ptr;
} MDM_PL_DESTROY_ONDEMAND;

/* used to tell about the storage(HDD/FLASH) status */
typedef struct _MDM_PL_STORAGE_STATUS_
{
    uint32_t storage_type; /* Refer MDM_STORAGE_TYPE */
    MDM_SOURCE_STORAGE_STATUS   storage_status;
    uint32_t           sub_storage_state;   /* the storage state causing the storage_status. Refer MDM_STORAGE_STATE */
} MDM_PL_STORAGE_STATUS;

typedef struct _MDM_PL_FILE_ACQUIRED_INFO_
{
    uint32_t    session_handle;
    uint8_t*    file_name;
} MDM_PL_FILE_ACQUIRED_INFO;

/* used to tell about source(CMDC/MHC/HTTP) status */
typedef struct _MDM_PL_SOURCE_STATUS_
{
    MDM_CM_SESSION_HANDLE       session_handle;
    MDM_SOURCE_STORAGE_STATUS   source_status;
} MDM_PL_SOURCE_STATUS;

/* structure holding the alarm handler details */
typedef struct _MDM_ALARM_INFO_
{
   uint32_t session_handle;
   uint32_t evt_msg;
   uint8_t* file_name;
} MDM_ALARM_INFO;

/* Enum for Storage Status */
typedef enum _MDM_STORAGE_STATUS_
{
   MDM_STORAGE_STATUS_UNDEF         =  0U,  /*!< Initial Value */
   MDM_STORAGE_STATUS_INACTIVE      =  1U,  /*!< storage is inactive */
   MDM_STORAGE_STATUS_ACTIVE        =  2U,  /*!< storage is active */
   MDM_STORAGE_STATUS_END           =  32U  /*!< End Value */
} MDM_STORAGE_STATUS;

/* Enum for type of data requested */
typedef enum _MDM_CM_CONTENT_TYPE_
{
   MDM_CM_CONTENT_TYPE_UNDEF              =  0U,  /*!< Initial Value */
   MDM_CM_CONTENT_TYPE_UNALIGNED_DATA     =  1U,  /*!< storage is inactive */
   MDM_CM_CONTENT_TYPE_NUM_DATA_RETRIEVAL =  2U,  /*!< the number of value of urls for toc build */
   MDM_CM_CONTENT_TYPE_END                =  32U  /*!< End Value */
}MDM_CM_CONTENT_TYPE;

/* Enum for type of config data to be modified */
typedef enum _MDM_CM_CONFIG_INFO_
{
   MDM_CM_CONFIG_INFO_UNDEF                 =  0U,  /*!< Initial Value */
   MDM_CM_CONFIG_INFO_INDEX_RETRIAL_COUNT   =  1U,  /*!< Index File Retrial Count */
   MDM_CM_CONFIG_INFO_END                   =  32U  /*!< End Value */
}MDM_CM_CONFIG_INFO;

typedef struct _MDM_CM_CONTENT_TYPE_UNALIGN_INFO_
{
    uint32_t                  req_index;
    MDM_REQUEST_ASSET_INFO *  req_info;
}MDM_CM_CONTENT_TYPE_UNALIGN_INFO;

/* Callbacks for the TOC/Image caching and the on demand retrieval sessions */
typedef void            (* MDM_CM_NOTIFY_SOURCE_STATUS_CB)(MDM_CM_INT_STATE status);
typedef void*           (* MDM_CM_GET_NEXT_RECORD_CB)(void);
typedef uint32_t        (* MDM_CM_GET_SCHEMA_SIZE_CB)(void);
typedef uint32_t        (* MDM_CM_GET_FILE_SIZE_CB)(void * data,MDM_CM_SESSION_TYPE session_type);
typedef uint8_t*        (* MDM_CM_GET_HASH_KEY_CB) (void * data, MDM_CM_SESSION_TYPE session_type);
typedef void *          (* MDM_CM_GET_CONTENT_CB)(void * out_data, void* input_data,MDM_CM_CONTENT_TYPE req_type,uint32_t session_handle);
typedef uint8_t *       (* MDM_CM_GET_URL_CB)(void * data, MDM_CM_SESSION_TYPE session_type);
typedef void *          (* MDM_CM_GET_FILE_DETAILS_CB)(void * data, MDM_CM_SESSION_TYPE session_type);
typedef uint8_t         (* MDM_CM_IS_SAME_FILTER_PARAM_CB)(void*   param1, void* param2);
typedef MDM_INT_STATUS  (* MDM_CM_UPDATE_APP_CB)(MDM_CM_SESSION_HANDLE   session_handle, void * req_info, uint8_t* data_ptr,uint8_t* unaligned_data_ptr, uint32_t image_size, uint32_t req_index);
typedef MDM_INT_STATUS  (* MDM_CM_MARK_RECORD_CB)(void *data, uint32_t image_size, MDM_IMAGE_DOWNLOAD_STATUS image_status, MDM_CM_SESSION_TYPE mark_type);
typedef MDM_INT_STATUS  (* MDM_CM_FREE_VALUES_CB)(void *data, MDM_CM_FREE_DATA_TYPE free_type);
typedef MDM_INT_STATUS  (* MDM_CM_MARK_ALL_AS_REMOVED_CB)(void *client_data, MDM_CM_MARK_RECORD mark_status);
typedef MDM_INT_STATUS  (* MDM_CM_ADD_RECORD_CB)(void* toc_record_info, void* client_data);
typedef MDM_INT_STATUS  (* MDM_CM_PARAM_MATCHED_CB)(void* data1, void* data2);
typedef MDM_INT_STATUS  (* MDM_CM_GET_RECORD_STATUS_CB)(void* toc_record_schema, MDM_CM_RECORD_STATUS* record_status, MDM_CM_SESSION_TYPE session_type);
typedef MDM_INT_STATUS  (* MDM_CM_GET_VERSION_STATUS_CB)(uint8_t * file_name, uint8_t * version_changed);
typedef MDM_INT_STATUS  (* MDM_CM_UPDATE_RECORD_CB)(void *data, MDM_CM_SESSION_TYPE mark_type);
typedef MDM_INT_STATUS  (* MDM_CM_UPDATE_CONFIG_PARAMS_CB)(MDM_CM_SESSION_HANDLE   session_handle, bool* chunk_acq_status);
typedef MDM_INT_STATUS  (* MDM_CM_NOTIFY_CLIENT_CB)(void* data, MDM_CM_NOTIFY_CLIENT_TYPE notify_type);
typedef MDM_INT_STATUS  (* MDM_CM_UPDATE_DOWNLOAD_CB)(void* data, MDM_IMAGE_DOWNLOAD_STATUS download_status);
typedef MDM_INT_STATUS  (* MDM_CM_UPDATE_RECORD_STATUS_CB)(MDM_IMAGE_DOWNLOAD_STATUS old_download_status, MDM_IMAGE_DOWNLOAD_STATUS new_download_status, MDM_CM_SESSION_TYPE session_type);
typedef void *          (* MDM_CM_IS_TOC_BUILDING_REQUIRED_CB)( bool * is_toc_required);


typedef void (*MDM_RMD_CALLBACK)(
                     uint32_t                    session_handle,
#ifdef ENABLE_LP64_SUPPORT
                    uintptr_t                    client_src_handle,
#else
                    uint32_t                    client_src_handle,
#endif /* ENABLE_LP64_SUPPORT */
                    API_MDM_NOTIFY_RESPONSE*    app_response);

typedef void (*MDM_CLIENT_SOURCE_CALLBACK)(MDM_CM_INT_STATE status);


/* This will have all schema callbacks which will goes to corresponding client(like CHL,TNL) if it is called by CM */
typedef struct _MDM_CM_SCHEMA_CB_
{
    MDM_CM_GET_HASH_KEY_CB          hash_cbk;                   /* callback used to get hask key using toc record  */
    MDM_CM_GET_FILE_SIZE_CB         get_file_size_cbk;          /* callback used to get file size from toc schema */
    MDM_CM_MARK_RECORD_CB           mark_toc_record_cbk;        /* callback used to mark toc record as corresponding status ( downloaded,duplicate..) */
    MDM_CM_FREE_VALUES_CB           free_data_cbk;              /* callback used to free pointers which are present inside toc record like URL ...*/
    MDM_CM_MARK_ALL_AS_REMOVED_CB   mark_all_removed_cbk;       /* callback used to mark all the records as removed */
    MDM_CM_ADD_RECORD_CB            add_record_cbk;             /* callback used to add a new record into TOC file */
    MDM_CM_PARAM_MATCHED_CB         is_param_matched_cbk;       /* callback used to check whether both given params are same */
    MDM_CM_GET_RECORD_STATUS_CB     get_record_status_cbk;      /* callback used to check whether given record is new or duplicate */
    MDM_CM_GET_VERSION_STATUS_CB    is_version_changed_cbk;     /* callback used to check whether XMl/TEXT file version got changed or not */
    MDM_CM_GET_NEXT_RECORD_CB       get_next_record_cbk;        /* callback used to retrieve records from XML/TEXT file  */
    MDM_CM_IS_SAME_FILTER_PARAM_CB  filter_param_matched_cbk;   /* callback used to retrieve records from XML/TEXT file  */
    MDM_CM_UPDATE_RECORD_CB         update_record_cbk;          /* callback used update the record like url changes ... */
    MDM_CM_UPDATE_CONFIG_PARAMS_CB  update_index_acq_params_cbk; /* callback used update the source config params ... */
    MDM_CM_GET_CONTENT_CB           get_data_cbk;                /* A generic calback to get data based on the type.*/
    MDM_CM_NOTIFY_CLIENT_CB         client_notification_cbk;    /* callback used to CM inform client */
    MDM_CM_NOTIFY_SOURCE_STATUS_CB  source_status_cbk;          /* inform client about source status active/inactive */
    MDM_CM_UPDATE_DOWNLOAD_CB       update_download_status_cbk; /* used to change the download status */
    MDM_CM_UPDATE_RECORD_STATUS_CB  update_record_status;       /* update from one status to other */
    MDM_CM_IS_TOC_BUILDING_REQUIRED_CB  is_toc_building_required_cbk;  /*check whether TOC and Image caching is required .This is only for VOD client to stop after ENC DB download.*/

} MDM_CM_SCHEMA_CB;

/* struct for the foreground session*/
typedef struct _MDM_CM_FG_SESSION_INFO_
{
    uint32_t                    query_statement;      /* which query CM going to exexute */
    uint32_t                    alignment_size;
    uint8_t *                   toc_storage_type;     /* toc storage type of client hdd/flash. .. */
    uint8_t *                   image_storage_type;   /* image storage type of client hdd/flash. .. */
    uint8_t *                   directroy_name;       /* directory name of each client MDMCL/MDMTNL */
    void*                       mda_download_info;    /* this will tell mda, like timeout value for image and etc..*/
    MDM_CM_SESSION_HANDLE       session_handle;       /* session handle require to cross check */
    MDM_REQUEST_ASSET_INFO      req_asset_info;       /* user input data will be stored here */
    MDM_CM_SLOT_STATUS          availability;         /* which tells, whether the structure is free or not */
    API_MDM_RETRIEVAL_SOURCE    retrieval_type;       /* Type of agent CMDC/HTTP/MRDVR...*/
    MDM_DBE_HANDLE *            dbe_handle;           /* dbe handle */
    MDM_DB_HANDLE *             db_file_handle;       /* db file bfs handle */
    MDM_CM_GET_URL_CB           url_cbk;              /* callback used to get url */
    MDM_CM_GET_FILE_DETAILS_CB  file_details_cbk;     /* callback used to file details: hash_key and file_size */
    MDM_CM_MARK_RECORD_CB       mark_toc_record_cbk;   /* callback used to mark toc record as corresponding status ( downloaded,duplicate..) */
    MDM_CM_UPDATE_APP_CB        update_payload_cbk;   /* listener callback to application */
    MDM_CM_GET_RECORD_STATUS_CB get_record_status_cbk;/* callback used to check whether given record is new or duplicate */
    MDM_CM_FREE_VALUES_CB       free_data_cbk;        /* callback used to free pointers which are present inside toc record like URL ...*/
    MDM_CM_GET_CONTENT_CB       get_data_cbk;         /* A generic calback to get data based on the type.*/
    bool                        image_to_be_stored;   /* if it is true, then downloaded images will be stored into persistence */
    bool                        force_to_go_ondemand;   /* if it is true bypass checking availability in cache and direct download the Image  */
} MDM_CM_FG_SESSION_INFO;

/* struct for the foreground session*/
typedef struct _MDM_CM_FILE_SESSION_INFO_
{
    uint32_t                    alignment_size;
    uint32_t                    file_retrial_count;       /* Index file retrial count */
    uint32_t                    file_size;      /* http header content length */
    uint32_t                    response_code;      /* http header response code */
    uint32_t                    content_length;      /* http header content length */
    uint8_t *                   file_storage_type;   /* file storage type of client hdd/flash. .. */
    uint8_t *                   directroy_name;       /* directory name of each client MDMCL/MDMTNL */
    uint8_t *                   file_name;   /* file storage type of client hdd/flash. .. */
    void*                       mda_download_info;    /* this will tell mda, like timeout value for image and etc..*/
    MDM_CM_SESSION_HANDLE       session_handle;       /* session handle require to cross check */
    MDM_REQUEST_FILE_INFO       req_file_info;       /* user input data will be stored here */
    MDM_CM_SLOT_STATUS          availability;         /* which tells, whether the structure is free or not */
    API_MDM_RETRIEVAL_SOURCE    retrieval_type;       /* Type of agent CMDC/HTTP/MRDVR...*/
    MDM_CM_GET_URL_CB           url_cbk;                    /* get the url using registered callback */
    MDM_CM_FREE_VALUES_CB       free_data_cbk;        /* callback used to free pointers which are present inside toc record like URL ...*/
    MDM_CM_NOTIFY_CLIENT_CB     client_notification_cbk;    /* callback used to CM inform client */
    bool                        file_retry;   /* if it is true, then retry downloading file */
    bool                        is_header_acquired;   /* if it is true, then process header response for retry file download during failure */
    bool                        download_status;   /* status of downloading file */
    uint32_t                    error_status;      /*non HTTP header error like DNS resolver issue */
} MDM_CM_FILE_SESSION_INFO;

typedef struct _MDM_CM_CLIENT_TYPE_STATUS_
{
    MDM_CM_SESSION_HANDLE       session_handle;         /* session handle require to manage suspend & resume source */
    void*                       data;          /* this will tell client, like http header objects..*/
    bool                        acquired_status;
    uint32_t                    error_status;
}MDM_CM_CLIENT_TYPE_STATUS;

/*struct for the background caching session but which will be attached with TOC strucuture */
typedef struct _MDM_CM_BG_SESSION_INFO_
{
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t*                   download_toc_info;           /* User responsible to allocated memory for this reference based on
                                                               simultaneous image download. This will be like
                                                               *download_toc_info = allocate_memory ( sizeof(uint32_t*) * max_image_request_count)
                                                               index will be 0 To ( max_image_request_count - 1)
                                                               download_toc_info[ index ] = allocate_memory(sizeof(TOC_SCHEMA_STRUCT)) */
#else
    uint32_t*                   download_toc_info;          
#endif /* ENABLE_LP64_SUPPORT */

                           
    uint32_t                    max_image_request_count;    /* max image request simultaneously */
    uint16_t                    query_statement;            /* CM will exexute this query to get record for image downloading */
    API_MDM_RETRIEVAL_SOURCE    image_retrieval_type;       /* It can be like CMDC,http,mhc... */
    MDM_CM_GET_URL_CB           url_cbk;                    /* get the url using registered callback */
    void*                       mda_download_info;          /* this will tell mda, like timeout value for image and etc..*/
    uint8_t *                   storage_type;               /* image storage type of client hdd/flash */
    uint32_t                    img_dwld_hog_timeout_val;   /* timeout value between image download set */
} MDM_CM_BG_SESSION_INFO;

/* struct for region identifier. Because some of the client will use regions as a filter like CHL II, TNL */
typedef struct _MDM_TOC_COLLECTION_DATA_
{
    struct _MDM_TOC_COLLECTION_DATA_*   next;               /* refrence which will point the next regions */
    void*                               client_data;        /* which will be used by only client like instance .. */
    void*                               source_data;        /* reference which will have all data for file collection which will be used by MDA-Agents */
    MDM_CM_ACTION_TYPE                  action_type;        /* ADD / REMOVE the particulr region */
    MDM_COLLECTION_STATUS               collection_status;  /* region is collected, or inprogress */
} MDM_TOC_COLLECTION_DATA;

/* struct for region identifier. Because some of the client will use regions as a filter like CHL II, TNL */
typedef struct _MDM_CM_TOC_PARAM_
{
    /* config param */
    uint32_t                        max_toc_request_count;          /* max toc request count to source at a time */
    uint32_t                        max_record_del_cnt;             /* how many records we can delete at at time. Let say we have n records to delete.
                                                                     * But this value could be n-x. whenever we reach n-x, we have to post
                                                                     * msg . We should not delete all 'n' records at one time. if we are deleting
                                                                     * all n records we will be in blocking call and we may not serve Ondemand request */
    uint32_t                        timeout_val;                    /* timeout vaue for the alarm */
    uint32_t                        index_file_retrial_count;       /* Index file retrial count */
    uint32_t                        index_file_timeout_val;         /* Index file timeout value */
    uint32_t                        quota_size;                     /* Managing the quota for each client*/
    uint32_t                        indx_retrial_multiplier_value;   /* Multiplication factor for every retrial timeout */
    API_MDM_RETRIEVAL_SOURCE        retrieval_type;                 /* It can be like CMDC,http,mhc... */
    MDM_TOC_RETRIEVAL_MODE          retrieval_mode;                 /* toc retrieval mode can be like FILE,CHUNK ... */
    void *                          toc_record_for_del;             /* whenever CM calls sql to get record for delete, we need valid memory to fill the
                                                                        record details. this memory will be allocated by client and which will be used by CM */
    uint8_t *                       storage_type;                   /* toc storage type of client hdd/flash */
    uint8_t *                       toc_storage_path;               /* directory name of each client like MDMCHL/MDMTNL */
    uint16_t                        del_query_stmt;                 /* stmt index to delete toc records based on REMOVED flags */
    uint16_t                        row_count_stmt;                 /* stmt index to delete toc records based on REMOVED flags */
    uint16_t                        row_count_by_status_stmt;       /* stmt index to delete toc records based on REMOVED flags */
    bool                            set_alram_for_toc_creation;     /* flag to check whether to set alarm for next toc index retrieval */
    MDM_DBE_HANDLE *                dbe_handle;                     /* dbe handle of specific client */
    MDM_DB_HANDLE *                 db_file_handle;                 /* TOC database file handle*/
} MDM_CM_TOC_PARAM;

/* This will have all schema callbacks which will goes to corresponding client if called by CM */
typedef struct _MDM_CM_FILTER_PARAM_
{
    void*                       client_data;        /* which will be used by only client like instance .. */
    void*                       source_data;        /* reference which will have all data for toc file collection */
    MDM_CM_ACTION_TYPE          action_type;        /* it can be ADD/REMOVE*/
    MDM_CM_TOC_PARAM            toc_param_data;     /* structure will have all user param for toc and image download */
    MDM_CM_BG_SESSION_INFO      bg_download_info;   /* structure which will hold the information for image downloading */
    MDM_CM_SCHEMA_CB            schema_cbk;         /* callbacks which are required to download toc and images */
} MDM_CM_FILTER_PARAM;

/* Structure which has filed of TOC. This will be used by CM to download TOC */
typedef struct _MDM_CM_TOC_INFO_
{
    uint32_t                        total_records_in_source;/* no of records available in server */
    uint32_t                        num_records_collected;  /* no of records CM collected from server out of total_records_in_source */
    uint32_t                        image_acquired_mask;    /* tells what are the images are requested/acquired */
#ifdef ENABLE_LP64_SUPPORT
    uintptr_t                        response_handle;        /* response handle of mda */
#else
    uint32_t                        response_handle;        /* response handle of mda */
#endif /* ENABLE_LP64_SUPPORT */
    uint32_t                        file_state;             /* state of TOC/image file */
    uint32_t                        response_code;      /* http header response code */
    uint8_t *                       directroy_name;         /* directory name of each client like MDMCHL/MDMTNL */
    ULONG                           last_activity_time;     /* holding the time of last activity related to this session */
    MDM_CM_SESSION_HANDLE           session_handle;         /* session handle require to manage suspend & resume source */
    MDM_CM_TOC_PARAM                toc_param;              /* Info related to TOC creation and asset storage */
    MDM_CM_SLOT_STATUS              availability;           /* Whether this structure is free or used */
    MDM_CM_INT_STATE                state;                  /* state of corresponding TOC/BG info. like RUNNING/SUSPEND */
    MDM_CM_BG_SESSION_INFO          bg_download_info;       /* structure which will hold the information for image downloading */
    MDM_CM_SCHEMA_CB                schema_cbk;             /* callbacks which are required to download toc and images */
    MDM_TOC_COLLECTION_DATA*        toc_collection_data;    /* linked list which has data(filter) for toc collection */
    bool                            file_retry;   /* if it is true, then retry downloading file */
    bool                            is_header_acquired;   /* if it is true, then process header response for retry file download during failure */
    bool                            download_status;   /* status of downloading file */
} MDM_CM_TOC_INFO;

typedef struct _MDM_METADATA_INFO_
{
    API_MDM_RETRIEVAL_SOURCE    metadata_retrieval_source;
    MDM_CM_SLOT_STATUS          availability;           /* Whether this structure is free or used */
    MDM_TOC_RETRIEVAL_MODE      retrieval_mode;
    MDM_EVENT_HANDLER_TYPE      event_handler_type;
    MDM_CM_SESSION_HANDLE       session_handle;         /* session handle require to manage suspend & resume source */
    void*                       metadata_info;
    void *                      cm_client_callback;
    void*                       source_status_callback;
}MDM_METADATA_INFO;

typedef struct _MDM_CM_FILE_DETAILS_
{
    uint32_t    file_size;
    uint8_t*    hash_key;
}MDM_CM_FILE_DETAILS;

/* API prototype <START> */
/*****************************************************************************
 *  Function Name : MDM_CM_Init
 *****************************************************************************/
 /*!
 *  \brief          This Api used to initializes the Cache Manager by
 *                  allocating max session for TOC and FG(OnDemand) session.
 *
 *  \param[in]      max_toc_clients         max toc client can use CM
 *  \param[in]      max_on_demand_session   maximum on demand session can be used by CM client
 *  \param[in]      max_metadata_on_demand_sessions   maximum on demand session for
 *                  metadata that can be used by CM client
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_Init(
                            uint32_t max_toc_clients,
                            uint32_t max_on_demand_session,
                            uint32_t max_metadata_on_demand_sessions,
                            uint32_t max_on_demand_file_session);

/*****************************************************************************
 *  Function Name : MDM_CM_Term
 *****************************************************************************/
 /*!
 *  \brief          This will free all the TOC/OnDemand buffer which we allocated
 *                  during MDM_CM_Init
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_Term( void );

/*****************************************************************************
 *  Function Name : MDM_CM_CreateSession
 *****************************************************************************/
 /*!
 *  \brief          This api used to create a session for TOC/OnDemand
 *
 *
 *  \param[in]      feature_type        It can be TNL,CHL,...
 *  \param[in]      MDM_CM_SESSION_TYPE    It can be MDM_CM_SESSION_TYPE_FG/MDM_CM_SESSION_TYPE_TOC
 *
 *  \param[out]     session_handle      Session handle will be returned by CM.
 *                                      Further more communication for this request
 *                                      should be communicated by this session handle
 *                                      with CM.
 *
 *  \return
 *
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_NOT_OK - No free slot or Invalid session type.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_CreateSession(
                            MDM_CM_CLIENT_TYPE      client_type,
                            MDM_CM_SESSION_TYPE     session_type,
                            MDM_CM_SESSION_HANDLE*  session_handle);

/*****************************************************************************
 *  Function Name : MDM_CM_DestroySession
 *****************************************************************************/
 /*!
 *  \brief          Used to free the particular TOC/OnDemand Session
 *
 *  \param[in]      session_handle - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_DestroySession(
                        MDM_CM_SESSION_HANDLE    session_handle);


/*****************************************************************************
 *  Function Name : MDM_CM_StartDownload
 *****************************************************************************/
 /*!
 *  \brief          Used to download TOC, BG or FG ( Ondemand ) files or images
 *
 *  \param[in]      session_handle  - Used to identify the particular session
 *
 *  \param[in]      download_type  - It can be TOC & images OR IMAGES
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_StartDownload(
                            MDM_CM_SESSION_HANDLE   session_handle,
                            MDM_CM_DOWNLOAD_TYPE    download_type);

/*****************************************************************************
 *  Function Name : MDM_CM_SetFilterParam
 *****************************************************************************/
/*!
 * \brief           used to set TOC & image download filter params
 *
 * \param[in]       filter_params   - which has all filter params to download toc and images
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_SetFilterParam(
                                    MDM_CM_SESSION_HANDLE   session_handle,
                                    void*                   data_params,
                                    uint32_t                num_data_params);

/*****************************************************************************
 *  Function Name : MDM_CM_SetCacheConfigurationForMetadata
 *****************************************************************************/
/*!
 * \brief           Used to set configuration for Metadata Acquisition
 *
 * \param[in]       session_handle  - Used to identify the particular session
 * \param[in]       filter_params   - which has all filter params to download toc /images
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_SetCacheConfigurationForMetadata(
                                                        uint32_t    session_handle,
                                                        void*       data_params);


/*****************************************************************************
 *  Function Name : MDM_CM_ProcessClientEvent
 *****************************************************************************/
/*!
 * \brief           This api will process the client event. it could be suspend or resume
 *
 * \param[in]       session_handle  This is handle for the particular session
 * \param[in]       event_info      This could be active or Inactive
 *
 * \return          MDM_INT_STATUS_OK   On success
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_ProcessClientEvent(
                                   MDM_CM_EVENT_INFO_TYPE       event_info,
                                   MDM_SOURCE_STORAGE_STATUS    status);

/*****************************************************************************
 *  Function Name : MDM_CM_SetInitialConfig
 *****************************************************************************/
 /*!
 *  \brief          This api will be called only once to register all callback with
 *                  CM. Because all callback must be same for all filters.So no need
 *                  to register callback with CM every time for all filters. Instead,
 *                  they can call only once to register callback
 *
 *  \param[in]       session_handle - Used to identify the particular session
 *  \param[in]       filter_params  - set filter data with CM
 *  \param[in]       directroy_name - directory name of TOC & IMAGE
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - freed the strucuture successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_SetInitialConfig(
                                    MDM_CM_SESSION_HANDLE       session_handle,
                                   MDM_CM_FILTER_PARAM*        filter_params,
                                   uint8_t *                   directroy_name);

/*****************************************************************************
 *  Function Name : MDM_CM_DestroyOnDemandData
 *****************************************************************************/
 /*!
 *  \brief          This api will be called to destroy OnDemand related things.
 *                  During OnDemand api call, OnDemand session will be created and
 *                  memory will be allocated for locaters and images. Those memory
 *                  will be freed and OnDemand session will be destroy.
 *
 *  \param[in]       ondemand_data - reference will hold data to be freed.inside this
 *                                   reference data_ptr will be there. If it is NULL, then
 *                                   we have to free all the memory which are related to this
 *                                   session handle. Otherwis, we have to free only given memory
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - freed the strucuture successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_DestroyOnDemandData(MDM_PL_DESTROY_ONDEMAND *ondemand_data);

/*****************************************************************************
 *  Function Name : MDM_CM_GetSourceStatus
 *****************************************************************************/
 /*!
 *  \brief          This api will be called by MDA whenever source goes UP/DOWN.
 *                  User can disconnect/connect ethernet. that time this api will
 *                  be called and msg will be posted. Based on that, client
 *                  will say SOURCE ACTIVE/INACTIVE to CM
 *
 *  \param[in]      source_type - what kind of source like HTTP/MHC
 *
 *  \param[in]      source_status - source_status
 *
 *  \return         NONE
 *****************************************************************************/
void MDM_CM_GetSourceStatus(
                API_MDM_RETRIEVAL_SOURCE source_type,
                MDM_INT_SOURCE_STATUS   source_status);

/*****************************************************************************
 *  Function Name : MDM_CM_ProcessMsg
 *****************************************************************************/
 /*!
 *  \brief          Action handler for Cache manager events. This api will call
 *                  corresponding function based on given  received message event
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
MDM_INT_STATUS MDM_CM_ProcessMsg(
                            uint32_t    event,
                            void *      event_payload);

/*****************************************************************************
 *  Function Name : MDM_CM_RequestMetadata
 *****************************************************************************/
 /*!
 *  \brief          Used to initiate metadata request for a particular session handle
 *
 *  \param[in]      session_handle  - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_RequestMetadata(uint32_t  session_handle);

/*****************************************************************************
 *  Function Name : MDM_CM_RetrieveAssetObjectCount
 *****************************************************************************/
 /*!
 *  \brief          Used to retrieve number of objects for the metadata
 *
 *  \param[in]      session_handle      - Used to identify the particular session
 *  \param[in]      client_src_handle   - Used to identify the source handle
 *  \param[in]      object_in_params    - pinput parameters secific for the metadata
 *                                        for which the object info is requested for
 *  \param[out]     num_of_objects      - Number of objects for the specific metadata
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_CM_RetrieveAssetObjectCount(
                                            uint32_t    session_handle,
                                            uintptr_t    client_src_handle,
                                            void*       object_in_params,
                                            uint32_t*   num_of_objects);
#else
MDM_INT_STATUS MDM_CM_RetrieveAssetObjectCount(
                                            uint32_t    session_handle,
                                            uint32_t    client_src_handle,
                                            void*       object_in_params,
                                            uint32_t*   num_of_objects);
#endif /* ENABLE_LP64_SUPPORT */

/*****************************************************************************
 *  Function Name : MDM_CM_RetrieveAssetObjectHandles
 *****************************************************************************/
 /*!
 *  \brief          Used to retrieve the handles for the metadata objects
 *
 *  \param[in]      session_handle      - Used to identify the particular session
 *  \param[in]      client_src_handle   - Used to identify the source handle
 *  \param[in]      object_handle_in_params  - input parameters secific for the metadata
 *                                        for which the object  handle info is requested for
 *  \param[in/out]  num_of_handles_requested - Number of objects handles for the specific metadata
 *  \param[out]     p_metadata_sub_handle    - handles
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_CM_RetrieveAssetObjectHandles(
                                            uint32_t                session_handle,
                                            uintptr_t                client_src_handle,
                                            void*                   object_handle_in_params,
                                            uint32_t*               num_of_handles_requested,
                                            API_MDM_Object_Handle*  p_metadata_sub_handle);
#else
MDM_INT_STATUS MDM_CM_RetrieveAssetObjectHandles(
                                            uint32_t                session_handle,
                                            uint32_t                client_src_handle,
                                            void*                   object_handle_in_params,
                                            uint32_t*               num_of_handles_requested,
                                            API_MDM_Object_Handle*  p_metadata_sub_handle);
#endif /* ENABLE_LP64_SUPPORT */

/*****************************************************************************
 *  Function Name : MDM_CM_RetrieveMetadata
 *****************************************************************************/
 /*!
 *  \brief          Used to retrieve the handles for the metadata objects
 *
 *  \param[in]      session_handle      - Used to identify the particular session
 *  \param[in]      client_src_handle   - Used to identify the source handle
 *  \param[in]      num_of_metadata_properties  - Number of metadata properties
 *  \param[in]      retrieval_in_params - input params for retrieving the metadata
 *  \param[out]     retrieval_out_params    - metadata info for the requested property
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_CM_RetrieveMetadata(
                                        uint32_t    session_handle,
                                        uintptr_t    client_src_handle,
                                        uint32_t*   num_of_metadata_properties,
                                        void*       retrieval_in_params,
                                        void*       retrieval_out_params);
#else
MDM_INT_STATUS MDM_CM_RetrieveMetadata(
                                        uint32_t    session_handle,
                                        uint32_t    client_src_handle,
                                        uint32_t*   num_of_metadata_properties,
                                        void*       retrieval_in_params,
                                        void*       retrieval_out_params);
#endif /* ENABLE_LP64_SUPPORT */

/*****************************************************************************
 *  Function Name : MDM_CM_RetrieveMetadataByName
 *****************************************************************************/
 /*!
 *  \brief            This function is used to retrieve metadata property by name
 *
 *  \param[in]      session_handle  - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_CM_RetrieveMetadataByName(
                                uint32_t    session_handle,
                                uintptr_t    client_src_handle,
                                void*       name_medata_param);

#else
MDM_INT_STATUS MDM_CM_RetrieveMetadataByName(
                                uint32_t    session_handle,
                                uint32_t    client_src_handle,
                                void*       name_medata_param);
#endif /* ENABLE_LP64_SUPPORT */

/*****************************************************************************
 *  Function Name : MDM_CM_DestroyMetadataSet
 *****************************************************************************/
 /*!
 *  \brief            Based on the source Destroy the Metadata Handle.
 *
 *  \param[in]        metadata_handle        - Metadata Handle to be Destroyed
 *  \param[in]        mdm_ret_src      - Source details for the data retrieval
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_DestroyMetadataSet(
                                API_MDM_MetadataSet_Handle  metadata_handle,
                                API_MDM_RETRIEVAL_SOURCE    mdm_ret_src);

/*****************************************************************************
 *  Function Name : MDM_CM_CloseDownload
 *****************************************************************************/
/*!
 * \brief           Used to clear the response for TOC session
 *
 *  \param[in]      session_handle  - Used to identify the particular session
 *  \param[in]      client_src_handle  - Used to identify the source handle
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_CM_CloseDownload(
                                    uint32_t session_handle,
                                    uintptr_t client_src_handle);

#else
MDM_INT_STATUS MDM_CM_CloseDownload(
                                    uint32_t session_handle,
                                    uint32_t client_src_handle);
#endif /* ENABLE_LP64_SUPPORT */

/*****************************************************************************
 *  Function Name : MDM_CM_ClearMetadata
 *****************************************************************************/
 /*!
 *  \brief          Used to clear the response from the source for the appropriate handle
 *
 *  \param[in]      session_handle      - Used to identify the particular session
 *  \param[in]      client_src_handle   - Used to identify the source handle
 *  \param[in]        destroy_type      - For Destroy request & Clear the Response
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
#ifdef ENABLE_LP64_SUPPORT
MDM_INT_STATUS MDM_CM_ClearMetadata(
                                uint32_t                session_handle,
                                uintptr_t                client_src_handle,
                                MDM_MDA_DESTROY_TYPE    destroy_type);

#else
MDM_INT_STATUS MDM_CM_ClearMetadata(
                                uint32_t                session_handle,
                                uint32_t                client_src_handle,
                                MDM_MDA_DESTROY_TYPE    destroy_type);
#endif /* ENABLE_LP64_SUPPORT */

/*****************************************************************************
 *  Function Name : MDM_CM_CancelMetadata
 *****************************************************************************/
 /*!
 *  \brief          Used to Cancel the request from the source for the
 *                  appropriate handle
 *
 *  \param[in]      session_handle      - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_CancelMetadata(
                            uint32_t    session_handle);


/*****************************************************************************
 *  Function Name : MDM_CM_DestroyMetadata
 *****************************************************************************/
 /*!
 *  \brief          This api used to destroy the all metadata information
 *                  based on source type(CMDC,MRDVR)
 *
 *  \param[in]      session_handle    - This is handle for the particular session of RMD
 *
 *  \param[in]      destroy_type      - For Destroy request & Clear the Response
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_DestroyMetadata(
                            uint32_t                session_handle,
                            MDM_MDA_DESTROY_TYPE    destroy_type);

/*****************************************************************************
 *  Function Name : MDM_CM_RetrieveSourceStatus
 *****************************************************************************/
 /*!
 *  \brief          This api will be called to get source status Cache Manager.
 *
 *  \return         Source status of CM ( active, inactive)
 *****************************************************************************/
MDM_INT_SOURCE_STATUS MDM_CM_RetrieveSourceStatus(void);

/*****************************************************************************
 *  Function Name : MDM_CM_ClearSessionData
 *****************************************************************************/
 /*!
 *  \brief          This api used to free all CM Releated data structure as well as
 *                  CMDC request/response/property collection handles
 *
 *  \param[in]      session_handle - Used to identify the particular session
 *
 *  \return         Returns the status of the request as MDM_INT_STATUS.
 *                  possible values are
 *                  MDM_INT_STATUS_OK - Request executed successfully.
 *                  MDM_INT_STATUS_INVALID_PARAM - Invalid parameter.
 *                  MDM_INT_STATUS_NOT_OK - Unknown error occurred.
 *
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_ClearSessionData(
                            MDM_CM_SESSION_HANDLE    session_handle);

/*****************************************************************************
 *  Function Name : MDM_CM_SetCurrentClientType
 *****************************************************************************/
 /*!
 *  \brief          This api used to set the current feature with CM. So that
 *                  Each client will check before start its collection with CM
 *
 *  \param[in]      client_type - set this client as current working feature
 *
 *****************************************************************************/
void MDM_CM_SetCurrentClientType( MDM_CM_CLIENT_TYPE client_type);

/*****************************************************************************
 *  Function Name : MDM_CM_GetCurrentClientType
 *****************************************************************************/
 /*!
 *  \brief          This api used to Get the current feature with CM. So that
 *                  Each client will check before start collection with CM. if
 *                  any other feature is already runing with CM, then client will
 *                  make sure to put it into pending list.
 *
 *  \return         Return the current CM runing client(MDM_CM_CLIENT_TYPE)
 *****************************************************************************/
MDM_CM_CLIENT_TYPE MDM_CM_GetCurrentClientType(void);

/*****************************************************************************
 *  Function Name : MDM_CM_UpdateStoragePath
 *****************************************************************************/
 /*!
 *  \brief          This function is for client to update the storage path where it is dynamically
 *                      getting updated.
 *
 *  \return         Returns MDM_INT_STATUS - MDM_INT_STATUS_OK/MDM_INT_STATUS_NOT_OK
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_UpdateStoragePath(
                                            uint32_t session_handle,
                                            uint8_t * storage_path);

/*****************************************************************************
 *  Function Name : MDM_CM_UpdateConfigParams
 *****************************************************************************/
 /*!
 *  \brief          This function is for client to update the configuration parameters
 *                  where it is dynamically getting updated.
 *
 *  \return         Returns MDM_INT_STATUS - MDM_INT_STATUS_OK/MDM_INT_STATUS_NOT_OK
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_UpdateConfigParams(
                                            MDM_CM_CONFIG_INFO  config_info,
                                            uint32_t            session_handle,
                                            void*               config_value);

/*****************************************************************************
 *  Function Name : MDM_CM_InitiateTOCAndImageCollection
 *****************************************************************************/
 /*!
 *  \brief          This function is for vod client to initiate just TOC and Image collection without
 *                      VOD DB download.
 *
 *  \return         Returns MDM_INT_STATUS - MDM_INT_STATUS_OK/MDM_INT_STATUS_NOT_OK
 *****************************************************************************/
MDM_INT_STATUS MDM_CM_InitiateTOCAndImageCollection(
                                            uint32_t session_handle,
                                            uint8_t * file_name);

/* API prototype <END> */

#ifdef MDM_MOCK_ENABLED
uint32_t MDM_CM_GetFileState(
                            MDM_CM_SESSION_HANDLE session_handle);
#endif /* MDM_MOCK_ENABLED */

#ifdef __cplusplus
}
#endif

#endif /* __INC_MDM_CACHE_MANAGER__ */

