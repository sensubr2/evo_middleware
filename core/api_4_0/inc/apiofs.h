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
*  File Name           :    APIOFS.H
*  Author              :    A.Boden
*  Originated          :
*
*  Description         :    The application header file for the OFS
*                      :
*
******************************************************************************
*
*  Modification History
*  --------------------
*  $Revision:   1.26  $$Author:   aravindan  $$Date:   Feb 25 2007 14:25:24  $
*
******************************************************************************/

#ifndef OFS_API_HEADER_INC
#define OFS_API_HEADER_INC

/*! \file apiofs.h
 *  \brief  The application header file for the OFS
 *
 */


#include "api_cmm.h"

/**************
 *  Defines   *
 **************/
/*! \ingroup apiofs_status_values
 * @{
 */
#define INVALID_FD (-1)

/*! \brief  status return values */
#define ERR_OFS_INVALID_SCHEME                      (1004)  /*!< scheme not recognised*/
#define ERR_OFS_INVALID_OBJECT_TAG                  (1005)  /*!< invalid object tag passed*/
#define ERR_OFS_NO_CACHE_AVAILABLE                  (1006)  /*!< OFS cache limit has been exceeded, close some objects to rectify */
#define ERR_OFS_SCHEME_NOT_AVAILABLE                (1007)  /*!< scheme presently unavailable*/
#define ERR_OFS_UNSPECIFIED                         (1008)  /*!< error occured, no details available*/
#define ERR_OFS_OBJ_IN_USE                          (1010)  /*!< object presently unavailable*/
#define ERR_OFS_OBJ_NOT_FOUND                       (1011)  /*!< object not found*/
#define ERR_OFS_INVALID_REQ                         (1012)  /*!< invalid request made  - e.g. remove DSMCC object*/
#define ERR_OFS_NO_INTERNAL_RESOURCE                (1013)  /*!< ran out of internal resource - eg. insufficient memory space */
#define ERR_OFS_SOCKET_CONNECTION_ERROR             (1014)  /*!< problem with making a socket connection - user should retry sending the request */
#define ERR_OFS_IP_NETWORK_DOWN                     (1015)  /*!< no ip network */
#define ERR_OFS_OBJECT_MOVED                        (1016)  /*!< object has been moved to a new location */
#define ERR_OFS_OBJECT_REDIRECTED                   (1017)  /*!< object redirected to a new location */
#define ERR_OFS_INVALID_TRIGGER_TAG                 (1018)  /*!< invalid trigger tag passed*/
#define ERR_OFS_INVALID_MONITORED_OBJ_TAG           (1019)  /*!< TAG passed back from the application is invalid or has been tampered with */
#define ERR_OFS_INVALID_SESSION                     (1020)  /*!< attempted to utilise HTTP resource without first siezing session */

/*! \brief  added to enable CQ9452 - Simple dial up API's */
#define RETURN_PATH_CONNECTED                       (1021)  /*!< error - tried to reconfigure user name / password or phone number and connection was running*/
#define RETURN_PATH_NOT_CONFIGURED                  (1022)  /*!< error - tried to reconfigure user name / password or phone number and failed */
#define PPP_NOT_SUPPORTED                           (1023)  /*!< error - tried to reconfigure PPP details on an interface that does not support it*/
#define PHONE_NUMBER_NOT_SUPPORTED                  (1024)  /*!< error - tried to reconfigure phone number on an interface that does not support it*/

/*! \brief  added for more detail - the corresponding HTTP status code is shown in the comment */
#define ERR_OFS_BAD_REQUEST                         (1025)  /*!< 400 - syntax not understood by the server */
#define ERR_OFS_ACCESS_FORBIDDEN                    (1026)  /*!< 403 - request refused by the server */
#define ERR_OFS_CONTENT_NOT_FOUND                   (1027)  /*!< 404 - Request-URI unmatched by the server */
#define ERR_OFS_CONTENT_GONE                        (1028)  /*!< 410 - no longer available at the server */
#define ERR_OFS_SERVER_ERROR                        (1029)  /*!< 5xx - error at the server */
#define ERR_OFS_NO_HTTP_CONTENT_TYPE                (1030)  /*!< No http Content */
#define ERR_OFS_MAX_SESSIONS_EXCEEDED               (1031)  /*!< Exceeded the maximum number of sessions */
#define ERR_OFS_INVALID_CLIENT_ID                   (1032)  /*!< If the function callback already exists */
#define ERR_OFS_UNAUTHORISED_REQUEST                (1033)  /*!< 401 - Unauthorised object */
#define ERR_OFS_DNS_NAME_RESOLVE_ERROR              (1034)  /*!< gethostbyname() failed */
#define ERR_OFS_CONFIG_INPROGRESS                   (1035)  /*!< OFS is in Process of configuring the interface */
#define ERR_OFS_INSUFFICIENT_MEMORY                 (1036)  /*!< Given memory is less than the memory required */
#define ERR_OFS_HEADER_ENTRY_NOT_FOUND              (1037)  /*!< Entry is not found in the header*/
#define ERR_OFS_RESPONSE_HEADER_NOT_YET_ACQUIRED    (1038)  /*!< Response header is not yet acquired */
#define ERR_OFS_OBJ_ACQUISITION_FAILED              (1039)  /*!< failure while trying to acquire http object */

#define ERR_OFS_PATH_DUPLICATE                      (1040)  /* Path specified already available */
#define ERR_OFS_DIR_ACCESS                          (1041)  /* No permission to write to directory */
#define ERR_OFS_NOT_A_DIR                           (1042)  /* Specified path is not a directory */
#define ERR_OFS_INVALID_PATH                        (1043)  /* Specified path is not valid */
#define ERR_OFS_DIR_ATTRIBUTES_UNVAILABLE           (1044)  /* Directory attributes are not available*/
#define ERR_OFS_WRITE_OPERATION_FAILED              (1045)  /* Write operation to file failed*/

#define ERR_OFS_SRG_NOT_ACQUIRED                    (1046)  /* dsmcc service gateway (SRG) not acquired */
#define ERR_OFS_CAROUSEL_NOT_AVAILABLE              (1047)  /* specified carousel not available */
#define ERR_OFS_DSMCC_COMPONENT_NOT_AVAILABLE       (1048)  /* dsmcc data not available */
#define ERR_OFS_REQUESTED_RANGE_NOT_SUPPORTED       (1049)  /* 416 - Requested Range Not Supported error from HTTP Server*/


/*! \brief  added use for  CQ972520  - OFS Extention(STBFS) */

/*File Manager related*/
#define ERR_OFS_END_OF_FILE                         (1050)  /* File offset is reached to EOF */
#define ERR_OFS_OBJECT_OPEN_ERROR                   (1051)  /* Corrupt file (used in FFS) */
#define ERR_OFS_ERR_FLASH_FAILED                    (1052)  /* Flash program failure/BFS_NO_MEMORY_AVAILABLE */
#define ERR_OFS_OBJECT_NOT_FOUND                    (1053)  /* File not found */
#define ERR_OFS_INVALID_PARAMETER                   (1054)  /* Parameters are wrong */
#define ERR_OFS_OBJECT_OPEN_INVALID_MODE            (1056)  /* File open request mode is wrong */
#define ERR_OFS_ERR_MAX_OPEN_FILES_REACHED          (1058)  /* Max allowed files are opened */
#define ERR_OFS_ACTION_NOT_REQ                      (1059)  /* Requested opration is not required(FFS case) */
#define ERR_OFS_OBJECT_IN_USE                       (1060)  /* Object is already open/is in use */
#define ERR_OFS_FEATURE_NOT_SUPPORTED               (1061)  /* Feature is not supported */

/*! \brief  added use for OFS Extentionfor SAM */
#define ERR_OFS_SAM_INIT_FAILED                     (1062)  /* SAM init fail */
#define ERR_OFS_SAM_QUOTA_EXCEEDED                  (1063)  /*  quota exceeded*/
#define ERR_OFS_SAM_OP_NOT_ALLOWED                  (1064)  /*  operation not allowed*/
#define ERR_OFS_SAM_INVALID_HANDLE                  (1065)  /*  invalid SAM handle*/
#define ERR_OFS_SAM_BOF                             (1066)  /* reached beginning of file*/
#define ERR_OFS_SAM_NO_MEMORY                       (1067)  /* no memory available*/
#define ERR_OFS_SAM_ALREADY_EXIST                   (1068)  /*  File or directory creation was requested, but it already exists */
#define ERR_OFS_SAM_INVALID                         (1069)  /* Attempted seek to negative file pointer or append to video file not on cluster boundary*/
#define ERR_OFS_SAM_NO_SPACE                        (1070)  /* Write failed. Presumably because of no space*/
#define ERR_OFS_SAM_ERROR_SHARE                     (1071)  /* Sharing error. File already open exclusively, or attempting to exclusively open a file that is already open*/
#define ERR_OFS_SAM_INVALID_DEVICE                  (1072)  /* Wrong drive or no valid disk present*/
#define ERR_OFS_SAM_BAD_DIR                         (1073)  /* Directory structure corrupt*/
#define ERR_OFS_SAM_HW_ERROR                        (1074)  /* Hardware error */
#define ERR_OFS_SAM_PARTITION_ERROR                 (1075)  /*  Partition table error */
#define ERR_OFS_SAM_DATA_LOST                       (1076)  /* Possible data lost*/
#define ERR_OFS_SAM_DISK_FORMATTED                  (1077)  /* The only way to mount the partition was to reformat it  */
#define ERR_OFS_SAM_INSUFFICIENT_POWER              (1078)  /* Disk I/O operations are prohibited in the current power state*/
#define ERR_OFS_SAM_UNSPECIFIED                     (1079)  /*SAM error*/
#define ERR_OFS_SAM_INVALID_CLIENT                  (1080)  /*SAM invalid client*/


/*! \brief  values passed in the PL_OFS_TRIGGER payload */
#define OFS_TRIGGER_FORCEDNAVIGATE                  (1)     /*!< OFS trigger forced navgate */
#define OFS_TRIGGER_NAVIGATE                        (3)     /*!< OFS triffer nagative */
#define OFS_TRIGGER_START_PAGE                      (4)     /*!< OFS trigger start page */

/* Allow clients to override the MAX OFS sessions as per clients requirement */
#ifndef MAX_NUM_CONCURRENT_OFS_SESSIONS
#define MAX_NUM_CONCURRENT_OFS_SESSIONS             (8)     /*!< Max number cuncurrent ofs sessions */
#endif

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT
#define MAX_NUM_COEXISTING_INTERFACES   (2)                /*!<Maximum number of interfaces that can co-exist(currently only wifi and ethernet)*/
#endif

#define OFS_CHUNK_ARRIVED                           (1)     /*!< OFS chunk arrived */
#define OFS_FINAL_CHUNK_ARRIVED                     (2)     /*!< OFS final chunk arrived */

/*
 * Extra fault codes for when opening connection.
 *
 * This set indicate what was happening at the time. (modem.errorArea)
 */
#define FAULT_NONE                                  0       /*!< Everything OK */
#define FAULT_CONFIG                                1       /*!< Failed trying to configure the interface */
#define FAULT_INTERFACE                             2       /*!< Failed attaching the interface to RTIP */
#define FAULT_SCRIPT                                3       /*!< Failed running the login script */
#define FAULT_PPP_SETTING                           4       /*!< Failed trying to set PPP options */
#define FAULT_PPP_OPEN                              5       /*!< Failed actually talking PPP to the host */
#define FAULT_DIALLING                              6       /*!< Failed getting the modem to dial */
#define FAULT_HTTP                                  7       /*!< Failed retrieving an HTTP page */
#define FAULT_CONNECTING                            8       /*!< Fault connecting */
#define FAULT_DISCONNECTING                         9       /*!< Fault disconnecting */
#define FAULT_LINK_DROPPED                          10      /*!< Fault link dropped */

/*
 * These indicate what failed. (modem.errorFault)
 */
#define NO_ERROR                                    0       /*!< Everything OK */
#define ERR_FAILED_IPCP                             1       /*!< PPP failed IP negotiation */
#define ERR_FAILED_LCP                              2       /*!< PPP failed LCP negotiation */
#define ERR_FAILED_INFO                             3       /*!< Failed to get interface info */
#define ERR_FAILED_ROUTE                            4       /*!< Failed to alter route table */
#define ERR_NOT_CONFIGURED                          5       /*!< Tried to open i/f before configuring it */
#define ERR_INTERNAL                                6       /*!< RTIP internal error (gulp) */
#define ERR_BAD_OPTION                              7       /*!< Tried to set a bad option */
#define ERR_UNKNOWN_IF                              8       /*!< Tried to open i/f other than RS232/PSTN */
#define ERR_BUSY_LINE                               9       /*!< Someone is already using the phone line */
#define ERR_NO_DIAL_TONE                            10      /*!< Modem plugged in but exchange not playing ball */
#define ERR_NO_CARRIER                              11      /*!< We dialled a number but there was no modem at the other end */
#define ERR_UNABLE_TO_CONNECT                       12      /*!< We found a modem but it wouldn't talk to us properly */
#define ERR_BUSY_MODEM                              13      /*!< The phone line is busy */
#define ERR_HARDWARE                                14      /*!< Resetting the modem fails to make it behave */
#define ERR_MISSING_HARDWARE                        15      /*!< The STB doesn't contain a modem! */
#define ERR_PPP_CONFIG                              16      /*!< Failure in setting the PPP options for LCP or CHAP or others*/
#define ERR_INVALID_ADDRESS                         17      /*!< If IP address used for PPP open is a broadcast IP */
#define ERR_ALREADY_CONNECTED                       18      /*!< Connection established already */
#define ERR_FAILED_CHAP                             19      /*!< Error failed chap */
#define ERR_FAILED_PAP                              20      /*!< Error failed pap */
#define ERR_ALREADY_DISCONNECTED                    21      /*!< Interface already closed */
#define ERR_DEVICE_CLOSE                            22      /*!< Some error in device close */


/* Max string size in PROXY_SERVER structure */
#define PROXY_SERVER_DOMAIN_STRING_MAXSIZE          (255)   /*!< including null-termination */

/* Max string sizes in RS232_IF_CFG structure */
#define PAP_USER_NAME_MAXSIZE                       (30)    /*!< including null-termination */
#define PAP_USER_PASSWORD_MAXSIZE                   (20)    /*!< including null-termination */

/* Max string size in EXT_PSTN_IF_CFG structure */
#define PSTN_MODEM_DIAL_STRING_MAXSIZE              (32)    /*!< including null-termination */


#define OFS_IF_AVAILABLE                            (0x0001)    /*!< If available */
#define OFS_IF_IN_USE                               (0x0002)    /*!< if in use */
#define OFS_IF_NOT_CONFIGURED                       (0x0004)    /*!< If not configuered */
#define OFS_IF_NOT_CONNECTED                        (0x0008)    /*!< If not connected */
#define MAX_ITEM_LENGTH                             (96)        /* !< Represents the max length of a directory
                                                                                                                    or object name with absolute path */

#define OFS_USBFS_MAX_FILENAME_SIZE                 256     /* !<  for ERTFS refer PCCONF.h when VFAT enabled*/
#define OFS_USBFS_MAX_ABSOLUTE_PATH_LENGTH          260     /*!<  for ERTFS refer PCCONF.h when VFAT enabled*/
#define OFS_USBFS_MAX_FILE_EXTN_LENGTH              10      /*!<  length of file extension*/

#define OFS_OBJECT_TYPE_FILE                        (0x01)  /* !< Represents a file */
#define OFS_OBJECT_TYPE_DIRECTORY                   (0x02)  /* !< Represents a directory */
#define OFS_OBJECT_TYPE_HIDDEN_FILE                 (0x04)  /* !< Represents an hidden file */

#define OFS_MAX_USBFS_DRIVES_SUPPORTED              (8)
#define OFS_NSA_MAX_ROOT_LOCATOR_URL_LENGTH         (32)    /* !< Maximum url length for root locator in an archive */

#define MAX_OBJ_NAME_LENGTH                         (1032)  /* should be equal to MAX_PATH_LEN */
#define MAX_SRG_TAG_LENGTH                          (20)    /* dsmcc:/carousel_id/  */

/* ! \brief Used for TMPFS mounting */
#define MAX_FS_MOUNT_PATH_LENGTH                    (256)         /* !< maximum length of the tmpfs mount path */
#define MAX_FS_MOUNT_OPTION_INFO_LENGTH             (32)          /* !< maximum length of the options info */

#define FS_MOUNT_OPTION_NONE                        (0x00000000U) /* !< Mount the partition without any specific options*/
#define FS_MOUNT_OPTION_MEM_SIZE                    (0x00000001U) /* !< Indicates size is specified for file system*/
#define FS_MOUNT_OPTION_MODE                        (0x00000002U) /* !< Indicates the permissions of mount path*/

#define FS_MOUNT_READ_ONLY                          (0x00000001U) /* !< request the partition to be mounter by read-only, regardless of whether the partition itself has read-write capability or read-only */
#define FS_MOUNT_READ_WRITE                         (0x00000002U) /* !< request the partition to be mounter by read-write. A read-write capable partition shall be mounted in read-write mode. A read-only partition shall be mounted in read-only mode */

/*! @} */


/**************
 *  typedefs  *
 **************/
/*! \ingroup apiofs_types
 * @{
 */

typedef ULONG       OBJ_TAG;            /*!< Object tag */
typedef ULONG       PAYLOAD_TAG;        /*!< Payload tag */


/*! \brief  Modem connection */
typedef enum
{
  MODEM_NOT_CONNECTED = 0,
  MODEM_IS_CONNECTED,       /* NB. MODEM_CONNECTED is an RTIP define */
  MODEM_ERROR
}MODEM_CONNECTION;

/*! \brief  Return path Config Status */
typedef enum
{
  RTNPATH_CONFIGURED = 0,
  RTNPATH_NOT_CONFIGURED
}RTNPATH_CONFIG_STATUS;

/*! \brief  Server config status */
typedef enum
{
  SERVER_CONFIGURED = 0,
  SERVER_NOT_CONFIGURED
}SERVER_CONFIG_STATUS;

/*! \brief   IP interface type */
typedef enum ip_if_type_enum
{
    IP_IF_RS232    = 0,         /* NB. Values give order of preference */
    IP_IF_CABLE    = 1,         /*     So (for example) we use CABLE   */
    IP_IF_EXT_PSTN = 2,         /*     in preference to PSTN modem     */
    IP_IF_INT_PSTN = 3,         /*     Supported range 0..31           */
    IP_IF_ETHERNET = 4,
    IP_IF_ETHERNET_OVER_USB_GSM = 5, /* CQ 862939 - Porting USBWare MNT changes to main */
    IP_IF_ETHERNET_OVER_USB_CDC = IP_IF_ETHERNET_OVER_USB_GSM,  /* CQ 1115232 - Added USB ACM device support */
    /* Caution!! - When adding new types, The ip_if_priority_map_table &
    ip_priority_if_map_table in IpIfaceInit() needs to be updated accordingly. */
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    
    IP_IF_WIFI = 6,
#endif    
    IP_IF_INVALID = 0xFF      /* Interface invalid/don't care. Addition of new values should be before This value*/
}IP_IF_TYPE;

/*! \brief  Cable access mode */
typedef enum cableaccessmodes
{
  CAM_FIXED_ACCESS       = 1,  /* NB. These may be handled as bitmaps */
  CAM_VARIABLE_ACCESS    = 2,
  CAM_CONTENTION_ACCESS  = 4
}CABLE_ACCESS_MODE;

/*! \brief  Cable standard */
typedef enum cable_standard_enum
{
  CS_NONE     = 0,  /* NB. These may be handled as bitmaps */
  CS_DVBRC    = 1,
  CS_DOCSIS   = 2,
  CS_EITHER   = 3
}CABLE_STANDARD;

/*! \brief  Cable fdc rate */
typedef enum cable_fdc_rate
{
  CFR_UNKNOWN = 0,
  CFR_1500    = 1,
  CFR_3000    = 2,
  CFR_6000    = 3
}CABLE_FDC_RATE;

/*! \brief  Status of the return path link with regards to the application. */
typedef enum
{
  APP_RETURN_PATH_ACTIVE    = 0,
  APP_RETURN_PATH_INACTIVE  = 1,
  APP_RETURN_PATH_ERROR     = 2
} APP_RETURN_PATH_STATUS;

/*! \brief  Enum to define all the communication interfaces */
typedef enum comm_link_if_type_enum
{
  COMM_LINK_IF_RS232    = 0,
  COMM_LINK_IF_CABLE,
  COMM_LINK_IF_EXT_PSTN,
  COMM_LINK_IF_INT_PSTN,
  COMM_LINK_IF_ETHERNET

/* Other communication interfaces like USB can be added when supported */
}COMM_LINK_IF_TYPE;

/*! \brief  State of the communication link */
typedef enum comm_link_state
{
  COMM_LINK_NOT_CONNECTED = 0,
  COMM_LINK_CONNECTED     = 1,
  COMM_LINK_ERROR
}COMM_LINK_STATE;

/*! \brief Network Device type to be used for return path */
typedef enum nw_dev_type
{
    ETHERNET_DEV = 0,
    WIFI_DEV     = 1,
    USB_DEV      = 2,
    MOCA_DEV     = 3,
    BRIDGE_DEV   = 4,
    MAX_NW_DEVICES,/* This value must be last element to find the size of this enum*/
    INVALID_DEV  = 0x7F
}NW_DEV_TYPE;

/* DEVICE_ANY is introduced to have meaningful name for the clients to have
it as a default value for projects with single active interface.For projects
with multiple interfaces, correct NW_DEV_TYPE will be passed by application */
#define DEVICE_ANY INVALID_DEV

/*! \brief  OFS Object Caching Priorities */
typedef enum _ofs_obj_caching_priority
{
    OFS_OBJ_CACHING_PRIORITY_NORMAL = 0x00,
    OFS_OBJ_CACHING_PRIORITY_HIGH   = 0x0F
}OFS_OBJ_CACHING_PRIORITY;

typedef enum {
    FS_IN_USE,              /* !< Denotes the drive is mounted */
    FS_NOT_IN_USE           /* !< Denotes the drive is not mounted */
}OFS_USBFS_STATE;

/*! \brief  specifies the action to be taken for a directory  */
typedef enum {
    CREATE_DIRECTORY,       /* !< Action to create directory */
    REMOVE_DIRECTORY,       /* !< Action to remove directory and the files, sub-directory inside it */
    RENAME_DIRECTORY,       /* !< Action to rename a directory */
    CHANGE_DIRECTORY_MODE   /*!< Change the directory mode */
}OFS_DIRECTORY_ACTION;

/*! \brief  describes the mode of operation of a particular file or directory in a filesystem.*/
typedef enum {
    READ_ONLY,              /* !< Read-Only file or directory */
    READ_WRITE              /* !< Read-Write file or directory */
} OFS_FILESYS_MODE;

/*! \brief  describes the various file seek modes*/
typedef enum {
        OFS_SEEK_SET,       /* !< Offset is set to the "offset" bytes set in the API */
        OFS_SEEK_CURRENT,   /* !< Offset is set to current location plus "offset" bytes */
        OFS_SEEK_END        /* !< Offset is set to size of the file plus "offset" bytes */
}OFS_SEEK_MODE;

/* CQ 982743 - HTTP prioritization required for Streaming and Background data */
/*! \brief  ofs object download priority */
typedef enum _ofs_obj_download_priority
{
    OFS_OBJ_DOWNLOAD_PRIORITY_LOW = 0,    /* For other low priority services */
    OFS_OBJ_DOWNLOAD_PRIORITY_MEDIUM = 1, /* medium download priority for services like PDL */
    OFS_OBJ_DOWNLOAD_PRIORITY_HIGH = 2    /* High download priority for services
                                             like streaming and browsing data */

}OFS_OBJ_DOWNLOAD_PRIORITY;



/*! @} */


/***************
*  Structures
***************/

/*! \ingroup apigfx_types
 * @{
 */

/*! \brief  FAT */
typedef struct fat
{
  const UBYTE *filename;
  const UBYTE *file_start;
  const ULONG file_length;
} FAT;

/*! \brief  Cable interface config */
typedef struct cable_if_cfg_struct
{
  CABLE_ACCESS_MODE access_mode;
  ULONG             ip_bandwidth;
  CABLE_STANDARD    cable_standard;
  ULONG             fdc_frequency; /* if non-zero */
  CABLE_FDC_RATE    symbol_rate;
}CABLE_IF_CFG;

/*! \brief  Point-to-point Protocol interface config */
typedef struct ppp_if_cfg
{
  UBYTE user_name[PAP_USER_NAME_MAXSIZE];         /* logon user name */
  UBYTE user_password[PAP_USER_PASSWORD_MAXSIZE]; /* logon password */
}PPP_IF_CFG;

/*! \brief  RS232 interface config */
typedef struct rs232_if_cfg
{
  USHORT     baudrate;          /* baud rate used on the serial link */
  PPP_IF_CFG ppp;
}RS232_IF_CFG;

/*! \brief  External PSTN(Public Switched Telephone Network) interface config */
typedef struct ext_pstn_if_cfg
{
  UBYTE remote_dial_num[PSTN_MODEM_DIAL_STRING_MAXSIZE];/* dialing number for the remote modem */
  UBYTE retries;                /* number of retries when modem fails to connect */
  UBYTE retry_delay;            /* delay between redial attempts (secs) */
  UBYTE inactivity_timeout;     /* modem link inactivity timeout (secs) */
  USHORT     baudrate;          /* baud rate used on the serial link */
  PPP_IF_CFG ppp;
}EXT_PSTN_IF_CFG;

/*! \brief  Internal PSTN(Public Switched Telephone Network) interface config */
typedef struct int_pstn_if_cfg_struct
{
  UBYTE remote_dial_num[PSTN_MODEM_DIAL_STRING_MAXSIZE];/* dialing number for the remote modem */
  UBYTE retries;                /* number of retries when modem fails to connect */
  UBYTE retry_delay;            /* delay between redial attempts (secs) */
  PPP_IF_CFG ppp;
}INT_PSTN_IF_CFG;

/*! \brief  IP network */
typedef struct ip_netwk_iface_struct
{
  IP_IF_TYPE ifType;
  union
  {
    CABLE_IF_CFG cable;
    EXT_PSTN_IF_CFG  x_pstn;
    INT_PSTN_IF_CFG  i_pstn;
    RS232_IF_CFG rs232;
    USB_GSM_CFG usbGSM; /* CQ 862939 - Porting USBWare MNT changes to main */
  }un_cfg;
}IP_NETWK_IFACE;

/*! \brief  Proxy server */
typedef struct
{
  UBYTE server_domain[PROXY_SERVER_DOMAIN_STRING_MAXSIZE];
  USHORT port;
  USHORT secure_port;
}PROXY_SERVER;

/*! \brief  request structure to get the object name list */
typedef struct object_request
{
  UBYTE *obj_path;      /* path in which to search the objects, if null gives the total no of objects */
  USHORT obj_index;     /* index from where to start the search */
}OBJECT_REQUEST;

/*! \brief  Response structure for returning object names */
typedef struct obj_name_list
{
  UBYTE obj_name[MAX_OBJ_NAME_LENGTH];
}OBJ_NAME_LIST;

/**************
 *  payload   *
 **************/
/*! \brief  Payload for OFS object acquired event */
typedef struct pl_ofs_object_acquired
{
  OBJ_TAG object_tag;
  ULONG object_size;
  UBYTE *obj_ptr;
}PL_OFS_OBJECT_ACQUIRED;

/* CQ 1000971 - HTTP error status response handling in core HTTP client */
/*! \brief  Payload for error response of OFS event EV_OFS_ERROR_RESPONSE_ACQUIRED*/
typedef struct pl_ofs_error_response_acquired
{
  OBJ_TAG object_tag;
  USHORT  status;
  ULONG   object_size;
  UBYTE   *obj_ptr;
}PL_OFS_ERROR_RESPONSE_ACQUIRED;

/**************
 *  payload   *
 **************/

/*! \brief  PL_OFS_OBJ_HEADER_ACQUIRED is a payload for the event OFS object header acquired, which will be posted only for HTTP objects */
typedef struct pl_ofs_obj_header_acquired
{
  OBJ_TAG object_tag;
  ULONG header_size;
  UBYTE *header_ptr;
}PL_OFS_OBJ_HEADER_ACQUIRED;

/*! \brief  Payload for OFS objectresponce received */
typedef struct pl_ofs_obj_response_received
{
  OBJ_TAG object_tag;
}PL_OFS_OBJ_RESPONSE_RECEIVED;

/*! \brief  Payload for OFS request ack no reply */
typedef struct pl_ofs_request_ack_no_reply
{
  OBJ_TAG object_tag;
}PL_OFS_REQUEST_ACK_NO_REPLY;

/*! \brief  Payload for OFS object not acquired */
typedef struct pl_ofs_object_not_acquired
{
  OBJ_TAG object_tag;
  STATUS status;
  UBYTE *additional_info;   /* content of additional_info is subjected to status value
                                                    eg. if status is set to represent object moved,
                                                    then additional_info will point to the new URL of the moved object
                                                 */
}PL_OFS_OBJECT_NOT_ACQUIRED;

/*! \brief  Payload for OFS when object is closed successfully */
typedef struct pl_ofs_object_close_success
{
  OBJ_TAG object_tag;

}PL_OFS_OBJECT_CLOSE_SUCCESS;


/*! \brief  Payload for OFS chunk acquired */
typedef struct pl_ofs_chunk_acquired
{
    OBJ_TAG object_tag;
    UBYTE *chunk_start_address;
    ULONG chunk_size;
    ULONG flag;             /* Currently used to identify last chunk or not */
}PL_OFS_CHUNK_ACQUIRED;

typedef struct pl_ofs_download_suspended
{
	OBJ_TAG object_tag; /* object handle for which response received*/
	STATUS status; /*Async Status of the Function  APIOFSSuspendDownload()*/
	ULONG object_size; /*size of data read from server till now.*/
	UBYTE *obj_ptr; /*pointer to the buffer */
	UBYTE reason; /*reserved for future use*/
}PL_OFS_DOWNLOAD_SUSPEND;

/*! \brief  Payload for OFS comm link status */
typedef struct pl_ofs_comm_link_status
{
  MODEM_CONNECTION conx_state;
}PL_OFS_COMM_LINK_STATUS;

/*! \brief  Payload for IOFS communication link status */
typedef struct pl_iofs_comm_link_status
{
  MODEM_CONNECTION conx_state;
  UBYTE fault;
  UBYTE error_code;
  USHORT reserved;
}PL_IOFS_COMM_LINK_STATUS;

/*! \brief  Payload for OFS return path config status */
typedef struct  pl_ofs_rtnpath_config_status
{
  RTNPATH_CONFIG_STATUS rtnpath_status;
}PL_OFS_RTNPATH_CONFIG_STATUS;

/*! \brief  payload for OFS server config status */
typedef struct pl_ofs_server_config_status
{
  SERVER_CONFIG_STATUS server_status;
} PL_OFS_SERVER_CONFIG_STATUS;

/*! \brief  Payload for OFS ATVEF trigger */
typedef struct pl_ofs_atvef_trigger
{
    TAG tag;
    UBYTE payload_len;
}PL_OFS_ATVEF_TRIGGER;

/*! \brief  Payload for OFS start URL trigger */
typedef struct pl_ofs_start_url_trigger
{
  SERVICE_REF service_ref;
  TAG tag;
  UBYTE payload_len;
}PL_OFS_START_URL_TRIGGER;

/*! \brief  Payload for OFS SRG tag consisting of schema type & carousel id */
typedef struct pl_ofs_srg_acquired
{
    UBYTE ofs_url[MAX_SRG_TAG_LENGTH]; /* dsmcc:/carousel_id/  */
    UBYTE component_tag;
}PL_OFS_SRG_ACQUIRED;

/*! \brief  payload for OFS monitored object updated event */
typedef struct pl_ofs_monitored_object_updated
{
    TAG tag;
}PL_OFS_MONITORED_OBJECT_UPDATED;
/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apiofs_types
 * @{
 */

/*! \brief  Object source */
typedef enum
{
    FILE_SOURCE = 0,
    HTTP_SOURCE,
    DSMCC_SOURCE,
    USBFS_SOURCE
}OBJECT_SOURCE;
/*! @} */

/***************
*  Structures
***************/

/*! \ingroup apiofs_types
 * @{
 */

/*! \brief  HTTP_OBJECT_INFORMATION */
typedef struct http_object_information
{
    const MEMORY_TAG *mime_type;
    ULONG  mime_type_len;
}HTTP_OBJECT_INFORMATION;

/*! \brief  OFS_OBJECT_INFORMATION */
typedef struct ofs_object_information
{
    OBJECT_SOURCE src;
    union
    {
        HTTP_OBJECT_INFORMATION http_info;
    }information;
}OFS_OBJECT_INFORMATION;
/*! @} */

/**************
 *  Structs   *
 **************/

/**************
 *  typedefs  *
 **************/

/*! \ingroup apiofs_types
 * @{
 */

/*! \brief  OFS_OBJ_PROPERTY_TYPE */
typedef enum _ofs_obj_property_type
{
    OFS_HTTP_HEADER_ENTRY = 0,
    OFS_HTTP_HEADER_FULL,
    OFS_HTTP_RESPONSE_HEADER_REQUIRED,
    OFS_OBJECT_TIMEOUT,
    OFS_OBJECT_EXTRA_INFO,
    OFS_OBJECT_CACHING_PRIORITY,
    OFS_SOURCE_OBJECT_TAG,                  /* Reference tag for Source Archive - Set Property */
    OFS_OBJECT_IS_ARCHIVE,                  /* To identify the ofs object is of archive type or not - Get Property */
    OFS_HTTP_RESPONSE_INFO,                 /* Used to get last chunk of data during an error */
    OFS_HTTP_HEADER_ENTRY_EX,               /* OFS_HTTP_HEADER_ENTRY is used for both entity name and value
                                               whereas OFS_HTTP_HEADER_ENTRY_EX is used for entity as a whole */
    OFS_HTTP_AUTO_REDIRECTION_SUPPORT,      /* CQ784007-Enhancement for HTTP redirection support. */

    OFS_HTTP_RESPONSE_CODE,                 /* CQ 962911 : Used to get the HTTP status code from the
                                               response header */
    OFS_CLOSE_NOTIFICATION_REQUIRED,        /* CQ 975685 : Box reboots while stop key is pressed during fast forward. */
    OFS_HTTP_HEAD_REQUEST,                   /* CQ 954931 , to specify http request to be sent should be HEAD request */
    OFS_OBJECT_DOWNLOAD_PRIORITY,           /* CQ 982743 - HTTP prioritization required for Streaming and Background data*/
                                           /* For setting/getting the download priority of the object */
    OFS_HTTP_ERROR_RESPONSE_REQUIRED,         /* CQ 1000971 - HTTP error status response handling in core HTTP client */
    OFS_SOCKET_PARAMS,                      /* CQ1146554 - Property to set http socket parameter */
    OFS_OBJECT_ALIGNED_MEMORY_REQUIRED      /* CQ 01715017 - Modifying OFS to handle client specific alignment */
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    
    , OFS_SOCKET_BINDING_PREFERENCE         /*To hold the network interface binding preference in case of co-existing interface support*/
#endif
}OFS_OBJ_PROPERTY_TYPE;
/*! @} */


/***************
*  Structures
***************/

/* CQ 982743 - HTTP prioritization required for Streaming and Background data */
/*! \brief  OFS_OBJ_DOWNLOAD_PRIORITY_PROPERTY */
typedef struct _ofs_obj_download_priority_property
{
    OFS_OBJ_DOWNLOAD_PRIORITY  download_priority;
}OFS_OBJ_DOWNLOAD_PRIORITY_PROPERTY;


/*! \ingroup apiofs_types
 * @{
 */

/*! \brief  OFS_HTTP_HEADER_ENTRY_PROPERTY */
typedef struct _ofs_http_header_entry_property
{
    UBYTE *entry;
    ULONG entry_length;
    UBYTE *value;
    ULONG *value_length;
}OFS_HTTP_HEADER_ENTRY_PROPERTY;


/*! \brief  OFS_HTTP_HEADER_FULL_PROPERTY */
typedef struct _ofs_http_header_full_property
{
    UBYTE *header_full;
    ULONG *full_header_length;
}OFS_HTTP_HEADER_FULL_PROPERTY;

/*! \brief  OFS_OBJ_TIMEOUT_PROPERTY */
typedef struct _ofs_obj_timeout_property
{
    ULONG timeout;      /* in milliseconds */
}OFS_OBJ_TIMEOUT_PROPERTY;

/*! \brief  OFS_OBJ_EXTRA_INFO_PROPERTY */
typedef struct _ofs_obj_extra_info_property
{
    BOOLEAN client_provides_memory;
    USHORT obj_acq_priority;
}OFS_OBJ_EXTRA_INFO_PROPERTY;

/*! \brief  OFS_OBJ_CACHING_PRIORITY_PROPERTY */
typedef struct _ofs_obj_caching_priority_property
{
    OFS_OBJ_CACHING_PRIORITY  caching_priority;
}OFS_OBJ_CACHING_PRIORITY_PROPERTY;

/* CQ784007-Enhancement for HTTP redirection support. */
typedef struct ofs_http_redirection_property
{
	UBYTE  num_redirects;               /* number of retries the CORE can try to get file/object  with redirected URL
                                           Maximum number of redirection can be 5 */
}OFS_HTTP_REDIRECTION_PROPERTY;

#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    
typedef struct ofs_http_interface_preferrence
{
   NW_DEV_TYPE nw_pref[MAX_NUM_COEXISTING_INTERFACES];
}OFS_HTTP_INTERFACE_PREFERENCE;
#endif

/*! \brief  OFS_ARCHIVE_TYPE */
/* Currently, only archive type of NSA is supported. Archive type can be retrieved thro' APIOfsGetObjectProperty() */
typedef enum _ofs_archive_type
{
   OFS_ARCHIVE_TYPE_INVALID,
   OFS_ARCHIVE_TYPE_NOT_SUPPORTED,
   OFS_ARCHIVE_TYPE_NDS_SIMPLE_ARCHIVE
}OFS_ARCHIVE_TYPE;

/*! \brief  OFS_ARCHIVE_PROPERTY */
/*
 * OFS_ARCHIVE_PROPERTY validates the given OFS file is type of archive or not.
 * is_archive returns TRUE if OFS file is of archive type.
 * ofs_archive_type returns the type of archive supported in Core.
 */
typedef struct _ofs_archive_property
{
  BOOLEAN is_archive; /* TRUE - If Object is of type Archive. Otherwise, FALSE */
  OFS_ARCHIVE_TYPE ofs_archive_type; /* Supports NSA now. Other types of archive will be added in future */
}OFS_ARCHIVE_PROPERTY;

/*! \brief  OFS_HTTP_RESPONSE_CODE_INFO */
/*  Used to retreive the HTTP response code from the response header */
typedef struct _ofs_http_response_code_info
{
    ULONG response_code;
}OFS_HTTP_RESPONSE_CODE_INFO;

/*! \brief  OFS_SOCKET_PARAMS_PROPERTY */
/* CQ1146554 - Property to set http socket parameter */
typedef struct _ofs_socket_params_property
{
    BOOLEAN is_streaming_data;
    void *value;      /* For future use */
} OFS_SOCKET_PARAMS_PROPERTY;

typedef struct _ofs_object_memory_alignment
{
    ULONG	memory_alignement;
} OFS_OBJECT_MEMORY_ALIGNMENT;

/*! \brief  OFS_OBJ_PROPERTY */
typedef struct _ofs_obj_property
{
    OFS_OBJ_PROPERTY_TYPE type;

    union
    {
        OFS_HTTP_HEADER_ENTRY_PROPERTY  one_header_entry;
        OFS_HTTP_HEADER_FULL_PROPERTY   full_http_header;
        OFS_OBJ_TIMEOUT_PROPERTY        obj_timeout;
        OFS_OBJ_EXTRA_INFO_PROPERTY     obj_extra_info;
        OFS_OBJ_CACHING_PRIORITY_PROPERTY   caching_priority;
        OBJ_TAG source_obj_tag; /* Reference tag for Source Archive */
        OFS_ARCHIVE_PROPERTY ofs_archive_obj_prop; /* Type of Archive - OUT parameter */
        OFS_HTTP_REDIRECTION_PROPERTY ofs_http_redirection_prop;    /* CQ784007-Enhancement for HTTP redirection support. */
        OFS_HTTP_RESPONSE_CODE_INFO response_code; /* CQ 962911 : Used to retreive the HTTP response code from the response header */
        OFS_OBJ_DOWNLOAD_PRIORITY_PROPERTY obj_download_priority;  /* CQ 982743 - HTTP prioritization required for Streaming and Background data*/
                                                                   /* Object download priority */
        OFS_SOCKET_PARAMS_PROPERTY ofs_http_socket_params;  /*CQ1146554 - Socket parameters used for the session*/

        OFS_OBJECT_MEMORY_ALIGNMENT	ofs_object_memory_alignment_params;
#ifdef ENABLE_MULTI_IF_COEXISTENCE_SUPPORT    
        OFS_HTTP_INTERFACE_PREFERENCE ofs_http_interface_preference;  /*the interface to which the http socket will be bound to depoending on client requirement in case of multi IF.*/
#endif

    }property;
}OFS_OBJ_PROPERTY;
/*! @} */

/**************
 *  typedefs  *
 **************/

/*! \ingroup apiofs_types
 * @{
 */

/*! \brief  OFS_CLIENT_PROPERTY_TYPE */
typedef enum _ofs_client_property_type
{
    OFS_CLIENT_PROPERTY_TYPE_SGW = 0
}OFS_CLIENT_PROPERTY_TYPE;
/*! @} */


/***************
*  Structures
***************/

/*! \ingroup apiofs_types
 * @{
 */

/*! \brief  OFS_CLIENT_SGW_PROPERTY */
typedef struct _ofs_client_sgw_property
{
    BOOLEAN do_sgw_processing;
}OFS_CLIENT_SGW_PROPERTY;

/*! \brief  OFS_CLIENT_PROPERTY */
typedef struct _ofs_client_property
{
    OFS_CLIENT_PROPERTY_TYPE type;

    union
    {
        OFS_CLIENT_SGW_PROPERTY sgw;
    }property;
}OFS_CLIENT_PROPERTY;
/*! @} */


/**************
 *  typedefs  *
 **************/

/*! \ingroup apiofs_types
 * @{
 */

/*! \brief  OFS_HTTP_VALIDATION_TYPE*/
typedef enum ofs_http_validation_type
{
    OFS_HTTP_VALIDATION_NONE = 0,
    OFS_HTTP_VALIDATION_LAST_MODIFIED_TIME, /* If-Modified-Since : time_stamp */
    OFS_HTTP_VALIDATION_ENTITY_TAG /* ETag: entity_attribute */
}OFS_HTTP_VALIDATION_TYPE;

/*! \brief  OFS_STORAGE_TYPE*/
typedef enum _OFS_STORAGE_TYPE
{
    OFS_STORAGE_TYPE_TMP_FS = 0x21,    /* Used for tmpfs */
    OFS_STORAGE_TYPE_VFAT_FS = 0x0D    /* Used for vfat */

}OFS_STORAGE_TYPE;

/*! \brief  OFSFNCLBK */
typedef void (*OFSFNCLBK)(ULONG event,
                          void *payload,
                          UBYTE payload_size);
/*! @} */



/***************
*  Structures
***************/

/*! \ingroup apiofs_types
 * @{
 */

/*! \brief  OFS_ENTITY_TAG_VALIDATION_PARAMS */
typedef struct ofs_entity_tag_validation_params
{
    UBYTE *entity_tag_to_validate; /* Entity Tag in a string */
    MEMORY_TAG responded_entity_tag;  /* __INOUT__ Tag to copy the E-Tag: */
}OFS_ENTITY_TAG_VALIDATION_PARAMS;

/*! \brief  OFS_HTTP_VALIDATION_MODEL */
typedef struct ofs_http_validation_model
{
    OFS_HTTP_VALIDATION_TYPE type; /* Type of Validation of the object*/

    union
    {
        ULONG download_time; /* Start_download_time in GMT -  OFS_HTTP_VALIDATION_LAST_MODIFIED_TIME*/
        OFS_ENTITY_TAG_VALIDATION_PARAMS params;  /* Entity tag params -  OFS_HTTP_VALIDATION_ENTITY_TAG */
    }validation_params;
}OFS_HTTP_VALIDATION_MODEL;

/*! \brief  OFS_VALIDATION_MODEL */
typedef union ofs_validation_model
{
    OFS_HTTP_VALIDATION_MODEL http_model;
}OFS_VALIDATION_MODEL;


/*! \brief  PL_OFS_HTTP_VALIDATION_RESPONSE */ /* Response payload as a part of  */
typedef struct pl_ofs_http_validation_response
{
  BOOLEAN is_object_modified; /* If-Modified-Since : time_stamp */
  ULONG last_modified_time; /* Last modified time at the server */
  MEMORY_TAG responded_entity_tag; /* Responded ETag */
  ULONG error_code; /* Error code w.r.to OFS */
  OBJ_TAG object_tag;
}PL_OFS_HTTP_VALIDATION_RESPONSE;

/*! \brief  PL_OFS_OBJECT_VALIDATION_RESPONSE */
typedef union pl_ofs_object_validation_response
{
    PL_OFS_HTTP_VALIDATION_RESPONSE    http_validation_resp;
}PL_OFS_OBJECT_VALIDATION_RESPONSE;


/*! \brief  specifies the parameters required to create a directory */
typedef struct tagOfsCreateDir
{
    UBYTE *pdir_create_path;        /* !< Name of the dir with absolute path to be created */
}OFS_CREATE_DIR;

/*! \brief  specifies the parameters required to delete a directory */
typedef struct tagOfsRemoveDir
{
    UBYTE *pdir_delete_path;    /* !< Name of the dir with absolute path to be removed */
} OFS_REMOVE_DIR;

/*! \brief  specifies the parameters required to rename a directory */
typedef struct tagOfsRenameDir
{
    UBYTE *pdir_src_path;       /*!<  Name of the source dir with absolute path */
    UBYTE *pdir_dest_path;  /*!<  Name of the destination dir with absolute path*/
} OFS_RENAME_DIR;

/*! \brief  describes the parameters required to change the mode of operation of a directory*/
typedef struct tagOfsChangeModeDir
{
    UBYTE *pdirpath;        /* !< Absolute Directory path */
    OFS_FILESYS_MODE  dir_mode_action;  /* !< Action to be taken on dir path */
} OFS_CHANGE_MODE_DIR;

/*! \brief  specifies the parameters corresponding to an action that will be performed for a given directory path. */
typedef union tagOfsDirectoryParams
{
    OFS_CREATE_DIR create_dir;      /* !< Directory creation params */
    OFS_REMOVE_DIR remove_dir;   /* !< Directory deletion params */
    OFS_RENAME_DIR rename_dir;   /* !< Directory renaming params */
    OFS_CHANGE_MODE_DIR chmod_dir;   /* !< Change Dir mode params */
} OFS_DIRECTORY_PARAMS;

/*! \brief  describes the parameters of properties of a drive. */
typedef struct tagOfsDriveAttributes
{
    MW_ULONG64 drive_capacity;
    MW_ULONG64 drive_free_size;
} OFS_DRIVE_ATTRIBUTES;

/*! \brief  describes the parameters of properties of the given directory path.*/
typedef struct tagOfsDirAttributes
{
    OFS_DRIVE_ATTRIBUTES drive_attr; /* !< drive total & free capacity */
    MW_ULONG64 size_of_directory;  /* !< Size occupied by the directory in bytes */
    ULONG nr_of_subdirs;        /* !< No. of sub-dir in the given path */
    ULONG total_nr_of_files;    /* !< Total No. of files including hidden files in the given path */
    ULONG nr_of_hidden_files;   /* !< No. of hidden files in the given path */
    NDS_TIME last_modified;     /* !< time when the object was last modified */
} OFS_DIR_ATTRIBUTES;

/*! \brief  describes the parameters of properties of a given object.*/
typedef struct tagOfsObjectAttributes
{
    MW_ULONG64 object_size;   /* !< Size of the object in bytes */
    ULONG objformat;    /* !< Represents format of the object */
    OFS_FILESYS_MODE mode;  /*!<  Mode of the item, RO or RW */
    NDS_TIME last_modified; /* !< time when the object was last modified */
} OFS_OBJECT_ATTRIBUTES;

/*! \brief  will be used at the time of listing the files / sub-directories in a directory path*/
typedef struct tagOfsItemInfo
{
    ULONG item_format;                  /* !< Specifies whether file, directory or hidden file */
    UBYTE item_name[OFS_USBFS_MAX_FILENAME_SIZE];   /* !< Name of the file or directory */
    union tagOfsItem{
        OFS_OBJECT_ATTRIBUTES obj_info; /* !< Object (file) info */
        OFS_DIR_ATTRIBUTES dir_info;    /*!<  Directory info */
    }OFS_ITEM;
}OFS_ITEM_INFO;


/*! \brief  payload for OFS write operation ,to be sent to the client */
typedef struct pl_ofs_write_obj
{
  OBJ_TAG object_tag;
  ULONG bytes_written;
  STATUS status;
} PL_OFS_WRITE_OBJ;

typedef struct tagOfsUsbDrives
{
    LONG device_no;       /* !< Device number of the mounted drive */
    BYTE drive;           /* !< Drive info – E drive is represented as 101(ASCII equivalent of ‘e’) */
    OFS_USBFS_STATE state;
    ULONG reserved;      /*!< for future use*/
}OFS_USB_DRIVES;

/*! \brief  __IN__ Request Information which will be given by App thro' APIOfsGetArchiveInformation() */
typedef struct ofs_archive_info_request
{
    OBJ_TAG object_tag;    /* !< Object Tag downloaded using APIOfsObjectOpen() */
    ULONG start_index;     /* !< Index to begin from */
    ULONG num_of_files;    /* !< Number of entries requested from App */
    ULONG reserved;        /* !< Reserved for future use */
} OFS_ARCHIVE_INFO_REQUEST;

/*! \brief  __OUT__ Information about each file in the NDS Simple Archive. OUT */
typedef struct nsa_file_information
{
   ULONG index;                /* !< Index of the file in the Archive */
   ULONG flags;                /* !< Reserved for future use */
   ULONG reserved;             /* !< Reserved for future use */
   USHORT content_url_length;  /* !< IN & OUT Parameter. Length of content url.
                                     If URL length is set to zero OR *URL is NULL,
                                     Core will not fill *content_url but updates the length of
                                     content url instead. */
   UBYTE *content_url;         /* !< URL of the content.
                                     Provides the absolute path of content in the archive
                                     with respect to Root locator.
                                     IN & OUT parameter */
} NSA_FILE_INFORMATION;

/*! \brief  __OUT__ Information about overall NDS Simple Archive file (Master + Individual Files in Archive) */
typedef struct ofs_archive_information
{
    UBYTE nsa_archive_version;            /* !< Version of NSA Archive */
    UBYTE flags;                          /* !< Reserved for future use */
    USHORT reserved;                      /* !< Reserved for future use */
    USHORT metadata_identifier;           /* !< Metadata identifier - used only in XTV */
    ULONG total_num_of_files;             /* !< Total num of files in the Archive */
    UBYTE root_locator_url[OFS_NSA_MAX_ROOT_LOCATOR_URL_LENGTH];
                                          /* !< Root locator url with the
                                                syntax of "archive://FCEA0/" -
                                                if archive tag 0xFCEA0 is found */
    NSA_FILE_INFORMATION *nsa_file_info;  /* !< IN & OUT Parameter. nsa_file_info[num_of_files_requested]. */
}OFS_ARCHIVE_INFORMATION;

/*! \brief Information about the priority defined for each network device type */
typedef struct _NW_DEV_PRIORITY_LIST
{
    NW_DEV_TYPE nw_device_type; /* !< network device type */
    UBYTE priority;             /* !< priority of the network device type */
}NW_DEV_PRIORITY_LIST;

/*! \brief Information about the device */
typedef struct _DEVICE_NAME_INFO
{
    UBYTE *device_name;     /* !< Device Name */
    UBYTE dev_name_len;     /* !< length of the device name */
}DEVICE_NAME_INFO;

/*! \brief Information about the storage partitions */
typedef struct _STORAGE_PARTITIONS_INFO
{
    DEVICE_NAME_INFO  dev_name_info;    /* !< The full path and device name that represent storage device */
    OFS_STORAGE_TYPE  fs_type;          /* !< One of the OSW_STORAGE_TYPE_* constants */
    ULONG    sector_count;              /* !< The number of sectors on this device available to the system */
    ULONG    start_sector;              /* !< The start of sector */
    ULONG    features;                  /* !< Zero or more of the OSW_STORAGE_DEVICE_FEATURE_* constants */
}STORAGE_PARTITIONS_INFO;

/*! \brief Information about the mount options */
typedef struct _FS_MOUNT_OPTIONS_INFO
{
    char  size[MAX_FS_MOUNT_OPTION_INFO_LENGTH];       /* !< ex: size=3m means 3 MegaBytes for tmpfs */
    char  mode[MAX_FS_MOUNT_OPTION_INFO_LENGTH];       /* !< Mode of the mount partition */
    ULONG  options;                                    /* !< Flags to set based on Options */
}FS_MOUNT_OPTIONS_INFO;

/*! @} */

/************************************************************************
* API OFS FUNCTION PROTOTYPES
************************************************************************/
/*! \ingroup apiofs_functions
 * @{
 */

/******************************************************************************
 * Function: FMInit
 ******************************************************************************/
 /*!
 *
 * \brief      .        flash file initialisation function
 *
 * \param[in]  .        Flash_Files     A referance to the flash files
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS FMInit(const FAT *flash_files);

/************************** OfsAPI.c ****************************/

/* ULive01480904 */
/******************************************************************************
 * Function: APIDeviceManageOpenRG
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to activate or deactivate openRG (Open Residential Gateway).
 *                       If the operation completes successfully then either
 *                       an EV_OFS_OBJECT_ACQUIRED or EV_OFS_OBJECT_NOT_ACQUIRED
 *                       event will be posted on the application event queue.
 *
 * \param[in]  .     enable_open_rg - If TRUE enable the OpenRG, else disable OpenRG
 *
 *
 * \return     .       STATUS - OK if successful
 *
 ******************************************************************************/
STATUS APIDeviceManageOpenRG (BOOLEAN enable_open_rg);

/******************************************************************************
 * Function: APIOfsObjectOpen
 ******************************************************************************/
 /*!
 *
 * \brief      .        Open an object for use. Ptr to object will be posted
 *                      back. If the operation completes successfully then either
 *                      an EV_OFS_OBJECT_ACQUIRED or EV_OFS_OBJECT_NOT_ACQUIRED
 *                      event will be posted on the application event queue.
 *
 * \param[in]  .        object_name     The name of the object and its path
 *
 * \param[in]  .        open_mode       "r" open existing
 *                                      "w" to create new
 *
 * \param[in]  .        size            The size of the object
 *                                      (valid only if "w" open mode)
 *
 *
 * \param[out] .        object_tag      (output) where to return the reference to
 *                                      the object
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsObjectOpen (const UBYTE *object_name, UBYTE *open_mode, ULONG size, OBJ_TAG *object_tag);

/******************************************************************************
 * Function: APIOfsObjectOpenSync
 ******************************************************************************/
 /*!
 *
 * \brief      .        Open an object for use. Ptr to object will be returned
 *                      back if the operation completes successfully.
 *
 * \param[in]  .        object_name     The name of the object and its path
 *
 * \param[in]  .        open_mode       "r" open existing
 *
 *
 * \param[out]  .       size            The size of the object
 *
 *
 * \param[out] .        object_tag      (output) where to return the reference to
 *                                      the object
 *
 * \param[out] .        file_base       pointer to the file data
 *
 * \return     .        STATUS          OK if successful
 *	                    ERR_OFS_NO_INTERNAL_RESOURCE if cannot obtain a free object tag or enough free memory.
 *	                    ERR_OFS_UNSPECIFIED if the length of the URL exceeds the maximum supported length.
 *	                    ERR_OFS_OBJ_IN_USE if  object is presently unavailable.
 *	                    ERR_OFS_OBJ_NOT_FOUND if object is not found
 *	                    ERR_OFS_INVALID_REQ invalid request made
 *	                    ERR_OFS_NO_INTERNAL_RESOURCE ran out of internal resource - eg. Insufficient memory space.
 *	                    ERR_OFS_INVALID_SCHEME for non file schemes.
 *	                    ILLEGAL_PARAMETER for illegal parameters.
 *
 ******************************************************************************/
STATUS APIOfsObjectOpenSync (const UBYTE *object_name, UBYTE *open_mode, UBYTE **file_base, ULONG *size, OBJ_TAG *object_tag);

/******************************************************************************
 * Function: APIOfsObjectPreload
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to preload an object into cache
 *
 * \param[in]  .        object_name         The name of the object
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsObjectPreload (const UBYTE *object_name);

/******************************************************************************
 * Function: APIOfsObjectClose
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to release an object
 *
 * \param[in]  .        object_tag      A reference to the object
 *
 * \return     .        STATUS          OK if successful
 *
s******************************************************************************/
STATUS APIOfsObjectClose (OBJ_TAG object_tag);

/******************************************************************************
 * Function: APIOfsObjectRemove
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to remove an object resident in file system
 *
 * \param[in]  .        object_name         The name of the object
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsObjectRemove (const UBYTE *object_name);

/******************************************************************************
 * Function: APIOfsConfigReturnPath
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to set the return path configuration
 *
 * \param[in]  .        netwk_if_config
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsConfigReturnPath (IP_NETWK_IFACE *netwk_if_config);

/******************************************************************************
 * Function: APIOfsConfigProxyServer
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to set the proxy server configuration
 *
 * \param[in]  .        proxy_config
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsConfigProxyServer (PROXY_SERVER *proxy_config);

/******************************************************************************
 * Function: APIOfsGetInterfaceAvailability
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to check the presence of a particular interface,
 *                      Availability is always TRUE for all the return path interfaces
 *                      except ETHERNET.As of now the physical availability for an
 *                      interface type is compile time (static) and the values will not change through out the program execution.
 *
 * \param[in]  .        if_type
 *
 * \param[out] .        available
 *
 * \param[out] .        accessible
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsGetInterfaceAvailability(
                IP_IF_TYPE    if_type,
                BOOLEAN     *available,
                ULONG        *accessible);

/******************************************************************************
 * Function: APIOfsEstablishConnection
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to make an alternative network connection
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsEstablishConnection (void);

/* ULive00898856 - return path configuration changes required in http wrapper */
/****************************************************************************
* Function : APIOfsRegisterClient
 ******************************************************************************/
 /*!
 *
 *  \brief        .       This API allows a client to register itself with the OFS and Http.
 *
 *  \param[in] .       OFSFNCLBK OFSSendClientEvent
 *
 *  \return      .       STATUS         OK if successful
 *
 ******************************************************************************/
STATUS APIOfsRegisterClient (OFSFNCLBK OFSSendClientEvent);

/****************************************************************************
* Function : APIOfsRegisterNetworkStatus
 ******************************************************************************/
 /*!
 *
 *  \brief        .       This API allows a client to register with the OFS for network connectivity status change.
 *
 *  \param[in] .       IP_IF_TYPE ifType
 *
 *  \param[in] .       OFSFNCLBK OFSSendClientEvent
 *
 *  \return      .       STATUS         OK if successful
 *
 ******************************************************************************/

STATUS APIOfsRegisterNetworkStatus (IP_IF_TYPE ifType, OFSFNCLBK OFSSendClientEvent);

/******************************************************************************
 * Function: APIOfsEstablishConnectionEx
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to make an alternative network connection
 *
 * \param[in]  .        ifType
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsEstablishConnectionEx (IP_IF_TYPE ifType);

/******************************************************************************
 * Function: APIOfsCloseConnection
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to close an alternative network connection
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsCloseConnection (void);

/******************************************************************************
 * Function: APIOfsReadAtvefTriggerPayload
 ******************************************************************************/
 /*!
 *
 * \brief      .        API Read Atvef Trigger's payload
 *
 * \param[in]  .        TAG tag
 *
 * \param[in]  .        UBYTE *ptr
 *
 * \param[in]  .        ptr_len
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsReadAtvefTriggerPayload(TAG tag, UBYTE *ptr, UBYTE ptr_len);

/******************************************************************************
 * Function: APIOfsReadStartUrlTriggerPayload
 ******************************************************************************/
 /*!
 *
 * \brief      .        API get start URL for interactive content.
 *
 * \param[in]  .        tag
 *
 * \param[in]  .        ptr
 *
 * \param[in]  .        ptr_len
 *
 * \return     .        STATUS          OK if successful
 *
 *****************************************************************************/
STATUS APIOfsReadStartUrlTriggerPayload(TAG tag, UBYTE *ptr, UBYTE ptr_len);

/******************************************************************************
 * Function: APIOfsConfigUserAgent
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to notify (ie. the Browser)the name of the User Agent
 *
 * \param[in]  .        user_agent  pointer to null-terminated string
 *                                  name of Browser
 *
 * \return     .        STATUS      if OK, final STATUS will be posted as payload
 *                                  to EV_OFS_USER_AGENT_CONFIG
 *
 ******************************************************************************/
STATUS APIOfsConfigUserAgent(const UBYTE *user_agent);

/******************************************************************************
 * Function: APIOfsGetHttpExtendedError
 ******************************************************************************/
 /*!
 *
 * \brief      .        Retrieves the error codes
 *
 * \param[in]  .        *area - where to put what we were doing when the fault occurred
 *
 * \param[in]  .        *fault - where to put what went wrong
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsGetHttpExtendedError(UBYTE *area, UBYTE *fault);

/******************************************************************************
 * Function: APIOfsPostData
 ******************************************************************************/
 /*!
 *
 * \brief      .        Post data to an object (currently supported only for HTTP
 *                      objects).  If the operation completes successfully then
 *                      either an EV_OFS_OBJECT_ACQUIRED or EV_OFS_OBJECT_NOT_ACQUIRED
 *                      event will be posted on the application event queue.
 *
 * \param[in]  .        object_name     The name of the object and its path
 *
 * \param[in]  .        post_data_size  The size of the data to be posted
 *
 * \param[in]  .        post_data       Pointer to the data to be posted
 *
 * \param[in]  .        object_tag      (output) where to return the reference to
 *                                      the object
 *
 * \return     .        STATUS          if OK, final STATUS will be posted as event
 *                                         EV_OFS_OBJECT_ACQUIRED or
 *                                         EV_OFS_OBJECT_NOT_ACQUIRED
 *
 ******************************************************************************/
STATUS APIOfsPostData(const UBYTE *object_name,
                      ULONG post_data_size,
                      const UBYTE *post_data,
                      OBJ_TAG *object_tag);

/******************************************************************************
 * Function: APIOfsStartMonitoringObject
 ******************************************************************************/
 /*!
 *
 * \brief      .        API to allow the app to register an interest in
 *                      monitoring an object for updates.  If successful then any
 *                      update events will be posted on the application event
 *                      queue.
 *
 * \param[in]  .        const UBYTE *object_name
 *
 * \param[in]  .        TAG *tag
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsStartMonitoringObject(const UBYTE *object_name, TAG *tag);

/******************************************************************************
 * Function: APIOfsStopMonitoringObject
 ******************************************************************************/
 /*!
 *
 * \brief      .        API to allow the app to de-register interest in
 *                      monitoring an object.
 *
 * \param[in]  .        TAG tag
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsStopMonitoringObject(TAG tag);

/* added to enable CQ9452 - Simple dial up API's */
/******************************************************************************
 * Function: APIOfsSetRemoteLoginDetails
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to set the return path user name and password if supported
 *                      See document STA-8028
 *
 * \param[in]  .        user_name
 *
 * \param[in]  .        password
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsSetRemoteLoginDetails(UBYTE* user_name, UBYTE* password);

/******************************************************************************
 * Function: APIOfsSetRemoteDialNumber
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to set the return dial phone number if supported
 *                      See document STA-8028
 *
 * \param[in]  .        phone_number
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsSetRemoteDialNumber(UBYTE* phone_number);

/******************************************************************************
 * Function: APIOfsGetApplicationReturnPathStatus
 ******************************************************************************/
 /*!
 *
 * \brief      .        API function to return current return path status, either
 *                      APP_RETURN_PATH_ACTIVE or APP_RETURN_PATH_INACTIVE depending
 *                      on whether IP interface is either up or down for Application
 *                      client.
 *
 * \param[out] .        return_path_status
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsGetApplicationReturnPathStatus(APP_RETURN_PATH_STATUS *return_path_status);

/* CQ16009 - Add security mode for remote iChannel */
/******************************************************************************
 * Function: APIOfsSetSecurityMode
 ******************************************************************************/
 /*!
 *
 * \brief      .        API to allow the app to pass the security mode and its associated
 *                      data to the verifier.  This is used by the Remote iChannel.
 *                      See CQ16009.
 *
 * \param[in]  .        security_blob
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsSetSecurityMode(UBYTE *security_blob);

/******************************************************************************
 * Function: APIOfsGetObjectInformation
 ******************************************************************************/
 /*!
 *
 * \brief      .        Retrieves the object type
 *
 * \param[in]  .        object_tag - A reference to the object
 *
 * \param[out] .        obj_info - The returned object type
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsGetObjectInformation(OBJ_TAG object_tag, OFS_OBJECT_INFORMATION *obj_info);

/******************************************************************************
 * Function: APIOfsGetCommLinkState
 ******************************************************************************/
 /*!
 *
 * \brief      .        API to allow to query for a communication link state
 *                      Specifes, if connected or not connected
 *
 * \param[in]  .        COMM_LINK_IF_TYPE comm_link_type
 *
 * \param[in]  .        UBYTE if_device_no
 *
 * \param[out] .        COMM_LINK_STATE * comm_link_state
 *
 * \return     .        NOT_OK - Cant give the state
 *                      OK - State of communication link returned
 *
 ******************************************************************************/
STATUS APIOfsGetCommLinkState(COMM_LINK_IF_TYPE comm_link_type, UBYTE if_device_no, COMM_LINK_STATE * comm_link_state);

/* New API's added for providing callback support */

/* These API's should not be used by Application/EPG client */
/* Since callback is done in core task context, client should never block the callback or call another OFS API in the callback. */

/******************************************************************************
 * Function: APIOfsConfigReturnPathEx
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to set the return path configuration
 *
 * \param[in]  .        IP_NETWK_IFACE *netwk_if_config,
 *
 * \param[in]  .        OFSFNCLBK OFSSendClientEvent
 *
 * \param[out] .
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsConfigReturnPathEx (IP_NETWK_IFACE *netwk_if_config, OFSFNCLBK OFSSendClientEvent);

/******************************************************************************
 * Function: APIOfsMakeConnectionEx
 ******************************************************************************/
 /*!
 *
 * \brief      .        This API provides the same fucntionality of
 *                      APIOfsEstablishConnectionEx() except that the events are
 *                      notified to the callback function specified by OFSSendClientEvent
 *                      instead of the application event queue.
 *
 * \param[in]  .        IP_IF_TYPE ifType
 *
 * \param[in]  .        OFSFNCLBK OFSSendClientEvent
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsMakeConnectionEx (IP_IF_TYPE ifType, OFSFNCLBK OFSSendClientEvent);

/******************************************************************************
 * Function: APIOfsConfigProxyServerEx
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to set the proxy server configuration
 *
 * \param[in]  .        PROXY_SERVER *proxy_config
 *
 * \param[in]  .        OFSFNCLBK OFSSendClientEvent
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsConfigProxyServerEx ( PROXY_SERVER *proxy_config, OFSFNCLBK OFSSendClientEvent);

/******************************************************************************
 * Function: APIOfsSetConnectionType
 ******************************************************************************/
 /*!
 *
 * \brief      .        API to Set ofs Connection Type
 *
 * \param[in]  .        IP_IF_TYPE if_type
 *
 * \param[in]  .        OFSFNCLBK OFSSendClientEvent
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsSetConnectionType (IP_IF_TYPE if_type, OFSFNCLBK OFSSendClientEvent);

/* Username, password string should be NULL terminated. */
/******************************************************************************
 * Function: APIOfsSetRemoteLoginDetailsEx
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to set the return path user name and
 *                      password if supported
 *
 * \param[in]  .        UBYTE* user_name
 *
 * \param[in]  .        UBYTE* password
 *
 * \param[in]  .        OFSFNCLBK OFSSendClientEvent
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsSetRemoteLoginDetailsEx(UBYTE* user_name, UBYTE* password, OFSFNCLBK OFSSendClientEvent);

/******************************************************************************
 * Function: APIOfsSetRemoteDialNumberEx
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to set the return dial phone number if supported
 *                      See document STA-8028
 *
 * \param[in]  .        UBYTE* phone_number
 *
 * \param[in]  .        OFSFNCLBK OFSSendClientEvent
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsSetRemoteDialNumberEx( UBYTE* phone_number,  OFSFNCLBK OFSSendClientEvent);

/******************************************************************************
 * Function: APIOfsConfigUserAgentEx
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to notify the name of the User Agent
 *                      (ie. the Browser)
 *
 * \param[in]  .        user_agent  pointer to null-terminated string
 *                                  name of Browser
 *
 * \param[in]  .        OFSFNCLBK   OFSSendClientEvent
 *
 * \return     .        STATUS      if OK, final STATUS will be posted as payload
 *                                  to EV_OFS_USER_AGENT_CONFIG
 *
 ******************************************************************************/
STATUS APIOfsConfigUserAgentEx(const UBYTE *user_agent, OFSFNCLBK OFSSendClientEvent);

/******************************************************************************
 * Function: APIOfsCloseConnectionEx
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to close an alternative network connection
 *
 * \param[in]  .        OFSFNCLBK OFSSendClientEvent
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsCloseConnectionEx (OFSFNCLBK OFSSendClientEvent);

/******************************************************************************
 * Function: APIOfsCreateObjectTag
 ******************************************************************************/
 /*!
 *
 * \brief      .        This fn calls OFSCreateObjectTag() which validates the
 *                      client and creates object tag
 *
 * \param[in]  .        OFSFNCLBK OFSSendClientEvent
 *
 * \param[out] .        OBJ_TAG *p_object_tag
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsCreateObjectTag (OBJ_TAG *p_object_tag, OFSFNCLBK OFSSendClientEvent );

/******************************************************************************
 * Function: APIOfsSetObjectProperty
 ******************************************************************************/
 /*!
 *
 * \brief      .        This fn calls OFSSetObjectProperty() which sets
 *                      object specific properties as passed by client.
 *
 * \param[in]  .        OBJ_TAG object_tag,
 *
 * \param[in]  .        OFS_OBJ_PROPERTY *obj_property
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsSetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property);

/******************************************************************************
 * Function: APIOfsSetObjectPropertyAsync
 ******************************************************************************/
 /*!
 *
 * \brief      .        This fn calls OFSSetObjectProperty() which sets
 *                      object specific properties as passed by client.
 *                      This is an ASYNC API which returns immediately.
 *                      At present, error notification in case of an OFS error
 *                      is not returned from this, the subsequent call to OpenObject
 *                      is expected to produce and report the error.
 *
 * \param[in]  .        OBJ_TAG object_tag,
 *
 * \param[in]  .        OFS_OBJ_PROPERTY *obj_property
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsSetObjectPropertyAsync(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property);

/******************************************************************************
 * Function: APIOfsGetObjectProperty
 ******************************************************************************/
 /*!
 *
 * \brief      .        This api calls OFSGetObjectProperty() which gets
 *                      object specific properties as requested by client.
 *
 * \param[in]  .        OBJ_TAG object_tag
 *
 * \param[in]  .        OFS_OBJ_PROPERTY *obj_property
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsGetObjectProperty(OBJ_TAG object_tag, OFS_OBJ_PROPERTY *obj_property);

/******************************************************************************
 * Function: APIOfsSetClientProperty
 ******************************************************************************/
 /*!
 *
 * \brief      .        This api calls OFSSetClientProperty() which sets
 *                      client specific properties as requested by client.
 *
 * \param[in]  .        OFS_CLIENT_PROPERTY *client_property
 *
 * \param[in]  .        OFSFNCLBK OFSSendClientEvent
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsSetClientProperty(OFS_CLIENT_PROPERTY *client_property,
                               OFSFNCLBK OFSSendClientEvent);

/******************************************************************************
 * Function: APIOfsObjectOpenEx
 ******************************************************************************/
 /*!
 *
 * \brief      .        Open an object for use. If the operation completes successfully then either
 *                      an EV_OFS_OBJECT_ACQUIRED or EV_OFS_OBJECT_NOT_ACQUIRED
 *                      event will be posted on the application event queue.
 *
 * \param[in]  .        object_name     The name of the object and its path
 *
 * \param[in]  .        open_mode       "r" open existing
 *                                      "w" to create new
 *
 * \param[in]  .        size            The size of the object
 *                                      (valid only if "w" open mode)
 *
 * \param[in]  .        object_tag
 *
 * \param[in]  .        OFSFNCLBK       OFSSendClientEvent
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/
STATUS APIOfsObjectOpenEx (const UBYTE *object_name,
                           UBYTE *open_mode,
                           ULONG size,
                           OBJ_TAG object_tag,
                           OFSFNCLBK OFSSendClientEvent);


/******************************************************************************
 * Function: APIOfsGetObjectNameList
 ******************************************************************************/
 /*!
 *
 * \brief      .    Gets the list of object names based on ofs_url which describes
 *                  the schema type & the id (e.g carousel id in case of DSMCC)
 *
 * \param[in]      .    ofs_url         string describing the schema type & the id
 *                                      based on which search is to be performed
 * \param[in,out]  .    no_of_objects   no of objects requested & gets updated
 *                                      with no of objects returned
 * \param[in]      .    object_request     request structure
 *
 * \param[out]     .    obj_name_list     response structure
 *
 * \return         .    STATUS      OK if successful
 *                                  ILLEGAL_PARAMETER
 *                                  ERR_OFS_OBJ_NOT_FOUND
 *                                  ERR_OFS_SRG_NOT_ACQUIRED
 *                                  ERR_OFS_CAROUSEL_NOT_AVAILABLE
 *                                  ERR_OFS_DSMCC_COMPONENT_NOT_AVAILABLE
 *                                  ERR_OFS_UNSPECIFIED
 *                                  STATUS_MORE_DATA_AVAILABLE
 ******************************************************************************/

STATUS APIOfsGetObjectNameList(UBYTE *ofs_url,
                               USHORT *no_of_objects,
                               OBJECT_REQUEST *object_request,
                               OBJ_NAME_LIST *obj_name_list);



/******************************************************************************
 * Function: APIOfsPrefetchObjects
 ******************************************************************************/
 /*!
 *
 * \brief      .    Schedules the object modules 
 *
 * \param[in]     .    obj_name_list    input object list for which module schedule
 *                                      is performed
 * \param[in]  .       no_of_objects    no of objects requested 
 *
 *
 * \return         .    STATUS      OK if successful
 *                                  ILLEGAL_PARAMETER
 *                                  ERR_OFS_OBJ_NOT_FOUND
 *                                  ERR_OFS_SRG_NOT_ACQUIRED
 *                                  ERR_OFS_CAROUSEL_NOT_AVAILABLE
 *                                  ERR_OFS_DSMCC_COMPONENT_NOT_AVAILABLE
 *                                  ERR_OFS_UNSPECIFIED
 *                                  STATUS_MORE_DATA_AVAILABLE
 ******************************************************************************/

STATUS APIOfsPrefetchObjects(OBJ_NAME_LIST *obj_name_list,
                             USHORT no_of_objects);


/******************************************************************************
 * Function: APIOfsGetNoOfObjects
 ******************************************************************************/
 /*!
 *
 * \brief      .    Gets the number of objects in the given path.The search is
 *                  based on the ofs_url which is concatenation of schema type
 *                  and an id (Carousel id in case of DSMCC).
 *
 * \param[in]  .        ofs_url     string describing the schema type & the id
 *                                 based on which search is to be performed
 *
 * \param[in]  .        obj_path       path in which to search the objects,
 *                                     if null gives the total no of objects
 *
 * \param[out]  .       no_of_objects           no of objects present
 *
 *
 * \return     .        STATUS      OK if successful
 *                                  ILLEGAL_PARAMETER
 *                                  ERR_OFS_OBJ_NOT_FOUND
 *                                  ERR_OFS_SRG_NOT_ACQUIRED
 *                                  ERR_OFS_CAROUSEL_NOT_AVAILABLE
 *                                  ERR_OFS_DSMCC_COMPONENT_NOT_AVAILABLE
 *                                  ERR_OFS_UNSPECIFIED
 *
 ******************************************************************************/

STATUS APIOfsGetNoOfObjects(UBYTE *ofs_url,
                            UBYTE *obj_path,
                            USHORT *no_of_objects);

/******************************************************************************
 * Function: APIOfsObjectReadData
 ******************************************************************************/
/*!
*
* \brief       This API is for reading file data. Obtains a file specified by
*              the object_tag parameter, reads an array of bytes_to_read
*              (ULONG * bytes_to_read) elements and stores them in the block
*              of memory specified by buffer.
*              In case of BFS:// or OFS:// schema the total bytes read successfully
*              is returned as bytes_read (ULONG * bytes_read).
*              If the sync_flag is true the synchronous read is done else it
*              will be asynchronous.
*
*              Note    As of current implementation based on schema sync read is
*              supported for BFS:// and FFS:// only; for schemas FILE://, DSMCC://,
*              HTTP://, HTTPS:// async read is supported.
*
* \param[in]  .        OBJ_TAG object_tag
* \param[in]  .        UBYTE  *buffer
* \param[in]  .        ULONG bytes_to_read
* \param[in ] .        BOOLEAN sync_flag
* \param[out] .        ULONG *bytes_read
*
* \return     .        OK      success
*                      ERROR   failure
*
******************************************************************************/
STATUS APIOfsObjectReadData(OBJ_TAG object_tag,
                        UBYTE *buffer,
                        ULONG bytes_to_read,
                        BOOLEAN sync_flag,
                        ULONG *bytes_read);

/******************************************************************************
 * Function: APIOfsReadObject
 ******************************************************************************/
 /*!
 *
 * \brief      .        This api calls OFSReadObject() which posts event
 *                      to http stack for reading data into the buffer.
 *
 * \param[in]  .        OBJ_TAG object_tag
 *
 * \param[in]  .        UBYTE  *buffer
 *
 * \param[in]  .        ULONG length
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsReadObject(OBJ_TAG object_tag, UBYTE  *buffer, ULONG length);

/******************************************************************************
 * Function: APIOfsValidateObject
 ******************************************************************************/
 /*!
 *
 * \brief      .        This api calls OfsValidateObject() which posts event
 *                      to http stack requesting the header information for the object
 *                      provided and notifies it to the client.
 *
 * \param[in]  .        object_name     The name of the object and its path
 *
 * \param[in]  .        model           type of validation and download time or Entity Tag.
 *
 * \param[in]  .        p_obj_tag       unique object tag for each request used to identify the response.
 *
 * \param[in]  .        OFSFNCLBK       OFSSendClientEvent
 *
 * \return     .        STATUS          OK if successful
 *
 ******************************************************************************/

STATUS APIOfsValidateObject(const UBYTE *object_name, OFS_VALIDATION_MODEL model, OBJ_TAG *p_obj_tag, OFSFNCLBK OFSSendClientEvent);

/******************************************************************************
 * Function: APIOfsPostDataEx
 ******************************************************************************/
 /*!
 *
 * \brief      .        Post data to an object (currently supported only for HTTP
 *                      objects).  If the operation completes successfully then
 *                      either an EV_OFS_OBJECT_ACQUIRED or EV_OFS_OBJECT_NOT_ACQUIRED
 *                      event will be posted on the application event queue.
 *
 * \param[in]  .        object_name     The name of the object and its path
 *
 * \param[in]  .        post_data_size  The size of the data to be posted
 *
 * \param[in]  .        post_data       Pointer to the data to be posted
 *
 * \param[in]  .        object_tag      object_tag
 *
 * \param[in]  .        OFSFNCLBK OFSSendClientEvent
 *
 * \return     .        STATUS          if OK, final STATUS will be posted as event
 *                                         EV_OFS_OBJECT_ACQUIRED or
 *                                         EV_OFS_OBJECT_NOT_ACQUIRED
 *
 ******************************************************************************/
STATUS APIOfsPostDataEx(const UBYTE *object_name,
                        ULONG post_data_size,
                        const UBYTE *post_data,
                        OBJ_TAG object_tag,
                        OFSFNCLBK OFSSendClientEvent);


/******************************************************************************
 * Function: APIOfsObjectCloseEx
 ******************************************************************************/
 /*!
 *
 * \brief      .        API interface to release an object.
 *
 * \param[in]  .        object_tag - Reference to the object.
 *
 * \param[in]  .        OFSFNCLBK OFSSendClientEvent
 *
 * \return     .        OK      success
 *                      ERROR       failure
 *
 ******************************************************************************/
STATUS APIOfsObjectCloseEx (OBJ_TAG object_tag, OFSFNCLBK OFSSendClientEvent);

STATUS APIOfsSuspendDownload(OBJ_TAG object_tag, OFSFNCLBK OFSSendClientEvent);
/******************************************************************************
 * Function: APIOfsDirectoryAction
 ******************************************************************************/
 /*!
 *
 * \brief      .    This api is used to perform the following directory operations
 *                  depending on the type of 'action' given as input.
 *
 * \param[in]  .    OFS_DIRECTORY_ACTION action: can be one of the following:
 *                                CREATE_DIRECTORY
 *                                REMOVE_DIRECTORY
 *                                RENAME_DIRECTORY
 *                                CHANGE_DIRECTORY
 *
 * \param[in]  .    OFS_DIRECTORY_PARAMS dir_params : Parameters for the
 *                           directory given as input that aid in performing the
 *                           action
 *
 * \return     .    STATUS
 *
 ******************************************************************************/
STATUS APIOfsDirectoryAction(OFS_DIRECTORY_ACTION action, OFS_DIRECTORY_PARAMS dir_params);

/******************************************************************************
 * Function: APIOfsGetCWD
 ******************************************************************************/
 /*!
 *
 * \brief       .   This API will return the path of the current working
 *                    directory on the USB mass storage device
 *
 * \param[out]  .   UBYTE *pwd   : Absolute directory path of the CWD
 *
 *
 * \return      .   STATUS
 *
 ******************************************************************************/
STATUS APIOfsGetCWD(UBYTE *pPwd);

/******************************************************************************
 * Function: APIOfsSetCWD
 ******************************************************************************/
 /*!
 *
 * \brief      .    This sets the directory path given in input as the current
 *                    working directory of the USB mass storage device.
 *
 * \param[in]  .    UBYTE *pPath   : Absolute directory path to be set as CWD
 *
 * \return     .    STATUS
 *
 ******************************************************************************/
STATUS APIOfsSetCWD(UBYTE *pPath);

/******************************************************************************
 * Function: APIOfsGetDirAttributes
 ******************************************************************************/
 /*!
 *
 * \brief      .    This API will be used by the Engine to get the properties of
 *                    the drive or a directory like the number of files, sub-dir
 *                    etc in the given directory. In case of a drive, total capacity
 *                    of the drive storage and free space available in the drive is
 *                    given as an additional info
 *
 * \param[in]  .    UBYTE *pPath   : Absolute path of the directory. A drive
 *                                     can also be given as input
 *
 * \param[in,out]  .OFS_DIR_ATTRIBUTES *pdir_attributes
 *                                        :An allocated pointer of type
 *                                         OFS_DIR_ATTRIBUTES, whose member variables
 *                                         will be populated upon returning from the
 *                                         API
 *
 * \return     .    STATUS
 *
 ******************************************************************************/
STATUS APIOfsGetDirAttributes(UBYTE *pPath, OFS_DIR_ATTRIBUTES *pdir_attributes);

/******************************************************************************
 * Function: APIOfsIsFileOrDirectory
 ******************************************************************************/
 /*!
 *
 * \brief      .    This function will check whether the input path is a directory
 *                    or not.
 *
 * \param[in]  .    UBYTE *pPath   : Absolute directory/file path
 *
 *
 * \param[in,out]  . BOOLEAN *pstatus :
 *                                        TRUE : indicates it is a DIRECTORY
  *                                        FALsE: indicates it is a FILE
 *
 * \return     .     STATUS
 *
 ******************************************************************************/
STATUS APIOfsIsFileOrDirectory(UBYTE *pPath, BOOLEAN *pstatus);

/******************************************************************************
 * Function: APIOfsGetNrOfItemsInDirectory
 ******************************************************************************/
 /*!
 *
 * \brief      .   This function will count the number of items in a specified dir
 *                   (or root) that match a given pattern
 *
 * \param[in]  .   UBYTE *pPath            : Refers to the directory/drive path
 *                                                (absolute path)
 * \param[in]  .   ULONG match_flags     : ORed flags of OFS Object Format
 *                                                mentioning whether to get files or
 *                                                directory or hidden files
 * \param[in]  .   UBYTE *pmatch_pattern : Standard wildcard pattern for matching
 *
 *
 * \param[out]  .  ULONG *pnr_of_items   : Allocated pointer of type ULONG as input.
 *                                                It is updated with the number of items
 *                                                available in the directory path that matches
 *                                                 with the requested flag and pattern
 *
 * \return     .        STATUS
 *
 ******************************************************************************/
STATUS APIOfsGetNrOfItemsInDirectory (UBYTE *pPath, ULONG match_flags, UBYTE *pmatch_pattern,ULONG *pnr_of_items);

/******************************************************************************
 * Function: APIOfsGetFirstItem
 ******************************************************************************/
 /*!
 *
 * \brief      .   This API will get the first item of type provided by match_flags
 *                   that matches a pattern provided as input.
 *
 *                   NOTE:This API shall be called only after APIOfsGetNrOfItemsInDirectory
 *                    has been called.
 *
 *
 *
 * \param[out]  .  OFS_ITEM_INFO *pitem_info  : Information pertaining to the first
 *                                                 item in the directory
 *
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS APIOfsGetFirstItem(OFS_ITEM_INFO *pitem_info);

/******************************************************************************
 * Function: APIOfsGetNextItem
 ******************************************************************************/
 /*!
 *
 * \brief      .   This API will get the next item of type provided by match_flags
 *                   that matches a pattern provided as input.
 *
 *                   NOTE:This API shall be called only after APIOfsGetFirstItem
 *                   has been called.
 *
 * \param[out]  .  OFS_ITEM_INFO *pitem_info  : Information pertaining to the next
 *                                                 item in the directory
 *
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS APIOfsGetNextItem(OFS_ITEM_INFO *pitem_info);

/******************************************************************************
 * Function: APIOfsEndItemListing
 ******************************************************************************/
 /*!
 *
 * \brief      .   This API should be called after items info has been collected
 *                   by APIOfsGetFirstItem and/or subsequent calls to
 *                   APIOfsGetNextItem.
 *
 *                   NOTE:This API shall be called only after APIOfsGetFirstItem
 *                   (and APIOfsGetNextItem) has been called.
 *
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS APIOfsEndItemListing(void);

/******************************************************************************
 * Function: APIOfsGetObjectAttributes
 ******************************************************************************/
 /*!
 *
 * \brief      .   This API is used to get the attributes of a file that is
 *                   stored in the file-system.
 *
 * \param[in]  .   UBYTE *pfilepath   : Absolute path of the file
 *
 * \param[in,out]  . OFS_OBJECT_ATTRIBUTES *pobjectattr
 *                                            :pointer to object that will be
 *                                             populated with the properties of
 *                                             the file
 *
 * \return     .     STATUS
 *
 ******************************************************************************/
STATUS APIOfsGetObjectAttributes (UBYTE *pfilepath, OFS_OBJECT_ATTRIBUTES *pobjectattr);

/******************************************************************************
 * Function: APIOfsCopyObject
 ******************************************************************************/
 /*!
 *
 * \brief      .   This API is used to copy the object in source path to
 *                   destination path
 *
 * \param[in]  .   UBYTE *psrcpath
 *
 * \param[in]  .   UBYTE *pdestpath
 *
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS APIOfsCopyObject(UBYTE *psrcpath, UBYTE *pdestpath);

/******************************************************************************
 * Function: APIOfsRenameObject
 ******************************************************************************/
 /*!
 *
 * \brief      .    This API is used to rename the file specified by "psrcpath"
 *                    to the name specified by "pdestfilename"
 *
 * \param[in]  .    UBYTE *psrcpath   : Source filename including the absolute
 *                                            file path
 *
 * \param[in]  .    UBYTE *pdestfilename : Filename to which the source file's
 *                                               name is changed
 *
 * \return     .    STATUS
 *
 ******************************************************************************/
STATUS APIOfsRenameObject(UBYTE *psrcpath, UBYTE *pdestfilename);

/******************************************************************************
 * Function: APIOfsObjectSeek
 ******************************************************************************/
 /*!
 *
 * \brief      .   This API will reposition the read/write offset of the
 *                   open file associated with the file tag "objtag" to the argument
 *                   "poffset" according to the directive "whence". "poffset" can
 *                   denote either a positive or a negative value. The new offset
 *                   reached is returned in "poffset"
 *
 * \param[in]  .   OBJ_TAG objtag   : File referenced by the object tag
 *
 * \param[in]  .   OFS_SEEK_MODE whence : Origin from where the file position
 *                                          has to be set
 * \param[in,out]  . MW_LONG64 *poffset     :Allocated pointer with the offset that
 *                                          needs to be set is given as input. Returned
 *                                          with the new offset position reached in
 *                                           the file
 *
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS APIOfsObjectSeek (OBJ_TAG objtag, OFS_SEEK_MODE whence, MW_LONG64 *poffset);

/******************************************************************************
 * Function: APIOfsObjectWriteData
 ******************************************************************************/
 /*!
 *
 * \brief      .This API is for writing data in an existing file.
 *              Obtains a file specified by the object_tag parameter, writes
 *              the block of data length (ULONG bytes_to_write) pointed by pbuffer
 *              to the current position in the file.
 *              In case of BFS:// or OFS:// schema the total bytes written successfully
 *              is returned as bytes_written (ULONG * bytes_written).
 *              If the sync_flag is true the synchronous write is done else it will be asynchronous.
 *
 *              NOTE: As of current implementation based on schema sync write is supported
 *              for BFS:// and FFS:// only; for schemas FILE://, DSMCC://, HTTP://, HTTPS://
 *              async write is supported.
 *
 * \param[in]  .   OBJ_TAG objtag       : obj tag of the file to be read from
 * \param[in]  .   UBYTE *pbuffer       : pointer to buffer to write data to.
 * \param[in]  .   ULONG numbytes       : number of bytes to write to buffer
 * \param[in]  .   BOOLEAN sync_flag    : Make the write synchronous/asynchronous
 * \param[out] .   ULONG *bytes_written : Will be updated with the number of
 *                                        successful written bytes.
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS APIOfsObjectWriteData (OBJ_TAG objtag,
                            const UBYTE *pbuffer,
                            ULONG bytes_to_write,
                            BOOLEAN sync_flag,
                            ULONG *bytes_written);

/*************************************************************************************
 *
 *  Function Name : APIOfsObjectSync
 *  Description   : This API makes sures all changes done on a file are
 *                  committed to the final file-system. Currently this is
 *                  supported for HDD scheme using SAM interfaces.
 *
 *  Parameters    : INPUT:
 *                      OBJ_TAG objtag           : obj tag of the file
 *
 *  Returns       : STATUS
 *
 *************************************************************************************/
STATUS APIOfsObjectSync (OBJ_TAG objtag);

/******************************************************************************
 * Function: APIOfsObjectWrite
 ******************************************************************************/
 /*!
 *
 * \brief      .   This API will read 'pnumbytes' of bytes from a USBFS file and
 *                   write it into the buffer
 *
 * \param[in]  .   OBJ_TAG objtag   : obj tag of the file to be read from
 * \param[in]  .   UBYTE *pbuffer   : pointer to buffer to write data to.
 * \param[in]  .   ULONG numbytes   : number of bytes to write to buffer
 *
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS APIOfsObjectWrite (OBJ_TAG objtag, const UBYTE *pbuffer,ULONG numbytes);

/******************************************************************************
 * Function: APIOfsMount
 ******************************************************************************/
 /*!
 *
 * \brief      .   This fucntion will mount the connected USB device by device
 *                   number and returns the drive associated with the device
 *
 * \param[in]  .   LONG device_no   : Device number to be mounted
 *
 * \param[out] .   UBYTE *pdrive    : Drive associated with the device.
 *                                                   Drive names can be A:,B:, C: etc.
 *                                                which is incrementally assigned based
 *                                                   on number of devices connected
 * \param[out] .   UBYTE *pnrofpartitions    : number of partitions on the USB
 *                                                  device.
 *
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS APIOfsMount (LONG device_no, UBYTE *pdrive, UBYTE *pnrofpartitions);

/******************************************************************************
 * Function: APIOfsUnMount
 ******************************************************************************/
 /*!
 *
 * \brief      .   This fucntion will unmount the connected USB device by device
 *                    number
 *
 * \param[in]  .   LONG device_no   : Device number to be unmounted or disconnected.
 *                                    The device number has to be less than maximum
 *                                    number of devices
 *
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS APIOfsUnMount (LONG device_no);

/******************************************************************************
 * Function: APIOfsGetUSBDriveInfo
 ******************************************************************************/
 /*!
 *
 * \brief      .   This function returns the device number and drive of all mounted USB
 *                    devices.
 *
 * \param[in,out]  .   OFS_USB_DRIVES drive_info[OFS_MAX_USBFS_DRIVES_SUPPORTED]
 *                       : this struct will be filled with the mounted devices' info.
 *
 * \return     .   STATUS
 *
 ******************************************************************************/
STATUS APIOfsGetUSBDriveInfo(OFS_USB_DRIVES drive_info[OFS_MAX_USBFS_DRIVES_SUPPORTED]);


/******************************************************************************
 * Function: APIOfsCacheClear
 ******************************************************************************/
 /*!
 *
 * \brief      .        This function is used to flush the unused objects from OFS
 *                        cache for the requested object source.
 *
 * \param[in]  .        OBJECT_SOURCE object_source        Object source type
 *
 * \param[in]  .        OFSFNCLBK OFSSendClientEvent
 *
 * \return     .        OK      success
 *                      NOT_OK      When object source supplied is not one among the following
 *                                    object source,
 *                                                FILE_SOURCE,
 *                                                DSMCC_SOURCE,
 *                                                 USBFS_SOURCE,
 *                                                HTTP_SOURCE
 *
 * \Comments   .        OFSFNCLBK OFSSendClientEvent is added for future use.
 *                         If in future, any client wishes to delete only its cached objects,
 *                        can do so by passing its client id. For application, client id will
 *                        be NULL. This feature is not supported now because cached objects,
 *                        does not have a client id associated with it. Currently all objects
 *                        of the particular type will be flushed.
 *                            As of now the API supports only HTTP_SOURCE as a object source
 *                        and NULL as a OFSSendClientEvent.
 *
 ******************************************************************************/
STATUS APIOfsCacheClear(OBJECT_SOURCE object_source, OFSFNCLBK OFSSendClientEvent);


/******************************************************************************
 * Function: APIOfsGetArchiveInformation
 ******************************************************************************/
 /*!
 *
 * \brief      .            This function is used to retrieve the NDS Simple Archive
 *                          Information based on the request given by App.
 *
 * \param[in]  .            OFS_ARCHIVE_INFO_REQUEST *ofs_archive_info_req        Object request info
 *
 * \param[in & out]  .      OFS_ARCHIVE_INFORMATION *archive_obj_info
 *
 * \return     .            OK      success
 *                          NOT_OK  Object tag found, but corrupted. Due to signature fail, crc fail, etc.,
 *                          ILLEGAL_PARAMETER - if ofs_archive_info_req or archive_obj_info is NULL
 *                          ERR_OFS_INVALID_OBJECT_TAG - When Invalid object_tag is passed in the request
 *                          ERR_OFS_INVALID_SCHEME - if object does not belong to valid scheme
 *
 * \Comments   .            Once Archive is downloaded, Application can request Core for the Archive information which includes Archive Version,
 *                          Number of files, File name for each file and if any flags / properties associated with the Archive / File.
 *                          Currently applicable for DSMCC and HTTP objects.
 *
 ******************************************************************************/
STATUS APIOfsGetArchiveInformation(OFS_ARCHIVE_INFO_REQUEST *ofs_archive_info_req, OFS_ARCHIVE_INFORMATION *archive_obj_info);

/******************************************************************************
 * Function: APIOfsSelectNwDevAndPort
 ******************************************************************************/
 /*!
 *
 * \brief      .   This API provides Application the facility of choosing the network
 *                 device and the port to be used for this device.
 *
 * \param[in]  .   NW_DEV_TYPE dev_type : Device type to be used for return path.
 *
 * \param[in]  .   USHORT port_index    : Port number of the above interface type to
 *                                        be used for return path.
 *
 * \return     .   OK                  - On success
 *                 ILLEGAL_PARAMETER   - On receive of out of bound parameters
 *                 NOT_OK              - On Failure
 *                 ILLEGAL_FEATURE     - If not supported by box/project
 *
 *
 ******************************************************************************/
STATUS APIOfsSelectNwDevAndPort(NW_DEV_TYPE dev_type, USHORT port_index);

/******************************************************************************
 *
 *  Function Name : APIGetActiveIfaceAndNWDevType
 *  Description   : This api is used to get the active interface and network
 *                  device type.
 *
 *  Params        : [out]IP_IF_TYPE *interface_type
 *                  [out]NW_DEV_TYPE * nw_device_type
 *
 *  Changes       : none
 *  Returns       : STATUS - OK/ILLEGAL_FEATURE
 *
 ******************************************************************************/
STATUS APIGetActiveIfaceAndNWDevType(IP_IF_TYPE *interface_type, NW_DEV_TYPE * nw_device_type);

 /******************************************************************************
 * Function: APIMountStoragePartition
 ******************************************************************************/
 /*!
 *
 * \brief      .   This API provides Application the facility of mounting the storage partition
 *                 based on device type and mounting options.
 *
 * \param[in]  .   UBYTE *mount_path                       :Path to be mounted
 *
 * \param[in]  .   STORAGE_PARTITIONS_INFO *partition_info :Info of the partitions to be made
 *
 * \param[in]  .   ULONG mount_flag                        :Flags used to define r/w permissions
 *                                                          of the mount
 *
 * \param[in]  .   FS_MOUNT_OPTIONS_INFO *mount_data       :It carries size and mode of the
 *                                                          mountable path. Total size of this
 *                                                          data should not exceed 256 bytes.
 *
 * \return     . OK: On success
 *                 ILLEGAL_PARAMETER: On receive of out of bound parameters
 *                 NOT_OK: On Failure
 *
 ******************************************************************************/
STATUS APIMountStoragePartition(UBYTE *mount_path,
                                STORAGE_PARTITIONS_INFO *partition_info,
                                ULONG mount_flag,
                                FS_MOUNT_OPTIONS_INFO *mount_data);

 /******************************************************************************
 * Function: APIOfsEnableWifiDevice
 ******************************************************************************/
 /*!
 *
 * \brief         This api is used to enable or disable wifi device when
 *                multiple wifi devices are available.
 *
 * \param[in]     UBYTE device_number - number of wifi device
 *
 * \param[in]     BOOLEAN select_flag - TRUE -> Enable, FALSE -> disable
 *
 * \return        STATUS - OK/NOT_OK/STATUS_NOT_HANDLED
 *
 ******************************************************************************/
STATUS APIOfsEnableWifiDevice(UBYTE device_number, BOOLEAN select_flag);

/******************************************************************************
 * Function: APIGetNWDevType
 ******************************************************************************/
 /*!
 *
 * \brief       This API used to get the current NW interface device type
 *
 * \param       NONE [IN]
 *
 * \return       device type
 *
 ******************************************************************************/

NW_DEV_TYPE APIGetNWDevType(void);
#ifdef FEATURE_WIFI_AP_SUPPORT

 /******************************************************************************
 * Function: APIOfsEnableWifiDeviceAsAccessPoint
 ******************************************************************************/
 /*!
 *
 * \brief         This api is used to enable or disable wifi device for the master mode
 *                
 *
 * \param[in]     UBYTE device_number - number of wifi device
 *
 * \param[in]     BOOLEAN select_flag - TRUE -> Enable, FALSE -> disable
 *
 * \return        STATUS - OK/NOT_OK/STATUS_NOT_HANDLED
 *
 ******************************************************************************/
STATUS APIOfsEnableWifiDeviceAsAccessPoint(UBYTE device_number, BOOLEAN select_flag);
#endif

/****************************************************************************
 *
 *  Function Name : APIOfsRetriggerIPAcquisition
 *  Description   : API to retrigger IP aquisition on preffered network interface
 *
 *
 *  Parameters    :
 *
 *  Returns       : FEATURE_NOT_SUPPORTED - if TRECK_USED not defined
 *                  OK - After retriggering IP acquisition
 *
 ******************************************************************************/
STATUS APIOfsRetriggerIPAcquisition(void);

 /******************************************************************************
 * Function: APITriggerTftpService
 ******************************************************************************/
 /*!
 *
 * \brief         This api is used to notify to start of TFTP service
 *      
 * \param[in]     NONE
 *
 * \return        NONE
 *
 *
 ******************************************************************************/
void APITriggerTftpService(void);
/* @} */

 /******************************************************************************
 * Function: APIStopTftpService
 ******************************************************************************/
 /*
 * \brief         This api is used to stop TFTP service
 * \param[in]     NONE
 * \return        NONE
 ******************************************************************************/
void APIStopTftpService(void);
/* @} */

#endif /* OFS_API_HEADER_INC */

