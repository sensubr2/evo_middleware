/******************************************************************************
*           Copyright (c) 2006       : NDS - News Digital Systems             *
*                                                                             *
*            P R O P R I E T A R Y       C O N F I D E N T I A L              *
*******************************************************************************
* The copyright of this document is vested in News Digital Systems Ltd.       *
* without whose prior written permission its contents must not be published,  *
* adapted or reproduced in any form or disclosed or issued to any third party.*
*******************************************************************************
*                                                                             *
*  Project Name        :  AppEngine                                           *
*  Task/Module Name    :  XTV Application engine client module                *
*  File Name           :  Stream.h                                            *
*  Author              :  Ruchid                                           *
*  Originated          :                                                      *
*                                                                             *
*  Description         :  Interface to deal with Stream                       *
*                      :                                                      *
*                                                                             *
*******************************************************************************
*                                                                             *
*  Last Modification  (Ref. PVCS for Modification History)                    *
*  -------------------------------------------------------                    *
*  $Revision:   1.12  $$Author:   ruchid  $$Date:   Jun 25 2007 20:09:58  $ *
*                                                                             *
******************************************************************************/
#ifndef STREAMSTATE_INCLUDED
#define STREAMSTATE_INCLUDED

/*Indicates that we tried enable/disable PVR when PVR is
  already in enabled/disabled state.*/
#define PVR_IN_SAME_STATE    30

#define NO_OF_CONTEXTS      (4)

#define MAX_LVP_CONFIG_SIZE (3)

/*These defines are added for restart EPG.*/
#define  OFFSET_MASK_NONE         (0x00000000)
#define  OFFSET_VALUE_MASK        (0x00000001)

/* stream type(s) */
/* !!!Important: this enum dupliated in LPS also to handle LTC cases. So please
   take care of enum 'LPS_STREAM_TYPE' whenever changes done in this enum.

   !Note: This duplicaion will be avoided by adopting LPS to access Unified planner */
typedef enum
    _STREAM_TYPE
    {
        STREAM_TYPE_NONE                    = 0x000,
        STREAM_TYPE_LIVE                    = 0x001,
        STREAM_TYPE_RECORD                  = 0x002,
        STREAM_TYPE_PLAYBACK                = 0x004,
        STREAM_TYPE_REVIEWBUFFER_PLAYBACK   = 0x008,
        STREAM_TYPE_REVIEWBUFFER            = 0x010,
        STREAM_TYPE_HTTP_PLAYBACK           = 0x020,
        STREAM_TYPE_CONTENT_STREAMING       = 0x040,
        STREAM_TYPE_ALL                     = 0x080
    } STREAM_TYPE;

/* java notification new stream state */
typedef enum
    _STREAM_STATE
    {
        STREAM_STATE_STARTED      = 0x000,
        STREAM_STATE_STOPPED            = 0x001,
        STREAM_STATE_START_FAILED       = 0x002,
        STREAM_STATE_STARTING           = 0x003,
        STREAM_STATE_CREATED            = 0x004,
        STREAM_STATE_STOPPING           = 0x005,
        STREAM_STATE_STOP_FAILED        = 0x006,
        STREAM_STATE_PAUSED             = 0x007,
        STREAM_STATE_CONFIGURED            = 0x008,
        STREAM_STATE_NONE       = 0x00F
    } STREAM_STATE;

/* playback position */
typedef enum
    _PLAYBACK_POSITION
    {
        STREAM_PLAYBACK_BOF          = 0x000,
        STREAM_PLAYBACK_EOF          = 0x001,
        STREAM_PLAYBACK_CURR         = 0x002,
        STREAM_PLAYBACK_REACHED_NEW_EVENT  = 0x003,
        STREAM_PLAYBACK_SERVER_BUFFER_DEPTH_EXPIRED = 0x4,
        STREAM_PLAYBACK_NONE = 0x5
    } PLAYBACK_POSITION;

typedef enum
    _PLAY_ERR_STATE
    {
        PLAY_ERR_STATE_NONE = -60,
        EVENT_NOT_STARTED   = -61,
        CARD_NOT_INSERTED   = -62,
        CARD_NOT_PAIRED     = -63,
        CARD_XTV_NOT_SUPPORTED = -64,
        PLAY_ERR_PLAYBACK_FAILED = -65,
        PLAY_ERR_EHDD_NOT_ENABLED = -66,
        PLAY_ERR_CONTENT_NOT_AVAILABLE = -67
    }PLAY_ERR_STATE;

/* Transition types */
typedef enum
    _TRANSITION_TYPE
    {
        TRANSITION_TYPE_NONE                    = 0x000,
        TRANSITION_TYPE_NONE_TO_LIVE            = 0x001,
        TRANSITION_TYPE_LIVE_TO_LIVE            = 0x002,
        TRANSITION_TYPE_PLAYBACK_TO_LIVE        = 0x003,
        TRANSITION_TYPE_RBPLAYBACK_TO_NEWLIVE   = 0x004,
        TRANSITION_TYPE_RBPLAYBACK_TO_SAMELIVE  = 0x005,
        TRANSITION_TYPE_LIVE_TO_RBPLAYBACK      = 0x006,
        TRANSITION_TYPE_RBPLAYBACK_TO_PLAYBACK  = 0x007,
        TRANSITION_TYPE_LIVE_TO_PLAYBACK        = 0x008,
        TRANSITION_TYPE_PLAYBACK_TO_PLAYBACK    = 0x009,
        TRANSITION_TYPE_NONE_TO_PLAYBACK        = 0x010,
        TRANSITION_TYPE_STREAMING_TO_STREAMING  = 0x011
    } TRANSITION_TYPE;

/* LIVE state on tune request */
typedef enum
    _TUNE_STATE
    {
        TUNE_STATE_NONE             = 0x000,
        TUNE_STATE_INITIATED        = 0x001,
        TUNE_STATE_PENDING          = 0x002,
        TUNE_STATE_SKIPPED          = 0x003,
        TUNE_STATE_NOT_SUPPORTED    = 0x004,
        TUNE_STATE_TS_NOT_FOUND     = 0x005,
        TUNE_STATE_LAST
    } TUNE_STATE;

/* Stream Transition states */
typedef enum
    _TRANSITION_STATE
    {
        TRANSITION_STATE_NONE       = 1,
        TRANSITION_STATE_PROGRESS   = 2,
        TRANSITION_STATE_PENDING    = 3,
        TRANSITION_STATE_LAST
    } TRANSITION_STATE;

typedef struct
_STREAM_EVENT
{
    STREAM_TYPE streamType;
    STREAM_STATE newStreamState;
    ULONG reason_code;
}STREAM_EVENT;
/* Used to Set or Clear Transitions that are pending */
typedef enum
    _PENDING_TRANSITION_MASK
    {
        TRANSITION_PENDING_MASK_NONE           = 0x00,
        TRANSITION_PENDING_MASK_RB_START       = 0x01,
        TRANSITION_PENDING_MASK_RB_STOP        = 0x02,
        TRANSITION_PENDING_MASK_RB_CLEANUP     = 0x04,
        TRANSITION_PENDING_MASK_PLAYBACK_STOP  = 0x08,
        TRANSITION_PENDING_MASK_METADATA       = 0x10,
        TRANSITION_PENDING_MASK_LINEAR_OTT_STOP = 0x20,
        TRANSITION_PENDING_MASK_USB_CAM_LIVE    = 0x40,
        TRANSITION_PENDING_MASK_LAST_VALUE
    } TRANSITION_PENDING_MASK;

/* Error reason codes that will come in case of Playback. This is used to
identify the reason for playabck stop in case of MRDVR */
typedef enum
    _ERROR_REASON_CODE
    {
        ERROR_REASON_CODE_UNDEF = -1,
        ERROR_REASON_CODE_OK                     = 0x000,
        ERROR_REASON_CODE_USER_REQUESTED         = 0x001,
        ERROR_REASON_CODE_FILE_ERROR             = 0x002,
        ERROR_REASON_CODE_IP_SERVER_ERROR        = 0x003,
        ERROR_REASON_CODE_IP_NETWORK_DOWN        = 0x004,
        ERROR_REASON_CODE_IP_CONNECT_REQ_FAILED  = 0x005,
        ERROR_REASON_CODE_IP_MAX_SESSION_REACHED = 0x006,
        ERROR_REASON_CODE_IP_ACCESS_DENIED       = 0x007,
        ERROR_REASON_CODE_HTTP_REQUEST_TIMED_OUT = 0x008,
        ERROR_REASON_CODE_EHDD_NOT_ENABLED       = 0x009,
        ERROR_REASON_CODE_UNDERFLOW              = 0x00A,
        ERROR_REASON_CODE_UNDERFLOW_RECOVERED    = 0x00B,
        ERROR_REASON_CODE_TUNER_CONFLICT         = 0x00C,
        ERROR_REASON_CODE_MGW_NOT_RESPONDING     = 0x00D,
        ERROR_REASON_CODE_MGW_MAX_CONNECTIONS_REACHED     = 0x00E,
        ERROR_REASON_CODE_MGW_COMMUNICATION_ERROR     = 0x00F,
        ERROR_REASON_CODE_DISK_FULL              = 0x010,
        ERROR_REASON_CODE_PRM_RESPONSE_PARAM_ERROR = 0x11,
        ERROR_REASON_CODE_CONTENT_NOT_AVAILABLE = 0x12,
        ERROR_REASON_CODE_PPSC_INTERNAL_ERROR = 0x13,
        ERROR_REASON_CODE_PPS_COMMUNICATION_ERROR = 0x14,
        ERROR_REASON_CODE_PPS_INTERNAL_SERVER_ERROR = 0x15,
        ERROR_REASON_CODE_PPS_SERVER_NOT_IMPLEMENTED = 0x16,
        ERROR_REASON_CODE_PPS_SERVICE_UNAVAILABLE = 0x17,
        ERROR_REASON_CODE_PPS_BAD_REQUEST = 0x18,
        ERROR_REASON_CODE_PPS_RESOURCE_DOES_NOT_EXIST = 0x19,
        ERROR_REASON_CODE_PPS_INVALID_ACCEPT_HEADER = 0x1A,
        ERROR_REASON_CODE_PPS_TRANSACTION_TIMEOUT = 0x1B,
        ERROR_REASON_CODE_PPS_MISSING_METADATA = 0x1C,
        ERROR_REASON_CODE_PPS_NOT_AUTHORIZED = 0x1D,
        ERROR_REASON_CODE_PPS_UNKNOWN = 0x1E,
        ERROR_REASON_CODE_RECOVERED_CONTENT_NOT_AVAILABLE = 0x1F,
        ERROR_REASON_CODE_MGW_READ_DELAY_ERROR = 0x20,
        ERROR_REASON_CODE_PLAYER_UNKNOWN_SERVICE = 0x21,
        ERROR_REASON_CODE_THIRD_PARTY_SCRAMBLED_SERVICE_CAM = 0x22,
        ERROR_REASON_CODE_THIRD_PARTY_SCRAMBLED_SERVICE_PMT_CHANGE = 0x23,
        ERROR_REASON_CODE_LAST
    } ERROR_REASON_CODE;

typedef enum
    _PLAYER_CONTEXT_EVENT
    {
        EVENT_TYPE_SIGNAL_STATUS = 0x0000,
        EVENT_TYPE_TUNE_STATUS = 0x0001,
        EVENT_TYPE_STREAM_STATE = 0x0002,
        EVENT_TYPE_REVIEW_BUFFER_STATE = 0x0004,
        EVENT_TYPE_CA_UNKNOWN_CAS_STATUS = 0x0008,
        EVENT_TYPE_BLOCKED_CHANNEL_STATUS = 0x0010,
        EVENT_TYPE_VIEWING_STATUS = 0x0020,
        EVENT_TYPE_PURCHASE_STATUS = 0x0040,
        EVENT_TYPE_CA_OSD_STATUS = 0x0080,
        EVENT_TYPE_COMPONENT_STATUS = 0x0100,
        EVENT_TYPE_SWITCH_BACK = 0x0200,
        EVENT_TYPE_CONFIGURED_STATUS = 0x0400
    } PLAYER_CONTEXT_EVENT;

typedef enum
    _SWAP_REASON_CODE
    {
        SWAP_IN_PROGRESS = -59
    } SWAP_REASON_CODE;

typedef enum _PB_CONFIG_MASK
{
    PB_CONFIG_NONE_MASK = 0x00,
    PB_CONFIG_SPEED_MASK = 0x01,
    PB_CONFIG_OFFSET_MASK = 0x02,
    PB_CONFIG_POSITION_MASK = 0x04,
    PB_CONFIG_PREVIEW_MODE_MASK = 0x08,
    PB_CONFIG_LED_MODE_MASK = 0x10,
    PB_CONFIG_FECM_MASK = 0x20,
    PB_CONFIG_OFFER_ID_MASK = 0x40,
    PB_CONFIG_ENCRYPTION_SCHEME_MASK = 0x80,
    PB_CONFIG_PHYSICAL_ASSET_ID_MASK = 0x100,
    PB_CONFIG_CATALOG_ID_MASK = 0x200,
    PB_CONFIG_CATCHUP_MASK = 0x400
}PB_CONFIG_MASK;

/*MAX_LVP_CONFIG_SIZE needs to be increased whenever new element is added in PLAYBACK_TYPE*/
typedef enum _PLAYBACK_TYPE
{
    PLAYBACK_TYPE_INVALID = 0,
    PLAYBACK_TYPE_LOCAL = 1,
    PLAYBACK_TYPE_HOME_NETWORK = 2,
    PLAYBACK_TYPE_REMOTE_NETWORK = 3,
    PLAYBACK_TYPE_LAST
} PLAYBACK_TYPE;

/* Mapped to Java Interface @ com.nds.epg.xtvsi.ContentOffsetInfo.java */
typedef enum _CONTENT_OFFSET_TYPE
{
    CONTENT_OFFSET_TYPE_INTRO_START   = 0x100,
    CONTENT_OFFSET_TYPE_INTRO_END     = 0x101,
    CONTENT_OFFSET_TYPE_SUMMARY_START = 0x102,
    CONTENT_OFFSET_TYPE_SUMMARY_END   = 0x103,
    CONTENT_OFFSET_TYPE_CREDITS_START = 0x104,
    CONTENT_OFFSET_TYPE_CREDITS_END   = 0x105,
    CONTENT_OFFSET_TYPE_LAST
} CONTENT_OFFSET_TYPE;

typedef enum _OFFSET_HANDLE
{
    OFFSET_HANDLE_INVALID = 0,
    LVP_TRIGGER_OFFSET_HANDLE = 1,
    BILL_ON_VIEW_TRIGGER_OFFSET_HANDLE = 2,
    /* offsets related to skip credit uses CONTENT_OFFSET_TYPE STARTS here */
    OFFSET_HANDLE_SKIP_WINDOW_INTRO_START = CONTENT_OFFSET_TYPE_INTRO_START,
    OFFSET_HANDLE_SKIP_WINDOW_INTRO_END,
    OFFSET_HANDLE_SKIP_WINDOW_SUMMARY_START,
    OFFSET_HANDLE_SKIP_WINDOW_SUMMARY_END,
    OFFSET_HANDLE_SKIP_WINDOW_CREDITS_START,
    OFFSET_HANDLE_SKIP_WINDOW_CREDITS_END,
    /* offsets related to skip credit END */
    OFFSET_HANDLE_LAST
} OFFSET_HANDLE;

typedef  enum _TUNE_REQUEST_NOTIFICATION_REASON
{
    TUNE_REQUEST_REASON_UNKNOWN                = 0x000,
    TUNE_REQUEST_SWITCH_CURRENT_SERVICE_TO_OTT = 0x001
} TUNE_REQUEST_NOTIFICATION_REASON;


typedef enum _STREAMSTATE_PROPERTY
{
    PROPERTY_LIVE
}STREAMSTATE_PROPERTY;

typedef struct _RB_PAYLOAD{
    CONTEXT_ID context;
    ULONG reason;
} RB_PAYLOAD;

/*enum to be used for both XPVR(old) and UPlayer(new) */
typedef struct _STREAM_XCONN_INFO{
    ULONG       con_type;       /*!< @brief The current type of the given xconnection. */
    ULONG           conn;/*!< @brief The #XCONNID associated with the specified xconnection. */
    ULONG       stream_status; /*!< @brief The current streaming status on the given xconnection. */
    ULONG           prog_id;            /*!< @brief The Program ID of the item associated with the xconnection. */
    ULONG           conn_id;            /*!< @brief The #XCONNID associated with the specified xconnection. */
    ULONG           file_duration;     /*!< @brief The duration of the file used for the specified connection (in milliseconds). */
    ULONG           file_cut_position; /*!< @brief The file's last cut position in milliseconds, if the file was cut from its start (e.g. review buffer file), or #XDURATION_NULL. */
} STREAM_XCONN_INFO;

#ifdef FEATURE_DRM_ABR_VOD
typedef struct _EXTRA_PB_INFO
{
    HFECM_TYPE fecm;
    PHYSICAL_CONTENT_ID asset_id;
    XULONG offer_id;
    XLONG catalog_id;
    XUCHAR encryption_scheme;
}EXTRA_PB_INFO;
#endif

/*Cache the playback configration parameters for the one session*/
typedef struct _PLAY_CONFIG_PARAM
{
#ifdef FEATURE_DRM_ABR_VOD
    /* Information required for ABR VOD playback*/
    EXTRA_PB_INFO        extra_pb_info;
#endif
    XULONG               config_mask;
    XLONG                speed;
    XPOSITION_OFFSET     offset;
    XLONG                position;
    XBOOL                preview_mode;
    XBOOL                is_catchup;
    XLED_MODE            led_mode;
    LOCATOR              pb_locator;
    XBOOL                valid_session;
} PLAY_CONFIG_PARAM;

typedef struct _CLIENT_LVP_CONFIG
{
    PLAYBACK_TYPE playback_type;
    ULONG time_inteval;
} CLIENT_LVP_CONFIG;

typedef struct EPG_TUNE_PARAMS
{
    XLONG offset_value;
    XPOSITION_OFFSET offset_type;
    ULONG offset_mask;
   BOOLEAN force_tune;
}EPG_TUNE_PARAMS;

typedef struct _SWITCH_BACK_ATTRIBUTE
{
    LOCATOR src_loc;
}SWITCH_BACK_ATTRIBUTE;

typedef struct _ADD_ON_REQUEST
{
    SWITCH_BACK_ATTRIBUTE switch_back_attrubute;
    DELIVERY_DESC deliv_desc;
    USHORT attribute_type;
}ADD_ON_REQUEST;

typedef enum _ADD_ON_ATTRIBUTE_TYPE
{
    ATTRIBUTE_TYPE_SWITCH_BACK = 1,
    ATTRIBUTE_TYPE_DSMCC_SVC_LIST_AQUISTION = 2
}ADD_ON_ATTRIBUTE_TYPE;

/* This cache is used for MRDVR playback. Since the catalog of
remote server is not accessible via XTV catalog before starting
the playback Engine retrieve the requirted info via mdm query and caches it.*/
typedef struct _NW_EVENT_CACHE
{
    ULONG          recorded_time;
    ULONG          duration;
#ifdef FEATURE_HEP_BILL_ON_VIEW
    ULONG          report_status;
    ULONG          prog_id;
    ULONG          offer_id;
    UBYTE          is_hep;
#endif /* FEATURE_HEP_BILL_ON_VIEW */
    UBYTE          main_genre;
    UBYTE          sub_genre;
    UBYTE          content_bits;
    UBYTE          parental_rating;
    UBYTE          content_type;
    SERVICE_REF    service_ref;
    BOOLEAN        is_valid;
    USHORT         channel_number;
} NW_EVENT_CACHE;

typedef struct _EPGE_XNOTIFY_PAYLOAD
{
    CONTEXT_ID context_id;
    XNOTIFY_PAYLOAD xnotify_payload;
} EPGE_XNOTIFY_PAYLOAD;
typedef struct _EPGE_CONFLICT_PARAM
{
    CONTEXT_ID context_id;
    LOCATOR locator;
    XULONG conflict_handle;
} EPGE_CONFLICT_PARAM;

typedef struct _EPGE_TUNE_PARAM
{
    LOCATOR     locator;
    XULONG      conflict_handle;
    XULONG      session_handle;
    TUNE_STATE  tune_state;
    CONTEXT_ID  context_id;
    XLONG offset_value;
    XLONG       speed;
    XPOSITION_OFFSET offset_type;
    ULONG offset_mask;
    BOOLEAN     force_tune;
    BOOLEAN     is_conversion_required;
} EPGE_TUNE_PARAM;

typedef struct _EPGE_PLAYBACK_PARAM
{
    XULONG session_handle;
    XULONG position;
    CONTEXT_ID context_id;
    PLAY_ERR_STATE play_err_state;
    LOCATOR xtv_event_locator;
} EPGE_PLAYBACK_PARAM;

typedef void (*StreamPosHandler)( _in_ PLAYBACK_POSITION newPostionOffset,_in_ XLONG newPosition) ;
typedef void (*TuneRequestHandlerEventCallback)(_in_ TUNE_REQUEST_NOTIFICATION_REASON reason);
typedef void (*StreamSpeedHandler)( _in_ STREAM_TYPE streamType,_in_ XLONG newSpeed) ;
typedef void (*StreamTuneStateHandler)(_in_ TUNE_STATE tune_state) ;
typedef void (*StreamStateHandler)( _in_ STREAM_TYPE streamType,_in_ STREAM_STATE newState, _in_ ULONG reason_code) ;
typedef void (*StreamUpdateHandler)( _in_ STREAM_TYPE streamType,_in_ ULONG reason_code) ;
#ifdef FEATURE_CONTENT_STREAMING
typedef void (*ContentStreamingStatusCallback)(void);
#endif /* FEATURE_CONTENT_STREAMING */

typedef void (*StreamOffsetReachedHandler)(_in_ STREAM_TYPE streamType, _in_ USHORT offset_type, _in_ ULONG offset_value);

/*********************External Functions exposed*****************************/

/******************************************************************************
Function    :   ENGAPIStreamStateLiveTune

Description :   Tunes to the supplied service reference

Parameters  :   _in_ LOCATOR * locator,
                _in_ XULONG * conflict_handle,
                _in_ BOOLEAN force_tune
                _out_ TUNE_STATE *tune_state
                _in_ BOOLEAN is_conversion_required - Varibale holds the info
                             that whether the conversion from SAT to IP or
                             IP to SAT reuired or not for a Hybrid service.
                 _in_ CONTEXT_ID context_id

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred.
*****************************************************************************/
XSTATUS ENGAPIStreamStateLiveTune(_in_ LOCATOR * locator,
    _out_ XULONG *conflict_handle, _in_ BOOLEAN force_tune,
    _out_ TUNE_STATE *tune_state, _in_ BOOLEAN is_conversion_required, _in_ CONTEXT_ID context_id);

/******************************************************************************
Function    :   ENGAPIStreamStateLiveTuneEx

Description :   Tunes to the supplied service reference

Parameters  :   _in_ LOCATOR *locator,
                _in_ XULONG *conflict_handle,
                _in_ XULONG session_handle,
                _out_ TUNE_STATE *tune_state
                _in_ CONTEXT_ID context_id
                _in_ BOOLEAN force_tune
                _in_ BOOLEAN is_conversion_required - Varibale holds the info
                             that whether the conversion from SAT to IP or
                             IP to SAT reuired or not for a Hybrid service.

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred.
*****************************************************************************/
XSTATUS ENGAPIStreamStateLiveTuneEx(_in_out_ EPGE_TUNE_PARAM *tune_param);


/******************************************************************************
Function    :   ENGAPIStreamStateStartPlayBack

Description :   Start playback for the supplied xprogram identifier from the
                given position.

Parameters  : _in_ CONTEXT_ID context_id
                _in_ LOCATOR *xtv_event_locator
                _in_ XULONG position
                _out_ PLAY_ERR_STATE *play_err_state

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS ENGAPIStreamStateStartPlayBack (_in_ CONTEXT_ID context_id,
    _in_ LOCATOR *xtv_event_locator, _in_ XULONG position, _out_ PLAY_ERR_STATE *play_err_state);


/******************************************************************************
Function    :   ENGAPIStreamStateStartPlayBackEx

Description :   Start playback for the supplied xprogram identifier from the
                given position for a given mediaplayer session handle.

Parameters  : _in_out_ EPGE_PLAYBACK_PARAM *playback_param

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateStartPlayBackEx (_in_out_ EPGE_PLAYBACK_PARAM *playback_param);

/******************************************************************************
Function    :   ENGAPIStreamStateStartConfiguredPlayBack

Description :   Start playback for the supplied configration

Parameters  : _in_ CONTEXT_ID context_id
                _in_   PLAY_CONFIG_PARAM *playback_config_param
                _out_  PLAY_ERR_STATE *play_err_state

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateStartConfiguredPlayBack (_in_ CONTEXT_ID context_id,
                _in_ PLAY_CONFIG_PARAM *playback_config_param, _out_ PLAY_ERR_STATE *play_err_state);

/******************************************************************************
Function    :   ENGAPIStreamStateCatchLive

Description :   Catches up with live stream. returns the prog id if there is a conflict

Parameters  :   _in_ CONTEXT_ID context_id
                    _out_ XULONG * conflict_handle

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS ENGAPIStreamStateCatchLive(_in_ CONTEXT_ID context_id, _out_ XULONG * conflict_handle);

/******************************************************************************
Function    :   ENGAPIStreamStateCatchLiveEx

Description :   Catches up with live stream. returns the prog id if there is a conflict

Parameters  :  _in_ XULONG session_handle
                      _in_ CONTEXT_ID context_id
                      _out_ XULONG * conflict_handle

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS ENGAPIStreamStateCatchLiveEx(_in_ XULONG session_handle, _in_ CONTEXT_ID context_id, _out_ XULONG * conflict_handle);


/******************************************************************************
Function    :   ENGAPIStreamStateStopDecoder

Description :   used to stop whatever is current showing whether playback
                (including RBPB) or live, of primary context

Parameters  :   None

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateStopDecoder(void);

/******************************************************************************
Function    :   ENGAPIStreamStateStopDecoderEx

Description :   used to stop whatever is current showing whether playback
                (including RBPB) or live

Parameters  :   _in_ CONTEXT_ID context_id

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateStopDecoderEx(_in_ CONTEXT_ID context_id);

/******************************************************************************
Function    :   ENGAPIStreamStateStopDecoderUpdateMPInfo

Description :   used to update the prev_session_handle to session of prev tune initiated by EPG,
                if prev_session_handle is invalid

Parameters  :   _in_ CONTEXT_ID context_id,
                _in_ XULONG session_handle

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateStopDecoderUpdateMPInfo( _in_ CONTEXT_ID context_id, _in_ XULONG session_handle);

/******************************************************************************
Function    :   ENGAPIStreamStateSetSpeed

Description :   Sets the playback speed of the stream identified by the
                supplied xconnection

Parameters  :   _in_ XCONNECTION xconnection,
                _in_ XLONG new_speed
                _out_  PLAY_ERR_STATE *play_err_state

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateSetSpeed(_in_ XCONNECTION xconnection,_in_ XLONG new_speed, _out_ PLAY_ERR_STATE *play_err_state);

/******************************************************************************
Function    :   ENGAPIStreamStateSetPlayPosition

Description :   Sets the position of the playback idenitifed by the supplied
                xconnection. note the position is relative to the offset which can
                be either the beginning, current or end of the playback. the new
                position should be supplied in milliseconds.

Parameters  :   _in_ XCONNECTION xconnection,
                _in_ XPOSITION_OFFSET position_offset,
                _in_ XLONG position

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateSetPlayPosition(_in_ XCONNECTION xconnection,
                                _in_ XPOSITION_OFFSET position_offset,
                                _in_ XLONG position);

/******************************************************************************
Function    :   ENGAPIStreamStateGetSpeed

Description :   Gets the speed at which the given stream identified by the xconn
                is playing

Parameters  :   _in_ XCONNECTION xconnection,
                _out_ LONG *speed

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateGetSpeed(_in_ XCONNECTION xconnection,  _out_ LONG *speed);

/******************************************************************************
Function    :   ENGAPIStreamStateGetPlayPosition

Description :   Gets the current playback position of the given stream identified
                by the xconn

Parameters  :   _in_ XCONNECTION xconnection,
                _out_ LONG *position

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateGetPlayPosition(_in_ XCONNECTION xconnection,  _out_ LONG *position);


/******************************************************************************
Function    :   ENGAPIStreamStateGetPausedReason

Description :   Gets the current playback paused state, it is at End of file or beginning of file.
                The state is cached during the EOF and BOF notificaiton from middleware, and cleared during
                playback stop and speed change notification.
                API returns STREAM_PLAYBACK_NONE for playback other than recorded content HDD playback.

Parameters  :  in_ CONTEXT_ID context_id,
                _out_ PLAYBACK_POSITION * reason

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateGetPausedReason(_in_ CONTEXT_ID context_id, _out_ PLAYBACK_POSITION * reason);

/******************************************************************************
Function    :   ENGAPIStreamStateGetPlayPositionEX

Description :   Gets the current playback position of the given stream identified
                by the xconn and the offset type specified

Parameters  :   _in_ XCONNECTION xconnection,
                _in_ XPOSITION_OFFSET position_offset
                _out_ LONG *position

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateGetPlayPositionEX(_in_ XCONNECTION xconnection,_in_ XPOSITION_OFFSET position_offset, _out_ LONG *position);

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT

/******************************************************************************
Function    :   ENGAPIstreamStateGetIPCRBDuration

Description :   Gets the current duration of the given stream

Parameters  :   ULONG *real_duration

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred
******************************************************************************/

XSTATUS ENGAPIstreamStateGetIPCRBDuration(ULONG *real_duration);
#endif

/* Stream Registration functions */
/******************************************************************************
Function    :   ENGAPIStreamStateRegisterStreamPosHandler

Description :   Registers the application for notification of change in stream
                position

Parameters  :   _in_ notification function pointer

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
void
    ENGAPIStreamStateRegisterStreamPosHandler(_in_ StreamPosHandler handler);

/******************************************************************************
Function    :   ENGAPIStreamStateRegisterStreamSpeedHandler

Description :   Registers the application for notification of change in stream
                speed

Parameters  :   _in_ notification function pointer

Returns     :   NONE.
******************************************************************************/
void
    ENGAPIStreamStateRegisterStreamSpeedHandler(_in_ StreamSpeedHandler handler);
/******************************************************************************
Function      :   ENGAPIStreamStateRegisterStreamTuneStateHandler

Description   :   Registers the application handler for notification of tune state change

Parameters    :   _in_ TUNE_STATE tune_state

Returns       :   void
******************************************************************************/
void
    ENGAPIStreamStateRegisterStreamTuneStateHandler(_in_ StreamTuneStateHandler handler);

/******************************************************************************
Function    :   ENGAPIStreamStateGetCurrentDecoderLocator

Description :   retrieves the current showing channel event reference of primary context

Parameters  :   _in_ CONTEXT_ID context_id
                     _out_ LOCATOR *locator

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateGetCurrentDecoderLocator(_out_ LOCATOR *locator);

/******************************************************************************
Function    :   ENGAPIStreamStateGetCurrentDecoderLocatorEx

Description :   retrieves the current showing channel event reference

Parameters  :   _in_ CONTEXT_ID context_id
                     _out_ LOCATOR *locator

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateGetCurrentDecoderLocatorEx(_in_ CONTEXT_ID context_id, _out_ LOCATOR *locator);

/******************************************************************************
Function    :   ENGAPIStreamStateRegisterStreamStateHandler

Description :   Registers the application for notification of change in stream
                state and the reason for change in state

Parameters  :   _in_ notification function pointer

Returns     :   NONE.
******************************************************************************/
void
    ENGAPIStreamStateRegisterStreamStateHandler(_in_ StreamStateHandler handler);

/******************************************************************************
Function    :   ENGAPIStreamStateRegisterStreamUpdateHandler

Description :   Registers the application for notification of update in stream
                state like network timeout or network ready
                (ex: Buffer under flow scenario).

Parameters  :   _in_ notification function pointer

Returns     :   NONE.
******************************************************************************/
void
    ENGAPIStreamStateRegisterStreamUpdateHandler(_in_ StreamUpdateHandler handler);

/******************************************************************************
Function    :   ENGAPIStreamStateGetSourceLocAndDestLoc

Description :   Util function to get the source locator from the given service
                reference and the stored destication locator.

Parameters  :

Returns     :   STATUS.
******************************************************************************/
XSTATUS
    ENGAPIStreamStateGetSourceLocAndDestLoc(_in_ CONTEXT_ID context_id,
        _in_ SERVICE_REF* service, _out_ XLOCATOR*  pDestLocator, _out_ XLOCATOR* pSrcLocator );

/******************************************************************************
Function    :   ENGAPIStreamStateGetCurrentDecoderInfo

Description :   Retrieves the xconnection and stream type of the currently showing
                    primary context stream

Parameters  :_out_ XCONNECTION * xconnection,
                _out_ STREAM_TYPE * stream_type

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateGetCurrentDecoderInfo (_out_ XCONNECTION * xconnection,
                                            _out_ STREAM_TYPE * stream_type);

/******************************************************************************
Function    :   ENGAPIStreamStateGetCurrentDecoderInfo

Description :   Retrieves the xconnection and stream type of the currently showing
                stream

Parameters  :   _in_ CONTEXT_ID context_id
                _out_ XCONNECTION * xconnection,
                _out_ STREAM_TYPE * stream_type

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateGetCurrentDecoderInfoEx (_in_ CONTEXT_ID context_id,
                            _out_ XCONNECTION * xconnection,  _out_ STREAM_TYPE * stream_type);

/******************************************************************************
Function    :   ENGAPIStreamStateGetServiceLocator

Description :   Gets the service Locator for the given stream identified by the xconn

Parameters  :   _in_ XCONNECTION xconnection,
                _out_ LOCATOR *service_loc

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateGetServiceLocator(_in_ XCONNECTION xconnection,  _out_ LOCATOR *service_loc);

/******************************************************************************
Function    :   ENGAPIStreamStateGetLastTuneRequestedServiceLocator

Description :   Gets the service Locator for the given stream identified by
                the xconn or the last tune requested service according to the
                current channel ZAP mode. When the channel zap mode is
                CHANNEL_ZAP_MODE_FAST_ZAP this API will return the last tune
                requested service information, else when not in fast zap mode
                it will return the information of current decoding service, ie the
                last tuned service.

Parameters  :   _in_ XCONNECTION xconnection,
                _out_ LOCATOR *service_loc

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    ENGAPIStreamStateGetLastTuneRequestedServiceLocator(_in_ XCONNECTION xconnection,  _out_ LOCATOR *service_loc);

/*******************************************************************************
 *
 *  Function Name   :  ENGAPIStreamStateGetTuneStatus
 *  Description     : get current tuned stream status.
 *  Parameters      : _in_ CONTEXT_ID context_id
                      _out_ TUNE_STATE*
 *  Changes         :
 *  Returns         : OK if successful , ERROR otherwise
 *
 ******************************************************************************/

STATUS
    ENGAPIStreamStateGetTuneStatus(_in_ CONTEXT_ID context_id, TUNE_STATE * tune_state);

/******************************************************************************
Function    :   ENGAPIStreamStateSetVideoStopMode

Description :   Sets the video stop mode on succesful stop of the current
                decoding xconnection with the given video stop mode.

Parameters  :   _in_ VIDEO_STOP_MODES mode
                _in_ XCONNECTION xconnection

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
*****************************************************************************/
XSTATUS
    ENGAPIStreamStateSetVideoStopMode(_in_ XCONNECTION xconnection,_in_ VIDEO_STOP_MODES mode);

/*******************************************************************************
 *
 *  Function Name   : ENGAPIStreamStateGetCurrentDecoderStreamState
 *  Description     : gets the current decoding stream state
 *  Parameters      : _in_ CONTEXT_ID context_id
                                    _out_ STREAM_STATE*
 *  Changes         :
 *  Returns         : XSTATUS_OK if successful , XSTATUS_ERROR otherwise
 *
 ******************************************************************************/
XSTATUS
    ENGAPIStreamStateGetCurrentDecoderStreamState(_in_ CONTEXT_ID context_id,
                                            _out_ STREAM_STATE* current_stream_state);

/*******************************************************************************
 *
 *  Function Name : ENGAPIStreamStateGetNumberOfContexts
 *  Description   : Gets the number of contexts initialised based on client config
 *
 *  Parameters    : _out_ USHORT *used_no_contexts, number of contexts initialised
 *  Changes       :
 *  Returns       : OK if successful, ERROR otherwise
 *
 ******************************************************************************/
STATUS
    ENGAPIStreamStateGetNumberOfContexts(_out_ USHORT *used_no_contexts);

/*******************************************************************************
 *
 *  Function Name : ENGAPIStreamStateGetContextIDList
 *  Description   : Gets the list of context ID's
 *
 *  Parameters    : _out_ CONTEXT_ID *context_id_list, pointer to array of context ID's
                            _out_ USHORT *used_no_contexts, number of contexts in the list
 *  Changes       :
 *  Returns       : OK if successful, ERROR otherwise
 *
 ******************************************************************************/
STATUS
    ENGAPIStreamStateGetContextIDList(_out_ CONTEXT_ID *context_id_list,
                                    _out_ USHORT *used_no_contexts);

/*******************************************************************************
 *
 *  Function Name : ENGAPIStreamStateGetLastStreamStateStatus
 *  Description   : Gets the last stream state of the context
 *
 *  Parameters    : _in_ CONTEXT_ID context_id, context ID of the context
                            _out_ STREAM_TYPE *stream_type
                            _out_ STREAM_STATE *stream_state
 *  Changes       :
 *  Returns       : OK if successful, ERROR otherwise
 *
 ******************************************************************************/
STATUS
    ENGAPIStreamStateGetLastStreamStateStatus(_in_ CONTEXT_ID context_id, _out_ STREAM_EVENT *stream_event);


/*******************************************************************************
 *
 *  Function Name : ENGAPIStreamStateGetLastStreamStateStatus
 *  Description   : Gets the last stream state of the context
 *
 *  Parameters    : _in_ CONTEXT_ID context_id, context ID of the context
 *  Changes       :
 *  Returns       : TRUE if the context is running, else FALSE
 *
 ******************************************************************************/
BOOLEAN
    ENGAPIStreamStateIsContextActive(_in_ CONTEXT_ID context_id);

/******************************************************************************
Function    :   ENGAPIStreamStateRegisterTuneRequestCallbackHandler

Description :   Registers the listener for Tune Request Handler callback

Parameters  :   _in_ TuneRequestHandlerEventCallback handler

Returns     :   NONE
******************************************************************************/
void ENGAPIStreamStateRegisterTuneRequestCallbackHandler(_in_ TuneRequestHandlerEventCallback handler);

/******************************************************************************
Function    :   ENGAPIStreamStateGetCurrentLiveLocator

Description :   Used to retrive currently or last decoded LIVE locator

Parameters  :   _out_ LOCATOR *current_live_locator

Returns     :   STATUS_OK if successful, STATUS_ERROR otherwise
******************************************************************************/
XSTATUS ENGAPIStreamStateGetCurrentLiveLocator(
        _out_ LOCATOR *current_live_locator);

/*******************************************************************************
 *
 *  Function Name : ENGAPIStreamStateStopAllDecoders
 *  Description   : Stops all the decoders currently running
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : STATUS_OK if successful, STATUS_ERROR otherwise
 *
 ******************************************************************************/

XSTATUS
    ENGAPIStreamStateStopAllDecoders(void);

/*******************************************************************************
 *
 *  Function Name : ENGAPIStreamStateIsAnyContextActive
 *  Description   : Checks if any context is active/running
 *
 *  Parameters    : None
 *  Changes       :
 *  Returns       : TRUE if any context is running, else FALSE
 *
 ******************************************************************************/
BOOLEAN
    ENGAPIStreamStateIsAnyContextActive(void);

/********************************************************************************
 *  Function    :   ENGAPIStreamStateNotifyAVTChange
 *
 *  Description :   Notifies AVT about the changes happening in the stream state
 *
 *  Parameters  :  _in_ ULONG notification
 *                 _in_ STREAM_TYPE stream_type,
 *                 _in_ ULONG speed,
 *                 _in_ ULONG position
 *
 *  Returns     :   None
 ********************************************************************************/
void ENGAPIStreamStateNotifyAVTChange(_in_ CONTEXT_ID context_id, _in_ ULONG notification,
    _in_ STREAM_TYPE stream_type,_in_ ULONG speed,_in_ ULONG position);

#ifdef FEATURE_MEDIA_GATEWAY
/********************************************************************************
 *  Function    :   ENGAPIStreamStateInitiateStreamFollowMe
 *
 *  Description :   Method to Initiate follow me feature.
 *
 *  Parameters  :  _in_ CONTEXT_ID context_id
 *                 _in_ XCONNECTION xconnection
 *
 *  Returns     :   XSTATUS_OK if success else XSTATUS_ERROR
 ********************************************************************************/
XSTATUS ENGAPIStreamStateInitiateStreamFollowMe(_in_ CONTEXT_ID context_id,
                _in_ XCONNECTION xconnection);

/********************************************************************************
 *  Function    :   ENGAPIStreamStateGetStreamFollowMeInfo
 *
 *  Description :   Method to get follow me information
 *
 *  Parameters  :  _in_ CONTEXT_ID context_id
 *                 _in_ LOCATOR *locator
 *                 _out_ XPVR_FOLLOW_ME_INFO follow_me_info
 *
 *  Returns     :   XSTATUS_OK if success else XSTATUS_ERROR
 ********************************************************************************/
XSTATUS ENGAPIStreamStateGetStreamFollowMeInfo(_in_ CONTEXT_ID context_id,
                _in_ LOCATOR *locator, _out_ XPVR_FOLLOW_ME_INFO *follow_me_info);

#endif /*FEATURE_MEDIA_GATEWAY*/


/*******************************************************************************
 *
 *  Function Name : STREAMSTATE_IsStreamTypeNONE
 *  Description   : returns TRUE IF stream type is none
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN
    STREAMSTATE_IsStreamTypeNONE(_in_ CONTEXT_ID context_id);

/*******************************************************************************
 *
 *  Function Name : STREAMSTATE_IsAllStreamTypeNONE
 *  Description   : returns TRUE IF all stream type are none, else FALSE
 *
 *  Parameters    :
 *  Changes       :
 *  Returns       : BOOLEAN
 *
 ******************************************************************************/
BOOLEAN
    STREAMSTATE_IsAllStreamTypeNONE(void);

/******************************************************************************
Function      :   STREAMSTATE_EnablePVR

Description   :   Enables and disables XPVR functionality and updated the state machine accordingly

Parameters    :   _in_ XBOOL enabled and _in_ XPVR_ENABLED_INFO enable_info

Returns       :   XSTATUS
******************************************************************************/
XSTATUS STREAMSTATE_EnablePVR(_in_ XBOOL enabled,_in_ XPVR_ENABLED_INFO *enable_info);

/******************************************************************************
Function      :   STREAMSTATE_IsTuningAllowedOnGivenService

Description   :   Returns TRUE if tuning is allowed on the service otherwise false

Parameters    :   _in_ LOCATOR *locator

Returns       :   BOOLEAN
******************************************************************************/
BOOLEAN STREAMSTATE_IsTuningAllowedOnGivenService(_in_ LOCATOR *locator);

/******************************************************************************
Function    :   STREAMSTATE_GetCurrentDecoderServiceLocator

Description :   Retrieves the service locator for the currently showing stream of primary context

Parameters  :   _out_ LOCATOR *current_service_locator

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    STREAMSTATE_GetCurrentDecoderServiceLocator(_out_ LOCATOR *current_service_locator);

/******************************************************************************
Function    :   STREAMSTATE_GetCurrentDecoderServiceLocatorEx

Description :   Retrieves the service locator for the currently showing stream

Parameters  :   _in_ CONTEXT_ID context_id, _out_ LOCATOR *current_service_locator

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    STREAMSTATE_GetCurrentDecoderServiceLocatorEx(_in_ CONTEXT_ID context_id, _out_ LOCATOR *current_service_locator);

/******************************************************************************
Function    :   STREAMSTATE_GetCurrentLiveLocator

Description :   Retrieves the locator of the current live service of primary context

Parameters  :   _out_ LOCATOR *current_service_locator

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    STREAMSTATE_GetCurrentLiveLocator(_out_ LOCATOR *current_live_locator);

/******************************************************************************
Function    :   STREAMSTATE_GetCurrentLiveLocatorEx

Description :   Retrieves the locator of the current live service

Parameters  :   _in_ CONTEXT_ID context_id, _out_ LOCATOR *current_service_locator

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    STREAMSTATE_GetCurrentLiveLocatorEx(_in_ CONTEXT_ID context_id, _out_ LOCATOR *current_live_locator);

/******************************************************************************
Function    :   STREAMSTATE_Init

Description :   Intialise the streamstate

Parameters  :
Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
STREAMSTATE_Init(void);

/****************************************************************************************/
/* Function: STREAMSTATE_RegisterForXDebug                                                  */
/*                                                                                      */
/* Description: Init function to register STREAMSTATE component with XDebug                         */
/*                                                                                      */
/* Returns: None                                                                            */
/*                                                                                      */
/*Parameters:                                                                           */
/*                                                                                      */
/*****************************************************************************************/
void
    STREAMSTATE_RegisterForXDebug(void);

/******************************************************************************
Function    :   STREAMSTATE_Handler

Description :   Handles the stream state change notification from XTV

Parameters  :   _out_ LOCATOR *current_service_locator

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS
    STREAMSTATE_Handler( _in_ ULONG  event, _in_ void *payload);


/******************************************************************************
Function    :   STREAMSTATE_GetTransitonType

Description :   Return the transtion type of the stream state

Parameters  :   _out_ LOCATOR *current_service_locator

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
TRANSITION_TYPE
    STREAMSTATE_GetTransitonType(void);


/******************************************************************************
Function    :   STREAMSTATE_GetPendingStreamType

Description :   Return the pending transition stream type

Parameters  :   _out_ LOCATOR *current_service_locator

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/

STREAM_TYPE
    STREAMSTATE_GetPendingStreamType(void);

/******************************************************************************
Function    :   STREAMSTATE_GetTransitonState

Description :   Return the transition stream state

Parameters  :   void

Returns     :   TRANSITION_STATE .
******************************************************************************/
TRANSITION_STATE
    STREAMSTATE_GetTransitonState(CONTEXT_ID context_id);

/******************************************************************************
Function    :   STREAMSTATE_HandleCardRemoval

Description :   On card removal since RB is stopped.Before stopping the RB the live locator needs
                to be stored.

Parameters  :   _in_ XCONNECTION rbXconn

Returns     :   void .
******************************************************************************/
void
    STREAMSTATE_HandleCardRemoval(_in_ XCONNECTION rbXconn);

/******************************************************************************
Function    :   STREAMSTATE_IsLiveInFastZapMode

Description :   Tells whehter LIVE is in fast zap mode

Parameters  :   void

Returns     :   BOOLEAN .
******************************************************************************/
BOOLEAN
    STREAMSTATE_IsLiveInFastZapMode(void);

/*******************************************************************************
 *  Function Name   : STREAMSTATE_IsPVRStateChangeCompleted
 *  Description     : Engine got acknowledgement of PVR state change completed
 *  Parameters      : void
 *  Returns         : TRUE if EnablePVR completed, FALSE otherwise
 ******************************************************************************/
BOOLEAN STREAMSTATE_IsPVRStateChangeCompleted(void);

/******************************************************************************
Function    :   STREAMSTATE_TriggerLastStreamStatus

Description :   Triggers the notification to EPG when EPG requests
Parameters  :   Void

Returns     :   STATUS_OK on success, Other STATUS value if an error occurred .
******************************************************************************/
STATUS STREAMSTATE_TriggerLastStreamStatus(void);

/******************************************************************************
Function    :   STREAMSTATE_Propagate

Description :   Handles the notifications when EPG comes back to focus and
                requests for the events missed when it was not in focus

Parameters  :   _in_ ULONG  event,
                _in_ void *payload

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS STREAMSTATE_Propagate(_in_ ULONG  event,_in_ void *payload);

/******************************************************************************
Function    :   STREAMSTATE_TriggerLastStreamSpeedChangeStatus

Description :   Triggers to notify EPG with the last notified stream type
                and new speed.

Parameters  :   void

Returns     :   STATUS
                    - always returns XSTATUS_OK.
******************************************************************************/
XSTATUS
    STREAMSTATE_TriggerLastStreamSpeedChangeStatus(void);

/******************************************************************************
Function    :   STREAMSTATE_Initialize

Description :   Initializes the state machine of the Streamstate and
                XTVReviewBuffer module.


Parameters  :   void

Returns     :   void

******************************************************************************/
void STREAMSTATE_Initialize(void);

/******************************************************************************
Function    :   ENGAPIStreamStateHandleHttpPlayback

Description :   Function to update Engine stream state and current decoder info
                on Start & Stop of HTTP Playback. XConnection and Service Ref
                details would be fetched from CORE and updated in Engine state.

                AV decoding would be started in this function, if it is stopped
                previously for handling Blocked channnels.

Parameters  :   xconn - Curerrent X-connection for HTTP Playback, fetched from CORE.
                service_ref - Service Reference for HTTP Playback, fetched from CORE.
                is_playback_starting - TRUE, of HTTP Playback is starting.
                                       FALSE, if playback stoppped.

Returns     :   STATUS
                    OK - If successfully handles start / stop of Http Playback.
                    ERROR, Otherwise.
                    ILLEGAL_FEATURE, If called for when FEATURE_IP_HTTP_TS_PLAYBACK
                    is not defined.
******************************************************************************/
STATUS ENGAPIStreamStateHandleHttpPlayback(_in_ ULONG xconn,
                _in_ SERVICE_REF *service_ref, _in_ BOOLEAN is_playback_starting);

#ifdef FEATURE_HYBRID_SERVICE_LIST
/******************************************************************************
Function    :   STREAMSTATE_IsFirstLiveTuneInitiated

Description :   Tells whether first live tune has been initiated
                by any of the frontend types or not.

Parameters  :   void

Returns     :   TRUE if first live tune has happened, FALSE otherwise.
******************************************************************************/
BOOLEAN STREAMSTATE_IsFirstLiveTuneInitiated(void);
#endif /*FEATURE_HYBRID_SERVICE_LIST*/

#if ((defined FEATURE_CABLE_VOD) || (defined FEATURE_IP_VOD))
/******************************************************************************
Function    :   STREAMSTATE_HandleServiceSuspended

Description :   Update the stream state as PAUSE in SS_AWAITING_SIGNAL_LOCK tuning
                status and notify to EPG in IP VOD.

Parameters  :   _in_ SERVICE_STATUS

Returns     :   Notified status
******************************************************************************/
BOOLEAN STREAMSTATE_HandleServiceSuspended(_in_ SERVICE_STATUS service_status);
#endif

/******************************************************************************
Function    :   STREAMSTATE_HandleServiceTuneRequest

Description :   This method calls the java method to notify tune request
                to application

Parameters  :   _in_ SERVICE_STATUS

Returns     :   Notified status
******************************************************************************/
XSTATUS STREAMSTATE_HandleServiceTuneRequest(_in_ TUNE_REQUEST_NOTIFICATION_REASON reason);

/****************************************************************************/
/* Function:     ENGAPIStreamStateGetCachedNWEventInfo                      */
/*                                                                          */
/* Description: To Get the cached event info of the remote playback content */
/*            Returns the cached info of the event in the specified locator */
/*                                                                          */
/* Returns: OK - if success                                                 */
/*                                                                          */
/* Parameters: _in_ LOCATOR *locator                                        */
/*             _out_ NW_EVENT_CACHE* event_info                             */
/****************************************************************************/
STATUS ENGAPIStreamStateGetCachedNWEventInfo(_in_ LOCATOR *locator,
                                         _out_ NW_EVENT_CACHE* event_info);

/******************************************************************************
Function    :   STREAMSTATE_ISTunedToIPService

Description :   Method to check currently tuned servie is OTT IP or not

Parameters  :   _in_ XCONNECTION xconnection

Returns     :   TRUE if currently tuned servie is OTT IP, FALSE otherwise.
******************************************************************************/
BOOLEAN STREAMSTATE_ISTunedToIPService(_in_ XCONNECTION xconnection);

/******************************************************************************
Function    :   STREAMSTATE_UpdateContextID

Description :   Updates the context ID in the streaming state structure

Parameters  :   _in_ CONTEXT_ID *context_id_list, list of context ID's
                        _in_ USHORT number_of_contexts, number of contexts initialised

Returns     :   OK on success, else ERROR
******************************************************************************/
STATUS STREAMSTATE_UpdateContextID(_in_ CONTEXT_ID *context_id_list,
                                                    _in_ USHORT number_of_contexts);

/******************************************************************************
Function    :   STREAMSTATE_GetDestinationLocator

Description :   Gets the destination/decoder locator based on context id

Parameters  :   _in_ CONTEXT_ID context_id, _out_ XLOCATOR *xlocator

Returns     :   OK on success, else ERROR
******************************************************************************/
STATUS STREAMSTATE_GetDestinationLocator(_in_ CONTEXT_ID context_id,_out_ XLOCATOR *xlocator);
/******************************************************************************
Function    :   STREAMSTATE_CheckAndStopLive

Description :   Stop Live if stream is active

Parameters  :   void

Returns     :   OK on success, else ERROR
******************************************************************************/
XSTATUS STREAMSTATE_CheckAndStopLive(void);

/******************************************************************************
Function    :   STREAMSTATE_GetXConnInfo

Description :   To get xconnection info for given xcnnection

Parameters  :   XCONNECTION xconn, STREAM_XCONN_INFO *xconn_info

Returns     :   OK on success, else ERROR
******************************************************************************/
XSTATUS STREAMSTATE_GetXConnInfo(XCONNECTION xconn, STREAM_XCONN_INFO *xconn_info);

#if (defined  FEATURE_MEDIA_GATEWAY_CLIENT) || (defined FEATURE_CONTENT_STREAMING) || (defined ENGINE_ENABLE_UNIFIED_PLAYER_SUPPORT)
/********************************************************************************
Function    :   STREAMSTATE_UplayerEventHandler

Description :   Handles the content streaming related events from the unified player

Parameters  :   event and payload

Returns     :   PLAYER_STATUS_OK on success, Other PLAYER_STATUS values if an
                error occurred.
********************************************************************************/
STATUS STREAMSTATE_UplayerEventHandler(_in_ ULONG  event, _in_ void *payload);

/******************************************************************************
Function    :   STREAMSTATE_PropogateUplayerEvent

Description :   Handles the stream state change notification from XTV

Parameters  :   event and payload

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred .
******************************************************************************/
XSTATUS STREAMSTATE_PropogateUplayerEvent(_in_ ULONG  event, _in_ void *payload);
#endif

#ifdef FEATURE_CONTENT_STREAMING
/********************************************************************************
Function    :   STREAMSTATE_CoreEventHandler

Description :   Handles the content streaming related events from CORE

Parameters  :   event and payload

Returns     :   PLAYER_STATUS_OK on success, Other PLAYER_STATUS values if an
                error occurred.
********************************************************************************/
STATUS STREAMSTATE_CoreEventHandler(_in_ ULONG  event, _in_ void *payload);

/*******************************************************************************
 *  Function    : STREAMSTATE_ControlContentStreaming
 *  Description : Call to this function will enable/disable content streaming
 *  Parameters  : NONE
 *  Returns     : OK on success, Other STATUS value if an error occurred.
 ******************************************************************************/
STATUS STREAMSTATE_ControlContentStreaming(void);

/******************************************************************************
* Function    :   STREAMSTATE_SetStreamStopCallback
*
* Description :   Set the callback with stream state to notify PMM whenever
*                 content streaming is stopped
*
* Returns     : void
******************************************************************************/
void STREAMSTATE_SetContentStreamStopCallback(_in_ ContentStreamingStatusCallback callback);

/******************************************************************************
* Function    :   STREAMSTATE_IsContentStreamingActive
*
* Description :   This function will tell whether any content streaming is
*                 is currently on going or not
*
* Returns     :   TRUE/FALSE
******************************************************************************/
BOOLEAN STREAMSTATE_IsContentStreamingActive(void);
void STREAMSTATE_DisableAllContentStreaming(_in_ ULONG stop_reason);

#endif /* FEATURE_CONTENT_STREAMING */

/******************************************************************************
Function    :   STREAMSTATE_GetContentDeliveryType

Description :   Get the Content Delivery Type for the Current Playing Content

Parameters  :   _in_ CONTEXT_ID context_id, _out_ ULONG *content_delivery_type

Returns     :   OK on success, else ERROR
******************************************************************************/
STATUS STREAMSTATE_GetContentDeliveryType(_in_ CONTEXT_ID context_id, _out_ ULONG *content_delivery_type);

#ifdef ENGINE_ENABLE_MEDIAPLAYER_SUPPORT
/******************************************************************************
Function    :   STREAMSTATE_GetDecoderSessionHandle

Description :   Get decoder session handle

Parameters  :   _in_ CONTEXT_ID context_id

Returns     :   Valid if tune requested by Mediaplayer or Invalid session handle
******************************************************************************/
XULONG STREAMSTATE_GetDecoderSessionHandle(_in_ CONTEXT_ID context_id);

/******************************************************************************
*  Function Name : MEDIAPLAYER_NotifyPlayerEvents
******************************************************************************/
/*!
*  \brief       To notify player events to MediaPlayer.
*               This would be called from plug-ins.
*
*  \param[in]   mp_notify_pl - Payload of Mediaplayer event notification.
*
*  \return      OK - if the event is consumed by Mediaplayer
*               STATUS_CONTINUE - If the event is not consumed
*
******************************************************************************/
STATUS STREAMSTATE_NotifyPlayerEvents(void *payload);

/******************************************************************************
Function    :   STREAMSTATE_NotifyLinearAdStatus

Description :   This method receives linear ad status notificaiton, notifies media player with relevant session handle

Parameters  :   _in_ xconn, _in_ ad start value

Returns     :
******************************************************************************/
void STREAMSTATE_NotifyLinearAdStatus(XCONNECTION xconn, BOOLEAN is_ad_starting);
#endif

/******************************************************************************
Function    :   STREAMSTATE_HandleRBfailure

Description :   Resets the stream state. This is to prevent co existence of TBR and RB
                since this is not supported in xtv.

Parameters  :   None

Returns     :   Void
******************************************************************************/
void STREAMSTATE_HandleRBfailure(void *payload);



/******************************************************************************
Function    :   STREAMSTATE_NotifyJavaPredictedStreamDeferredEvents

Description :   Post the stream events of Primary/PIP context which was an FCZ context previously.

Parameters  :   context_ID - Context Id
                       stream_event - stream events specific to context_id
Returns     :   Void
******************************************************************************/
void STREAMSTATE_NotifyJavaPredictedStreamDeferredEvents(_in_ CONTEXT_ID context_ID ,_in_  STREAM_EVENT stream_event);


/******************************************************************************
Function    :   STREAMSTATE_SwapProperty

Description :   Post the stream events of Primary/PIP context which was an FCZ context previously.

Parameters  :   context_ID - context_id1
                       context_ID    context_id2
                       STREAMSTATE_PROPERTY  parameter that needs to be swaped
Returns     :   Void
******************************************************************************/
XSTATUS STREAMSTATE_SwapProperty(_in_ CONTEXT_ID context_id1, _in_  CONTEXT_ID context_id2 , STREAMSTATE_PROPERTY  property );

/******************************************************************************
Function    :   STREAMSTATE_GetLiveType

Description :   Get Live Type from DB.

Parameters  :   context_ID - context_id
                       live_type    pointer to XPVR_LIVE_TYPE
Returns     :   Void
******************************************************************************/
void STREAMSTATE_GetLiveType( _in_ CONTEXT_ID context_id, _out_ XPVR_LIVE_TYPE *live_type);

/*******************************************************************************
 *
 *  Function Name : ENGAPIStreamStateGetAppContextsList
 *  Description   : Gets the list of all contexts exposed to Application.
 *                        This function will hide contexts used for Content Prediction.
 *  Parameters    : _out_ USHORT *used_no_contexts, number of contexts initialised
 *  Changes       :
 *  Returns       : OK if successful, ERROR otherwise
 *
 ******************************************************************************/
STATUS ENGAPIStreamStateGetAppContextsList(_out_ CONTEXT_ID *context_id_list,
                    _out_ USHORT *used_no_contexts);
void STREAMSTATE_StartRB(CONTEXT_ID context_id);
void STREAMSTATE_StopRB(CONTEXT_ID context_id);
XSTATUS ENGAPIStreamstateCompareLiveLocWithRBLoc(CONTEXT_ID context_id);

#ifdef FEATURE_MEDIA_GATEWAY_CLIENT
void STREAMSTATE_IPCMetadataHandler(void *payload);
#endif

/******************************************************************************
Function    :   ENGAPIStreamOffsetReachedHandler

Description :   Registers the application for notification of stream offset
                reached

Parameters  :   _in_ notification function pointer

Returns     :   NONE.
******************************************************************************/
void
    ENGAPIStreamOffsetReachedHandler(_in_ StreamOffsetReachedHandler handler);

XSTATUS ENGAPIStreamStateCheckTunerConflicts(_in_ EPGE_CONFLICT_PARAM * conflict_param);

/******************************************************************************
Function    :   STREAMSTATE_GetStreamType

Description :   Get the stream type from xconnection or
                streamstate pointer if FEATURE_MEDIA_GATEWAY_CLIENT is enabled

Parameters  :   _in_ xconnection
                _out_ stream_type

Returns     :   XSTATUS_OK if successful.
                XSTATUS_ERROR if invalid param or stream state not active
******************************************************************************/
XSTATUS STREAMSTATE_GetStreamType(_in_ XCONNECTION xconnection, _out_ STREAM_TYPE *stream_type);

#ifdef FEATURE_USB_CAM
/******************************************************************************
Function    :   #ifdef ENGAPIIsCAMserviceTuned

Description :   Check whether currently tuned service is thirdparty CAM or not

Parameters  :   _in_ context id
                _out_ None

Returns     :   TRUE/FALSE
******************************************************************************/
BOOLEAN ENGAPIIsCAMserviceTuned(_in_ CONTEXT_ID context_id);
#endif /*FEATURE_USB_CAM*/

#ifdef LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD
/******************************************************************************
Function    :   STREAMSTATE_HandleTune

Description :   Tunes to the supplied service reference

Parameters  :   _in_ srv_ref

Returns     :   XSTATUS_OK on success, Other XSTATUS value if an error occurred.

******************************************************************************/
XSTATUS STREAMSTATE_HandleTune(SERVICE_REF *srv_ref);
#endif /* LOADER525_FIX_HOME_TP_TUNE_ON_FORCED_DOWNLOAD */

#endif /* STREAMSTATE_INCLUDED */
