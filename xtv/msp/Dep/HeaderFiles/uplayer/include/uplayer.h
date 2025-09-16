/*****************************************************************************\
  Copyright (C) 2012  : NDS Ltd.

  P R O P R I E T A R Y        C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.

  ===========================================================================
  \Implementation details:

  ===========================================================================

\*****************************************************************************/



/******************************************************************************\
  Include files
\******************************************************************************/


/******************************************************************************\
  Definitions
\******************************************************************************/

#ifndef _PLAYER_H_
#define _PLAYER_H_


#include "type.h"
#include "apitype.h"


#define PLAYER_CLIENT_NAME_SIZE		(20)
#define	MAX_CONENTID_STRING_SIZE	(512)
#define	MAX_SESSIONS_PER_PLUGIN		(2)
#ifndef _in_
#define _in_
#endif
#ifndef _out_
#define _out_
#endif
#ifndef _in_out_
#define _in_out_
#endif


#define PLUGIN_ERROR_CODE_START_OFFSET	(100)


typedef ULONG				PLAYER_SESSION_HANDLE;
typedef ULONG				PLAYER_CLIENT_HANDLE;

#define PLAYER_HANDLE_ILLEGAL (-1)

typedef enum _PLAYER_SESSION_TYPE{

	PLAYER_SESSION_TYPE_LIVE = 0,				/* Content type is live ( tuner -> Decoder )*/
	PLAYER_SESSION_TYPE_HDDPLAY = 1,			/* Content type is HDD play ( HDD -> Decoder )*/
	PLAYER_SESSION_TYPE_IPVOD = 2,				/* content type is IP VOD (VOD servier -> IP Tuner -> Decoder )*/
	PLAYER_SESSION_TYPE_CABLEVOD = 3,				/* content type is IP VOD (VOD servier -> RF Tuner -> Decoder )*/
	PLAYER_SESSION_TYPE_MRDVR = 4, 				/* content type is MRDVR (Server HDD -> Decoder )*/
	PLAYER_SESSION_TYPE_HTTP_PLAY = 5, 			/* content type is HTTPPLAY (Server -> Decoder )*/
	PLAYER_SESSION_TYPE_FILE_TRANSFER = 6, 		/* content type is file transfer (HDD -> CD )*/
	PLAYER_SESSION_TYPE_SIDELOAD = 7, 			/* content type is sideload (HDD -> transcode -> HDD )*/
	PLAYER_SESSION_TYPE_CONTENT_STREAMING = 8,	/* content type is file transfer (HDD -> transcode -> CD )*/
	PLAYER_SESSION_TYPE_LIVE_STREAMING = 9, 	/* Content type is stream live to CD */
	PLAYER_SESSION_TYPE_LIVE_TO_HTTP =10,        /*Gate way side -live streaming*/
	PLAYER_SESSION_TYPE_PLAY_FROM_HTTP =11,      /*Client side -live streaming*/
	PLAYER_SESSION_TYPE_MAXIMUM = 12			 /* End of the list */

} PLAYER_SESSION_TYPE;




/* ====================== Start error codes ============================== */


#define PLAYER_INVALID_SESSION_HANDLE		0xFFFFFFFF


/* Generic error code range (0-99)*/





#define PLAYER_STATUS_OK					(0)
#define PLAYER_STATUS_ASYNCHRONOUS			(1)
#define PLAYER_ERROR_UNKNOWN				(2)
#define PLAYER_ERROR_BADPARAM				(3)
#define PLAYER_ERROR_PLUGIN_NOT_AVAILABLE	(4)
#define	PLAYER_ERROR_NOT_INITIALIZED		(5)
#define PLAYER_ERROR_PROG_NOT_FOUND			(6)
#define PLAYER_ERROR_OS_FAILURE				(7)
#define	PLAYER_ERROR_INCORRECT_STATE		(8)
#define PLAYER_ERROR_MAX_LIMIT_REACHED		(9)
#define PLAYER_ERROR_ENTRY_EXISTS_ALREADY	(10)
#define PLAYER_ERROR_NOT_SUPPORTED			(11)
#define PLAYER_ERROR_ALREADY_EXISTS			(12)
#define PLAYER_STATUS_ERROR					(13)
#define PLAYER_ERROR_NOT_ENTITLED			(14)
#define PLAYER_ERROR_TS_NOT_FOUND_IN_NETWORK (15)
#define PLAYER_ERROR_UNKNOWN_SERVICE		(16)
#define PLAYER_ERROR_NO_CONTENT				(17)

/* Tanscoding error codes */
#define TRANSCODING_ERR_CREATE(num)					(0x8000| ((PLAYER_SESSION_TYPE_SIDELOAD & 0x7f)<< 8) | (num & 0xff))
#define PLUGIN_TRANSCD_ERROR_DISK_UNAVAILABLE		TRANSCODING_ERR_CREATE(PLUGIN_ERROR_CODE_START_OFFSET)
#define PLUGIN_TRANSCD_ERROR_ALREADY_CMPLTD 		TRANSCODING_ERR_CREATE(PLUGIN_ERROR_CODE_START_OFFSET + 1)


/* Transfer error codes */
#define TRANSFER_ERR_CREATE(num)					(0x8000| ((PLAYER_SESSION_TYPE_FILE_TRANSFER & 0x7f)<< 8) | (num & 0xff))

#define PLAYER_POSITION_BOF					(0)
#define PLAYER_POSITION_EOF					(0xFFFFFFFF)
#define PLAYER_POSITION_CURRENT				(2)
#define PLAYER_SPEED						(4)
#define PLAYER_USER_OFFSET 					(3)
#define PLAYER_DEPTH_REACHED				(4)
#define PLAYER_IP_LIVE_OFFSET_ILLEGAL		(0xFFFFFFFF)
#define PLAYER_IP_LIVE_SPEED_ILLEGAL		(0xFFFFFFFF)
#define PLAYER_IP_LIVE_ORIGIN_ILLEGAL		(0xFFFFFFFF)

/* ========================Error reasons =============================== */

typedef enum _PLAYER_ERROR_REASON {

    PLAYER_ERROR_REASON_OK                      =0, /*!< @brief No problems were encountered requested operation */
	PLAYER_ERROR_REASON_UNKNOWN					=1, /*!< @brief Failed to read file (transcoding/transfer) */
	PLAYER_ERROR_REASON_FILE_FAILED				=2, /*!< @brief Failed to read file (transcoding/transfer) */
	PLAYER_ERROR_REASON_NO_DISK_SPACE			=3, /*!< @brief No disk space for transcoding */
	PLAYER_ERROR_REASON_DEVICES_UNAVAILABLE		=4, /*!< @brief CD becomes unavailable in mid of transcoding */

	PLAYER_ERROR_REASON_USER_REQUESTED			=5,/*!< @brief Stop request explictly and stored in catalog */
	PLAYER_ERROR_REASON_MW_SHUTDOWN 			=6,/*!< @brief MW shutted down plug-in activity stopped abuptly and stored in catalog */
	PLAYER_ERROR_REASON_DECODER_UNAVAILABLE 	=7,/*!< @brief MW Plug-in activity stopped due to unavailablity of decoder resource */

	PLAYER_ERROR_REASON_PROGRAM_FAILED							=8,
	PLAYER_ERROR_REASON_MDI_CORRUPTED							=9,
	PLAYER_ERROR_REASON_DRM_LICENSE_LOCALISATION_NOT_ALLOWED 	=10,
	PLAYER_ERROR_REASON_DRM_NOT_ENTITLED						=11,
	PLAYER_ERROR_REASON_DRM_ENTITLEMENT_EXPIRED					=12,
	PLAYER_ERROR_REASON_CA_DESCRAMBLING_NOT_ALLOWED 			=13,
	PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_FAILED 		=14,
	PLAYER_ERROR_REASON_DRM_SERVER_COMMUNICATION_TIMEDOUT 		=15,
	PLAYER_ERROR_REASON_DRM_PLAYBACK_NOT_ALLOWED 				=16,
	PLAYER_ERROR_REASON_DRM_CONCURRENCY_ERROR 					=17,
	PLAYER_ERROR_REASON_DRM_ACCESS_DENIED 						=18,
	PLAYER_ERROR_REASON_DRM_DOMAIN_RESTRICTED 					=19,
	PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ERROR 				=20,
	PLAYER_ERROR_REASON_DRM_LICENSE_INVALID_ENCRYPTION_SCHEME 	=21,
	PLAYER_ERROR_REASON_DRM_SUBLICENSE_MISSING 					=22,
	PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_MISSING 			=23,

	PLAYER_ERROR_REASON_CONTENT_NOT_AUTHORISED 					=24,
	PLAYER_ERROR_REASON_DRM_LICENSE_TEMPLATE_ID_NOT_PRESENT		=25,
	PLAYER_ERROR_REASON_FILE_READ_FAILED						=26,
	PLAYER_ERROR_REASON_FILE_WRITE_FAILED						=27,
	PLAYER_ERROR_REASON_CDI_DEVICE_ERROR						=28,
	PLAYER_ERROR_REASON_AUTHORIZATION_FAILED					=29,
	PLAYER_ERROR_REASON_HTTP_NETWORK_DOWN						=30,
	PLAYER_ERROR_REASON_DEVICE_CONFIG_FAILED					=31,

	PLAYER_ERROR_REASON_DRM_ONLINE_REQUIRED 					=32,
	PLAYER_ERROR_REASON_DRM_SECURITY_DEVICE_ERROR				=33,
	PLAYER_ERROR_REASON_DRM_SERVER_ERROR						=34,

	PLAYER_ERROR_REASON_DRM_IDENTITY_RENEWAL_FAILED 			=35,
	PLAYER_ERROR_REASON_DEVICE_ACTIVITY_STOPPED					=36,
	PLAYER_ERROR_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE		=37,
	PLAYER_ERROR_REASON_THERMAL_SHUTDOWN						=38,
	PLAYER_ERROR_REASON_STOPPED_FOR_SCANNING					=39,
	PLAYER_ERROR_REASON_CARD_REMOVED							=40,
	PLAYER_ERROR_REASON_FEATURE_DISABLED						=41,

	PLAYER_ERROR_REASON_UNDERFLOW 								=42,
	PLAYER_ERROR_REASON_IP_HTTP_REQUEST_TIMED_OUT 				=43,
	PLAYER_ERROR_REASON_UNDERFLOW_RECOVERED 					=44,
	PLAYER_ERROR_REASON_TUNE_FAILED								=45,
	PLAYER_ERROR_REASON_SERVICE_NON_AVAILABLE					=46,
	PLAYER_ERROR_REASON_SERVICE_FAILED							=47,
	PLAYER_ERROR_REASON_SVL_INDEX_FAIL							=48,
	PLAYER_ERROR_REASON_SVL_FAIL								=49,
	PLAYER_ERROR_REASON_CA_UNKNOWN 								=50,
	PLAYER_ERROR_REASON_CONNECTION_ERROR 						=51,
	PLAYER_ERROR_REASON_IP_HTTP_BAD_REQUEST 					=52,
	PLAYER_ERROR_REASON_IP_HTTP_PROTOCOL_ERR 					=53,
	PLAYER_ERROR_REASON_IP_CONNECT_REQ_FAILED 					=54,
	PLAYER_ERROR_REASON_IP_CONTENT_NOT_FOUND 					=55,
	PLAYER_ERROR_REASON_IP_INVALID_URL 							=56,
	PLAYER_ERROR_REASON_IP_OBJECT_REDIRECTED 					=57,
	PLAYER_ERROR_REASON_IP_HTTP_INTERNAL_ERROR 					=58,
	PLAYER_ERROR_REASON_IP_SERVER_ERROR							=59,
	PLAYER_ERROR_REASON_IP_NETWORK_DOWN 						=60,
	PLAYER_ERROR_REASON_IP_CONNECTION_REFUSED 					=61,
	PLAYER_ERROR_REASON_IP_ACCESS_DENIED 						=62,
	PLAYER_ERROR_REASON_IP_DNS_FAILED 							=63,
	PLAYER_ERROR_REASON_IP_CONTENT_GONE 						=64,
	PLAYER_ERROR_REASON_IP_ERROR_UNSPECIFIED					=65,
	PLAYER_ERROR_REASON_IP_PROTOCOL_NOT_SUPPORTED 				=66,
	PLAYER_ERROR_REASON_ABR_POINTER_FILE_ACQUISITION_FAILED 	=67,
	PLAYER_ERROR_REASON_ABR_AVAILABLE_BITRATE_NOT_SUPPORTED 	=68,
	PLAYER_ERROR_REASON_ABR_POINTER_FILE_SERVICE_NOT_AVAILBLE 	=69,
	PLAYER_ERROR_REASON_ABR_META_DATA_IS_NOT_AVAILABLE 			=70,
	PLAYER_ERROR_REASON_PMT_IS_NOT_AVAILABLE 					=71,
	PLAYER_ERROR_REASON_IP_MAX_SESSION_REACHED 					=72,
	PLAYER_ERROR_REASON_TUNER_DEVICE 							=73,
	PLAYER_ERROR_REASON_TUNER_CONFIG_FAILED 					=74,
	PLAYER_ERROR_REASON_FILE_SRC_CONFIG_FAILED 					=75,
	PLAYER_ERROR_REASON_DEMUX_INIT_FAILED 						=76,
	PLAYER_ERROR_REASON_START_FAILED							=77,
	PLAYER_ERROR_REASON_VOD_401_UNAUTHORIZED 					=78,
	PLAYER_ERROR_REASON_VOD_402_PAYMENT_REQUIRED 				=79,
	PLAYER_ERROR_REASON_VOD_404_NOT_FOUND 						=80,
	PLAYER_ERROR_REASON_VOD_414_URI_TOO_LONG 					=81,
	PLAYER_ERROR_REASON_VOD_451_INVALID_PARAMETER 				=82,
	PLAYER_ERROR_REASON_VOD_453_NO_BANDWIDTH 					=83,
	PLAYER_ERROR_REASON_VOD_457_INVALID_RANGE 					=84,
	PLAYER_ERROR_REASON_VOD_462_DESTINATION_UNREACH 			=85,
	PLAYER_ERROR_REASON_VOD_UNEXPECTED_CLIENT_ERROR 			=86,
	PLAYER_ERROR_REASON_VOD_500_INTERNAL_SERVER_ERROR 			=87,
	PLAYER_ERROR_REASON_VOD_501_NOT_IMPLEMENTED 				=88,
	PLAYER_ERROR_REASON_VOD_502_BAD_GATEWAY 					=89,
	PLAYER_ERROR_REASON_VOD_503_SERVICE_UNAVAILABLE 			=90,
	PLAYER_ERROR_REASON_VOD_504_GATEWAY_TIMEOUT 				=91,
	PLAYER_ERROR_REASON_VOD_505_RTSP_VERSION_NOT_SUPPORT 		=92,
	PLAYER_ERROR_REASON_VOD_551_OPTION_NOT_SUPPORT 				=93,
	PLAYER_ERROR_REASON_VOD_UNEXPECTED_SERVER_ERROR 			=94,
	PLAYER_ERROR_REASON_VOD_2401_TICKET_EXPIRED 				=95,
	PLAYER_ERROR_REASON_VOD_4400_ERROR_READING_CONTENT 			=96,
	PLAYER_ERROR_REASON_VOD_5200_RESOURCE_UNAVAILABLE 			=97,
	PLAYER_ERROR_REASON_VOD_5402_CLIENT_TERMINATED 				=98,
	PLAYER_ERROR_REASON_VOD_5403_SERVER_SHUTDOWN 				=99,
	PLAYER_ERROR_REASON_VOD_5502_INTERNAL_SERVER_ERROR 			=100,
	PLAYER_ERROR_REASON_VOD_UNEXPECTED_ANNOUNCE_CODE 			=101,
	PLAYER_ERROR_REASON_VOD_HEART_BEAT_TIMEOUT 					=102,
	PLAYER_ERROR_REASON_VOD_HEART_BEAT_ERROR 					=103,
	PLAYER_ERROR_REASON_VOD_CA_INVALID_REQUEST_SIGNATURE 		=104,
	PLAYER_ERROR_REASON_VOD_CA_CARD_PURCHASE_NOT_VALIDATED 		=105,
	PLAYER_ERROR_REASON_VOD_CA_INTERNAL_ERROR_1 				=106,
	PLAYER_ERROR_REASON_VOD_CA_INTERNAL_ERROR_2 				=107,
	PLAYER_ERROR_REASON_VOD_CA_INTERNAL_ERROR_3 				=108,
	PLAYER_ERROR_REASON_VOD_CA_INTERNAL_ERROR_4 				=109,
	PLAYER_ERROR_REASON_VOD_CA_INTERNAL_ERROR_5 				=110,
	PLAYER_ERROR_REASON_VOD_CA_INTERNAL_ERROR_6 				=111,
	PLAYER_ERROR_REASON_VOD_CA_INTERNAL_ERROR_7 				=112,
	PLAYER_ERROR_REASON_VOD_CA_INTERNAL_ERROR_8 				=113,
	PLAYER_ERROR_REASON_VOD_CA_INTERNAL_ERROR_9 				=114

} PLAYER_ERROR_REASON;

/* playback stop reason */
typedef enum _PLAYER_STOP_REASON
{
    PLAYER_STOP_REASON_FAILED=0,
    PLAYER_STOP_REASON_STOPPED,
    PLAYER_STOP_REASON_COMPLETED

} PLAYER_STOP_REASON;

/* playback stop mode */
typedef enum _PLAYER_STOP_MODE
{
	PLAYER_STOP_MODE_DEFAULT=0,
    PLAYER_STOP_MODE_FREEZE,
    PLAYER_STOP_MODE_BLACK

} PLAYER_STOP_MODE;



/* ================ Start of Unfied Player specific enumerations ====================== */

typedef enum _PLAYER_OFFSET{
	PLAYER_OFFSET_BEGINNING=0,	/* Set play position by the offset given since the beggining of file */
	PLAYER_OFFSET_END =1,		/* Set play position by the offset given from end */
	PLAYER_OFFSET_CURRENT=2		/* Set play position by the offset given relative to the current play position */

} PLAYER_OFFSET;

typedef enum _PLAYER_NOTIFY_EVENT_MASK{

	PLAYER_NOTIFY_EVENT_STYPE_LIVE 				= 0x00000001, /* bit 1 - live plug-in notifications */
	PLAYER_NOTIFY_EVENT_STYPE_HDDPLAY			= 0x00000002, /* bit 2 - live plug-in notifications */
	PLAYER_NOTIFY_EVENT_STYPE_IPVOD				= 0x00000004, /* bit 3 - IP vod plug-in notifications */
	PLAYER_NOTIFY_EVENT_STYPE_CABLEVOD			= 0x00000008, /* bit 4 - cable vod plug-in notifications */
	PLAYER_NOTIFY_EVENT_STYPE_MRDVR				= 0x00000010, /* bit 5 - MRDVR plug-in notifications */
	PLAYER_NOTIFY_EVENT_STYPE_HTTPPLAY			= 0x00000020, /* bit 6 - MRDVR plug-in notifications */
	PLAYER_NOTIFY_EVENT_STYPE_FILE_TRANSFER		= 0x00000040, /* bit 7 - File transfer plug-in notifications */
	PLAYER_NOTIFY_EVENT_STYPE_SIDELOAD			= 0x00000080, /* bit 8 - TRANSCODE plug-in notifications */
	PLAYER_NOTIFY_EVENT_STYPE_CONTENT_STREAMING	= 0x00000100, /* bit 9 - CONTENT streaming plug-in notifications */
	PLAYER_NOTIFY_EVENT_STYPE_LIVE_STREAMING	= 0x00000200,  /* bit 9 - CONTENT streaming plug-in notifications */
    PLAYER_NOTIFY_EVENT_STYPE_LIVE_TO_HTTP      = 0x00000400,  /* bit 10 Live to http(gateway) streaming plug-in notifications */
    PLAYER_NOTIFY_EVENT_STYPE_LIVE_FROM_HTTP    = 0x00000800   /* bit 11 Stream from http (client side) streaming plug-in notifications */

} PLAYER_NOTIFY_EVENT_MASK;

typedef enum _PLAYER_NOTIFY_ENUM{

	PLAYER_NOTIFY_INITIALIZED = 0,				/* Unified player initialized */
	PLAYER_NOTIFY_TERMINATED = 1,				/* Unified player terminated  */
	PLAYER_NOTIFY_PLUGIN_ADDED = 2,				/* A new plug-in registered with unified player */
	PLAYER_NOTIFY_PLUGIN_REMOVED = 3,			/* An existing plug-in unregistered from unified player */
	PLAYER_NOTIFY_SESSION_STARTED = 4,			/* New player session started */
	PLAYER_NOTIFY_SESSION_START_SUSPENDED = 5, 	/* A warning encountered in starting and suspended temporarity */
	PLAYER_NOTIFY_SESSION_START_RESUMED = 6,	/* Suspended start request resumed */
	PLAYER_NOTIFY_SESSION_PLAY_SUSPENDED= 7, 	/* A warning encountered in playback and suspened */
	PLAYER_NOTIFY_SESSION_PLAY_RESUMED = 8,		/* Player session is moved from suspended to active state again */
	PLAYER_NOTIFY_SESSION_STOPPED = 9,			/* Stop completed for the given play session */
	PLAYER_NOTIFY_SESSION_START_ERROR = 10,		/* Play start request failed */
	PLAYER_NOTIFY_SESSION_PLAY_ERROR = 11,		/* Playback stopped in mid due to some error */
	PLAYER_NOTIFY_SESSION_STOP_ERRROR = 12,		/* Failure occurred in stop and stop is not complete */
	PLAYER_NOTIFY_SESSION_POSITION = 13,		/* 	Asynchronous update of position change as the playback is in
													progress and same can be reused to notify the request status for set position
													call also. For this purpose app engine can use reason parameter in the payload */
	PLAYER_NOTIFY_SESSION_SPEED = 14,			/* Asynchronous callback for speed change request */
	PLAYER_NOTIFY_SESSION_WARNING = 15,			/* Notify about some asynchronous warning occurec (not suspedned but simply notify */
	PLAYER_NOTIFY_SESSION_OFFSET_REACHED = 16,		/* Notify when user offset is reached */
	PLAYER_NOTIFY_SESSION_BUFFER_DEPTH_EXPIRED = 17, /* Buffer depth has expired */
	PLAYER_NOTIFY_LAST = 18						/* End of the notification */

} PLAYER_NOTIFY_ENUM;


typedef enum _PLAYER_TYPE_ENUM{

	PLAYER_TYPE_LOCAL = 0,						/* Play the given content (live,recorded,VOD etc) on STB itself (Main or PIP)*/
	PLAYER_TYPE_SIDELOADING = 1,				/* Transcode a recorded content and store it in STB HDD itself */
	PLAYER_TYPE_STREAMING = 2,					/* Transcode a given content (live or recorded) and stream it to companion device */
	PLAYER_TYPE_TRANSFER = 3,					/* Transfer a content available in STB HDD to companion device */
	PLAYER_TYPE_LIVE_TO_HTTP =4                 /* Live to HTTP (Gateway side)*/
} PLAYER_TYPE_ENUM;

typedef enum _PLAYER_SESSION_STATE_ENUM{

	PLAYER_SESSION_STATE_NONE = 0,				/* Default state of unified player session before initialization */
	PLAYER_SESSION_STATE_STARTING = 1,			/* Once allocated after start request till the connection is running it will be in state state */
	PLAYER_SESSION_STATE_START_SUSPENDED = 2,	/* Some failure occurred in starting and entered in to suspended state */
	PLAYER_SESSION_STATE_RUNNING = 3,			/* Player started runnning */
	PLAYER_SESSION_STATE_RUN_SUSPENDED = 4,		/* Some temporary error/warning happned and entered in to suspended state */
	PLAYER_SESSION_STATE_STOPPING = 5,			/* Once stop requested till the session is freed the state will be stopping */
	PLAYER_SESSION_STATE_FATAL = 6,				/* Some irrecoverable error happenned and entered in to FATAL */
	PLAYER_SESSION_STATE_LAST = 7				/* Invalid */

}  PLAYER_SESSION_STATE_ENUM;



/* ================ Start of plugin spciefic structures ============================= */

/* Plug-in transfer */

typedef struct  _PLUGIN_TRANSFER_START_PARAM {

	ULONG byte_offset; /*Will be passed as the config param to player*/

}PLUGIN_TRANSFER_START_PARAM;


/* Plug-in transcode */
typedef struct	_PLUGIN_TRANSCODE_START_PARAM {

	UBYTE					dest_content_id[MAX_CONENTID_STRING_SIZE];

} PLUGIN_TRANSCODE_START_PARAM;
/* None */

typedef enum PLED_MODE_{
	E_PLED_MODE_OFF = 0,  /*!< @brief Spin LEDs are off. */
	E_PLED_MODE_NORMAL,   /*!< @brief All LEDs are working. */
	E_PLED_MODE_DEMO, /*!< @brief Special mode for demonstrating LED operations. */
	/* Customer specific */

	E_PLED_MODE_LAST	 /* dummy - last enum value */
} PLED_MODE;

typedef struct _PDATA_TYPE
{
    UBYTE  *data;
    USHORT length;
}PDATA_TYPE;


typedef struct _PLUGIN_HDDPLAY_START_PARAM {

	/* Default playback parameters */
    LONG    speed;
	LONG position_in_ms;
	BOOLEAN is_preview;
    PLED_MODE                       led_mode;
    PLAYER_OFFSET                offset;
    ULONG offer_id;
    USHORT drmFlags;
	ULONG				delivery_type;
    PDATA_TYPE *phfecm;
    PDATA_TYPE *physicalContentID;
	UBYTE	content_url[MAX_CONENTID_STRING_SIZE];

	/*Additional playback parameters for RB */
	ULONG	rb_handle;

} PLUGIN_HDDPLAY_START_PARAM;

typedef struct _PLUGIN_LIVE_START_PARAM {
    LONG        		action;
    LONG        		strategy;
    ULONG       		priority;
    ULONG          	 	running_priority;
    LONG            	specific_physical_tuner;
    PLAYER_STOP_MODE    stop_mode; /*right now it can be send with value PLAYER_STOP_MODE_DEFAULT*/
    LONG                speed;	/*right now it can be send with value PLAYER_IP_LIVE_SPEED_ILLEGAL*/
    PLAYER_OFFSET       origin;	/*right now it can be send with value PLAYER_IP_LIVE_OFFSET_ILLEGAL*/
    LONG                position_in_ms; /*right now it can be send with value PLAYER_IP_LIVE_ORIGIN_ILLEGAL*/

} PLUGIN_LIVE_START_PARAM;

typedef struct _PLUGIN_LIVE_CONFIG_PARAM{
	PLAYER_STOP_MODE stop_mode; /*stop mode is sent */

}PLUGIN_LIVE_CONFIG_PARAM;

typedef struct _PLUGIN_PLAY_CONFIG_PARAM{
	PLAYER_OFFSET position_type; /*stop mode is sent */
	ULONG		position_in_ms;
}PLUGIN_PLAY_CONFIG_PARAM;

typedef struct _PLUGIN_HTTPPLAY_START_PARAM {
    ULONG speed;                           /*speed*/

} PLUGIN_HTTPPLAY_START_PARAM;


typedef struct _PLUGIN_LIVEHTTP_START_PARAM {
    ULONG hnsmsSessionHdl;                /* HNSM server session handle*/

} PLUGIN_LIVEHTTP_START_PARAM;


typedef enum PLAYER_TARGET_TYPE_
{
    PLAYER_TARGET_IPCLIENT = 1
} PLAYER_TARGET_DEVICE_TYPE;

typedef enum PLAYER_CONFIG_TYPE_
{

	PLAYER_CONFIG_TYPE_XCONN_INFO 	= 0,		/* xconnection information structure */
	PLAYER_CONFIG_TYPE_LIVE_CONFIG	= 1,		/* live config structure to dynamically update current running live's configuration */
	PLAYER_CONFIG_TYPE_PLAY_CONFIG	= 2,		/* play config setting */
	PLAYER_CONFIG_TYPE_INVALID					/* Last config*/

} PLAYER_CONFIG_TYPE;



/* ================ Start of player spciefic structures ============================= */


typedef union _PLUGIN_START_PARAM {

	PLUGIN_TRANSFER_START_PARAM 	transfer;
	PLUGIN_TRANSCODE_START_PARAM	transcode;
	PLUGIN_HDDPLAY_START_PARAM		hddplay;
	PLUGIN_HTTPPLAY_START_PARAM		httpPlay;
	PLUGIN_LIVEHTTP_START_PARAM 	livehttp;
	PLUGIN_LIVE_START_PARAM			live;
} PLUGIN_START_PARAM;

typedef enum CON_TYPE_
{
	CON_TYPE_UNDEFINED = 0,
	CON_TYPE_LIVE,         /*!< @brief The connection is a live connection. */
	CON_TYPE_PLAY,        /*!< @brief The connection is a playback connection. */
	CON_TYPE_VOD_PLAY,    /*!< @brief The connection is a VOD playback connection. */
	CON_TYPE_LAST		/* Last value of the enum */

}CON_TYPE;

typedef enum CON_STATUS_
{
	CON_STATUS_UNDEFINED = 0,
	CON_STATUS_CONFIG_ONLY,    /*!< @brief The connection is in the configuration stage. */
	CON_STATUS_ACTIVE,         /*!< @brief The connection is active. */
	CON_STATUS_STOPPED,        /*!< @brief The connection has been stopped (i.e. it is in the process of the stopping). */
	CON_STATUS_LAST		/* Last value of the enum */

}CON_STATUS;

typedef struct PLAYER_XCON_INFO_
{
	CON_TYPE 		con_type; 		/*!< @brief The current type of the given xconnection. */
	ULONG			conn;/*!< @brief The #XCONNID associated with the specified xconnection. */
	CON_STATUS 		stream_status; /*!< @brief The current streaming status on the given xconnection. */
	ULONG			prog_id;       		/*!< @brief The Program ID of the item associated with the xconnection. */
	ULONG     		conn_id;        	/*!< @brief The #XCONNID associated with the specified xconnection. */
	ULONG			file_duration;     /*!< @brief The duration of the file used for the specified connection (in milliseconds). */
	ULONG			file_cut_position; /*!< @brief The file's last cut position in milliseconds, if the file was cut from its start (e.g. review buffer file), or #XDURATION_NULL. */
} PLAYER_XCON_INFO;


typedef struct _PLAYER_CONFIG_PARAM{

	PLAYER_CONFIG_TYPE		config_type;
	void					*plugin_config_param;			/* Optional configuration parameter */

} PLAYER_CONFIG_PARAM;

/* ================ Start of player spciefic structures ============================= */

typedef struct player_session_start_param{
	PLAYER_TYPE_ENUM		play_type;		/* playback type, whether straming or local etc */
	UBYTE					content_id[MAX_CONENTID_STRING_SIZE];	/* Source content ID string which will be dereferred by content util */
	ULONG					context_id;		/* Destination context ID which will be dereferred by core */
	ULONG					session_user_data;	/* unique ID associated with each session set be user while starting playback */
	PLUGIN_START_PARAM		start_param;	/* Optional playback start parameter */
	PLAYER_TARGET_DEVICE_TYPE	targetDevType;

} PLAYER_SESSION_START_PARAM;


typedef struct _player_notification_payload{

	PLAYER_SESSION_HANDLE	handle;
	LONG 					client_data;
	ULONG					context_id;
	PLAYER_NOTIFY_ENUM 		notification;
	ULONG					session_user_data;
	PLAYER_ERROR_REASON		reason;

	union 	{

		ULONG		u_long [2];

		USHORT		u_short [4];

		UBYTE		u_bytes [8];

		LONG		s_long	[2];
	}param;

} PLAYER_NOTIFY_PAYLOAD;


/******************************************************************************\
  Functions prototypes
\******************************************************************************/
typedef unsigned short (*PLAYER_CLIENT_CALLBACK_FUNC)(PLAYER_CLIENT_HANDLE Handle, PLAYER_NOTIFY_PAYLOAD *params );


/*============================================================================*/
STATUS PLAYER_Init (void);
/*!<
  \Description: Initialize module
  \Parameters: None
  \Returns: PLAYER_STATUS_OK on successful completion
        other STATUS value if error occured
  \Caller:CORE (as a part of initialization )*/


/*===========================================================================*/

/*============================================================================*/
STATUS PLAYER_Term(void);
/*!<
  \Description: Terminate module
  \Parameters: None
  \Returns: STATUS_OK on successful completion
  \       other STATUS value if error occured
  \caller: CORE (as a part of termination )
  */

/*===========================================================================*/

/*============================================================================*/
STATUS PLAYER_RegisterClient (
				_in_ UBYTE * client_name,
				_in_ PLAYER_CLIENT_CALLBACK_FUNC  nCallback,
				_in_ LONG client_data,
				_in_ PLAYER_NOTIFY_EVENT_MASK event_group,
				_out_ PLAYER_CLIENT_HANDLE *hClient );
/*!<
  \Description: To register with unified player for the particular groupe of events
  \Parameters:
  \ 		client_name: Name of the client registers with used as a reference
  \			nCallback: funtion pointer for the callback param
  \			client_data: data that will be passed in callback (client purpose)
  \			event_group: mask of the event group in which the client is interested in
  \			hClient:Handle to the client
  \Returns:
  \ 		STATUS_OK on successful reigstration
  \ 		other STATUS value if error occured
  \Caller: App engine
  */

/*===========================================================================*/

/*============================================================================*/
STATUS PLAYER_SetClientEventGroup (
				_in_ PLAYER_CLIENT_HANDLE  hClient,
				_in_ PLAYER_NOTIFY_EVENT_MASK  event_group );
/*!<
  \Description: To change groupe of events in which a client is interested in
  \Parameters:
  \			hClient:Handle to the client
  \			event_group: mask of the event group in which the client is interested in
  \Returns:
  \ 		STATUS_OK on successful change
  \ 		other STATUS value if error occured
  \Caller: App engine
  */

/*===========================================================================*/

/*============================================================================*/
STATUS PLAYER_UnRegisterClient (
				_in_ PLAYER_CLIENT_HANDLE  hClient );
/*!<
  \Description: UnRegister client from unified player
  \Parameters:
  \			hClient:Handle to the client who wants to unregister with
  \Returns:
  \			STATUS_OK on successful unreigstration
  \        	other STATUS value if error occured
  \Caller: App engine
  */

/*===========================================================================*/

/*============================================================================*/
STATUS PLAYER_StartSession (
				_in_ PLAYER_SESSION_START_PARAM start_param,
				_out_ PLAYER_SESSION_HANDLE *hPlayer );
/*!<
  \Description: Start playback session
  \Parameters:
  \			start_param: playback start parameters
  \			hPlayer:Handle to the newly created play session. It will be unique for
  \					each session
  \Returns:
  \			STATUS_OK on successful start of playback
  \			PLAYER_STATUS_ASYNCHRONOUS if the request can't be completed immediatly
  \        	other STATUS value if error occured
  \Caller: App engine
  */

/*===========================================================================*/

/*===========================================================================*/


STATUS PLAYER_StopSession (
			_in_ PLAYER_SESSION_HANDLE	hPlayer,
			_in_ PLAYER_STOP_MODE		stop_mode,
			_in_ LONG					stop_reason );
/*!<
  \Description: Stop playback session
  \Parameters:
  \			hPlayer:Handle to the play session which needs to be stopped
  \			stop_reason:Stop reason to be propagated to core and MS to companion device
  \Returns:
  \			STATUS_OK on successful stop playback trigger
  \			PLAYER_STATUS_ASYNCHRONOUS if the request can't be completed immediatly
  \        	other STATUS value if error occured
  \Caller: App engine
  */

/*===========================================================================*/

/*===========================================================================*/
STATUS PLAYER_SetPosition (
				_in_ PLAYER_SESSION_HANDLE hPlayer,
				_in_ PLAYER_OFFSET origin,
				_in_ LONG   position );
/*!<
  \Description: Set the playback position
  \Parameters:
  \			hPlayer:Handle to the play session whose play position needs to be changed
  \			origin: relative Offset
  \			position:actual position values (in milliseconds)
  \Returns:
  \			STATUS_OK on successful play position change
  \			PLAYER_STATUS_ASYNCHRONOUS if the request can't be completed immediatly
  \        	other STATUS value if error occured
  \Caller: App engine
  */

/*===========================================================================*/

/*===========================================================================*/
STATUS PLAYER_SetConfig (
				_in_ PLAYER_SESSION_HANDLE hPlayer,
				_in_ PLAYER_CONFIG_PARAM param );
/*!<
  \Description: Set the playback configuration
  \Parameters:
  \			hPlayer:Handle to the play session whose play configuration needs to be changed
  \			param:yet to be defined
  \Returns:
  \			STATUS_OK on successful configuration change
  \			PLAYER_STATUS_ASYNCHRONOUS if the request can't be completed immediatly
  \        	other STATUS value if error occured
  \Caller: App engine
  */

/*===========================================================================*/

/*===========================================================================*/
STATUS PLAYER_GetSpeed (
				_in_ PLAYER_SESSION_HANDLE hPlayer,
				_out_ LONG *pSpeed );
/*!<
  \Description: Get the playback speed
  \Parameters:
  \			hPlayer:Handle to the play session whose play speed needs to be retrieved
  \			pSpeed: Speed
  \Returns:
  \			STATUS_OK on successful play speed retrieval
  \        	other STATUS value if error occured
  \			PLAYER_STATUS_ASYNCHRONOUS if the request can't be completed immediatly
  \Caller: App engine
  */

/*===========================================================================*/

/*===========================================================================*/
STATUS PLAYER_GetPosition (
				_in_ PLAYER_SESSION_HANDLE hPlayer,
				_in_ PLAYER_OFFSET	offset,
				_out_ LONG  *pCurPosition );
/*!<
  \Description: Get the playback position
  \Parameters:
  \			hPlayer:Handle to the play session whose play position needs to be retrieved
  \			offset:
  \			position:actual position values since the beginning(in milliseconds)
  \Returns:
  \			STATUS_OK on successful play position retrieval
  \        	other STATUS value if error occured
  \			PLAYER_STATUS_ASYNCHRONOUS if the request can't be completed immediatly
  \Caller: App engine
  */

/*===========================================================================*/


/*===========================================================================*/
STATUS PLAYER_GetConfig (
				_in_ PLAYER_SESSION_HANDLE hPlayer,
				_out_ PLAYER_CONFIG_PARAM *pConfig );
/*!<
  \Description: Get the playback configuration
  \Parameters:
  \			hPlayer:Handle to the play session whose play configuration needs to be retrieved
  \			pConfig:yet to be defined
  \Returns:
  \			STATUS_OK on successful configuration retrieval
  \        	other STATUS value if error occured
  \			PLAYER_STATUS_ASYNCHRONOUS if the request can't be completed immediatly
  \Caller: App engine
  */

/*===========================================================================*/

/*===========================================================================*/
STATUS PLAYER_GetSessionTypeAndHandle (
				PLAYER_SESSION_HANDLE	player_handle,
				PLAYER_SESSION_TYPE 	*session_type,
				PLAYER_SESSION_HANDLE 	*plugin_handle );

/*!<
  \Description: Get the session type and plugin handle of the given player session
  \Parameters:
  \			hPlayer:Handle to the play session whose information is required
  \Returns:
  \			STATUS_OK on successful retrieval
  \        	other STATUS value if error occured
  \Caller: App engine/internal
  */

/*===========================================================================*/

STATUS PLAYER_SetSpeed (_in_ PLAYER_SESSION_HANDLE hPlayer,_in_ LONG pSpeed );
#endif /* _PLAYER_H_ */
