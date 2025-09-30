#ifndef AMS_GENERIC_API_H
#define AMS_GENERIC_API_H

#define AMS_NETWORK_PARTITION_ID	((unsigned char)0)
#define AMS_USER_PARTITION_ID		((unsigned char)1)
#define AMS_API_INVALID_SRM_SESSION_ID     0xFFFFFFFFu

#define	CHANNEL_NAME_MAX_LEN	32
#define ASSET_ID_MAX_LEN		255
#define	PRIVATE_DATA_MAX_LEN	255
#define	MAC_ADDRESS_MAX_LEN	16
#define	VOD_CONTENT_ID_MAX_LEN		255
#define IP_ADDR_LEN 40
#define MAX_STR_LEN 40
#define UNSIGNED_INT_MAX_LEN 40
#define ASSET_TITLE_MAX_LEN 128
#define VOD_SERVICE_URI_MAX_LEN 512
#define OSD_ID_MAX_LEN 40u
#define AMS_TEXT_GEN(...) __VA_ARGS__
/*
#define	ASSET_URL_MAX_LEN		256
*/

typedef unsigned long AMS_API_PARAM_DATA_HANDLE;
#define AMS_API_PARAM_DATA_HANDLE_MAX 10U
#define AMS_API_PARAM_DATA_HANDLE_NULL ((AMS_API_PARAM_DATA_HANDLE)AMS_API_PARAM_DATA_HANDLE_MAX)


/** @brief AMS CLIENTS message group.
*/
typedef enum _AMS_API_DATA_CLIENTS_MSG{
	AMS_API_DATA_CLIENTS_MSG_NONE				= 0x00,
	AMS_API_DATA_CLIENTS_MSG_LIVE_VIEWING		= 0x01,
	AMS_API_DATA_CLIENTS_MSG_PLAYBACK			= 0x02,
	AMS_API_DATA_CLIENTS_MSG_VOD				= 0x04,
	AMS_API_DATA_CLIENTS_MSG_EPG				= 0x08,
	AMS_API_DATA_CLIENTS_MSG_SYSTEM_FAILURES	= 0x10,
	AMS_API_DATA_CLIENTS_MSG_OSDS				= 0x20,
	AMS_API_DATA_CLIENTS_MSG_RECORDING			= 0x40,
    AMS_API_DATA_CLIENTS_MSG_ALL				= 0xFFFF

}AMS_API_DATA_CLIENTS_MSG;

#define ENUM_AMS_API_STATUS_LIST AMS_TEXT_GEN(\
/* N.B. If you change this enum pls update _AmsApiStatusName and os_ams_status_2_ams_api_status !!! */\
	AMS_API_STATUS_OK		= 0, /* Complete successfully */\
	AMS_API_STATUS_FAILURE	= 1, /* General failure */\
	AMS_API_WRONG_PARAM		= 2, /* Parameter error */\
	AMS_API_QUEUE_FULL		= 3, /* The event queue is full and the event will not be logged */\
	AMS_API_NOT_INITIALIZED	= 4, /* The AMS Engine has not been initialized */\
	AMS_API_STATUS_LAST		=5\
)

typedef enum _AMS_API_STATUS
{
	ENUM_AMS_API_STATUS_LIST
} AMS_API_STATUS;

typedef enum _AMS_API_REPORTING_COMP
{
	AMS_API_REPORTING_COMP_UNDEF = 0,	/* undefined value */
	AMS_API_REPORTING_COMP_MIDDLEWARE,	/* Middleware */
	AMS_API_REPORTING_COMP_EPG,         /* EPG */
	AMS_API_REPORTING_COMP_APPLICATION,	/* Interactive application */
	AMS_API_REPORTING_COMP_VERIFIER,	/* Verifier */
	AMS_API_REPORTING_COMP_XTV,			/* XTV component */
	AMS_API_REPORTING_COMP_OTHER,		/* Other components */
	AMS_API_EVENT_SOURCE_LAST			/* The last value */
} AMS_API_REPORTING_COMP;


#define ENUM_AMS_API_EVENT_TYPE_LIST AMS_TEXT_GEN(\
	AMS_API_EVENT_UNDEF = 0,\
	/* STB Events */\
	AMS_API_EVENT_TYPE_POWER_UP,			/* STB power up */\
	/* Live Events */\
	AMS_API_EVENT_TYPE_PROGRAM_ON,			/* Tune to the channel */\
	AMS_API_EVENT_TYPE_PROGRAM_OFF,			/* Tune away from the channel */\
	AMS_API_EVENT_TYPE_LIVE_OFF,			/* Live connection destroyed */\
	/* STB Events */\
	AMS_API_EVENT_TYPE_STANDBY_IN,			/* Enter standby mode */\
	AMS_API_EVENT_TYPE_STANDBY_OUT,			/* Exit standby mode */\
	/* Audio, Video, and Data Stream Events */\
	AMS_API_EVENT_TYPE_STREAM_ON,			/* Open new stream */\
	AMS_API_EVENT_TYPE_STREAM_OFF,			/* Close stream */\
	AMS_API_EVENT_TYPE_VIDEO_STATUS,		/* Video status change */\
\
	/* Playback Events */\
	AMS_API_EVENT_TYPE_PLAY_ON,				/* Start playback */\
	AMS_API_EVENT_TYPE_OFFSET,				/* Change play location */\
	AMS_API_EVENT_TYPE_SPEED,				/* Change speed  */\
	AMS_API_EVENT_TYPE_PDL_ACCESS_FAILED,	/* PDL access failure */\
	AMS_API_EVENT_TYPE_PLAY_EOF,			/* End of playback file */\
	AMS_API_EVENT_TYPE_PLAY_OFF,			/* Play connection destroyed */\
	/* DVR Events */\
	AMS_API_EVENT_TYPE_RECORDING,			/* Recording ended */\
	AMS_API_EVENT_TYPE_PARTIAL_RECORDING,	/* Partial Recording ended */\
	AMS_API_EVENT_TYPE_RECORDING_FAILED,	/* Failed Recording  */\
	AMS_API_EVENT_TYPE_RECORDING_CANCEL,	/* Recording cancel */\
	AMS_API_EVENT_TYPE_DELETION,			/* Event deleted from the disk */\
	/* STB Events */\
	AMS_API_EVENT_TYPE_SIGNAL_LOSS,			/* Signal loss */\
	AMS_API_EVENT_TYPE_SIGNAL_LOCK,			/* Signal lock */\
	AMS_API_EVENT_TYPE_COMPONENT_DATA,		/* Data from STB component */\
	AMS_API_EVENT_TYPE_PROFILE_UPDATE,		/* Update STB profile */\
	/* Application Events */\
	AMS_API_EVENT_TYPE_APP_START,			/* Application launch */\
	AMS_API_EVENT_TYPE_APP_END,				/* Application exit */\
	AMS_API_EVENT_TYPE_APP_DATA,			/* Application send data */\
	/* CA info event */\
	AMS_API_EVENT_TYPE_CA_STATUS_CHANGED,   /* When CA Status changed */\
	/* Viewing events */\
	AMS_API_EVENT_TYPE_LIVE_VIEWING_START,	/* Live viewing start */\
	AMS_API_EVENT_TYPE_LIVE_VIEWING_END,	/* Live viewing end */\
	AMS_API_EVENT_TYPE_PLAY_VIEWING_START,	/* Playback start */\
	AMS_API_EVENT_TYPE_PLAY_VIEWING_END,    /* Playback end */\
	AMS_API_EVENT_TYPE_PROGRAM_INFO_UPDATE, /* system information updated for live viewing*/\
	AMS_API_EVENT_TYPE_PLAY_INFO_UPDATE,    /*  system information updated for playback viewing*/\
	AMS_API_EVENT_TYPE_UPDATE_STB_ID,        /* send STB ID to the UAM */ \
	AMS_API_EVENT_TYPE_UPDATE_CRID,\
	AMS_API_EVENT_TYPE_AMS_PROXY_PARAMS,\
	AMS_API_EVENT_TYPE_AMS_CALLBACK_FAILURE,\
	/* RENG Events */\
	AMS_API_EVENT_TYPE_BOOKING,\
	AMS_API_EVENT_TYPE_TIME_BASED_BOOKING,\
	AMS_API_EVENT_TYPE_AUTOMATIC_BOOKING,\
	AMS_API_EVENT_TYPE_SET_REMINDER,        \
	AMS_API_EVENT_TYPE_ACCESS_ASSET_INFO,\
	AMS_API_EVENT_TYPE_PURCHASE,\
	AMS_API_EVENT_TYPE_FAVORITES_CHANGE,\
	AMS_API_EVENT_TYPE_TUNE_REQUESTED,\
	AMS_API_EVENT_TYPE_SCREEN_NAVIGATION,\
	AMS_API_EVENT_TYPE_OSD_DISPLAYED,\
	AMS_API_EVENT_TYPE_DESCRAMBLING_STATUS,\
	/* VOD events */\
	AMS_API_EVENT_TYPE_VOD_PLAY_START,\
	AMS_API_EVENT_TYPE_VOD_SESSION_SETUP_STATUS,\
	AMS_API_EVENT_TYPE_VOD_QAM_TUNING_STATUS,\
	AMS_API_EVENT_TYPE_VOD_PUMP_STATUS, \
	AMS_API_EVENT_TYPE_SESSION_CREATE,\
	AMS_API_EVENT_TYPE_SESSION_DESTROY,\
	AMS_API_EVENT_TYPE_IMMEDIATE_CALLBCAK,\
	AMS_API_EVENT_TYPE_PERSONALIZATION_FLAGS,\
	/* Advertising Events */\
	AMS_API_EVENT_TYPE_ADT_UPDATE,			/* ADT Version updated */\
	AMS_API_EVENT_TYPE_ATRRIBUTE_UPDATE,	/* The Ads profile updates */\
	AMS_API_EVENT_TYPE_AD_RECORDED,			/* Ad data recorded */\
	AMS_API_EVENT_TYPE_AD_DELETION,			/* Ad data deleted */\
	AMS_API_EVENT_TYPE_AD_SUBS_FAILED,		/* Ad substitution failed */\
	AMS_API_EVENT_TYPE_NDS_DYNAMIC_ENTRY_START,\
	AMS_API_EVENT_TYPE_NDS_DYNAMIC_ENTRY_STOP,\
	AMS_API_EVENT_TYPE_NDS_DYNAMIC_ENTRY_SPEED_CHANGE,\
	AMS_API_EVENT_TYPE_NDS_DYNAMIC_NO_SUBS,\
	AMS_API_EVENT_TYPE_NDS_DYNAMIC_PLAYLIST_CREATE,\
	AMS_API_EVENT_TYPE_NDS_DYNAMIC_PLAYLIST_DESTROY,\
	/* Configuration Events	*/\
	AMS_API_EVENT_TYPE_CONFIGURATION,	/* Defines AMS configuration */\
	AMS_API_EVENT_TYPE_UI_ACTION,	/* Defines AMS configuration */\
	AMS_API_EVENT_TYPE_LAST\
)

typedef enum _AMS_API_EVENT_TYPE
{
	ENUM_AMS_API_EVENT_TYPE_LIST
} AMS_API_EVENT_TYPE;

typedef enum _AMS_API_StreamType
{
	AMS_API_StreamType_AUDIO = 0x41,	/* 'A' */
	AMS_API_StreamType_DATA = 0x44,		/* 'D' */
	AMS_API_StreamType_VIDEO = 0x56		/* 'V' */
} AMS_API_StreamType;

typedef enum _AMS_API_EventSource
{
	AMS_API_EventSource_Record = 0,
	AMS_API_EventSource_RB = 1,
	AMS_API_EventSource_PDL = 2,
	AMS_API_EventSource_VOD = 3,
	AMS_API_EventSource_PVOD  = 4u,
	AMS_API_EventSource_BDL  = 5u,
	AMS_API_EventSource_DTT  = 6u,
	AMS_API_EventSource_VOD_Trailer = 7u,
	AMS_API_EventSource_UNKNOWN = AMS_API_EventSource_Record
} AMS_API_EventSource;

typedef enum _AMS_API_BOOKING_TYPE
{
	AMS_API_BOOKING_TYPE_UNDEF           = 0x00000000,
	AMS_API_BOOKING_TYPE_MANUAL          = 0x00000001,
	AMS_API_BOOKING_TYPE_PUSH            = 0x00000002,
	AMS_API_BOOKING_TYPE_SERIES_LINK     = 0x00000004,
	AMS_API_BOOKING_TYPE_BOOKABLE_PROMOS = 0x00000008,
	AMS_API_BOOKING_TYPE_REMOTE_BOOKING  = 0x00000010,
	AMS_API_BOOKING_TYPE_ARR             = 0x00000020,
	AMS_API_BOOKING_TYPE_TIME_BASED      = 0x00000040,
	AMS_API_BOOKING_TYPE_EVENT_BASED     = 0x00000080,
	AMS_API_BOOKING_TYPE_LastValue       = 0xFFFFFFFF
}AMS_API_BOOKING_TYPE;

typedef enum _AMS_API_RECORDING_DAY
{
	AMS_API_RECORDING_DAY_UNDEF		= 0x00000000,
	AMS_API_RECORDING_DAY_SUNDAY	= 0x00000001,
	AMS_API_RECORDING_DAY_MONDAY	= 0x00000002,
	AMS_API_RECORDING_DAY_TUESDAY	= 0x00000004,
	AMS_API_RECORDING_DAY_WEDNESDAY	= 0x00000008,
	AMS_API_RECORDING_DAY_THURSDAY	= 0x00000010,
	AMS_API_RECORDING_DAY_FRIDAY	= 0x00000020,
	AMS_API_RECORDING_DAY_SATURDAY	= 0x00000040,
}AMS_API_RECORDING_DAY;

typedef enum _AMS_EVENT_CONTENT_ID_TYPE /* use for proxy */
{
	F_AMS_EVENT_CONTENT_ID_TYPE_UNDEF				= 0,
	/* Event ID type							 	Bit num. in bitmask	 Max length in bytes */
	F_AMS_EVENT_CONTENT_ID_TYPE_SI_SERVICE_ID		= 0x0001, /* unsigned 1, 2, 4 byte[s] */
	F_AMS_EVENT_CONTENT_ID_TYPE_NETWORK_ID			= 0x0002, /* unsigned 1, 2, 4 byte[s] */
	F_AMS_EVENT_CONTENT_ID_TYPE_TRANSPONDER_ID		= 0x0004, /* unsigned 1, 2, 4 byte[s] */
	F_AMS_EVENT_CONTENT_ID_TYPE_CHANNEL_NAME		= 0x0008, /* string containing first 32 bytes of the reported channel name */
	F_AMS_EVENT_CONTENT_ID_TYPE_SERVICE_TYPE		= 0x0010, /* unsigned 1 byte */
	F_AMS_EVENT_CONTENT_ID_TYPE_ASSET_ID			= 0x0020, /* unsigned 1, 2, 4 byte[s] */
	F_AMS_EVENT_CONTENT_ID_TYPE_EXT_SI_SERVICE_ID	= 0x0040, /* unsigned 1, 2, 4 byte[s] */
	/*	F_AMS_EVENT_CONTENT_ID_TYPE_ASSET_URL			= 0x0080, */ /* up to 256 */
	F_AMS_EVENT_CONTENT_ID_TYPE_PROGRAM_ID          = 0x0100,
	F_AMS_EVENT_CONTENT_ID_TYPE_EXT_ASSET_ID        = 0x0200,
	F_AMS_EVENT_CONTENT_ID_TYPE_VOD_CONTENT_ID	        = 0x0400
} AMS_EVENT_CONTENT_ID_TYPE;

/** @brief Purchase type enumeration.
*/
typedef enum AMS_API_PURCHASE_TYPE_
{
	AMS_API_PURCHASE_TYPE_UNDEF			= 0u,
	AMS_API_PURCHASE_TYPE_IPPV			= 1u,
	AMS_API_PURCHASE_TYPE_VOD			= 2u,
	AMS_API_PURCHASE_TYPE_SUBSCRIPTION	= 3u,
	AMS_API_PURCHASE_TYPE_CAPABILITY	= 4u,
	AMS_API_PURCHASE_TYPE_LastValue		= 5u
}AMS_API_PURCHASE_TYPE;

typedef enum AMS_API_CA_STATUS_
{
	AMS_API_CA_STATUS_UNDEF     = 0u,
	AMS_API_CA_STATUS_ENABLED   = 1u,
	AMS_API_CA_STATUS_BLOCKED   = 2u,
	AMS_API_CA_STATUS_LastValue = 5u
}AMS_API_CA_STATUS;
/** @brief Video running status.
*/
typedef enum _AMS_API_VideoRunningStatus
{ 
	AMS_API_VideoRunningStatusUNDEF         = 0u,
	AMS_API_VideoRunningStatusFULLSCREEN    = 1u,              /*!< @brief Video is shown full-screen */
	AMS_API_VideoRunningStatusPARTIALSCREEN = 2u,              /*!< @brief Video is shown partial-screen (Mini TV) */
	AMS_API_VideoRunningStatusHIDDEN        = 3u,              /*!< @brief Video is not shown */
	AMS_API_VideoRunningStatusLastValue     = 4u
} AMS_API_VideoRunningStatus; 

typedef enum AMS_API_RTSP_STATUS_
{
	AMS_API_RTSP_STATUS_UNDEF     = 0u,
	AMS_API_RTSP_STATUS_SUCCEED   = 1u,
	AMS_API_RTSP_STATUS_FAILURE   = 2u,
	AMS_API_RTSP_STATUS_LastValue = 3u
}AMS_API_RTSP_STATUS;

typedef enum AMS_API_TUNING_STATUS_
{
	AMS_API_TUNING_STATUS_UNDEF     = 0u,
	AMS_API_TUNING_STATUS_OK        = 1u,
	AMS_API_TUNING_STATUS_FAILED    = 2u,
	AMS_API_TUNING_STATUS_LastValue = 3u
}AMS_API_TUNING_STATUS;


typedef enum AMS_API_DESCRAMBLING_STATUS_
{
	AMS_API_DESCRAMBLING_STATUS_UNDEF     = 0u,
	AMS_API_DESCRAMBLING_STATUS_SUCCEED   = 1u,
	AMS_API_DESCRAMBLING_STATUS_FAILURE   = 2u,
	AMS_API_DESCRAMBLING_STATUS_LastValue = 3u
}AMS_API_DESCRAMBLING_STATUS;


typedef enum AMS_API_SESSION_SETUP_STATUS_
{
	AMS_API_SESSION_SETUP_STATUS_UNDEF     = 0u,
	AMS_API_SESSION_SETUP_STATUS_SUCCEED   = 1u,
	AMS_API_SESSION_SETUP_STATUS_FAILURE   = 2u,
	AMS_API_SESSION_SETUP_STATUS_LastValue = 3u
}AMS_API_SESSION_SETUP_STATUS;

typedef enum AMS_API_SECURITY_TYPE_
{
	AMS_API_SECURITY_TYPE_UNDEF			= 0u,
	AMS_API_SECURITY_TYPE_NONE			= 1u,
	AMS_API_SECURITY_TYPE_Macrovision	= 2u,
	AMS_API_SECURITY_TYPE_LastValue		= 3u
}AMS_API_SECURITY_TYPE;

typedef enum AMS_API_PERSONAL_OPT_FLAG_
{
	AMS_API_PERSONAL_OPT_FLAG_DISABLE    = 0u,
	AMS_API_PERSONAL_OPT_FLAG_ENABLE     = 1u,
}AMS_API_PERSONAL_OPT_FLAG;

typedef enum AMS_API_DYNAMIC_ENTRY_TYPE_
{
	AMS_API_DYNAMIC_ENTRY_TYPE_UNDEF	= 0u,
	AMS_API_DYNAMIC_ENTRY_TYPE_SA		= 1u,
	AMS_API_DYNAMIC_ENTRY_TYPE_MAIN		= 2u
}AMS_API_DYNAMIC_ENTRY_TYPE;

typedef enum AMS_API_DYNAMIC_SESSION_TYPE_
{
	AMS_API_DYNAMIC_SESSION_TYPE_UNDEF		= 0u,
	AMS_API_DYNAMIC_SESSION_TYPE_LIVE		= 1u,
	AMS_API_DYNAMIC_SESSION_TYPE_PLAYBACK	= 2u
}AMS_API_DYNAMIC_SESSION_TYPE;

typedef enum AMS_API_DYNAMIC_NO_SUBS_REASON_
{
	AMS_API_DYNAMIC_NO_SUBS_REASON_GENERAL_FAILURE = 0u,
	AMS_API_DYNAMIC_NO_SUBS_REASON_LIVE_CAMPAIGN   = 1u,
}AMS_API_DYNAMIC_NO_SUBS_REASON;

#define ENUM_AMS_API_PARAM_NAME_LIST AMS_TEXT_GEN(\
	/* N.B. If you change this enum pls update _AmsApiEventParamName !!! */\
	AMS_API_PARAM_EVENT_UNDEF,					/* Type, Length */\
	AMS_API_PARAM_EVENT_TIME,					/* UNIX time format , 4 bytes */\
\
	AMS_API_PARAM_SERVICE_ID,					/* SI service id, 1 – 4 bytes */\
	AMS_API_PARAM_TRANSPONDER_ID,				/* transponder id, 1 – 4 bytes */\
	AMS_API_PARAM_ORIGINAL_NETWORK_ID,			/* original network id, 1 – 4 bytes */\
\
	AMS_API_PARAM_EXT_SERVICE_ID,				/* Ext SI service id, 1 – 4 bytes */\
\
	AMS_API_PARAM_CHANNEL_NAME,					/* String of channel name up to 32 bytes */\
	AMS_API_PARAM_LOGICAL_CHANNEL_NUM,			/* integer */\
	AMS_API_PARAM_ASSET_ID,						/* Asset id, string */\
	AMS_API_PARAM_EXT_ASSET_ID,					/* Asset id, 4 bytes */\
	AMS_API_PARAM_SERVICE_TYPE,					/* Service Type, 1-4 bytes */\
	AMS_API_PARAM_ASSET_URL,					/* Asset URL string up to 256 */\
    AMS_API_PARAM_ASSET_TITLE,\
    AMS_API_PARAM_PROGRAM_ID,					/*Program Id of Event - Integer */\
	AMS_API_PARAM_STREAM_TYPE,					/* One value from the enumeration AMS_API_StreamType */\
	AMS_API_PARAM_STREAM_ID,					/* 1-4 bytes, unique identifier of the stream according to the system, (EPID, Track tag or other.) */\
	AMS_API_PARAM_STREAM_AUDIO_ID,				/* 1-4 bytes, unique identifier of the audio stream according to the system */\
	AMS_API_PARAM_STREAM_VIDEO_ID, 				/* 1-4 bytes, unique identifier of the video stream according to the system */\
	AMS_API_PARAM_STREAM_DATA_ID,				/* 1-4 bytes, unique identifier of the data stream according to the system */\
	AMS_API_PARAM_VIDEO_STATUS,\
	AMS_API_PARAM_TUNER_ID,						/* 4 bytes */\
	AMS_API_PARAM_PROVIDER_ID,					/* Unique value to identify provider of interactive application, 4 bytes */\
	AMS_API_PARAM_APPLICATION_ID,				/* Unique value to identify the interactive application, 4 bytes */\
	AMS_API_PARAM_APPLICATION_DATA,				/* String , 1 – 16 bytes */\
	AMS_API_PARAM_PLAYBACK_SPEED,				/* 1 – 4 bytes. */\
	AMS_API_PARAM_PLAYBACK_OFFSET,				/* UNIX time format , 4 bytes */\
	AMS_API_PARAM_RECORDED_TIME,				/* UNIX time format , 4 bytes */\
	AMS_API_PARAM_RECORDING_START,				/* UNIX time format , 4 bytes */\
	AMS_API_PARAM_RECORDING_END,				/* UNIX time format , 4 bytes */\
	AMS_API_PARAM_BOOKING_TYPE,					/* Bitmask, 4 bytes. */\
	AMS_API_PARAM_EVENT_SOURCE,					/* One value from the enumeration AMS_API_EventSource */\
	AMS_API_PARAM_EVENT_REASON,					/* Reason of event according to system exceptions */\
	AMS_API_PARAM_COMPONENT_ID,					/* 1 byte from AMS_API_REPORTING_COMP */\
	AMS_API_PARAM_COMPONENT_DATA,				/* String , 1 – 255 bytes */\
	AMS_API_PARAM_STB_PROFILE_ID,				/* 4 bytes */\
\
	AMS_API_PARAM_ATRIBUTE_ID,					/* 1-4 bytes */\
	AMS_API_PARAM_ADT_VERSION,					/* 1-4 bytes */\
	AMS_API_PARAM_SA_ID,						/* Program id of AD, 4 bytes */\
	AMS_API_PARAM_AVAIL_ID,						/* Identify for break descriptor, 4 bytes */\
	AMS_API_PARAM_CAMP_ID,						/* Identify for break descriptor, 4 bytes */\
	AMS_API_PARAM_UPID,							/* Identify for break descriptor, 4 bytes */\
	AMS_API_PARAM_SA_START_OFFSET,				/* Identify for break descriptor, 2 bytes */\
\
	AMS_API_PARAM_SESSION_ID,					/* 4 bytes */\
	AMS_API_PARAM_LAST_KEY_PRESS,				/* 4 bytes */\
	AMS_API_PARAM_DISPLAY_TARGET,				/* 1 byte */\
	AMS_API_PARAM_CA_STATUS,					/* 1 byte from AMS_API_CA_STATUS*/\
	AMS_API_PARAM_SYS_INFO_HANDLE,				/* 4 bytes system identifier */\
	AMS_API_PARAM_STB_ID,						/* STB id */ \
    AMS_API_PARAM_CRID,							/* CRID */\
	AMS_API_PARAM_AMS_PROXY_URL,				/* AMS Proxy URL */\
	AMS_API_PARAM_AMS_PROXY_TIMEOUT,			/* AMS Proxy HTTP timeout */\
	AMS_API_PARAM_AMS_PROXY_NUM_RETRIES,		/* AMS Proxy number of HTTP retries */\
	AMS_API_PARAM_NUM_OF_CALLBACK_FAILURES,\
	AMS_API_PARAM_TRANSMISSION_TIME,\
	AMS_API_PARAM_END_TRANSMISSION_TIME,\
	AMS_API_PARAM_EVENT_DURATION,\
	AMS_API_PARAM_EVENT_NAME,					/* String */\
	AMS_API_PARAM_EVENT_FILE_SIZE,				/* integer */\
	AMS_API_PARAM_EPG_SCREEN_ID,				/* integer */\
	AMS_API_PARAM_PURCHASE_TYPE,\
	AMS_API_PARAM_PRODUCT_ID,\
	AMS_API_PARAM_CAPABILITY_ID,\
	AMS_API_PARAM_FAVORITES_ACTION_ID,\
	AMS_API_PARAM_FREQUENCY,					/* 4 bytes - integer */\
	AMS_API_PARAM_PUMP_IP_ADDRESS,    \
	AMS_API_PARAM_SRM_IP_ADDRESS,				/* for Session Management Server */\
	AMS_API_PARAM_SECURITY_TYPE,				/* 1 bytes from AMS_API_SECURITY_TYPE */\
	AMS_API_PARAM_SESSION_SETUP_STATUS,			/* 1 bytes from AMS_API_SESSION_SETUP_STATUS */\
	AMS_API_PARAM_QAM_TUNING_STATUS,			/* 1 bytes from AMS_API_TUNING_STATUS */   \
	AMS_API_PARAM_DESCRAMBLING_STATUS,			/* 1 bytes from AMS_API_DESCRAMBLING_STATUS */\
    AMS_API_PARAM_VOD_PUMP_STATUS,				/* Status of VOD server connection 1 bytes from AMS_API_TUNING_STATUS */\
    AMS_API_PARAM_VOD_NODE_ID,\
	AMS_API_PARAM_VOD_SERVICE_URI,\
	AMS_API_PARAM_VOD_CONTENT_ID,\
	AMS_API_PARAM_SRM_SESSION_ID,\
	AMS_API_PARAM_OSD_ID,\
	AMS_API_PARAM_PERSONAL_OPT_FLAG,            /* 1 byte from AMS_API_PERSONAL_OPT_FLAG */\
	AMS_API_PARAM_NDS_DYNAMIC_ENTRY_TYPE,\
	AMS_API_PARAM_NDS_DYNAMIC_SESSION_TYPE,\
	AMS_API_PARAM_NDS_DYNAMIC_NO_SUBS_REASON,	/* one from enum AMS_API_DYNAMIC_NO_SUBS_REASON */\	
	/*Configuration descriptors*/\
	AMS_API_PARAM_CONFIG_SAMPLE_ID,				/* 2 bytes, for Add/update/remove STB panel. 0 = reporting is turn off. */\
	AMS_API_PARAM_CONFIG_LIVE_MIN_DURATION,		/* 2 bytes, defines the minimum duration of live viewing for AMS Live report (and not surfing) */\
	AMS_API_PARAM_CONFIG_PLAYBACK_MIN_DURATION,	/* 2 bytes, defines the minimum duration of Playback which AMS should report */\
	AMS_API_PARAM_CONFIG_SPEED_MIN_DURATION,	/* 2 bytes, defines the minimum duration of speed which AMS should report */\
	AMS_API_PARAM_CONFIG_EVENT_CLASS,			/* 2 bytes, defines the types of events which AMS should report (bitmask) */\
	AMS_API_PARAM_CONFIG_FORWARD_METHOD,		/* 1 byte, defines the method used for forwarding AMS data*/\
	AMS_API_PARAM_CONFIG_FORWARD_RECURRENCE,	/* 4 bytes, defines the recurrence of the forward according to the AMS_API_PARAM_CONFIG_FORWARD_METHOD*/\
	AMS_API_PARAM_CONFIG_FORWARD_RANDOMIZATION,	/* 4 bytes, defines the randomization depth*/\
	AMS_API_PARAM_CONFIG_FORWARD_URL,			/* string, defines the url to whom AMS forward*/\
	AMS_API_PARAM_CONFIG_FORWARD_TIMEOUT,		/* 2 bytes defines the number of seconds between retries*/\
	AMS_API_PARAM_CONFIG_FORWARD_RETRIES,		/* 2 bytes defines the number of retries.*/\
	AMS_API_PARAM_CONFIG_NOTHING_TO_REPORT,		/* 2 bytes, defines if send empty files or not */\
	AMS_API_PARAM_BOOKING_ID,					/* 4 bytes */\
	AMS_API_PARAM_BOOKING_GROUP,				/* 1 byte - enum */\
	AMS_API_PARAM_SEASON_ID,					/* 4 bytes */\
	AMS_API_PARAM_SERIES_ID,					/* 4 bytes */\
	AMS_API_PARAM_RECORDING_DAY,				/* 1 byte - bitmask - bit 1 = Sunday etc. */\
	AMS_API_PARAM_UI_ACTION_ID,					/* 4 bytes */\
	AMS_API_PARAM_UI_ACTION_DATA,				/* string */\
	AMS_API_PARAM_MAC_ADDRESS,					/* string */\
	AMS_API_PARAM_LastValue\
)

typedef enum AMS_API_BOOKING_GROUP_
{
	AMS_API_BOOKING_GROUP_UNDEF						= 0u,
	AMS_API_BOOKING_GROUP_SINGLE_EPISODE			= 1u,
	AMS_API_BOOKING_GROUP_THIS_SEASON_ALL_EPISODES	= 2u,
	AMS_API_BOOKING_GROUP_ALL_EPISODES				= 3u,
	AMS_API_BOOKING_GROUP_ALL_SEASONS_ALL_EPISODES	= 4u            
}AMS_API_BOOKING_GROUP;

typedef enum _AMS_PARAM_NAME
{
	ENUM_AMS_API_PARAM_NAME_LIST
} AMS_API_PARAM_NAME;

#define UNDEF_EVENT_REASON 0

/* =============================================================================*/
typedef enum _AMS_API_CONFIG_PARAM
{
	AMS_API_CONFIG_PANEL_ID,				/* 2 bytes, for Add/update/remove STB panel. */

	AMS_API_CONFIG_LIVE_MIN_DURATION,		/* 2 bytes, defines the minimum duration of live viewing for AMS Live report (and not surfing) */
	AMS_API_CONFIG_PLAYBACK_MIN_DURATION,	/* 2 bytes, defines the minimum duration of Playback which AMS should report */
	AMS_API_CONFIG_SPEED_MIN_DURATION,		/* 2 bytes, defines the minimum duration of speed which AMS should report */
	AMS_API_CONFIG_EVENT_CLASS,				/* 2 bytes, defines the types of events which AMS should report (bitmask) */
	AMS_API_CONFIG_NOTHING_TO_REPORT,		/* 2 bytes, defines if send empty files or not */
	AMS_API_CONFIG_FORWARD_PARAMS			/* Blob, length is according to define in the descriptor length */

} AMS_API_CONFIG_PARAM;

/* =============================================================================*/
typedef enum _AMS_MAINTENANCE_MODE_MSG_TYPE
{
	E_AMS_MAINTENANCE_MODE_MSG_TYPE_UNDEF,
	E_AMS_MAINTENANCE_MODE_MSG_TYPE_SYS_REQUEST,
	E_AMS_MAINTENANCE_MODE_MSG_TYPE_SYS_REQUEST_TERM,
} AMS_MAINTENANCE_MODE_MSG_TYPE;

typedef enum _AMS_CLIENTS_MSG_GROUP
{
	F_AMS_CLIENTS_END_OF_MAINTENANCE_MODE_GROUP = 0x00000001,

	F_AMS_CLIENTS_TERM_REQUEST_GROUP =		0x40000000,
	F_AMS_CLIENTS_SYS_REQUEST_GROUP =		0x80000000
} AMS_CLIENTS_MSG_GROUP;

typedef enum _AMS_CLIENT_NOTIFICATION
{
	AMS_CLIENT_NOTIFICATION_UNDEF,
	AMS_FORWARD_SESSION_COMPLETE,		/* The AMS forward file complete. */
	AMS_TERMINATE_COMPLETE,				/* The AMS terminate complete. */
	AMS_SYS_REQUEST						/* The AMS sys request (specific for fusion) */
} AMS_CLIENT_NOTIFICATION;

typedef AMS_API_STATUS AMS_CALLBACK_FUNC(unsigned char				client_id,
										 AMS_CLIENT_NOTIFICATION	notification_id,
										 unsigned char				*notify_payload);
typedef AMS_API_STATUS AMS_CLIENT_CALLBACK_FUNC(void* user_data, 
												unsigned char *payload,
												unsigned short payload_len,
												AMS_API_EVENT_TYPE ev);
/* =============================================================================*/
#ifdef __cplusplus
extern "C" {
#endif

/* =============================================================================*/
AMS_API_STATUS AMS_API_Activate(void);
/* =============================================================================*/
AMS_API_STATUS AMS_API_Init(unsigned long task_priority);
/* Input Parameter:
		task_priority -- Defines the priority of the AMS Engine task.
						This parameter is determined per system according to
						the environment it is running in.
	Return Values:
		AMS_API_STATUS_OK or AMS_API_STATUS_FAILURE
*/
/* =============================================================================*/
/*===========================================================================*/
/**  @brief Create Generic parameters data.
*
*  @param[in]	eventType	The type of the Application event
*  @param[in]	reporting_comp	—- describes the type of reporting component.
*  @param[in]	event_type		—- describes the type of event. 
*  @param[out]  pHandle		returned paramData handle
*
*  @retval #AMS_API_STATUS_OK if completed successfully, other status value if an error occurred.
*/
AMS_API_STATUS AMS_API_ParamDataCreate(AMS_API_PARAM_DATA_HANDLE *pHandle,
									  AMS_API_REPORTING_COMP	reporting_comp,
									AMS_API_EVENT_TYPE		event_type);



/* Input Parameters:
		reporting_comp	—- describes the type of reporting component.
		event_type		—- describes the type of event. 
		payload_length	—- the event payload length (in bytes). 
		event_payload	-— pointer to the payload data.
						The payload data should contain one or more of the descriptors
						specified STBD-ICD-1398 in Section 4.2. 
						The payload data is built in a descriptors-based format.
						See AMS_API_PARAM_NAME.
						+---------------------------------+...+-------------------------------------+
						| descriptor 1                    |   |descriptor N                         |
						+--------+--------+---------------+...+--------+--------+-------------------+
						| name1  | len1   | data1......   |   | nameN  | lenN   | dataN ......      |
						+--------+--------+---------------+...+--------+--------+-------------------+
						| 1 byte | 2 byte | len1 bytes    |   | 1 byte | 2 byte | lenN bytes        |
						+--------+--------+---------------+...+--------+--------+-------------------+
						|                      payload_length bytes                                 |
						+---------------------------------+...+-------------------------------------+
	Return Values:
		AMS_API_STATUS_OK or AMS_API_STATUS_FAILURE or AMS_API_WRONG_PARAM or AMS_API_QUEUE_FULL or AMS_API_NOT_INITIALIZED
*/
/* =============================================================================*/


/*===========================================================================*/
/**  @brief Set unsigned long Param in the  payload data
*  @param[in] handle					The paramData handle
*  @param[in] paramName	                The Parameters name
*  @param[in] paramData	                The Parameters data

*
*  @retval #AMS_API_STATUS_OK if completed successfully, or another status value if an error occurred.
*/
AMS_API_STATUS AMS_API_SetU32Param(AMS_API_PARAM_DATA_HANDLE handle,
										   AMS_API_PARAM_NAME paramName,
										   unsigned long paramData);


/*===========================================================================*/
/**  @brief Set unsigned short Param in the  payload data
*  @param[in] handle					The paramData handle
*  @param[in] paramName	                The Parameters name
*  @param[in] paramData	                The Parameters data

*
*  @retval #AMS_API_STATUS_OK if completed successfully, or another status value if an error occurred.
*/
AMS_API_STATUS AMS_API_SetU16Param(AMS_API_PARAM_DATA_HANDLE handle,
										 AMS_API_PARAM_NAME paramName,
										 unsigned short paramData);

/*===========================================================================*/
/**  @brief Set unsigned char Param in the  payload data
*  @param[in] handle					The paramData handle
*  @param[in] paramName	                The Parameters name
*  @param[in] paramData	                The Parameters data

*
*  @retval #AMS_API_STATUS_OK if completed successfully, or another status value if an error occurred.
*/
AMS_API_STATUS AMS_API_SetU8Param(AMS_API_PARAM_DATA_HANDLE handle,
										 AMS_API_PARAM_NAME paramName,
										 unsigned char paramData);


/*===========================================================================*/
/**  @brief Set string Param in the  payload data
*  @param[in] handle					The paramData handle
*  @param[in] paramName	                The Parameters name
*  @param[in] stringLen                 Length of string (up to 255) 
*  @param[in] paramData	                The Parameters data
*
*  @retval #AMS_API_STATUS_OK if completed successfully, or another status value if an error occurred.
*/
AMS_API_STATUS AMS_API_SetStringParam(AMS_API_PARAM_DATA_HANDLE handle,
										  AMS_API_PARAM_NAME paramName,
										  unsigned short  stringLen,
										  const unsigned char *paramData);


/*===========================================================================*/
/**  @brief Request to process AMS API events.
*
*  @param[in] handle The paramData handle containing the parameters for processing the event
*
*  @retval #AMS_API_STATUS_OK if completed successfully, other status value if an error occurred.
*
*/
AMS_API_STATUS AMS_API_ParamDataProcessEvent(AMS_API_PARAM_DATA_HANDLE handle);


/*===========================================================================*/
/**  @brief Destroy parameters data
*
*  @param[in] paramDataHandle			The paramData handle
*
*  @retval #AMS_API_STATUS_OK if completed successfully, other status value if an error occurred.
*/
AMS_API_STATUS AMS_API_ParamData_Destroy(AMS_API_PARAM_DATA_HANDLE paramDataHandle);


AMS_API_STATUS AMS_API_Event(
							AMS_API_REPORTING_COMP	reporting_comp,
							AMS_API_EVENT_TYPE		event_type,
							unsigned short			payload_length,
							unsigned char			*event_payload );
/* Input Parameters:
		reporting_comp	—- describes the type of reporting component.
		event_type		—- describes the type of event. 
		payload_length	—- the event payload length (in bytes). 
		event_payload	-— pointer to the payload data.
						The payload data should contain one or more of the descriptors
						specified STBD-ICD-1398 in Section 4.2. 
						The payload data is built in a descriptors-based format.
						See AMS_API_PARAM_NAME.
						+---------------------------------+...+-------------------------------------+
						| descriptor 1                    |   |descriptor N                         |
						+--------+--------+---------------+...+--------+--------+-------------------+
						| name1  | len1   | data1......   |   | nameN  | lenN   | dataN ......      |
						+--------+--------+---------------+...+--------+--------+-------------------+
						| 1 byte | 2 byte | len1 bytes    |   | 1 byte | 2 byte | lenN bytes        |
						+--------+--------+---------------+...+--------+--------+-------------------+
						|                      payload_length bytes                                 |
						+---------------------------------+...+-------------------------------------+
	Return Values:
		AMS_API_STATUS_OK or AMS_API_STATUS_FAILURE or AMS_API_WRONG_PARAM or AMS_API_QUEUE_FULL or AMS_API_NOT_INITIALIZED
*/
/* =============================================================================*/
AMS_API_STATUS AMS_API_AmsOn(void);
/* Input Parameter:
	Return Values:
		AMS_API_STATUS_OK or AMS_API_STATUS_FAILURE
*/
/* =============================================================================*/
AMS_API_STATUS AMS_API_AmsOff(void);
/* Input Parameter:
	Return Values:
		AMS_API_STATUS_OK or AMS_API_STATUS_FAILURE
*/
/* =============================================================================*/
AMS_API_STATUS AMS_API_AmsImmediateCallback(void* buff);
/* Input Parameter:
		buffer -- for optional usage.
	Return Values:
		AMS_API_STATUS_OK or AMS_API_STATUS_FAILURE
*/
/* =============================================================================*/
AMS_API_STATUS AMS_API_EnterToMaintenanceMode(void* buff);
/* Input Parameter:
		buffer -- for optional usage.
	Return Values:
		AMS_API_STATUS_OK or AMS_API_STATUS_FAILURE
*/
/* =============================================================================*/
AMS_API_STATUS AMS_API_AmsConfiguration(unsigned short	config_payload_length,
										unsigned char*	config_payload);
/* Input Parameter:
		config_payload_length -- the configuration payload length (in bytes). 
		config_payload --	pointer to the payload data. The payload data should 
						contain one or more of the descriptors specified 
						STBD-ICD-1398 in Section 5.4.1. 
						The payload data is built in a descriptors-based format.
						See AMS_API_CONFIG_PARAM

						+---------------------------------+...+-------------------------------------+
						| descriptor 1                    |   |descriptor N                         |
						+--------+--------+---------------+...+--------+--------+-------------------+
						| name1  | len1   | data1......   |   | nameN  | lenN   | dataN ......      |
						+--------+--------+---------------+...+--------+--------+-------------------+
						| 1 byte | 2 byte | len1 bytes    |   | 1 byte | 2 byte | lenN bytes        |
						+--------+--------+---------------+...+--------+--------+-------------------+
						|                      payload_length bytes                                 |
						+---------------------------------+...+-------------------------------------+
	Return Values:
		AMS_API_STATUS_OK or AMS_API_STATUS_FAILURE or AMS_API_WRONG_PARAM or AMS_API_QUEUE_FULL or AMS_API_NOT_INITIALIZED
*/

/* =============================================================================*/
AMS_API_STATUS AMS_API_RegisterClient(	unsigned char*			client_id,
										AMS_CALLBACK_FUNC*		callback_func,
										AMS_CLIENTS_MSG_GROUP	client_params );
/* Input Parameter:
		client_id — Unique identifier of AMS client, supplied by the AMS.
		AMS_CALLBACK_FUNC — the callback function to get AMS notifications.
		client_params — notifications msg group (bitmask) according to AMS_CLIENTS_MSG_GROUP, for future use
Return Values
		AMS_API_STATUS_OK or AMS_API_STATUS_FAILURE
*/
AMS_API_STATUS AMS_API_RegisterGenericClient(AMS_CLIENT_CALLBACK_FUNC	*func, 
											 void*						user_data, 
											 unsigned char				*client_id, 
											 AMS_API_DATA_CLIENTS_MSG		client_params);

AMS_API_STATUS AMS_API_UnRegisterGenericClient( unsigned char client_id);

/* =============================================================================*/
AMS_API_STATUS AMS_API_Term(void* buff);
/* Input Parameter:
		buff -- for optional usage.
Return Values
		AMS_API_STATUS_OK or AMS_API_STATUS_FAILURE
*/

/* =============================================================================*/
AMS_API_STATUS AMS_API_SetAmsFileStorage(unsigned char* ams_storage);
/* Input Parameter:
		ams_storage -- ams storage location / mount point
Return Values
		AMS_API_STATUS_OK or AMS_API_STATUS_FAILURE
*/

#ifdef __cplusplus
}
#endif

#endif /* AMS_GENERIC_API_H */
