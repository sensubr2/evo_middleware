/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L

  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its Review buffers must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name       :           Review buffer streaming XTV plug-in
  Originated by     :           On  : 15/06/2013
  $Version          :
  $$From            :
  $$By              :
  ==============================================================================
  \Implementation Details:
        This module is responsible for management of the PSC actions done for streaming
        the review buffer Review buffer to remove companion device.
        The number of sessions supported by RB streaming
        must be equal to the number of companion devices supported
        by the STB

\******************************************************************************/



#err read_this
/******************************************************************************\
LIVE_TO_IPC_FROM_RB_POC:

This plugin is modified as a part of POC to do live streaming to IPC from RB.

Changes done for live streaming to IPC from RB are as follows:

1.  Changes in HNSM to route to rb_streaming plugin when IPC live streaming request comes
2.  Rb_streaming plugin changes to handle avt transport states and to start play_to_vertical xconnection
3.  Mediastreamer changes for not sending EOF to the client
4.  Reading the license from disk and send it to IPC (With the license provided by DRM, streaming is not working)
5.  Proper cleanup of play_to_vertical xconnection so that more than 2 streamings work
6.  For all notifications in PvrHandlePanelMsg(), for PANEL_XCON_TYPE_PLAYHTTP, check RBStreaming_IsInUse() and post
    events related to rb_streaming (like E_PSC_EVENT_XCON_RBSTREAMING_CREATED) since, in this POC we are using RBStreaming
    plugin implementations only.
    Similar changes are to be done in PVR_GetEncryptionType() and PVR_GetDRM_LicenseInfo()

Following are the outcomes of the spike story to do live streaming to IPC from RB:

1.  When live streaming request comes to GW from IPC, RB is started first and IPC_streaming xconn is started after 500ms.
    In this case, EOF was hit frequently for streaming xconn resulting in jerky audio and video.
    To overcome this, 2 different approaches were taken.

    i.  The frequency of writing the data to disk is increased.
        For record operation, 1 quantum of data corresponds to 192512 bytes(188KB)
        (LCM of 188 bytes - TS packet size, 4K - disk sector size and 16 bytes  - DRM alignment for encryption/decryption).
        Current GW write logic is to check for each 250ms,  1 quantum data is available and if available, write to disk.

        For high bitrate services, reducing the timer to 100ms  resulted in less jerky video (almost no jerks).
        But this will affect the disk performance.

        This change improves the performance for only high bitrate services.
        If the service is of low bit rate, it will take more time to get 1 quantum of data.

        For example, consider a service with 2Mbps bitrate (i.e., 256KBps).
        It takes almost 0.75s to acquire 1 quantum of data(188KB) to write to disk.
        So even if we increase the disk-write frequency, performance won't increase for low bitrate services.

    ii. Client buffer size is increased.
        Client buffer corresponds to the minimum amount of data required for GW to stream to IPC.
        The client buffer value is sent by IPC to GW in the headers. GW will start streaming only if it has data of specified client buffer size.
        Initially client buffer size was 1MB. Increasing it to 8MB resulted in smooth video, but channel change performance will be affected.
        Moreover, this change will also hold good for high bitrate services. The performance will be much worse for low bitrate services.

    For streaming to network, 1 quantum of data (minimum amount of data to stream) corresponds to 752 bytes (LCM of 188 bytes - TS packet size and 16 bytes  - DRM alignment for encryption/decryption).
    So if streaming is done directly from tuner, only 752 bytes of data is required to enable streaming.

2.  If the delay between RB_Start() and creating the IPC_streaming xconn is increased, the jerkiness of the AV is reduced.
    But this will also affect the channel change performance. This was verified by increasing the delay to 1.5s and 3.5s.

3.  Average time taken for channel change in GW is 2 seconds.
    Average time taken for channel change in IPC when streaming from tuner is 2 seconds.
    Average time taken for channel change in IPC when streaming from RB is 2.6 seconds.

Search for LIVE_TO_IPC_FROM_RB_POC for HNSM changes
\******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/
/* system include files */
#include "pvr_common.h"
/* project include files */
#include "fsm.h"
#include "xinfo.h"
#include "xsetup.h"
#include "ctlg.h"
#include "event.h"
#include "pvr.h"
#include "tv_core.h"
#include "record.h"
#include "rb_streaming.h"
#include "pvp_cstreaming.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"
#include "uplayer.h"
#include "uplugin.h"
#include "apicontext.h"
#include "xca.h"
#include "live.h"
#include "rb.h"
#include "psc_rcm.h"
#include "rb_retainer.h"

#include "pvp_playhttp.h"
#include "hnsm_api.h"

#ifdef XTVSER_FEATURE_XADS
#include "dsm_api.h"
#endif
#include "alarm.h"
#include "apisienq.h"
#include "content_util.h"
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
#include "meta_sublicense_index.h"
#endif
/******************************************************************************\
  \Macros
\******************************************************************************/
#define UPPER_16(no)    ((no>>16)&0x0000ffff)
#define LOWER_16(no)    (no&0x0000ffff)

#define RBS_LOCK()  {\
                if (stat == X_OK) \
                {\
                    lock_stat = RBSteamingLock ();\
                    stat = lock_stat;\
                }\
                }

#define RBS_UNLOCK() {\
                if (lock_stat == X_OK)\
                {\
                    lock_stat = RBSteamingUnlock ();\
                    if (stat == X_OK) \
                    {\
                        stat = lock_stat;\
                    }\
                }\
            }

/* Parts of a message sent to the transfer Module */
#define RBSTREAMING_MSG_TYPE XTYPE              /* The TYPE of message being sent to the Review buffer streaming session */
#define RBSTREAMING_INSTANCE_HANDLE info.l[1]   /* The ID of the Transfer session to Review buffer streaming the message */
#define RBSTREAMING_MSG_FSM_INPUT info.s[1]     /* The input to be sent to the the Review buffer streaming session's FSM */

/*Note : Since cerbrus does changes fastly  , so Box gets stuck during channel change .
         Latter issue will investigated and below condition will be removed for all type of App*/
#ifdef CERBERUS_ON
#define TIME_GAP_TO_START_STREAMING_IN_MS   (3500)
#else
#define TIME_GAP_TO_START_STREAMING_IN_MS   (500)  /*Changed to optimized the performance*/
#endif

#define TIME_GAP_TO_RETRY_STREAMING_IN_MS   (1000) /*Wait for 1 sec and then try for streaming again*/

#define MAX_STREAMING_RETRIES               (1)    /* Number of times we can retry streaming if RB_Start has failed with RB_ERR_CANT_SHARE */

/******************************************************************************\
  \Definitions
\******************************************************************************/

/* Possible state machine inputs */
typedef enum E_RBSTREAMING_INP_ {
    E_RBSTREAMING_INP_START,
    E_RBSTREAMING_INP_RCM_ACQUIRE_RESOURCES,
    E_RBSTREAMING_INP_RCM_RESOURCES_ACQUIRED,
    E_RBSTREAMING_INP_WAIT_FOR_RETRY,
    E_RBSTREAMING_INP_WAIT_FOR_FREE_SLOT,
    E_RBSTREAMING_INP_RB_SLOT_FREED,
    E_RBSTREAMING_INP_WAIT_FOR_RCM_RETRY,
    E_RBSTREAMING_INP_RETRY_RESOURCE_ALLOCATION,
    E_RBSTREAMING_INP_RB_STARTED,
    E_RBSTREAMING_INP_TIMERCB,
    E_RBSTREAMING_INP_RB_START_FAILED,
    E_RBSTREAMING_INP_PLAY_CONFIGURED,
    E_RBSTREAMING_INP_RUNNING,
    E_RBSTREAMING_INP_STOP_PLAY,
    E_RBSTREAMING_INP_PLAY_STOPPED,
    E_RBSTREAMING_INP_PLAY_RELEASED,
    E_RBSTREAMING_INP_RB_STOPPED,
    E_RBSTREAMING_INP_RB_CLEANEDUP,
    E_RBSTREAMING_INP_NONE,
    E_RBSTREAMING_INP_FATAL,
    E_RBSTREAMING_INP_SIGNALLOSS,
    E_RBSTREAMING_INP_RECORD_WARNING
} E_RBSTREAMING_INPUT;

/* Review buffer RB streaming FSM states */
typedef enum E_RBSTREAMING_INT_ST_ {

    E_RBSTREAMING_INT_ST_NONE,
    E_RBSTREAMING_INT_ST_STARTING,
    E_RBSTREAMING_INT_ST_ALLOCATING_RESOURCES,
    E_RBSTREAMING_INT_ST_WAIT_FOR_RCM_RETRY,
    E_RBSTREAMING_INT_ST_WAIT_FOR_FREE_SLOT,
    E_RBSTREAMING_INT_ST_STARTING_RB,
    E_RBSTREAMING_INT_ST_CONFIGURING_TIMER,
    E_RBSTREAMING_INT_ST_CONFIGURING_RETRY_TIMER,
    E_RBSTREAMING_INT_ST_CONFIGURING,
    E_RBSTREAMING_INT_ST_STARTING_RUN,
    E_RBSTREAMING_INT_ST_RUNNING,
    E_RBSTREAMING_INT_ST_STOPPING,
    E_RBSTREAMING_INT_ST_RELEASING,
    E_RBSTREAMING_INT_ST_STOPPING_RB,
    E_RBSTREAMING_INT_ST_CLEANING_UP_RB,
    E_RBSTREAMING_INT_ST_FATAL,
    E_RBSTREAMING_INT_ST_WARNING
} E_RBSTREAMING_INT_STATES;

/* RB streaming structure */
typedef struct RBSTREAMING_SESSION_ {
    XBOOL               IsInUse;                /* Whether the module is active or not */
    XLOCATOR            RBRecSrc;
    XLOCATOR_EVENT      event_locator;
    XLOCATOR            ContentStreamingSrc;                    /* Source locator of the event */
    XLOCATOR            Dest;                   /* Destination where RB to be streamed*/
    CONTEXT_ID          context_id;             /* To which companion device the Review buffer should be streamed to */
    XCONNECTION         xcon;                   /* XCONNECTION ID of Review buffer streaming chain */
    PSC_RCM_JOB_HANDLE  job_handle;             /* RCM job handle */
    XHANDLE             fsm;                    /* Handle to Review buffer streaming state machine */
    XULONG              hnsmsSessionHdl;        /* Handle of the  HNSM session */
    PLAYER_STOP_MODE    stop_mode;              /* After playback is ended how the presentation should be */
    XCONNID             con_id;                 /* RCM connection ID for Review buffer streaming job */
    LONG                unique_id;              /* Unique ID passed */
    LONG                stop_error;
    PLAYER_ERROR_REASON player_reason;
    RB_HANDLE           rb_handle;
    ALARM_REL           timer;
    PLAYER_RB_RETAINER_CONFIG_PARAM rb_retainer_config_param;	/* to configure RB retainer for follow me or audio/subtitle/resolution change */

    XDURATION           PlayStartOffset;
    MW_EVENT_REF        event_ref;
    XPROGRAM_ID         prog_id;
    XBOOL               playback_started;
    XCHAR               file_name[XFILE_NAME_MAX_LEN];
    XCHAR               full_file_name [XFILE_FULL_PATH_NAME_MAX_LEN];                  /* Full path of the file to be streamed to CD */
    XBOOL               is_partial_streaming;
    XDURATION           start_offset_in_ms;
    XDURATION           end_offset_in_ms;
    XDURATION           initial_play_position; /* Initial playback position from where the playback should start */
    XPROGRAM_ID         partial_streaming_prog_id;
    USHORT              retry_count;
    XBOOL               is_baseoffset_info_sent;
    XBOOL               is_growing;/* Used to denote whether the requested streaming content is growing one or non-growing one.
                                    In case of live streaming, growing_status will be 1
                                    In case of recorded content streaming, growing status will be 0
                                    In case of recording content streaming, initially growing status will be 1 and will be
                                        changed to 0 once the recording is completed (i.e., when end boundary is set)*/
} RBSTREAMING_SESSION;

typedef enum E_RBSTREAMING_MSG_TYPE_ {
    E_RBSTREAMING_MSG_TYPE_FSM = E_PSC_NOTIFY_INTERNAL_RBSTREAMING_MODULE_RANGE_START   /* message containing FSM input */
} E_RBSTREAMING_MSG_TYPE;


/******************************************************************************\
  \Function prototypes
\******************************************************************************/


/* File name */
XDEBUG_DEFINE_FILE("Rbstreaming", PVR)

/*----------------------------------------------------*/
/*  Unified player plug-in functions */
/*----------------------------------------------------*/
PRVFUNC STATUS RBstreamingStart     (_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ PLAYER_SESSION_HANDLE* pHandle);
PRVFUNC STATUS RBstreamingStop  (_in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error);
PRVFUNC BOOLEAN RBIsSrcSupported (_in_ PLUGIN_SESSION_START_PARAM* st_param);

PRVFUNC STATUS RBstreamingStartNew (_in_ RBSTREAMING_SESSION *this );
PRVFUNC STATUS RBstreamingAllocateNew (_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ RBSTREAMING_SESSION **ppNew_RBstreaming_session, _out_ XBOOL *pIs_new );
PRVFUNC STATUS RBstreamingConvertXstatusToPstatus(XSTATUS Xstat);
PRVFUNC XSTATUS RBStreamingNotifyXTV(   _in_ RBSTREAMING_SESSION *this, _in_ E_PSC_EVENT psc_event );

PRVFUNC XSTATUS RBstreamingInitializeEntry( _in_ RBSTREAMING_SESSION *this, PLUGIN_SESSION_START_PARAM *pStartParam);
PRVFUNC XSTATUS RBSteamingLock(void);
PRVFUNC XSTATUS RBSteamingUnlock(void);
PRVFUNC XSTATUS RBHandleHandleRBRetainInstanceFreed (
                _in_ E_PSC_EVENT event,
                _in_ PSC_EVENT_DATA *pEventData);

PRVFUNC XSTATUS RBHandleRBEvent (_in_ E_PSC_EVENT event,  _in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS RBstreamingFSMInput(    _in_ RBSTREAMING_SESSION * this,
                                    _in_ E_RBSTREAMING_INPUT fsm_input,
                                    _in_ XBOOL is_async);
PRVFUNC void RBstreamingReleasing  (RBSTREAMING_SESSION *this);
PRVFUNC XSTATUS RBstreamingHandleXconnChanged(_in_ E_PSC_EVENT event,
                                       _in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS RBstreamingHandleDrmLicenseChanged  ( _in_ E_PSC_EVENT event,
                                                  _in_ PSC_EVENT_DATA *pEventData );
PRVFUNC XSTATUS RBHandleRecordEndedEvent (_in_ E_PSC_EVENT event,
			   _in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS RBStreamingNotifyBaseOffset(RB_HANDLE rb_handle);
PRVFUNC XSTATUS RBStreamingNotifySplitOccurred(RB_HANDLE rb_handle);
PRVFUNC STATUS RBstreamingSetConfig( PLAYER_SESSION_HANDLE pHandle, PLAYER_CONFIG_PARAM *config_param );


void RBstreamingCreateRCMJob (RBSTREAMING_SESSION *);
void RBstreamingAllocateResources (RBSTREAMING_SESSION *);
void RBstreamingStartingRB (RBSTREAMING_SESSION*);
void RBstreamingConfiguringTimer (RBSTREAMING_SESSION*);
void RBstreamingWaitForRCMRetry (RBSTREAMING_SESSION *this);
void RBstreamingConfiguringRetryTimer (RBSTREAMING_SESSION*);
void RBstreamingHandleWaitForFreeSlot (RBSTREAMING_SESSION*);
void RBstreamingConfiguring (RBSTREAMING_SESSION*);
void RBstreamingRunXcon (RBSTREAMING_SESSION*);
void RBstreamingHandleRunning (RBSTREAMING_SESSION*);
void RBstreamingHandleRbStartedOnRun (RBSTREAMING_SESSION*);
void RBstreamingHandleWarningOnRun (RBSTREAMING_SESSION*);
void RBstreamingStopRBOnWarning (RBSTREAMING_SESSION *this);
void RBstreamingStoppingPlay (RBSTREAMING_SESSION*);
void RBstreamingHandleFatalError (RBSTREAMING_SESSION*);
void RBstreamingHandleRecordWarning (RBSTREAMING_SESSION*);
void RBstreamingHandleRBStartWarning (RBSTREAMING_SESSION *);
void RBstreamingReleasingOnStopPlay(RBSTREAMING_SESSION *this);
void RBstreamingReleasing (RBSTREAMING_SESSION*);
void RBstreamingStopRB (RBSTREAMING_SESSION*);
void RBstreamingCleanup (RBSTREAMING_SESSION*);
void RBstreamingNone(RBSTREAMING_SESSION*);

extern PUBFUNC PLAYER_ERROR_REASON Pvr_convertUplayerErrorResult(XRECORD_REASON reason);
/******************************************************************************\
  \Static variables
\******************************************************************************/



/* RB streaming state machine */
static FSM_ENTRY RBstreamingEntries[] = {

    E(  E_RBSTREAMING_INT_ST_NONE,
        E_RBSTREAMING_INP_START,
        E_RBSTREAMING_INT_ST_STARTING,
        (FSM_ACTION) RBstreamingCreateRCMJob ),

    E(  E_RBSTREAMING_INT_ST_STARTING,
        E_RBSTREAMING_INP_RCM_ACQUIRE_RESOURCES,
        E_RBSTREAMING_INT_ST_ALLOCATING_RESOURCES,
        (FSM_ACTION) RBstreamingAllocateResources ),

    E(  E_RBSTREAMING_INT_ST_STARTING,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_NONE,
        (FSM_ACTION) RBstreamingNone ),

    E(  E_RBSTREAMING_INT_ST_ALLOCATING_RESOURCES,
        E_RBSTREAMING_INP_RCM_RESOURCES_ACQUIRED,
        E_RBSTREAMING_INT_ST_STARTING_RB,
        (FSM_ACTION) RBstreamingStartingRB ),

    E(  E_RBSTREAMING_INT_ST_STARTING_RB,
        E_RBSTREAMING_INP_NONE,
        E_RBSTREAMING_INT_ST_NONE,
        (FSM_ACTION) RBstreamingNone ),

    E(  E_RBSTREAMING_INT_ST_ALLOCATING_RESOURCES,
        E_RBSTREAMING_INP_WAIT_FOR_RCM_RETRY,
        E_RBSTREAMING_INT_ST_WAIT_FOR_RCM_RETRY,
        (FSM_ACTION) RBstreamingWaitForRCMRetry ),

    E(  E_RBSTREAMING_INT_ST_ALLOCATING_RESOURCES,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_NONE,
        (FSM_ACTION) RBstreamingNone ),

    E(  E_RBSTREAMING_INT_ST_WAIT_FOR_RCM_RETRY,
        E_RBSTREAMING_INP_RETRY_RESOURCE_ALLOCATION,
        E_RBSTREAMING_INT_ST_ALLOCATING_RESOURCES,
        (FSM_ACTION) RBstreamingAllocateResources ),

    E(  E_RBSTREAMING_INT_ST_WAIT_FOR_RCM_RETRY,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_NONE,
        (FSM_ACTION) RBstreamingNone ),

    E(  E_RBSTREAMING_INT_ST_STARTING_RB,
        E_RBSTREAMING_INP_RB_STARTED,
        E_RBSTREAMING_INT_ST_CONFIGURING_TIMER,
        (FSM_ACTION) RBstreamingConfiguringTimer ),

    E(  E_RBSTREAMING_INT_ST_STARTING_RB,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_STOPPING_RB,
        (FSM_ACTION) RBstreamingStopRBOnWarning ),

    E(  E_RBSTREAMING_INT_ST_STARTING_RB,
        E_RBSTREAMING_INP_WAIT_FOR_RETRY,
        E_RBSTREAMING_INT_ST_CONFIGURING_RETRY_TIMER,
        (FSM_ACTION) RBstreamingConfiguringRetryTimer ),

    E(  E_RBSTREAMING_INT_ST_STARTING_RB,
        E_RBSTREAMING_INP_WAIT_FOR_FREE_SLOT,
        E_RBSTREAMING_INT_ST_WAIT_FOR_FREE_SLOT,
        (FSM_ACTION) RBstreamingHandleWaitForFreeSlot ),

    E(  E_RBSTREAMING_INT_ST_WAIT_FOR_FREE_SLOT,
        E_RBSTREAMING_INP_RB_SLOT_FREED,
        E_RBSTREAMING_INT_ST_STARTING_RB,
        (FSM_ACTION) RBstreamingStartingRB ),

    E(  E_RBSTREAMING_INT_ST_STARTING_RB,
        E_RBSTREAMING_INP_RB_SLOT_FREED,
        E_RBSTREAMING_INT_ST_STARTING_RB,
        (FSM_ACTION) RBstreamingStartingRB ),

    E(  E_RBSTREAMING_INT_ST_CONFIGURING_RETRY_TIMER,
        E_RBSTREAMING_INP_TIMERCB,
        E_RBSTREAMING_INT_ST_STARTING_RB,
        (FSM_ACTION) RBstreamingStartingRB ),

    E(  E_RBSTREAMING_INT_ST_CONFIGURING_RETRY_TIMER,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_NONE,
        (FSM_ACTION) RBstreamingNone ),

    E(  E_RBSTREAMING_INT_ST_STARTING_RB,
        E_RBSTREAMING_INP_FATAL,
        E_RBSTREAMING_INT_ST_WARNING,
        (FSM_ACTION) RBstreamingHandleRBStartWarning ),

    E(  E_RBSTREAMING_INT_ST_STARTING_RB,
        E_RBSTREAMING_INP_SIGNALLOSS,
        E_RBSTREAMING_INT_ST_WARNING,
        (FSM_ACTION) RBstreamingHandleRBStartWarning ),

    E(  E_RBSTREAMING_INT_ST_CONFIGURING_TIMER,
        E_RBSTREAMING_INP_TIMERCB,
        E_RBSTREAMING_INT_ST_CONFIGURING,
        (FSM_ACTION) RBstreamingConfiguring ),

    E(  E_RBSTREAMING_INT_ST_CONFIGURING_TIMER,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_STOPPING_RB,
        (FSM_ACTION) RBstreamingStopRBOnWarning ),

    E(  E_RBSTREAMING_INT_ST_CONFIGURING_TIMER,
        E_RBSTREAMING_INP_FATAL,
        E_RBSTREAMING_INT_ST_STOPPING_RB,
        (FSM_ACTION) RBstreamingHandleFatalError ),

    E(  E_RBSTREAMING_INT_ST_CONFIGURING,
        E_RBSTREAMING_INP_PLAY_CONFIGURED,
        E_RBSTREAMING_INT_ST_STARTING_RUN,
        (FSM_ACTION) RBstreamingRunXcon ),

    E(  E_RBSTREAMING_INT_ST_CONFIGURING,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_RELEASING,
        (FSM_ACTION) RBstreamingReleasingOnStopPlay ),

    E(  E_RBSTREAMING_INT_ST_STARTING_RUN,
        E_RBSTREAMING_INP_RUNNING,
        E_RBSTREAMING_INT_ST_RUNNING,
        (FSM_ACTION) RBstreamingHandleRunning ),

    E(  E_RBSTREAMING_INT_ST_STARTING_RUN,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_RELEASING,
        (FSM_ACTION) RBstreamingReleasingOnStopPlay ),

    E(  E_RBSTREAMING_INT_ST_RUNNING,
        E_RBSTREAMING_INP_SIGNALLOSS,
        E_RBSTREAMING_INT_ST_RUNNING,
        (FSM_ACTION) RBstreamingHandleWarningOnRun ),

    E(  E_RBSTREAMING_INT_ST_RUNNING,
        E_RBSTREAMING_INP_RB_STARTED,
        E_RBSTREAMING_INT_ST_RUNNING,
        (FSM_ACTION) RBstreamingHandleRbStartedOnRun ),

    E(  E_RBSTREAMING_INT_ST_RUNNING,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_STOPPING,
        (FSM_ACTION) RBstreamingStoppingPlay ),

    E(  E_RBSTREAMING_INT_ST_STOPPING,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_STOPPING,
        (FSM_ACTION) NULL ),

    E(  E_RBSTREAMING_INT_ST_STOPPING,
        E_RBSTREAMING_INP_RECORD_WARNING,
        E_RBSTREAMING_INT_ST_STOPPING,
        (FSM_ACTION) NULL ),

    /*fatal input in stopping state; no aciton need to be taken, stop process should complete*/
    E(  E_RBSTREAMING_INT_ST_STOPPING,
        E_RBSTREAMING_INP_FATAL,
        E_RBSTREAMING_INT_ST_STOPPING,
        (FSM_ACTION) NULL ),

    /*fatal input in releasing state; no aciton need to be taken, release process should complete*/
    E(  E_RBSTREAMING_INT_ST_RELEASING,
        E_RBSTREAMING_INP_FATAL,
        E_RBSTREAMING_INT_ST_RELEASING,
        (FSM_ACTION) NULL ),

    E(  E_RBSTREAMING_INT_ST_STOPPING_RB,
        E_RBSTREAMING_INP_FATAL,
        E_RBSTREAMING_INT_ST_STOPPING_RB,
        (FSM_ACTION) NULL ),

    E(  E_RBSTREAMING_INT_ST_CLEANING_UP_RB,
        E_RBSTREAMING_INP_FATAL,
        E_RBSTREAMING_INT_ST_CLEANING_UP_RB,
        (FSM_ACTION) NULL ),

    E(  E_RBSTREAMING_INT_ST_RELEASING,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_RELEASING,
        (FSM_ACTION) NULL ),

    E(  E_RBSTREAMING_INT_ST_RELEASING,
        E_RBSTREAMING_INP_RECORD_WARNING,
        E_RBSTREAMING_INT_ST_RELEASING,
        (FSM_ACTION) NULL ),

    E(  E_RBSTREAMING_INT_ST_STOPPING_RB,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_STOPPING_RB,
        (FSM_ACTION) NULL ),

    E(  E_RBSTREAMING_INT_ST_STOPPING_RB,
        E_RBSTREAMING_INP_RECORD_WARNING,
        E_RBSTREAMING_INT_ST_STOPPING_RB,
        (FSM_ACTION) NULL ),

    E(  E_RBSTREAMING_INT_ST_CLEANING_UP_RB,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_CLEANING_UP_RB,
        (FSM_ACTION) NULL ),

    E(  E_RBSTREAMING_INT_ST_RUNNING,
        E_RBSTREAMING_INP_FATAL,
        E_RBSTREAMING_INT_ST_FATAL,
        (FSM_ACTION) RBstreamingHandleFatalError ),

    E(  E_RBSTREAMING_INT_ST_RUNNING,
        E_RBSTREAMING_INP_RECORD_WARNING,
        E_RBSTREAMING_INT_ST_RUNNING,
        (FSM_ACTION) RBstreamingHandleRecordWarning ),

    E(  E_RBSTREAMING_INT_ST_FATAL,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_RELEASING,
        (FSM_ACTION) RBstreamingReleasing ),

    E(  E_RBSTREAMING_INT_ST_WARNING,
        E_RBSTREAMING_INP_STOP_PLAY,
        E_RBSTREAMING_INT_ST_STOPPING_RB,
        (FSM_ACTION) RBstreamingStopRB),

    E(  E_RBSTREAMING_INT_ST_STOPPING,
        E_RBSTREAMING_INP_PLAY_STOPPED,
        E_RBSTREAMING_INT_ST_RELEASING,
        (FSM_ACTION) RBstreamingReleasing ),

    E(  E_RBSTREAMING_INT_ST_RELEASING,
        E_RBSTREAMING_INP_PLAY_RELEASED,
        E_RBSTREAMING_INT_ST_STOPPING_RB,
        (FSM_ACTION) RBstreamingStopRB ),

    E(  E_RBSTREAMING_INT_ST_STOPPING_RB,
        E_RBSTREAMING_INP_RB_STOPPED,
        E_RBSTREAMING_INT_ST_CLEANING_UP_RB,
        (FSM_ACTION) RBstreamingCleanup ),

    E(  E_RBSTREAMING_INT_ST_CONFIGURING,
        E_RBSTREAMING_INP_FATAL,
        E_RBSTREAMING_INT_ST_FATAL,
        (FSM_ACTION) RBstreamingHandleFatalError ),
    E(  E_RBSTREAMING_INT_ST_STARTING_RUN,
        E_RBSTREAMING_INP_FATAL,
        E_RBSTREAMING_INT_ST_FATAL,
        (FSM_ACTION) RBstreamingHandleFatalError ),

    E(  E_RBSTREAMING_INT_ST_CLEANING_UP_RB,
        E_RBSTREAMING_INP_NONE,
        E_RBSTREAMING_INT_ST_NONE,
        (FSM_ACTION) RBstreamingNone ),

    E(  E_RBSTREAMING_INT_ST_STOPPING_RB,
        E_RBSTREAMING_INP_RB_CLEANEDUP,
        E_RBSTREAMING_INT_ST_NONE,
        (FSM_ACTION) RBstreamingNone ),

    E(  E_RBSTREAMING_INT_ST_CLEANING_UP_RB,
        E_RBSTREAMING_INP_RECORD_WARNING,
        E_RBSTREAMING_INT_ST_CLEANING_UP_RB,
        (FSM_ACTION) NULL ),

};

static  RBSTREAMING_SESSION     RBstreamingSession[RBSTREAMING_MAX_SESSIONS];
static  XLONG                   NoOfSessionsInUse = 0;

int no_of_captured_channels=0;

/*  Module initialization variable */
static XBOOL IsModuleInitialized = XFALSE;

/******************************************************************************\
  \Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
  External functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS RBstreaming_Init(void)
{
    XDEBUG_DEFINE_FUNC("RBstreaming_Init")
    XSTATUS                 stat = X_OK;
    FSM_INIT                init; /* FSM initialization structure */
    int                     i;
    PLAYER_PLUGIN_PARAMS    player_parm = {NULL};

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    if(IsModuleInitialized==XFALSE)
    {
        /* Initialize the entire Review buffer streaming instances to null values. */
        memset(RBstreamingSession, 0, sizeof(RBSTREAMING_SESSION) * RBSTREAMING_MAX_SESSIONS);
        /* Set the common parts of the FSM Initialization for all Review buffer streaming Sessions. */
        memset( &init, 0, sizeof(FSM_INIT));

        init.num_entries  = XELEMENTS(RBstreamingEntries);
        init.entries      = RBstreamingEntries;
        strcpy (init.name, "RBSTREAMING_FSM" );

        for (i = 0; i < RBSTREAMING_MAX_SESSIONS; i++) {
            init.data = (void *)(&(RBstreamingSession[i]));
            RBstreamingSession[i].fsm = FSM_Init(&init);
            RBstreamingSession[i].rb_handle = 0xFFFFFFFF;
            RBstreamingSession[i].IsInUse = XFALSE;
        }

        NoOfSessionsInUse = 0;
        if(stat == X_OK)
        {
            /*Register the Review buffer streaming plugin with unfied player*/
            player_parm.fp_player_start = RBstreamingStart;
            player_parm.fp_player_stop = RBstreamingStop;
            player_parm.fp_player_is_src_supported = RBIsSrcSupported;
            player_parm.fp_player_setconfig = RBstreamingSetConfig;
            stat = (XSTATUS)PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_LIVE_STREAMING, &player_parm );
        }

        if(stat==X_OK/*PLAYER_STATUS_OK*/)
        {
            IsModuleInitialized = XTRUE;
        }

        XDEBUG_LOW_REPORT_2 (0u, "ModuleInitialized:%d stat:%d", IsModuleInitialized, stat );
    }
    else
    {
        XDEBUG_ERROR_0(0u,"Review buffer streaming module is already initialized");
        stat=XSTATUS_OK;
    }
    XDEBUG_HIGH_REPORT_1(0u,": End Stat:%d", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RBstreaming_Term( _in_ XBOOL IsTerm, _in_ XRECORD_REASON StopRecReason )
{
    XDEBUG_DEFINE_FUNC("RBstreaming_Term")

    XULONG    ticksPerTenthSec = 0;
    XBOOL     PendingStop = XTRUE;
    XSTATUS   stat       = X_OK;
    XUSHORT   i = 0;
    ULONG     StopReason=PLAYER_ERROR_REASON_USER_REQUESTED;

    if(IsModuleInitialized == XTRUE)
    {
        ticksPerTenthSec = X_NDS_OS_Time_Tick_Per_Sec() / 10;

        /* Issue stop orders for all Review buffer streaming sessions, and wait until all have stopped. */
        while (PendingStop == XTRUE)
        {
            PendingStop = XFALSE;
            for (i = 0 ; i < RBSTREAMING_MAX_SESSIONS; i++)
            {
                if(RBstreamingSession[i].IsInUse)
                {
                    PendingStop = XTRUE;

                    if(StopRecReason==E_XREC_WARN_REASON_DEVICE_ACTIVITY_STOPPED)
                    {
                        StopReason = PLAYER_ERROR_REASON_DEVICE_ACTIVITY_STOPPED;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE)
                    {
                        StopReason = PLAYER_ERROR_REASON_DEVICE_STOPPED_FOR_SOFTWARE_UPDATE;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_THERMAL_SHUTDOWN)
                    {
                        StopReason = E_XREC_WARN_REASON_THERMAL_SHUTDOWN;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_STOPPED_FOR_SCANNING)
                    {
                        StopReason = PLAYER_ERROR_REASON_STOPPED_FOR_SCANNING;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_CARD_REMOVED)
                    {
                        StopReason = PLAYER_ERROR_REASON_CARD_REMOVED;
                    }
                    else if(StopRecReason==E_XREC_WARN_REASON_FEATURE_DISABLED)
                    {
                        StopReason = PLAYER_ERROR_REASON_FEATURE_DISABLED;
                    }
                    else if(StopRecReason==E_XREC_ERR_REASON_REQUESTED)
                    {
                        StopReason = PLAYER_ERROR_REASON_USER_REQUESTED;
                    }

                    RBstreamingStop((PLAYER_SESSION_HANDLE)&RBstreamingSession[i], PLAYER_STOP_MODE_DEFAULT, StopReason);
                    XDEBUG_LOW_REPORT_1(0u,"Stopping Review buffer streaming session = %d ", &RBstreamingSession[i]);
              }
            }
            if(PendingStop == XTRUE)
                X_NDS_OS_Time_Delay(ticksPerTenthSec);
        }

        if(IsTerm==XTRUE)
        {
        /*Unregister the Review buffer streaming plugin with unfied player*/
        if(stat == X_OK)
           stat = (XSTATUS)PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_LIVE_STREAMING);


        /* Clear finite state machines for all Review buffer streaming sessions. */
        for( i = 0; i < RBSTREAMING_MAX_SESSIONS; i++ )
        {
            if( 0 != RBstreamingSession[ i ].fsm ) {
               FSM_Term( RBstreamingSession[ i ].fsm );
               RBstreamingSession[ i ].fsm = 0;
            }
        }
        if(stat == X_OK)
        {

            NoOfSessionsInUse = 0;
            IsModuleInitialized = XFALSE;
        }

        XDEBUG_LOW_REPORT_1(0u,"Review buffer streaming module is terminated with status =   %d",stat);
    }
    }
    else
    {
        XDEBUG_ERROR_0(0u,"Module is already terminated");
        stat = X_OK;
    }

    return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS RBstreaming_DebugDisplay(void)
{
    XDEBUG_DEFINE_FUNC("RBstreaming_DebugDisplay")
    XSTATUS stat    =   XSTATUS_OK;
    XSTATUS lock_stat = XSTATUS_OK;
    int     i;
    XUSHORT tc_state;

    /* Lock the Review buffer streaming module data. */
    RBS_LOCK();

    XDEBUG_LOW_REPORT_0(0u,"========== Review buffer streaming sessions =========\n");

    /* Print session count. */
    XDEBUG_LOW_REPORT_1(0u, "Sessions in use: %d\n", NoOfSessionsInUse );
    XDEBUG_LOW_REPORT_0(0u,"======================================\n");

    /* Print information on each valid session. */
    for (i=0; i<RBSTREAMING_MAX_SESSIONS; i++) {
        if (RBstreamingSession[i].IsInUse) {

            /* get state from the FSM */
            if (stat == X_OK) {
                stat = FSM_GetState (RBstreamingSession[i].fsm, (XUSHORT*)&tc_state);
            }

            /* Print the session information. */
        }
    }

    XDEBUG_LOW_REPORT_0(0u,"======================================\n");

    RBS_UNLOCK();
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS RBstreaming_Notify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pEventData)
{
    XDEBUG_DEFINE_FUNC("RBstreaming_Notify")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;

    /* Lock the Review buffer streaming module data. */
    RBS_LOCK();

    if (stat == X_OK) {
        /* Pass notification to the appropriate function according to type of change */
        switch (event) {
            case  E_PSC_EVENT_XCON_RBSTREAMING_CREATED:
            case  E_PSC_EVENT_XCON_RBSTREAMING_DESTROYED:
            case  E_PSC_EVENT_XCON_RBSTREAMING_START:
            case  E_PSC_EVENT_XCON_RBSTREAMING_STOPPED:
            case  E_PSC_EVENT_XCON_RBSTREAMING_WARNING:
            case  E_PSC_EVENT_XCON_RBSTREAMING_ERROR:
            case  E_PSC_EVENT_XCON_RBSTREAMING_BOF:
            case  E_PSC_EVENT_XCON_RBSTREAMING_EOF:
                stat = RBstreamingHandleXconnChanged (event, pEventData);
                break;

            case E_PSC_EVENT_RB_STARTED:
            case E_PSC_EVENT_RB_STOPPED:
            case E_PSC_EVENT_RB_START_WARNING:
            case E_PSC_EVENT_RB_PLAY_WARNING:
            case E_PSC_EVENT_SPLIT_OCCURRED:
                stat = RBHandleRBEvent (event, pEventData );
                break;

            case E_PSC_EVENT_SAVED_FROM_RB:
            case E_PSC_EVENT_RECORD_ENDED:
                XDEBUG_LOW_REPORT_0 (0u, "E_PSC_EVENT_RECORD_ENDED is received");
                stat = RBHandleRecordEndedEvent(event, pEventData);
                break;

            case E_PSC_EVENT_RB_RETAINING_STOPPED:
                XDEBUG_LOW_REPORT_0(0u, "E_PSC_EVENT_RB_RETAINING_STOPPED is received");
                stat = RBHandleHandleRBRetainInstanceFreed(event, pEventData);
                break;
#ifdef XTVSER_FEATURE_PVR_WITH_DRM
            case E_PSC_EVENT_DRM_LICENSE_UPDATE:
                XDEBUG_LOW_REPORT_0 ( 0u, "E_PSC_EVENT_DRM_LICENSE_UPDATE ");
                stat = RBstreamingHandleDrmLicenseChanged(event, pEventData);
                break;
#endif
            default:
                break;
        } /* switch */
    }

    /* Unlock the Review buffer streaming module data. */
    RBS_UNLOCK();

    return stat;
}

PUBFUNC XSTATUS RBStreamingResourceRetry(_in_  PSC_RCM_JOB_HANDLE rcm_job_handle)
{
    XDEBUG_DEFINE_FUNC("RBStreamingResourceRetry")

    XSTATUS     stat = X_OK;
    XSTATUS     lock_stat = X_ERROR;
    RBSTREAMING_SESSION *this = XNULL;
    XUCHAR      index;

    /* lock the rb streaming module data */
    RBS_LOCK();

    /* locate object according to program id */
    for (index = 0; index < RBSTREAMING_MAX_SESSIONS; index ++)
    {
        if(RBstreamingSession[index].IsInUse && (RBstreamingSession[index].job_handle==rcm_job_handle))
        {
            this = &RBstreamingSession[index];
        }
    }
    if(this!=XNULL)
    {
        PLAYER_Notify(this, this ->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STARTING, 0 );
        RBstreamingFSMInput(this, E_RBSTREAMING_INP_RETRY_RESOURCE_ALLOCATION,XTRUE);
    }

    RBS_UNLOCK();

    return stat;
}

PUBFUNC XBOOL RBStreaming_IsInUse (_in_ XCONNECTION xconn )
{
    XDEBUG_DEFINE_FUNC("RBStreaming_IsInUse")

    XSTATUS     stat = X_OK;
    XUCHAR idx;
    XSTATUS     lock_stat = X_ERROR;

    /* lock the transcode module data */
    RBS_LOCK();

    /* locate object according to program id */
    for (idx = 0; idx < RBSTREAMING_MAX_SESSIONS; idx ++)
    {
        if(RBstreamingSession[idx].IsInUse && (RBstreamingSession[idx].xcon ==xconn))
        {
            RBS_UNLOCK();
            XDEBUG_LOW_REPORT_1 (0u, "rb streaming is in use for xcon %d", xconn);
            return XTRUE;
        }
    }

    RBS_UNLOCK();
    return XFALSE;
}

PUBFUNC XSTATUS RBstreamingIsFileUsedByAnyOtherActiveXcon(
                                        _in_ XCONNECTION    current_xcon,
                                        _in_ XCHAR          *file_name,
                                        _out_ XBOOL          *isused,
                                        _out_ XCONNECTION   *used_xconn)
{
    XSTATUS stat = X_OK;
    XUSHORT idx;
    XSTATUS     lock_stat = X_ERROR;
    PANEL_XCON_STATUS   eXconStatus = PANEL_XCON_STATUS_UNDEFINED;
    XDEBUG_DEFINE_FUNC("RBstreamingIsFileUsedByAnyOtherActiveXcon");
    RBS_LOCK();

    /* locate object according to program id */
    for (idx = 0; idx < RBSTREAMING_MAX_SESSIONS; idx ++)
    {
        if( RBstreamingSession[idx].IsInUse \
            && (RBstreamingSession[idx].xcon !=current_xcon)\
            && (strcmp(RBstreamingSession[idx].file_name, file_name)==0))
        {
            stat=PANEL_GetXConStatus(RBstreamingSession[idx].xcon,&eXconStatus);
            stat=X_OK;

            switch (eXconStatus)
            {
                case PANEL_XCON_STATUS_CONFIGURING:
                case PANEL_XCON_STATUS_CONFIGURED:
                case PANEL_XCON_STATUS_ACTIVATING :
                case PANEL_XCON_STATUS_ACTIVE:
                case PANEL_XCON_STATUS_STOPPING:
                    *used_xconn = RBstreamingSession[idx].xcon;
                    *isused = XTRUE;
                    break;

                default:
                    //*isused=XFALSE;
                    break;
            }
        }
    }

    RBS_UNLOCK();
    return stat;
}


PUBFUNC XSTATUS RBStreaming_FindByXcon (
                        _in_    XCONNECTION             xcon,
                        _out_   PLAYER_SESSION_HANDLE   *handle )
{
    XDEBUG_DEFINE_FUNC("RBStreaming_FindByXcon")

    XSTATUS     stat = XSTATUS_NOT_AVAILABLE;
    XSHORT      idx;
    XSTATUS     lock_stat = X_ERROR;
    /* lock the transcode module data */
    RBS_LOCK();

    /* locate object according to program id */
    for (idx = 0; idx < RBSTREAMING_MAX_SESSIONS; idx ++)
    {
        if(RBstreamingSession[idx].IsInUse && (RBstreamingSession[idx].xcon ==xcon))
        {
            *handle = (PLAYER_SESSION_HANDLE *)&(RBstreamingSession[idx]);
            stat = XSTATUS_OK;
            break;
        }
    }

    RBS_UNLOCK();

    XDEBUG_LOW_REPORT_3 (0u, "xcon:%d handle:%d stat:%d", xcon, *handle, stat );

    return stat;

}

PUBFUNC XSTATUS RBStreaming_SetPlayingProgid (
                        _in_    PLAYER_SESSION_HANDLE   handle,
                        _in_    XPROGRAM_ID             playing_prog_id )
{
    XDEBUG_DEFINE_FUNC("RBStreaming_SetPlayingProgid")

    XSTATUS                 stat = X_OK;
    RBSTREAMING_SESSION     *this;
    XSTATUS                 lock_stat = X_ERROR;

    this = (RBSTREAMING_SESSION*) handle;

    if(this==NULL)
    {
        return XSTATUS_INVALID_PARAMS;
    }

    /* lock the transcode module data */
    RBS_LOCK();

    XDEBUG_LOW_REPORT_3 (0u, "handle:%d old_prog_id:%d new_prog_id:%d", handle, this->prog_id, playing_prog_id );

    this->prog_id = playing_prog_id;

    RBS_UNLOCK();

    return stat;

}

PUBFUNC XSTATUS RBStreaming_GetPlayingProgid (
                        _in_    PLAYER_SESSION_HANDLE   handle,
                        _out_   XPROGRAM_ID             *playing_prog_id )
{
    XDEBUG_DEFINE_FUNC("RBStreaming_GetPlayingProgid")

    XSTATUS                 stat = X_OK;
    RBSTREAMING_SESSION     *this;
    XSTATUS                 lock_stat = X_ERROR;

    this = (RBSTREAMING_SESSION*) handle;

    if(this==NULL)
    {
        return XSTATUS_INVALID_PARAMS;
    }

    /* lock the transcode module data */
    RBS_LOCK();

    XDEBUG_LOW_REPORT_3 (0u, "handle:%d old_prog_id:%d new_prog_id:%d", handle, this->prog_id, playing_prog_id );

    *playing_prog_id = this->prog_id;

    RBS_UNLOCK();

    return stat;

}

PUBFUNC XSTATUS RBStreaming_GetFileName (
                        _in_    PLAYER_SESSION_HANDLE   handle,
                        _out_   XUCHAR                  *pFile_name)
{
    XDEBUG_DEFINE_FUNC("RBStreaming_GetFileName")

    XSTATUS                 stat = X_OK;
    RBSTREAMING_SESSION     *this;
    XSTATUS                 lock_stat = X_ERROR;

    this = (RBSTREAMING_SESSION*) handle;

    if(this==NULL)
    {
        return XSTATUS_INVALID_PARAMS;
    }

    /* lock the transcode module data */
    RBS_LOCK();
    memcpy (pFile_name, this -> file_name, PSC_MAX_FILE_NAME);

    XDEBUG_LOW_REPORT_2 (0u, "handle:%d file_name:%s ", handle, this->file_name );

    RBS_UNLOCK();

    return stat;

}


/*==============================================================================*/
/*                              Local functions                                 */
/*==============================================================================*/

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS RBstreamingStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* pHandle)
{
    XDEBUG_DEFINE_FUNC("RBstreamingStart")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    RBSTREAMING_SESSION     *pRBstreamingSession = XNULL; /* the Review buffer streaming session object */
    XBOOL               is_new = XFALSE; /* whether this is a new Review buffer streaming or not */
    XBOOL isPVREnabled = XTRUE;
    XPVR_ENABLED_INFO enabledInfo;		/* which PVR activity is enabled/disabled */
    *pHandle = (PLAYER_SESSION_HANDLE)RBSTREAMING_HANDLE_ILLEGAL;
    /* lock the Review buffer streaming module data */
    RBS_LOCK();

    XDEBUG_LOW_REPORT_1(0u,"UP gives unique id: %d for this rbstreaming session\n",st_param->unique_id);

    if (stat == X_OK)
        stat = XPVR_GetEnabled(&isPVREnabled, &enabledInfo);
    if (stat == X_OK && isPVREnabled == XFALSE &&
     (enabledInfo.enabled_type == XPVR_ENABLED_TYPE_ALL ||
      enabledInfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY))
        stat = XSTATUS_PVR_NOT_ENABLED;

    /* Allocate a new Review buffer streaming session. */
    if (stat == X_OK)
    {
        stat = RBstreamingAllocateNew (st_param, &pRBstreamingSession, &is_new);
        if (stat == X_OK)
        {
            *pHandle = (PLAYER_SESSION_HANDLE)pRBstreamingSession;
        }
        XDEBUG_LOW_REPORT_3(0u,"is_new: %d, session_id:%lu, stat: %d\n",is_new,*pHandle,stat);

    }

    /* Start the playback */
    if(stat==X_OK && is_new==XTRUE)
    {
        stat = RBstreamingStartNew(pRBstreamingSession);

        XDEBUG_LOW_REPORT_1 ( 0u, "RBstreamingStartNew returns stat:%d", stat );

        if((stat==XSTATUS_OK)||(stat==XSTATUS_ASYNCHRONOUS))
        {
            XDEBUG_LOW_REPORT_0 ( 0u, "Review buffer streaming start process started" );
        }
        else
        {
            XDEBUG_LOW_REPORT_1 (0u, "Failed to start Review buffer streaming %d", stat );
        }

    }
    else
    {
        XDEBUG_LOW_REPORT_2 (0u, "stat:%d is_new:%d", stat, is_new );
    }

    RBS_UNLOCK();
    return RBstreamingConvertXstatusToPstatus(stat);
}

PRVFUNC BOOLEAN RBIsSrcSupported (PLUGIN_SESSION_START_PARAM* st_param)
{
    XDEBUG_DEFINE_FUNC("RBIsSrcSupported")
    STATUS          cu_error_status;
    XSTATUS         stat;
    CU_CONTENT_TYPE c_type;
    BOOLEAN         supported = FALSE;
    XPROGRAM_ID     src_prog_id = XPROGRAM_ID_ILLEGAL;
    XCATHANDLE      cat_handle=XCATHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle = XPROGHANDLE_ILLEGAL;
    XBOOL           is_review_buffer_item = XFALSE;
	XBOOL           is_ongoing_recording=XFALSE;
    XEVENT_STATUS   event_status;

    cu_error_status = CU_GetContentType(st_param->content_id, &c_type);

    XDEBUG_LOW_REPORT_2 (0u, "cu_error_status:%d c_type:%d", cu_error_status, c_type );

    if(cu_error_status == OK )
    {
        if(c_type==CU_CONTENT_TYPE_SERVICE)
        {
            supported = TRUE;
        }
        if(c_type==CU_CONTENT_TYPE_PVR)
        {

            stat = (XSTATUS)CU_GetContentReference(st_param->content_id,CU_GET_REF_TYPE_PROGRAM_ID,(void*)&src_prog_id, sizeof(XPROGRAM_ID));

            if(stat==X_OK)
            {
                stat = PVR_GetCatalogHandle(&cat_handle);
            }
            if(stat==X_OK)
            {
                stat = XCATALOG_FindById (cat_handle,&prog_handle, src_prog_id);
            }
            if(stat==X_OK)
            {
                stat = CATALOG_IsReviewBufferItem(cat_handle,prog_handle, &is_review_buffer_item);
            }

            XDEBUG_LOW_REPORT_4 (
                    0u,
                    "stat:%d is_review_buffer_item:%d prog_id:%d prog_handle:%d",
                    stat,
                    is_review_buffer_item,
                    src_prog_id,
                    prog_handle);

		    if(stat==X_OK)
            {
                stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);

                if(event_status==E_XEVENT_STAT_RECORDING || event_status == E_XEVENT_STAT_PARTIAL_RECORDING )
                {
                   is_ongoing_recording = XTRUE;
                }

            }

            if(stat==X_OK)
            {
				if(is_review_buffer_item==XTRUE || is_ongoing_recording == XTRUE)
                {
                    supported = TRUE;
                }
            }
        }
    }

    XDEBUG_LOW_REPORT_1 (0u, "supported:%d", supported );

    return supported;
}
/*----------------------------------------------------------------------------*/
PRVFUNC STATUS RBstreamingStartNew (_in_ RBSTREAMING_SESSION *this )
{
    XDEBUG_DEFINE_FUNC("RBstreamingStartNew")

    XSTATUS         stat = X_OK;
    XBOOL           is_entitled = XFALSE;
#ifdef XTVSER_FEATURE_IS_PAIRED_CHECK
    XBOOL           is_paired=XFALSE;
#endif

    XDEBUG_LOW_REPORT_0 (0u, "Starting rb streaming" );

    /*check if user is entiteld to use xtv-if not , don't Review buffer streaming */
    if (stat == X_OK)
    {
        stat = PSCCA_IsXTVEntitled (&is_entitled);
    }
#ifdef XTVSER_FEATURE_IS_PAIRED_CHECK
    if (stat==X_OK)
    {
        /*Check if card is paired*/
        stat=PSCCA_IsPaired(&is_paired);
    }
    if ((stat==X_OK) && ((is_entitled == XFALSE) || (is_paired == XFALSE)))
#else
    if ((stat == X_OK) && (is_entitled == XFALSE))
#endif
    {
        stat = RBSTREAMING_NOT_ENTITLED;
    }
    else if (stat == E_XCA_NO_CARD)
    {
        stat = RBSTREAMING_NOT_ENTITLED;
    }

    if(stat==X_OK)
    {
        XDEBUG_LOW_REPORT_0(0u, "Posting INP_START to RBStreaming FSM" );
        RBstreamingFSMInput(this, E_RBSTREAMING_INP_START,XTRUE);
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS RBstreamingAllocateNew (_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ RBSTREAMING_SESSION **ppNew_RBstreaming_session, _out_ XBOOL *pIs_new )
{
    XDEBUG_DEFINE_FUNC("RBstreamingAllocateNew")

    XSTATUS stat = X_OK;
    int i = 0;
    int new_index = -1;  /* index of the new object */
    int old_index = -1;  /* index of the old object (if found) */
    XPROGRAM_ID src_prog_id = XPROGHANDLE_ILLEGAL;
    XBOOL   is_source_same=XFALSE;
    XBOOL   is_destination_same=XFALSE;

    XDEBUG_LOW_REPORT_1 ( 0u, "Start stat %d", stat);
    /*
       Find a free entry in Review buffer streaming instance list and check if the requested Review buffer streaming
       exists already
       new_index is free entry
       old_index is matching Review buffer streaming entry
    */

    if(stat == X_OK)
    {
        for (i=0; i < RBSTREAMING_MAX_SESSIONS; i++)
        {
            if (RBstreamingSession[i].IsInUse==XFALSE)
            {
                if (new_index == -1)
                {
                    new_index = i;
                }
            }
            else
            {
#if 0
                stat = XMW_LOCATOR_IsSame(
                            &RBstreamingSession[i].RBRecSrc,
                            st_param->start_param.rbstreaming.psrc,
                            &is_source_same);


                if( (stat==X_OK)&&(is_source_same==XTRUE)&&(is_destination_same))
                {
                    old_index = i;
                }
                break;
#else
                /* Shoulde be replaced with appropriate condition check */
#endif
            }

        }
    }

    XDEBUG_LOW_REPORT_3 ( 0u, "NewIndex:%d OldIndex:%d stat:%d", new_index, old_index, stat );
    if (stat == X_OK)
    {
        /* if there was no Review buffer streaming entry matching */
        if (old_index == -1)
        {
            /* If there is no free slot for a new session return error. */
            if (new_index == -1)
            {
                stat = RBSTREAMING_ERR_NOT_FOUND;
            }
            else
            {
                /* Allocate a new session and initialize its members */
                RBstreamingSession[new_index].IsInUse = XTRUE;
                *pIs_new = XTRUE;
                                XDEBUG_LOW_REPORT_1 ( 0u,"Initializing the RB streaming instance at index %d", new_index );

                /*Initialize the session to default values*/
                stat = RBstreamingInitializeEntry ( &RBstreamingSession[new_index], st_param );
                if(stat == X_OK)
                {
                    ++NoOfSessionsInUse;
                }
                else
                {
                    RBstreamingSession[new_index].IsInUse = XFALSE;
                    if(stat==XSTATUS_RECORD_UNKOWN_SERVICE)
                    {
                        stat = PLAYER_ERROR_INCORRECT_STATE;
                    }
                }

            }

        }
        else /* There was a match - return its index. */
        {
            *pIs_new  = XFALSE;
            new_index = old_index;
        }

        /* Return the session object address. */
        if (stat == X_OK)
        *ppNew_RBstreaming_session = &(RBstreamingSession[new_index]);
    }

    XDEBUG_LOW_REPORT_2(0u,"is_new: %d, stat: %d", *pIs_new,stat);
    return stat;

}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBstreamingInitializeEntry( _in_ RBSTREAMING_SESSION *this, PLUGIN_SESSION_START_PARAM *pStartParam)
/*!<
  \Description: Initializes data for a new Review buffer streaming object.
  \Parameters:
        this - the object to initialize data for.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RBstreamingInitializeEntry")

    XCHAR                   name_str[20] = "";
    XSTATUS                 stat = X_OK;
    SERVICE_REF             service_info={0};
    GENRE_SCH_GRID_EVENT    event_info={0};
    XUCHAR                  max_events=1;
    MW_EVENT_REF            mw_event_ref;
    XBOOL                   valid_event_id = XFALSE;
    NDS_TIME                current_time;
    CU_CONTENT_TYPE         content_type;
    XPROGRAM_ID             src_prog_id = XPROGRAM_ID_ILLEGAL;
    XCATHANDLE              cat_handle=XCATHANDLE_ILLEGAL;
    XPROGHANDLE             prog_handle=XPROGHANDLE_ILLEGAL;
    XDATA                   locator_data = {NULL};
    XLOCATOR                event_locator;
    XDURATION               last_saved_point = 0;

    this->context_id=pStartParam->context_id;

    this->con_id=E_XCONNID_UNDEF;
    this->rb_handle = 0xFFFFFFFF;
    this->IsInUse=XTRUE;
    this->job_handle=PSC_RCM_JOB_HANDLE_ILLEGAL;
    this->player_reason=PLAYER_ERROR_REASON_OK;
    this->PlayStartOffset = XDURATION_NULL;
    this->initial_play_position = XDURATION_NULL;
    this->retry_count = 0;
    this->prog_id = XPROGRAM_ID_ILLEGAL;
    this->is_baseoffset_info_sent = XFALSE;
    XDEBUG_LOW_REPORT_1 (0u, "<PARTIALSTREAMING> conent id :%s", pStartParam->content_id);

    if(CU_GetContentType(pStartParam->content_id, &content_type)!=OK)
    {
        XDEBUG_LOW_REPORT_0 (0u, "<PARTIALSTREAMING> failed to get content type" );
        stat = XSTATUS_ERROR;
    }


    XDEBUG_LOW_REPORT_2 (0u, "<PARTIALSTREAMING> stat:%d content_type:%d", stat, content_type );

    if(content_type==CU_CONTENT_TYPE_PVR)
    {
        if(CU_GetContentReference(
                            pStartParam->content_id,
                            CU_GET_REF_TYPE_PROGRAM_ID,
                            (void*)&src_prog_id,
                            sizeof(XPROGRAM_ID))!=X_OK)
        {
            XDEBUG_LOW_REPORT_0 (0u, "<PARTIALSTREAMING> Failed to get program id" );
            stat = XSTATUS_ERROR;
        }


        XDEBUG_LOW_REPORT_1 (0u, "<PARTIALSTREAMING> src_prog_id:%d", src_prog_id );

        if(stat==X_OK)
        {
            stat = PVR_GetCatalogHandle(&cat_handle);
        }

        if(stat==X_OK)
        {
            stat = XCATALOG_FindById(cat_handle, &prog_handle, src_prog_id );
        }

        XDEBUG_LOW_REPORT_4 (0u, "<PARTIALSTREAMING> cat_handle:0x%08x prog_handle:%d prog_id:%d stat:%d", cat_handle, prog_handle, src_prog_id, stat );

        if(stat==X_OK)
        {
            locator_data.data = &event_locator;
            locator_data.length = sizeof(XLOCATOR);

            XMW_LOCATOR_MakeNull(&event_locator);

            stat = XCATALOG_GetPropData(
                                cat_handle,
                                prog_handle,
                                E_XCATALOG_PROP_LOCATOR_EVENT,
                                &locator_data );

            XDEBUG_LOW_REPORT_1 (0u, "<PARTIALSTREAMING> after reading locator information from catalog. stat:%d", stat);
        }

        if(stat==X_OK)
        {
            stat = XMW_LOCATOR_ReadEvent(&event_locator, &valid_event_id, &mw_event_ref );
        }

        XDEBUG_LOW_REPORT_1 (0u, "<PARTIALSTREAMING> stat:%d", stat );

        if(stat == X_OK)
        {
            service_info.original_network_id = mw_event_ref.original_network_id;
            service_info.service_id = mw_event_ref.service_id;
            service_info.transport_stream_id = mw_event_ref.transport_stream_id;
        }
        XDEBUG_LOW_REPORT_3 (
                    0u,
                    "<PARTIALSTREAMING> nw_id:%d serv_id:%d trans_id:%d",
                    service_info.original_network_id,
                    service_info.service_id,
                    service_info.transport_stream_id );

        if(stat == X_OK )
        {
            stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_START_GT_OFFSET, &(this->start_offset_in_ms));
            if(this->start_offset_in_ms==0)
            {
                this->start_offset_in_ms = 1000;
            }
        }

        if(stat == X_OK )
        {
            stat = XCATALOG_GetPropNumber(cat_handle, prog_handle, E_XCATALOG_PROP_RECORD_END_GT_OFFSET, &(this->end_offset_in_ms));
        }


        if(this->end_offset_in_ms == XDURATION_MAX)
        {
            stat = XCATALOG_GetPropNumber(
                                    cat_handle,
                                    prog_handle,
                                    E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,
                                    (XULONG *)&last_saved_point);

            if(stat == X_OK && last_saved_point != 0)
            {
                this->end_offset_in_ms = last_saved_point;
            }
        }

        XDEBUG_LOW_REPORT_4(0u, "<PARTIALSTREAMING> stat:%d boundary(%d,%d), last_saved_point = %ld", stat, this->start_offset_in_ms, this->end_offset_in_ms, last_saved_point );

        this->is_partial_streaming = XTRUE;
        this->partial_streaming_prog_id = src_prog_id;


        if(this->end_offset_in_ms==XDURATION_MAX)
        {
            this->is_growing = XTRUE;
        }
        else
        {
            this->is_growing = XFALSE;
        }
    }
    else
    {
        this->start_offset_in_ms = XDURATION_NULL;
        this->end_offset_in_ms = XDURATION_NULL;
        this->is_partial_streaming = XFALSE;
        this->is_growing = XTRUE;
        this->partial_streaming_prog_id = XPROGRAM_ID_ILLEGAL;

        if(CU_GetContentReference(
                    pStartParam->content_id,
                    CU_GET_REF_TYPE_SERVICE_REF,
                    (void *) &service_info,
                    sizeof(SERVICE_REF))!=XSTATUS_OK)
        {
            stat = XSTATUS_ERROR;
        }
    }

    XDEBUG_LOW_REPORT_1 (0u, " <PARTIALSTREAMING> stat:%d", stat );

    if(stat==XSTATUS_OK)
    {
        stat = GetUtcNdsCurrentTime(&current_time);
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    if(stat==XSTATUS_OK)
    {
        event_info.event_start_day = current_time.mjd;
        event_info.event_start_time = current_time.mutc;

        if ( APISchEventServiceGroup(
                                &service_info,
                                0,
                                0,
                                &event_info,
                                &max_events,
                                XTRUE)!=X_OK)
        {
            XDEBUG_LOW_REPORT_0 (0u, "<PARTIALSTREAMING> schedule information is not ready yet. Proceeding with invalid event ID" );
            event_info.event_id = 0xFFFF;
            //stat = XSTATUS_RECORD_UNKOWN_SERVICE;
        }
        else
        {
            XDEBUG_LOW_REPORT_0 (0u, "<PARTIALSTREAMING>  schedule information is available" );
        }
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    if(stat==XSTATUS_OK)
    {
        this->event_ref.service_id = service_info.service_id;
        this->event_ref.transport_stream_id = service_info.transport_stream_id;
        this->event_ref.original_network_id = service_info.original_network_id;
        this->event_ref.event_id = event_info.event_id;

        XDEBUG_LOW_REPORT_4 (
            0u,
            "<PARTIALSTREAMING> service_id:%d transport_stream_id:%d original_network_id:%d event_id:%d\n",
            this->event_ref.service_id,
            this->event_ref.transport_stream_id,
            this->event_ref.original_network_id,
            this->event_ref.event_id );


        stat = XMW_LOCATOR_EVENT_Make(
                            XTRUE,
                            this->event_ref,
                            &this->event_locator);

        XDEBUG_LOW_REPORT_2 (0u, "After creating locator event_id=%x%x ",
            this->event_locator.event_id[0],
            this->event_locator.event_id[1]);

    }
    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    if(stat==X_OK)
    {
        if ( XMW_LOCATOR_MakeFromLocatorEvent(
                                    &this->event_locator,
                                    &this->RBRecSrc)==XNULL )
        {
            stat = XSTATUS_ERROR;
        }
    }

    XDEBUG_LOW_REPORT_3 (0u, "<PARTIALSTREAMING> After making new locator stat:%d event_id[0]:%d event_id[1]:%d", stat, this->RBRecSrc.type.event.event_id[0], this->RBRecSrc.type.event.event_id[1] );


    XMW_LOCATOR_EVENT_Read(&(this->RBRecSrc.type.event),&valid_event_id,&mw_event_ref);
    XDEBUG_LOW_REPORT_2 (0u, "<PARTIALSTREAMING> valid_event_id:%d event_id:%d", valid_event_id, mw_event_ref.event_id );

    if(stat == X_OK )
    {
        stat = XMW_LOCATOR_MakeContext(this->context_id,&this->Dest);
    }
    XDEBUG_LOW_REPORT_1 (0u, "<PARTIALSTREAMING> stat:%d", stat );

    this->stop_error=0;
    this->stop_mode=PLAYER_STOP_MODE_DEFAULT;
    this->unique_id=pStartParam->unique_id;
    this->xcon=XCONNECTION_INVALID;
    this->hnsmsSessionHdl=pStartParam->start_param.livehttp.hnsmsSessionHdl;
    /* set default connection */
    sprintf ((char *)name_str, "RBStreaming:%lu", this->context_id);
    FSM_SetName (this ->fsm, name_str);

    FSM_SetState(this ->fsm, E_RBSTREAMING_INT_ST_NONE );

    return stat;
}


/*===========================================================================*/
PRVFUNC STATUS RBstreamingStop ( _in_ PLAYER_SESSION_HANDLE pHandle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error)
{
    XDEBUG_DEFINE_FUNC("RBstreamingStop")

    XSTATUS                 stat = X_OK;
    E_RBSTREAMING_INT_STATES pState = E_RBSTREAMING_INP_STOP_PLAY;
    XSTATUS                 lock_stat = X_ERROR;
    RBSTREAMING_SESSION     *this = XNULL;   /* Review buffer streaming session object */

    RBS_LOCK();

    XDEBUG_LOW_REPORT_3(0u,"pHandle:%d stop_mode:%d stop_error:%d\n",pHandle, stop_mode, stop_error);

    /* Fetch the associated Review buffer streaming session object. */
    this = (RBSTREAMING_SESSION *) pHandle;

        /*Set the stop_mode and stop_error*/
        this->stop_mode = stop_mode;
        this->stop_error = stop_error;

    /* Faced the problem with RB start itself received warning due to stream in non AV services. So need to clean up the RB resources even play back not started */
    /*if (this->playback_started == XFALSE)
    {
        pState = E_RBSTREAMING_INP_RB_STOPPED;
    }*/

    stat = RBstreamingFSMInput (this, pState, XTRUE);

    RBS_UNLOCK();

    XDEBUG_LOW_REPORT_2(0u,"Posted stop request stat:%d  fsm_input %d pState %d",
        stat, pState);

    return RBstreamingConvertXstatusToPstatus(stat);
}

PRVFUNC STATUS RBstreamingSetConfig( PLAYER_SESSION_HANDLE pHandle, PLAYER_CONFIG_PARAM *config_param )
{
    XDEBUG_DEFINE_FUNC("RBstreamingSetConfig")

    XSTATUS                 stat = X_OK;
    RBSTREAMING_SESSION     *this;
    PLAYER_RB_RETAINER_CONFIG_PARAM *rb_retainer_config_param = NULL;
    XSTATUS                 lock_stat = X_ERROR;

    this = (RBSTREAMING_SESSION*) pHandle;

    if((this == NULL) || (config_param == NULL) || (config_param->config_type != PLAYER_CONFIG_TYPE_RB_RETAINER_CONFIG))
    {
        return XSTATUS_INVALID_PARAMS;
    }

    /* lock the RB Streaming module data */
    RBS_LOCK();

    rb_retainer_config_param = (PLAYER_RB_RETAINER_CONFIG_PARAM *)config_param->plugin_config_param;
    XDEBUG_LOW_REPORT_2 (0u, "pHandle:%d type:%d ", pHandle, rb_retainer_config_param->type);

    this->rb_retainer_config_param =  *rb_retainer_config_param;

    RBS_UNLOCK();

    return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBstreamingFree(_in_ RBSTREAMING_SESSION * this)
/*!<
  \Description: Releases an entry of RBSTREAMING_SESSION session.
  \Parameters:
        this - the entry to free.
  \Returns: XSTATUS_OK if ok, other if error.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RBstreamingFree")

    /* Protect against duplicate counting. */
    if (this->IsInUse)
    {
        this->context_id=0;
        this->con_id=E_XCONNID_UNDEF;
        this->IsInUse=XFALSE;
        this->job_handle=PSC_RCM_JOB_HANDLE_ILLEGAL;
        this->player_reason=PLAYER_ERROR_REASON_OK;
        XMW_LOCATOR_MakeNull(&this->ContentStreamingSrc);
        XMW_LOCATOR_MakeNull(&this->RBRecSrc);
        XMW_LOCATOR_MakeNull(&this->Dest);
        this->stop_error=0;
        this->stop_mode=PLAYER_STOP_MODE_DEFAULT;
        this->unique_id=0;
        this->xcon=XCONNECTION_INVALID;
        this->rb_handle = 0xFFFFFFFF;
        this->playback_started = XFALSE;
        this->retry_count = 0;
        --NoOfSessionsInUse;
    }

    return X_OK;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBSteamingLock(void)
{
    XDEBUG_DEFINE_FUNC("RBSteamingLock")

#if 0
    XSTATUS stat = X_OK;

    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

    /* Obtain a catalog handle. */
    if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
    }
    if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
    }

    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"RBSteamingLock");
    }
    XDEBUG_ASSERT (stat == X_OK);
#endif
    return X_OK;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBSteamingUnlock(void)
{
    XDEBUG_DEFINE_FUNC("RBSteamingUnlock")
#if 0
    XSTATUS stat = X_OK;

    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

    /* Obtain a catalog handle. */
    if (stat == X_OK) {
        stat = CATALOG_GetHandle (&cat_handle);
    }
    /* Unlock the module data. */
    if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
    }

    if (stat != X_OK) {
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"RBSteamingUnlock");
    }
    XDEBUG_ASSERT (stat == X_OK);
#endif
    return X_OK;
}

PRVFUNC XSTATUS RBHandleHandleRBRetainInstanceFreed (
                _in_ E_PSC_EVENT event,
                _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("RBHandleHandleRBRetainInstanceFreed")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    RBSTREAMING_SESSION *this = XNULL;
    XULONG              index=0;

    /* lock the content streaming module data */
    RBS_LOCK();

    for (index=0; index < RBSTREAMING_MAX_SESSIONS; index++)
    {
        /* If the Xconnection matches ... */
        if (RBstreamingSession[index].IsInUse)
        {
            RBstreamingFSMInput(
                        &RBstreamingSession[index],
                        E_RBSTREAMING_INP_RB_SLOT_FREED,
                        XTRUE);
        }
    }

    RBS_UNLOCK();
    return stat;
}
PRVFUNC XSTATUS RBHandleRecordEndedEvent (_in_ E_PSC_EVENT event,
			   _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("RBHandleRecordEndedEvent")

    XCONNECTION     xconn;
    XPROGRAM_ID     progId;
    XULONG          i;
    XCONN_EXT_INFO  ext_info;
    XSTATUS         stat=XSTATUS_OK;
    XCATHANDLE      cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle = XPROGHANDLE_ILLEGAL;
    PANEL_XCON_STATUS   panel_state = PANEL_XCON_STATUS_UNDEFINED;

    /* Retrieve the xconn and prog id of the stopped event */
    if (stat==X_OK)
    {
        xconn = (pEventData->play_record_data).xcon;
        progId = (pEventData->play_record_data).prog_id;
    }

    XDEBUG_LOW_REPORT_2(0u, "xcon:%d prog_id:%d", xconn, progId );

    if(stat==X_OK)
    {
        stat = PVR_GetCatalogHandle(&cat_handle);
    }

    for (i=0; i < RBSTREAMING_MAX_SESSIONS; i++)
    {
        if(RBstreamingSession[i].IsInUse==XTRUE)
        {
            XDEBUG_LOW_REPORT_1(
                    0u,
                    "checking with rb_streaming_instance(prog:%d)",
                    RBstreamingSession[i].partial_streaming_prog_id );
        }
        /* If the Xconnection matches ... */
        if (RBstreamingSession[i].IsInUse && RBstreamingSession[i].partial_streaming_prog_id == progId && RBstreamingSession[i].end_offset_in_ms == XDURATION_MAX)
        {
            stat = PANEL_GetXConStatus (RBstreamingSession[i].xcon, &panel_state);
            if(stat == X_OK && panel_state == PANEL_XCON_STATUS_ACTIVE)
            {
                XDEBUG_LOW_REPORT_0 (0u, "Match found" );
                ext_info.INFO.boundary_info.start_position_in_ms = RBstreamingSession[i].start_offset_in_ms;


                if(stat==X_OK)
                {
                    stat = XCATALOG_FindById(cat_handle, &prog_handle, progId );

                }

                if(stat == X_OK )
                {
                    stat = XCATALOG_GetPropNumber(
                                            cat_handle,
                                            prog_handle,
                                            E_XCATALOG_PROP_RECORD_END_GT_OFFSET,
                                            &(ext_info.INFO.boundary_info.end_position_in_ms));
                }

                if(stat == X_OK && ext_info.INFO.boundary_info.end_position_in_ms == XDURATION_MAX)
                {
                    stat = XCATALOG_GetPropNumber(
                                            cat_handle,
                                            prog_handle,
                                            E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,
                                            &(ext_info.INFO.boundary_info.end_position_in_ms));
                }

                XDEBUG_LOW_REPORT_2(
                            0u,
                            "New boundary is set to current streaming (%d:%d)",
                            ext_info.INFO.boundary_info.start_position_in_ms,
                            ext_info.INFO.boundary_info.end_position_in_ms);

                XMW_SetXconnExtendedInfo(
                                RBstreamingSession[i].xcon,
                                PB_FILE_VIRTUAL_BOUNDARY_INFO,
                                &ext_info);

                RBstreamingSession[i].is_growing = XFALSE;
                /* In case of recording content streaming, if the record has ended, notify that the content is not growing*/
                ext_info.INFO.growing_status = XFALSE;
                XMW_SetXconnExtendedInfo(
                                RBstreamingSession[i].xcon,
                                EXT_INFO_GROWING_STATUS,
                                &ext_info);

                /*CD was in recording content streamig case; Now the content which was being streamed has been fully
                recorded; change the access mode to playback since we no longer want the record fucnitonlity
                of RB*/
                RB_SetAccessMode(RBstreamingSession[i].rb_handle, XPVR_RB_ACCESS_MODE_PLAYBACK);
            }
        }
    }
    return stat;
}

PRVFUNC XSTATUS RBStreamingNotifyBaseOffset(RB_HANDLE rb_handle)
{
    XDEBUG_DEFINE_FUNC("RBStreamingNotifyBaseOffset")
    XSTATUS stat=X_OK;
    int i=0;
    XLONG last_cut_point;
    XCONN_EXT_INFO extended_info={0};
    for (i=0; i < RBSTREAMING_MAX_SESSIONS; i++)
    {
        /* If the Xconnection matches ... */
        if (RBstreamingSession[i].IsInUse &&
            (UPPER_16(RBstreamingSession[i].rb_handle)== UPPER_16(rb_handle)))
        {
            if(RBstreamingSession[i].is_baseoffset_info_sent==XFALSE &&
                RBstreamingSession[i].partial_streaming_prog_id==XPROGRAM_ID_ILLEGAL)
            {
                RbGetLastCutPosition(
                            RBstreamingSession[i].rb_handle,
                            &last_cut_point );

                extended_info.INFO.start_offset_info.start_offset = last_cut_point/1000;

                XDEBUG_LOW_REPORT_1 (
                    0u,
                    "sending EXT_INFO_START_OFFSET_INFO (%d) to CD",
                    extended_info.INFO.start_offset_info.start_offset );

                XMW_SetXconnExtendedInfo(
                        RBstreamingSession[i].xcon,
                        EXT_INFO_START_OFFSET_INFO,
                        &extended_info);

                RBstreamingSession[i].is_baseoffset_info_sent = XTRUE;
            }
        }
    }
    return stat;
}

PRVFUNC XSTATUS RBStreamingNotifySplitOccurred(RB_HANDLE rb_handle)
{
    XDEBUG_DEFINE_FUNC("RBStreamingNotifySplitOccurred")
    XSTATUS stat=X_OK;
    int i=0;
    XCONN_EXT_INFO extended_info={0};
    for (i=0; i < RBSTREAMING_MAX_SESSIONS; i++)
    {
        /* If the Xconnection matches ... */
        if (RBstreamingSession[i].IsInUse &&
            (UPPER_16(RBstreamingSession[i].rb_handle)== UPPER_16(rb_handle)))
        {
            if(RBstreamingSession[i].partial_streaming_prog_id==XPROGRAM_ID_ILLEGAL)
            {
                XDEBUG_LOW_REPORT_0 (
                    0u,
                    "sending EXT_INFO_SPLIT_OCCURRED to CD");
                /*
                 * During live streaming, when split occurs, STB will send the growing status as "not-growing" to the clients.
                 * STB will not send EOF in this case because, sending EOF will result in closing the recording-xconn
                 * which will clear the splitted file and as a result, none of the clients will be able to access the
                 * splitted file.
                 * So the recording-xconn (on which split has happened) will remain intact as long as any of the clients
                 * is accessing the splitted file.
                 * The last client which leaves the splitted RB will trigger cleanup of this recording-xconn
                 */
                extended_info.INFO.growing_status = XFALSE;
                XMW_SetXconnExtendedInfo(
                        RBstreamingSession[i].xcon,
                        EXT_INFO_GROWING_STATUS,
                        &extended_info);
                XMW_SetXconnExtendedInfo(
                        RBstreamingSession[i].xcon,
                        EXT_INFO_SPLIT_OCCURRED,
                        &extended_info);
            }
        }
    }
    return stat;
}


PRVFUNC XSTATUS RBHandleRBEvent (_in_ E_PSC_EVENT event,
               _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("RBHandleRBEvent")
    XSTATUS stat=X_OK;
    int i=0;
    RBSTREAMING_SESSION *prbstreaming_session;
    XCDATA xcdata_src;
    XLONG          last_cut_point;
    XCONN_EXT_INFO  extended_info={0};

    for (i=0; i < RBSTREAMING_MAX_SESSIONS; i++)
    {
        /* If the Xconnection matches ... */
        if (RBstreamingSession[i].IsInUse &&
            (UPPER_16(RBstreamingSession[i].rb_handle)== UPPER_16(pEventData ->rb_data.rb_handle)))
        {
            prbstreaming_session = &(RBstreamingSession[i]);

            switch (event)
            {
                case E_PSC_EVENT_RB_STARTED:

                XDEBUG_LOW_REPORT_1 (0u, "Received E_PSC_EVENT_RB_STARTED for RB %d", prbstreaming_session->rb_handle);

                stat = RbGetPlayFileName(
                            prbstreaming_session->rb_handle,
                            (XUCHAR*)prbstreaming_session->file_name);

                stat = RbGetFullFileName(
                            prbstreaming_session->rb_handle,
                            (XUCHAR*)prbstreaming_session->file_name,
                            (XUCHAR*)prbstreaming_session->full_file_name);

                XDEBUG_LOW_REPORT_2(0u, "File name:%s, full file name:[%s]",
                    prbstreaming_session->file_name,
                    prbstreaming_session->full_file_name);

                xcdata_src.data   = (XUCHAR*)prbstreaming_session ->full_file_name;
                xcdata_src.length = strlen((char *)(prbstreaming_session ->full_file_name));

                /* Create the source locator based on the file name. */
                if (stat==X_OK)
                {
                        stat = XMW_LOCATOR_MakeFile (XCDATA_MakeConst(&xcdata_src),
                            XFILE_OPEN_MODE_LINEAR_APPEND, &prbstreaming_session->ContentStreamingSrc);
                }

                    /*
                     * When there is signal loss and if live streaming is requested, STB should throw
                     * 502 bad gateway irrespective of whether RB is running or not in the required source.
                     *
                     * So in case of live streaming, if RB_Start() has posted E_PSC_EVENT_RB_STARTED
                     * with warning reason as E_XREC_WARN_REASON_TUNE_FAILED, we must stop the
                     * streaming session.
                     *
                     * This warning is ignored in case of recording content streaming.
                     */
#if 0
                    if(prbstreaming_session->is_partial_streaming == XFALSE)
                    {
                        if(pEventData ->rb_data.reason == E_XREC_WARN_REASON_TUNE_FAILED)
                        {
                            prbstreaming_session->player_reason = Pvr_convertUplayerErrorResult(pEventData ->rb_data.reason);
                            XDEBUG_LOW_REPORT_1 (0u, "Received E_PSC_EVENT_RB_STARTED with E_XREC_WARN_REASON_TUNE_FAILED\
                                for live streaming session with RB handle: %d.", prbstreaming_session->rb_handle );
                            RBstreamingFSMInput(prbstreaming_session,E_RBSTREAMING_INP_SIGNALLOSS,XTRUE);
                        }
                        else
                        {
                            RBstreamingFSMInput(prbstreaming_session,E_RBSTREAMING_INP_RB_STARTED,XTRUE);
                        }
                    }
                    else
                    {
#endif
                        RBstreamingFSMInput(prbstreaming_session,E_RBSTREAMING_INP_RB_STARTED,XTRUE);
#if 0
                    }
#endif
                    break;
                case E_PSC_EVENT_RB_STOPPED:
                    if(RBstreamingSession[i].rb_handle!=pEventData ->rb_data.rb_handle)
                    {
                        break;
                    }
                XDEBUG_LOW_REPORT_1 (0u, "Received E_PSC_EVENT_RB_STOPPED for RB %d", prbstreaming_session->rb_handle );
                RBstreamingFSMInput(prbstreaming_session,E_RBSTREAMING_INP_RB_STOPPED,XTRUE);
                    break;
                case E_PSC_EVENT_RB_START_WARNING:
                     prbstreaming_session->player_reason = Pvr_convertUplayerErrorResult(pEventData ->rb_data.reason);
                    XDEBUG_LOW_REPORT_2 (0u, "Received E_PSC_EVENT_RB_START_WARNING for RB %d reason %d",
                        prbstreaming_session->rb_handle , pEventData ->rb_data.reason);
                    RBstreamingFSMInput(prbstreaming_session,E_RBSTREAMING_INP_FATAL,XTRUE);
                    break;
               case E_PSC_EVENT_RB_PLAY_WARNING:
                    prbstreaming_session->player_reason = Pvr_convertUplayerErrorResult(pEventData ->rb_data.reason);
                    XDEBUG_LOW_REPORT_2 (
                        0u,
                        "Received E_PSC_EVENT_RB_PLAY_WARNING for RB %d reason %d",
                        prbstreaming_session->rb_handle , pEventData ->rb_data.reason);
#if 0

                        if(pEventData ->rb_data.reason==E_XREC_WARN_REASON_TUNE_FAILED)
                        {
                            RBstreamingFSMInput(prbstreaming_session,E_RBSTREAMING_INP_SIGNALLOSS,XTRUE);
                        }
                        else if(pEventData ->rb_data.reason==E_XREC_WARN_DRM_CA_DESCRAMBLING_NOT_ALLOWED)
                        {
                            RBstreamingFSMInput(prbstreaming_session,E_RBSTREAMING_INP_RECORD_WARNING,XTRUE);
                            /* For certain scenarios like card unpairing and service unauthorisation, if we get warning on record xcon, we must treat it as fatal for
                                streaming xcon and handle it accordingly*/
                        }
                        else
                        {
#endif
                            RBstreamingFSMInput(prbstreaming_session,E_RBSTREAMING_INP_FATAL,XTRUE);
#if 0
                        }
#endif
                     break;

                case E_PSC_EVENT_SPLIT_OCCURRED:

                    XDEBUG_LOW_REPORT_0(0u, "Received E_PSC_EVENT_SPLIT_OCCURRED notification" );
                    RBStreamingNotifySplitOccurred(pEventData ->rb_data.rb_handle);

                    break;

                default :
                break;
            }
        }
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBstreamingHandleXconnChanged(_in_ E_PSC_EVENT event,
                                       _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("RBstreamingHandleXconnChanged")

    XSTATUS                 stat = X_OK;
    int                     i = 0;
    RBSTREAMING_SESSION     *rbstreaming_session    = XNULL;

    XDEBUG_LOW_REPORT_1 ( 0u, "Review buffer streaming module received event:%d", event );

    for (i=0; i < RBSTREAMING_MAX_SESSIONS; i++) {

        /* If the Xconnection matches ... */
        if (RBstreamingSession[i].IsInUse &&
            (RBstreamingSession[i].xcon == pEventData ->xcon_data.xcon)) {

            rbstreaming_session = &(RBstreamingSession[i]);

            XDEBUG_LOW_REPORT_1 (0u, "Review buffer streaming session index %d received the event", i );

            switch (event) {

                case E_PSC_EVENT_XCON_RBSTREAMING_CREATED:
                {
                    XDEBUG_LOW_REPORT_1 (0u, "posting CONFIGURED event to FSM of RB streaming session %d", rbstreaming_session );
                    stat = RBstreamingFSMInput (rbstreaming_session, E_RBSTREAMING_INP_PLAY_CONFIGURED, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_RBSTREAMING_DESTROYED:
                {
                    XDEBUG_LOW_REPORT_1 (0u, "posting RELEASED event to FSM of RB streaming session %d", rbstreaming_session );
                    stat = RBstreamingFSMInput (rbstreaming_session, E_RBSTREAMING_INP_PLAY_RELEASED, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_RBSTREAMING_START:
                {
                    XDEBUG_LOW_REPORT_1 (0u, "posting RUNNING event to FSM of RB streaming session %d", rbstreaming_session );
                    stat = RBstreamingFSMInput (rbstreaming_session, E_RBSTREAMING_INP_RUNNING, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_RBSTREAMING_STOPPED:
                {
                    XDEBUG_LOW_REPORT_1 (0u, "posting STOPPED event to FSM of RB streaming session %d", rbstreaming_session );
                    stat = RBstreamingFSMInput (rbstreaming_session, E_RBSTREAMING_INP_PLAY_STOPPED, XTRUE);
                }
                break;

                case E_PSC_EVENT_XCON_RBSTREAMING_WARNING:
                case E_PSC_EVENT_XCON_RBSTREAMING_ERROR:
                {
                    /*This error will be ignored , Same error will be proppogated the RB module ,
                        Action will taken once same will be propogated through RB */
                    rbstreaming_session->player_reason = (PLAYER_ERROR_REASON)pEventData ->xcon_data.extra;
                    stat = RBstreamingFSMInput (rbstreaming_session, E_RBSTREAMING_INP_FATAL, XTRUE);
                    XDEBUG_LOW_REPORT_2 (0u, "Posting error INP_FATAL to RB streaming fsm %d "
                        "pEventData->xcon_data.extra:%d",
                         rbstreaming_session,
                         pEventData->xcon_data.extra);
                }
                break;

                default:
                    break;

            } /* switch */
            break;
        }
    }

    XDEBUG_HIGH_REPORT_4(0u,"xcon: %d, event:%d, extra:%d, stat:%d \n",
            pEventData ->xcon_data.xcon, event, pEventData ->xcon_data.extra, stat);

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBstreamingSendMessage(_in_  XMSG *pMsg)
{
    XDEBUG_DEFINE_FUNC("RBstreamingSendMessage")

    XSTATUS stat = X_OK;

    /* Add general fields used for all the messages of the transcode module. */
    pMsg -> XCLASS = PSC_MSG_CLASS;

    /* send the message */
    if (stat == X_OK) {
        stat = XTV_SendMessage (pMsg);
    }

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS RBstreaming_ReceiveMsg (_in_  XMSG *msg)
{
    XDEBUG_DEFINE_FUNC("RBstreaming_ReceiveMsg")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;
    RBSTREAMING_SESSION *this = XNULL; /* Transcode session to receive the message */

    /* lock the content streaming module data */
    RBS_LOCK();

    this = (RBSTREAMING_SESSION *)msg ->RBSTREAMING_INSTANCE_HANDLE;

    /* Dispatch the message to the appropriate handler. */
    if (stat == X_OK)
    {
        switch (msg ->RBSTREAMING_MSG_TYPE)
        {
            case E_RBSTREAMING_MSG_TYPE_FSM:
                stat = RBstreamingFSMInput (this, msg ->RBSTREAMING_MSG_FSM_INPUT, XFALSE);
                break;
            default:
                XDEBUG_ASSERT_ZERO ("Unknown message type");
                break;
        }
    }

    RBS_UNLOCK();

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBstreamingFSMInput(    _in_ RBSTREAMING_SESSION * this,
                                    _in_ E_RBSTREAMING_INPUT fsm_input,
                                    _in_ XBOOL is_async)

{
    XDEBUG_DEFINE_FUNC("RBstreamingFSMInput")

    XSTATUS stat = X_OK;
    XMSG msg;     /* message to be sent in case of asynchronous handling */

    if (is_async == XTRUE) {
        /* send message to handle state transitions */
        msg.RBSTREAMING_MSG_TYPE = E_RBSTREAMING_MSG_TYPE_FSM;
        msg.RBSTREAMING_INSTANCE_HANDLE = this;
        msg.RBSTREAMING_MSG_FSM_INPUT = fsm_input;
        stat = RBstreamingSendMessage (&msg);
    } else {
        /* Process the input by the FSM immediately. */
        stat = FSM_Input( this->fsm, (XUSHORT)fsm_input );
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
void RBstreamingCreateRCMJob (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingCreateRCMJob")
    XSTATUS stat = X_OK;

    stat = PSC_RCM_CreateRBStreamingJob(
                        &(this->RBRecSrc),
                        &(this->Dest),
                        XSATELLITE_FRONTEND,
                        &(this->job_handle));

    if((stat==X_OK)&&(PSC_RCM_JOB_HANDLE_ILLEGAL!=this->job_handle))
    {
    XDEBUG_LOW_REPORT_0 ( 0u, "Moving to next step (Acquire resources)" );
    RBstreamingFSMInput (this, E_RBSTREAMING_INP_RCM_ACQUIRE_RESOURCES, XTRUE);
}
    else
    {
        XDEBUG_LOW_REPORT_1 ( 0u, "Failed to create RCM job stat:%d", stat  );
        RBstreamingFSMInput (this, E_RBSTREAMING_INP_FATAL, XTRUE);
    }

}

/*----------------------------------------------------------------------------*/
void RBstreamingAllocateResources (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingAllocateResources")

    XSTATUS                             stat = X_OK;
    XCONNID                             conn_id;
    RCM_RESOURCE_USES_ASSIGNMENT_SET    rcm_resource_assignment = { 0 };
    RCM_JOB_FAIL_REASON_INFO            rcm_failure_info = { 0 };
    RCM_ASSIGNMENT_REQUEST_STATUS       rcm_result = E_RCM_ASSIGNMENT_REQUEST_STATUS_UNDEF;

    stat = RCM_AssignJobResources(
                        this->job_handle,
                        &rcm_resource_assignment,
                        &rcm_result,
                        &rcm_failure_info );

    if(stat==XSTATUS_OK)
    {
        if(E_RCM_ASSIGNMENT_REQUEST_STATUS_SUCCESS==rcm_result)
        {
            XDEBUG_LOW_REPORT_0 ( 0u, "Allocated resource for RB streaming so moving to next step");
            RBstreamingFSMInput (this, E_RBSTREAMING_INP_RCM_RESOURCES_ACQUIRED, XTRUE);
        }
        else if(E_RCM_ASSIGNMENT_REQUEST_STATUS_PENDING==rcm_result)
        {
            XDEBUG_LOW_REPORT_0 (0u, "Resources can be allocated, but not immediately. Need to wait until RCM sends retry notification" );
            RBstreamingFSMInput ( this, E_RBSTREAMING_INP_WAIT_FOR_RCM_RETRY, XTRUE);
        }
        RCM_JobGetConId(this->job_handle, &conn_id);
        XDEBUG_LOW_REPORT_2 (0u, "conn_id:%d rcm_result:%d", conn_id, rcm_result );
    }
    else
    {
        XDEBUG_LOW_REPORT_1 ( 0u, "Failed to allocate resource stat:%d", stat );
        XDEBUG_ASSERT_ZERO ("Failed to allocate resource");
    }
}

/*----------------------------------------------------------------------------*/
void RBstreamingStartingRB (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingStartingRB")
    XSTATUS     stat = X_OK;
    XSTATUS     pbag_stat = X_OK;
    PBAG_HANDLE hRbPbag;
    XPVR_RB_CONFIG  RbConfig;
    XCHAR       src_locator_string[50];

    RB_GetDefaultRBConfigValues(&RbConfig);

    RbConfig.ClientProfile = XPVR_RB_CLIENT_PROFILE_CD;

    /*recording content streaming*/
    if(this->is_partial_streaming)
    {
        /*the content is still growing; need record till content is recorded*/
        if(this->is_growing)
        {
            RbConfig.rb_access_mode = XPVR_RB_ACCESS_MODE_RECORD_AND_PLAYBACK;
        }
        else
        {
            /*the content is already recorded; dont need the active record conenction in thsi case*/
            RbConfig.rb_access_mode = XPVR_RB_ACCESS_MODE_PLAYBACK;
        }
    }
    else
    {
        /*live streaming; always need an active record*/
        RbConfig.rb_access_mode = XPVR_RB_ACCESS_MODE_RECORD_AND_PLAYBACK;
    }

    /* call RB module to start */
    if (stat == X_OK)
    {
        pbag_stat = Rb_Pbag_CreateFromRbConfig( &hRbPbag, &RbConfig);
        stat = pbag_stat;
    }

    XDEBUG_LOW_REPORT_1 (0u, "Calling RB_StartCD", stat);
    if(stat==X_OK)
    {
        TYPE2STR_Xlocator(&this->RBRecSrc, src_locator_string);

        XDEBUG_LOW_REPORT_1 (
                    0u,
                    "Starting RB on event:%s",
                    src_locator_string);

        stat = RB_Start(
                    &this->RBRecSrc,
                    &this->Dest,
                    hRbPbag,
                    &this->rb_handle);

        if(stat==RB_ERR_NOT_FOUND)
        {
            XDEBUG_LOW_REPORT_0(0u, "No free RB instance found" );
            /* Retainer session should not be stopped if the session is already used by Follow Me
               To Do: it can be stopped when session is only used by audio/subtitle change */
#if 0
            RBRetainerFindBySourceLocator(
                            &this->RBRecSrc,
                            RBRETAINER_OPERATION_TYPE_AUDIO_SUBTITLE_RESOLUTION_CHANGE,
                            &pHandle );

            if(pHandle!=PLAYER_INVALID_SESSION_HANDLE)
            {
                XDEBUG_LOW_REPORT_1(
                            0u,
                            "valid player session handle exists %d. Issuing stop",
                            pHandle );
                RBRetainerStop(pHandle, PLAYER_STOP_MODE_DEFAULT, 0);

                RBstreamingFSMInput (this, E_RBSTREAMING_INP_WAIT_FOR_FREE_SLOT, XTRUE );

                stat=X_OK;
            }
#endif
        }

        if(stat!=OK)
        {
            if((stat==RB_ERR_CANT_SHARE) && (this->retry_count < MAX_STREAMING_RETRIES))
            {
                this->retry_count++;
                RBstreamingFSMInput (this, E_RBSTREAMING_INP_WAIT_FOR_RETRY, XTRUE );
            }
            else
            {
                RBstreamingFSMInput (this, E_RBSTREAMING_INP_NONE, XTRUE );
                XDEBUG_LOW_REPORT_1 (0u, "stat = %d.. posting E_RBSTREAMING_INP_NONE",stat);
            }
        }

        if( X_OK == pbag_stat )
        {
            pbag_stat = Rb_Pbag_Destroy( hRbPbag );
        }
    }

    if(stat==X_OK)
    {
        this->PlayStartOffset = TIME_GAP_TO_START_STREAMING_IN_MS;
    }
}

XSTATUS RBStreamingRetryTimerCB(ALARM_REL *pTimer)
{
    XDEBUG_DEFINE_FUNC("RBStreamingRetryTimerCB")
    RBSTREAMING_SESSION *this;
    this = pTimer ->userdata;
    ALARM_ClearREL(&this->timer);
    XDEBUG_LOW_REPORT_0 (0u, "Timer notification arrived" );
    RBstreamingFSMInput (this, E_RBSTREAMING_INP_TIMERCB, XTRUE );
    return X_OK;
}

XSTATUS RBStreamingTimerCB(ALARM_REL *pTimer)
{
    XDEBUG_DEFINE_FUNC("RBStreamingTimerCB")

    RBSTREAMING_SESSION *this;

    this = pTimer ->userdata;

    XDEBUG_LOW_REPORT_2 (0u, "GET_FOLLOWME:Timer notification arrived rb_retainer_config_param.type:%d con_id:%d",this->rb_retainer_config_param.type,this->con_id);

    RBstreamingFSMInput (this, E_RBSTREAMING_INP_TIMERCB, XTRUE );
    return X_OK;
}

void RBstreamingHandleWaitForFreeSlot (RBSTREAMING_SESSION  *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingHandleWaitForFreeSlot")

    return;
}

void RBstreamingConfiguringRetryTimer(RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingConfiguringRetryTimer")
    XSTATUS stat=X_OK;
    XDEBUG_LOW_REPORT_0 (0u, "RB start notification arrive. So setting timer" );
    this->timer.timer_proc = (ALARM_REL_PROC)RBStreamingRetryTimerCB;
    this->timer.userdata = this;
    this->timer.milli = TIME_GAP_TO_RETRY_STREAMING_IN_MS;
    stat = ALARM_SetREL(&this->timer);
    if(stat!=OK)
    {
        RBstreamingFSMInput (this, E_RBSTREAMING_INP_TIMERCB, XTRUE );
    }
}

void RBstreamingConfiguringTimer(RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingConfiguringTimer")

    XSTATUS stat=X_OK;
    PLAYER_SESSION_HANDLE   pHandle=PLAYER_INVALID_SESSION_HANDLE;

    if(this->rb_retainer_config_param.type == PLAYER_RB_RETAINER_CONFIG_PARAM_TYPE_AUDIO_SUBTITLE_CHANGE)
    {
        XDEBUG_LOW_REPORT_0(0u, "GET_FOLLOWME type:AUDIO_SUBTITLE_CHANGE");

        RBRetainerFindBySourceLocator(
                        &this->RBRecSrc,
                        RBRETAINER_OPERATION_TYPE_AUDIO_SUBTITLE_RESOLUTION_CHANGE,
                        &pHandle );

        if(pHandle!=PLAYER_INVALID_SESSION_HANDLE)
        {
            XDEBUG_LOW_REPORT_0(0u, "GET_FOLLOWME RB retaining module exists already! RBRetainerStop.." );
            /* Retainer session should not be stopped if the session is already used by Follow Me
            it can be stopped when session is only used by audio/subtitle change */
            RBRetainerStop(pHandle, PLAYER_STOP_MODE_DEFAULT, 0);
        }
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u, "GET_FOLLOWME type:%d",this->rb_retainer_config_param.type );
    }

    XDEBUG_LOW_REPORT_0 (0u, "RB start notification arrive. So setting timer" );

    this->timer.timer_proc = (ALARM_REL_PROC)RBStreamingTimerCB;
    this->timer.userdata = this;
    this->timer.milli = this->PlayStartOffset;

    stat = ALARM_SetREL(&this->timer);

    if(stat!=OK)
    {
        RBstreamingFSMInput (this, E_RBSTREAMING_INP_TIMERCB, XTRUE );
    }
}

void RBstreamingWaitForRCMRetry (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingWaitForRCMRetry")
    XSTATUS     stat = X_OK;

    PLAYER_Notify(this, this ->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_START_SUSPENDED, 0 );

    XDEBUG_LOW_REPORT_1 (0u, "Wait for RCM's retry instruction for job:%d", this->job_handle);
}


/*----------------------------------------------------------------------------*/
void RBstreamingConfiguring(RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingConfiguring")
    XSTATUS     stat = X_OK;
    XDATA       temp_data;

    this->con_id = E_XCONNID_CONTENT_STREAMING;

    temp_data.data = (XUCHAR*)&this->event_locator;
    temp_data.length = sizeof(XLOCATOR_EVENT);

    ALARM_ClearABS(&this->timer);

    XDEBUG_LOW_REPORT_4 (0u, "<PARTIALSTREAMING> Calling PANEL_CstreamingConfigure stat:%d is_partial_streaming:%d boundary(%d,%d)", stat, this->is_partial_streaming, this->start_offset_in_ms, this->end_offset_in_ms );

#if 0
    stat = PANEL_CstreamingConfigure(
                            this->con_id,
                            &this->ContentStreamingSrc,
                            &this->Dest,
                            &this->xcon,
                            this->is_partial_streaming,
                            this->start_offset_in_ms,
                            this->end_offset_in_ms,
                            this->is_growing);
#else
stat = PANEL_PlayHttpConfigure(
                        E_XCONNID_PLAY_TO_VERTICAL,
                        &this->ContentStreamingSrc,
                        &this->Dest,
                        &this->xcon,
                        XFALSE,
                        XDURATION_MAX,
                        XDURATION_MAX,
                        XFALSE );
#endif


    XDEBUG_LOW_REPORT_2 (0u, "<PARTIALSTREAMING> stat:%d xcon:%d", stat, this->xcon );

    if((stat==XSTATUS_OK)||(stat==XSTATUS_ASYNCHRONOUS))
    {
        RbSetPlayParams( this->rb_handle, this->xcon, this);
        /* Need to wait until callback comes from core */
        XDEBUG_LOW_REPORT_1 (0u, "RB streaming configured xcon:%d", this->xcon );
    }
    else
    {
        XDEBUG_LOW_REPORT_1 (0u, "Posting FATAL notification to unified player from RB streaming session %d", this );
        PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, 0);
        RBstreamingFSMInput (this, E_RBSTREAMING_INP_FATAL, XTRUE );
    }
}


/*----------------------------------------------------------------------------*/
void RBstreamingRunXcon (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingRunXcon")
    XSTATUS     stat = X_OK;
    XCONNECTION RecXCon;
    XDURATION   RBFileDuration;
    XCHAR       RBFileName[XFILE_NAME_MAX_LEN];

    XDEBUG_LOW_REPORT_2 (0u, "this:%d Calling panel to run xcon:%d", this, this->xcon );

    if(this->is_partial_streaming==XTRUE)
    {
        this->initial_play_position = this->start_offset_in_ms+1000;
        stat = PANEL_CstreamingSetPosition(this->xcon, this->start_offset_in_ms+1000);
    }
    if (stat==X_OK)
    {
        stat = PANEL_AllowRun (this->xcon);
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

    if((stat==X_OK)||(stat==XSTATUS_ASYNCHRONOUS))

    {
        (void)XMW_HNSMS_NotifyTransportState(this->hnsmsSessionHdl,HNSMS_TRANSPORT_STATE_STARTED);
        /* No handling is requried. Wait for core's callback for run request and stay in STARTING state */
        XDEBUG_LOW_REPORT_0 (0u, "CORE returns ASYNCHRONOUS so Move to starting state");
    }
    else
    {
        XDEBUG_LOW_REPORT_0 (0u, "CORE returns ERROR. Move to free xcon and termination process");
        PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, 0);
        RBstreamingFSMInput (this, E_RBSTREAMING_INP_FATAL, XTRUE );
    }
}

/*----------------------------------------------------------------------------*/
void RBstreamingHandleRunning (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingHandleRunning")

    XSTATUS     stat = X_OK;
    XRECORD_REASON  reason;
    XDEBUG_LOW_REPORT_2 (0u, "RB streaming started running this:%d this->xcon:%d", this, this->xcon );

    PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_RUNNING, 0);

    (void)XMW_HNSMS_NotifyTransportState(this->hnsmsSessionHdl,HNSMS_TRANSPORT_STATE_PLAYING);
    this->playback_started = XTRUE;
    stat = RB_GetProgram( this->rb_handle, &this->prog_id);

    XDEBUG_LOW_REPORT_3 (0u, "rb_handle:%d prog_id:%d stat:%d", this->rb_handle, this->prog_id, stat );
    stat = RBStreamingNotifyBaseOffset(this->rb_handle);
    if (stat == X_OK)
    {
        stat = RB_GetRecordReason(this->rb_handle,&reason);
    }

    if ( reason == E_XREC_WARN_REASON_TUNE_FAILED)
    {
       RBstreamingFSMInput (this, E_RBSTREAMING_INP_SIGNALLOSS, XTRUE );
    }

}

/*----------------------------------------------------------------------------*/

void RBstreamingHandleRbStartedOnRun (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingHandleRbStartedOnRun")
    XCONN_EXT_INFO  xconn_ext_info;
    /* Notify signal status only in case of live streaming*/
    if(this->partial_streaming_prog_id==XPROGRAM_ID_ILLEGAL)
    {
        xconn_ext_info.INFO.signal_info = XCONN_SIGNAL_GAIN;
        XDEBUG_LOW_REPORT_2(0u, "xcon:%d signal_info: %d", this->xcon, xconn_ext_info.INFO.signal_info);
        XMW_SetXconnExtendedInfo(
                                    this->xcon,
                                    SIGNAL_STATUS_INFO,
                                    &xconn_ext_info);
    }
}

/*----------------------------------------------------------------------------*/

void RBstreamingHandleWarningOnRun (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingHandleWarningOnRun")
    XCONN_EXT_INFO  xconn_ext_info;
    /* Notify signal status only in case of live streaming*/
    if(this->partial_streaming_prog_id==XPROGRAM_ID_ILLEGAL)
    {
        xconn_ext_info.INFO.signal_info = XCONN_SIGNAL_LOSS;
        XDEBUG_LOW_REPORT_2(0u, "xcon:%d signal_info: %d", this->xcon, xconn_ext_info.INFO.signal_info);
        XMW_SetXconnExtendedInfo(
                                    this->xcon,
                                    SIGNAL_STATUS_INFO,
                                    &xconn_ext_info);
    }
}

/*----------------------------------------------------------------------------*/

void RBstreamingStoppingPlay (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingStoppingPlay")
    XSTATUS     stat = X_OK;

    XDEBUG_LOW_REPORT_1 (0u, "this:%d. Notifying PLAYER_EVENT_STATE_CHANGEd to Engine for STATE_STOPPING", this );

    PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, this->stop_error);

#if 0
    stat = PANEL_StopCstreaming(this->xcon, this->stop_mode, this->stop_error);
#else
    stat = PANEL_StopPlayHttp(this->xcon, this->stop_mode, this->stop_error);
#endif

    XDEBUG_LOW_REPORT_4 (0u, "called panel to stop xcon:%d stop_mode:%d stop_error:%d stat:%d", this->xcon, this->stop_mode, this->stop_error, stat );
    if((stat==XSTATUS_OK)||(stat==XSTATUS_ASYNCHRONOUS))
    {
        /* No handling is required. Wait until core's callback */
    }
    else
    {
        /* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
    }
}


/*----------------------------------------------------------------------------*/
void RBstreamingHandleFatalError (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingHandleFatalError")
    XSTATUS     stat = X_OK;

        ALARM_ClearABS(&this->timer);
    PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, this->player_reason);

    if((stat==XSTATUS_OK)||(stat==XSTATUS_ASYNCHRONOUS))
    {
        /* No handling is required. Wait until core's callback */
    }
    else
    {
        /* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
    }

}

/*----------------------------------------------------------------------------*/
void RBstreamingHandleRecordWarning (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingHandleRecordWarning")
    XSTATUS     stat = X_OK;

    ALARM_ClearABS(&this->timer);
    PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_NOTIFY_WARNING, this->player_reason, 0);

    if((stat==XSTATUS_OK)||(stat==XSTATUS_ASYNCHRONOUS))
    {
        /* No handling is required. Wait until core's callback */
    }
    else
    {
        /* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
    }

}

/*----------------------------------------------------------------------------*/

void RBstreamingHandleRBStartWarning (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingHandleRBStartWarning")
    XSTATUS     stat = X_OK;

        ALARM_ClearABS(&this->timer);
    PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, this->player_reason);

    if((stat==XSTATUS_OK)||(stat==XSTATUS_ASYNCHRONOUS))
    {
        /* No handling is required. Wait until core's callback */
    }
    else
    {
        /* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
    }

}

/*----------------------------------------------------------------------------*/
void RBstreamingReleasing  (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingReleasing")
    XSTATUS     stat = X_OK;

    XDEBUG_LOW_REPORT_1 (0u, "this:%d Notifying UPLAYER STATE_CHANGED state:STOPPING", this );

    PLAYER_Notify(this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, 0);

    if (this ->xcon != XCONNECTION_INVALID)
    {
#if 0
        stat = PANEL_CstreamingAllowRelease(this ->xcon, this->stop_error);
#else
        stat = PANEL_PlayHttpAllowRelease(this->xcon, this->stop_error);
#endif
        XDEBUG_LOW_REPORT_2 (0u, "Calling panel to release xcon:%d status %d", this->xcon , stat);
    }

    if(stat==XSTATUS_OK)
    {
        /* No handling is required. Wait until core's callback */
        /* RBstreamingFSMInput (this, E_RBSTREAMING_INP_RELEASED, XTRUE ); */
    }
    else if (stat==XSTATUS_ASYNCHRONOUS)
    {
        /* No handling is required. Wait until core's callback */
    }
    else
    {
        /* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
    }
}


void RBstreamingReleasingOnStopPlay(RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingReleasingOnStopPlay")
    XSTATUS     stat = X_OK;

    if (this ->xcon != XCONNECTION_INVALID)
    {
    stat = PANEL_AllowRelease(this ->xcon);
        XDEBUG_LOW_REPORT_2 (0u, "Calling panel to release xcon:%d status %d", this->xcon , stat);
    }

    if(stat==XSTATUS_OK)
    {
        /* No handling is required. Wait until core's callback */
        /* RBstreamingFSMInput (this, E_RBSTREAMING_INP_RELEASED, XTRUE ); */
    }
    else if (stat==XSTATUS_ASYNCHRONOUS)
    {
        /* No handling is required. Wait until core's callback */
    }
    else
    {
        /* Fatal. Don't have answer how to handle it. Expecting it won't happen at all */
    }
}

/*----------------------------------------------------------------------------*/
void RBstreamingCleanup (RBSTREAMING_SESSION *this )
{
    XDEBUG_DEFINE_FUNC("RBstreamingCleanup")
    XPVR_RB_HANDLE  rbHandle;

    XDEBUG_LOW_REPORT_1 (0u, "Cleaning the RB %d", this->rb_handle );

    RB_GetPvrRbHandle(this->rb_handle, &rbHandle );
#if 0
    XPVR_RB_CleanupReviewBuffer(rbHandle);
#else
    RbcleanupRBfile( this->rb_handle, XTRUE);
#endif

    RBstreamingFSMInput (this, E_RBSTREAMING_INP_NONE, XTRUE );

}

void RBstreamingNone (RBSTREAMING_SESSION *this )
{
    XDEBUG_DEFINE_FUNC("RBstreamingNone")

    XSTATUS stat = X_OK;
    LONG unique_id = this->unique_id;
    XULONG hnsmsSessionHdl = this->hnsmsSessionHdl;

    ALARM_ClearABS(&this->timer);

    if(PSC_RCM_JOB_HANDLE_ILLEGAL!=this->job_handle)
    {
        stat = PSC_RCM_ReleaseTranscodeResources(this->job_handle,XTRUE);
        XDEBUG_HIGH_REPORT_2(0u,"PSC_RCM_ReleaseTranscodeResources, job_handle:0x%x, stat:%d \n",this->job_handle, stat);

        if(stat == X_OK)
        {
            stat = PSC_RCM_ReleaseTranscodeResources(this->job_handle,XFALSE);
            XDEBUG_HIGH_REPORT_2(0u,"PSC_RCM_ReleaseTranscodeResources, job_handle:0X%x, stat:%d \n",this->job_handle, stat);
        }

        PSC_RCM_DestroyJob(this->job_handle);
        this->job_handle = PSC_RCM_JOB_HANDLE_ILLEGAL;
    }



    RBstreamingFree(this);

    /*this enries are no longer valid; pass NULL*/
    PLAYER_Notify((PLAYER_SESSION_HANDLE)NULL, unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_NONE, 0);

    (void)XMW_HNSMS_NotifyTransportState(hnsmsSessionHdl,HNSMS_TRANSPORT_STATE_STOPPED);

    XDEBUG_LOW_REPORT_0 (0u, "RBStreaming freed" );
}

/*----------------------------------------------------------------------------*/
void RBstreamingStopRB (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingStopRB")
    XSTATUS     stat = X_OK;

    XBOOL       isValidRb = XFALSE;
    XDEBUG_LOW_REPORT_1 ( 0u, "this:%d ", this );
    PLUGIN_SESSION_START_PARAM  rb_start_param={0};
    PLAYER_SESSION_HANDLE       player_handle = PLAYER_INVALID_SESSION_HANDLE;
    stat = RBStreamingNotifyXTV(this,E_PSC_EVENT_PLAY_ENDED );

    XDEBUG_LOW_REPORT_2 (0u, "Notifying E_PSC_EVENT_PLAY_ENDED stat:%d rb_handle:%x", stat,this->rb_handle );

    stat = RbIsValidRb(this->rb_handle,&isValidRb);

    if((stat==X_OK) && ((this->rb_retainer_config_param.type == PLAYER_RB_RETAINER_CONFIG_PARAM_TYPE_FOLLOW_ME) ||
                        (this->rb_retainer_config_param.type == PLAYER_RB_RETAINER_CONFIG_PARAM_TYPE_AUDIO_SUBTITLE_CHANGE)))
    {
        XDEBUG_LOW_REPORT_1(0u, "Initiating Retain RB IsInUse:%d", this->IsInUse);

        XMW_LOCATOR_Copy(
                    &rb_start_param.start_param.rb_streaming.rb_src,
                    &this->RBRecSrc);

        if(this->rb_retainer_config_param.type == PLAYER_RB_RETAINER_CONFIG_PARAM_TYPE_AUDIO_SUBTITLE_CHANGE)
        {
            rb_start_param.start_param.rb_streaming.retain_duration = RETAIN_DURATION_DEFAULT;
            /* to do: need to assign streaming position  this is required for handling trim */
            rb_start_param.start_param.rb_streaming.follow_me_pos_in_ms = FOLLOWME_POSITION_MAX;

            /* make destination as nulllocator */
            stat = XMW_LOCATOR_MakeNull(&rb_start_param.start_param.rb_streaming.rb_dest);
        }
        else if(this->rb_retainer_config_param.type == PLAYER_RB_RETAINER_CONFIG_PARAM_TYPE_FOLLOW_ME)
        {
            rb_start_param.start_param.rb_streaming.retain_duration = RETAIN_DURATION_FOR_FOLLOW_ME;
            rb_start_param.start_param.rb_streaming.follow_me_pos_in_ms = this->rb_retainer_config_param.param.rb_retain_last_play_pos;
        }
        else
        {
            XDEBUG_LOW_REPORT_0 (0u, "Wrong this->rb_retainer_config_param.type");
        }

        XDEBUG_LOW_REPORT_2(
                    0u,
                    "RBRetainerStart: rb_retainer_config type:%d follow_me_pos_in_ms:%u",
                    this->rb_retainer_config_param.type,
                    rb_start_param.start_param.rb_streaming.follow_me_pos_in_ms );

        RBRetainerStart( &rb_start_param, &player_handle);
    }

    XDEBUG_LOW_REPORT_2 (0u, "Stoping RB  stat:%d,isValidRb=%d", stat, isValidRb );
    if ((stat==X_OK) && (isValidRb==XTRUE))
    {
        stat = RB_Stop(this->rb_handle);
    }
    else
    {
        RBstreamingFSMInput (this, E_RBSTREAMING_INP_RB_CLEANEDUP, XTRUE );
    }
    XDEBUG_LOW_REPORT_1 (0u, "Stoping RB  stat:%d", stat );
}

void RBstreamingStopRBOnWarning (RBSTREAMING_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("RBstreamingStopRBOnWarning")
    XSTATUS     stat = X_OK;
    XBOOL       isValidRb = XFALSE;
    XDEBUG_LOW_REPORT_1 ( 0u, "this:%d ", this );

    ALARM_ClearABS(&this->timer);
    stat = RbIsValidRb(this->rb_handle,&isValidRb);
    XDEBUG_LOW_REPORT_2 (0u, "Stoping RB  stat:%d,isValidRb=%d", stat, isValidRb );
    if ((stat==X_OK) && (isValidRb==XTRUE))
    {
        stat = RB_Stop(this->rb_handle);
    }
    else
    {
        RBstreamingFSMInput (this, E_RBSTREAMING_INT_ST_STOPPING_RB, XTRUE );
    }
    XDEBUG_LOW_REPORT_1 (0u, "Stoping RB  stat:%d", stat );
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS RBStreamingNotifyXTV(   _in_ RBSTREAMING_SESSION *this,
                                        _in_ E_PSC_EVENT psc_event )

/*!<
  \Description: send playback module notifications to the PSC.
  \Parameters:
        this - the playback session to which the message relates.
        psc_event - the relevant event.
        is_another_on_xcon - whether there is another playback on the same xconnection
  \Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("RBStreamingNotifyXTV")

    XSTATUS stat = X_OK;
    PSC_EVENT_DATA event_data; /* data related to the notification */

    XDEBUG_LOW_REPORT_1 (0u, "Notifying event (%d)", psc_event );

    event_data.play_record_data.xcon = this ->xcon;
    event_data.play_record_data.is_another_on_xcon = XFALSE;
    /* NOTE: On CD RB, we may not get valid program id */
    event_data.play_record_data.prog_id = this->prog_id;

    stat = XTV_Notify (psc_event, &event_data);

    XDEBUG_LOW_REPORT_3 (0u, "After notifying event %d prog_id:%d stat:%d", psc_event, this->prog_id, stat );
    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC STATUS RBstreamingConvertXstatusToPstatus(XSTATUS Xstat)
/*!<
  \Description: Converts XSTATUS to STATUS
  \Parameters:
         Xstat -XTV status.
  \Returns: STATUS.
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("TranscodeConvertXstatusToPstatus")
    STATUS Pstat = PLAYER_STATUS_OK;

    switch(Xstat)
    {
        case XSTATUS_OK:
         Pstat = PLAYER_STATUS_OK;
         break;
        case XSTATUS_ASYNCHRONOUS:
         Pstat = PLAYER_STATUS_ASYNCHRONOUS;
         break;
        case RBSTREAMING_ERR_ALREADY_RUNNING:
         Pstat = PLAYER_ERROR_ENTRY_EXISTS_ALREADY;
         break;
        case RBSTREAMING_NOT_ENTITLED:
         Pstat = PLAYER_ERROR_NOT_ENTITLED;
         break;
        default:
         Pstat = PLAYER_ERROR_UNKNOWN;
    }
    return Pstat;
}

PUBFUNC XSTATUS RBStreaming_GetInfo(
                _in_  XCONNECTION xconnection,
                _in_  XCONN_EXT_INFO_TYPE xcon_type,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XSTATUS stat = X_OK;
    RBSTREAMING_SESSION *this = XNULL;
    XUCHAR      index;
    XLOCATOR_EVENT  event_locator;
    XBOOL           valid_event_id = XFALSE;
    MW_EVENT_REF mw_evt_ref;
    XSTATUS     lock_stat = X_ERROR;

    XDEBUG_DEFINE_FUNC("RBStreaming_GetInfo")

    /* lock the transcode module data */
    RBS_LOCK();

        /* locate object according to program id */
    for (index = 0; index < RBSTREAMING_MAX_SESSIONS; index ++)
    {
        if(RBstreamingSession[index].IsInUse && (RBstreamingSession[index].xcon==xconnection))
        {
            this = &RBstreamingSession[index];
        }
    }

    if(this==NULL)
    {
        stat = XSTATUS_NO_MATCH;
    }

    if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_SOURCE_CONTENT_TYPE))
    {
        xconn_ext_info->INFO.transcode.content_type = CONTENT_TYPE_EBR;
    }

    if((stat == X_OK)&&((xconn_ext_info->INFO.transcode.trans_info_mask)&TRANSCODE_INFO_TYPE_SOURCE_CONTENT_INFO))
    {
        stat = XMW_LOCATOR_EVENT_Read(&(this->event_locator),&valid_event_id,&mw_evt_ref);
        xconn_ext_info->INFO.transcode.content_info.event_ref = mw_evt_ref;
    }

    if(this->is_partial_streaming==XTRUE)
    {
        xconn_ext_info->INFO.transcode.content_type = CONTENT_TYPE_EBR;
    }
    else
    {
        xconn_ext_info->INFO.transcode.content_type = CONTENT_TYPE_RB;
    }
    RBS_UNLOCK();
    XDEBUG_LOW_REPORT_1 (0u, "Filling extended info stat:%d", stat );
    return stat;
}

#ifdef XTVSER_FEATURE_PVR_WITH_DRM
PUBFUNC XSTATUS RBstreaming_GetLicense(
                _in_  XCONNECTION xcon,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("RBstreaming_GetLicense")
    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    XUCHAR              index = 0;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;
    RBSTREAMING_SESSION      *this;
    XUCHAR      *license = NULL;
    XUCHAR      sub_license[MAX_DRM_SUB_LICENSE_LEN];
    XBIGDATA       licenseData;
    XPROGRAM_ID         prog_id;
	SUBLICENSE_ASSIGNMENT subLicenseAssignment;
	XDATA      sublicenseData;
	META_TIME play_position;
    RBS_LOCK();
    for (index = 0; index < RBSTREAMING_MAX_SESSIONS; index ++)
    {
        if(RBstreamingSession[index].IsInUse && (RBstreamingSession[index].xcon==xcon))
        {
            this = &RBstreamingSession[index];
        }
    }

    if(this==NULL)
    {
        stat = XSTATUS_NO_MATCH;
    }

    if(stat==X_OK)
    {
        stat = PVR_GetCatalogHandle(&cat_handle);
    }

    if(stat == X_OK)
    {
        stat = RB_GetProgram( this->rb_handle, &prog_id);

        if(stat == X_OK)
        {
            stat = XCATALOG_FindById(cat_handle,&prog_handle,prog_id);
        }
    }

    XDEBUG_LOW_REPORT_2 ( 0u, "catalog handle:%d prog_handle:%d", cat_handle, prog_handle );

    if(stat == X_OK)
    {
		/*Fetch the License from License.dat from XTVFS*/
		if(NULL != (xconn_ext_info->INFO.drm_info.drm_license_blob))
		{
            license = xcalloc(sizeof(XUCHAR),MAX_DRM_LICENSE_LEN);
            if(license != NULL)
            {
            	licenseData.data = license;
				licenseData.length = MAX_DRM_LICENSE_LEN;
				stat = XPVR_GetLicenseData(cat_handle, prog_handle, licenseData.data, &licenseData.length);
				if(stat == X_OK)
				{
					XDEBUG_LOW_REPORT_2 ( 0u, "LICENSE_BLOB stat:%d len:%d", stat, licenseData.length );
					if(licenseData.length > MAX_DRM_LICENSE_LEN)
					{
						XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid LICENSE_BLOB length! rounded off to MAX" );
						licenseData.length = MAX_DRM_LICENSE_LEN;
					}
					memcpy(xconn_ext_info->INFO.drm_info.drm_license_blob,licenseData.data,licenseData.length);
					xconn_ext_info->INFO.drm_info.drm_license_blob_length = (XULONG)licenseData.length;
				}
				xcfree(license);
            }
			else
			{
				XDEBUG_LOW_REPORT_0 ( 0u, "error! xcalloc fails..." );
				return X_ERROR;
			}
		}
   		else
   		{
   			stat = XSTATUS_NULL_POINTER;
   		}

		/*Fetch the Sub license from MDI, if MDI fails then try to Fetch sublicense entry from Catalog**/
		if((NULL != (xconn_ext_info->INFO.drm_info.drm_sublicense_index)) && (stat == X_OK))
		{
			subLicenseAssignment.pData = sub_license;
            subLicenseAssignment.data_length= MAX_DRM_SUB_LICENSE_LEN;
			XI64SetLong(&play_position,0x00,this->initial_play_position);
		    stat = MetaSrvGetSubLicenseByDir(this->full_file_name,play_position,&subLicenseAssignment);
            if(stat == X_OK)
            {
                if(subLicenseAssignment.data_length > MAX_DRM_SUB_LICENSE_LEN)
                {
                    XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid SUB_LICENSE_BLOB length! rounded off to MAX" );
                    subLicenseAssignment.data_length = MAX_DRM_SUB_LICENSE_LEN;
                }
                memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,subLicenseAssignment.pData,subLicenseAssignment.data_length);
                xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)subLicenseAssignment.data_length;
            }
			/*TO DO : In future we need to remove this part of code and
				Once MDI expose the APi to Set and Get both license and Sublicense in finalize*/
			else
			{
				sublicenseData.data = &sub_license;
            	sublicenseData.length= MAX_DRM_SUB_LICENSE_LEN;
				/*Try to Fetch sublicense entry from Catalog*/
				stat = XCATALOG_GetPropData(cat_handle,prog_handle,E_XCATALOG_PROP_SUB_LICENSE_BLOB,&sublicenseData);
				XDEBUG_LOW_REPORT_2 ( 0u, "SUB_LICENSE_BLOB stat:%d len:%d", stat, sublicenseData.length );
				if(stat == X_OK)
				{
					if(sublicenseData.length > MAX_DRM_SUB_LICENSE_LEN)
					{
						XDEBUG_LOW_REPORT_0 ( 0u, "warning! invalid SUB_LICENSE_BLOB length! rounded off to MAX" );
						sublicenseData.length = MAX_DRM_SUB_LICENSE_LEN;
					}
					memcpy(xconn_ext_info->INFO.drm_info.drm_sublicense_index,sublicenseData.data,sublicenseData.length);
					xconn_ext_info->INFO.drm_info.drm_sublicense_index_length = (XULONG)sublicenseData.length;
				}
        	}
		}
		else
		{
			stat = XSTATUS_NULL_POINTER;
		}
	}
    /* Unlock the play module data. */
    RBS_UNLOCK();
    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
    return stat;
}

/*Getting the content encryption type property for the catalog entries while playback*/
PUBFUNC XSTATUS RBstreaming_GetEncryptionType(_in_  XCONNECTION xcon,
                _out_ XCONN_EXT_INFO *xconn_ext_info)
{

    XDEBUG_DEFINE_FUNC("RBstreaming_GetEncryptionType")

    XSTATUS             stat = X_OK;
    XSTATUS             lock_stat = X_ERROR;
    RBSTREAMING_SESSION        *this;
    XUCHAR              index = 0;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGRAM_ID         prog_id;

    XCONTENT_ENCRYPTION_TYPE encryption_type = XCONTENT_ENCRYPTION_TYPE_UNDEF;

   /* lock the transcode module data */
   RBS_LOCK();

        /* locate object according to program id */
    for (index = 0; index < RBSTREAMING_MAX_SESSIONS; index ++)
    {
        if(RBstreamingSession[index].IsInUse && (RBstreamingSession[index].xcon==xcon))
        {
            this = &RBstreamingSession[index];
        }
    }

    if(this==NULL)
    {
        stat = XSTATUS_NO_MATCH;
    }

    if(stat==X_OK)
    {
        stat = PVR_GetCatalogHandle(&cat_handle);
    }

    if(stat == X_OK)
    {
        stat = RB_GetProgram( this->rb_handle, &prog_id);
        if(stat == X_OK)
        {
            stat = XCATALOG_FindById(cat_handle,&prog_handle,prog_id);
        }
    }

    XDEBUG_LOW_REPORT_2 ( 0u, "catalog handle:%d prog_handle:%d", cat_handle, prog_handle );

    if(stat == X_OK)
    {
        stat = XCATALOG_GetPropChar(cat_handle,prog_handle,E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE,&encryption_type);

        XDEBUG_LOW_REPORT_2 ( 0u, "encryption_type stat:%d type:%d", stat, encryption_type );

        if(stat == X_OK)
        {
            xconn_ext_info->INFO.program.prog_info.encryption_type = encryption_type;
        }
        else
        {
            XDEBUG_LOW_REPORT_1 ( 0u, "ERROR for E_XCATALOG_PROP_CONTENT_ENCRYPTION_TYPE stat:%d", stat );
        }
    }

     /* Unlock the play module data. */
     RBS_UNLOCK();
     XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
     return stat;

}

PRVFUNC XSTATUS RBstreamingHandleDrmLicenseChanged  ( _in_ E_PSC_EVENT event,
                                                      _in_ PSC_EVENT_DATA *pEventData )
{
    XDEBUG_DEFINE_FUNC("RBstreamingHandleDrmLicenseChanged")

    XSTATUS             stat = X_OK;
    XCONN_EXT_INFO      xconn_ext_info = {0};
    RBSTREAMING_SESSION *this = NULL;
    RB_HANDLE           rbHandle;
    XUCHAR              idx = 0;

    stat= RbFindByProgId(pEventData->drm_license_data.prog_id, &rbHandle);
    XDEBUG_LOW_REPORT_2 ( 0u, " RbFindByProgId return stat %d rb handle [%d]", stat, rbHandle);
    if (X_OK == stat)
    {
         /* locate session according to rb handle */
         for (idx = 0; idx < RBSTREAMING_MAX_SESSIONS; idx ++)
         {
             XDEBUG_LOW_REPORT_1( 0u, " in loop rb handle [%d]", RBstreamingSession[idx].rb_handle);
             if(RBstreamingSession[idx].IsInUse &&
                 (UPPER_16(RBstreamingSession[idx].rb_handle)== UPPER_16(rbHandle)))
             {
                 this = &RBstreamingSession[idx];
                 if(this != NULL)
                 {
                     XDEBUG_LOW_REPORT_0 ( 0u, "sending to core Notifcation:XMW_SetXconnExtendedInfo ");
                     XMW_SetXconnExtendedInfo(this->xcon, DRM_LICENSE_EXT_INFO, &xconn_ext_info);
                 }
                 else
                 {
                     stat = XSTATUS_NO_MATCH;
                     XDEBUG_LOW_REPORT_0( 0u, "not updating the core about license change");
                 }
             }
         }
    }

    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );
    /* Never return status as error otherwise same error is not prapogated to different module */
    return X_OK;
}
#endif /*XTVSER_FEATURE_PVR_WITH_DRM*/

