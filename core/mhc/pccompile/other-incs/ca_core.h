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

#include <time.h>
#include "hditype.h" /* type defines HDI_STATUS */

#ifdef STBS
#include "extime.h"
#endif

/* temp includes for HDI function pointers */
#include "hdirs232.h"
#include "hdivideo.h"

/* CASM interface task definitions */
#define CASM_TASK                                 (0x0D)
#if CORE >= 40
#define CASM_PRIORITY                             (128)
#define CASM_TASK_STACK_SIZE                      (8192)
#else
#define CASM_PRIORITY                             (16)
#define CASM_TASK_STACK_SIZE                      (3072)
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

/*
 * STARTUP_XCONNECTION used to enable CAT at startup (after having tuned to
 * manual entry point and where a real x-connection is not available.
 */
#if CORE >= 40
#define STARTUP_XCONNECTION 0x00000001
#else /* e.g. Core 3.1 cannot use non-zero connections i.e always NULL */
#define STARTUP_XCONNECTION NULL
#endif

/* Use for token parameter in GetPrice() to acquire price format only*/
#define INVALID_TOKEN               (0xFFFF)
#define TOKEN_MATCH_OK              OK
#define TOKEN_NOT_IN_CURRENCY_TABLE (0x0002)
#define SPECIFIC_PRICE_DESCRIPTOR_NOT_AVAILABLE (0x0003)

#define HANDLE_CMP(A, B)    (((int)A ^ (int)B) >> 8)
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

/*********************************************************************
 *  Core -> CA structures and enums.
 ********************************************************************/

typedef TAG HANDLE;

typedef TAG CONTEXT;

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
    WP_FLASH_DESCP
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
typedef struct
{
    ULONG software_version; /* most significant two bytes currently unused */
    ULONG download_flags;
/*
 * composition of download_flags
 * bit(s)
 *  0..4 -  5 bit version id of Code Download sub-table, also referred to as
 *          download_version_number in NDS documentation. Only applicable to
 *          background type downloads, i.e. not used in foreground case.
 *  5    -  set if Core is to await acceptance from the user before commencing
 *          download operation. Requires application support. Currently
 *          applicable to both background and foreground type downloads.
 *          In foreground case, acceptance signalled when user switches IRD to
 *          stand-by (operating) mode. If clear, the download is to commence
 *          immediately.
 *  6    -  set if download priority is high. Not currently applicable to
 *          foreground type downloads.
 *  7    -  set if execution of the downloaded software is to commence
 *          immediately following completion of download operation. If clear,
 *          execution of new software is to wait until an explicit
 *          CORE_DownloadSwitch() instruction. Not applicable to foreground type
 *          downloads.
 *  8..15 - used to store download type
 *  16 -31 -Reserved - currently unused.
 */
} BACKGROUND_DL;

#define USER_ACCEPTANCE_BIT     (5)
#define HIGH_PRIORITY_BIT       (6)
#define SWITCH_COMPLETION_BIT   (7)
#define DOWNLOAD_TYPE_BIT       (10)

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

typedef int (*CA_NOTIFY_APP_EVENT_FUNC) (ULONG event_id, UBYTE *payload);
typedef void (*MW_NOTIFY_TIME_AVAILABLE_FUNC)(const NDS_TIME *nds_time);

ULONG GetReceiverID(void);

/*********************************************************************
 *  CA -> Core functions.
 ********************************************************************/
void CORE_CaStartDecoding(TAG connection, USHORT elementary_pid);
void CORE_CaStopDecoding(TAG connection, USHORT elementary_pid);
UBYTE *CORE_LockSISubTable(CONTEXT subtable_tag);
void CORE_UnlockSISubTable(CONTEXT subtable_tag);
UBYTE *CORE_NextSISubTableSection(CONTEXT subtable_tag);

void   CORE_DisableSISubTable(HANDLE handle);
HANDLE CORE_EnableSISubTable(TAG connection, USHORT PID, const SUB_TABLE_ID *sub_table_id,
    void (*FnSTAvailable)(CONTEXT context));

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

/* CiCa.c and caconfig.c */
BOOLEAN CORE_IsCardRequiredForCAM(void);

USHORT  CORE_GuiDisplayGraphicObject(TAG go_tag);
USHORT  CORE_GuiRemoveGraphicObject(TAG go_tag);
void   *CORE_GuiGetGraphicObjectMemory(TAG go_tag);
void    CORE_GuiAddSimpleGraphicObjectToListFromParms(TAG * object, USHORT * parms);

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

void CORE_InitialiseAntiTaping(void);
void CORE_ConfigureMacrovisionV6(UBYTE length, UBYTE *data);
void CORE_ConfigureMacrovisionV7(UBYTE length, UBYTE *data);
HDI_STATUS CORE_SetMacrovisionAntiTaping(TAG xconnection, BOOLEAN taping_prevented);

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
void   CA_NewInteractiveState(BOOLEAN state);
void   CA_CIEnableStatus(BOOLEAN state);


/* mpeg_dvb.c */
/* temp */
int CA_EnableService(TAG connection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
int CA_EnableServiceVOD(TAG connection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
/*For the EMM Reception Problem after IP to satellite Mode*/
void CA_ForceDisableAndEnableCAT(void);

int CA_EnableLiveService(TAG connection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
int CA_EnableServicePlayback(TAG connection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
int CA_EnableServiceRecord(TAG connection, const SERVICE_REF *service_ref,
    USHORT elementary_pids[]);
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
void CheckValidCaDescriptorForLive();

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

#endif /* #ifndef _CA_CORE_H */

