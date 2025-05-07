/*****************************************************************************
*  Copyright (c) 2003  : NDS
*
*  P R O P R I E T A R Y        C O N F I D E N T I A L
*
*  The copyright of this document is vested in NDS Ltd. without
*  whose prior written permission its contents must not be published,adapted
*  or reproduced in any form or disclosed or issued to any third party.
******************************************************************************
*
*  Project Name        :
*  Task/Module Name    :  Core AMS interface.
*  File Name           :  ams.h
*  Author              :  John Pocock
*  Originated          :  21-10-2005
*
*  Description         :  AMS ...
*                      :
*
******************************************************************************
*
*  Last Modification  (Ref. PVCS for Modification History)
*  -------------------------------------------------------
*
*
******************************************************************************/

#ifndef AMS_AMSAPI_H
#define AMS_AMSAPI_H

/******************************/
/*     event definitions.     */
/******************************/
/* Must match core definitions. */
#define AMS_EV_XCONNECTION_NEW_STATUS   (0x0001000DUL)
#define AMS_EV_SERVICE_STATUS           (0x00010001UL)
#define AMS_SVM_EV_SELECT_AUDIO_STREAM  (0x45000022UL)

/********************************************/
/*     Purpose built event definitions.     */
/********************************************/

/* These are purpose built events in cases where an existing    */
/* system event doesn't exist. For the first phase these out    */
/* number the existing system events. However, this will        */
/* change as AMS evolves to fulfill all the stated STB          */
/* requirements                                                 */

#define AMS_EV_OFFSET                       (0xF0000000UL)
#define AMS_EV_STANDBY_STATUS               (AMS_EV_OFFSET + 0x00000001UL)
#define AMS_EV_STREAM_STATUS                (AMS_EV_OFFSET + 0x00000002UL)
#define AMS_EV_APP_LOADED                   (AMS_EV_OFFSET + 0x00000003UL)
#define AMS_EV_APP_UNLOADED                 (AMS_EV_OFFSET + 0x00000004UL)
#define AMS_EV_APP_PRIVATE_DATA             (AMS_EV_OFFSET + 0x00000005UL)
#define AMS_EV_TDT_STATUS                   (AMS_EV_OFFSET + 0x00000006UL)

#define AMS_EV_VOD_SERVICE_STATUS           (AMS_EV_OFFSET + 0x00000007UL)
#define AMS_EV_VOD_STREAM_STATUS            (AMS_EV_OFFSET + 0x00000008UL)

#define AMS_EV_COMPONENT_PRIVATE_DATA       (AMS_EV_OFFSET + 0x00000009UL)
#define AMS_EV_VOD_PURCHASE                 (AMS_EV_OFFSET + 0x0000000AUL)
#define AMS_EV_VOD_BOOKING                  (AMS_EV_OFFSET + 0x0000000BUL)
#define AMS_EV_VOD_DOWNLOAD                 (AMS_EV_OFFSET + 0x0000000CUL)
#define AMS_EV_AMSSECUREDATA                (AMS_EV_OFFSET + 0x0000000DUL)
#define AMS_EV_BOOTUP                       (AMS_EV_OFFSET + 0x0000000EUL)

#define AMS_TASK_ID (0x31)
#define AMS_MAX_PRIVATE_DATA_SIZE (16)

#define AMS_CLEAR_VOD_ASSET  (1) /*!< Video on demand asset clearing */
#define AMS_TRAILER          (2) /*!<  Trailer */


/* This value cannot be increased unless maximum payload (fixed to 64bytes) restriction is removed */
#define AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE     (USHORT)55  /*!<  MAX size of component private data */
#define AMS_MAX_AMSSECUREDATA_DATA_SIZE        140  /*!<  MAX size of amsSecureData event payload */

/******************************/
/* event payload definitions. */
/******************************/

/**********************************************/
/*       AMS_PL_XCONNECTION_NEW_STATUS        */
/**********************************************/
typedef unsigned long int   AMS_XCONNECTION;/* xconnection */
typedef unsigned short int  AMS_USHORT;     /* Unsigned 16 bit quantity  */
typedef unsigned char       AMS_UCHAR;      /* Unsigned 8 bit quantity  */
typedef unsigned long  int  AMS_ULONG;      /* Unsigned 32 bit quantity  */

typedef ULONG AMS_ALARM_TAG;

typedef void (*AMS_ALARM_CALLBACK)(AMS_ALARM_TAG alarm_tag);

/* Xconnection types */
typedef enum ams_xconntype
{
    /* Basic xconnection types, to be opened through the PSC */
    AMS_XCONNTYPE_LIVE_VIEWING,
    AMS_XCONNTYPE_RECORD,
    AMS_XCONNTYPE_PLAYBACK,
    /* xconnection used to keep tables updated when no other running with
    a frontend involved. opened automatically by the core when it is necessary */
    AMS_XCONNTYPE_NULL_CONSUMER,
    AMS_XCONNTYPE_TUNING_MONITORING /* Deprecated  */
} AMS_XCONNTYPE;


/* Xconnection status */
typedef enum    ams_xconnstatus
{
    AMS_XCONNSTATUS_CREATED,
    AMS_XCONNSTATUS_DESTROYED,
    AMS_XCONNSTATUS_STOPPED,
    AMS_XCONNSTATUS_RUNNING
} AMS_XCONNSTATUS;

typedef struct ams_pl_notify_xconnection
{
    AMS_XCONNECTION xconnection;
    AMS_XCONNTYPE   xconn_type;
    AMS_XCONNSTATUS xconn_status;
    AMS_ULONG       tuner_id;
} AMS_PL_XCONNECTION_NEW_STATUS;


/**********************************************/
/*           AMS_PL_SERVICE_STATUS            */
/**********************************************/

typedef struct ams_service_ref
{
    AMS_ULONG service_id;
    AMS_USHORT transport_stream_id;
    AMS_USHORT original_network_id;
} AMS_SERVICE_REF;

typedef enum ams_service_status
{
    AMS_SS_STARTUP,
    AMS_SS_AWAITING_SIGNAL_LOCK,
    AMS_SS_NO_SIGNAL_LOCK,
    AMS_SS_NO_SERVICE_SELECTED,
    AMS_SS_AWAITING_SERVICE_INFORMATION,
    AMS_SS_SERVICE_UNAVAILABLE,
    AMS_SS_SERVICE_RUNNING
} AMS_SERVICE_STATUS;

typedef struct ams_pl_service_status
{
    AMS_SERVICE_REF     service_ref;
    AMS_SERVICE_STATUS  status;
    AMS_XCONNECTION     xconnection;
    AMS_ULONG           tuner_id;
} AMS_PL_SERVICE_STATUS;


/**********************************************/
/*       AMS_SVM_EV_SELECT_AUDIO_STREAM       */
/**********************************************/

typedef struct ams_svm_pl_select_audio_stream
{
    AMS_USHORT audio_stream_index;
}AMS_SVM_PL_SELECT_AUDIO_STREAM;


/**********************************************/
/*            AMS_OPERATING_MODES             */
/**********************************************/
typedef enum ams_operating_modes
{
    AMS_NORMAL_MODE    = 0,
    AMS_STANDBY_MODE   = 1,
    AMS_SHUTDOWN_MODE  = 2
} AMS_OPERATING_MODES;


/**********************************************/
/*           AMS_PL_OPERATING_MODE            */
/**********************************************/
typedef struct ams_pl_operating_mode
{
    AMS_OPERATING_MODES standby_mode;
}AMS_PL_OPERATING_MODE;


/**********************************************/
/*           AMS_PL_STREAM_STATUS            */
/**********************************************/
/* The order of the component types must match the
   order of the modules in compctrl.c of the service monitor */
typedef enum ams_component_type
{
    AMS_CT_VIDEO,
    AMS_CT_AUDIO,
    AMS_CT_DATA,            /* Not valid for DirecTV */
    AMS_CT_SUBTITLES,
    AMS_CT_TELETEXT,        /* Not valid for DirecTV */
    AMS_CT_DSMCC,
    AMS_CT_PRIVATE_TRIGGER, /* Not valid for DirecTV */
    AMS_CT_CLOSED_CAPTION,
    AMS_CT_DUMMY            /* Not valid for DirecTV - dummy type for invalid components */
} AMS_COMPONENT_TYPE;


typedef enum ams_component_status
{
    AMS_CS_NOT_RUNNING,
    AMS_CS_AWAITING_CW_VALID,
    AMS_CS_WAITING_RUNNING,
    AMS_CS_RUNNING_TIMEOUT,
    AMS_CS_RUNNING
} AMS_COMPONENT_STATUS;

typedef AMS_USHORT  AMS_ESPID;     /* Unsigned 16 bit quantity  */

typedef struct ams_pl_stream_status
{
    AMS_SERVICE_REF         service_ref;
    AMS_COMPONENT_TYPE      component_type;
    AMS_ESPID               es_pid;
    AMS_COMPONENT_STATUS    component_status;
    AMS_XCONNECTION         xconnection;
} AMS_PL_STREAM_STATUS;

typedef enum AMS_AMS_STATUS
{
    AMS_SUCCEEDED,                  /*0    No error.*/
    AMS_ERROR_FAILURE,              /*1    Indicates a general fail*/
    AMS_ERROR_PARAMETER             /*2    Indicates Parameter error*/
}AMS_STATUS;


/**********************************************/
/*       AMS_PL_INTERACTIVE_APP_LOADED        */
/**********************************************/
typedef struct ams_pl_interactive_app_loaded
{
    AMS_ULONG   application_id;
    AMS_ULONG   provider_id;
}AMS_PL_INTERACTIVE_APP_LOADED ;


/**********************************************/
/*     AMS_PL_INTERACTIVE_APP_PRIVATE_DATA    */
/**********************************************/
typedef struct ams_pl_interactive_app_private_data
{
    AMS_ULONG   application_id;
    AMS_ULONG   provider_id;
    AMS_UCHAR   data[AMS_MAX_PRIVATE_DATA_SIZE];
    AMS_UCHAR   data_size;
} AMS_PL_INTERACTIVE_APP_PRIVATE_DATA;

/****************************************/
/*		AMS_PL_VOD_STREAM_STATUS		*/
/****************************************/
typedef enum ams_vod_stream_mode
{
    AMS_VOD_STREAM_MODE_NOT_STARTED = 0,
    AMS_VOD_STREAM_MODE_PLAY,
    AMS_VOD_STREAM_MODE_PAUSED,
    AMS_VOD_STREAM_MODE_FF,
    AMS_VOD_STREAM_MODE_REWIND,
    AMS_VOD_STREAM_MODE_STOPPED,
    AMS_VOD_STREAM_MODE_REACHED_START,
    AMS_VOD_STREAM_MODE_REACHED_END,
    AMS_VOD_STREAM_MODE_ERROR
}AMS_VOD_STREAM_MODE;


typedef struct ams_pl_vod_stream_status
{
    AMS_VOD_STREAM_MODE mode;
    AMS_ULONG           asset_program_id;
    AMS_ULONG           flags; /* clear/scrambled/trailer/movie */
    AMS_XCONNECTION     xconnection;
}AMS_PL_VOD_STREAM_STATUS;

/**********************************************/
/*     AMS_PL_TDT_STATUS                      */
/**********************************************/
typedef enum ams_tdt_status
{
    AMS_TDT_ACQUIRED
}AMS_TDT_STATUS;


typedef struct ams_pl_tdt_status
{
    AMS_TDT_STATUS      tdt_status;
}AMS_PL_TDT_STATUS;

/**********************************************/
/*       Application Error Code Definitions   */
/**********************************************/
#define AMS_ERR_NONE                   (AMS_USHORT)(0)
#define AMS_ERR_UNKNOWN                (AMS_USHORT)(1)
#define AMS_ERR_NO_MEMORY_LEFT         (AMS_USHORT)(2)
#define AMS_ERR_JAVASCRIPT             (AMS_USHORT)(3)
#define AMS_ERR_FILE_NOT_FOUND         (AMS_USHORT)(4)
#define AMS_ERR_FILE_OPEN_ERROR        (AMS_USHORT)(5)
#define AMS_ERR_HTML_TAG_ERROR         (AMS_USHORT)(6)
#define AMS_ERR_HTTP_BAD_REQUEST       (AMS_USHORT)(7)
#define AMS_ERR_HTTP_ACCESS_FORBIDDEN  (AMS_USHORT)(8)
#define AMS_ERR_HTTP_CONTENT_NOT_FOUND (AMS_USHORT)(9)
#define AMS_ERR_HTTP_CONTENT_GONE      (AMS_USHORT)(10)
#define AMS_ERR_HTTP_SERVER_ERROR      (AMS_USHORT)(11)

/**********************************************/
/*       AMS_PL_INTERACTIVE_APP_UNLOADED      */
/**********************************************/
typedef struct ams_pl_interactive_app_unloaded
{
    AMS_ULONG   application_id;
    AMS_ULONG   provider_id;
    AMS_USHORT  exit_code;
} AMS_PL_INTERACTIVE_APP_UNLOADED;

/**********************************************/
/*       AMS_TIME                             */
/**********************************************/
typedef struct ams_time
{
    AMS_ULONG   start_time;
    AMS_USHORT  start_date;
} AMS_TIME;


/**********************************************/
/*            AMS_PL_VOD_DOWNLOAD             */
/**********************************************/

/*****************************/
/*  AMS_VOD_DOWNLOAD_STATUS  */
/*****************************/
typedef enum
{
    AMS_VOD_DOWNLOAD_STARTED,
    AMS_VOD_DOWNLOAD_STOPPED,
    AMS_VOD_DOWNLOAD_COMPLETED
}AMS_VOD_DOWNLOAD_STATUS;


/****************************************/
/*  AMS_VOD_DOWNLOAD_COMPLETION_STATUS  */
/****************************************/
typedef enum
{
    AMS_VOD_DOWNLOAD_COMPLETION_INVALID,
    AMS_VOD_DOWNLOAD_COMPLETION_SUCCESS,
    AMS_VOD_DOWNLOAD_COMPLETION_FAILURE
}AMS_VOD_DOWNLOAD_COMPLETION_STATUS;


/**********************************/
/*  AMS_VOD_DOWNLOAD_STOP_REASON  */
/**********************************/
typedef enum
{
    AMS_VOD_DOWNLOAD_STOP_INVALID,
    AMS_VOD_DOWNLOAD_USER_STOPPED,
    AMS_VOD_DOWNLOAD_SYSTEM_STOPPED
}AMS_VOD_DOWNLOAD_STOP_REASON;


/**********************************/
/*  AMS_ENABLED_STATUS  */
/**********************************/
typedef enum
{
    AMS_ENABLED_STATUS_DISABLED,
    AMS_ENABLED_STATUS_ENABLED,
}AMS_ENABLED_STATUS;


/*************************/
/*        Payload        */
/*************************/
typedef struct ams_pl_vod_download
{
    AMS_ULONG xtv_program_id;                               /* Xcatalog program ID */
    AMS_VOD_DOWNLOAD_STATUS download_status;                /* Download status */
    AMS_VOD_DOWNLOAD_COMPLETION_STATUS completion_status;   /* Completion status */
    AMS_VOD_DOWNLOAD_STOP_REASON stop_reason;               /* Stop reason */
}AMS_PL_VOD_DOWNLOAD;

/*****************************/
/*  AMS_VOD_PURCHASE_STATUS  */
/*****************************/
typedef enum
{
    AMS_VOD_PURCHASE_SUCCESS,
    AMS_VOD_PURCHASE_FAILED
}AMS_VOD_PURCHASE_STATUS;

/**********************************************/
/*          AMS_PL_VOD_PURCHASE               */
/**********************************************/
typedef struct ams_pl_vod_purchase
{
    AMS_ULONG offer_id;                         /* Offer ID */
    AMS_VOD_PURCHASE_STATUS purchase_status;    /* Purchase Status */
}AMS_PL_VOD_PURCHASE;


/**********************************************/
/*           AMS_PL_VOD_BOOKING               */
/**********************************************/
typedef struct ams_pl_vod_booking
{
    AMS_ULONG xtv_program_id;           /* Xcatalog program ID */
    AMS_ULONG vod_classification_id;    /* Classification ID for the asset */
    AMS_ULONG offer_id;                 /* Offer ID for the asset */
}AMS_PL_VOD_BOOKING;

/*****************************/
/*  AMS_REBOOT_REASON  */
/*****************************/
typedef enum
{
    AMS_REBOOT_REGULAR,         /* Regular reboot case*/
    AMS_REBOOT_AUTOMATIC        /* Periodic reboot case*/
}AMS_REBOOT_REASON;
/**********************************************/
/*           AMS_PL_BOOTUP               */
/**********************************************/
typedef struct ams_pl_bootup
{
    AMS_REBOOT_REASON reboot_reason;
}AMS_PL_BOOTUP;

/**********************************************/
/*       AMS_PL_COMPONENT_PRIVATE_DATA        */
/**********************************************/
typedef struct ams_pl_component_private_data
{
    AMS_UCHAR   component_id;
    AMS_UCHAR   data_usage_type;
    AMS_USHORT  data_size;
    AMS_UCHAR   data[AMS_MAX_COMPONENT_PRIVATE_DATA_SIZE];
}AMS_PL_COMPONENT_PRIVATE_DATA;

/**********************************************/
/*       AMS_PL_AMSSECUREDATA_COMPONENT_DATA        */
/**********************************************/
typedef struct ams_pl_amsSecureData
{
    AMS_UCHAR   encryption_type; 
    AMS_USHORT  data_size;
    AMS_UCHAR   data[AMS_MAX_AMSSECUREDATA_DATA_SIZE];
}AMS_PL_AMSSECUREDATA;


/**********************************************/
/*       AMS_DIAGNOSTIC_PAYLOAD               */
/**********************************************/

typedef struct ams_diagnostic_payload
{
    AMS_ENABLED_STATUS   ams_enabled_status;
    AMS_ULONG            last_forward_time;
    AMS_STATUS           last_forward_status; /* Other than "0" (zero) value shall be considered as failure */
    AMS_ULONG            forward_recurrence;
} AMS_DIAGNOSTIC_PAYLOAD;


/* function definitions */

/*******************************************************************************
 *
 *  Function Name : AMS_Init
 *  Description   :
 *
 *
 *
 *  Parameters    : UBYTE Priority
 *                  OS_EVENT **task_queue
 *  Changes       : OS_EVENT **task_queue
 *  Returns       : OK,ERROR
 *
 ******************************************************************************/
extern AMS_STATUS AMS_Initialise(AMS_UCHAR Priority, OS_EVENT **task_queue);

 /*******************************************************************************
 *
 *  Function Name : AMS_GetCurrentTime
 *  Description   : Gets Utc current time
 *  Parameters    : time - a pointer to a time structure
 *  Changes       :
 *  Returns       :  AMS_SUCCEEDED - System time was returned succesfully.
 *                   AMS_ERROR_FAILURE - Either 'time' was null or could
 *                                       not determine the current time.
 *
 ******************************************************************************/
 AMS_STATUS AMS_GetCurrentTime(AMS_TIME *ams_time);

/*******************************************************************************
 *
 *  Function Name : AMS_GetCurrentTimeStamp
 *  Description   : This function provides the current time for the AMS
 *                  component.  This is supplied as UTC time represented as
 *                  a 32-bit TIME_STAMP value. Timestamps are stored as seconds since 01-Jan-1970,
 *                  so WILL WRAPAROUND SOMETIME DURING 2106.
 *
 *  Parameters    : time - Pointer to data to set to the correct time.
 *
 *  Changes       :
 *  Returns       : AMS_SUCCEEDED - Time was returned succesfully
 *                  AMS_ERROR_FAILURE - Either 'time' was null or could
 *                  not determine the current time.
 *
 ******************************************************************************/
 AMS_STATUS AMS_GetCurrentTimeStamp(AMS_ULONG *ams_time);

/*******************************************************************************
 *
 *  Function Name :	AMS_ImmediateCallback
 *  Description   : This function should be called by CASM when DataToIRD command
 *                  recevied.
 *
 *  Parameters    : param - No significance at present.
 *
 *  Changes       :
 *  Returns       : AMS_SUCCEEDED - on Success
 *                  AMS_ERROR_FAILURE - on failure
 *
 ******************************************************************************/
extern AMS_STATUS AMS_ImmediateCallback(AMS_ULONG param);

/*******************************************************************************
 *
 *  Function Name : AMS_SetTimer
 *  Description   :  Set an alarm to go off at the specified time
 *
 *  Parameters    : time_offset - Time in UTC
 *                  cb_function - Function to call once expired
 *                  alarm_tag - Tag associated with the timer set
 *
 *  Returns       : AMS_SUCCEEDED - Operation is ok
 *                  AMS_ERROR_FAILURE - Operation failed
 *                  AMS_ERROR_PARAMETER - Parameter error
 *
 ******************************************************************************/
extern AMS_STATUS AMS_SetTimer(ULONG	time_offset, AMS_ALARM_CALLBACK cb_function, AMS_ALARM_TAG *alarm_tag);

/*******************************************************************************
 *
 *  Function Name : AMS_CancelTimer
 *  Description   :  Cancel an alarm which was previously set. The alarm
 *                   is identified by its time and callback function.
 *
 *  Parameters    : alarm_tag - Tag associated with the timer set
 *
 *  Returns       : AMS_SUCCEEDED - Operation is ok
 *                  AMS_ERROR_FAILURE - Operation failed
 *                  AMS_ERROR_PARAMETER - Parameter error
 *
 ******************************************************************************/
extern AMS_STATUS AMS_CancelTimer(AMS_ALARM_TAG alarm_tag);

/*******************************************************************************
 *
 *  Function Name : AMS_Printf
 *  Description   :  Used for Debugging Purpose
 *
 *  Parameters    : string - Value/Message to be printed
 *
 *  Returns       : None
 *
 ******************************************************************************/
extern void AMS_Printf (unsigned char* string);


/*******************************************************************************
 *
 *  Function Name :	AMS_GetAMSDiagnosticsInfo
 *  Description   : This function fills the AMS diag information in the given buffer
 *                  This is a sync API.
 *
 *  Parameters    : diagnostics_info    - diag information
 *
 *  Changes       :
 *  Returns       : AMS_SUCCEEDED - on Success
 *                  AMS_ERROR_FAILURE - on failure
 *
 ******************************************************************************/
extern AMS_STATUS AMS_GetAMSDiagnosticsInfo(AMS_DIAGNOSTIC_PAYLOAD *diagnostics_info);


#endif /*AMS_AMSAPI_H*/

