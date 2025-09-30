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
        STREAM_STATE_STOPPED		 	= 0x001,
        STREAM_STATE_START_FAILED    	= 0x002,
        STREAM_STATE_STARTING 	        = 0x003,
        STREAM_STATE_CREATED 	        = 0x004,
        STREAM_STATE_STOPPING	  	    = 0x005,
        STREAM_STATE_STOP_FAILED    	= 0x006,
        STREAM_STATE_PAUSED    	        = 0x007,
        STREAM_STATE_NONE    	= 0x00F
    } STREAM_STATE;

/* playback position */
typedef enum
    _PLAYBACK_POSITION
    {
        STREAM_PLAYBACK_BOF          = 0x000,
        STREAM_PLAYBACK_EOF          = 0x001,
        STREAM_PLAYBACK_CURR         = 0x002,
        STREAM_PLAYBACK_REACHED_NEW_EVENT  = 0x003,
        STREAM_PLAYBACK_SERVER_BUFFER_DEPTH_EXPIRED = 0x4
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
        TRANSITION_PENDING_MASK_LAST_VALUE
    } TRANSITION_PENDING_MASK;

/* Error reason codes that will come in case of Playback. This is used to
identify the reason for playabck stop in case of MRDVR */
typedef enum
    _ERROR_REASON_CODE
    {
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
        EVENT_TYPE_SWITCH_BACK = 0x0200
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
    PB_CONFIG_PHYSICAL_ASSET_ID_MASK = 0x100
}PB_CONFIG_MASK;

#ifdef FEATURE_DRM_ABR_VOD
typedef struct _EXTRA_PB_INFO
{
    HFECM_TYPE fecm;
    PHYSICAL_CONTENT_ID asset_id;
    XULONG offer_id;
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
    XLED_MODE            led_mode;
    LOCATOR              pb_locator;
    XBOOL                valid_session;
} PLAY_CONFIG_PARAM;

typedef struct EPG_TUNE_PARAMS
{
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

/* Configuration parameter for service tune block */
typedef struct _SERVICE_TUNE_BLOCK_PARAMS{
    USHORT  region_block_index;
    USHORT  personal_bit_value;
    SERVICE_CACHE_TYPE_MASK service_cache_type_mask;
    SERVICE_TYPE_MASK   service_type_mask;
}SERVICE_TUNE_BLOCK_PARAMS;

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
} NW_EVENT_CACHE;

typedef struct _EPGE_XNOTIFY_PAYLOAD
{
    CONTEXT_ID context_id;
    XNOTIFY_PAYLOAD xnotify_payload;
} EPGE_XNOTIFY_PAYLOAD;

typedef struct _EPGE_TUNE_PARAM
{
    LOCATOR     locator;
    XULONG      conflict_handle;
    XULONG      session_handle;
    TUNE_STATE  tune_state;
    CONTEXT_ID  context_id;
    BOOLEAN     force_tune;
    BOOLEAN     is_conversion_required;
} EPGE_TUNE_PARAM;

typedef void (*StreamPosHandler)( _in_ PLAYBACK_POSITION newPostionOffset,_in_ XLONG newPosition) ;
typedef void (*StreamSpeedHandler)( _in_ STREAM_TYPE streamType,_in_ XLONG newSpeed) ;
typedef void (*StreamTuneStateHandler)(_in_ TUNE_STATE tune_state) ;
typedef void (*StreamStateHandler)( _in_ STREAM_TYPE streamType,_in_ STREAM_STATE newState, _in_ ULONG reason_code) ;
typedef void (*StreamUpdateHandler)( _in_ STREAM_TYPE streamType,_in_ ULONG reason_code) ;
#ifdef FEATURE_CONTENT_STREAMING
typedef void (*ContentStreamingStatusCallback)(void);
#endif /* FEATURE_CONTENT_STREAMING */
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
XSTATUS
    ENGAPIStreamStateCatchLive(_in_ CONTEXT_ID context_id, _out_ XULONG * conflict_handle);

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
 *  Function Name	:  ENGAPIStreamStateGetTuneStatus
 *  Description		: get current tuned stream status.
 *  Parameters		: _in_ CONTEXT_ID context_id
                      _out_ TUNE_STATE*
 *  Changes			:
 *  Returns 		: OK if successful , ERROR otherwise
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
 *  Function Name	: ENGAPIStreamStateGetCurrentDecoderStreamState
 *  Description		: gets the current decoding stream state
 *  Parameters		: _in_ CONTEXT_ID context_id
                                    _out_ STREAM_STATE*
 *  Changes			:
 *  Returns 		: XSTATUS_OK if successful , XSTATUS_ERROR otherwise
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
    ENGAPIStreamStateGetLastStreamStateStatus(_in_ CONTEXT_ID context_id,
                _out_ STREAM_TYPE *stream_type, _out_ STREAM_STATE *stream_state);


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
/* Function: STREAMSTATE_RegisterForXDebug													*/
/*																						*/
/* Description: Init function to register STREAMSTATE component with XDebug 						*/
/*			   																			*/
/* Returns: None																			*/
/*																						*/
/*Parameters: 																			*/
/*			 																			*/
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

#ifdef FEATURE_CONTENT_STREAMING
/********************************************************************************
Function    :   STREAMSTATE_CoreEventHandler

Description :   Handles the content streaming related events from CORE

Parameters  :   event and payload

Returns     :   PLAYER_STATUS_OK on success, Other PLAYER_STATUS values if an
                error occurred.
********************************************************************************/
STATUS STREAMSTATE_CoreEventHandler(_in_ ULONG  event, _in_ void *payload);

/********************************************************************************
Function    :   STREAMSTATE_UplayerEventHandler

Description :   Handles the content streaming related events from the unified player

Parameters  :   event and payload

Returns     :   PLAYER_STATUS_OK on success, Other PLAYER_STATUS values if an
                error occurred.
********************************************************************************/
STATUS STREAMSTATE_UplayerEventHandler(_in_ ULONG  event, _in_ void *payload);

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

/******************************************************************************
* Function    :   STREAMSTATE_DisableAllContentStreaming
*
* Description :   This function will stop all the active content streaming
*                  sessions
*
* Returns     :   NONE
******************************************************************************/
void STREAMSTATE_DisableAllContentStreaming(void);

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
#endif

#endif /* STREAMSTATE_INCLUDED */

