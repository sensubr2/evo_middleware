/*****************************************************************************
*  Copyright (c) 1995  : DMV - DigiMedia Vision
*
*  P R O P R I E T A R Y    &    C O N F I D E N T I A L
*
*  The copyright of this document is vested in DigiMedia Vision Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :  CORE
*  Task/Module Name    :  CA Interface EMM TASK
*  File Name           :  ca_core.h
*  Author              :  Bernard Wozny
*  Originated          :  25 September 1996
*
*  Description         :  Prototypes and definitions for
*                         changes to ND-T008, as outlined in ND-T160.
*                         Mergeg from ca_core.h core_ca.h and
*                         components from verifier.h
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*  Issue    Author   Date     Time     Comment
*
*  $Revision:   1.51  $$Author:   prathimak  $$Date:   Jul 25 2007 10:56:56  $
*
******************************************************************************/

#ifndef _CA_CORE_H
#define _CA_CORE_H

#ifdef __ANDROID__
/* don't include <linux/time.h> */
#define _LINUX_TIME_H
#endif

#include <time.h>
#include "hditype.h" /* type defines HDI_STATUS */

#ifdef STBS
#include "extime.h"
#endif

/* temp includes for HDI function pointers */
#include "hdirs232.h"
#include "hdivideo.h"

#include "apicagen.h"

/* CASM interface task definitions */
#define CASM_TASK                                 (0x0D)
#if CORE >= 40
#define CASM_PRIORITY                             (128)
/* CASM stack size is increased by 2K when QR COde feature is enabled.
 * In the CASM context verifier generates the QR code data.
 * For this purpose verifier needs 2K of memory which needs to be allocate
 * in CASM.
 */
#ifdef ENABLE_QR_CODE_SUPPORT
#define CASM_TASK_STACK_SIZE                      (8192) + (2 * 1024)
#else
#define CASM_TASK_STACK_SIZE                      (8192)
#endif /* ENABLE_QR_CODE_SUPPORT */
#else
#define CASM_PRIORITY                             (16)
#ifdef ENABLE_QR_CODE_SUPPORT
#define CASM_TASK_STACK_SIZE                      (3072) + (2 * 1024)
#else
#define CASM_TASK_STACK_SIZE                      (3072)
#endif /* ENABLE_QR_CODE_SUPPORT */
#endif

/******** TEMPORARY ********/
#ifdef H_N3T008
typedef X_SERVICE_REF SERVICE_REF;
#endif

/* Status returns */
#define ADDR_OUT_OF_RANGE (0x02)

/* wrapper version number */
#define CA_WRAPPER_V_1_0        (0x00000100)
#define CA_WRAPPER_VERSION      CA_WRAPPER_V_1_0

#define NDS_TICKET_BLOB_TAG               0x01
#define NDS_PAS_CONNECTION_INFO_TAG       0x02
#define NDS_CONFIG_PARAMETERS_TAG         0x03
#define NDS_ASSET_ID_STRING_TAG           0x04
#define NDS_FECM_BLOB_TAG                 0x05


/*CR 1273069 - Values to be in sync with n3t008.h */
#define SESSION_TYPE_OTT    ( 1)
#define SESSION_TYPE_BROADCAST  (2)

/*
 * STARTUP_XCONNECTION used to enable CAT at startup (after having tuned to
 * manual entry point and where a real x-connection is not available.
 */
#if CORE >= 40
#define STARTUP_XCONNECTION 0x00000001
#else /* e.g. Core 3.1 cannot use non-zero connections i.e always NULL */
#define STARTUP_XCONNECTION NULL
#endif

#define INVALID_XCONNECTION (0xFFFF)

/* Use for token parameter in GetPrice() to acquire price format only*/
#define INVALID_TOKEN               (0xFFFF)
#define TOKEN_MATCH_OK              OK
#define TOKEN_NOT_IN_CURRENCY_TABLE (0x0002)
#define SPECIFIC_PRICE_DESCRIPTOR_NOT_AVAILABLE (0x0003)

#ifdef ENABLE_LP64_SUPPORT
#define HANDLE_CMP(A, B)    (((uintptr_t)A ^ (uintptr_t)B) >> 8)
#else
#define HANDLE_CMP(A, B)    (((int)A ^ (int)B) >> 8)
#endif
#define FREE_HANDLE(handle) (handle->id = 0)
#define HANDLE_FREE(handle) (handle->id == 0)

/* To specify the nature of the bitmap - only upper nibble has significance */
#define  FP_1BPP_BITMAP                 0x00
#define  FP_2BPP_BITMAP                 0X10

/* Color defenitions */
#define YUV_FLAG                  0x01
#define FP_WHITE                 {0xFF,0x80,0x80,0xFF}
#define FP_BLACK                  {0x00,0x80,0x80,0xFF}
#define FP_RED                      {0x4C,0x60,0xF0,0xFF}
#define FP_BLUE                    {0x18,0xE0,0x70,0xFF}
#define FP_YELLOW                {0xD8,0x10,0x80,0xFF}
#define FP_GREEN                  {0xA5,0x59,0x59,0xFF}
#define FP_TRANS                  {0x00,0x00,0x00,0x00}

/*
 * REDUNDANT : used for PID argument in CA_EnableSISubTable() when
 * specification of a PID not necessary
 * i.e when PID can be inferred from table_id parameter
 */
#define REDUNDANT 0xFFFF

#define SUB_TABLE_AVAILABLE 0x01
#define SUB_TABLE_NEW_VERSION 0x02
#define SUB_TABLE_ERROR 0x04
#define SUB_TABLE_PMT_PID_NOT_FOUND 0x08
/*CQ:895880:New property for getting the CA label prefix for True Vision*/
#define MAX_STB_PROPERTY_LENGTH     	(16)
#define MIN_CA_PREFIX_BUF_SIZE    		(9)
#define CA_PREFIX_FORMAT_INDICATOR 		(0x00)
#define CA_PREFIX_FORMAT_INDICATOR_LEN 	(1)
/*Used in VG_SESSION_RECORDING_DESC_TAG*/
#define VGSS_APPEND_RECORDING_FLAG                  (0x01)
#define VGSS_REVIEW_BUFFER_RECORDING_FLAG           (0x02)
/* Device type flag */
#define VGSS_EXPORT_DEVICE_TYPE_HORIZONTAL_FLAG     (0x04)

#define VG_SESSION_OPEN_STATUS_SUCCESS                      (0x0)
#define VG_SESSION_OPEN_STATUS_FAILURE                      (0x1)

/* Dynamic Watermark index boundaries*/
#define WM_DYNAMIC_DEFAULT_INDEX        (1)
#define WM_DYNAMIC_MAX_INDEX            (16)

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
/* maximum length of the section filter configuration that can be set
Same as hdishim_demux.h*/
#define SECT_FILTER_CONFIG_LENGTH        12
#endif
/* END_IRIS_DATA_PDT */

/*********************************************************************
 *  Core -> CA structures and enums.
 ********************************************************************/

typedef TAG HANDLE;
typedef void (*PROCESS_SECTION_DATA) (HANDLE scte_35_handle);

/* Stream operation types
Caution !!! - DONOT change the order of the below enums.
i.e., don't inset new enums in the middle, instead append at the end */
typedef enum ca_stream_operation
{
    STREAM_OP_INVALID = -1,
    STREAM_OP_PLAY_LIVE,
    STREAM_OP_RECORD,
    STREAM_OP_PLAY_BACK,
    STREAM_OP_PREPARE_PLAY_LIVE,
    STREAM_OP_PREPARE_RECORD,
    STREAM_OP_PREPARE_PLAY_BACK,
    STREAM_OP_PLAY_PREENCRYPTED_VOD,
    STREAM_OP_OTT_PLAY_LIVE,
    STREAM_OP_OTT_RECORD,
    STREAM_OP_OTT_PLAY_PREENCRYPTED_VOD,
    STREAM_OP_PREPARE_PLAY_PREENCRYPTED_VOD,
    STREAM_OP_PREPARE_OTT_PLAY_LIVE,
    STREAM_OP_PREPARE_OTT_RECORD,
    STREAM_OP_PREPARE_OTT_PLAY_PREENCRYPTED_VOD,
    STREAM_OP_CONTENT_STREAMING, /* For Content streaming from Local storage to Network */
    STREAM_OP_TRANSCODE, /* For transcoding */
    STREAM_OP_LIVE_STREAMING_TO_VERTICAL_DEVICE, /* For Live streaming from Tuner to Network */
    STREAM_OP_LIVE_STREAMING_TO_HORIZONTAL_DEVICE, /* For Live streaming to horizontal device from Tuner to Network */
    STREAM_OP_STREAM_FROM_VERTICAL_DEVICE, /*For IPC where streaming is from network*/
    STREAM_OP_LIVE_USB_CAM  /*For USB CAM */
}CA_STREAM_OPERATION;

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
typedef struct
{
    uint8_t   control; /*each bits of control_word shall have a meaning as defined in DEMUX_SECT_FILTER_CW_*** */
    uint32_t  timeout; /*Timeout value*/
    uint8_t  value[SECT_FILTER_CONFIG_LENGTH]; /* Array of bytes that the section shall match when qualified with the value */
    uint8_t  mask[SECT_FILTER_CONFIG_LENGTH]; /* Array of bytes that the section shall match when qualified with the mask */
    uint8_t  mode[SECT_FILTER_CONFIG_LENGTH]; /* Mode of filtering positive/Negative Positive=0 negative=1*/
} SECTION_FILTER_REQ_PARAMS;
#endif
/* END_IRIS_DATA_PDT */

typedef struct
{
    /* UBYTE table_id; */
    TABLE_ID_COMBINATIONS sub_table_id_mask;
    struct
    {
        USHORT extension_1;
        USHORT extension_2;
        USHORT extension_3;
    } table_id_extensions;
    UBYTE table_id; /* placed at end of struct for better packing */

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
    /*Type of section filter request- Should be ACQUISITION_PARAMS_TYPE_SEC_FILT_PARAMS*/
    UBYTE   req_type;
    SECTION_FILTER_REQ_PARAMS filter_params;
#endif
/* END_IRIS_DATA_PDT */

} SUB_TABLE_ID;

typedef enum table_code
{
    WRITABLE_ACTIVE_FLASH,
    WRITABLE_INACTIVE_FLASH,
    WRITABLE_FLASH_SIZE,
    WP_ERASE_SECTOR,
    WP_PROGRAM_FLASH,
    WP_ERASE_INACTIVE,
    WP_FLASH_AUTHORISE,
    WP_IRD_TYPE,
    WP_IRD_CA_NUMBER,
    WP_SECURE_ADDR,
    WP_STB_BCA_ADDR,
    WP_TABLE_VERSION,
    WP_FLASH_DESCP,
    WP_BL2_FLASH_DESCP,
    WP_FLASH_DESC_FROM_VI
}TABLE_CODE;

/*
    The below enums have been added to allow the middleware to retrieve selected
    diagnostic values from CASM as required.  More can be added by simply
    adding a type to CA_ATTRIBUTE_TYPE, adding a case to CA_GetAttribute()
    and then setting the relevent field (which you added) in CA_ATTRIBUTE to
    the resulting diagnostic value

    The first user of this functionality is the SNMP agent.
*/

/* Possible diagnostic request values, add more as required */
typedef enum
{
    CA_CA_SYSTEM_ID,
    CA_SMART_CARD_STATUS,
    CA_SMART_CARD_ID,
    CA_SMART_CARD_ID_WITH_CHECK,
    CA_LAST_CALLBACK,
    CA_LAST_CALLBACK_STATUS,
    CA_SI_FILTERING,
    CA_API_VERSION,
    CA_RECEIVER_ID
} CA_ATTRIBUTE_TYPE;


struct receiver_id
{
        ULONG ca_receiver_id;
        UBYTE ca_receiver_id_check_digit;
};

/* Possible diagnostic result values, add more as required */
typedef union
{
    USHORT ca_system_id;                    /* CA_CA_SYSTEM_ID */
    UBYTE  ca_smart_card_status;            /* CA_SMART_CARD_STATUS */
    ULONG  ca_smart_card_id;                /* CA_SMART_CARD_ID */
    ULONG  ca_smart_card_id_with_check;     /* CA_SMART_CARD_ID_WITH_CHECK */
    struct tm ca_last_callback;             /* CA_LAST_CALLBACK */
    USHORT ca_last_callback_status;         /* CA_LAST_CALLBACK_STATUS */
    USHORT ca_si_filtering;                 /* CA_SI_FILTERING */
    USHORT ca_api_version;                  /* CA_API_VERSION */
    struct receiver_id ca_receiver_id_info;      /* CA_RECEIVER_ID */

} CA_ATTRIBUTE;

typedef struct sMd5Ctx
{
    /* number of _bits_ handled mod 2^64 */
    ULONG i[2];
    /* scratch buffer */
    ULONG buf[4];
    /* input buffer */
    UBYTE in[64];
} Md5Ctx;
typedef Md5Ctx * Md5CtxPtr;

/*********************************************************************
 *  CA -> Core structures and enums.
 ********************************************************************/

#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
typedef struct
{
    UBYTE   manufacturer_id;
    UBYTE   model_id;
    UBYTE   hardware_id;
    UBYTE   driver_version;
    USHORT  ird_core_version;
} RX_IDENTIFIER;
#endif

typedef struct
{
    ULONG software_version; /* most significant two bytes currently unused */
    ULONG download_flags;
#ifdef ENABLE_MGW_IPC_SW_DLD_SERVER_SUPPORT
    RX_IDENTIFIER receiver_id;
#endif
/*
 * composition of download_flags
 * bit(s)
  *  0..7 -  8 bit is treated as the component id.
  *  8    -  set if Core is to await acceptance from the user before commencing
  *          download operation. Requires application support. Currently
  *          applicable to both background and foreground type downloads.
  *          In foreground case, acceptance signalled when user switches IRD to
  *          stand-by (operating) mode. If clear, the download is to commence
  *          immediately.
  *  9    -  set if download priority is high. Not currently applicable to
  *          foreground type downloads.
  *  10..12 -  set if execution of the downloaded software is to commence
  *          immediately following completion of download operation. If clear,
  *          execution of new software is to wait until an explicit
  *          CORE_DownloadSwitch() instruction. Not applicable to foreground type
  *          downloads.
  *  13..20 - used to store download type
  *  21 -31 -Reserved - currently unused.
  */
 } BACKGROUND_DL;

#define COMPONENT_ID_MASK       (0xFF)  /*8 bits LSB carries component id*/

#define USER_ACCEPTANCE_BIT     (8)
#define HIGH_PRIORITY_BIT       (9)
#define SWITCH_COMPLETION_BIT   (10)
#define DOWNLOAD_TYPE_BIT       (13)

typedef BACKGROUND_DL FOREGROUND_DL; /* identical structures */

typedef union
{
    BACKGROUND_DL background;
    FOREGROUND_DL foreground;
} DOWNLOAD;

/* Ethernet Interface Status */
typedef enum
{
  ETH_NOT_CONNECTED,
  ETH_CONNECTED
}ETH_STATUS;

typedef enum
{
	RETPATH_CONNECT,
	RETPATH_SEND,
	RETPATH_RECEIVE,
	RETPATH_DISCONNECT
} RETURNPATH_OP_TYPE;

/* The return codes used internally by the callback module */
typedef enum cbs_status{
CBS_STATUS_OK = 0,
CBS_STATUS_FAIL,
CBS_CARRIER_DROPED_WITHOUT_DATA,
CBS_CARRIER_DROPED,
CBS_TIMEOUT_EXCEEDED,
CBS_FRAIMING_ERROR,
CBS_INVALID_PACKET,
CBS_INVALID_LRC,
CBS_INSUFFICIENT_PACKETS,
CBS_ACC_BUFFER_OVERFLOW,
CBS_MODEM_ACCESS_ERROR,
CBS_MODEM_RESET_ERROR,
CBS_MODEM_NO_CARRIER,
CBS_MODEM_NO_DIALTONE,
CBS_MODEM_BUSY,
CBS_MODEM_NO_ANSWER,
CBS_MODEM_DIAL_ERROR,
CBS_LOGIN_FAIL,
CBS_SEND_DATA_FAILURE,
CBS_GENERAL_ERROR,
/* extended callback errors */
CBS_INVALID_HANDLE,
CBS_INVALID_PROTOCOL,
CBS_LINK_INVALID,
CBS_LINK_IN_USE,
CBS_LINK_UNREGISTERED,
CBS_LINK_DOWN,
CBS_SECURITY,
CBS_PROTOCOL_ERROR,
CBS_HW_FAILURE,
CBS_SOCKET_INVALID,
CBS_SOCKET_IN_USE,
CBS_SOCKET_CONNECT_FAIL,
CBS_WRONG_STATE,
CBS_RECEIVE_DATA_FAILURE,
CBS_INITIALISED
} CBS_STATUS;

#define MAX_CA_ASSET_ID_LENGTH     (256)


typedef enum
{
    SESSION_TYPE_DATACAPTURE,
	/* ULive01931550 */
    SESSION_TYPE_OTT_DRM_LIVE,     /* For OTT DRM Live */
    SESSION_TYPE_OTT_CLEAR_LIVE,   /* For OTT clear Live */
    SESSION_TYPE_CA_LIVE,
    SESSION_TYPE_RECORD,
    SESSION_TYPE_DRM_RECORD,
    SESSION_TYPE_PLAYBACK,
    SESSION_TYPE_DRM_PLAYBACK,     /* For DRM Playback of DRM content from Local storage */
    SESSION_TYPE_VOD,              /* For OTT VOD - DRM and Clear cases handled with drm_protected flag */
    SESSION_TYPE_PLAYBACK_EXPORT,  /* For Recorded content streaming from Local storage to Network */
    SESSION_TYPE_LIVE_EXPORT,      /* For Live streaming from Tuner to Network */
    SESSION_TYPE_TRANSCODE,        /* For Transcoding from Local storage to Local storage */
    SESSION_TYPE_TRANSCODE_EXPORT, /* For Transcoded content streaming from Local storage to Network */
    SESSION_TYPE_DRM_TRANSCODE,        /* For Transcoding - Recorded Content to be transcoded and stored into a local storage */
    SESSION_TYPE_IMPORT,
    SESSION_TYPE_UNDEFINED
}VG_SESSION_TYPE;

/* Secure session ID related */
typedef enum
{
    CA_VG_SESSION_ID_UNDEFINED, /* Session identifier is not provided. This value is considered as invalid for session identifier type field */
    CA_VG_SESSION_ID_SSID,      /* Session is identified by its 4byte secure session ID (SSID) */
    CA_VG_SESSION_ID_TYPE,      /* Session is identified by its type. Types are defined in enum CA_SESSION_ID_TYPE_VALUES */
    CA_VG_SESSION_ID_PEER_URL   /* Session is identified by peer URL */
}CA_SESSION_ID_TYPE;


typedef enum
{
    CA_VG_SESSION_ID_TYPE_DEFAULT
}CA_SESSION_ID_TYPE_VALUES;


typedef struct _ca_session_id_type_value_
{
    CA_SESSION_ID_TYPE_VALUES sessionIDTypeValue;
}CA_SESSION_ID_TYPE_VALUE;

typedef struct _ca_session_peer_url_
{
    ULONG urlLength;
    UBYTE *p_peerUrl;
}CA_SESSION_PEER_URL;

typedef struct _ca_secure_session_id_
{
    CA_SESSION_ID_TYPE secureSessionIdType;

    union
    {
        ULONG sessionId;
        CA_SESSION_ID_TYPE_VALUE sessionIdTypeVal;
        CA_SESSION_PEER_URL sessionPeerUrl;
    }secureSessionIdValue;
}CA_SECURE_SESSION_ID;


typedef struct _operation_info_ {
    UBYTE operation_type;
    UBYTE sourceType;
    UBYTE targetType;
    UBYTE srcProtectionType;
    UBYTE targetProtectionType;
}OPERATION_INFO;

typedef enum _drm_protection_type {
	VG_DRM_PROTECTION,
	PLAYREADY_DRM_PROTECTION,
	UNKOWN_DRM_PROTECTION
} DRM_PROTECTION_TYPE;

typedef struct _drm_session_info_
{
    void * assetId_tag;
    void * drm_token_tag;
    USHORT drm_token_len;
    USHORT assetId_len;
    BOOLEAN drm_protected;
    DRM_PROTECTION_TYPE drm_protection_type;
    BOOLEAN is_abr_session_man_enabled;

}DRM_SESSION_INFO;

typedef struct _session_info_
{
    ULONG xconnection;
    ULONG sharing_xconnection;          /* for demux sharing. */
    VG_SESSION_TYPE sessionType;
    SERVICE_REF service_info;
    CA_SECURE_SESSION_ID secureSessionId;
    DRM_SESSION_INFO drm_session_info;
    UBYTE flags; /* contains either rec or pb information */
}SESSION_INFO;

#define MAX_OFP_TEXT_LENGTH 9
#define OFP_REGION_DATA_LENGTH 11

#define OFP_SOURCE_NONE    (0)
#define OFP_SOURCE_EMM     (1)
#define OFP_SOURCE_ECM     (2)

/* BEGIN_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
/* PURPOSE: To configure ECM and EMM PID when descrambler in SWTSP PLAY CHAIN */
#if defined(FEATURE_DAI_SDK_SWTSP) || defined(IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN)
#define SWTSP_CA_PID_TYPE_EMM         (1)
#define SWTSP_CA_PID_TYPE_AUDIO_ECM   (2)
#define SWTSP_CA_PID_TYPE_VIDEO_ECM   (3)
#endif
/* END_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */

typedef struct _overt_finger_print_info_
{
    UBYTE ofp_source;                           /* OFP From ECM/EMM, not to store in recording,
                                                 * will be sent to IP Client to decide FP Display priority */
    UBYTE ofp_active;                           /* Finger Print 0 - Off, 1 - on */
    UBYTE region_data[OFP_REGION_DATA_LENGTH];  /* Finger Print Degion Data */
    UBYTE text_length;                          /* Finger Print Text Length */
    UBYTE text[MAX_OFP_TEXT_LENGTH];            /* Finger Print Text */
}OVERT_FINGER_PRINT_INFO;

void CORE_OvertFingerPrintData(ULONG xconnection, OVERT_FINGER_PRINT_INFO* ofp_info);
void CA_OvertFingerPrintData(ULONG xconnection, OVERT_FINGER_PRINT_INFO* ofp_info);


#define MAX_SERV_STR_LEN        (128)   /* Length of the server name str */
#define MAX_PORT_STR_LEN        (6)     /* Length of the port str */

typedef enum sac_status
{
    SAC_STATUS_OK,                             /*STB is registered successfully with Head-end*/
    SAC_STATUS_USER_CREDENTIALS_ERROR,         /*User credentials are not setup in the head-end*/
    SAC_STATUS_COMMUNICATION_ERROR,            /*STB isn't able to connect to secure gateway*/
    SAC_STATUS_INVALID_CREDENTIALS_ERROR,      /*STB chipId not understood by head-end*/
    SAC_STATUS_SECURITY_ERROR,                 /*Head-end doesn't understand the STB identity*/
    SAC_STATUS_DEVICE_PROBLEM_ERROR,           /*There is an internal device problem*/
    SAC_STATUS_NUM_OF_DEVICES_EXCEED_ERROR,    /*The limit for the maximum number of devices associated within a domain has been reached*/
    SAC_STATUS_SERVER_ERROR,                   /*DRM can't get it's information from server because of server error*/
    SAC_STATUS_DOWN,                           /*SAC is down because of network connection*/
    SAC_STATUS_SECURITY_DEVICE_ERROR,          /*ULive01929774: Security Device Error*/
    SAC_STATUS_SERVER_TIMEOUT_ERROR,           /*ULive01929774: Server Timeout error*/
    SAC_STATUS_OUT_OF_RESOURCES,               /*ULive01952785*/
    SAC_STATUS_SERVER_BUSY,                    /*ULive01952785*/
    SAC_STATUS_CHECK_ACTIVATION,               /*ULive01952785*/
    SAC_STATUS_UNKNOWN_ERROR                   /*Other error types which application is not interested in*/
}SAC_STATUS;

#ifdef ENABLE_DRMSAC_SUPPORT

/** @brief DRM license info. */
typedef struct ca_drm_license_info
{
    UBYTE   *p_license_body;
    ULONG   license_body_length;
    UBYTE   *p_transcoding_license; /*This is used only during resume of transcoding of partially transcoded content on disk*/
    ULONG   transcoding_license_body_length; /*Used to set the license of partially transcoded content*/
    UBYTE   *p_sublicense_index;
    ULONG   sublicense_index_length; /* IN, OUT - specifies the allocated size for the index array on entrance and the actual data size upon return */
    ULONG   expiration_date;
    BOOLEAN    is_transcode_resume;
}CA_DRM_LICENSE_INFO;

typedef struct _ca_drm_license_data_len
{
    ULONG drm_license_blob_len;
    ULONG drm_sub_license_index_len;
}CA_DRM_LICENSE_DATA_LEN;


typedef struct ca_sgw_server_information_ex
{
    UBYTE   server[MAX_SERV_STR_LEN];                   /* SGW IP-address, whatever in Client.h */
    UBYTE   port[MAX_PORT_STR_LEN];                       /* Port on which the server will communicate */
}CA_SGW_SERVER_INFORMATION_EX;


void CORE_NotifyDRMLicenseStatus(ULONG xconnection, ULONG drm_license_status);

/* New function to inform both CA and DRM viewing problems to CORE, CORE_NotifyDRMLicenseStatus function to be removed. */
void CORE_NotifyCADRMViewingProblem(ULONG xconnection, ULONG ca_viewing_problem, ULONG drm_license_status);

void CA_SetSGWURI(CA_SGW_SERVER_INFORMATION_EX *ca_sgw_ino);
void CORE_NotifySACStatus(SAC_STATUS sac_status);
USHORT CORE_GetLicenseDataLength(ULONG xconnection, CA_DRM_LICENSE_DATA_LEN *p_length);
USHORT CORE_GetLicenseData(ULONG xconnection, CA_DRM_LICENSE_INFO *p_license_info);

#ifdef ENABLE_FACTORY_CARD_STREAMING_SUPPORT
BOOLEAN CA_IsSAC4ValidationRequired(void);
#endif /* ENABLE_FACTORY_CARD_STREAMING_SUPPORT */

#ifdef ENABLE_PROXIMITY_SUPPORT
void CA_UPNPFrameworkInitialized(void);
#endif /* ENABLE_PROXIMITY_SUPPORT */
#endif /*ENABLE_DRMSAC_SUPPORT*/


typedef struct _cadrm_auth_status
{
    ULONG   ca_authstatus;
    ULONG   drm_authstatus;
}CADRM_AUTH_STATUS;

typedef int (*CA_NOTIFY_APP_EVENT_FUNC) (ULONG event_id, UBYTE *payload);
typedef void (*MW_NOTIFY_TIME_AVAILABLE_FUNC)(const NDS_TIME *nds_time);

void CA_NotifySGWInfoUpdate(void);

void CaInfo(const char *msg_str, ...);

ULONG GetReceiverID(void);

/*********************************************************************
 *  CA -> Core functions.
 ********************************************************************/
void CORE_CaStartDecoding(TAG connection, USHORT elementary_pid);
void CORE_CaStopDecoding(TAG connection, USHORT elementary_pid);
/*CQ1275635-Context based xconnection -Core and CASM changes for PIP-WP2*/
UBYTE *CORE_LockSISubTable(HANDLE subtable_tag);
void CORE_UnlockSISubTable(HANDLE subtable_tag);
UBYTE *CORE_NextSISubTableSection(HANDLE subtable_tag);

void   CORE_DisableSISubTable(HANDLE handle);
HANDLE CORE_EnableSISubTable(TAG connection, USHORT PID, const SUB_TABLE_ID *sub_table_id,
void (*FnSTAvailable)(HANDLE context));
extern USHORT CORE_GetNdsPdtPid(void);
UBYTE CORE_GetFrameTime( void );

/* BEGIN_IRIS_DATA_PDT */
/* PURPOSE: Support for IRIS private section tables 'TMS' and 'SCTE35' filtering */
#if defined(ENABLE_DAI_PDT_SUPPORT) || defined(IRIS_DATA_PDT)
HANDLE CORE_EnableSISubTableBySectFiltParams(ULONG xconn,
                                                    USHORT PID,
                                                    USHORT tableID,
                                                    SECTION_FILTER_REQ_PARAMS *sect_filt_params,
                                                    PROCESS_SECTION_DATA processSectionsdataClbk);
HANDLE CORE_GetNormalizedRequestHandle(HANDLE hSectionRequest);
USHORT CORE_FreeSubtableSections(HANDLE hSectionRequest);
#endif
/* END_IRIS_DATA_PDT */

/* BEGIN_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */
/* PURPOSE: To configure ECM and EMM PID when descrambler in SWTSP PLAY CHAIN */
#if defined(FEATURE_DAI_SDK_SWTSP) || defined(IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN)
void CORE_CaSwtspConfigureCAPid (TAG connection, USHORT ca_pid, USHORT ca_pid_type);
#endif
/* END_IRIS_LIVE_SWTSP_DESCR_PLAY_CHAIN */

/*******************************************************************************
 *
 *  Function Name : OOB_RequestFecm
 *  Description   : Requests FECM through out of band
 *
 *  Parameters    : [In] DVB_EVENT_REF *event_ref
 *                  [In] USHORT cas_id
 *                  [Out] ULONG *req_id
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
ULONG OOB_RequestFecm(DVB_EVENT_REF *event_ref, USHORT cas_id, ULONG *req_id);

#ifdef IP_CMDC_LINEAR_OFFERS
/******************************************************************************
 *
 *  Function Name : Util_RequestFecmRmd
 *
 *  Description   : This function is responsible for initiating fecm request.
 *
 *  Parameters    : [In] DVB_EVENT_REF *event_ref
 *                  [Out] ULONG *req_id        unique id generated for each fecm request
 *
 *  Changes       :
 *  Returns       : status
 *
 ******************************************************************************/
ULONG Util_RequestFecmRmd(DVB_EVENT_REF *event_ref, ULONG *req_id);

/******************************************************************************
 *
 *  Function Name : Util_DisableFecm
 *
 *  Description   : This function is responsible for disabling/destroying fecm request.
 *
 *  Parameters    : [In] ULONG req_id
 *
 *  Changes       :
 *  Returns       : OK on success and NOT_OK on failure
 *
 ******************************************************************************/
ULONG Util_DisableFecm(ULONG req_id);
#endif

/* mw_dld.c */
int    CORE_DownloadSoftware(const DOWNLOAD *download);
int    CORE_SwitchSoftware(ULONG software_version); /* background download switch */
/* mw_fprnt.c */
TAG    CORE_DisplayBitmap(USHORT x, USHORT y, const UBYTE *bitmap);
void   CORE_ClearBitmap(TAG);
int    CORE_GetCurrentTime(struct tm *ansi_time);
int    CORE_GetLocalTime(struct tm *ansi_time);
int    CORE_GetCurrentTimeSince1970(ULONG *p_current_time);

HANDLE CORE_SetAlarm(ULONG delay, void (*AlarmCallback)(HANDLE));
void   CORE_CancelAlarm(HANDLE handle);

/* fprnt.c */
BOOLEAN CORE_IsInteractiveAppRunning(void);
BOOLEAN CORE_IsHiPriorityFPActive(void);
/*CQ:863468*/
BOOLEAN CORE_IsFullScreenOSD(void);

/* CiCa.c and caconfig.c */
BOOLEAN CORE_IsCardRequiredForCAM(void);

USHORT  CORE_GuiDisplayGraphicObject(TAG go_tag);
USHORT  CORE_GuiRemoveGraphicObject(TAG go_tag);
void   *CORE_GuiGetGraphicObjectMemory(TAG go_tag);
void    CORE_GuiAddSimpleGraphicObjectToListFromParms(TAG * object, USHORT * parms,
                                        BOOLEAN fp_scroll, FP_ANIM_PROPS * fp_scroll_props);

/* mw_mem.c */
HANDLE CORE_MAlloc(ULONG num_bytes);
void   CORE_MFree(const HANDLE  handle);
HANDLE CORE_MLock(const HANDLE handle);
void   CORE_MUnlock(const HANDLE handle);
HANDLE CORE_NVMAlloc(USHORT size_to_allocate, UBYTE nvm_id);
void   CORE_NVMFree(const HANDLE handle);
int    CORE_NVMRead(void *destination_buffer, HANDLE handle, USHORT offset, USHORT bytes_to_copy);
int    CORE_NVMWrite(HANDLE handle, USHORT offset, USHORT bytes_to_copy, void *source_buffer);

int    CORE_PostApplicationEvent(ULONG event, void *payload, int payload_length);

UBYTE *CORE_GetWpFlashAddr(TABLE_CODE flash_code);

/* the following to be resolved in Core => late early-binding?? */
extern HDI_STATUS (* const CORE_HDISetRS232BaudRate)(LOW_SPEED_BAUD_RATES baud_rate);
extern HDI_STATUS (* const CORE_HDISetRS232FlowControl)(FLOW_CONTROL_METHODS flow_control);
extern HDI_STATUS (* const CORE_HDIRequestRS232Tx)(UBYTE *buffer_p, USHORT num_bytes, TAG request_tag, UBYTE event_qualifier);

extern HDI_STATUS (* const CORE_HDISetAntiTapingParams)(ANTI_TAPING_PARAMS *anti_taping_p);
extern HDI_STATUS (* const CORE_HDIPreventTaping)(BOOLEAN taping_prevented);
extern HDI_STATUS (* const CORE_HDIGetVideoStatus)(VIDEO_STATUS *v_status_p);

void CORE_SetCciData(ULONG x_connection, UBYTE cci_byte);
void CORE_SetCAToDRMExport(TAG xconnection, UBYTE ca_to_drm_export);

void CORE_InitialiseAntiTaping(void);
void CORE_ConfigureMacrovisionV6(UBYTE length, UBYTE *data);
void CORE_ConfigureMacrovisionV7(UBYTE length, UBYTE *data);
HDI_STATUS CORE_SetMacrovisionAntiTaping(TAG xconnection, BOOLEAN taping_prevented);
/* ULive01492115 : CLONE of 1462239: [TVB] HDCP enable via CW status */
void CORE_SetCopyProtection(TAG xconnection,
                                  BOOLEAN hdcp_info,
                                  BOOLEAN image_constrain_info);

/******************************************************************************
 *
 *  Function Name : CORE_RegisterNotifyTimeAvailable
 *  Description   : Registers the function callback and
 *                  notify the time when available.
 *
 *  Parameters    : MW_NOTIFY_TIME_AVAILABLE_FUNC time_callback_fn.
 *
 *  Changes       :
 *  Returns       : USHORT
 *
 ******************************************************************************/
USHORT CORE_RegisterNotifyTimeAvailable(MW_NOTIFY_TIME_AVAILABLE_FUNC time_callback_fn);

/*********************************************************************
 *  Core -> CA functions.
 ********************************************************************/
/* init.c */
int    CA_Initialise(ULONG core_version, ULONG *ca_version);
void   CA_RunVerifier(void);
void   CA_SetOperatingMode(OPERATING_MODES operating_mode);
void   CA_SetUnfreezeMode(TAG connection); /* Will be called while Xconn destroy */
void   CA_NewInteractiveState(BOOLEAN state);
void   CA_CIEnableStatus(BOOLEAN state);
void   CA_NewFullScreenState(BOOLEAN state); /* CQ795489 */
void CA_GetCaDrmAuthStatus(ULONG xconnection,CADRM_AUTH_STATUS *auth_status);


/* mem.c */
USHORT CA_RequestEraseNvramArea(void);

/* mpeg_dvb.c */
/* temp */
int CA_EnableService(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
#ifdef ENABLE_IP_ABR_SCRAMBLED
int CA_EnableServiceOTT(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
#endif /*ENABLE_IP_ABR_SCRAMBLED*/

#ifdef VG_SESSION_SUPPORT
void CA_CloseSession (ULONG xconnection);
void  CA_OpenSession (SESSION_INFO *session_info);
void CA_ProcessCATTable(HANDLE handle);
void CORE_SetVBIData(TAG xconnection, UBYTE aps, UBYTE cgms);
void CA_UpdateLicenseData (ULONG xconnection);
#endif /* VG_SESSION_SUPPORT */

#if defined(VG_SESSION_SUPPORT) || defined(ENABLE_DAI_PDT_SUPPORT)
ULONG CORE_GetXconnectionBySubTableHandle (HANDLE subtable_tag);
#endif /*VG_SESSION_SUPPORT || ENABLE_DAI_PDT_SUPPORT*/

void CORE_DRMLicenseAcquired(ULONG xconnection, void* license_identifier_tag);
#ifdef ENABLE_DRM_ABR
int DRM_EnableServiceOTT(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
#endif /* ENABLE_DRM_ABR */

#ifdef ENABLE_USBCAM_SUPPORT
int CA_EnableServiceUsbCam(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
#endif

int CA_EnableServiceVOD(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
int CA_GetPurchaseDataBundle(TAG connection, const DVB_EVENT_REF *event_ref);
SERVICE_REF * GetXconnServiceReference(TAG connection);
void SetServiceBitmapRecords(USHORT number_of_service_bitmap_blocks,
                             USHORT service_bitmap_block_record_length);


/*For the EMM Reception Problem after IP to satellite Mode*/
void CA_ForceDisableAndEnableCAT(void);

int CA_EnableServiceContentStreaming(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);

int CA_EnableServiceDRMContentStreaming(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);

int CA_EnableServiceDRMTranscoding(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);

int CA_EnableServiceTranscode(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
int CA_EnableStreamToVerticalDevice(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
int CA_EnableLiveStreamToHorizontalDevice(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
int CA_EnableLiveService(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
int CA_EnableServicePlayback(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
int CA_EnableServiceRecord(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);

int CA_EnableStreamFromVerticalDevice(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
#ifdef ENABLE_PVR_WITH_DRM
int CA_EnableServicePlayDRMContent(TAG connection, TAG shared_xconnection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
#endif
int CA_DisableService(TAG connection);

void CA_Enable_CAT(ULONG xconn);
void CA_Disable_CAT(ULONG xconn);

void  CA_BitmapRemoved(TAG);
void *CA_GetAttribute(CA_ATTRIBUTE_TYPE attribute_type, CA_ATTRIBUTE *attribute);
USHORT CORE_GetReportBackDiagStatus(USHORT		prev_status,
							RETURNPATH_OP_TYPE	rp_op_type,
							CBS_STATUS 			rp_op_status);


void CA_NotifyN3T009Event (CA_NOTIFY_APP_EVENT_FUNC caN3NotifyEvent);

void CA_GetCurrencyCode( USHORT *currency_code );

void CA_GetFormattedPriceString( ULONG price, UBYTE* price_string, USHORT *price_length );

/* IBIP related CASM APIs */
USHORT CORE_MDStatus(ULONG x_connection, int status);

USHORT CA_MDReceptionStart(ULONG x_connection, UBYTE *descriptors_blob_input, ULONG descriptors_blob_input_length);

USHORT CA_SetPlayPosition(ULONG x_connection, ULONG position, int speed);

USHORT CA_MDReceptionEnd(ULONG x_connection);

USHORT CA_PrepareTicket (ULONG ticket_handle, UBYTE *descriptors_blob_input, int descriptors_blob_input_length,
                                                                                        UBYTE *descriptors_blob_output, USHORT *descriptors_blob_output_length, int blocking_option);

USHORT CORE_ResponseToPrepareTicket (ULONG ticket_handle ,UBYTE *response_blob_descriptors, int *response_blob_descriptors_length);

void CA_SetEMMReception( ULONG xconnection, UBYTE *url);

void CORE_ReadyToPlay(ULONG xconnection);

void CA_RecmArrived(UBYTE *recm_buffer, USHORT recm_buffer_size, UBYTE recm_parity_byte, USHORT recm_pid);



ETH_STATUS CORE_GetEthernetInterfaceStatus(void);

USHORT CORE_EthernetDisconnect(void);

USHORT CORE_EthernetConnect(BYTE *username, BYTE *password, UBYTE *phone_no,  USHORT *modem_link_status);

void CORE_PurchaseDataBundle(USHORT event_id,USHORT service_id,USHORT transport_stream_id,USHORT original_network_id,UBYTE *purchase_bundle, TAG xconnection);

void CORE_HandleDataToIrd (UBYTE* buffer, LONG length);

#if CORE >= 40
USHORT CORE_GetTunerUsed(ULONG xconnection, DEVICE_NO *tuner_no);
ULONG CORE_GetGlobalSIConnection(void);
#endif

#ifdef BISS_SUPPORT
USHORT CORE_SetEncryptionMode(ULONG connection);
#endif /* BISS_SUPPORT */


ULONG CORE_GetDefaultDecXconn(void);

void CA_GetFprintDatainString(OVERT_FINGER_PRINT_INFO * ofp_info, char * dest_string);




/*******************************************************************************
 *
 *  Function Name : CA_IssueSmartCardCommand
 *  Description   : This function acts as a wrapper to verifier API CaApi_IssueSmartCardCommand()
 *                      which issue a command to the smart card.
 *
 *  Parameters    : [in]TAG data_to_card :- pointer to the data to be sent to card
 *                       [in]LONG data_to_card_length : -Length (in bytes) of data to be transferred to the card.
 *                       [in/out]TAG data_from_card :- pointer to the data to be received from card
 *                       [in/out]data_from_card_length :- size of buffer allocated to receive data from the card.
 *                                                                     when card returns data this will be actual length of data received
 *                       [in]data_direction :- This parameter indicates the direction of the data transfer
 *                                                    0: Read data from card.
 *                                                    1: Send data to card.
 *                       [in]timeout - Timeout value for smart card command in milliseconds.
 *  Returns       : OK - success
 *                     CARD_ERROR - failure
 *
 ******************************************************************************/

USHORT CA_IssueSmartCardCommand(TAG data_to_card, LONG data_to_card_length, TAG data_from_card,
                                                                      LONG *data_from_card_length, UBYTE data_direction, LONG timeout);


/* Baby Bear NCP (Network Control Protocol) message */
#define MAX_NCP_DATA_LENGTH     (63)
/* message payload structure for EV_NCP_MESSAGE event to APP */
typedef struct pl_ncp_message
{
    UBYTE ncp_data[MAX_NCP_DATA_LENGTH];
} PL_NCP_MESSAGE;

/* Bitmaps temporarily here until moved into api3.5 */
typedef struct
{
    UBYTE signature[3]; /* 'N', 'D', 'S' */
    UBYTE version; /* 0x01 */
    UBYTE width[2]; /* {MSB, LSB} */
    UBYTE height[2]; /* {MSB, LSB} */
    UBYTE flags; /* Lower nibble is used to inform color depth, and upper nibble for birmap property */
/*
    bits 76543210
         AABCDDEE

    key  AA- aspect ratio, B- run-length encoded, C- RGB/YUV
         DD- colour res. of colour table, EE- bits per pixel
*/
    UBYTE background[1]; /* index into col. table, run length compressed only */
    UBYTE align_unused[2];/* This is a temporary fix to work around a MIPS drivers
                             bug where a word read from an unaligned address of
                             the palette passed to HDICreateOSDArea causes an
                             address exception and crash. */
    UBYTE colour_table[16 * sizeof(OSDYUVCOLOUR)]; /* two colour palette */
} NDS_BITMAP_HEADER;

/*  Declarations for MD5 Functions */

void CORE_Md5Init (void* contextPtr);
void CORE_Md5Update (void* contextPtr, UBYTE* inBufPtr, LONG inLen, ULONG offset);
void CORE_Md5Final (UBYTE* digestPtr, void * contextPtr);
void CasmYMDToMjd ( USHORT *local_mjd, USHORT year, UBYTE month, UBYTE day );
void ParsePMTOnSmartCardInsertion(void);
void UpdateSubscriptionStatus(void);
void DisableCaStatusEvents(void);
void EnableCaStatusEvents(void);
/*CQ1501149-CLONE of 1493527: Enhancement of 10+ audio and 10+ subtitle support in Core*/
void CORE_SetMaxEcmComponentsToSvm(int max_components);


typedef struct ca_cgms_data
{
    UBYTE epgCGMS;
    BOOLEAN bConstrainAnalogComponentImage;
} CA_CGMS_DATA;

typedef enum ca_display_resolution
{
    CA_RESOLUTION_SD_ONLY = 0,   /* Only SD output is active */
    CA_RESOLUTION_480i,          /* SD & Component outputs active */
    CA_RESOLUTION_480p,          /* SD & Component outputs active */
    CA_RESOLUTION_576i,          /* SD & Component outputs active */
    CA_RESOLUTION_576p,          /* SD & Component outputs active */
    CA_RESOLUTION_720p,          /* SD & Component outputs active */
    CA_RESOLUTION_1080i          /* SD & Component outputs active */
 } CA_DISPLAY_RESOLUTION;


/* Data To Ird Action types */
#define MACROVISION_DATA_V6  (0x01)
#define MACROVISION_DATA_V7  (0x02)
#define NCP_MESSAGE          (0x06)
#ifdef CI_SUPPORT
#define CIM_CONTROL          (0x12)
#endif /*CI_SUPPORT*/
#define AMS_MESSAGE          (0x10)

#ifdef AMS_30_SUPPORTED
#define AMS_CALLBACK_MESSAGE  (0x15)
#endif /* AMS_30_SUPPORTED */
#define UNSIGNED_REMOTE_DELETE	(0x13)
#define SIGNED_REMOTE_DELETE   	(0x14)
#define NAME_RESOLUTION			(0x90)

#define TARGETTED_ADVTERTISING_PROFILE (0x93)

typedef struct _DATA_TO_IRD_PAYLOAD
{
    HANDLE buffer_handle;
    int length;

} DATA_TO_IRD_PAYLOAD;

/*declarations relating to OTT scarambled support*/
#if defined (ENABLE_IP_ABR_SCRAMBLED) || defined (ENABLE_DEMUX_SHARING)

typedef struct _ca_pl_session_create_
{
    TAG  connection;
    TAG  shared_xconnection;
    UBYTE session_type;

}CA_PL_SESSION_CREATE;

typedef struct _ca_pl_session_destroy_
{
    TAG  connection;
}CA_PL_SESSION_DESTROY;

typedef void (*ECM_DATA_FREE_CB)(void** ecm_data_tag);

typedef struct _ca_pl_ecm_data_
{
    TAG  xconnection;
    UBYTE* ecm_data;
    ULONG ecm_data_len;
	UBYTE ecm_buffer_mask;
	ECM_DATA_FREE_CB ecm_data_free_cb;
    BOOLEAN request_control_word_status;
}CA_PL_ECM_DATA;

void CA_StartSession(TAG  connection, TAG  shared_xconnection, UBYTE session_type);

void CA_EndCASession(TAG  connection);
USHORT CA_HandlePrivateECMData(TAG  xconnection , UBYTE* ecm_data ,
                               ULONG ecm_data_len,UBYTE buffer_mask,
                               ECM_DATA_FREE_CB ecm_data_free_cb,
                               BOOLEAN request_control_word_status);

#endif /*ENABLE_IP_ABR_SCRAMBLED | ENABLE_DEMUX_SHARING */

#ifdef ENABLE_MS_SMOOTH_STREAMING
USHORT VGDRM_Support_SetCustomData (const UBYTE *custom_data, ULONG size);
#endif

USHORT VGDRM_Support_GetActivationState(UBYTE *activation_state);

USHORT VGDRM_Support_GetActiveServices(ULONG *active_services);

#ifdef PULL_EMM
GCA_STATUS RequestPurchasePullEMM(ULONG offer_id);
#endif
void CORE_HandleRebootEMM(void);

void CORE_SetVGDRMTimeToRTC(time_t drm_epoch_time);

#ifdef ENABLE_MEDIA_GATEWAY_CLIENT
void CA_SetGatewayToClientCADRMViewingStatus(PL_GATEWAY_CLIENT_CADRM_VIEWING_STATUS *viewing_status);
void SendGatewayToClientCADRMViewingStatusToApp(void *payload);
#endif

#endif /* #ifndef _CA_CORE_H */

#ifdef COVERT_FP_EX
void CA_UpdateInputResolution(void);
#endif

int CA_EnableCovertFP(BOOLEAN enable);

int CA_EnableOvertFP(BOOLEAN enable);

void CA_FPResolutionUpdate(void);

#if defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT)
void CORE_SetUnknownCAS(ULONG connection);
BOOLEAN CheckUsbCamPresence (void);
HDI_STATUS UsbCamInit(void);
HDI_STATUS UsbCamUnInit(void);
void CA_SearchForNonNDSCaEcmPid(const UBYTE *p_descriptor, USHORT descriptors_length, 
               USHORT *count_unknown_CAsysID,USHORT *ecm_pid);
void  CA_GetEMMPidsForUsbCam(USHORT *emm_pid, USHORT *num_pids);
#endif /* defined (CI_SUPPORT) && defined (ENABLE_USBCAM_SUPPORT) */

