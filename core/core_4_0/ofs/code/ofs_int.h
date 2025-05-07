/*****************************************************************************
*  Copyright (c) 2001  : NDS
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS . without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :    Object Filing System
*  Task/Module Name    :    OFS
*  File Name           :    OFS_INT.H
*  Author              :    Chris Power
*  Originated          :
*
*  Description         :    The internal header file for the OFS
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.34  $$Author:   karthickr  $$Date:   Jun 15 2007 17:22:20  $
*
******************************************************************************/

#ifndef OFS_INT_HEADER_INC
#define OFS_INT_HEADER_INC


/**************
 *  Defines   *
 **************/
#define DUMMY_TASK                      (0xFF)
#define NO_OF_OBJECT_HANDLES            (255)        /* Change with the OFS extention modification */

#define OFS_TAG_SIG                     (0x0F500000) /* or'd into object tags allocated by OFS */
#define OFS_INDEX_TO_TAG(i)             (OFS_TAG_SIG | (ULONG)(i))


#define NO_SCHEME                       (0)
#define FILE_SCHEME                     (1)
#define DSMCC_SCHEME                    (2)
#define HTTP_SCHEME                     (3)
#define HTTPS_SCHEME                    (4)   /* secured HTTP */
#define USBFS_SCHEME                    (5)
#define ARCHIVE_SCHEME                  (6)
#ifdef BFS_USED
#define BFS_SCHEME                      (7)
#endif /* BFS_USED */
#define FFS_SCHEME                      (8)
#ifdef SAM_USED
#define HDD_SCHEME                      (9)
#endif
#define LINUX_FS_SCHEME                 (10)
/*ULive01749669*/
#define ALLOCATED_SCHEME                (255) /* special scheme for allocating schemes */

#define FILE_SCHEME_TAG                 ("file:")       /*e.g. file:/home.htm*/
#define DSMCC_SCHEME_TAG                ("dsmcc:")      /*e.g. dsmcc:/home.htm*/
#define HTTP_SCHEME_TAG                 ("http:/")      /*e.g. http://home.htm*/
#define HTTPS_SCHEME_TAG                ("https:/")     /*e.g. https://home.htm*/
#define USBFS_SCHEME_TAG1               ("a:/")         /*e.g. a:/dir1/file1.ext */
#define USBFS_SCHEME_TAG2               ("b:/")         /*e.g. b:/dir1/file2.ext */
#define USBFS_SCHEME_TAG3               ("c:/")         /*e.g. c:/dir3/file2.ext */
#define USBFS_SCHEME_TAG4               ("d:/")         /*e.g. d:/dir3/file.ext */
#define USBFS_SCHEME_TAG5               ("e:/")         /*e.g. e:/dir5/file4.ext */
#define USBFS_SCHEME_TAG6               ("f:/")         /*e.g. f:/dir5/file5.ext */
#define USBFS_SCHEME_TAG7               ("g:/")         /*e.g. g:/dir6/file.ext */
#define USBFS_SCHEME_TAG8               ("h:/")         /*e.g. h:/dir7/file1.ext */
#define LINUX_FS_SCHEME_TAG             ("linuxfs:")   /*e.g. linuxfs:/NDS/bin/test.txt*/
#define ARCHIVE_SCHEME_TAG              ("archive://")  /*e.g. archive://dir/file1.ext */

#define OFS_RDONLY                      (0x1)
#define OFS_WRONLY                      (0x2)
#define OFS_RDWR                        (0x4)
#define OFS_CREATE                      (0x8)

#ifdef BFS_USED

/* PARTITION DIVERSITY - ADDING OF NEW BFS PARTITION should be handled here
   Partition List as of now - Partition A, B */

#define BFS_SCHEME_TAG                  ("bfs://")  /*e.g. bfs:b://dir/file1.ext */

#endif /* BFS_USED */
#define FFS_SCHEME_TAG                  ("ffs://")      /*e.g. ********** */
#ifdef SAM_USED
#define HDD_SCHEME_TAG                  ("hdd://")       /*e.g. hdd://home.jpg*/
#endif


#define MAX_TAG_LEN                     (8)
#define FILE_SCHEME_TAG_LEN             (5)
#define DSMCC_SCHEME_TAG_LEN            (6)
#define HTTP_SCHEME_TAG_LEN             (6)
#define HTTPS_SCHEME_TAG_LEN            (7) /* secured HTTP */
#define USBFS_SCHEME_TAG_LEN            (3)
#define ARCHIVE_SCHEME_TAG_LEN          (8)
#define LINUX_FS_SCHEME_TAG_LEN          (8) /*GK:*/
#ifdef BFS_USED
#define BFS_SCHEME_TAG_LEN              (6) /* BFS:// */
#endif /* BFS_USED */
#define FFS_SCHEME_TAG_LEN              (6) /* "ffs://"  */
#ifdef SAM_USED
#define HDD_SCHEME_TAG_LEN              (6) /* "hdd://"  */

#endif

#define DEFAULT_NAME_LEN                (11)
#define DEFAULT_NAME                    ("default.xxx")

/* CQ1725235: Astro wishlist URL for requesting HTTP object acquisition
 *            may not require to be greater than 5k. */
#ifdef MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH
#if MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH > (5 *1024)
#err_server_request_URL_length_should_not_exceed_5k_please
#endif
#define MAX_PATH_LEN                   (MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH + DEFAULT_NAME_LEN)
#else
#define MAX_PATH_LEN                   (1024 + MAX_TAG_LEN)
#endif

#define TEMP_BUFFER_LENGTH              (128)
#define UNKNOWN_VERSION_NO              (0xFFFFFFFF)

/* ofs_cache.validity.dsmcc.status flags */
#define OFS_CACHE_ENTRY_UP_TO_DATE      (0x01)

#if defined(OFS_MAX_CACHE_SIZE)
#define OFS_MAX_CACHE_CAPACITY          (OFS_MAX_CACHE_SIZE * 1024)
#else
/* Ensure that these values do not exceed OFS_MAX_CACHE_SIZE set in cmm_int.h */
#if defined(DEBUG) || defined(STB_MINIMAL_RAM_USAGE)
  #define OFS_MAX_CACHE_CAPACITY        (130 * 1024)
#elif defined(SKYLIFE_HEAP_INCREASE)
  #define OFS_MAX_CACHE_CAPACITY        (2418 * 1024)
#else
  #define OFS_MAX_CACHE_CAPACITY        (370 * 1024)      /* (bytes) */
#endif
#endif

/* OFS cache size for USB should not exceed 10% of total OFS cache capacity */
#define OFS_MAX_USBFS_CACHE_CAPACITY         ( (10 * OFS_MAX_CACHE_CAPACITY) / 100 )

#if defined(SKYLIFE_HEAP_INCREASE)
    #define OFS_CACHE_LENGTH            (600)
#elif defined (DOGAN_FEATURES)
    #define OFS_CACHE_LENGTH            (270)
    /* CQ793222: For projects which have many iTV apps objects were not cached even if enough OFS cache memory
       was available because the no. of cache objects was limited */
#elif defined CORE_CONFIG_OVERRIDE_OFS_CACHE_LENGTH
    #define OFS_CACHE_LENGTH  (CORE_CONFIG_OVERRIDE_OFS_CACHE_LENGTH)
#else
    #define OFS_CACHE_LENGTH            (50)
#endif

#define OFS_CACHE_INVALID_INDEX         (OFS_CACHE_LENGTH)  /* ie. max indx + 1 */

#define OFS_PRELOAD_DIR                 ("___")

#define NO_CLIENT                       (0xFF)
#define APP_CLIENT                      (0)
#define XTV_CLIENT                      (1)

/* Values for object_list.state */
#define OBJ_STATE_NEW                   (0)
#define OBJ_STATE_CHECKING              (1)
#define OBJ_STATE_PROCESSED             (2)
#define OBJ_STATE_LINKED                (3)

/* Special value for object_list.link */
#define NO_LINK                         (0xFF)

/* CQ 962911*/
#define HTTP_VER_1 "http/1.0"
#define HTTP_VER_1_1 "http/1.1"

#ifdef HTTPC_USED
#define HTTP_LO_LENGTH                  (16)
#define HTTP_LO_IDENTIFIDER             ("http://127.0.0.1")
#endif

#ifdef SAM_USED
#define OFS_SAM_CLIENT_ID (7) /* default SAM QUOTA client ID of OFS*/
#endif /* SAM_USED */

/**************
 *  Structs   *
 **************/

typedef struct ofs_extra_obj_info
{
  USHORT  http_acq_priority;
  BOOLEAN client_provides_memory;
  BOOLEAN http_response_hdr_req;
  BOOLEAN http_last_chunk_required;
  ULONG   obj_acquisition_timeout;
  OFS_OBJ_CACHING_PRIORITY      obj_cache_priority;
  OFS_HTTP_VALIDATION_MODEL validation_obj;
  OFS_HTTP_REDIRECTION_PROPERTY redirection_prop; /*CQ784007-Enhancement for HTTP redirection support.*/
  BOOLEAN  close_notification_required;
  BOOLEAN http_head_req; /* CQ 954931 - to specify http HEAD request to be sent */
  OFS_OBJ_DOWNLOAD_PRIORITY ofs_download_priority; /* CQ 982743 - HTTP prioritization required
                                                        for Streaming and Background data */
  BOOLEAN http_error_resp_required; /* CQ 1000971 - HTTP error status response handling in core HTTP client */
  BOOLEAN http_is_streaming_data;   /*CQ1146554 */

  ULONG		obj_memory_alignment;		/* to allocate memory w.r.t given alignment and not to read data from cached object */
 #ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    
  OFS_HTTP_INTERFACE_PREFERENCE http_interface_preference; /*the interface to which the http socket will be bound to depoending on client requirement in case of multi IF.*/
#endif
}OFS_EXTRA_OBJ_INFO;

typedef struct object_list
{
  UBYTE *cache_filename;            /* ptr to dynamic memory */
  OFS_SEND_CLIENT_EVENT send_event; /* client event queue for posting response */
  MEMORY_TAG add_info_tag;          /* this is a locked memory tag, to be released when object is closed */
  MEMORY_TAG object_type_tag;       /* buffer to store http content type response */
  FM_FILE file_tag;                 /* local file system tag */
  USHORT cache_index;
  USHORT link;                      /* index of other entries for same object */
  UBYTE scheme;
  UBYTE state;
  UBYTE object_open_mode;           /*will take values "r" for read mode and "w" for write mode for USBFS.*/
  OFS_EXTRA_OBJ_INFO extra_obj_info;
  #if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
  LONG usb_handle;
  #endif
  OBJ_TAG source_obj_tag;
  ULONG off_set;
  ULONG fileID;
  ULONG user_tag;
  BOOLEAN ofs_cache_not_required; /* CQ 1000971 */
} OBJECT_LIST;

typedef struct ofs_monitor_object
{
  OS_EVENT *client_ev_queue;        /* client event queue for posting response */
  MEMORY_TAG object_name_tag;
  MEMORY_TAG next_tag;
  MEMORY_TAG previous_tag;
  ULONG version;
  UBYTE scheme;
}OFS_MONITOR_OBJECT;

typedef struct ofs_data
{
  OBJECT_LIST object_tag_list[NO_OF_OBJECT_HANDLES]; /* The Object Handles */
  UBYTE       object_pos;   /* position of the last allocated object tag */
} OFS_DATA;

typedef struct ofs_dsmcc_validity
{
  ULONG       version;
  UBYTE       status;
} OFS_DSMCC_VALIDITY;

typedef struct ofs_http_validity
{
  TIME_STAMP  last_checked;     /* 0 or date/time in seconds from 01Jan1970 */
  TIME_STAMP  last_modified;    /* 0 or date/time in seconds from 01Jan1970 */
  TIME_STAMP  cache_lifetime;   /* 0 or date/time in seconds from 01Jan1970 */
} OFS_HTTP_VALIDITY;

typedef struct ofs_usbfs_validity
{
    ULONG reserved;

} OFS_USBFS_VALIDITY;

typedef union ofs_cache_validity
{
  OFS_DSMCC_VALIDITY dsmcc;
  OFS_HTTP_VALIDITY  http;
  OFS_USBFS_VALIDITY usbfs;

} OFS_CACHE_VALIDITY;

typedef struct ofs_cache
{
  MEMORY_TAG         ram_tag;       /* pointer to non filed object */
  MEMORY_TAG         cachename_tag;
  MEMORY_TAG         http_response_hdr_tag;
  ULONG              http_response_hdr_size;
  OFS_CACHE_VALIDITY validity;
  ULONG              size;
  USHORT             namelen;       /* length of cache filename */
  USHORT             previous_index;
  USHORT             next_index;
  UBYTE              scheme;
  UBYTE              locks;         /* number of concurrent locks */
  TIME_STAMP                last_accessed_time;
  OFS_OBJ_CACHING_PRIORITY  priority;

} OFS_CACHE;

#ifdef HTTPC_USED
typedef struct ofs_http_header_cache
{
  OBJ_TAG       obj_tag;
  MEMORY_TAG    std_http_hdr_tag;
  ULONG         std_http_hdr_size;
  MEMORY_TAG    client_prop_http_hdr_tag;
  ULONG         client_prop_http_hdr_size;
  /* The last added header type is stored here */
  HTTP_HEADER_TYPE  http_request_hdr_type;
} OFS_HTTP_HEADER_CACHE;
#endif

typedef struct scheme_list
{
  UBYTE  scheme_type;
  size_t len;
  UBYTE  *scheme_name;  /* [MAX_TAG_LEN + 1] */
} SCHEME_LIST;

/* This struct is used to request for Object caching in OFS */
typedef struct _ofs_obj_cache_request
{
    UBYTE               scheme;         /* [IN] Object Scheme HTTP(s), DSMCC, FILE... */
    OFS_CACHE_VALIDITY  validity;       /* [IN] Cache Validity information */
    UBYTE               *object_name;   /* [IN] Object Name */
    ULONG               object_size;    /* [IN/OUT] Object Size in bytes */
    OFS_OBJ_CACHING_PRIORITY    cache_priority; /* [IN/OUT] Object Cache Priority */
    FM_FILE             file_handle;    /* [OUT] File handle from RAM FS */
    UBYTE               *p_obj_data;    /* [OUT] Object data */
    USHORT              cache_index;    /* [OUT] Object Location in Cache */

}OFS_OBJ_CACHE_REQUEST;



/* This enum should be private to OfsCacheNameBuild(), but has been typedef'd
   and placed here to avoid breaking coding standards. */
typedef enum parse_state
{
  PARSE_INIT          = 0,
  PARSE_ONE_SLASH,
  PARSE_IN_DOMAIN,
  PARSE_DOMAIN_ENDED,
  PARSE_IN_PATHNAME
} PARSE_STATE;

#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
typedef enum {
    LINUXFS = 0,
    ERTFS,
    XTVFS,
    UNKNOWN_FS
}USB_FILESYSTEM_TYPE;

typedef enum {
    GET_FIRST = 0,
    GET_NEXT
}USB_GET_ITEM_ORDER;

#endif

/**************
 *  Protos    *
 **************/


/************************** OfsOpen.c ***************************/
void OfsActionOpenObject(OFS_PL_OPEN_OBJECT *payload);
void OfsOpenSucceeded(USHORT indx, UBYTE *obj_ptr, ULONG obj_size);
void OfsOpenFailed(USHORT indx, STATUS status);
void OfsObjectAcqCloseSucceeded(USHORT indx);
STATUS FindFreeObjectTag(OBJ_TAG *object_tag);
void OfsFreeObjectTag(USHORT indx);
void OfsFindSchemeType(const UBYTE *object_name, UBYTE *scheme, UBYTE *scheme_len);
void OfsOpenChainedFileFailed(USHORT indx, STATUS status);

/* CQ 1000971 - HTTP error status response handling in core HTTP client */
void OfsObjectErrorResponseRead(USHORT indx, UBYTE *obj_ptr, ULONG obj_size,
             STATUS error_acq_status);


STATUS OfsGetArchiveInformation(OFS_ARCHIVE_INFO_REQUEST *ofs_archive_info_req, OFS_ARCHIVE_INFORMATION *archive_obj_info);
void OfsActionOpenObjectSync(OFS_PL_OPEN_OBJECT_SYNC *payload, OS_EVENT *mailbox, USHORT mailbox_count);
STATUS OfsObjectSync(OBJ_TAG object_tag);


/************************** OfsRead.c **************************/
void OfsActionReadObject(OFS_PL_READ_OBJECT *payload);
void OfsReadSendSuccessNotification(USHORT indx, UBYTE *buffer, LONG bytes_read, STATUS status);
void OfsReadSendFailNotification(USHORT indx, STATUS status);

/************************** OfsWrite.c **************************/
void OfsActionWriteObject(OFS_PL_WRITE_OBJECT *payload);
void OfsWriteSendNotifcation(USHORT indx, ULONG bytes_written , STATUS status);

/************************** OfsClose.c ***************************/
void OfsActionCloseObject(OFS_PL_CLOSE_OBJECT *payload);
STATUS OfsCloseSourceArchive(OBJ_TAG object_tag, UBYTE *source_archive_obj);
STATUS OfsActionSuspendObject(OFS_PL_HTTP_SUSPEND_OBJECT *payload);


/************************** OfsInit.c ***************************/
void OfsInit (void);

/************************** ofsconn.c ***************************/
void OfsConnInit(void);
#ifdef HTTPC_USED
void OfsApiActionEstablishConnectionEx(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);

void OfsActionMakeConnectionEx(OFS_PL_MAKE_CONNECTION_EX *connection, OS_EVENT *mailbox,
    USHORT mailbox_count);

STATUS OfsSendEventToAllClients(ULONG event, void *payload, UBYTE payload_size);

void OfsApiActionCloseConnection(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);

void OfsActionInferfaceAccessStatus(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);

/* ULive00898856 - return path configuration changes required in http wrapper */
void OfsApiActionRegisterClient(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);

void OfsApiActionRegisterNetworkCallback(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);

void OfsApiActionGetNetworkStatus(void *payload);
#endif

/************************** OfsHttp.c ***************************/
#ifdef HTTPC_USED
STATUS OfsIsValidClient(OFSFNCLBK OFSSendClientEvent, UBYTE *indx);
STATUS OfsHttpCloseObject(USHORT indx);
void OfsActionConfigReturnPath(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);
void OfsApiActionConfigReturnPath(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);
void OfsApiActionConfigProxyServer(MEMORY_TAG *proxy_tag);
void OfsApiActionConfigUserAgent(MEMORY_TAG *user_agent_tag);
void OfsActionMakeConnection(OFSFNCLBK *client_id, OS_EVENT *mailbox, USHORT mailbox_count);
void OfsApiActionEstablishConnection(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);
void OfsActionCloseConnection(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);
void OfsApiActionPostData(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);
void OfsActionHttpResult(OFS_PL_HTTP_RESULT *payload);
void OfsActionHttpReadStatus(OFS_PL_HTTP_READ_STATUS *payload);
void OfsActionServerConfigStatus(OFS_PL_HTTP_SERVER_CONFIG_STATUS *payload);
void OfsActionHttpCommLinkReport(OFS_PL_HTTP_COMM_LINK_STATUS *payload);
void OfsActionHttpRtnPathStatus(OFS_PL_HTTP_RTNPATH_CONFIG_STATUS *payload);
/* added to enable CQ9452 - Simple dial up API's */
void OfsApiActionSetRemoteLoginDetails(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);
void OfsApiActionSetRemotePhoneNumber(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);
void OfsSendClientValidateObjResponse(OFS_PL_HTTP_RESULT *payload, ULONG obj_index);
STATUS ConvertHttpStatusToOfsStatus(USHORT http_resp_status_code);
#endif /* HTTPC_USED */
void OfsApplCallbackFn(ULONG event, void *payload, UBYTE payload_size);

/************************** OfsDsmcc.c **************************/
STATUS OfsDsmccAcquireNamedObject (UBYTE *object_name, OBJ_TAG object_tag);
STATUS OfsDsmccCloseObject(USHORT indx);
STATUS OfsEnquireDsmccObjectVersion(UBYTE *object_name, ULONG *p_version);
STATUS OfsReadDsmccStartUrl(TAG tag, UBYTE *ptr, UBYTE ptr_len);
void OfsProcessDsmccObjectAcquired (OFS_PL_DSMCC_OBJECT_ACQUIRED *payload);
void OfsProcessDsmccObjectNotAcquired(OFS_PL_DSMCC_OBJECT_NOT_ACQUIRED *payload);
void OfsProcessDsmccCarouselEnabled(OFS_PL_DSMCC_START_URL *payload);
void OfsProcessDsmccCarouselDisabled(void);
void OfsProcessDsmccCarouselUpdated(void);

void OfsDsmccMonitorObjectUpdate(void);

/************************** OfsFile.c ***************************/
STATUS OfsOpenFromFM(const UBYTE *object_name, UBYTE *open_mode, ULONG *size, USHORT indx, UBYTE **file_base, BOOLEAN sync_post);
STATUS OfsOpenSourceArchiveFromFM(const UBYTE *object_name, UBYTE *open_mode, ULONG size, USHORT indx, UBYTE **obj_ptr);
STATUS OfsCloseSourceArchiveFromFM(const UBYTE *object_name, USHORT indx);
STATUS OfsConvertFileStatus (STATUS file_status);

/************************** OfsTask.c ***************************/
STATUS OfsSendEventToClient (const OFS_SEND_CLIENT_EVENT *send_event, ULONG event, void *payload, UBYTE payload_size);
STATUS OfsObjTagToIndex(OBJ_TAG object_tag, USHORT *p_index);
STATUS OfsSchemeObjTagToIndex(UBYTE scheme_type, OBJ_TAG object_tag, USHORT *p_index);
STATUS OfsGetObjectInformation(USHORT indx, OFS_OBJECT_INFORMATION *ofs_obj_info);

/************************** OfsCache.c ***************************/
STATUS OfsCacheNameBuild(const UBYTE *source_name, UBYTE **ppCache_filename, UBYTE *p_scheme);
STATUS OfsCacheObject (OFS_OBJ_CACHE_REQUEST *p_cache_req);
STATUS OfsCacheLock(const UBYTE *object_name, USHORT *p_index);
STATUS OfsCacheUnlock(USHORT indx);
/********** CQ755370 *********/
/* This function is added to just decrement lock count if object exists in cache
   for OFS object request, validity of cached object expired and to avoid modifying
   last accessed time so that Purge cache will remove the expired object */
STATUS OfsCacheDecrementLockCount(USHORT indx);
STATUS OfsCacheRemoveObject(USHORT indx);
STATUS OfsCacheClear(UBYTE scheme);
STATUS OfsCacheGetValidity(USHORT indx, OFS_CACHE_VALIDITY *p_validity);
STATUS OfsCacheSetValidity(USHORT indx, OFS_CACHE_VALIDITY *p_validity);
UBYTE OfsCacheGetLockCount(USHORT indx);
void OfsCacheNoteDsmccUpdate(void);
void OfsCacheInit(void);
STATUS OfsMoveObjectToHighCache(USHORT cache_index);
STATUS OfsCacheIncLock(USHORT indx);
STATUS OfsCacheIncMemoryLock(USHORT indx);
STATUS OfsCacheMemoryUnlock(USHORT indx);
STATUS OfsCacheRead(USHORT indx, USHORT object_index);
ULONG OfsGetCacheSize (void);
ULONG OfsGetAvailableUSBCacheSize (void);
STATUS OfsGetCacheObjectPointer (USHORT cache_index , UBYTE *p_obj_ptr);
void OfsUsbfsCacheSizeIncrement (ULONG obj_size);
void OfsUsbfsCacheSizeDecrement (ULONG obj_size);
ULONG OfsUsbfsGetObjectCacheSize (USHORT cache_index);
STATUS OfsCacheRetrieveEntryInCache(USHORT cache_index, UBYTE **p_obj_ptr);
void OfsActionCacheClear(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);
void OfsProcessDsmccSRGAcquired(OFS_PL_DSMCC_SRG_ACQUIRED *payload);

#ifdef HTTPC_USED
void OfsSessionsInit(void);
STATUS OfsCacheAllocHttpHeaderMemory (OBJ_TAG object_tag,  HTTP_HEADER_TYPE header_type, ULONG header_size, MEMORY_TAG *header_tag);
STATUS OfsGetHeaderInfoFromHttpHeaderCache(OBJ_TAG object_tag,  HTTP_HEADER_TYPE header_type, ULONG *header_size, MEMORY_TAG *header_tag);
STATUS OfsGetHttpHeaderInfoFromObjectCache (USHORT cache_index, ULONG *header_size, MEMORY_TAG *header_tag);
void OfsAttachHttpHeaderInfoToObjectCache (ULONG indx, ULONG header_size, MEMORY_TAG header_tag);
STATUS OfsCacheFreeHttpHeaderMemory(OBJ_TAG object_tag, HTTP_HEADER_TYPE header_type);
STATUS OfsCacheFreeHttpHeaderEntry (OBJ_TAG object_tag);
STATUS OfsAddHttpRequestHeader(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property);
STATUS OfsGetHttpResponseHeaderEntry(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property);
STATUS OfsGetHttpResponseHeaderFull(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property);
void OfsFreeAllHttpObjCacheHeadersForClient(OFSFNCLBK client_id);
STATUS OfsSetClientSpecificProp(OFS_CLIENT_PROPERTY *client_property, OFSFNCLBK SendClientEv);
STATUS OFSGetClientSpecificProp(OFS_CLIENT_PROPERTY_TYPE type, BOOLEAN * sgw_processing, OFSFNCLBK SendClientEv);
void OfsActionSetClientProperty(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);
STATUS OfsGetHttpResponseCode(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property);
#endif


void OfsActionSetObjectProperty(int event, void *payload, OS_EVENT *mailbox, USHORT mailbox_count);
void OfsActionGetObjectProperty(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);
/************************** OfsPost.c ***************************/
void OfsActionPostObject(OFS_PL_POST_OBJECT *payload);

/************************** OfsTrg.c ***************************/
void OfsActionAtvefTrigger(UBYTE *payload);
STATUS OfsReadAtvefTriggerPayload(TAG tag,
                                  UBYTE *ptr,
                                  UBYTE ptr_len);

/************************** OfsUpDte.c ***************************/
void OfsStartMonitoringObject(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);
void OfsStopMonitoringObject(void* payload);
void OfsActionPurgeCache(void *payload, OS_EVENT *mailbox, USHORT mailbox_count);

/************************** Ofsusbfs.c ***************************/

STATUS OfsSeekfsObject(OBJ_TAG objtag, OFS_SEEK_MODE whence, MW_LONG64 *poffset);
STATUS OfsCreateDirectory(UBYTE *pPath);
STATUS OfsRemoveDirectory(UBYTE *pPath);
STATUS OfsRenameDirectory(UBYTE *psrc, UBYTE *pdest);
STATUS OfsChangeDirectoryMode(UBYTE *pPath, OFS_FILESYS_MODE action);
#if (defined(LINUX_FS_ENABLE) || defined(FAT_SUPPORT))
void InitialiseUsbfs(void);
STATUS OfsMountDrive(LONG device_no,  BYTE drives[OFS_MAX_USBFS_DRIVES_SUPPORTED], UBYTE *pnrofpartitions);
STATUS OfsOpenUsbfsObject(UBYTE *cache_filename, UBYTE *open_mode, ULONG object_size, USHORT indx);
STATUS OfsCloseUsbfsObject(USHORT indx);
STATUS OfsReadUsbfsObject(OBJ_TAG p_object_tag, UBYTE* buffer, ULONG length, LONG *pbytesread);
STATUS OfsWriteUsbObject(OBJ_TAG objtag, const UBYTE *pbuffer,ULONG numbytes);
STATUS OfsGetCWD(UBYTE *pPwd);
STATUS OfsSetCWD(UBYTE *pPwd);
STATUS OfsCopyObject(UBYTE *psrcpath, UBYTE *pdestpath);
STATUS OfsRenameObject(UBYTE *psrcpath, UBYTE *pdestpath);
STATUS OfsGetDirAttributes(UBYTE *pPath, OFS_DIR_ATTRIBUTES *pdir_attributes);
STATUS OfsIsFileOrDirectory (UBYTE *pPath, BOOLEAN *pstatus);
STATUS OfsGetObjectAttributes (UBYTE *pfilepath, OFS_OBJECT_ATTRIBUTES *pobjectattr);
STATUS OfsUnmount (LONG device_no);
STATUS OfsGetNrOfItemsInDirectory(UBYTE *pPath, ULONG match_flags, UBYTE *pmatch_pattern,ULONG *pnr_of_items);
STATUS OfsGetFirstItem(OFS_ITEM_INFO *pitem_info);
STATUS OfsItemCountInDir (UBYTE *pPath,ULONG *dir_count,ULONG *file_count,ULONG *hidden_count);
STATUS OfsGetNextItem(OFS_ITEM_INFO *pitem_info);
STATUS OfsEndItemListing(void);
STATUS OfsRemoveUsbfsObject(UBYTE *pPath);
STATUS OfsGetUSBDriveInfo(OFS_USB_DRIVES drive_info[OFS_MAX_USBFS_DRIVES_SUPPORTED]);
STATUS OfsGetItem(OFS_ITEM_INFO *pitem_info, USB_GET_ITEM_ORDER item_order);
STATUS OfsGetFstypeFromPath(UBYTE *pPath, USB_FILESYSTEM_TYPE *pfstype);
STATUS USBFS_Create_Dir(UBYTE *object_name);
STATUS USBFS_Remove_Dir(UBYTE *object_name);
STATUS USBFS_Rename_Dir(UBYTE *psrc, UBYTE *pdest);
STATUS USBFS_Change_Dir(UBYTE *pPath, OFS_FILESYS_MODE action);
STATUS USBFS_Seek(OBJECT_LIST *object_entry, MW_LONG64 *poffset, OFS_SEEK_MODE whence);
#endif

#ifdef LINUX_FS_ENABLE
STATUS OfsGetLinuxObjectAttributes(UBYTE *pfilepath, OFS_OBJECT_ATTRIBUTES *pobjectattr);
#endif /* #ifdef LINUX_FS_ENABLE */


STATUS GetDirSize (UBYTE *dir_path, MW_ULONG64 *drive_size);
STATUS TraversePath (UBYTE *path);
STATUS GetObjectAttributes(UBYTE *pfilepath, OFS_OBJECT_ATTRIBUTES *ObjAttributes);
STATUS GetDirAttributes(UBYTE *pdirPath, OFS_DIR_ATTRIBUTES *dir_attributes);
void ERTFS_InputPathConversion(UBYTE *path);
STATUS OfsHttpSuspendObject(USHORT indx);

#ifdef BFS_USED
STATUS Ofs_GetLastBFSErrStatus(UBYTE* file_name);
#endif

/**************
 *  Globs     *
 **************/
extern OFS_DATA g_ofs_data;

#ifdef SAM_USED
STATUS Ofs_ConvertHDDtoOFSErr(LONG hdd_err);
LONG   OfsGetSAMClientID(UBYTE * filename, USHORT *skip_client_id);
#endif

STATUS OfsIsDirectoryExists(UBYTE *object_name, BOOLEAN *is_dir);
STATUS OfsRemoveDirectoryWithCallback(UBYTE *object_name, void *pCallbackFn, void *payload);

BOOLEAN IsOfsObjOpen(UBYTE *filename);

/* Removed DEBUG_OFS and DEBUG_LOG because we are not using rtip at all*/

#endif /* OFS_INT_HEADER_INC */

