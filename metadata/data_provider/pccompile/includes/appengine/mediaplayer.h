/*******************************************************************************
 *           Copyright (c) 2013       : NDS - News Digital Systems             *
 *                                                                             *
 *            P R O P R I E T A R Y       C O N F I D E N T I A L              *
 *******************************************************************************
 * The copyright of this document is vested in News Digital Systems Ltd.       *
 * without whose prior written permission its contents must not be published,  *
 * adapted or reproduced in any form or disclosed or issued to any third party.*
 ******************************************************************************/

/*! \file mediaplayer.h
 *  \brief Media Player module of AppEngine.
 *
 *  Interfaces to provide the media player capbilites & notifcations to Application
 *  Engines (like Browser ...)
 *  \author Satish Ambati
 *  \see streamstate.h player.h stream.h playercontext.h
 *
 */

#ifndef _MEDIA_PLAYER_H_
#define _MEDIA_PLAYER_H_

/*******************************************************************************
 *                               Defines                                       *
 ******************************************************************************/

/*! Maximum allowed client name length including NULL */
#define MAX_CLIENT_NAME_LENGTH 32

/*! Invalid client handle */
#define INVALID_PLAYER_CLIENT_HANDLE 	(0)

/*! Invalid session handle */
#define INVALID_PLAYER_SESSION_HANDLE 	(0)

/*! Mediaplayer Max content identifier URL length
  * In case of Http play, the URL length can be 1K. In that case MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH
  * will be defined.
  * The default value is equal to content identifier max URL length.
  */
#if defined (MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH)
#define MEDIAPLAYER_MAX_URL_LENGTH                    (MW_SERVICES_SERVER_REQUEST_MAX_URL_LENGTH)
#else
#define MEDIAPLAYER_MAX_URL_LENGTH                    (EPGE_MAX_LOCATOR_URI_LENGTH)
#endif

#define MEDIAPLAYER_DVB_CONTENT_PREFIX                "dvb://"
#define MEDIAPLAYER_RTSP_CONTENT_PREFIX               "rtsp://"
#define MEDIAPLAYER_HTTP_CONTENT_PREFIX               "http://"
#define MEDIAPLAYER_DVB_CONTENT_PREFIX_LENGTH         6

typedef ULONG				MEDIAPLAYER_CLIENT_HANDLE;

typedef ULONG				MEDIAPLAYER_SESSION_HANDLE;

typedef XPOSITION_OFFSET	MEDIAPLAYER_OFFSET;

/*! \brief Mediaplayer Remote play error type
 * This erros are also called as Diagnostic Errors which has sub errors.
 */
typedef DIAG_ERROR_TYPE		MEDIAPLAYER_REMOTE_PLAY_ERROR_TYPE;

typedef enum _MEDIAPLAYER_POSITION_ENUM
{
    MEDIAPLAYER_POSITION_BOF = 0,		/* Play position given since the beggining of file */
    MEDIAPLAYER_POSITION_EOF = 1,		/* Play position given from end of File */
    MEDIAPLAYER_POSITION_CURRENT = 2,	/* Play position given relative to the current play position */

    MEDIAPLAYER_OFFSET_LAST
} MEDIAPLAYER_POSITION;

typedef enum _MEDIAPLAYER_CONTENT_TYPE_ENUM
{
    MEDIAPLAYER_CONTENT_TYPE_LIVE = 0,				/* Content type is live ( tuner -> Decoder )*/
    MEDIAPLAYER_CONTENT_TYPE_HDDPLAY = 1,			/* Content type is HDD play ( HDD -> Decoder )*/
    MEDIAPLAYER_CONTENT_TYPE_IPVOD = 2,				/* content type is IP VOD (VOD servier -> IP Tuner -> Decoder )*/
    MEDIAPLAYER_CONTENT_TYPE_CABLEVOD = 3,			/* content type is IP VOD (VOD servier -> RF Tuner -> Decoder )*/
    MEDIAPLAYER_CONTENT_TYPE_MRDVR = 4,				/* content type is MRDVR (Server HDD -> Decoder )*/
    MEDIAPLAYER_CONTENT_TYPE_HTTP_PLAY = 5,			/* content type is HTTPPLAY (Server -> Decoder )*/

    MEDIAPLAYER_CONTENT_TYPE_LAST
} MEDIAPLAYER_CONTENT_TYPE;

typedef enum _MEDIAPLAYER_STATE_ENUM
{
    MEDIAPLAYER_STATE_NONE = 0,
    MEDIAPLAYER_STATE_PLAY_STARTING = 1,		/* Play start requested only in case the player play state was SKIPPED */
    MEDIAPLAYER_STATE_PLAY_STARTED = 2,			/* Play streaming started */
    MEDIAPLAYER_STATE_PLAY_STOPPED = 3,			/* Play stopped */
    MEDIAPLAYER_STATE_PLAY_STOPPING = 4, 		/* Play stop requested */
    MEDIAPLAYER_STATE_BUFFERING = 5,			/* Content is buffering before it is started or after started */
    MEDIAPLAYER_STATE_PAUSE = 6,				/* Pause completed for the given play session */
    MEDIAPLAYER_STATE_ERROR = 7,			/* Playback Error in mid due to some unrecoverable error */

    MEDIAPLAYER_STATE_LAST
} MEDIAPLAYER_STATE;

typedef enum _MEDIAPLAYER_FAILURE_REASON_ENUM
{
    MEDIAPLAYER_ERR_REASON_NONE = 0,
    MEDIAPLAYER_ERR_REASON_CONTENT_NOT_FOUND = 1,			/* Play failed for content not found  */
    MEDIAPLAYER_ERR_REASON_UNKNOWN = 2,						/* Play failed for unknown reason  */
    MEDIAPLAYER_ERR_REASON_ILLEGAL_FEATURE = 3,				/* Play failed as it is not supported (Like MPEG-4 tune not supported on SD Zapper) */
    MEDIAPLAYER_ERR_REASON_REQUEST_TIMED_OUT = 4,			/* Play update for request timeout */
    MEDIAPLAYER_ERR_REASON_RESOURCE_UNAVAILABLE = 5,		/* Play not allowed for resource not avaialble (like Tuner..)  */
    MEDIAPLAYER_ERR_REASON_NETWORK_ERROR = 6,				/* play errors for network failures like connectivity lost, socket error...  */
    MEDIAPLAYER_ERR_REMOTE_ERROR = 7,                       /* NEW: errors generated by VOD server */

    MEDIAPLAYER_FAILURE_REASON_LAST
} MEDIAPLAYER_ERR_REASON;

/*! Mediaplayer Notify event type when notifed via callback.
  */
typedef enum _MEDIAPLAYER_NOTIFY_EVENT
{
    MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE			= 1,			/* Play state chnage notifications */
    MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHANGE		= 2,			/* Position change notification */
    MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE			= 3,			/* Speed change notification */
    MEDIAPLAYER_NOTIFY_EVENT_NETWORK_STATUS_CHANGE	= 4,			/* Network Signal status change notification */

    MEDIAPLAYER_NOTIFY_EVENT_LAST
} MEDIAPLAYER_NOTIFY_EVENT;

/*! Mediaplayer start play request status when media play is requested.
  */
typedef enum _MEDIAPLAYER_PLAY_REQUEST
{
    MEDIAPLAYER_PLAY_REQUEST_NONE           = 0x000,
    MEDIAPLAYER_PLAY_REQUEST_INITIATED      = 0x001,
    MEDIAPLAYER_PLAY_REQUEST_PENDING        = 0x002,
    MEDIAPLAYER_PLAY_REQUEST_SKIPPED        = 0x003,
    MEDIAPLAYER_PLAY_REQUEST_FAILED         = 0x004,

    MEDIAPLAYER_PLAY_REQUEST_LAST
} MEDIAPLAYER_PLAY_REQUEST;

/*! Mediaplayer config param type when requested for play.
  */
typedef enum _MEDIAPLAYER_CONFIG_PARAM_TYPE_ENUM
{
    MEDIAPLAYER_CONFIG_PARAM_TYPE_NONE		= 0x000,
    MEDIAPLAYER_CONFIG_PARAM_TYPE_PLAY      = 0x001,
    MEDIAPLAYER_CONFIG_PARAM_TYPE_TUNE      = 0x002,
    MEDIAPLAYER_CONFIG_PARAM_TYPE_VOD		= 0x003,

    MEDIAPLAYER_CONFIG_PARAM_TYPE_LAST
} MEDIAPLAYER_CONFIG_PARAM_TYPE;

/*! \brief Play control data incase of MEDIAPLAYER_CONFIG_PARAM_TYPE_PLAY
*/
typedef struct _MEDIAPLAYER_PLAY_CONTROL_PARAM
{
    MEDIAPLAYER_OFFSET origin;		/* Play from a given postion */
    LONG   position;				/* Play from a given relative Position in MilliSeconds */
    LONG   speed;					/* Play with a given speed */
} MEDIAPLAYER_PLAY_PARAM;

/*! \brief Play control data incase of MEDIAPLAYER_CONFIG_PARAM_TYPE_TUNE
*/
typedef struct _MEDIAPLAYER_TUNE_CONTROL_PARAM
{
    BOOLEAN force_tune;							/* In case of LIVE, TRUE - tune irrespective of current tuned service */
} MEDIAPLAYER_TUNE_PARAM;

/*! \brief Play control data incase of MEDIAPLAYER_CONFIG_PARAM_TYPE_PLAY
*/
typedef struct _MEDIAPLAYER_VOD_PARAM
{
    MEDIAPLAYER_PLAY_PARAM						play_control_param;		/* Optional data to pass to control the play while start play */
    PLAYER_PARAMETER_DELIVERY_INFO              delivery_info;
    PLAYER_PARAMETER_VOD_VENDOR_SPECIFIC        vod_vendor_params;
    ULONG                                       vod_service_group_id;	/* Valid for IP VoD only */
    BOOLEAN                                     sgd_force_acq;			/* Valid for Cable VoD only -
                                                                        TRUE - means force SGD to get the GroupId.
                                                                        FALSE - means use the m/w cache GroupId Available, if
                                                                        not Available do the SGDto get the GroupId. */
    ULONG                                       asset_flags;			/* As per file apiplay.h */
    ULONG										content_duration;		/* Asset content duration in seconds */
    PLAYER_PARAMETER_VOD_SERVER_URL_EX          vod_serv_url_ex;		/* VOD Server URI along with content identification */
}MEDIAPLAYER_VOD_PARAM;

/*! \brief Mediaplayer play start configuration paramters based on the MEDIAPLAYER_CONFIG_PARAM_TYPE.
 */
typedef union _MEDIAPLAYER_START_CONFIG_PARAM {
    MEDIAPLAYER_TUNE_PARAM tune_param;
    MEDIAPLAYER_PLAY_PARAM play_control_param;
    MEDIAPLAYER_VOD_PARAM vod_play_param;
} MEDIAPLAYER_START_CONFIG_PARAM;


/*! \brief Mediaplayer Play start parameters.
 *  First Paramter is Source content_id string which will be dereferred by M/w content util or
 *  Application generated content url in the specified format:
 *  1. dvb://<onid.tsid.serviceid>		-- For Dvb service tune
 *  2. rtsp://<AssetId>					-- For VoD playback
 *  3. http://<remote_host>\<path>		-- For Http playback
 */
typedef struct _MEDIAPLAYER_START_PARAM
{
    UBYTE								content_id[MEDIAPLAYER_MAX_URL_LENGTH];
    CONTEXT_ID							context_id;		/* Destination context ID which will be dereferred by core */
    MEDIAPLAYER_CONFIG_PARAM_TYPE		param_type;		/* Optional content playback start parameter type */
    MEDIAPLAYER_START_CONFIG_PARAM		start_param;	/* Optional content playback start parameter */
} MEDIAPLAYER_START_PARAM;

/*! \brief Mediaplayer Error reason data
 * for notify type is MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE when the value is
 * MEDIAPLAYER_STATE_ERROR
 */
typedef struct _MEDIAPLAYER_ERROR_REASON_DATA {
    MEDIAPLAYER_ERR_REASON failure_reason;						/* Failure reason, if state change is MEDIAPLAYER_STATE_ERROR */
    MEDIAPLAYER_REMOTE_PLAY_ERROR_TYPE remote_error_type;	/* Deatiled/Additional Failure information, This value could be
                                                            used to get the detailed sub error with Core for diagnostic purposes. */
} MEDIAPLAYER_ERROR_REASON_DATA;

/*! \brief Mediaplayer callback notify event data when
 * notify type is MEDIAPLAYER_NOTIFY_EVENT_STATE_CHANGE.
 */
typedef struct _MEDIAPLAYER_NOTIFY_PLAY_STATE_DATA
{
    MEDIAPLAYER_STATE play_state;
    MEDIAPLAYER_ERROR_REASON_DATA failure_reason_data;		/* Failure reason data, if state change is
                                                            MEDIAPLAYER_STATE_ERROR */
} MEDIAPLAYER_NOTIFY_PLAY_STATE_DATA;

/*! \brief Mediaplayer callback notify event data when notify
 * type is MEDIAPLAYER_NOTIFY_EVENT_NETWORK_STATUS_CHANGE.
 */
typedef struct _MEDIAPLAYER_NOTIFY_NETWORK_STATUS_DATA
{
    BOOLEAN connected;			/* Network status change: TRUE - Network connected, FALSE - Disconnected*/
} MEDIAPLAYER_NOTIFY_NETWORK_STATUS_DATA;

/*! \brief Mediaplayer callback notify event data when notify
 * type is MEDIAPLAYER_NOTIFY_EVENT_POSITION_CHNAGE.
 */
typedef struct _MEDIAPLAYER_NOTIFY_POSITION_CHANGE_DATA
{
    LONG					position;			/* Relative Position in MilliSeconds for position change notifcation */
    MEDIAPLAYER_POSITION	position_offset;
} MEDIAPLAYER_NOTIFY_POSITION_CHANGE_DATA;

/*! \brief Mediaplayer callback notify event data when notify
 * type is MEDIAPLAYER_NOTIFY_EVENT_SPEED_CHANGE.
 */
typedef struct _MEDIAPLAYER_NOTIFY_SPEED_CHANGE_DATA
{
    LONG speed;			/* new speed value for speed change notifcation */
} MEDIAPLAYER_NOTIFY_SPEED_CHANGE_DATA;

/*! \brief Mediaplayer callback notify event data.
 */
typedef struct _MEDIAPLAYER_NOTIFY_PAYLOAD
{
    MEDIAPLAYER_NOTIFY_EVENT event_type;
    MEDIAPLAYER_SESSION_HANDLE session_handle;
    MEDIAPLAYER_CONTENT_TYPE content_type;
    CONTEXT_ID				context_id;				/* Context on which the notify event belongs to */
    union {
        MEDIAPLAYER_NOTIFY_SPEED_CHANGE_DATA speed_change_data;			/* Data for Notify type 'Speed change' */
        MEDIAPLAYER_NOTIFY_POSITION_CHANGE_DATA position_change_data;	/* Data for Notify type 'Position change' */
        MEDIAPLAYER_NOTIFY_PLAY_STATE_DATA state_change_data;			/* Data for Notify type 'State change' */
        MEDIAPLAYER_NOTIFY_NETWORK_STATUS_DATA network_status;			/* Data for Notify type 'Network status change' */
    }event_payload;
} MEDIAPLAYER_NOTIFY_PAYLOAD;

/*! \brief Mediaplayer current streaming infromation.
 */
typedef struct _MEDIAPLAYER_STREAMING_INFO
{
    MEDIAPLAYER_CONTENT_TYPE content_type;
    MEDIAPLAYER_SESSION_HANDLE session_handle;
    MEDIAPLAYER_STATE play_state;
    MEDIAPLAYER_ERROR_REASON_DATA failure_reason_data;		/* Failure reason data, if state change is
                                                        MEDIAPLAYER_STATE_ERROR */
} MEDIAPLAYER_STREAMING_INFO;

typedef struct _MEDIAPLAYER_CONTEXT_INFO
{
    CONTEXT_ID context_id;
    BOOLEAN is_primary_context;
} MEDIAPLAYER_CONTEXT_INFO;

/*! \brief Function pointer for the callback.
 *  \param payload - Contains event type, session handle, content type and
 *			event sepecifc Payload information.
*/
typedef void (*MEDIAPLAYER_CALLBACK_FUNC)(MEDIAPLAYER_CLIENT_HANDLE handle,
                                          MEDIAPLAYER_NOTIFY_PAYLOAD *payload);

/*******************************************************************************
 *                          Public Function Prototypes                         *
 ******************************************************************************/

/*! \brief Method to register as client with media player
 *  \param[in] client_name Client name.
 *  \param[in] callback_fn Client call back function.
 *  \param[out] client_handle Pointer to store the handle.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERRegisterClient (_in_ char * client_name,
                                         _in_ MEDIAPLAYER_CALLBACK_FUNC  callback_fn,
                                         _out_ MEDIAPLAYER_CLIENT_HANDLE *client_handle);

/*! \brief Method to de register as client with media player
 *  \param[in] client_handle Handle to the client.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERDeRegisterClient (_in_ MEDIAPLAYER_CLIENT_HANDLE client_handle);


/*! \brief Method to get the available play context list.
 *         Each play conext referes to a playback instance.
 *		   The maximum supported context will be EPGE_MAX_NUMBER_OF_CONTEXTS.
 *  \param[out] context_info_list Pointer from the caller to get the list of available
 *				context specific information.
 *  \param[out] no_contexts No of available contexts.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS ENGAPIMEDIAPLAYERGetContextInfoList (_in_out_ MEDIAPLAYER_CONTEXT_INFO *context_info_list,
                                            _out_ USHORT *no_contexts);


/*! \brief Method to Request playback start
 *  \param[in] start_param Params for playback start request.
 *  \param[out] session_handle Unique session handle for the playback start request.
 *  \param[out] request_state State of the request. Valid only if the return STATUS is OK.
 *  \retval OK On success.
 *  \retval ILLEGAL_FEATURE On play not allowed/supported.
 *  \retval STATUS_RESOURCE_UNAVAILABLE On resource unavailable for playing content.
 *  \retval ERROR On any other failure.
 */
STATUS  ENGAPIMEDIAPLAYERStartPlay (_in_ MEDIAPLAYER_START_PARAM *start_param,
                                    _out_ MEDIAPLAYER_SESSION_HANDLE *session_handle,
                                    _out_ MEDIAPLAYER_PLAY_REQUEST *request_state);

/*! \brief Method to Request playback stop.
 *         After play stop requested the session handle is not valid.
 *  \param[in] session_handle handle for the playback request.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERStopPlay (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle );

/*! \brief Method to set playback speed.
 *         No validation for the given speed value as the capability is dependent to target platform.
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] speed Speed to set.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERSetSpeed (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                   _in_ LONG speed );

/*! \brief Method to Set the playback position
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] origin Playback offset to set position.
 *  \param[in] position Position in milli seconds.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERSetPosition (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                      _in_ MEDIAPLAYER_OFFSET origin,
                                      _in_ LONG   position );

/*! \brief Method to get playback speed
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] speed Speed to set.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERGetSpeed (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                   _out_ LONG *speed );

/*! \brief Method to get the playback position
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] position to the play session whose play position needs to be retrieved
 *				position:actual position values since the beginning(in milliseconds)
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERGetPosition (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                      _out_ LONG   *position );

/*! \brief Method to get the content duration
 *  \param[in] session_handle handle for the playback request.
 *  \param[in] duration Content duration in milliseconds
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERGetContentDuration (_in_ MEDIAPLAYER_SESSION_HANDLE session_handle,
                                             _out_ ULONG   *duration );

/*! \brief Method to get the current decoding streaming content information
 *  \param[in] context_id Context id for which metadata is requested.
 *  \param[out] streaming_info Current Streaming content metadata.
 *  \retval OK On success.
 *  \retval ERROR On failure.
 */
STATUS  ENGAPIMEDIAPLAYERGetCurrentStreamingInfo (_in_ CONTEXT_ID context_id,
                                                  _out_ MEDIAPLAYER_STREAMING_INFO *streaming_info);

/*******************************************************************************
 *                          Public Function Within AppEngine                   *
 ******************************************************************************/

/*! \brief Method to init mediaplayer.
 *  \param[in] void.
 *  \retval void
 */
void MEDIAPLAYER_Init(void);

/*! \brief Method to notify the event happened at plug-in to mediaplayer.
 *  \param[in] streaming_info Streaming info.
 *  \retval TRUE If the event is consumed by media player.
 *  \retval FALSE Otherwise.
 */
BOOLEAN MEDIAPLAYER_Notify (_in_ MEDIAPLAYER_NOTIFY_PAYLOAD *stream_notify  );

#if 0
/*! \brief Method to Initialize payload taking session handle as input.
 *  \param[in] session handle
 *  \retval TRUE If the event is consumed by media player.
 *  \retval FALSE Otherwise.
 */
STATUS MEDIAPLAYER_InitNotifyPayloadHeader(_in_out_ MEDIAPLAYER_NOTIFY_PAYLOAD *mp_notify_pl);
#endif

#endif /* _MEDIA_PLAYER_H_ */
