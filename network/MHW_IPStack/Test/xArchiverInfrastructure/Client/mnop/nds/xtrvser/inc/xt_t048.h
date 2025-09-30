/*****************************************************************************\
  Copyright (C) 2003  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Purpose: defines XT-T048 API between XTV services and middleware

  ===========================================================================
  VSS file:    $Workfile: xt_t048.h $    $Revision: 33 $
  VSS last change:    $Author: Isloutsk $    $Date: 6/29/04 7:34p $    $Modtime: 6/23/04 4:34p $

\*****************************************************************************/


#ifndef XT_T048_H
#define XT_T048_H

/*****************************************************************************\
  \Include files
\*****************************************************************************/

#include "xtvtypes.h"	/* common XTV types */

#include "tv_core.h"	/* provided by the MW vendor - defines middleware specific data structures (all MW_... types) */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* XTV STB platform definitions section */

/* XTV STB platform info */
typedef struct XPLATFORM_INFO_
{
    /* TBD add platform type, name, chipset, ... ? */
    XBOOL is_video_HD_capable;
} XPLATFORM_INFO;

/*****************************************************************************/
/* XCONNECTION definitions section */

/* connection request results */

typedef enum XCONN_CONNECT_RESULT_
{
    XCONN_CONNECT_RESULT_OKAY= 0,               /* No error */
    XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE, /* One or more devices was not available. */

    /* the following errors can be sent by the Middleware without a prior request from the PSC. */
    XCONN_CONNECT_RESULT_ERROR_FILE_FAILED,     /* The file handling failed (e.g. file corrupted or file not found), when attempted to configure an xconnection.*/
    XCONN_CONNECT_RESULT_ERROR_UNKNOWN,         /* An unknown error was encountered when attempted to configure an xconnection.*/
    XCONN_CONNECT_RESULT_ERROR_NO_DISK_SPACE,   /* No disk space to record.*/
    XCONN_CONNECT_RESULT_ERROR_CA,              /* CA error occurred - specific message sent up through CA interface? */
    XCONN_CONNECT_RESULT_WARNING=80,
    XCONN_CONNECT_RESULT_WARN_PENDING,          /* The required resources are currently unavailable, but the MW will keep trying to configure this xconnection.*/

    /* the following warnings can be sent by the Middleware without a prior request from the PSC. */
    XCONN_CONNECT_RESULT_WARN_TUNE_FAILED,      /* The tuning action has failed.*/
    XCONN_CONNECT_RESULT_WARN_SERVICE_NON_AVAILABLE,   /* fail to find the service*/
    XCONN_CONNECT_RESULT_WARN_SERVICE_FAILED,   /* The attempt to configure to this service failed.*/
    XCONN_CONNECT_RESULT_WARN_PROGRAM_FAILED,   /* Failed to retrieve PMT information for this program.*/
    XCONN_CONNECT_RESULT_WARN_STREAM_FAILED,    /* Failed to retrieve one of the essential streams.*/
    XCONN_CONNECT_RESULT_WARN_CA,                /* A CA warning was received */
    XCONN_CONNECT_RESULT_WARN_SYSTEM_SIGNAL_LOSS, /* Signal was "stolen" by the system for other uses (e.g. PIP acquisition) */

    XCONN_CONNECT_RESULT_WARN_SVL_FAILURE, 			/* Failed to obtain SVL handle  */
    XCONN_CONNECT_RESULT_WARN_SVL_INDEX_FAILURE, 	/* Failed to obtain index for the service in the SVL */
	XCONN_CONNECT_RESULT_WARN_REALIZE_FAILURE  		/* Failed to allocate resources for the connection */
} XCONN_CONNECT_RESULT;

typedef enum XCONN_RUN_RESULT_
{
    XCONN_RUN_RESULT_OKAY= 0,                   /* No error */
    XCONN_RUN_RESULT_ERROR_UNKNOWN,             /* An unknown error was encountered when attempted to run an xconnection.*/
    XCONN_RUN_RESULT_ERROR_NO_DISK_SPACE,       /* Unable to run, no disk space to record.*/
    XCONN_RUN_RESULT_ERROR_PROGRAM_FAILED,      /* Failed to retrieve PMT information for this program.*/
    XCONN_RUN_RESULT_ERROR_STREAM_FAILED,       /* Failed to retrieve one of the essential streams.*/
    XCONN_RUN_RESULT_ERROR_CA,                   /* A CA error was received. Details sent through normat CA interface.*/
    XCONN_RUN_RESULT_ERROR_FILE_FAILED,         /* The file handling failed (e.g. record cannot start), when attempted to run an xconnection.*/
    XCONN_RUN_RESULT_WARNING=80,
    XCONN_RUN_RESULT_WARN_CA                    /* A CA warning was received. */
} XCONN_RUN_RESULT;

typedef enum XCONN_STOP_RESULT_
{
    XCONN_STOP_RESULT_OKAY= 0,                  /* No error, streaming has stopped as requested.*/
    XCONN_STOP_RESULT_ERROR_UNABLE_TO_STOP,     /* The request to stop streaming has failed.*/
    XCONN_STOP_RESULT_ERROR_UNKNOWN,            /* Streaming on an xconnection has fatally stopped due to unknown reason. */
    XCONN_STOP_RESULT_ERROR_FILE_FAILED,        /* File System failing to continue working with file (e.g. file corrupted)*/
    XCONN_STOP_RESULT_ERROR_NO_DISK_SPACE,      /* While recording, disk space has run out.*/
    XCONN_STOP_RESULT_ERROR_CA,                 /* A CA error occurred */
    XCONN_STOP_RESULT_WARNING=80,
    XCONN_STOP_RESULT_WARN_TUNE_FAILED,         /* The tuning action has failed.*/
    XCONN_STOP_RESULT_WARN_SERVICE_FAILED,      /* The attempt to configure to this service failed.*/
    XCONN_STOP_RESULT_WARN_SERVICE_NON_AVAILABLE,   /* fail to find the service*/
    XCONN_STOP_RESULT_WARN_PROGRAM_FAILED,      /* Failed to retrieve PMT information for this program.*/
    XCONN_STOP_RESULT_WARN_STREAM_FAILED,       /* Failed to retrieve one of the essential streams.*/
	XCONN_STOP_RESULT_WARN_UNKNOWN,				/* Streaming on an xconnection has stopped due to unknown reason, Tv Core will attempt to recover.*/
    XCONN_STOP_RESULT_WARN_CA,                   /* A CA warning was received. */
	XCONN_STOP_RESULT_WARN_SYSTEM_SIGNAL_LOSS  /* Signal was "stolen" by the system for other uses (e.g. PIP acquisition) */
} XCONN_STOP_RESULT;

typedef enum XCONN_DISCONNECT_RESULT_
{
	XCONN_DISCONNECT_RESULT_OKAY=0,				/* The request to free the xconnection resources has complete successfully.*/
	XCONN_DISCONNECT_RESULT_WARN_UNKNOWN,		/* The request to free the xconnection resources has failed.*/
	XCONN_DISCONNECT_RESULT_ERROR_UNKNOWN		/* The request to free the xconnection resources has fatally failed.*/
} XCONN_DISCONNECT_RESULT;


/* type of tag used by MW for identifying the xconnection in the lower layers (e.g. MetaData) */
typedef XCONNECTION XCONN_MW_TAG;


/*****************************************************************************/
/* XSTRAM definitions section */

/* stream info */
typedef struct XSTREAM_INFO_
{
    XSTREAM_TRANSPORT_TYPE transport_type; /* transport type */
    XSTREAM_SYSTEM_TYPE    system_type;    /* system type */
    MW_STREAM_DATA         stream_data;    /* stream MW-specific data*/

    /* TBD - should we add info about stream components ? */
} XSTREAM_INFO;

/* stream component (elementary stream) info */
typedef struct XSTREAM_COMPONENT_INFO_
{
    XSTREAM_INFO             stream_info;     /* general stream info */
    XSTREAM_ENCODING_TYPE    encoding_type;   /* encoding type */
    XSTREAM_DEFINITION_TYPE  definition_type; /* definition type */
    XULONG                   pid;             /* pid/scid */
    MW_STREAM_COMPONENT_DATA component_data;  /* component MW-specific data*/
} XSTREAM_COMPONENT_INFO;


/*****************************************************************************/
/* XLOCATOR definitions section */

/* XLOCATOR types */

#define XLOCATOR_TYPE_UNSPECIFIED				0x00
#define XLOCATOR_TYPE_EVENT_DVB_SI				0x10
#define XLOCATOR_TYPE_EVENT_XSI					0x20
#define XLOCATOR_TYPE_FILE						0x30
#define XLOCATOR_TYPE_DECODER					0x40
#define XLOCATOR_TYPE_NULL						0x50


/*****************************************************************************/
/* XFILE  definitions section */

/* File open modes - Read/Write are determined by how the file is to be used */

#define XFILE_OPEN_MODE_CIRCULAR_TRUNCATE   0x01
#define XFILE_OPEN_MODE_CIRCULAR_APPEND     0x02
#define XFILE_OPEN_MODE_LINEAR_TRUNCATE     0x03
#define XFILE_OPEN_MODE_LINEAR_APPEND       0x04


/*****************************************************************************/
/* XSEMS definitions section */

/* XSEMS change type */
typedef enum XSEMS_CHANGE_
{
    XSEMS_CHANGE_MOVED=0,
    XSEMS_CHANGE_REAPPEARED,
    XSEMS_CHANGE_CANCELLED,
	XSEMS_CHANGE_EVENT_INFO_AVAILABLE,
	XSEMS_CHANGE_SERVICE_INFO_AVAILABLE
} XSEMS_CHANGE;


/* XSEMS monitoring type - a bit mask defining what needs to be monitored. */
typedef XULONG XSEMS_MONITOR_TYPE;

#define XSEMS_MONITOR_TYPE_SCHEDULE_CHANGE	0x01 /* requests to monitor changes to event schedule */
#define XSEMS_MONITOR_TYPE_EVENT_INFO	0x02 /* requests to acquire other event information */
#define XSEMS_MONITOR_TYPE_SERVICE_INFO 0x04 /* requests to acquire the service related information. NOTE: The flag can't be used together the EVENT monitor type flags*/


/* XSEMS event time window */
typedef struct XSEMS_WINDOW_
{
    XTIME   start_time;     /* start time of the event in XTIME format  */
    XDURATION   duration;       /* duration of the event in milliseconds    */
} XSEMS_WINDOW;


/* XSEMS event info */
typedef struct XSEMS_EVENT_INFO_
{
	XLOCATOR_EVENT 		event_ref; /* The updated event locator of the monitored event. */
	XSEMS_WINDOW		schedule; /* The updated start time and duration of the monitored event. */
	XBOOL				is_cached_valid; /* whether the cached information is available */
	MW_CACHED_PRIVATE_DATA		cached_info;  /* Cached information of the monitored event. */
	XBOOL				is_extended_valid; /* whether the extended information is available */
	MW_EXTENDED_PRIVATE_DATA	extended_info; /* Extended information of the monitored event. */
} XSEMS_EVENT_INFO;


/*****************************************************************************/
/* XCONN_EVENT_STATUS_ definitions section */

#define  XCONN_EVENT_CA_RECORD_NOT_ALLOWED	0x01 /* set if the event should not be recorded according to ca information */

/* xconnection event status */
typedef enum XCONN_EVENT_STATUS_
{
    XCONN_EVENT_STATUS_NEW_EVENT= 0,		/* A new event has been identified */
    XCONN_EVENT_STATUS_ERROR_NO_INFO		/* there was a problem getting schedule information */
} XCONN_EVENT_STATUS;


/*  event info */
/* struct MW_CACHED_PRIVATE_DATA is define in tv_core.h*/
/* struct MW_EXTENDED_PRIVATE_DATA is define in tv_core.h*/
/* NOTE: This struct is used within the MW callback function. The pointers are expected to be valid only within the callback. */
typedef struct XCONN_EVENT_INFO_
{
    XTIME           start_time;       /* start time of the event in XTIME format  */
    XDURATION       duration;        /* duration of the event in milliseconds    */
    XULONG			record_restrictions;  /* recording restrictions which apply to the event, zero means no restrictions  */
    MW_CACHED_PRIVATE_DATA   *cached;
    MW_EXTENDED_PRIVATE_DATA *extended;
} XCONN_EVENT_INFO;


/*****************************************************************************/
/* ALARM definitions section */

typedef void (MW_ALARM_CALLBACK)(MW_ALARM_TAG alarm_tag);


/*****************************************************************************/
/* XRESOURCE definitions section */

/* resources sharing types */

typedef XUCHAR	XRESOURCE_TYPE;

#define	XRESOURCE_TYPE_UNSPECIFIED	0x0
#define	XRESOURCE_TYPE_TUNER			0x1


/*****************************************************************************/
/* speed / offset tags definition section */

#define XMW_SPEED_TAG_DEFAULT 0xFFFFFFFF
#define XMW_OFFSET_TAG_DEFAULT 0xFFFFFFFF


/*****************************************************************************/
/* XLED definitions section */

/* system LEDs identifieres */
typedef enum XLED_ID_
{
    XLED_ID_ALL=0, 	/* all the box LEDs */
    XLED_ID_DEMO, /* all LEDs demo mode */
    XLED_ID_RECORD, /* recording LED */
    XLED_ID_PLAY, /* playback LED */
    XLED_ID_SPIN, /* spinning LED */

    /* more values TBD */
    XLED_ID_DISK_FULL, /* disk full LED */
    XLED_ID_CONFLICT, /* conflict occured LED */

    XLED_TYPE_LAST /* dummy - last enum value */
} XLED_ID;

/* LED operation modes */
typedef enum XLED_OP_MODE_
{
    E_XLED_OP_MODE_OFF=0, /* LED is off */
    E_XLED_OP_MODE_ON, /* LED is on */
    E_XLED_OP_MODE_FLASH, /* LED is flashing */
    E_XLED_OP_MODE_ANIMATE, /* LED is animated */

    /* TBD other LED operation modes */

    XLED_OP_MODE_LAST /* dummy - last enum value */
} XLED_OP_MODE;


/* speed for the E_XLED_OP_MODE_FLASH and E_XLED_OP_MODE_ANIMATE modes */
#define XLED_SPEED_DEFAULT		1000
#define XLED_SPEED_PAUSE		0
#define XLED_SPEED_REVERSE_DEFAULT		(-1 * XLED_SPEED_DEFAULT)


/* LED request */
typedef struct XLED_REQUEST_ {
	XLED_ID	led_id;     /* identifier of the requested LED */
	XLED_OP_MODE	mode;   /* mode of operation requested for the LED */

	/* extra parameters for the request */
	union XLED_REQUEST_DATA_ {
		/* data for E_XLED_OP_MODE_FLASH and E_XLED_OP_MODE_ANIMATE */
		XLONG	speed; /* relative to XLED_SPEED_DEFAULT */
	} request_data;

} XLED_REQUEST;


/*****************************************************************************/
/* CA definitions section */

/* types of CA requests */
typedef enum XMW_CA_REQUEST_TYPE_ {
	E_XMW_CA_REQUEST_TYPE_UNDEF = 0,

	E_XMW_CA_REQUEST_TYPE_CONVERSION,   /* request to check conversion */

	E_XMW_CA_REQUEST_TYPE_LAST

} XMW_CA_REQUEST_TYPE;


/* CA request */
typedef struct XMW_CA_REQUEST_INFO_ {
	XMW_CA_REQUEST_TYPE type;        /* type of request */

	/* data for the CA request */
	union XMW_CA_REQ_INFO_ {
		XDATA   purchase_packets;    /* purchase packets (for conversion check) */
    } ca_req_info;
} XMW_CA_REQUEST_INFO;


/* CA request response */
typedef struct XMW_CA_REQUEST_RESPONSE_ {
	XMW_CA_REQUEST_TYPE type;           /* type of request */

	/* data for the CA request response */
	union XMW_CA_REQ_RESPONSE_ {
		XBOOL   is_convertible;        /* whether event is convertible (for conversion check) */
    } ca_req_resp;
} XMW_CA_REQUEST_RESPONSE;


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/


/*********************************************************************/
/* general functions section */


/*===========================================================================*/
XSTATUS X48_XTVServicesMWInit(void);
/*!<
  \Description: MW asynchronous callback - called by the MW to initialize the XTV services
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
void X48_Notify_Record_Permitted (void);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify that all
    the initialization process required to be able to do recording has finished
  \Parameters:
      \- void :
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
void X48_Notify_Application_Starting (_in_ const MW_APPLICATION_DESC *pMW_appl_desc);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify that a new application is starting.
    NOTE: this callback should be called BEFORE the application makes any calls to XTV services
  \Parameters:
      \- pMW_appl_desc : application unique identifier
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
void X48_Notify_Application_Stopped (_in_ const MW_APPLICATION_DESC *pMW_appl_desc);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify that a new application has stopped.
    NOTE: this callback should be called AFTER the application made its last call to XTV services
  \Parameters:
      \- pMW_appl_desc : application unique identifier
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_GetPlatformInfo (_out_ XPLATFORM_INFO *pPlatform_info);
/*!<
  \Description: get the info about the STB
  \Parameters: 
     \- pPlatform_info : pointer to the returned platform info
  \Returns: XSTATUS_OK on successful completion
            other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
void XMW_Printf (_in_ XUCHAR*	string);
/*!<
  \Description: print an ANSI standard C null-terminated string	to the standard output stream.
    The standard output stream depends on STB configuration (e.g. one of its serial ports)
  \Parameters:
      \- string : the string
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
void XMW_WarmBoot(void);
/*!<
  \Description: start a warm boot sequence of the STB
  \Parameters:
      \- void :
  \Returns: void
\*===========================================================================*/


/*****************************************************************************/
/* SETUP functions section */


/*===========================================================================*/
XSTATUS XMW_SETUP_SetFavoriteAudioLangs(_in_out_ XDATA* pLangs);
/*!<
  \Description: set the preferred audio languages (max=5)
  \Parameters:
      \- pLangs : The preferred languages
        The length field of the XDATA* parameter that is passed is the length of *data.
        The middleware passes back the length that has been stored.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_GetFavoriteAudioLangs(_in_out_ XDATA *pLangs);
/*!<
  \Description: get the preferred audio languages
  \Parameters:
      \- pLangs : the preferred languages
        The length field of the XDATA* parameter that is passed in is the maximum available space for data.
        The middleware passes back the length of the data loaded in pLangs->data.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_SetFavoriteSubtitleLangs(_in_out_ XDATA* pLangs);
/*!<
  \Description: set the preferred subtitle languages (max=5)
  \Parameters:
      \- pLangs : the preferred languages
        The length field of the XDATA* parameter that is passed is the length of *data.
        The middleware passes back the length that has been stored.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_GetFavoriteSubtitleLangs(_in_out_ XDATA *pLangs);
/*!<
  \Description: get the preferred subtitle languages
  \Parameters:
      \- pLangs : the preferred languages
        The length field of the XDATA* parameter that is passed in is the maximum available space for data.
        The middleware passes back the length of the data loaded in pLangs->data.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_SetClosedCaptions(_in_ XBOOL on);
/*!<
  \Description: set the closed captions on/off
  \Parameters:
      \- on : if XTRUE then turn on, otherwise turn off
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_GetClosedCaptions(_out_ XBOOL *pOn);
/*!<
  \Description: get the closed captions setting
  \Parameters:
      \- pOn : the closed captions setting
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_SetShowRedundantSubtitle(_in_ XBOOL show);
/*!<
  \Description: set the redundant subtitles show/hide
        NOTE: redundant subtitles are subtitles that are in the same language as the audio
  \Parameters:
      \- show :  if XTRUE then turn on, otherwise turn off
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_GetShowRedundantSubtitle(_out_ XBOOL *pShow);
/*!<
  \Description: get the redundant subtitles setting
  \Parameters:
      \- pShow : the redundant subtitles setting
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* XCONNECTION functions section */


/*===========================================================================*/
XSTATUS XMW_CONN_Configure (_in_ XCONNID       conn_id,
                             _in_ const XLOCATOR      *src_cfg,
                             _in_ const XLOCATOR      *dest_cfg,
                             _out_ XCONNECTION   *pNew_connection,
                             _in_ XCONNECTION   existing_connection,
                             _in_ XRESOURCE_TYPE resource_to_share);
/*!<
  \Description: Configure an XCONNECTION
  \Parameters:
      \- conn_id : ID of the connection to be configured
      \- src_cfg : source of the connection
      \- dest_cfg : destination of the connection
      \- pNew_connection : unique handle that identifies this configuration
      \- existing_connection : existing Xconnection to share a resource	with.
        For non sharing == XCONNECTION_INVALID
      \- resource_to_share : bit mask of which type of resource to share
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        XSTATUS_IN_USE if the required resources are in use
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_Id_Possible (_in_ XCONNID   conn_id,
                              _out_ XBOOL     *pPossible);
/*!<
  \Description: check to see if it is possible to build a connection using the given XCONNID
  \Parameters:
      \- conn_id : ID of the connection to be checked
      \- pPossible : XTRUE if the connection is possible, XFALSE if not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetConnID (_in_ XCONNECTION   connection,
                            _out_ XCONNID       *pConn_id);
/*!<
  \Description: get the XCONNID that is used by this connection
  \Parameters:
      \- connection : connection
      \- pConn_id : XCONNID that is configured in this connection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_Run (_in_ XCONNECTION connection);
/*!<
  \Description: activate a configured connection
  \Parameters:
      \- connection : connection to be activated
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_IsRunning (_in_ XCONNECTION   connection,
                            _out_ XBOOL         *pRunning);
/*!<
  \Description: check if a connection is currently active
  \Parameters:
      \- connection : connection to be checked
      \- pRunning : XTRUE if the connection is active, XFALSE if not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_Stop (_in_ XCONNECTION    connection,
                       _in_ XSTOP_MODE     stop_mode);
/*!<
  \Description: stop streaming on connection (but does not free its resources)
  \Parameters:
      \- connection : connection to be stopped
      \- stop_mode : how to stop the connection
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_FreeConn (_in_ XCONNECTION    connection);
/*!<
  \Description: release the connection (and its resources)
  \Parameters:
      \- connection : connection to be freed
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_IsPending (_in_ XCONNECTION   connection,
                            _in_ XBOOL         *pPending);
/*!<
  \Description: check if a connection is pending
  \Parameters:
      \- connection : connection to check
      \- pPending : XTRUE if the connection is pending, XFALSE if not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetAvailableAudioLangs(_in_ XCONNECTION   connection,
                                         _in_out_ XDATA         *pLangs);
/*!<
  \Description: get the audio languages available on this connection
  \Parameters:
      \- connection : connection to check
      \- pLangs : the available languages
        The length field of the XDATA* parameter that is passed in is the maximum available space for data.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetAvailableSubtitleLangs(_in_ XCONNECTION   connection,
                                           _in_out_ XDATA         *pLangs);
/*!<
  \Description: get the subtitle languages available on this connection
  \Parameters:
      \- connection : connection to check
      \- pLangs : the available languages
        The length field of the XDATA* parameter that is passed in is the maximum available space for data.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetAvailableClosedCaptionLangs(_in_ XCONNECTION connection,
                                                _in_out_ XDATA       *pLangs);
/*!<
  \Description: get the caption languages available on this connection
  \Parameters:
      \- connection : connection to check
      \- pLangs : the available languages
        The length field of the XDATA* parameter that is passed in is the maximum available space for data.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_QueryStreamComponent (_in_	XCONNECTION					connection,
								  		_in_ const MW_STREAM_COMPONENT_REF 	*component_ref,
										_out_ XBOOL        				*pIs_running,
										_out_ MW_STREAM_COMPONENT_DATA	*pComponent_data);
/*!<
  \Description: check if a stream component of a given reference is currently running on the xconnection, and
        and get MW information about the running component.
  \Parameters:
      \- connection : connection to check
      \- component_ref : reference to queried stream
      \- pIs_running : XTRUE if such a component is currently running in the stream, XFALSE if not
      \- pComponent_data : component specific data
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetStreamInfo (_in_  XCONNECTION		 connection,
                                _out_ XSTREAM_INFO		*pStream_info);
/*!<
  \Description: get the info about the stream that is running on the xconnection
  \Parameters:
      \- connection : connection to check
      \- pStream_info : pointer to the returned stream info
  \Returns: XSTATUS_OK on successful completion
            other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetStreamComponentInfo (_in_  XCONNECTION		        connection,
                                         _in_  MW_STREAM_COMPONENT_REF 	*pComponent_ref,
                                         _out_ XBOOL        			*pIs_running,
                                         _out_ XSTREAM_COMPONENT_INFO	*pComponent_info);
/*!<
  \Description: check if a stream component of a given reference is currently running on the xconnection, and
                and get MW information about the running component.
  \Parameters:
      \- connection : connection to check
      \- pComponent_ref : pointer to the reference to queried component, or XNULL to query about the "default" component
      \- pIs_running : XTRUE if such a component is currently running in the stream, XFALSE if not
      \- pComponent_info : pointer to the returned component info
  \Returns: XSTATUS_OK on successful completion
            other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetMWInfo (_in_ XCONNECTION		connection,
							_out_ MW_XCONN_INFO	*pMw_xconn_info);
/*!<
  \Description: get MW connection specific information
  \Parameters:
      \- connection : connection to check
      \- pMw_xconn_info : MW connection specific information
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetFromTag (_in_ XCONN_MW_TAG tag,
							_out_ XCONNECTION	*pConnection);
/*!<
  \Description: get xconnection from the identifying MW tag.
  \Parameters:
      \- tag : MW tag identifying the connection
      \- pConnection : the xconnection matching the tag.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetTag (_in_ XCONNECTION connection,
							_out_ XCONN_MW_TAG	*pTag);
/*!<
  \Description: get the identifying MW tag from the xconnection.
  \Parameters:
      \- pConnection : the xconnection.
      \- pTag : MW tag identifying the connection
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_AllowMWStop (_in_ XCONNECTION		connection,
							  _in_ XBOOL				is_stop_allowed);
/*!<
  \Description: recommends whether the MW may stop streaming on the connection for MW actions
  \Parameters:
      \- connection : the connection
      \- is_stop_allowed : XTRUE if connection may be stopped, XFALSE if not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* PVR functions section */


/*===========================================================================*/
XSTATUS XMW_CONN_SetPosition(_in_ XCONNECTION       connection,
                             _in_ XPOSITION_OFFSET  from_where,
                             _in_ XDURATION         position_milli,
							 _in_ XULONG			request_tag);
/*!<
  \Description: set the streaming position on this connection
        The change is asynchronous and the actual position that is set will be in the response notification.
  \Parameters:
      \- connection : connection
      \- from_where : where the position is relative to
      \- position_milli : position to set, in milliseconds
      \- request_tag : tag identifying the request, to be used when returning the response in a notification
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetPosition(_in_ XCONNECTION       connection,
							 _in_ XULONG			request_tag,
                             _out_ XDURATION        *pPosition_milli);
/*!<
  \Description: get the streaming position on this connection
  \Parameters:
      \- connection : connection
      \- request_tag : tag identifying the request, to be used when returning the response in a notification
      \- pPosition_milli : current position relative to the BOF in milliseconds.
         Zero if status == XSTATUS_ASYNCHRONOUS
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_SetSpeed(_in_ XCONNECTION  connection,
                          _in_ XLONG        speed,
					      _in_ XULONG		request_tag);
/*!<
  \Description: set the streaming speed on this connection
        The change is asynchronous and the actual speed that is set will be in the response notification.
  \Parameters:
      \- connection : connection
      \- speed : speed to set
      \- request_tag : tag identifying the request, to be used when returning the response in a notification
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetSpeed(_in_ XCONNECTION connection,
					      _in_ XULONG		request_tag,
                          _out_ XLONG       *pSpeed);
/*!<
  \Description: get the streaming speed on this connection
  \Parameters:
      \- connection : connection
      \- request_tag : tag identifying the request, to be used when returning the response in a notification
      \- pSpeed : current speed
         Zero if status == XSTATUS_ASYNCHRONOUS
  \Returns: XSTATUS_OK on successful completion
        XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_IsSpeedSupported(_in_ XCONNECTION   connection,
                                  _in_out_ XLONG         *pSpeed,
                                  _out_ XBOOL         *pIs_supported);
/*!<
  \Description: check if the specified speed is supported
  \Parameters:
      \- connection : connection
      \- pSpeed : IN - the speed to check, OUT - the closest supported speed if desired speed is not supported
      \- pIs_supported : XTRUE if the speed is supported, XFALSE if not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetDuration (_in_ XCONNECTION connection,
							  _out_ XDURATION *pPosition_milli);
/*!<
  \Description: get the length in milliseconds of the stream that is associated with the connection
  \Parameters:
      \- connection : connection
      \- pPosition_milli : the position in milliseconds from the beginning to the end of the stream
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* XCONNECTION notify functions section */


/*===========================================================================*/
XSTATUS X48_CONN_Notify_Connected(_in_ XCONNECTION          connection,
                                  _in_ XCONN_CONNECT_RESULT reason);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify that a connection was configured
  \Parameters:
      \- connection : connection
      \- reason : result of the operation
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_CONN_Notify_Running(_in_ XCONNECTION        connection,
                                _in_ XCONN_RUN_RESULT   reason);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify that a connection is running
  \Parameters:
      \- connection : connection
      \- reason : result of the operation
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*===========================================================================*/
XSTATUS X48_CONN_Notify_Stopped(_in_ XCONNECTION       connection,
                                _in_ XCONN_STOP_RESULT reason);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify that a connection was stopped
  \Parameters:
      \- connection : connection
      \- reason : result of the operation
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_CONN_Notify_Disconnected(_in_ XCONNECTION connection,
									 _in_ XCONN_DISCONNECT_RESULT reason);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify that a connection was disconnected
  \Parameters:
      \- connection : connection
      \- reason : result of the operation
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_CONN_Notify_Eof(_in_ XCONNECTION     connection,
                            _in_ XEOF_POSITION   begin_or_end);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify that a connection reached EOF
  \Parameters:
      \- connection : connection that reached the end of file
      \- begin_or_end : which end of the file has been reached
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_CONN_Notify_Speed(_in_ XCONNECTION connection,
                              _in_ XLONG       speed,
					      	  _in_ XULONG		request_tag);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify that a connection streaming speed was changed
  \Parameters:
      \- connection : connection which changed speed
      \- speed : current speed
      \- request_tag : tag identifying the request for which a response is returned in this notification
					   XMW_SPEED_TAG_DEFAULT if the change was done spontaneously by the system
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_CONN_Notify_Position(_in_ XCONNECTION    connection,
                                 _in_ XDURATION      position_milli,
					      		 _in_ XULONG		request_tag);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify that a connection streaming position was changed
  \Parameters:
      \- connection : connection which changed position
      \- position_milli : current position (milliseconds) relative to BOF
      \- request_tag : tag identifying the request for which a response is returned in this notification
					   XMW_OFFSET_TAG_DEFAULT if the change was done spontaneously by the system
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* XCONN_EVENT functions section */


/*===========================================================================*/
XSTATUS XMW_XCONN_EVENT_Monitor(_in_ XCONNECTION    connection);
/*!<
  \Description: start monitoring for events on the connection
  \Parameters:
      \- connection : connection to start monitoring
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_XCONN_EVENT_Notify_Status(_in_ XCONNECTION 		connection,
								  	_in_ XLOCATOR_EVENT  	*pEvent_reference,
								  	_in_ XCONN_EVENT_STATUS 	event_status);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify that the event on
    the connection being monitored has changed
  \Parameters:
      \- connection : connection that event is on
      \- pEvent_reference : the event that is currently running on the connection, XNULL if not available
      \- event_status : the status of the event
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_XCONN_EVENT_Notify_Info(_in_ XCONNECTION    connection,
                                _in_ const XCONN_EVENT_INFO* info);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify the latest info for
    the event on the connection
  \Parameters:
      \- connection : connection that event is on
      \- info : info about the event
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_XCONN_EVENT_Notify_LinkedInfo(_in_ XCONNECTION     connection,
                                      _in_ const XLOCATOR_EVENT* linked_event,
                                      _in_ const XCONN_EVENT_INFO*  event_info);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify the linked info for
    the event on the connection
  \Parameters:
      \- connection : connection that event is on
      \- linked_event : the linked event locator
      \- event_info : info about the linked event
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* SEMS functions section */


/*===========================================================================*/
XSTATUS XMW_SEMS_GetMaxTotalMonitoredEvents(_out_ XUSHORT    *pMax);
/*!<
  \Description: get the maximum number of events that can be monitored
  \Parameters:
      \- pMax : the max number of monitored events
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SEMS_GetTotalMonitoredEvents(_out_ XUSHORT    *pNum);
/*!<
  \Description:  get the number of events that are currently being monitored
  \Parameters:
      \- pNum : the current number of monitored events
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SEMS_MonitorOn (_in_ const XLOCATOR_EVENT 		*event_ref,
                            _in_ const XSEMS_WINDOW   		*nominal_schedule,
                            _in_ XSEMS_MONITOR_TYPE		monitor_type,
                            _out_ MW_SEMS_HANDLE        *pMw_event_handle);
/*!<
  \Description: start monitoring the specified event
  \Parameters:
      \- event_ref : the event to start monitoring
      \- nominal_schedule : the period to monitor, XNULL if unknown
      \- monitor_type : bitmask of monitoring type flags
      \- pMw_event_handle : MW handle to identify this SEMS event, or
        MW_SEMS_HANDLE_INVALID if the function failed
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SEMS_GetChangedEventInfo(_out_ MW_SEMS_HANDLE   *pMw_event_handle,
							  		_out_ XSEMS_EVENT_INFO 	*pEvent_info,
							  		_out_ XSEMS_CHANGE    	*pChange_reason);
/*!<
  \Description: get the next SEMS event that has changed and the information relevant to this change
  \Parameters:
      \- pMw_event_handle : the SEMS handle of the monitored event which had changed
      \- pEvent_info : the new information for the event
      \- pChange_reason : the type of information change
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SEMS_MonitorOff (_in_ MW_SEMS_HANDLE  mw_event_handle);
/*!<
  \Description: stop monitoring the specified SEMS event
  \Parameters:
      \- mw_event_handle : the SEMS event handle
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SEMS_ClearAll (void);
/*!<
  \Description: Clears the monitored events list.
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_SEMS_Notify_Changed(void);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify that some of the
    SEMS events information has changed
  \Parameters:
      \- void :
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* TIME functions section */


/*===========================================================================*/
XSTATUS XMW_TIME_GetCurrent(_out_ XTIME *pTime);
/*!<
  \Description: get the current system time
  \Parameters:
      \- pTime : current time
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_TIME_Notify_Available(_in_ const XTIME *time);
/*!<
  \Description: MW asynchronous callback - called by the MW to notify that time is available in the system
  \Parameters:
      \- time : current time
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_TIME_ConvertToLocal (_in_ XTIME utc_time,
							   _out_ XTIME *pLocal_time);
/*!<
  \Description: convert UTC time to local time
  \Parameters:
      \- utc_time : the UTC to be converted
      \- pLocal_time : the UTC time converted to local time
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_TIME_ConvertToUTC (_in_ XTIME local_time,
							   _out_ XTIME *pUtc_time);
/*!<
  \Description: convert local time to UTC time
  \Parameters:
      \- local_time : the local time to be converted
      \- pUtc_time : the lcoal time converted to UTC time
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* ALARM functions section */

/*===========================================================================*/
XSTATUS XMW_ALARM_Set(_in_ const XDURATION           time_offset,
                            _in_ MW_ALARM_CALLBACK   *pCb_function,
							_out_ MW_ALARM_TAG *pAlarm_tag);
/*!<
  \Description: set an alarm to go off at the specified time offset relative to the current time
  \Parameters:
      \- time_offset : the time that the alarm is required at, relative to the current time (millisecs)
      \- pCb_function : callback function to be called at the alarm time
      \- pAlarm_tag : tag identifying the alarm request
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_ALARM_Cancel(_in_ MW_ALARM_TAG               alarm_tag);
/*!<
  \Description: Cancel an alarm which was previously set. The alarm
				is identified by its tag.
  \Parameters:
      \- alarm_tag : The identifying tag of the alarm.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_ALARM_Query(_in_  MW_ALARM_TAG         pAlarm_tag,
                        _out_ XDURATION           *remaining_time,
                        _out_ MW_ALARM_CALLBACK   *pCb_function);
/*!<
  \Description:  Query the tag assigned to a specific alarm.
  \Parameters:
      \- pAlarm_tag : The identifying tag of the alarm.
      \- remaining_time : The remaining time to the alarm expiration (millisecs).
      \- pCb_function : The callback function which will be called at the alarm time.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_ALARM_CancelAll(void);
/*!<
  \Description: Cancel all the alarms previously set via the 48 alarm API requests.
  \Parameters:
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* LED functions section */


/*===========================================================================*/
XSTATUS XMW_LED_Request(_in_ XLED_REQUEST	request);
/*!<
  \Description: set the status of a front pannel LED
  \Parameters:
      \- request : the parameters for the LED request.
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*********************************************************************/
/* PROGRAM functions section */


/*===========================================================================*/
XSTATUS XMW_PROGRAM_Delete (_in_ const XLOCATOR_FILE *pFile);
/*!<
  \Description: delete a program from the disk
  \Parameters:
      \- pFile : the file locator
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_PROGRAM_GetSize (_in_ const XLOCATOR_FILE *pFile,
                             _out_ XULONG *pSize);
/*!<
  \Description: get the size of a program on the disk
  \Parameters:
      \- pFile : the file locator
      \- pSize : length of the program (in kilobytes)
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_PROGRAM_GetDuration (_in_ const XLOCATOR_FILE *pFile,
                             	_out_ XDURATION		*pDuration);
/*!<
  \Description: get the duration of a program on the disk
  \Parameters:
      \- pFile : the file locator
      \- pDuration : duration of the program (in milliseconds)
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_PROGRAM_Cut (_in_ const XLOCATOR_FILE					*pFile,
						 _in_ XPOSITION_OFFSET 				from_where,
						 _in_ XDURATION						cut_position,
						 _out_ XDURATION						*pReal_cut_position);
/*!<
  \Description: cut a part of the program
  \Parameters:
      \- pFile : the file locator
      \- from_where : where the cut position is relative to
      \- cut_position : the cut position (in milliseconds)
      \- pReal_cut_position : duration of the cut program (in milliseconds)
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_PROGRAM_CutAndSave (
				   _in_ const XLOCATOR_FILE					*pFile,
				   _in_ const XLOCATOR_FILE					*pSave_file,
					_in_ XPOSITION_OFFSET 				from_where,
					_in_ XDURATION						cut_position,
					_out_ XDURATION						*pReal_cut_position);
/*!<
  \Description: cut a part of the program and save it in another file
  \Parameters:
      \- pFile : the cut file locator
      \- pSave_file : the save file locator
      \- from_where : where the cut position is relative to
      \- cut_position : the cut position (in milliseconds)
      \- pReal_cut_position : offset position, where the file was actually cut (in milliseconds).
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/


/*****************************************************************************/
/* LOCATOR functions section */


/*===========================================================================*/
XSTATUS XMW_LOCATOR_GetType(_in_ const XLOCATOR    *locator,
                                  _out_ XUCHAR      *pLocator_type);
/*!<
  \Description: Get the type of the given XLOCATOR - returns the locator general type (upper nibble - see
    XLOCATOR types definition)
  \Parameters:
      \- locator : locator
      \- pLocator_type : locator type
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_GetMWInfo(_in_ const XLOCATOR *locator, _out_ MW_XLOCATOR_INFO * pMw_locator_info);
/*!<
  \Description: Retrieves MW specific information regarding the specified locator
  \Parameters:
      \- locator : locator
      \- pMw_locator_info : locator mw specific info
		NOTE: struct MW_XLOCATOR_INFO is defined in tv_core.h
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_MakeFile(_in_ const XCDATA      *file_name,
                                    _in_ XUCHAR      file_open_type,
                                    _out_ XLOCATOR    *pFile_ref);
/*!<
  \Description: put the data provided into the XLOCATOR format
  \Parameters:
      \- file_name : name of the file
      \- file_open_type : file open mode
      \- pFile_ref : locator for the specified file
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_ReadFile(_in_ const XLOCATOR *file_ref,
                                    _out_ XUCHAR   *pFile_open_type,
                                    _out_ XDATA    *pFile_name);
/*!<
  \Description: get the data from the XLOCATOR structure
  \Parameters:
      \- file_ref : file locator
      \- pFile_open_type : file open mode
      \- pFile_name : name of the file
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_MakeDecoder(_in_ const XULONG     decoder_id,
                                       _out_ XLOCATOR    *pDecoder_locator);
/*!<
  \Description: put the data provided into the XLOCATOR format
  \Parameters:
      \- decoder_id : identifier of a decoder
      \- pDecoder_locator : decoder locator
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_ReadDecoder(_in_ const XLOCATOR *decoder_locator,
                                       _out_ XULONG    *pDecoder_id);
/*!<
  \Description: get the data from the XLOCATOR structure
  \Parameters:
      \- decoder_locator : decoder locator
      \- pDecoder_id : decoder identifier
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_MakeEvent(_in_ XBOOL     	valid_event_id,
                              _in_ MW_EVENT_REF  mw_event_ref,
                              _out_ XLOCATOR  	*pEvent_ref);
/*!<
  \Description: put the data provided into the XLOCATOR format
  \Parameters:
      \- valid_event_id : XTRUE if the eventID is valid, XFALSE if not
      \- mw_event_ref : event reference in MW format
      \- pEvent_ref : event locator
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_ReadEvent(_in_ const XLOCATOR  		*event_ref,
                                    _out_ XBOOL     		*pValid_event_id,
                              		_out_ MW_EVENT_REF  	*pMw_event_ref);
/*!<
  \Description: get the data from the XLOCATOR structure
  \Parameters:
      \- event_ref : event locator
      \- pValid_event_id : XTRUE if the eventID is valid, XFALSE if not
      \- pMw_event_ref : event reference in MW format
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_EVENT_Make(_in_ XBOOL           	valid_event_id,
                               _in_ MW_EVENT_REF  	mw_event_ref,
                               _out_ XLOCATOR_EVENT  	*pEvent_ref);
/*!<
  \Description: put the data provided into the XLOCATOR_EVENT format
  \Parameters:
      \- valid_event_id : XTRUE if the eventID is valid, XFALSE if not
      \- mw_event_ref : event reference in MW format
      \- pEvent_ref : event locator
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_EVENT_Read(_in_ const XLOCATOR_EVENT  *event_ref,
                                     _out_ XBOOL           *pValid_event_id,
                              		 _out_ MW_EVENT_REF  	*pMw_event_ref);
/*!<
  \Description: get the data from the XLOCATOR_EVENT structure
  \Parameters:
      \- event_ref : event locator
      \- pValid_event_id : XTRUE if the eventID is valid, XFALSE if not
      \- pMw_event_ref : event reference in MW format
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
PUBFUNC XSTATUS XMW_LOCATOR_EVENT_IsSame (_in_  const XLOCATOR_EVENT	*pFirst_locator,
										  _in_  const XLOCATOR_EVENT	*pSecond_locator,
										  _out_ XBOOL					*pIs_same);
/*!<
  \Description: check if both event locators are the same
  \Parameters:
      \- pFirst_locator : first locator
      \- pSecond_locator : second locator
      \- pIs_same : XTRUE if both locators are the same, XFALSE if not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_MakeNull( _out_ XLOCATOR    *pNull_locator);
/*!<
  \Description: generates a null locator
  \Parameters:
      \- pNull_locator : a null locator
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XLOCATOR* XMW_LOCATOR_MakeFromLocatorEvent(_in_ const XLOCATOR_EVENT *event,
                                                 _out_ XLOCATOR       *pEvent_ref);
/*!<
  \Description: create an XLOCATOR from an XLOCATOR_EVENT
  \Parameters:
      \- event : event locator in XLOCATOR_EVENT format
      \- pEvent_ref : event locator in XLOCATOR format
  \Returns: pointer to pEvent_ref
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_MakeFromLocatorEvent_External(_in_ const XLOCATOR_EVENT *event,
                                         _out_ XLOCATOR       *pEvent_ref);
/*!<
  \Description: create an XLOCATOR from an XLOCATOR_EVENT, returning XSTATUS, for use by
				external components
  \Parameters:
      \- event : event locator in XLOCATOR_EVENT format
      \- pEvent_ref : event locator in XLOCATOR format
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_IsSame (
							_in_ const 	XLOCATOR				*pFirst_locator,
							_in_ const 	XLOCATOR				*pSecond_locator,
							_out_ XBOOL					*pIs_same);
/*!<
  \Description: check if both locators are the same
  \Parameters:
      \- pFirst_locator : first locator
      \- pSecond_locator : second locator
      \- pIs_same : XTRUE if both locators are the same, XFALSE if not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_IsSameService (
							_in_ const 	XLOCATOR_EVENT	*pFirst_locator,
							_in_ const 	XLOCATOR_EVENT	*pSecond_locator,
							_out_ XBOOL			*pIs_same_service);
/*!<
  \Description: check if both event locators refer to same service
  \Parameters:
      \- pFirst_locator : first locator
      \- pSecond_locator : second locator
      \- pIs_same_service : XTRUE if both locators refer to the same service, XFALSE if not
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*****************************************************************************/
/* CA functions section */

/*===========================================================================*/
XSTATUS XMW_CA_Request(_in_ XMW_CA_REQUEST_INFO *pRequest_info, _in_ XULONG request_tag);
/*!<
  \Description: Make a CA related request.
			This function is asynchronous, the response will be returned in X48_Notify_CA_Request function.

  \Parameters:
      \- pRequest_info : The request parameters
      \- request_tag : tag identifying the request, to be used when returning the response in the notification
  \Returns:  XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CA_CancelRequest (_in_ XULONG request_tag);
/*!<
  \Description: Stop a CA related request.
  \Parameters:
      \- request_tag : tag identifying the request
  \Returns: XSTATUS_OK on successful completion
        other XSTATUS value if error occured
\*===========================================================================*/

/*===========================================================================*/
void X48_Notify_CA_Request (_in_ XMW_CA_REQUEST_RESPONSE *pResponse, _in_ XULONG request_tag);
/*!<
  \Description: MW asynchronous callback - called by the MW in response to the XMW_CA_Request call.
  \Parameters:
      \-  is_convertible : XTRUE if the event a check was requested for is convertible.
      \-  request_tag : The identifying tag from the XMW_CA_Request call.
  \Returns: void
\*===========================================================================*/

/*===========================================================================*/
void X48_Notify_CA_Message (_in_ XULONG event_id, _in_ XULONG event_payload_handle);
/*!<
  \Description: MW asynchronous callback - called by the MW for passing the verifier notification to the PSC.
  \Parameters:
      \-  event_id : event id as sent by the verifier.
      \-  event_payload_handle : event payload handle as sent by the verifier.
  \Returns: void
\*===========================================================================*/

#endif  /* XT_T048_H */

