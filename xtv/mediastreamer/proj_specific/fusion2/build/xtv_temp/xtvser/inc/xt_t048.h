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

#include "tv_core.h"	/* provided by the middleware vendor - defines middleware specific data structures (all MW_... types) */


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

/*****************************************************************************/
/* XTV STB platform definitions section */

/*! XTV STB platform information */
typedef struct XPLATFORM_INFO_
{
    /* TBD add platform type, name, chipset, ... ? */
    XBOOL is_video_HD_capable;   /*!< Indicates whether platform is capable of tuning to and presenting HD video.  */
} XPLATFORM_INFO;

/*****************************************************************************/
/* XCONNECTION definitions section */

/*! Enumeration listing why an xconnection was not configured. */

typedef enum XCONN_CONNECT_RESULT_
{
    XCONN_CONNECT_RESULT_OKAY= 0,               /*!< No error */
    XCONN_CONNECT_RESULT_ERROR_DEVICES_UNAVAILABLE, /*!< One or more devices was not available. */

    /* the following errors can be sent by the middleware without a prior request from the PSC. */
    XCONN_CONNECT_RESULT_ERROR_FILE_FAILED,     /*!< The file handling failed (e.g., file corrupted or file not found), when attempted to configure an xconnection.*/
    XCONN_CONNECT_RESULT_ERROR_UNKNOWN,         /*!< An unknown error was encountered when attempted to configure an xconnection.*/
    XCONN_CONNECT_RESULT_ERROR_NO_DISK_SPACE,   /*!< No disk space to record.*/
    XCONN_CONNECT_RESULT_ERROR_CA,              /*!< CA error occurred. Specific message sent up through CA interface. */

    XCONN_CONNECT_RESULT_WARNING=80,			/*!< Beginning of warning section. Warning means the middleware continues to retry the action. */
    XCONN_CONNECT_RESULT_WARN_PENDING,          /*!< The required resources are currently used by a different xconnection, but
												 the MW will keep trying to configure this xconnection.*/

    /* the following warnings can be sent by the middleware without a prior request from the PSC. */
    XCONN_CONNECT_RESULT_WARN_TUNE_FAILED,      /*!< The tuning action has failed.*/
    XCONN_CONNECT_RESULT_WARN_SERVICE_NON_AVAILABLE,   /*!< Failed to find the service.*/
    XCONN_CONNECT_RESULT_WARN_SERVICE_FAILED,   /*!< Failed to retrieve SDT information for this service.*/
    XCONN_CONNECT_RESULT_WARN_PROGRAM_FAILED,   /*!< Failed to retrieve PMT information for this program.*/
    XCONN_CONNECT_RESULT_WARN_STREAM_FAILED,    /*!< Failed to retrieve one of the essential streams.*/
    XCONN_CONNECT_RESULT_WARN_CA,                /*!< A CA warning was received. */
    XCONN_CONNECT_RESULT_WARN_SYSTEM_SIGNAL_LOSS, /*!< Signal was "stolen" by the system for other uses (e.g., PIP acquisition in
												   		DIRECTV project). */

    XCONN_CONNECT_RESULT_WARN_SVL_FAILURE, 			/*!< Failed to obtain SVL handle (OpenTV error).  */
    XCONN_CONNECT_RESULT_WARN_SVL_INDEX_FAILURE, 	/*!< Failed to obtain index for the service in the SVL (OpenTV error).*/
	XCONN_CONNECT_RESULT_WARN_REALIZE_FAILURE  		/*!< Failed to allocate resources for the connection. */
} XCONN_CONNECT_RESULT;

/*! Enumeration listing why an attempt to run an xconnection was unsuccessful. */
typedef enum XCONN_RUN_RESULT_
{
    XCONN_RUN_RESULT_OKAY= 0,                   /*!< No error. */
    XCONN_RUN_RESULT_ERROR_UNKNOWN,             /*!< An unknown error was encountered when attempted to run an xconnection.*/
    XCONN_RUN_RESULT_ERROR_NO_DISK_SPACE,       /*!< Unable to run due to lack of disk space to record.*/
    XCONN_RUN_RESULT_ERROR_PROGRAM_FAILED,      /*!< Failed to retrieve PMT information for this program.*/
    XCONN_RUN_RESULT_ERROR_STREAM_FAILED,       /*!< Failed to retrieve one of the essential streams.*/
    XCONN_RUN_RESULT_ERROR_CA,                  /*!< A CA error was received. Details sent through CA interface.*/
    XCONN_RUN_RESULT_ERROR_FILE_FAILED,         /*!< The file handling failed (e.g. record cannot start), when attempted to run
												 	an xconnection.*/
    XCONN_RUN_RESULT_WARNING=80,                 /*!< Beginning of warning section. Warning means the MW continues to retry the
												  	action. */
    XCONN_RUN_RESULT_WARN_CA                    /*!< A CA warning was received. */
} XCONN_RUN_RESULT;

/*! Enumeration listing why an attempt to stop an xconnection was unsuccessful. */
typedef enum XCONN_STOP_RESULT_
{
    XCONN_STOP_RESULT_OKAY= 0,                  /*!< No error. Streaming has stopped as requested.*/
    XCONN_STOP_RESULT_ERROR_UNABLE_TO_STOP,     /*!< The request to stop streaming has failed.*/
    XCONN_STOP_RESULT_ERROR_UNKNOWN,            /*!< Streaming on an xconnection has fatally stopped due to an unknown reason. */
    XCONN_STOP_RESULT_ERROR_FILE_FAILED,        /*!< File System failed to work with this file (e.g. file corrupted)*/
    XCONN_STOP_RESULT_ERROR_NO_DISK_SPACE,      /*!< Ran out of disk space while recording.*/
    XCONN_STOP_RESULT_ERROR_CA,                 /*!< A CA error has occurred. */
    XCONN_STOP_RESULT_WARNING=80,				/*!< Beginning of warning section. A warning means that the MW continues to retry the action. */
    XCONN_STOP_RESULT_WARN_TUNE_FAILED,         /*!< The tuning action has failed.*/
    XCONN_STOP_RESULT_WARN_SERVICE_FAILED,      /*!< The attempt to configure to this service failed.*/
    XCONN_STOP_RESULT_WARN_SERVICE_NON_AVAILABLE,   /*!< Failed to find the service.*/
    XCONN_STOP_RESULT_WARN_PROGRAM_FAILED,      /*!< Failed to retrieve PMT information for this program.*/
    XCONN_STOP_RESULT_WARN_STREAM_FAILED,       /*!< Failed to retrieve one of the essential streams.*/
	XCONN_STOP_RESULT_WARN_UNKNOWN,				/*!< Streaming on an xconnection has stopped due to an unknown reason. Middleware will attempt to recover.*/
    XCONN_STOP_RESULT_WARN_CA,                   /*!< A CA warning was received. */
	XCONN_STOP_RESULT_WARN_SYSTEM_SIGNAL_LOSS  /*!< Signal was "stolen" by the system for other uses (e.g., PIP acquisition in
													DirecTV project) */
} XCONN_STOP_RESULT;

/*! Enumeration listing why a request to free the xconnection resources failed. */
typedef enum XCONN_DISCONNECT_RESULT_
{
	XCONN_DISCONNECT_RESULT_OKAY=0,			/*!< The xconnection resources have been freed successfully.*/
	XCONN_DISCONNECT_RESULT_WARN_UNKNOWN,		/*!< The request to free the xconnection resources has failed.*/
	XCONN_DISCONNECT_RESULT_ERROR_UNKNOWN		/*!< The request to free the xconnection resources has fatally failed.*/
} XCONN_DISCONNECT_RESULT;


/*! The type of tag used by the MW for identifying the xconnection in the lower layers (e.g. MDI) */
typedef XCONNECTION XCONN_MW_TAG;


/*****************************************************************************/
/* XSTREAM definitions section */

/*! Specifies stream information about a specific stream. */
typedef struct XSTREAM_INFO_
{
    XSTREAM_TRANSPORT_TYPE transport_type; /*!< Transport type */
    XSTREAM_SYSTEM_TYPE    system_type;    /*!< System type */
    MW_STREAM_DATA         stream_data;    /*!< Stream MW-specific data*/

    /* TBD - should we add info about stream components ? */
} XSTREAM_INFO;

/*! Specifies information about a specific elementary stream component. */
typedef struct XSTREAM_COMPONENT_INFO_
{
    XSTREAM_INFO             stream_info;     /*!< General stream info */
    XSTREAM_ENCODING_TYPE    encoding_type;   /*!< Encoding type */
    XSTREAM_DEFINITION_TYPE  definition_type; /*!< Definition type */
    XULONG                   pid;             /*!< PID/SCID */
    MW_STREAM_COMPONENT_DATA component_data;  /*!< Component MW-specific data*/
} XSTREAM_COMPONENT_INFO;


/*****************************************************************************/
/* XLOCATOR definitions section */

/* XLOCATOR types */

#define XLOCATOR_TYPE_UNSPECIFIED				0x00     /*!< No type specified. */
#define XLOCATOR_TYPE_EVENT_DVB_SI				0x10     /*!< DVB SI event locator. */
#define XLOCATOR_TYPE_EVENT_XSI					0x20     /*!< XSI event locator. */
#define XLOCATOR_TYPE_FILE						0x30     /*!< File locator. */
#define XLOCATOR_TYPE_DECODER					0x40     /*!< Decoder locator. */
#define XLOCATOR_TYPE_NULL						0x50     /*!< Null value locator. */


/*****************************************************************************/
/* XFILE  definitions section */

/* File open modes - Read/Write are determined by how the file is to be used */

#define XFILE_OPEN_MODE_CIRCULAR_TRUNCATE   0x01   /*!< Open as a circular file in "truncate" mode. Old content will be replaced by new content. */
#define XFILE_OPEN_MODE_CIRCULAR_APPEND     0x02   /*!< Open as a circular file in "append" mode. New content will be appended to old content. */
#define XFILE_OPEN_MODE_LINEAR_TRUNCATE     0x03   /*!< Open as a linear file in "truncate" mode. Old content will be replaced by new content. */
#define XFILE_OPEN_MODE_LINEAR_APPEND       0x04   /*!< Open as a linear file in "append" mode. New content will be appended to old content. */

/*****************************************************************************/
/* XSEMS definitions section */

/*! XSEMS change type */
typedef enum XSEMS_CHANGE_
{
    XSEMS_CHANGE_MOVED=0,	/*!< The original event has moved to a different time in the SEMS. */
    XSEMS_CHANGE_REAPPEARED, /*!< The original event has reappeared in the SEMS, after it was reported as cancelled.  */
    XSEMS_CHANGE_CANCELLED,	/*!< The original event has been cancelled and replaced with another event. This notification
									may include events that were postponed beyond the range of the schedule. */
	XSEMS_CHANGE_EVENT_INFO_AVAILABLE, /*!< The information for that SEMS event has been acquired. */
	XSEMS_CHANGE_SERVICE_INFO_AVAILABLE /*!< The service-related information for that SEMS event has been acquired. */
} XSEMS_CHANGE;


/*! XSEMS monitoring type. A bit mask defining what needs to be monitored. */
typedef XULONG XSEMS_MONITOR_TYPE;

#define XSEMS_MONITOR_TYPE_SCHEDULE_CHANGE	0x01 /*!< Requests to monitor changes to event schedule. */
#define XSEMS_MONITOR_TYPE_EVENT_INFO	0x02 /*!< Requests event information other than time and duration
											NOTE: The flag can't be used together with the XSEMS_MONITOR_TYPE_SERVICE_INFO flag*/
#define XSEMS_MONITOR_TYPE_SERVICE_INFO 0x04 /*!< Requests the service related information.
											NOTE: The flag can't be used together with the XSEMS_MONITOR_TYPE_EVENT_INFO flag*/


/*! XSEMS event time window */
typedef struct XSEMS_WINDOW_
{
    XTIME   start_time;     /*!< Start time of the event in XTIME format.  */
    XDURATION   duration;       /*!< Duration of the event in milliseconds.    */
} XSEMS_WINDOW;


/*! XSEMS event info */
typedef struct XSEMS_EVENT_INFO_
{
	XLOCATOR_EVENT 			event_ref; 		/*!< The updated event locator of the monitored event. */
	XSEMS_WINDOW			schedule; 		/*!< The updated start time and duration of the monitored event. */
	XBOOL				is_cached_valid; 	/*!< Indicates whether the cached information is available. */
	MW_CACHED_PRIVATE_DATA		cached_info;  		/*!< Cached information of the monitored event. */
	XBOOL				is_extended_valid;	 /*!< Indicates whether the extended information is available .*/
	MW_EXTENDED_PRIVATE_DATA	extended_info;		 /*!< Extended information of the monitored event. */
} XSEMS_EVENT_INFO;


/*****************************************************************************/
/* XCONN_EVENT_STATUS_ definitions section */

#define  XCONN_EVENT_CA_RECORD_NOT_ALLOWED	0x01 /*!< Set if the event should not be recorded according to CA information .*/

/*! xconnection event status */
typedef enum XCONN_EVENT_STATUS_
{
    XCONN_EVENT_STATUS_NEW_EVENT= 0,		/*!< A new event has been identified. */
    XCONN_EVENT_STATUS_ERROR_NO_INFO		/*!< There was a problem getting schedule information. */
} XCONN_EVENT_STATUS;


/*!  event info */
/* struct MW_CACHED_PRIVATE_DATA is defined in tv_core.h*/
/* struct MW_EXTENDED_PRIVATE_DATA is defined in tv_core.h*/
/* NOTE: This struct is used within the MW callback function. The pointers are expected to be valid only within the callback. */
typedef struct XCONN_EVENT_INFO_
{
    XTIME           start_time;       /*!< Start time of the event in XTIME format.  */
    XDURATION       duration;        /*!< Duration of the event in milliseconds.    */
    XULONG	record_restrictions;  /*!< Recording restrictions that apply to the event. Zero means no restrictions. Other
										   	possible value is XCONN_EVENT_CA_RECORD_NOT_ALLOWED.  */
    MW_CACHED_PRIVATE_DATA   *cached;    /*!< Cached information of the event.  */
    MW_EXTENDED_PRIVATE_DATA *extended;  /*!< Extended information of the event.  */
} XCONN_EVENT_INFO;


/*****************************************************************************/
/* ALARM definitions section */

/*! Type definition of callback function to be called when the alarm is activated.
 	\- alarm_tag The tag identifying this specific alarm request. */
typedef void (MW_ALARM_CALLBACK)(_in_ MW_ALARM_TAG alarm_tag);


/*****************************************************************************/
/* XRESOURCE definitions section */

/*! Type of resource; used for specifying sharing of resources. */
typedef XUCHAR	XRESOURCE_TYPE;

#define	XRESOURCE_TYPE_UNSPECIFIED	(F_XRESOURCE_TYPE_NONE)
#define	XRESOURCE_TYPE_TUNER		(F_XRESOURCE_TYPE_TUNER)


/*****************************************************************************/
/* speed / offset tags definition section */

#define XMW_SPEED_TAG_DEFAULT 0xFFFFFFFF      /*!< Default tag for playback speed requests and notifications. */
#define XMW_OFFSET_TAG_DEFAULT 0xFFFFFFFF     /*!< Default tag for playback offset requests and notifications. */


/*****************************************************************************/
/* XLED definitions section */

/*! System LED identifiers */
typedef enum XLED_ID_
{
    XLED_ID_ALL=0, 	/*!< All of the box's LEDs */
    XLED_ID_DEMO, /*!< All LEDs demo mode */
    XLED_ID_RECORD, /*!< Recording LED */
    XLED_ID_PLAY, /*!< Playback LED */
    XLED_ID_SPIN, /*!< Spinning LED */

    /* more values TBD */
    XLED_ID_DISK_FULL, /*!< Disk full LED */
    XLED_ID_CONFLICT, /*!< Conflict occurred LED */

    XLED_TYPE_LAST /* dummy - last enum value */
} XLED_ID;

/*! LED operation modes */
typedef enum XLED_OP_MODE_
{
    E_XLED_OP_MODE_OFF=0, /*!< LED is off */
    E_XLED_OP_MODE_ON, /*!< LED is on */
    E_XLED_OP_MODE_FLASH, /*!< LED is flashing */
    E_XLED_OP_MODE_ANIMATE, /*!< LED is animated */

    /* TBD other LED operation modes */

    XLED_OP_MODE_LAST /* dummy - last enum value */
} XLED_OP_MODE;


/* speed for the E_XLED_OP_MODE_FLASH and E_XLED_OP_MODE_ANIMATE modes */
#define XLED_SPEED_DEFAULT		1000  /*!< Normal speed for the E_XLED_OP_MODE_FLASH and E_XLED_OP_MODE_ANIMATE modes */
#define XLED_SPEED_PAUSE		0     /*!< Pause speed for the E_XLED_OP_MODE_FLASH and E_XLED_OP_MODE_ANIMATE modes */
#define XLED_SPEED_REVERSE_DEFAULT		(-1 * XLED_SPEED_DEFAULT)  /*!< Rewind speed for the E_XLED_OP_MODE_FLASH and E_XLED_OP_MODE_ANIMATE modes */


/*! LED request parameters */
typedef struct XLED_REQUEST_ {
	XLED_ID	led_id;     /*!< Identifier of the requested LED */
	XLED_OP_MODE	mode;   /*!< Mode of operation requested for the LED */

	/*! Extra parameters for the request */
	union XLED_REQUEST_DATA_ {
		XLONG	speed; /*!< Data for E_XLED_OP_MODE_FLASH and E_XLED_OP_MODE_ANIMATE, relative to XLED_SPEED_DEFAULT */
	} request_data;

} XLED_REQUEST;


/*****************************************************************************/
/* CA definitions section */

/*! CA request types */
typedef enum XMW_CA_REQUEST_TYPE_ {
	E_XMW_CA_REQUEST_TYPE_UNDEF = 0,   /*!< Unspecifed type */
	E_XMW_CA_REQUEST_TYPE_CONVERSION,   /*!< Request to check conversion */
	E_XMW_CA_REQUEST_TYPE_CLOSE_SLOT,   /*!< Request to close card slot */

	E_XMW_CA_REQUEST_TYPE_LAST

} XMW_CA_REQUEST_TYPE;


/*! CA request parameters*/
typedef struct XMW_CA_REQUEST_INFO_ {
	XMW_CA_REQUEST_TYPE type;        /*! Type of request */

	/*! data for the CA request */
	union XMW_CA_REQ_INFO_ {
		XDATA   purchase_packets;    /*!< Purchase packets (for E_XMW_CA_REQUEST_TYPE_CONVERSION request) */
		XDATA	ca_record_handle;    /*!< CA record handle (for E_XMW_CA_REQUEST_TYPE_CLOSE_SLOT request)  */
    } ca_req_info;
} XMW_CA_REQUEST_INFO;


/*! Conversion query response types */
typedef enum XMW_CA_REQUEST_CONVERSION_RESPONSE_
{
	E_XMW_CA_REQUEST_CONVERSION_RESPONSE_NONE = 0,         /*!< Unspecifed response */

	E_XMW_CA_REQUEST_CONVERSION_RESPONSE_POSSIBLE_NOW,     /*!< Content may be converted now. */
	E_XMW_CA_REQUEST_CONVERSION_RESPONSE_POSSIBLE_LATER,   /*!< Content may not be converted now, but conversion may be possible
at a later time. */
	E_XMW_CA_REQUEST_CONVERSION_RESPONSE_NOT_POSSIBLE,     /*!< Conversion of the content is not possible. */

	E_XMW_CA_REQUEST_CONVERSION_RESPONSE_LAST
}XMW_CA_REQUEST_CONVERSION_RESPONSE;

/*! CA request response parameter*/
typedef struct XMW_CA_REQUEST_RESPONSE_ {
	XMW_CA_REQUEST_TYPE type;           /*!< Type of request */
	XSTATUS 			request_status;	/*!< Return status of the request (XSTATUS_OK if there are no errors) */

	/*! Data for the CA request response */
	union XMW_CA_REQ_RESPONSE_ {
		XMW_CA_REQUEST_CONVERSION_RESPONSE  conversion_response;  	/*!< Indicates whether event is convertible (for
																	 	E_XMW_CA_REQUEST_TYPE_CONVERSION check) */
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
  \Description: Called by the MW to initialize the XTV services.
	It is expected that the middleware will call this function before starting the application
 	task.
  \Called_By: Middleware
  \Parameters:
  \Returns:
      - XSTATUS_OK             Upon successful completion.
      - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
void X48_Notify_Record_Permitted (void);
/*!<
  \Description: Called by the MW to notify that all
    the initialization process required to be able to record has finished.
	This function may be called only after function X48_XTVServicesMWInit() has been called.
  \Called_By: Middleware
  \Parameters:
  \Returns:
		- void
\*===========================================================================*/

/*===========================================================================*/
void X48_Notify_Application_Starting (_in_ const MW_APPLICATION_DESC *pMW_appl_desc);
/*!<
  \Description: Called by the MW to notify that a new application is starting.
    NOTE: This callback should be called BEFORE the application makes any calls to XTV services.
  \Called_By: Middleware
  \Parameters:
      \- pMW_appl_desc  Application unique identifier
  \Returns:
		- void
\*===========================================================================*/

/*===========================================================================*/
void X48_Notify_Application_Stopped (_in_ const MW_APPLICATION_DESC *pMW_appl_desc);
/*!<
  \Description: Called by the MW to notify that a new application has stopped.
    NOTE: This callback should be called AFTER the application made its last call to XTV services.
  \Called_By: Middleware
  \Parameters:
      \- pMW_appl_desc  Application unique identifier
  \Returns:
		- void
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_GetPlatformInfo (_out_ XPLATFORM_INFO *pPlatform_info);
/*!<
  \Description: Gets info about the STB capabilities.
  \Called_By: XTV PVR Services
  \Parameters:
     \- pPlatform_info  Pointer to the returned platform info
  \Returns:
		- XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
void XMW_Printf (_in_ XUCHAR*	string);
/*!<
  \Description: Prints an ANSI standard C null-terminated string to the standard output stream.
    The standard output stream depends on STB configuration (e.g. one of its serial ports).
  \Called_By: XTV PVR Services
  \Parameters:
      \- string  The string to be printed
  \Returns:
		- void
\*===========================================================================*/

/*===========================================================================*/
void XMW_WarmBoot(void);
/*!<
  \Description: Starts a warm boot sequence of the STB.
  \Called_By: XTV PVR Services
  \Parameters:
  \Returns:
		- void
\*===========================================================================*/


/*****************************************************************************/
/* SETUP functions section */


/*===========================================================================*/
XSTATUS XMW_SETUP_SetFavoriteAudioLangs(_in_out_ XDATA* pLangs);
/*!<
  \Description: Sets the preferred audio languages.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pLangs  The preferred languages
        The length field of the XDATA* parameter that is passed is the length of *data.
        The middleware passes back the length that has been stored.
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_SETUP_GetFavoriteAudioLangs()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_GetFavoriteAudioLangs(_in_out_ XDATA *pLangs);
/*!<
  \Description: Retrieves the preferred audio languages.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pLangs  The preferred languages
        The length field of the XDATA* parameter that is passed is the maximum available space for data.
        The middleware passes back the length of the data loaded in pLangs->data.
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_SETUP_SetFavoriteAudioLangs()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_SetFavoriteSubtitleLangs(_in_out_ XDATA* pLangs);
/*!<
  \Description: Sets the preferred subtitle languages.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pLangs  The preferred languages
        The length field of the XDATA* parameter that is passed is the length of *data.
        The middleware passes back the length that has been stored.
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_SETUP_GetFavoriteSubtitleLangs()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_GetFavoriteSubtitleLangs(_in_out_ XDATA *pLangs);
/*!<
  \Description: Retrieves the preferred subtitle languages.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pLangs  The preferred languages
        The length field of the XDATA* parameter that is passed is the maximum available space for data.
        The middleware passes back the length of the data loaded in pLangs->data.
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_SETUP_SetFavoriteSubtitleLangs()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_SetClosedCaptions(_in_ XBOOL on);
/*!<
  \Description: Sets the closed captions on/off.
	Closed-caption subtitles are subtitles that contain more detailed information
 	than is available in regular subtitles. For example, the closed captions display
 	which sound effects are in use. This function turns the closed captions on or off.
	NOTE: Closed-caption subtitles that are available in any of the preferred subtitle
 	languages take priority over regular subtitles.
  \Called_By: XTV PVR Services
  \Parameters:
      \- on   If XTRUE then turn on, otherwise turn off
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_SETUP_GetClosedCaptions()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_GetClosedCaptions(_out_ XBOOL *pOn);
/*!<
  \Description: Retrieves the closed captions setting.
	Closed-caption subtitles are subtitles that contain more detailed information
 	than is available in regular subtitles. For example, the closed captions display
 	which sound effects are in use. This function turns the closed captions on or off.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pOn   The closed captions setting
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_SETUP_SetClosedCaptions()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_SetShowRedundantSubtitle(_in_ XBOOL show);
/*!<
  \Description: Sets the redundant subtitles to Show or Hide.
        NOTE: Redundant subtitles are subtitles that are in the same language as the audio.
  \Called_By: XTV PVR Services
  \Parameters:
      \- show   If XTRUE then turn on, otherwise turn off
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_SETUP_GetShowRedundantSubtitle()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_GetShowRedundantSubtitle(_out_ XBOOL *pShow);
/*!<
  \Description: Retrieves the redundant subtitles setting.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pShow  the redundant subtitles setting
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_SETUP_SetShowRedundantSubtitle()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_SetLangsInfo(_in_out_ XUCHAR* pLangs);
/*!<
  \Description: set the supported languages, for the UI in the STB.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pLangs  The UI supported languages, in the MW-specific format.
        The length field of the XDATA* parameter that is passed is the length of *data.
        The middleware passes back the length that has been stored.
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_SETUP_GetLangsInfo()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SETUP_GetLangsInfo(_in_out_ XUCHAR* pLangs);
/*!<
  \Description: Retrieves the supported languages for the UI in the STB.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pLangs  The UI supported languages, in the MW specific format, as set in the MW.
        The length field of the XDATA* parameter that is passed is the maximum available space for data.
        The middleware passes back the length of the data loaded in pLangs->data.
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_SETUP_SetLangsInfo()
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
  \Description: Prepares an xconnection for streaming by configuring the source to its destination.

	This function is used to configure the source and destination of a connection. It returns
 	an xconnection so that when a notification is received, XTV PVR Services is able to associate the notification
 	with its corresponding configuration request.\n
	If a resource-sharing request cannot be fulfilled (e.g., when requesting to share the tuner for a transport stream
 	which is different from the transport stream of the existing_connection), this function will return XSTATUS_ERROR.
  \Called_By: XTV PVR Services
  \Parameters:
      \- conn_id  ID of the connection to be configured
      \- src_cfg  Source of the connection
      \- dest_cfg  Destination of the connection
      \- pNew_connection  Unique handle that identifies this configuration
      \- existing_connection  Existing xconnection to share a resource	with;
        for non-sharing == XCONNECTION_INVALID
      \- resource_to_share  bit mask of which type of resource to share. This
 		parameter could be the source of the existing_connection, the destination
 		of the existing_connection, or both of them.
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - XSTATUS_ASYNCHRONOUS If a notification is expected to follow.
        - XSTATUS_IN_USE If the required resources are in use.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  X48_CONN_Notify_Connected(), XMW_CONN_FreeConn(), XMW_CONN_IsPending()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_Id_Possible (_in_ XCONNID   conn_id,
                              _out_ XBOOL     *pPossible);
/*!<
  \Description: Checks to see if it is possible to build a connection using the given XCONNID.
  \Called_By: XTV PVR Services
  \Parameters:
      \- conn_id  ID of the connection to be checked
      \- pPossible  XTRUE if the connection is possible, XFALSE if not
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetConnID (_in_ XCONNECTION   connection,
                            _out_ XCONNID       *pConn_id);
/*!<
  \Description: Gets the XCONNID that is used by this connection.
	NOTE: This function is used by the application to determine which of the XCONNID types are possible in the STB.
 	This function is used primarily to determine whether the STB supports XTV altogether, and if so, if it supports one or
 	two tuners.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  connection
      \- pConn_id   XCONNID that is configured in this connection
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_Run (_in_ XCONNECTION connection);
/*!<
  \Description: Activates a configured connection.
	NOTE: For playback, the default behavior is that streaming will begin at the beginning of the file and at the normal speed (see XMW_CONN_SetSpeed()).
 	If a specific position is desired other than the beginning of the file, the XMW_CONN_SetPosition() function should be called.
 	Similarly, if a speed is desired that is not the normal speed, the XMW_CONN_SetSpeed() function should be called. In order
 	to avoid glitches, it is recommended that XMW_CONN_SetSpeed() and XMW_CONN_SetPosition() be called prior to calling XMW_CONN_Run().

  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection to be activated
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - XSTATUS_ASYNCHRONOUS If a notification is expected to follow
        - Other XSTATUS value if an error occurred.
  \See Also:
	  X48_CONN_Notify_Running(), XMW_CONN_IsRunning(), XMW_CONN_Stop()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_IsRunning (_in_ XCONNECTION   connection,
                            _out_ XBOOL         *pRunning);
/*!<
  \Description: Checks if a connection is currently active.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection to be checked
      \- pRunning   XTRUE if the connection is active, XFALSE if not
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  X48_CONN_Notify_Running(), XMW_CONN_Run()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_Stop (_in_ XCONNECTION    connection,
                       _in_ XSTOP_MODE     stop_mode);
/*!<
  \Description: Stops streaming on connection (but does not free its resources).
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection to be stopped
      \- stop_mode   How to stop the connection
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - XSTATUS_ASYNCHRONOUS If a notification is expected to follow
        - Other XSTATUS value if an error occurred.
  \See Also:
	  X48_CONN_Notify_Stopped(), XMW_CONN_Run()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_FreeConn (_in_ XCONNECTION    connection);
/*!<
  \Description: Releases the connection (and its resources).
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection to be freed
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  X48_CONN_Notify_Disconnected(), XMW_CONN_Configure()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_IsPending (_in_ XCONNECTION   connection,
                            _in_ XBOOL         *pPending);
/*!<
  \Description: Checks if a connection is pending.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection to check
      \- pPending  XTRUE if the connection is pending, XFALSE if not
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_Configure()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetAvailableAudioLangs(_in_ XCONNECTION   connection,
                                         _in_out_ XDATA         *pLangs);
/*!<
  \Description: Gets the audio languages available on this connection.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection for which to get audio languages
      \- pLangs  The available languages
        The length field of the XDATA* parameter that is passed is the maximum available space for data.
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_GetAvailableSubtitleLangs(), XMW_CONN_GetAvailableClosedCaptionLangs(),
	  XMW_CONN_QueryStreamComponent()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetAvailableSubtitleLangs(_in_ XCONNECTION   connection,
                                           _in_out_ XDATA         *pLangs);
/*!<
  \Description: Gets the subtitle languages available on this connection.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection for which to get subtitle languages
      \- pLangs  The available languages
        The length field of the XDATA* parameter that is passed is the maximum available space for data.
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS Value if an error occurred.
  \See Also:
	  XMW_CONN_GetAvailableAudioLangs(), XMW_CONN_GetAvailableClosedCaptionLangs(),
	  XMW_CONN_QueryStreamComponent()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetAvailableClosedCaptionLangs(_in_ XCONNECTION connection,
                                                _in_out_ XDATA       *pLangs);
/*!<
  \Description: get the closed caption languages available on this connection.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection for which to get available languages
      \- pLangs   The available languages
        The length field of the XDATA* parameter that is passed is the maximum available space for data.
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_GetAvailableAudioLangs(), XMW_CONN_GetAvailableSubtitleLangs(),
	  XMW_CONN_QueryStreamComponent()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_QueryStreamComponent (_in_	XCONNECTION					connection,
								  		_in_ const MW_STREAM_COMPONENT_REF 	*component_ref,
										_out_ XBOOL        				*pIs_running,
										_out_ MW_STREAM_COMPONENT_DATA	*pComponent_data);
/*!<
  \Description: Checks if a stream component of a given reference is currently running on the xconnection, and
        gets MW information about the running component. Currently running means: in case the connection is
		actually running - the stream is actually running, in case the connection is not currently running, this stream
		will be running after the call to XMW_CONN_Run().
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  The connection for which to query streams
      \- component_ref  Reference to queried stream
      \- pIs_running  XTRUE if such a component is currently running in the stream, XFALSE if not
      \- pComponent_data  Component-specific data
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_GetAvailableAudioLangs(), XMW_CONN_GetAvailableSubtitleLangs(),
	  XMW_CONN_GetAvailableClosedCaptionLangs(), XMW_CONN_GetStreamComponentInfo()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetStreamInfo (_in_  XCONNECTION		 connection,
                                _out_ XSTREAM_INFO		*pStream_info);
/*!<
  \Description: Gets information about the stream that is running on the xconnection.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  The connection for which the information is requested
      \- pStream_info  Pointer to the returned stream information
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_GetStreamComponentInfo(), XMW_CONN_GetMWInfo()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetStreamComponentInfo (_in_  XCONNECTION		        connection,
                                         _in_  MW_STREAM_COMPONENT_REF 	*pComponent_ref,
                                         _out_ XBOOL        			*pIs_running,
                                         _out_ XSTREAM_COMPONENT_INFO	*pComponent_info);
/*!<
  \Description: Checks if a stream component of a given reference is currently running on the xconnection, and
                and gets middleware information about the running component. Currently running means that the connection is
				actually running, that the stream is running, or if the connection is not currently running, this stream
				will be running after the call to XMW_CONN_Run().
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  The connection for which the information is requested.
      \- pComponent_ref  Pointer to the reference to the queried component, or XNULL to query about the "default" component
      \- pIs_running   XTRUE if such a component is currently running in the stream, XFALSE if not
      \- pComponent_info   Pointer to the returned component information
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_GetStreamInfo(), XMW_CONN_QueryStreamComponent()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetMWInfo (_in_ XCONNECTION		connection,
							_out_ MW_XCONN_INFO	*pMw_xconn_info);
/*!<
  \Description: Gets MW connection specific information.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection to get information for
      \- pMw_xconn_info  MW connection specific information
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_GetStreamInfo()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetFromTag (_in_ XCONN_MW_TAG tag,
							_out_ XCONNECTION	*pConnection);
/*!<
  \Description: Gets xconnection from the identifying MW tag.
  \Called_By: XTV PVR Services
  \Parameters:
      \- tag  MW tag identifying the connection
      \- pConnection   The xconnection matching the tag
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_GetTag()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetTag (_in_ XCONNECTION connection,
							_out_ XCONN_MW_TAG	*pTag);
/*!<
  \Description: Gets the identifying MW tag from the xconnection.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  The xconnection for which the MW tag is needed
      \- pTag   MW tag identifying the connection
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_GetFromTag()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_AllowMWStop (_in_ XCONNECTION		connection,
							  _in_ XBOOL				is_stop_allowed);
/*!<
  \Description: Recommends whether the MW may stop streaming on the connection for MW actions.
	This function is used for supporting cases where a middleware action requires stopping a
 	recording that was not specifically requested by the user. For example, in Sky+, the system
 	is required to postpone switching to new downloaded software until all scheduled recordings
 	have finished (i.e., non-Review Buffer recordings). This function recommends to the middleware
 	whether a current connection may be stopped for middleware actions or not.
	In general, XTV PVR Services calls this function whenever a new recording begins. It may
 	also call this function when the recording is in progress. The middleware is recommended
 	not to stop a recording unless XTV PVR Services has called XMW_CONN_AllowMWStop() for this xconnection.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  The connection
      \- is_stop_allowed  XTRUE if connection may be stopped, XFALSE if not
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/


/*****************************************************************************/
/* PVR functions section */


/*===========================================================================*/
XSTATUS XMW_CONN_SetPosition(_in_ XCONNECTION       connection,
                             _in_ XPOSITION_OFFSET  from_where,
                             _in_ XDURATION         position_milli,
							 _in_ XULONG			request_tag);
/*!<
  \Description: Sets the streaming position for the connection.
        The change is asynchronous; the actual position that is set will be in the response notification.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  The connection for which the streaming position is to be set
      \- from_where  What the position is relative to
      \- position_milli  The position to set, in milliseconds
      \- request_tag  A tag identifying the request, to be used when returning the response in a notification
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_GetPosition(), X48_CONN_Notify_Position(), \ref time_offsets_file
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetPosition(_in_ XCONNECTION       connection,
							 _in_ XULONG			request_tag,
                             _out_ XDURATION        *pPosition_milli);
/*!<
  \Description: Gets the streaming position for this connection.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection
      \- request_tag  Tag identifying the request, to be used when returning the response in a notification
      \- pPosition_milli  Current position relative to the BOF, in milliseconds.
         Zero if status == XSTATUS_ASYNCHRONOUS
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_SetPosition(), XMW_CONN_GetDuration(), X48_CONN_Notify_Position(), \ref time_offsets_file
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_SetSpeed(_in_ XCONNECTION  connection,
                          _in_ XLONG        speed,
					      _in_ XULONG		request_tag);
/*!<
  \Description: Sets the streaming speed for this connection.
        The change is asynchronous; the actual speed that is set will be in the response notification.
		The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection
      \- speed  Speed to set
      \- request_tag  Tag identifying the request; to be used when returning the response in a notification
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_GetSpeed(), X48_CONN_Notify_Speed(), XMW_CONN_IsSpeedSupported()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetSpeed(_in_ XCONNECTION connection,
					      _in_ XULONG		request_tag,
                          _out_ XLONG       *pSpeed);
/*!<
  \Description: Gets the streaming speed for this connection.
		The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection
      \- request_tag  Tag identifying the request; to be used when returning the response in a notification
      \- pSpeed  current speed
         Zero if status == XSTATUS_ASYNCHRONOUS
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - XSTATUS_ASYNCHRONOUS if a notification is expected to follow
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_SetSpeed(), X48_CONN_Notify_Speed(), XMW_CONN_IsSpeedSupported()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_IsSpeedSupported(_in_ XCONNECTION   connection,
                                  _in_out_ XLONG         *pSpeed,
                                  _out_ XBOOL         *pIs_supported);
/*!<
  \Description: Checks if the specified speed is supported by the STB.
		The speed is specified in values of 1/1000 of normal speed. For example: 1000 = normal speed, -2000 = rewind at x2 speed.
  NOTE:	If the speed is supported (i.e., pIs_supported is returned XTRUE), the returned speed will not be checked in this function.
 	If pIs_supported is returned as XFALSE, the function determines the closest speed to the requested speed.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection
      \- pSpeed  IN - the speed to check, OUT - the closest supported speed if desired speed is not supported
      \- pIs_supported  XTRUE if the speed is supported, XFALSE if not
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_SetSpeed(), XMW_CONN_GetSpeed()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CONN_GetDuration (_in_ XCONNECTION connection,
							  _out_ XDURATION *pPosition_milli);
/*!<
  \Description: Gets the length in milliseconds of the stream that is associated with the specified connection.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection  Connection
      \- pPosition_milli  The position in milliseconds from the beginning to the end of the stream
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_GetPosition(), XMW_PROGRAM_GetDuration(), \ref time_offsets_file
\*===========================================================================*/


/*****************************************************************************/
/* XCONNECTION notify functions section */


/*===========================================================================*/
XSTATUS X48_CONN_Notify_Connected(_in_ XCONNECTION          connection,
                                  _in_ XCONN_CONNECT_RESULT reason);
/*!<
  \Description: Called by the MW to notify that a connection was configured.
	Can be called as a response to XMW_CONN_Configure() or unsolicited, if there
	are problems with the connection, while it is in "connecting" or "connected" states.
  \Called_By: Middleware
  \Parameters:
      \- connection  Connection
      \- reason  Result of the operation
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_Configure(), X48_CONN_Notify_Disconnected()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_CONN_Notify_Running(_in_ XCONNECTION        connection,
                                _in_ XCONN_RUN_RESULT   reason);
/*!<
  \Description: Called by the MW to notify that a connection is running.
	Can be called as a response to XMW_CONN_Run() or unsolicited, if there
	are problems with the connection, while it is in "recording" state.
  \Called_By: Middleware
  \Parameters:
      \- connection  Connection
      \- reason  Result of the operation
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_Run(), X48_CONN_Notify_Stopped()
\*===========================================================================*/


/*===========================================================================*/
XSTATUS X48_CONN_Notify_Stopped(_in_ XCONNECTION       connection,
                                _in_ XCONN_STOP_RESULT reason);
/*!<
  \Description: Called by the MW to notify that a connection was stopped.
	Can be called as a response to XMW_CONN_Stop() or unsolicited, if there
	are problems with the connection, while it is in "recording" state.
  \Called_By: Middleware
  \Parameters:
      \- connection  Connection
      \- reason  Result of the operation
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_Stop(), X48_CONN_Notify_Running()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_CONN_Notify_Disconnected(_in_ XCONNECTION connection,
									 _in_ XCONN_DISCONNECT_RESULT reason);
/*!<
  \Description: Called by the MW to notify that a connection was disconnected.
				The connection will not be valid after the function exits.
	Called as a response to XMW_CONN_FreeConn().
  \Called_By: Middleware
  \Parameters:
      \- connection   Connection
      \- reason   Result of the operation
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_FreeConn(), X48_CONN_Notify_Connected()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_CONN_Notify_Eof(_in_ XCONNECTION     connection,
                            _in_ XEOF_POSITION   begin_or_end);
/*!<
  \Description: Called by the MW to notify that a connection reached EOF or BOF.
  \Called_By: Middleware
  \Parameters:
      \- connection   Connection that reached an end of the file
      \- begin_or_end   Which end of the file has been reached
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_CONN_Notify_Speed(_in_ XCONNECTION connection,
                              _in_ XLONG       speed,
					      	  _in_ XULONG		request_tag);
/*!<
  \Description: Called by the MW to notify that a connection's streaming speed was changed.
  \Called_By: Middleware
  \Parameters:
      \- connection   Connection which changed speed
      \- speed   Current speed
      \- request_tag   Tag identifying the request for which a response is returned in this notification
					   XMW_SPEED_TAG_DEFAULT if the change was done spontaneously by the system
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_GetSpeed(), XMW_CONN_SetSpeed()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_CONN_Notify_Position(_in_ XCONNECTION    connection,
                                 _in_ XDURATION      position_milli,
					      		 _in_ XULONG		request_tag);
/*!<
  \Description: Called by the MW to notify that a connection's streaming position was changed.
  \Called_By: Middleware
  \Parameters:
      \- connection   Connection which changed position
      \- position_milli   Current position (in milliseconds) relative to BOF
      \- request_tag   Tag identifying the request for which a response is returned in this notification \n
					   XMW_OFFSET_TAG_DEFAULT if the change was done spontaneously by the system
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	  XMW_CONN_GetPosition(), XMW_CONN_SetPosition(), \ref time_offsets_file
\*===========================================================================*/


/*****************************************************************************/
/* XCONN_EVENT functions section */


/*===========================================================================*/
XSTATUS XMW_XCONN_EVENT_Monitor(_in_ XCONNECTION    connection);
/*!<
  \Description: Starts monitoring for events on the specified connection.
  \Called_By: XTV PVR Services
  \Parameters:
      \- connection   Connection to start monitoring
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_XCONN_EVENT_Notify_Status(_in_ XCONNECTION 		connection,
								  	_in_ XLOCATOR_EVENT  	*pEvent_reference,
								  	_in_ XCONN_EVENT_STATUS 	event_status);
/*!<
  \Description: Called by the MW to notify that the event on
    the connection being monitored has changed.
  \Called_By: Middleware
  \Parameters:
      \- connection   The connection that the event is on
      \- pEvent_reference   The event that is currently running on the connection, XNULL if not available
      \- event_status   The status of the event
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_XCONN_EVENT_Notify_Info(_in_ XCONNECTION    connection,
                                _in_ const XCONN_EVENT_INFO* info);
/*!<
  \Description: Called by the MW to notify of the latest information for
    the event on the specified connection.
  \Called_By: Middleware
  \Parameters:
      \- connection   Connection that the event is on
      \- info   Information about the event
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_XCONN_EVENT_Notify_LinkedInfo(_in_ XCONNECTION     connection,
                                      _in_ const XLOCATOR_EVENT* linked_event,
                                      _in_ const XCONN_EVENT_INFO*  event_info);
/*!<
  \Description: Called by the MW to notify of the linked information for
    the event on the specified connection.
  \Called_By: Middleware
  \Parameters:
      \- connection   Connection that the event is on
      \- linked_event   The linked event locator
      \- event_info   Information about the linked event
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/


/*****************************************************************************/
/* SEMS functions section */


/*===========================================================================*/
XSTATUS XMW_SEMS_GetMaxTotalMonitoredEvents(_out_ XUSHORT    *pMax);
/*!<
  \Description: Gets the maximum number of events that can be monitored.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pMax   The maximum number of monitored events
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_SEMS_GetTotalMonitoredEvents()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SEMS_GetTotalMonitoredEvents(_out_ XUSHORT    *pNum);
/*!<
  \Description:  Gets the number of events that are currently being monitored.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pNum   The current number of monitored events
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_SEMS_GetMaxTotalMonitoredEvents()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SEMS_MonitorOn (_in_ const XLOCATOR_EVENT 		*event_ref,
                            _in_ const XSEMS_WINDOW   		*nominal_schedule,
                            _in_ XSEMS_MONITOR_TYPE		monitor_type,
                            _out_ MW_SEMS_HANDLE        *pMw_event_handle);
/*!<
  \Description: Starts monitoring of the specified event.
  \Called_By: XTV PVR Services
  \Parameters:
      \- event_ref   The event to start monitoring
      \- nominal_schedule   The period to monitor, XNULL if unknown
      \- monitor_type   Bitmask of monitoring type flags (e.g. XSEMS_MONITOR_TYPE_SCHEDULE_CHANGE).
      \- pMw_event_handle   MW handle to identify this SEMS event, or
        MW_SEMS_HANDLE_INVALID if the function failed
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_SEMS_MonitorOff()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SEMS_GetChangedEventInfo(_out_ MW_SEMS_HANDLE   *pMw_event_handle,
							  		_out_ XSEMS_EVENT_INFO 	*pEvent_info,
							  		_out_ XSEMS_CHANGE    	*pChange_reason);
/*!<
  \Description: Gets the next SEMS event that has changed and the information relevant to this change.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pMw_event_handle   The SEMS handle of the monitored event which had changed
      \- pEvent_info   The new information for the event
      \- pChange_reason   The type of information change
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 X48_SEMS_Notify_Changed()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SEMS_MonitorOff (_in_ MW_SEMS_HANDLE  mw_event_handle);
/*!<
  \Description: Stops monitoring of the specified SEMS event.
  \Called_By: XTV PVR Services
  \Parameters:
      \- mw_event_handle   The SEMS event handle
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_SEMS_MonitorOn(), XMW_SEMS_ClearAll()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_SEMS_ClearAll (void);
/*!<
  \Description: Clears the monitored events list.
  \Called_By: XTV PVR Services
  \Parameters:
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_SEMS_MonitorOff()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_SEMS_Notify_Changed(void);
/*!<
  \Description: Called by the MW to notify that some of the
    SEMS events information has changed.
  \Called_By: Middleware
  \Parameters:
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_SEMS_GetChangedEventInfo()
\*===========================================================================*/


/*****************************************************************************/
/* TIME functions section */


/*===========================================================================*/
XSTATUS XMW_TIME_GetCurrent(_out_ XTIME *pTime);
/*!<
  \Description: Gets the current system time.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pTime   The current time
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - XSTATUS_NOT_AVAILABLE  If the time is not currently available. The TV
 				Core will notify XTV PVR Services as soon as the time becomes available
 				using the X48_TIME_Notify_Available() notification..
        - Other XSTATUS value if an error occurred.
  \See Also:
	 X48_TIME_Notify_Available()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS X48_TIME_Notify_Available(_in_ const XTIME *time);
/*!<
  \Description: Called by the MW to notify that time is available in the system .
  \Called_By: Middleware
  \Parameters:
      \- time   The current time
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_TIME_GetCurrent()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_TIME_ConvertToLocal (_in_ XTIME utc_time,
							   _out_ XTIME *pLocal_time);
/*!<
  \Description: Converts UTC time to local time.
  \Called_By: XTV PVR Services
  \Parameters:
      \- utc_time   The UTC time to be converted
      \- pLocal_time   The UTC time converted to local time
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - XSTATUS_NOT_AVAILABLE  If the time is not currently available.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_TIME_ConvertToUTC()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_TIME_ConvertToUTC (_in_ XTIME local_time,
							   _out_ XTIME *pUtc_time);
/*!<
  \Description: Converts local time to UTC time.
  \Called_By: XTV PVR Services
  \Parameters:
      \- local_time   The local time to be converted
      \- pUtc_time   The local time converted to UTC time
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - XSTATUS_NOT_AVAILABLE  If the time is not currently available.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_TIME_ConvertToLocal()
\*===========================================================================*/


/*****************************************************************************/
/* ALARM functions section */

/*===========================================================================*/
XSTATUS XMW_ALARM_Set(_in_ const XDURATION           time_offset,
                            _in_ MW_ALARM_CALLBACK   *pCb_function,
							_out_ MW_ALARM_TAG *pAlarm_tag);
/*!<
  \Description: Sets an alarm to go off at the specified time offset relative to the current time.
  \Called_By: XTV PVR Services
  \Parameters:
      \- time_offset   The time at which the alarm is required, relative to the current time (milliseconds)
      \- pCb_function   The callback function to be called at the alarm time
      \- pAlarm_tag   The tag identifying the alarm request
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_ALARM_Cancel()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_ALARM_Cancel(_in_ MW_ALARM_TAG               alarm_tag);
/*!<
  \Description: Cancels an alarm which was previously set. The alarm
				is identified by its tag.
  \Called_By: XTV PVR Services
  \Parameters:
      \- alarm_tag   The identifying tag of the alarm.
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_ALARM_Set(), XMW_ALARM_CancelAll()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_ALARM_Query(_in_  MW_ALARM_TAG         alarm_tag,
                        _out_ XDURATION           *remaining_time,
                        _out_ MW_ALARM_CALLBACK   **ppCb_function);
/*!<
  \Description:  Query the details of the alarm identified by the given tag.
  \Called_By: XTV PVR Services
  \Parameters:
      \- alarm_tag   The identifying tag of the alarm.
      \- remaining_time   The time remaining from the current time until the alarm time (milliseconds).
      \- ppCb_function   Pointer to the callback function which will be called at the alarm time.
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_ALARM_CancelAll(void);
/*!<
  \Description: Cancels all the alarms previously set via the XT-T048 alarm API requests.
  \Called_By: XTV PVR Services
  \Parameters:
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_ALARM_Cancel()
\*===========================================================================*/

/*****************************************************************************/
/* LED functions section */


/*===========================================================================*/
XSTATUS XMW_LED_Request(_in_ XLED_REQUEST	request);
/*!<
  \Description: Sets the status of a front pannel LED.
  \Called_By: XTV PVR Services
  \Parameters:
      \- request   The parameters for the LED request
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/


/*********************************************************************/
/* PROGRAM functions section */


/*===========================================================================*/
XSTATUS XMW_PROGRAM_Delete (_in_ const XLOCATOR_FILE *pFile);
/*!<
  \Description: Deletes a program from the disk.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pFile   The file locator
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_PROGRAM_GetSize (_in_ const XLOCATOR_FILE *pFile,
                             _out_ XULONG *pSize);
/*!<
  \Description: Gets the size of a program on the disk.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pFile   The file locator
      \- pSize   Length of the program (in kilobytes)
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_PROGRAM_GetDuration()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_PROGRAM_GetDuration (_in_ const XLOCATOR_FILE *pFile,
                             	_out_ XDURATION		*pDuration);
/*!<
  \Description: Gets the duration of a program on the disk.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pFile   The file locator
      \- pDuration   The duration of the program (in milliseconds)
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_PROGRAM_GetSize(), XMW_CONN_GetDuration(), \ref time_offsets_file
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_PROGRAM_Cut (_in_ const XLOCATOR_FILE					*pFile,
						 _in_ XPOSITION_OFFSET 				from_where,
						 _in_ XDURATION						cut_position,
						 _out_ XDURATION						*pReal_cut_position);
/*!<
  \Description: Cuts a part of a program.
	Currently, cut can be made only from the beginning of the program. Cutting from
 	the end can only be made on the whole program.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pFile  The file locator
      \- from_where   Where the cut position is relative to
      \- cut_position   The cut position (in milliseconds)
      \- pReal_cut_position   The duration of the cut program (in milliseconds)
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_PROGRAM_CutAndSave()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_PROGRAM_CutAndSave (
				   _in_ const XLOCATOR_FILE					*pFile,
				   _in_ const XLOCATOR_FILE					*pSave_file,
					_in_ XPOSITION_OFFSET 				from_where,
					_in_ XDURATION						cut_position,
					_out_ XDURATION						*pReal_cut_position);
/*!<
  \Description: Cuts a part of a program and saves it as another program.
	Currently, cut can be made only from the beginning of the program. Cutting from
 	the end can only be made on the whole program, and it is equivalent to renaming the program.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pFile   Locator of the file to be cut
      \- pSave_file   Locator of the file it is to be saved to.
      \- from_where   Where the cut position is relative to
      \- cut_position   The cut position (in milliseconds)
      \- pReal_cut_position   The offset position from BOF, where the file was actually cut (in milliseconds).
  	\Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	 XMW_PROGRAM_Cut()
\*===========================================================================*/


/*****************************************************************************/
/* LOCATOR functions section */


/*===========================================================================*/
XSTATUS XMW_LOCATOR_GetType(_in_ const XLOCATOR    *pLocator,
                                  _out_ XUCHAR      *pLocator_type);
/*!<
  \Description: Gets the type of the specified XLOCATOR.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pLocator   The locator whose type is requested
      \- pLocator_type   The type of the locator
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_GetMWInfo(_in_ const XLOCATOR *pLocator, _out_ MW_XLOCATOR_INFO *pMw_locator_info);
/*!<
  \Description: Retrieves MW-specific information regarding the specified locator.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pLocator   The locator whose MW information is requested
      \- pMw_locator_info   The locator's MW-specific information
		NOTE: struct MW_XLOCATOR_INFO is defined in tv_core.h
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_IsSame (
							_in_ const 	XLOCATOR				*pFirst_locator,
							_in_ const 	XLOCATOR				*pSecond_locator,
							_out_ XBOOL					*pIs_same);
/*!<
  \Description: Checks if two locators are the same.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pFirst_locator   First locator
      \- pSecond_locator   Second locator
      \- pIs_same   XTRUE if both locators are the same, XFALSE if not
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
  \See Also:
	XMW_LOCATOR_EVENT_IsSame(), XMW_LOCATOR_FILE_IsSame(), XMW_LOCATOR_DECODER_IsSame(),
 	XMW_LOCATOR_IsSameService()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_IsLegal( _in_ XLOCATOR    *pLocator, _out_ XBOOL *pIs_legal);
/*!<
  \Description: Checks whether the specified locator is a legal locator.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pLocator   Locator to check
      \- pIs_legal XTRUE if the locator is legal\n
					 XFALSE if the locator is not legal
   \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_EVENT_IsLegal(), XMW_LOCATOR_FILE_IsLegal(), XMW_LOCATOR_DECODER_IsLegal()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_Copy (_out_ 	XLOCATOR				*pDest_locator,
				_in_ const 	XLOCATOR				*pSource_locator);
/*!<
  \Description: Copies one locator to another.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pDest_locator Destination locator
      \- pSource_locator Source locator
   \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_EVENT_Copy(), XMW_LOCATOR_FILE_Copy(), XMW_LOCATOR_DECODER_Copy()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_MakeEvent(_in_ XBOOL     	valid_event_id,
                              _in_ MW_EVENT_REF  mw_event_ref,
                              _out_ XLOCATOR  	*pEvent_ref);
/*!<
  \Description: Creates an XLOCATOR describing the event or the service, based on the data provided.
  \Called_By: XTV PVR Services
  \Parameters:
      \- valid_event_id   Identifies if the event_id parameter is valid:\n
							XTRUE		The event_id is valid (i.e., the locator refers to a specific event)\n
							XFALSE		The event_id is not valid (i.e., the locator refers to a service).
      \- mw_event_ref   Event reference in MW format
      \- pEvent_ref   Event locator
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS Value if an error occurred.
 \See Also:
	XMW_LOCATOR_ReadEvent(), XMW_LOCATOR_EVENT_Make()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_ReadEvent(_in_ const XLOCATOR  		*event_ref,
                                    _out_ XBOOL     		*pValid_event_id,
                              		_out_ MW_EVENT_REF  	*pMw_event_ref);
/*!<
  \Description: Retrieves the data from the XLOCATOR that describes an event
 				or a service.
  \Called_By: XTV PVR Services
  \Parameters:
      \- event_ref   event locator
      \- pValid_event_id   Identifies if the event_id parameter is valid:\n
							XTRUE		The event_id is valid (i.e. the locator refers to a specific event)\n
							XFALSE		The event_id is not valid (i.e. the locator refers to a service).
      \- pMw_event_ref   Event reference in MW format
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_MakeEvent(), XMW_LOCATOR_EVENT_Read()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_EVENT_Make(_in_ XBOOL           	valid_event_id,
                               _in_ MW_EVENT_REF  	mw_event_ref,
                               _out_ XLOCATOR_EVENT  	*pEvent_ref);
/*!<
  \Description: Creates an XLOCATOR_EVENT describing the event or the service from the data
 				provided.
  \Called_By: XTV PVR Services
  \Parameters:
      \- valid_event_id   Identifies if the event_id parameter is valid:\n
							XTRUE		The event_id is valid (i.e., the locator refers to a specific event)\n
							XFALSE		The event_id is not valid (i.e., the locator refers to a service).
      \- mw_event_ref   Event reference in MW format
      \- pEvent_ref   Event locator
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_EVENT_Read(), XMW_LOCATOR_MakeEvent()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_EVENT_Read(_in_ const XLOCATOR_EVENT  *event_ref,
                                     _out_ XBOOL           *pValid_event_id,
                              		 _out_ MW_EVENT_REF  	*pMw_event_ref);
/*!<
  \Description: Retrieves the data from the XLOCATOR_EVENT that describes an event
 				or a service.
  \Called_By: XTV PVR Services
  \Parameters:
      \- event_ref   Event locator
      \- pValid_event_id   Identifies if the event_id parameter is valid:\n
							XTRUE		The event_id is valid (i.e. the locator refers to a specific event)\n
							XFALSE		The event_id is not valid (i.e. the locator refers to a service).
      \- pMw_event_ref   Event reference in MW format
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_EVENT_Make(), XMW_LOCATOR_ReadEvent()
\*===========================================================================*/

/*===========================================================================*/
XLOCATOR* XMW_LOCATOR_MakeFromLocatorEvent(_in_ const XLOCATOR_EVENT *event,
                                                 _out_ XLOCATOR       *pEvent_ref);
/*!<
  \Description: Creates an XLOCATOR from an XLOCATOR_EVENT. This function can be
			   used only by native level clients, since it returns a pointer to
			   the event_ref.
  \Called_By: XTV PVR Services
  \Parameters:
      \- event   Event locator in XLOCATOR_EVENT format
      \- pEvent_ref   Event locator in XLOCATOR format
  \Returns:
 		- Pointer to pEvent_ref
 \See Also:
	XMW_LOCATOR_MakeFromLocatorEvent_External(), XMW_LOCATOR_EVENT_MakeFromLocator()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_MakeFromLocatorEvent_External(_in_ const XLOCATOR_EVENT *event,
                                         _out_ XLOCATOR       *pEvent_ref);
/*!<
  \Description: Creates an XLOCATOR from an XLOCATOR_EVENT, returning XSTATUS, for use by
				external components.
  \Called_By: XTV PVR Services
  \Parameters:
      \- event   Event locator in XLOCATOR_EVENT format
      \- pEvent_ref   Event locator in XLOCATOR format
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_MakeFromLocatorEvent(), XMW_LOCATOR_EVENT_MakeFromLocator()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_EVENT_MakeFromLocator(_in_ const XLOCATOR *event,
                                         _out_ XLOCATOR_EVENT        *pEvent_ref);
/*!<
  \Description: Creates an XLOCATOR_EVENT from an XLOCATOR that contains an event locator.
  \Called_By: XTV PVR Services
  \Parameters:
      \- event   Locator in XLOCATOR format
      \- pEvent_ref   Event locator in XLOCATOR_EVENT format
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_MakeFromLocatorEvent_External(), XMW_LOCATOR_MakeFromLocatorEvent()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_EVENT_IsSame (
							_in_ const 	XLOCATOR_EVENT				*pFirst_locator,
							_in_ const 	XLOCATOR_EVENT				*pSecond_locator,
							_out_ XBOOL					*pIs_same);
/*!<
  \Description: Checks if two event locators are the same.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pFirst_locator   First locator
      \- pSecond_locator   Second locator
      \- pIs_same   XTRUE if both locators are the same, XFALSE if not
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_IsSame(), XMW_LOCATOR_IsSameService()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_EVENT_IsLegal( _in_ XLOCATOR_EVENT    *pLocator, _out_ XBOOL *pIs_legal);
/*!<
  \Description: Checks whether a given event locator is a legal event locator.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pLocator   Event locator to check
      \- pIs_legal XTRUE if the locator is legal
   \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_IsLegal()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_EVENT_Copy (_out_ 	XLOCATOR_EVENT				*pDest_locator,
				_in_ const 	XLOCATOR_EVENT				*pSource_locator);
/*!<
  \Description: Copies one event locator to another.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pDest_locator: Destination event locator
      \- pSource_locator: Source event locator
   \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_Copy()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_IsSameService (
							_in_ const 	XLOCATOR_EVENT	*pFirst_locator,
							_in_ const 	XLOCATOR_EVENT	*pSecond_locator,
							_out_ XBOOL			*pIs_same_service);
/*!<
  \Description: Check if both event locators refer to same service.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pFirst_locator   First locator
      \- pSecond_locator   Second locator
      \- pIs_same_service   XTRUE if both locators refer to the same service, XFALSE if not
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_IsSame(), XMW_LOCATOR_EVENT_IsSame()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_MakeFile(_in_ const XCDATA      *file_name,
                                    _in_ XUCHAR      file_open_type,
                                    _out_ XLOCATOR    *pFile_ref);
/*!<
  \Description: Creates an XLOCATOR describing the file from the data provided.
  \Called_By: XTV PVR Services
  \Parameters:
      \- file_name   Name of the file
      \- file_open_type   File open mode (for example, XFILE_OPEN_MODE_LINEAR_APPEND)
      \- pFile_ref   Locator for the specified file
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_ReadFile(), XMW_LOCATOR_FILE_Make()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_ReadFile(_in_ const XLOCATOR *file_ref,
                                    _out_ XUCHAR   *pFile_open_type,
                                    _out_ XDATA    *pFile_name);
/*!<
  \Description: Retrieves the data from the XLOCATOR that describes a file.
  \Called_By: XTV PVR Services
  \Parameters:
      \- file_ref   File locator
      \- pFile_open_type   File open mode (for example, XFILE_OPEN_MODE_LINEAR_APPEND)
      \- pFile_name   Name of the file
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_MakeFile(), XMW_LOCATOR_FILE_Read()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_FILE_Make(_in_ const XCDATA      *file_name,
                                    _in_ XUCHAR      file_open_type,
                                    _out_ XLOCATOR_FILE    *pFile_ref);
/*!<
  \Description: Creates an XLOCATOR_FILE describing the file from the data
 				provided.
  \Called_By: XTV PVR Services
  \Parameters:
      \- file_name   Name of the file
      \- file_open_type   File open mode (for example, XFILE_OPEN_MODE_LINEAR_APPEND)
      \- pFile_ref   Locator for the specified file
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_MakeFile(), XMW_LOCATOR_FILE_Read()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_FILE_Read(_in_ const XLOCATOR_FILE *file_ref,
                                    _out_ XUCHAR   *pFile_open_type,
                                    _out_ XDATA    *pFile_name);
/*!<
  \Description: Gets the data from the XLOCATOR_FILE structure.
  \Called_By: XTV PVR Services
  \Parameters:
      \- file_ref   File locator
      \- pFile_open_type   File open mode (for example, XFILE_OPEN_MODE_LINEAR_APPEND)
      \- pFile_name   Name of the file
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_ReadFile(), XMW_LOCATOR_FILE_Make()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_MakeFromLocatorFile(_in_ const XLOCATOR_FILE *pFile,
                                         _out_ XLOCATOR       *pXloc);
/*!<
  \Description: Creates an XLOCATOR from an XLOCATOR_FILE, returning XSTATUS.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pFile   File locator in XLOCATOR_FILE format
      \- pXloc   File locator in XLOCATOR format
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_FILE_MakeFromLocator()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_FILE_MakeFromLocator(_in_ const XLOCATOR *pXloc,
                                         _out_ XLOCATOR_FILE        *pFile);
/*!<
  \Description: Creates an XLOCATOR_FILE from an XLOCATOR that contains a file locator.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pXloc   Locator in XLOCATOR format
      \- pFile   File locator in XLOCATOR_FILE format
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_MakeFromLocatorFile()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_FILE_IsSame (
							_in_ const 	XLOCATOR_FILE				*pFirst_locator,
							_in_ const 	XLOCATOR_FILE				*pSecond_locator,
							_out_ XBOOL					*pIs_same);
/*!<
  \Description: Checks if two file locators are the same.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pFirst_locator   First locator
      \- pSecond_locator   Second locator
      \- pIs_same   XTRUE if both locators are the same, XFALSE if not
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_IsSame()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_FILE_IsLegal( _in_ XLOCATOR_FILE    *pLocator, _out_ XBOOL *pIs_legal);
/*!<
  \Description: Checks whether a given file locator is a legal file locator.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pLocator   File locator to check
      \- pIs_legal XTRUE if the locator is legal, XFALSE if not
   \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_IsLegal()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_FILE_Copy (_out_ 	XLOCATOR_FILE				*pDest_locator,
				_in_ const 	XLOCATOR_FILE				*pSource_locator);
/*!<
  \Description: Copies one file locator to another.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pDest_locator Destination file locator
      \- pSource_locator Source file locator
   \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_Copy()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_MakeDecoder(_in_ const XULONG     decoder_id,
                                       _out_ XLOCATOR    *pDecoder_locator);
/*!<
  \Description: Creates an XLOCATOR describing the decoder from the data
 				provided.
  \Called_By: XTV PVR Services
  \Parameters:
      \- decoder_id   Identifier of a decoder; 0 for the default decoder (if one exists in the system)
      \- pDecoder_locator   The decoder's locator
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_ReadDecoder(), XMW_LOCATOR_DECODER_Make()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_ReadDecoder(_in_ const XLOCATOR *decoder_locator,
                                       _out_ XULONG    *pDecoder_id);
/*!<
  \Description: Retrieves the data from the XLOCATOR that describes a decoder.
  \Called_By: XTV PVR Services
  \Parameters:
      \- decoder_locator   The decoder's locator
      \- pDecoder_id   Identifier of a decoder; 0 for the default decoder (if one exists in the system)
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_MakeDecoder(), XMW_LOCATOR_DECODER_Read()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_DECODER_Make(_in_ const XULONG     decoder_id,
                                       _out_ XLOCATOR_DECODER    *pDecoder_locator);
/*!<
  \Description: Puts the data provided into the XLOCATOR_DECODER format.
  \Called_By: XTV PVR Services
  \Parameters:
      \- decoder_id   identifier of a decoder; 0 for the default decoder (if one exists in the system)
      \- pDecoder_locator   The decoder's locator
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_MakeDecoder(), XMW_LOCATOR_DECODER_Read()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_DECODER_Read (_in_ const XLOCATOR_DECODER *decoder_locator,
                                       _out_ XULONG    *pDecoder_id);
/*!<
  \Description: Gets the data from the XLOCATOR_DECODER structure.
  \Called_By: XTV PVR Services
  \Parameters:
      \- decoder_locator   The decoder's locator
      \- pDecoder_id   Identifier of a decoder; 0 for the default decoder (if one exists in the system)
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_DECODER_Make(), XMW_LOCATOR_ReadDecoder()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_MakeFromLocatorDecoder(_in_ const XLOCATOR_DECODER *pDecoder,
                                         _out_ XLOCATOR       *pXloc);
/*!<
  \Description: Creates an XLOCATOR from an XLOCATOR_DECODER, returning XSTATUS.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pDecoder   The decoder's locator in XLOCATOR_DECODER format
      \- pXloc   The decoder's locator in XLOCATOR format
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_DECODER_MakeFromLocator()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_DECODER_MakeFromLocator(_in_ const XLOCATOR *pXloc,
                                         _out_ XLOCATOR_DECODER        *pDecoder);
/*!<
  \Description: Creates an XLOCATOR_DECODER from an XLOCATOR which contains a decoder locator.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pXloc   Locator in XLOCATOR format
      \- pDecoder   Decoder locator in XLOCATOR_DECODER format
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_MakeFromLocatorDecoder()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_DECODER_IsSame (
							_in_ const 	XLOCATOR_DECODER				*pFirst_locator,
							_in_ const 	XLOCATOR_DECODER				*pSecond_locator,
							_out_ XBOOL					*pIs_same);
/*!<
  \Description: Checks whether two decoder locators are the same.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pFirst_locator   First locator
      \- pSecond_locator   Second locator
      \- pIs_same   XTRUE if both locators are the same, XFALSE if not
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_IsSame()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_DECODER_IsLegal( _in_ XLOCATOR_DECODER    *pLocator, _out_ XBOOL *pIs_legal);
/*!<
  \Description: Checks whether a given decoder locator is a legal decoder locator.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pLocator   The decoder locator to check
      \- pIs_legal XTRUE if the locator is legal, XFALSE if it is not
   \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_IsLegal()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_DECODER_Copy (_out_ 	XLOCATOR_DECODER				*pDest_locator,
				_in_ const 	XLOCATOR_DECODER				*pSource_locator);
/*!<
  \Description: Copies one decoder locator to another.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pDest_locator  Destination decoder locator
      \- pSource_locator  Source decoder locator
   \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_LOCATOR_Copy()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_LOCATOR_MakeNull( _out_ XLOCATOR    *pNull_locator);
/*!<
  \Description: Generates a null locator.
  \Called_By: XTV PVR Services
  \Parameters:
      \- pNull_locator   A null locator
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
\*===========================================================================*/

/*****************************************************************************/
/* CA functions section */

/*===========================================================================*/
XSTATUS XMW_CA_Request(_in_ XMW_CA_REQUEST_INFO *pRequest_info, _in_ XULONG request_tag);
/*!<
  \Description: Makes a CA-related request.
			This function may be asynchronous, depending on the type of the request. If it is asynchronous, the
 			response will be returned in X48_Notify_CA_Request().
  \Called_By: XTV PVR Services

  \Parameters:
      \- pRequest_info   The request parameters
      \- request_tag   The tag identifying the request, to be used when returning the response in the notification
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_CA_CancelRequest(), X48_Notify_CA_Request()
\*===========================================================================*/

/*===========================================================================*/
XSTATUS XMW_CA_CancelRequest (_in_ XULONG request_tag);
/*!<
  \Description: Stops a CA related request.
  \Called_By: XTV PVR Services
  \Parameters:
      \- request_tag   The tag identifying the request
  \Returns:
        - XSTATUS_OK             Upon successful completion.
        - Other XSTATUS value if an error occurred.
 \See Also:
	XMW_CA_Request()
\*===========================================================================*/

/*===========================================================================*/
void X48_Notify_CA_Request (_in_ XMW_CA_REQUEST_RESPONSE *pResponse, _in_ XULONG request_tag);
/*!<
  \Description: Called by the MW in response to the XMW_CA_Request() call.
  \Called_By: Middleware
  \Parameters:
      \-  pResponse   XTRUE if the purchase packets a check was requested for indicate that the related
						program is convertible
      \-  request_tag   The identifying tag from the XMW_CA_Request() call
  \Returns: void
 \See Also:
	XMW_CA_Request()
\*===========================================================================*/

/*===========================================================================*/
void X48_Notify_CA_Message (_in_ XULONG event_id, _in_ XULONG event_payload_handle);
/*!<
  \Description: Called by the MW for passing verifier notifications to the PSC.
  \Called_By: Middleware
  \Parameters:
      \-  event_id   The event ID as sent by the verifier
      \-  event_payload_handle   The event payload handle as sent by the verifier
  \Returns:
 	- void
\*===========================================================================*/

#endif  /* XT_T048_H */

