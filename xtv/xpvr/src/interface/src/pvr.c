/*****************************************************************************\
Copyright (C) 2003  : NDS Ltd.

P R O P R I E T A R Y        C O N F I D E N T I A L

The copyright of this document is vested in NDS Ltd. without whose prior
written permission its contents must not be published,adapted
or reproduced in any form or disclosed or issued to any third party.

===========================================================================

\Implementation details:    PVR module is wrapping access to record,play, and live functionality.

===========================================================================
VSS file:    $Workfile: PVR.c $    $Revision: 171 $
VSS last change:    $Author: Snovogro $    $Date: 1/09/04 20:03 $    $Modtime: 1/09/04 20:02 $
\*****************************************************************************/

/******************************************************************************\
\Include files
\******************************************************************************/
/* system include files */
#include "pvr_common.h"

#ifdef USE_OSAL_INTERFACE_API
#include "osal.h"
#endif

/* project include files */
#include "xpvr_version.h"
#include "live_pbag.h"
#include "liveinfo_pbag.h"
#include "play_pbag.h"
#include "dtune_pbag.h"
#include "dtuneinfo_pbag.h"
#include "ppc_pbag.h"
#include "rb_pbag.h"
#include "rcm.h"
#include "xinfo.h"
#include "ctlg.h"
#include "appfunc.h"
#include "tv_core.h"
#include "xsetup.h"
#include "event.h"
#include "pvr.h"
#include "record.h"
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
#include "play.h"
#endif
#include "vodplay.h"
#include "live.h"
#include "dtune.h"
#include "rb.h"
#include "psc_rcm.h"
#include "xsched.h"
#include "pvr_type2str.h"
#include "type2str.h"
#include "xclient.h"
#include "pvr_utils.h"
#include "pvr_recover.h"
#include "pvr_cleanup.h"
//#include "xdebug_api.h"
#include "xutils.h"
#include "xinit_int.h"
#include "meta_def.h"
#include "meta_srv.h"
#include "rb_common.h"

#ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
#include "pplay.h"
#endif
#ifdef XTVSER_FEATURE_HTTP_NONTS_PLAYBACK
#include "http_nonts_play.h"
#endif
#ifdef PPC_MOCK_ENVIRONMENT
#include "impexp_mock.h"
#include "metadata_mock.h"
#endif
#include "ppc.h"
#include "import_listener.h"
#include "import_tracker.h"
#include "xquota.h"
#ifdef XTVSER_FEATURE_PMON_ON
#include "pmon_perf.h"
#endif
#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY
#include "xca.h"
#endif

#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
#include "transcode.h"
#endif

#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
#include "transfer.h"
#endif

#ifdef XTVSER_FEATURE_BDL
#include "xpvr_bdl_types.h"
//#include "xpvr_ms_bdl.h"
#include "recordBDL.h"
#endif /* XTVSER_FEATURE_BDL */

#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
#include "cs_playtohor_notc.h"
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT

/* project include files */
#include "rb_streaming.h"
#include "rb_retainer.h"
#include "type2str.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"
#include "uplayer.h"
#include "uplugin.h"
#include "apicontext.h"
#include "live.h"
#include "rb.h"
#include "psc_rcm.h"
#include "alarm.h"
#include "apisienq.h"
#include "content_util.h"
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
#include "playhttp.h"
#include "livehttp.h"
#endif

/******************************************************************************\
\Definitions
\******************************************************************************/

/* debug definitions */
XDEBUG_DEFINE_VAR(PVR)
XDEBUG_DEFINE_FILE("PVR", PVR)

/* For tuner status */
typedef struct
{
    XBOOL SignalStatus;
}TUNER_INFO;

/* PVR handle types. */
typedef enum PVR_TYPE_ {
    PVR_NONE        = 0x00,
    PVR_LIVE        = 0x01,
    PVR_RECORD      = 0x02,
    PVR_PLAY        = 0x04,
    PVR_VOD_PLAY    = 0x08,
    PVR_ALL         = 0xFF
} PVR_TYPE;
typedef int PVR_TYPE_LIST;

typedef enum PVR_INDEX_TYPE_ {
    PVR_INDEX_LIVE = 0,
    PVR_INDEX_RECORD,
    PVR_INDEX_PLAY,
    PVR_INDEX_VOD_PLAY
} PVR_INDEX;

/* Translate from type number to corresponding PVR_TYPE */
const PVR_TYPE PVR_TYPE_VALUE[4] = {PVR_LIVE, PVR_RECORD, PVR_PLAY, PVR_VOD_PLAY};

typedef struct {
    PVR_TYPE            pvr_type;
    union {
        LIVE_HANDLE     live_handle;
        RECORD_HANDLE   record_handle;
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT		
        PLAY_HANDLE     play_handle;
#else
        PPLAY_HANDLE    uplay_handle;
#endif
        VOD_PLAY_HANDLE VODPlay_handle;
    } pvr_internal_handle;
} PVR_HANDLE;

/*! Types of RCM init stages. */
typedef enum _PVR_INIT_STAGE
{
    E_PVR_INIT_STAGE_NONE   = 0,
    E_PVR_INIT_STAGE_0, /*!< PVR_Init is in process */
    E_PVR_INIT_STAGE_1, /*!< PVR_Init was finished */
    E_PVR_INIT_STAGE_2, /*!< PVR_EnterMode(LIVE) was finished */
    E_PVR_INIT_STAGE_3 /*!< PVR_EnterMode(PVR) was finished */
} PVR_INIT_STAGE;

static PVR_INIT_STAGE InitStage = E_PVR_INIT_STAGE_NONE;

/* Specific speed definitions */
#define PLAY_PAUSE_SPEED    0
#define PLAY_SLOW_SPEED     333
#define PLAY_NORMAL_SPEED   1000

/* Dynamic range for the speed responses. This is needed since the drivers may
set the speed to a (slightly) different value than the value requested. */
#define PLAY_SPEED_RANGE 200

#define CHECK_PVR_INIT_STAGE(stage) if( stage > InitStage ) return XSTATUS_NOT_INITIALIZED

/*****************************************************************************\
\for digibox semaphore
\*****************************************************************************/



#ifdef USE_OSAL_INTERFACE_API
static OSAL_MUTEX pvr_live_mode_access_mutex;
#else
typedef struct _PVR_SYNC_DATA
{
    /* Semaphore variables */
    void    *sem_handle;

    /* when this is true, a task that tries to reenter the OVR will succeed */
    XBOOL   allow_task_reentrance;

    /* it is set to 0, because currently xporting.h defines that task id cannot be 0. */
    XULONG  current_task_id;

    /* number of times that the LIVE was entered (it can enter more than one time if
    it is the same task and allow_task_reentrance is set to true) */
    int     num_entrees;
} PVR_SYNC_DATA;

static PVR_SYNC_DATA    sync_data;
#endif

static XBOOL use_cat_sem = XTRUE; /* by default we're using the catalog handle.
                                  But if the disk is not working, we use our own. */

XINIT_STOP_DEVICE_CALLBACK      xinit_cb_func;
XDEVMAN_LOGICAL_DEVICE_HANDLE   hDevHandle;
XULONG                          xinit_pvr_comp_tag;



#ifndef UNUSED_ARG
#define UNUSED_ARG(a) {(void)(a);}
#endif

/******************************************************************************\
\Constants
\******************************************************************************/
/* version string for WHAT.COM */
const char *XPVR_VersionString = XTVSER_VERSION_STRING("XPVR", XPVR_VERSION);

/******************************************************************************\
\Function prototypes
\******************************************************************************/

extern XSTATUS XCATALOG_OpenInternal ( XCATHANDLE *cat_handle _out_,
                                        filterFUNC filter _in_,
                                        sortFUNC sort _in_,
                                        const XUCHAR *cat_name _in_);

PRVFUNC XSTATUS PvrHandleDeletedProgram (_in_ XPROGRAM_ID prog_id,
                                         _in_ XCONNECTION stopped_xcon);

PRVFUNC XSTATUS PvrSendMessage (XMSG *pMsg);

PRVFUNC XSTATUS PvrHandlePanelMsg (XMSG *pMsg);

PRVFUNC XSTATUS PvrGetPlayBackXcon(_out_ XCONNECTION       *pXcon);

PRVFUNC void    PvrCheckEnabled         (_in_ LIVE_HANDLE  live_handle,
                                         _in_ XCONNECTION VODPlay_xcon,
                                         _in_ XPROGRAM_ID prog_id,
                                         _in_ XPVR_ENABLED_INFO *pEnabledInfo);

PRVFUNC XSTATUS PvrGetDuration          (_in_ PVR_HANDLE pvr_handle,
                                         _out_ XDURATION *pDuration);

PUBFUNC XSTATUS PvrGetLastCutPosition(_in_ XCONNECTION  xcon, _out_ XDURATION *pLastCutPosition);

PRVFUNC XSTATUS PvrIsDTune(_in_ XCONNECTION  xcon, _out_ XBOOL *pIs_DTune );


#ifndef USE_OSAL_INTERFACE_API
PRVFUNC void PvrInitSemaphore(void);
#endif
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
PRVFUNC void XPVR_GetSaveFullFileName(_in_ XUCHAR *file_name,
                                      _in_ XUCHAR *full_path_name,
                                      _out_ XUCHAR *full_file_name);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrLock(void);
#ifdef PVR_LOCK_DEBUG
PRVFUNC XSTATUS DEBUG_PvrLock(_in_ char       *File,_in_ XLONG      Line);
static int pvr_lock_counter=0;

#define PvrLock() DEBUG_PvrLock(__FILE__, __LINE__)
#endif /* PVR_LOCK_DEBUG */

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrUnlock(void);
#ifdef PVR_LOCK_DEBUG
PRVFUNC XSTATUS DEBUG_PvrUnlock(_in_ char       *File,_in_ XLONG      Line);

#define PvrUnlock() DEBUG_PvrUnlock(__FILE__, __LINE__)
#endif /* PVR_LOCK_DEBUG */

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS pvrDestClientInfoInit(void);

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG PvrSortRecordingConflict( XCATHANDLE cat_handle,
                                       XPROGHANDLE progHandle1,
                                       XPROGHANDLE progHandle2);

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL PvrFilterRecordingConflict (XCATHANDLE cat_handle,
                                          XPROGRAM_ID rel_prog_id,
                                          XPROGHANDLE prog_handle);

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrUpdateSignalInfo(_in_  E_PSC_EVENT event,
                                    _in_  PSC_EVENT_DATA * pEventData);
/*---------------------------------------------------------------------------*/

PRVFUNC XSTATUS PvrSetSpinSpeedLED(_in_ XLONG speed);

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrGetPvrHandle (_in_ XCONNECTION xcon,
                                 _in_ PVR_TYPE_LIST pvr_type,
                                 _out_ PVR_HANDLE *pvr_handle);

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrGetProgramId(_in_ PVR_HANDLE pvr_handle, _out_ XPROGRAM_ID *pProg_id);

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
PRVFUNC XSTATUS PvrMakeEventLocatorFromServiceLocator(_in_ _out_ XLOCATOR *pSrc_locator);
#endif
/******************************************************************************\
\Variables
\******************************************************************************/

/* destination clients info struct */
typedef struct XPVR_DEST_INFO_ {
    XLOCATOR        dest; /* destination XLOCATOR */
    XCLIENT_ID      xclient_id[XPVR_MAX_DESTINATION_XCLIENTS]; /* active clients on the destination */
} XPVR_DEST_INFO;

static XPVR_DEST_INFO   pvrDestClientInfo[XPVR_MAX_DESTINATIONS];
static XBOOL            IsPvrDestClientInfoInit = XFALSE; /* flag: client info structure was initialized */

static XTIME LastSignalChange;
static XBOOL AllSignalStatus;
static XBOOL PVR_Enabled = XTRUE;
static XPVR_ENABLED_TYPE PVR_Enabled_Type   = XPVR_ENABLED_TYPE_ALL;

static XCATHANDLE PvrCatHandle = XCATHANDLE_ILLEGAL;

/******************************************************************************\
\Function bodies
\******************************************************************************/

/*----------------------------------------------------------------------------*\
37 functions
\*----------------------------------------------------------------------------*/

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetCurrentStream (_in_  XCONNECTION    connection, _out_ XPVR_STREAM_STATUS *pStream )
{
    XDEBUG_DEFINE_FUNC("XPVR_GetCurrentStream")

        XSTATUS stat = X_OK;
    PANEL_XCON_STATUS con_status = PANEL_XCON_STATUS_UNDEFINED; /* status of the given connection */
    PANEL_XCON_TYPE con_type = PANEL_XCON_TYPE_UNDEFINED;   /* type of the given connection */
    XBOOL is_active = XFALSE;     /* whether the connection is considered active or not */

    XDEBUG_EAPIENTER_1(0u, "connection:%u", connection);

    /* for digibox mode
    stat = PSC_GetFatalError(); */

    /* obtain panel data */
    if (stat == X_OK) {
        stat = PANEL_GetXConStatus(connection, &con_status);
    }
    if (stat == X_OK) {
        stat = PANEL_GetXConType (connection, &con_type);
    }
    if (stat == X_OK) {
        /* set whether the connection is active or not according to panel status of the connection */
        switch (con_status) {
            case PANEL_XCON_STATUS_ACTIVE :
            case PANEL_XCON_STATUS_STOPPING :
                is_active = XTRUE;
                break;
            default:
                is_active = XFALSE;
                break;
        } /* switch (con_status) */

        /* set the function return value according to connection type and whether it is active or not */
        switch (con_type) {
            case PANEL_XCON_TYPE_RECORD:
                if (is_active == XTRUE) {
                    *pStream = E_XPVR_STREAM_STATUS_RECORD_ACTIVE;
                } else {
                    *pStream = E_XPVR_STREAM_STATUS_RECORD_CONFIG_ONLY;
                }
                break;
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            case PANEL_XCON_TYPE_PLAY:
#else
            case PANEL_XCON_TYPE_UPLAY:
#endif
                if (is_active == XTRUE) {
                    *pStream = E_XPVR_STREAM_STATUS_PLAY_ACTIVE;
                } else {
                    *pStream = E_XPVR_STREAM_STATUS_PLAY_CONFIG_ONLY;
                }
                break;
            case PANEL_XCON_TYPE_VOD_PLAY:
                if (is_active == XTRUE) {
                    *pStream = E_XPVR_STREAM_STATUS_PLAY_ACTIVE;
                } else {
                    *pStream = E_XPVR_STREAM_STATUS_PLAY_CONFIG_ONLY;
                }
                break;
#ifdef FEATURE_USB_CAM
            case PANEL_XCON_TYPE_USB_CAM_LIVE:
#endif
            case PANEL_XCON_TYPE_LIVE:
                if (is_active == XTRUE) {
                    *pStream = E_XPVR_STREAM_STATUS_LIVE_ACTIVE;
                } else {
                    *pStream = E_XPVR_STREAM_STATUS_LIVE_CONFIG_ONLY;
                }
                break;
            default:
                break;
        } /* switch (con_type) */
    }
    XDEBUG_EAPIEXIT_2(0u, "status:%d, stream status:%d", stat, *pStream);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS  XPVR_StopCurrentRecording( _in_  XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC("XPVR_StopCurrentRecording")

        XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;

    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;  /* program handle for the program to stop */

#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    XBOOL           bIsCSERRecording=XFALSE;
    XBOOL           bIsNormalRecording=XFALSE;
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* fetch handle to the DB for the program */
    if (stat == X_OK) {
        stat = PVR_GetCatalogHandle (&cat_handle);
    }

    if (stat == X_OK) {
        stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
    }
#ifdef FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE
    if(stat == X_OK)
    {
        stat = CATALOG_GetBookingType (
                                    cat_handle,
                                    prog_handle,
                                    &bIsCSERRecording,
                                    &bIsNormalRecording );

    }
    /* User explicitly cancels the recording */
    /* If recording is also booked by CSER, don't stop recording. Just reset planner flag so that
    it is hidden from end user
    */
    if(bIsCSERRecording&&bIsNormalRecording)
    {
        XULONG booking_type;
        XULONG planner_flags;
        XCLIENT_ID clientID = XCLIENT_ILLEGAL_ID;

//      stat = CATALOG_SetPlannerFlag (
//                                  cat_handle,
//                                  prog_handle,
//                                  F_XPLANNER_FLAGS_CSER );
        stat = XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_RECORD_LED_ON, XFALSE);

        stat = CATALOG_SetAsCSEREvent (cat_handle, prog_handle);


        stat = XCATALOG_GetPropNumber(cat_handle, prog_handle,E_XCATALOG_PROP_BOOKING_CLIENT_ID, &clientID);

		stat = XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_IS_STOP_MANUAL_RECORDING_PT, XTRUE);

        stat = XCLIENT_NotifyEvent(E_XCATALOG_NOTIFY_PROGRAM_RECORD_STOP, prog_id, 0, clientID);
    }
    else
#endif /*FEATURE_CONSECUTIVE_SERVICE_EVENT_ENABLE*/
    {
    /* update record_reason */
        if ( stat == X_OK)
        {
        stat = CATALOG_UpdateRecReason(cat_handle, prog_handle, E_REC_ERR_REASON_REQUESTED, E_XREC_REASON_POLICY_DEFAULT, XTRUE);
    }

    /* call the internal function which does all the work */
        if ( stat == X_OK)
        {
        stat = XPVR_StopCurrentRecording_internal(prog_id);
    }
    }
    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetProgramId (_in_  XCONNECTION connection, _out_ XPROGRAM_ID *pProg_id )
{
    XDEBUG_DEFINE_FUNC("XPVR_GetProgramId")

        XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;

    PVR_HANDLE      pvr_handle;

    XDEBUG_EAPIENTER_1(0u, "connection:%u", connection);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* Initialize return value. */
    *pProg_id = XPROGRAM_ID_ILLEGAL;

    if (stat == X_OK) {
        stat = PvrGetPvrHandle(connection, PVR_RECORD | PVR_PLAY | PVR_VOD_PLAY, &pvr_handle);
    }

    if (stat == X_OK) {
        stat = PvrGetProgramId(pvr_handle, pProg_id);
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_2(0u, "status:%d, prog_id:%u", stat, *pProg_id);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetProgramInfo (_in_  XPROGRAM_ID prog_id,
                                     _out_ XPVR_PROGRAM_INFO *pProg_info)
{
    XDEBUG_DEFINE_FUNC("XPVR_GetProgramInfo")

        XSTATUS         stat = X_OK;
    XSTATUS         handle_stat = X_ERROR;
    XSTATUS         pvr_lock_stat = X_ERROR;
    int             i = 0;
    int             pvr_index = 0;
    XULONG          num             = 0;

    XCATHANDLE      cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle = XPROGHANDLE_ILLEGAL;
    XPVR_RB_HANDLE  pvrRbHandle=XPVR_RB_HANDLE_ILLEGAL;

    XUCHAR          chRB_ID = (XUCHAR) -1;
    RB_HANDLE       rbHandle = RB_HANDLE_ILLEGAL;
    XPROGRAM_ID     tmpProgId=XPROGRAM_ID_ILLEGAL;
    XCONNECTION     tmpXconn=XCONNECTION_INVALID;

    RECORD_HANDLE   recHandles[RECORD_MAX_HANDLES_NUM];
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT	
    PLAY_HANDLE     playHandles[PLAY_MAX_HANDLES_NUM];
#else
	PPLAY_HANDLE 	playHandles[PPLAY_MAX_HANDLES_NUM];
#endif
    VOD_PLAY_HANDLE VODPlayHandles[VOD_PLAY_MAX_HANDLES_NUM];

    XDEBUG_EAPIENTER_1(0u, "prog_id:%u", prog_id);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* Set return initial values. */
    if (stat == X_OK){
        pProg_info->num_rec_xcons = 0;
        for ( i = 0 ; i < XPVR_MAX_PROGRAM_RECORDINGS ; i++){
            pProg_info->rec_xcon[i] = XCONNECTION_INVALID;
        }

        pProg_info->num_play_xcons = 0;
        for ( i = 0 ; i < XPVR_MAX_PROGRAM_PLAYBACKS ; i++){
            pProg_info->play_xcon[i]    = XCONNECTION_INVALID;
        }

        pProg_info->rb_handle = XPVR_RB_HANDLE_ILLEGAL;
    }

    /* Search for playbacks of the program. */
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    if (stat==X_OK)
        stat=Play_GetHandles(PLAY_MAX_HANDLES_NUM,playHandles,&num);
    if (stat==X_OK) {
        for (i = 0 ; (stat == X_OK) && (i < (int)(num)); i++) {
            stat=Play_GetProgram(playHandles[i],&tmpProgId);
            if (stat==X_OK && tmpProgId==prog_id) {
                stat=Play_GetXcon(playHandles[i],&tmpXconn);
                if (stat==X_OK){
                    if (pvr_index < XPVR_MAX_PROGRAM_PLAYBACKS) {
                        pProg_info->play_xcon[pvr_index]=tmpXconn;
                        pvr_index++;
                    }
                    else {
                        stat = XSTATUS_LIST_FULL;
                    }
                }
            }
        }
        pProg_info->num_play_xcons = pvr_index;
    }
#else
    if (stat==X_OK)
        stat=PPlay_GetHandles(PPLAY_MAX_HANDLES_NUM,playHandles,&num);
    if (stat==X_OK) {
        for (i = 0 ; (stat == X_OK) && (i < (int)(num)); i++) {
            stat=PPlay_GetProgram(playHandles[i],&tmpProgId);
            if (stat==X_OK && tmpProgId==prog_id) {
                stat=PPlay_GetXcon(playHandles[i],&tmpXconn);
                if (stat==X_OK){
                    if (pvr_index < XPVR_MAX_PROGRAM_PLAYBACKS) {
                        pProg_info->play_xcon[pvr_index]=tmpXconn;
                        pvr_index++;
                    }
                    else {
                        stat = XSTATUS_LIST_FULL;
                    }
                }
            }
        }
        pProg_info->num_play_xcons = pvr_index;
    }
#endif

    /* Search for records of the program. */
    if (stat==X_OK)
        stat=Record_GetHandles(RECORD_MAX_HANDLES_NUM,recHandles,&num);

    if (stat==X_OK) {
        pvr_index = 0;
        for (i=0 ; i < (int)(num) && i < RECORD_MAX_HANDLES_NUM ; i++) {
            stat=Record_GetProgram(recHandles[i],&tmpProgId);
            if (stat==X_OK && tmpProgId==prog_id) {
                stat=Record_GetXcon(recHandles[i],&tmpXconn);
                if (stat==X_OK){
                    if (pvr_index < XPVR_MAX_PROGRAM_RECORDINGS) {
                        pProg_info->rec_xcon[pvr_index]=tmpXconn;
                        pvr_index++;
                    }
                    else {
                        stat = XSTATUS_LIST_FULL;
                    }
                }
            }
        }
        pProg_info->num_rec_xcons = pvr_index;
    }


    /* Only if no plays or recordings found might it be a VOD Play. */
    if (pProg_info->num_play_xcons == 0 && pProg_info->num_rec_xcons == 0) {

        /* Search for VOD Plays of the program. */
        if (stat == X_OK)
            stat = VODPlay_GetHandles(VOD_PLAY_MAX_HANDLES_NUM, VODPlayHandles, &num);

        if (stat == X_OK) {
            pvr_index = 0;
            for (i = 0 ; i < (int)(num) && i < VOD_PLAY_MAX_HANDLES_NUM ; i++) {
                stat = VODPlay_GetProgram(VODPlayHandles[i], &tmpProgId);
                if (stat == X_OK && tmpProgId == prog_id) {
                    stat = VODPlay_GetXcon(VODPlayHandles[i], &tmpXconn);
                    if (stat == X_OK) {
                        if (pvr_index < XPVR_MAX_PROGRAM_PLAYBACKS) {
                            pProg_info->play_xcon[pvr_index] = tmpXconn;
                            pvr_index++;
                        } else {
                            stat = XSTATUS_LIST_FULL;
                        }
                    }
                }
            }
            pProg_info->num_play_xcons = pvr_index;
        }
    }

    /* Fetch handle to the DB for the program. */
    if (stat == X_OK) {
        stat = PVR_GetCatalogHandle (&cat_handle);
    }

    if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
        stat = handle_stat;
    }

    if (stat==X_OK){
        stat = XCATALOG_GetPropU8(cat_handle, prog_handle, E_XCATALOG_PROP_RB_ID, &chRB_ID);
        pvrRbHandle = chRB_ID;
    }
    if (stat==X_OK && pvrRbHandle!=XPVR_RB_HANDLE_ILLEGAL){
        stat = RB_GetHandleByPvrRbHandle(pvrRbHandle, &rbHandle);
        stat = X_OK; /* ignore error use rbHandle!=RB_HANDLE_ILLEGAL */
    }
    if (stat==X_OK && rbHandle!=RB_HANDLE_ILLEGAL)
        pProg_info->rb_handle = pvrRbHandle;

    /* Free the program and catalog handles. */
    if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
    }

    /* Unlock the PVR module data. */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_4(0u, "status:%d, rb_handle:%u, num_records:%d, num_plays:%u",
        stat, pProg_info->rb_handle, pProg_info->num_rec_xcons, pProg_info->num_rec_xcons);
    for (i=0; i<pProg_info->num_rec_xcons; i++) {
        XDEBUG_EAPIEXIT_2(0u, "record xcon[%d]:%u", i, pProg_info->rec_xcon[i]);
    }
    for (i=0; i<pProg_info->num_play_xcons; i++) {
        XDEBUG_EAPIEXIT_2(0u, "play xcon[%d]:%u", i, pProg_info->play_xcon[i]);
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetConnId(_in_  XCONNECTION connection, _out_ XCONNID *pConn_id )
{
    XDEBUG_DEFINE_FUNC("XPVR_GetConnId")

        XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_1(0u, "connection:%u", connection);


    /* call panel for obtaining con id */
    if (stat == X_OK) {
        stat = PANEL_GetConIdByXcon (connection, pConn_id);
    }

    XDEBUG_EAPIEXIT_2(0u, "status:%d, conn id:%u", stat, *pConn_id);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetXconnConnId(_in_  XCONNID     conn_id,
                                    _out_ XCONNECTION *pActive_xconn,
                                    _out_ XCONNECTION *pPending_xconn )
{
    XDEBUG_DEFINE_FUNC("XPVR_GetXconnConnId")

    XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_1(0u, "conn_id:%u", conn_id);

    stat = PSC_GetFatalError();

    /* call panel for obtaining xconnections */
    if (stat == X_OK) {
        stat = PANEL_GetXconByConId (conn_id, pActive_xconn, pPending_xconn);
    }

    XDEBUG_EAPIEXIT_3(0u, "status:%d, active_xconn:%u, pending_xcon:%u",
        stat, *pActive_xconn, *pPending_xconn);

    return stat;
}

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
/*===========================================================================*/
PUBFUNC XSTATUS XPVR_StartPlay(_in_  XPROGRAM_ID prog_id,  _in_  XLOCATOR         *pPlay_dest,
                               _in_  XLONG speed,          _in_  XPOSITION_OFFSET origin,
                               _in_  XLONG position_in_ms, _in_  XSTOP_MODE       stop_mode,
                               _out_ XCONNECTION *pPlay_xcon )
{
    XDEBUG_DEFINE_FUNC("XPVR_StartPlay")

        XSTATUS stat = X_OK;
    XSTATUS pbag_stat = X_OK;

    PLAY_HANDLE play_handle = PLAY_HANDLE_ILLEGAL;  /* handle for the new playback object of the program */
    PBAG_HANDLE pbag_handle = PBAG_HANDLE_ILLEGAL;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR (pPlay_dest, dest_str);

    XDEBUG_EAPIENTER_6(0u,"prog_id %d, dest %s, speed %d, origin %d, position %d, stop_mode %d\n",
        prog_id, dest_str, speed, origin, position_in_ms, stop_mode);

    stat = PSC_GetFatalError();

    /* don't start playback until RB had finished save actions (in case the given program is being chopped */
    if (stat==X_OK)
        stat=RB_WaitStop(RB_HANDLE_ILLEGAL);

    /* Do not allow playback of RB programs via this API call */
    if ((stat == X_OK) && (CATALOG_IsReviewBufferItemByProgId(prog_id) == XTRUE)) {
        stat = PVR_ERR_PARAM_ERROR;
    }


    if (stat == X_OK) {
        /* start playback */

        if (stat == X_OK) {
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
            pbag_stat = Play_Pbag_CreateFullPbag(
                &pbag_handle, speed, origin, position_in_ms,XDURATION_NULL, XDURATION_NULL,
                XFALSE, E_XLED_MODE_NORMAL, stop_mode,RB_HANDLE_ILLEGAL,XFALSE);
#else
            pbag_stat = Play_Pbag_CreateFullPbag(
                &pbag_handle, speed, origin, position_in_ms,
                XFALSE, E_XLED_MODE_NORMAL, stop_mode);

#endif
            stat = pbag_stat;
        }

        if (stat == X_OK)
            stat = Play_Start (prog_id, pPlay_dest, pbag_handle, XFALSE, &play_handle);

        if (pbag_stat == X_OK)
            pbag_stat = Play_Pbag_Destroy(pbag_handle);

        /* obtain playback xconnection */
        if (stat == X_OK) {
            stat = Play_GetXcon (play_handle, pPlay_xcon);
        }

        if ((pbag_stat != X_OK) && (stat == X_OK))
            stat = pbag_stat;
    }

    #ifdef XTVSER_FEATURE_PMON_ON
    PMON_PERF_PLAY_START_INFO(*pPlay_xcon, prog_id)
    #endif
    XDEBUG_EAPIEXIT_2(0u, "status:%d, xcon:%u", stat, *pPlay_xcon);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_StartPlayEx(_in_  XPROGRAM_ID          prog_id,
                                 _in_  XLOCATOR             *pDest,
                                 _in_  XPVR_PLAY_CONFIG     *pConfig_params,
                                 _out_ XCONNECTION          *pPlay_handle )
{
    XDEBUG_DEFINE_FUNC("XPVR_StartPlayEx")

        XSTATUS stat = X_OK;
    XSTATUS pbag_stat = X_OK;

    PLAY_HANDLE play_handle = PLAY_HANDLE_ILLEGAL;  /* handle for the new playback object of the program */
    PBAG_HANDLE pbag_handle = PBAG_HANDLE_ILLEGAL;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR (pDest, dest_str);
    XDEBUG_EAPIENTER_6(0u, "prog_id:%u, version:%d, speed:%d, origin:%d, position:%d, is_preview_mode:%s",
        prog_id, pConfig_params->version, pConfig_params->speed, pConfig_params->origin,
        pConfig_params->position_in_ms, XBOOL_TO_STRING(pConfig_params->is_preview_mode));

    stat = PSC_GetFatalError();

    /* don't start playback until RB had finished save actions (in case the given program is being chopped */
    if (stat==X_OK)
        stat=RB_WaitStop(RB_HANDLE_ILLEGAL);

    /* Do not allow playback of RB programs via this API call */
    if ((stat == X_OK) && (CATALOG_IsReviewBufferItemByProgId(prog_id) == XTRUE)) {
        stat = PVR_ERR_PARAM_ERROR;
    }

    if (stat == X_OK) {
        if (stat == X_OK) {
            pbag_stat = Play_Pbag_CreateFromPlayConfig(&pbag_handle, pConfig_params);
            stat = pbag_stat;
        }

        if (stat == X_OK)
            stat = Play_Start (prog_id, pDest, pbag_handle, XFALSE, &play_handle);

        if (pbag_stat == X_OK)
            pbag_stat = Play_Pbag_Destroy(pbag_handle);

        /* obtain playback xconnection */
        if (stat == X_OK) {
            stat = Play_GetXcon (play_handle, pPlay_handle);
        }

        if ((pbag_stat != X_OK) && (stat == X_OK))
            stat = pbag_stat;
    }

    #ifdef XTVSER_FEATURE_PMON_ON
    PMON_PERF_PLAY_START_INFO(*pPlay_handle,prog_id)
    #endif
    XDEBUG_EAPIEXIT_2(0u, "status:%d, xcon:%u", stat, *pPlay_handle);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_StartPlayProgram(
                                      _in_  XPROGRAM_ID             prog_id,
                                      _in_  XLOCATOR                    *pDest,
                                      _in_  XPVR_PLAY_PARAMS_HANDLE   play_params,
                                      _out_ XCONNECTION             *pPlay_handle)
{
    XDEBUG_DEFINE_FUNC("XPVR_StartPlayProgram")
        XSTATUS stat = X_OK;
    PLAY_HANDLE play_handle = PLAY_HANDLE_ILLEGAL;  /* handle for the new playback object of the program */

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR (pDest, dest_str);

    XDEBUG_EAPIENTER_3(0u, "prog_id:%u, dest:%s, play_params:%u",
        prog_id, dest_str, play_params);

    stat = Play_Start(prog_id, pDest, (PBAG_HANDLE) play_params, XFALSE, &play_handle);

    /* obtain playback xconnection */
    if (stat == X_OK) {
        stat = Play_GetXcon (play_handle, pPlay_handle);
    }

    #ifdef XTVSER_FEATURE_PMON_ON
    PMON_PERF_PLAY_START_INFO(*pPlay_handle,prog_id)
    #endif
    XDEBUG_EAPIEXIT_2(0u, "status:%d, xcon:%u", stat, *pPlay_handle);
    return stat;
}


/*===========================================================================*/


PUBFUNC XSTATUS XPVR_StartPlayProgramEx(_in_  XLOCATOR       *pSrc,
                                            _in_  XLOCATOR       *pDest,
                                            _in_  XPVR_PLAY_PARAMS_HANDLE   play_params ,
                                            _out_ XCONNECTION        *pPlay_handle )
{

    XDEBUG_DEFINE_FUNC("XPVR_StartPlayProgramEx")

    XSTATUS stat = X_OK;
    PLAY_HANDLE play_handle = PLAY_HANDLE_ILLEGAL;  /* handle for the new playback object of the program */
    XPVR_PLAY_PROGRAM_TYPE program_type = XPVR_PLAY_PROGRAM_TYPE_UNDEFINED;
    XPROGRAM_ID prog_id = XPROGRAM_ID_ILLEGAL;

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    XLOCATOR_EVENT  event_locator;
    XDATA data;
    XPROGHANDLE     prog_handle = XPROGHANDLE_ILLEGAL;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;
    XLOCATOR            RBRecSrc;
    SERVICE_REF             service_info={0};
    GENRE_SCH_GRID_EVENT    event_info={0};
    XUCHAR                  max_events=1;
    MW_EVENT_REF            mw_event_ref;
    XBOOL                   valid_event_id = XFALSE;
    NDS_TIME                current_time;
    XDURATION       position_in_ms = 0;
    XDURATION       end_position=0;
    XDURATION       last_saved_point = 0;
    XCATHANDLE          playCatalogHandle = XCATHANDLE_ILLEGAL;
    MW_EVENT_REF        event_ref;
    XEVENT_STATUS       event_status = E_XEVENT_STAT_ILLEGAL;
    XBOOL               isManRec     = XFALSE;
    XPOSITION_OFFSET origin;
    XLONG user_last_viewed_position_in_ms = 0;
    XULONG              Num_live_handles;
    LIVE_HANDLE Live_handle;
    XPVR_RB_CONFIG Rb_config;
    PBAG_HANDLE hRbPbag;
#endif

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */


    TYPE2STR_EAPI_XLOCATOR (pDest, dest_str);

    XDEBUG_EAPIENTER_3(0u, "prog_id:%u, dest:%s, play_params:%u",
        prog_id, dest_str, play_params);


    stat = Play_Pbag_GetProgramType((PBAG_HANDLE)play_params,&program_type);

    if(stat == X_OK)
    {
        if(program_type == XPVR_PLAY_PROGRAM_TYPE_LOCAL){

            XDEBUG_LOW_REPORT_0(0u," XPVR_PLAY_PROGRAM_TYPE_LOCAL  ");
            stat = Play_Pbag_GetProgID((PBAG_HANDLE)play_params,&prog_id);

            XDEBUG_LOW_REPORT_2(0u," XPVR_PLAY_PROGRAM_TYPE_LOCAL  prog_id %d stat %d",prog_id,stat);

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
            stat = Play_GetCatalogHandle(&playCatalogHandle);

            if((stat == X_OK)&&(playCatalogHandle!=XCATHANDLE_ILLEGAL))
            {
                stat = XCATALOG_FindById(playCatalogHandle,&prog_handle,prog_id);
            }
            if ((stat == X_OK) &&(playCatalogHandle!=XCATHANDLE_ILLEGAL)) {
                stat = XCATALOG_GetPropNumber (playCatalogHandle,prog_handle,E_XCATALOG_PROP_EVENT_STATUS, (XULONG *)&event_status);
            }

            Play_Pbag_GetPosition(
                    (PBAG_HANDLE)play_params,
                    &origin,
                    &user_last_viewed_position_in_ms);

    	    XDEBUG_LOW_REPORT_2(0u,"prog_id:%d user_last_viewed_position_in_ms:%d",prog_id,user_last_viewed_position_in_ms);

            if(stat == X_OK)
            {
                stat = XCATALOG_GetPropBool(playCatalogHandle, prog_handle, E_XCATALOG_PROP_MANUAL_RECORD, &isManRec);
            }

            XDEBUG_LOW_REPORT_2(0u," XPVR_PLAY_PROGRAM_TYPE_LOCAL  isManRec %d IsRB1 %d",isManRec, (CATALOG_IsReviewBuffer(playCatalogHandle, prog_handle)));

            if((stat == X_OK) && (prog_id != XPROGRAM_ID_ILLEGAL) && (isManRec==XFALSE) && \
                    (CATALOG_IsReviewBuffer(playCatalogHandle, prog_handle) || (event_status==E_XEVENT_STAT_RECORDING) || (event_status==E_XEVENT_STAT_PARTIAL_RECORDING)))
            {
                data.data=(XUCHAR*)&event_locator;
                data.length=sizeof(event_locator);

                if(stat == X_OK)
                {
                    stat = XCATALOG_GetPropData(playCatalogHandle,prog_handle,E_XCATALOG_PROP_LOCATOR_EVENT,&data);
                }

                if(stat==X_OK)
                {
                    stat = XMW_LOCATOR_ReadEvent( &event_locator, &valid_event_id, &mw_event_ref );
                }

                service_info.service_id=mw_event_ref.service_id;
                service_info.transport_stream_id= mw_event_ref.transport_stream_id ;
                service_info.original_network_id= mw_event_ref.original_network_id;

                if(stat==XSTATUS_OK)
                {
                    stat = GetUtcNdsCurrentTime(&current_time);
                }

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
                        XDEBUG_LOW_REPORT_0 (0u, "<TAG1>schedule information is not ready yet. Proceeding with invalid event ID" );
                        event_info.event_id = 0xFFFF;

                    }
                    else
                    {
                        XDEBUG_LOW_REPORT_0 (0u, "<TAG1>schedule information is available" );
                    }
                }

                XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );

                if(stat==XSTATUS_OK)
                {
                    event_ref.service_id = service_info.service_id;
                    event_ref.transport_stream_id = service_info.transport_stream_id;
                    event_ref.original_network_id = service_info.original_network_id;
                    event_ref.event_id = mw_event_ref.event_id;

                    XDEBUG_LOW_REPORT_4 (
                        0u,
                        "<TAG1> service_id:%d transport_stream_id:%d original_network_id:%d event_id:%d\n",
                        event_ref.service_id,
                        event_ref.transport_stream_id,
                        event_ref.original_network_id,
                        event_ref.event_id );


                    stat = XMW_LOCATOR_EVENT_Make(
                                        XTRUE,
                                        event_ref,
                                        &event_locator);

                    XDEBUG_LOW_REPORT_2 (0u, "After creating locator event_id=%x%x ",
                        event_locator.event_id[0],
                        event_locator.event_id[1]);

                }
                XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat );


                if(stat==X_OK)
                {
                    if ( XMW_LOCATOR_MakeFromLocatorEvent(
                                                &event_locator,
                                                &RBRecSrc)==XNULL )
                    {
                        stat = XSTATUS_ERROR;
                    }
                }

                XDEBUG_LOW_REPORT_3 (0u, "<TAG1> After making new locator stat:%d event_id[0]:%d event_id[1]:%d", stat, RBRecSrc.type.event.event_id[0], RBRecSrc.type.event.event_id[1] );

                if(stat==X_OK)
                    stat = XCATALOG_GetPropNumber (
                                        playCatalogHandle,
                                        prog_handle,
                                        E_XCATALOG_PROP_RECORD_START_GT_OFFSET,
                                        (XULONG *)(&position_in_ms));

                if(stat==X_OK)
                    stat = XCATALOG_GetPropNumber(
                                       playCatalogHandle,
                                       prog_handle,
                                       E_XCATALOG_PROP_RECORD_END_GT_OFFSET,
                                       (XULONG *)(&end_position));

                if(stat==X_OK && end_position==XDURATION_MAX)
                {
                    stat = XCATALOG_GetPropNumber (
                                       playCatalogHandle,
                                       prog_handle,
                                       E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT,
                                       (XULONG *)(&last_saved_point));

                    if(stat==X_OK && last_saved_point!=0)
                    {
                        end_position = last_saved_point;
                    }
                }
                XDEBUG_LOW_REPORT_3(0u,"end_position = %ld last_saved_poin:%d user_last_viewed_position_in_ms:%d ",end_position,last_saved_point,user_last_viewed_position_in_ms );

                /*create RB parambag from play parambag since we ar ejoining to RB*/
                if (stat == X_OK) {

                    RB_GetDefaultRBConfigValues(&Rb_config);

                    Rb_config.ClientProfile = XPVR_RB_CLIENT_PROFILE_INVALID;

                    /*means the event is not yet fuly recorded or still recording*/
                    if(end_position == XDURATION_MAX)
                    {
                        /*Program is still recording and trying to locally playback the recording program;
                        need record as well as playback fucntionality in this case*/
                        Rb_config.rb_access_mode = XPVR_RB_ACCESS_MODE_RECORD_AND_PLAYBACK;
                    }
                    else /*event is fully recorded/user has already stoppepd the record*/
                    {
                       Rb_config.rb_access_mode = XPVR_RB_ACCESS_MODE_PLAYBACK;
                    }

                    stat = Rb_Pbag_CreateFromRbConfig( &hRbPbag, &Rb_config);
                }

                if(stat==X_OK)
                {
                    /*TODO: client profile should not be invalid;*/
                    stat = RB_Start(
                                &RBRecSrc,
                                pDest,
                                //(PBAG_HANDLE)play_params,
                                hRbPbag,
                                &rbHandle);
                }

                if(stat==X_OK)
                {
                    stat = LIVE_FindByDest(pDest, &Num_live_handles, &Live_handle);
                    if( X_OK == stat )
                    {
                        LIVE_Stop( Live_handle);
                    }
                    stat = RB_Play(
                                &RBRecSrc,
                                rbHandle,
                                pDest,
                                1000,
                                XPOSITION_OFFSET_START,
                                position_in_ms,
                                user_last_viewed_position_in_ms,
                                end_position,
                                XTRUE);
                }
            }
            else if((stat == X_OK) && (prog_id != XPROGRAM_ID_ILLEGAL)){

                stat = Play_Start(prog_id,pDest,(PBAG_HANDLE) play_params,XFALSE,&play_handle);

            }
            else{
                stat = X_ERROR;
                XDEBUG_WARNING_0(0u,"WARNING: NO PROG ID!!! ");
            }
#else
            if((stat == X_OK) && (prog_id != XPROGRAM_ID_ILLEGAL)){

                stat = Play_Start(prog_id,pDest,(PBAG_HANDLE) play_params,XFALSE,&play_handle);

            }
            else{
                stat = X_ERROR;
                XDEBUG_WARNING_0(0u,"WARNING: NO PROG ID!!! ");
            }
#endif
        }
        else if(program_type == XPVR_PLAY_PROGRAM_TYPE_MRDVR){

            XDEBUG_LOW_REPORT_0(0u," XPVR_PLAY_PROGRAM_TYPE_MRDVR  ");

            if(pSrc != XNULL){
                stat = Play_StartProgramEx(pSrc,pDest,(PBAG_HANDLE) play_params,&play_handle);
            }
            else{
                stat = X_ERROR;
                XDEBUG_WARNING_0(0u,"WARNING: NULL SRC LOCATOR!!! ");

            }

        }
        else if(program_type == XPVR_PLAY_PROGRAM_TYPE_ABR_VOD){
            XDEBUG_LOW_REPORT_0(0u," XPVR_PLAY_PROGRAM_TYPE_ABR_VOD");

            /*  todo Need to add null checking for pSrc and pDest*/
            stat = Play_StartProgramABRVOD( pSrc,pDest,
                                            (PBAG_HANDLE) play_params,
                                             prog_id,
                                             &play_handle);




        }
        else{
            XDEBUG_LOW_REPORT_0(0u," UNDEFINED PROG TYPE : return error  ");

        }
    }

    /* obtain playback xconnection */
    if (stat == X_OK) {
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
        if(rbHandle!=RB_HANDLE_ILLEGAL)
        {
            stat=RB_GetPlayXcon(rbHandle,pPlay_handle);
        }
        else
#endif
        {
            stat = Play_GetXcon (play_handle, pPlay_handle);
        }
    }

    XDEBUG_EAPIEXIT_2(0u, "status:%d, xcon:%u", stat, *pPlay_handle);
    return stat;

}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_StartVODPlay(_in_  XLOCATOR                *pSrc,
                                  _in_  XLOCATOR                *pDest,
                                  _in_  XPVR_VOD_PLAY_CONFIG    *pConfig_params,
                                  _out_ XCONNECTION             *pVODPlay_handle )
{
    XDEBUG_DEFINE_FUNC("XPVR_StartVODPlay")

        XSTATUS stat = X_OK;
    VOD_PLAY_HANDLE VODPlay_handle = VOD_PLAY_HANDLE_ILLEGAL;  /* Handle for the new VOD Play object */

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing source */
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR (pSrc, src_str);
    TYPE2STR_EAPI_XLOCATOR (pDest, dest_str);

    XDEBUG_EAPIENTER_8(0u, "src:%s, dest:%s, version:%d, speed:%d, origin:%d, position:%d"
        "is_preview_mode:%s, prog_id:%u", src_str, dest_str, pConfig_params->version,
        pConfig_params->speed, pConfig_params->origin, pConfig_params->position_in_ms,
        XBOOL_TO_STRING(pConfig_params->is_preview_mode), pConfig_params->prog_id);

    stat = PSC_GetFatalError();

    /* Start VOD Play. */
    if (stat == X_OK) {
        stat = VODPlay_Start (pSrc, pDest, pConfig_params, &VODPlay_handle);
    }
    /* Obtain VOD Play Xconnection. */
    if (stat == X_OK) {
        stat = VODPlay_GetXcon (VODPlay_handle, pVODPlay_handle);
    }

    #ifdef XTVSER_FEATURE_PMON_ON
    PMON_PERF_PLAY_START_INFO(*pVODPlay_handle,pConfig_params->prog_id)
    #endif
    XDEBUG_EAPIEXIT_2(0u, "status:%d, xcon:%u", stat, *pVODPlay_handle);
    return stat;
}

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
/*===========================================================================*/
PUBFUNC XSTATUS XPVR_StopPlay(_in_ XCONNECTION xcon, _in_ XSTOP_MODE  stop_mode )
{
    XDEBUG_DEFINE_FUNC("XPVR_StopPlay")

        XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;

    PLAY_HANDLE     play_handle         = PLAY_HANDLE_ILLEGAL;  /* pointer into list of playbacks */
    PLAY_HANDLE     prev_play_handle    = PLAY_HANDLE_ILLEGAL;  /* preceding playback on the list */
    PVR_HANDLE      pvr_handle;

    XDEBUG_EAPIENTER_2(0u, "xcon:%u, stop_mode:%d", xcon, stop_mode);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    if (stat == X_OK) {
        /* Obtain a handle to the object. */
        stat = PvrGetPvrHandle (xcon, PVR_PLAY | PVR_VOD_PLAY, &pvr_handle);
    }

    if (stat == X_OK) {  /* If found */
        switch (pvr_handle.pvr_type) {
            case PVR_PLAY:
                /* Since there may be many playbacks, all must be stopped. */
                /* Obtain first playback object that uses the XConnection. */
                play_handle = pvr_handle.pvr_internal_handle.play_handle;

                /* Stop all the disk file playbacks on the given XConnection, one by one. */
                while (stat == X_OK) {
                    /*
                    * If the stop mode is invalid, use the stored stop mode.
                    * Otherwise, use the stop_mode parameter.
                    */
                    if ((stat == X_OK) && (stop_mode != XSTOP_MODE_INVALID))
                        stat = Play_SetStopMode(play_handle, stop_mode);

                    if (stat == X_OK)
                        stat = Play_Stop (play_handle);

                    /* Search for next playback. */
                    if (stat == X_OK) {
                        prev_play_handle = play_handle;
                        stat = Play_FindByXcon (xcon, prev_play_handle, &play_handle);
                    }
                }

                /* Normal end: exhaust PlayFindByXcon, returning PLAY_ERR_NOT_FOUND when finished. */
                if (stat == PLAY_ERR_NOT_FOUND) {
                    stat = X_OK;
                }
                break;

            case PVR_VOD_PLAY:
                /* Since there can be only one VOD Play on an XConnection, perform a simple stop. */
                stat = VODPlay_Stop(pvr_handle.pvr_internal_handle.VODPlay_handle, stop_mode);
                break;

            default:
                break;
        }

    } else if (stat == PLAY_ERR_NOT_FOUND) {
        stat = PVR_ERR_NOT_RUNNING;
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*===========================================================================*/
XSTATUS XPVR_PlayConfigUpdate(_in_ XCONNECTION xconn,
                              _in_ XPVR_PLAY_PARAMS_HANDLE play_params)
{
    XDEBUG_DEFINE_FUNC("XPVR_PlayConfigUpdate")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "xcon:%u, play_params:%u", xconn, play_params);

    stat = Play_ConfigUpdate(xconn, (PBAG_HANDLE) play_params);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}
#endif

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
/*===========================================================================*/
PRVFUNC XSTATUS PvrMakeEventLocatorFromServiceLocator(_in_ _out_ XLOCATOR *pSrc_locator)
{
    XDEBUG_DEFINE_FUNC("PvrMakeEventLocatorFromServiceLocator")

    XSTATUS stat = XSTATUS_OK;
    GENRE_SCH_GRID_EVENT    event_info={0};
    NDS_TIME                current_time;
    SERVICE_REF             service_info={0};
    XUCHAR                  max_events=1;
    MW_EVENT_REF        event_ref;
    XLOCATOR_EVENT      event_locator;
    XBOOL               valid_event_id;

    stat = GetUtcNdsCurrentTime(&current_time);
    if(stat==XSTATUS_OK)
    {
        stat = XMW_LOCATOR_ReadEvent(pSrc_locator,&valid_event_id,&event_ref);

        event_info.event_start_day = current_time.mjd;
        event_info.event_start_time = current_time.mutc;

        service_info.service_id = event_ref.service_id;
        service_info.transport_stream_id = event_ref.transport_stream_id;
        service_info.original_network_id = event_ref.original_network_id;

        if ( APISchEventServiceGroup(
                            &service_info,
                            0,
                            0,
                            &event_info,
                            &max_events,
                            XTRUE)!=X_OK)
        {
            XDEBUG_LOW_REPORT_0 (0u, " schedule information is not ready yet. Proceeding with invalid event ID" );
            event_info.event_id = 0xFFFF;
            /* Do not initiate the FollowMe when there is no valid event info.*/
            stat = XSTATUS_ERROR;
        }
        else
        {
            event_ref.service_id = service_info.service_id;
            event_ref.transport_stream_id = service_info.transport_stream_id;
            event_ref.original_network_id = service_info.original_network_id;
            event_ref.event_id = event_info.event_id;

            XDEBUG_LOW_REPORT_4 (0u, "schedule information is available event_ref: [%x :%x :%x: %x]",
                            event_ref.service_id,
                            event_ref.transport_stream_id,
                            event_ref.original_network_id,
                            event_ref.event_id);

            stat = XMW_LOCATOR_EVENT_Make(
                            XTRUE,
                            event_ref,
                            &event_locator);

            if(stat==X_OK)
            {
                if ( XMW_LOCATOR_MakeFromLocatorEvent(
                                            &event_locator,
                                            pSrc_locator)==XNULL)
                {
                    stat = XSTATUS_ERROR;
                }

                XDEBUG_LOW_REPORT_9 (0u, "src tag:%x [%x,%x : %x,%x : %x,%x :%x,%x]",
                        pSrc_locator->type.event.tag,
                        pSrc_locator->type.event.service_id[0],pSrc_locator->type.event.service_id[1],
                        pSrc_locator->type.event.transport_stream_id[0],pSrc_locator->type.event.transport_stream_id[1],
                        pSrc_locator->type.event.original_network_id[0],pSrc_locator->type.event.original_network_id[1],
                        pSrc_locator->type.event.event_id[0],pSrc_locator->type.event.event_id[1]);
            }
         }
     }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}
#endif


/*===========================================================================*/
PUBFUNC XSTATUS XPVR_InitiateFollowMe(_in_ XCONNECTION xcon)
{
    XSTATUS stat = XSTATUS_OK;
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    PANEL_XCON_TYPE xcon_type;
    RB_HANDLE rbHandle = RB_HANDLE_ILLEGAL;
    PLAY_HANDLE  play_handle = PLAY_HANDLE_ILLEGAL;
    XDURATION follow_me_position_in_ms = 0;
    XLOCATOR_EVENT	srcLocator;
    XLOCATOR src_loc;
    XLOCATOR  dest_loc;
    LIVE_HANDLE liveHandle;
    XPVR_LIVE_CONFIG live_config;
    XBOOL is_running_priority_valid;
    E_JOB_PRIORITY running_priority;
    XULONG live_type;
    XCONNECTION rec_xcon;
    RECORD_HANDLE rec_handle = RECORD_HANDLE_ILLEGAL;
    PLUGIN_SESSION_START_PARAM  rb_start_param={0};
    PLAYER_SESSION_HANDLE       player_handle = PLAYER_INVALID_SESSION_HANDLE;
    XBOOL   isActive = XFALSE;
    XUCHAR    rec_file_name[XFILE_NAME_MAX_LEN];
    XCHAR    src_locator_string[50];
    XUCHAR   drive_letter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH + 1]="";
    XUCHAR   full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";

    XDEBUG_DEFINE_FUNC("XPVR_InitiateFollowMe")

    /* Get conn type from conn via panel API (PANEL_GetXConType). */
    stat = PANEL_GetXConType(xcon,&xcon_type);

    XDEBUG_EAPIENTER_2(0u, "xcon:%u, xcon_type:%u", xcon, xcon_type);

    XDEBUG_EAPIENTER_5(0u, "MW_MAX_SR:%u RB_MAX_HANDLE:%u HORIZONTAL:%u VERTICAL:%u TRANSCODER:%u",
        MW_MAX_SR,
        RB_MAX_HANDLE,
        MAX_NUMBER_OF_HORIZONTAL_STREAMING_SESSIONS,
        MAX_NUMBER_OF_VERTICAL_STREAMING_SESSIONS,
        MAX_NUMBER_OF_TRANSCODER_SESSIONS);

    switch(xcon_type)
    {
        case PANEL_XCON_TYPE_LIVE:
        {
            /* retrieve live handle from LIVE xconn */
            stat = LIVE_FindByXcon(xcon,&liveHandle);

            /* retrieve live data */
            if (stat == X_OK)
            {
                stat = LIVE_GetInfo( liveHandle, &src_loc, &dest_loc, &live_config,
                                    &is_running_priority_valid, &running_priority,&live_type );

                /* retrieve RB handle */
                if (stat == X_OK)
                {
                    stat = RB_FindBySrc (&src_loc, &rbHandle);
                    XDEBUG_LOW_REPORT_2(0u, "RB_FindBySrc: stat:%d rbHandle:%x",stat, rbHandle);
                }
                else
                {
                    XDEBUG_LOW_REPORT_1(0u, "failed to get LIVE_GetInfo stat:%d",stat);
                    break;
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u, "failed to get liveHandle stat:%d", stat);
                break;
            }

            XDEBUG_LOW_REPORT_2 (0u, "LIVE:dest_loc Type:%x context_id:%x",
                        dest_loc.type,
                        dest_loc.type.context.context_id);

            /* when RB is zero or not started, set follow me position as 0 */
            if(X_OK != stat)
            {
                follow_me_position_in_ms = 0;
                XDEBUG_LOW_REPORT_1(0u, "follow_me_pos is 0 xcon:%u", xcon);
                stat = X_OK;
            }
            else if (stat == X_OK) /* RB is already available */
            {
                stat = RB_GetRecordXcon (rbHandle, &rec_xcon);

                XDEBUG_LOW_REPORT_1(0u, "RB_GetRecordXcon. stat:%u",stat);

                if (stat == X_OK)
                stat = RB_GetRbDriveLetter(rbHandle, drive_letter);

                XDEBUG_LOW_REPORT_1(0u, "RB_GetRbDriveLetter. stat:%u",stat);

                if (stat == X_OK)
                {
                    /* retrieve Record handle */
                    stat=Record_FindByXcon(rec_xcon, RECORD_HANDLE_ILLEGAL, &rec_handle);

                    XDEBUG_LOW_REPORT_1(0u, "Record_FindByXcon. stat:%u",stat);

                    if (stat==X_OK)
                    {
                        stat=RB_IsXconnActive(rec_xcon,&isActive);

                        XDEBUG_LOW_REPORT_1(0u, "RB_IsXconnActive. stat:%u",stat);
                    }

                    if ((stat==X_OK)&&(isActive==XTRUE))
                    {
                        /* retrieve file name */
                        stat=Record_GetFileName(rec_handle,rec_file_name);

                        XDEBUG_LOW_REPORT_1(0u, "Record_GetFileName. stat:%u",stat);

                        if (stat==X_OK)
                            stat = RB_ADDRbDriveLetterToFileName(drive_letter, rec_file_name, full_file_name);

                        XDEBUG_LOW_REPORT_2(0u, "rec_file_name:%s full_file_name:%s", rec_file_name, full_file_name);

                        /* retrieve the file duration */
                        if (stat==X_OK)
                        {
                            stat=PANEL_GetFileDuration((XUCHAR *)full_file_name,&follow_me_position_in_ms);

                            /* follow_me_position_in_ms is already has the absolute value from the time RB started,
                            so no need to add the last cut position */

                            XDEBUG_LOW_REPORT_1(0u, "rb:follow_me_pos_in_ms:%u", follow_me_position_in_ms);
                        }
                    }
                }
            }
            if(stat == X_OK)
            {
                /* Make Event locator */
                stat = PvrMakeEventLocatorFromServiceLocator(&src_loc);
            }
        }
        break;

        case PANEL_XCON_TYPE_PLAY:
        {
            /* retrieve rb play handle */
            stat = RB_FindByXconn(xcon,&rbHandle);

            if (stat == X_OK)
            {
                stat = RB_GetSource(rbHandle,&srcLocator);

                if (stat == X_OK)
                {
                    /* Make Event locator */
                    if ( XMW_LOCATOR_MakeFromLocatorEvent(
                                            &srcLocator,
                                            &src_loc)==XNULL )
                    {
                        stat = XSTATUS_ERROR;
                        XDEBUG_LOW_REPORT_0(0u, "play:unable to convert");
                    }

                    XDEBUG_LOW_REPORT_9 (0u, "PLAYBACK: srcLocator tag:%x [%x,%x : %x,%x : %x,%x: %x,%x]",
                                    srcLocator.tag,
                                    srcLocator.service_id[0], srcLocator.service_id[1],
                                    srcLocator.transport_stream_id[0],srcLocator.transport_stream_id[1],
                                    srcLocator.original_network_id[0],srcLocator.original_network_id[1],
                                    srcLocator.event_id[0],srcLocator.event_id[1]);

                    if(stat == X_OK)
                    {
                        stat = Play_FindByXcon(xcon,PLAY_HANDLE_ILLEGAL,&play_handle);

                        if(stat == X_OK)
                        {
                            stat = Play_GetPosition(play_handle,&follow_me_position_in_ms);
                            XDEBUG_LOW_REPORT_1(0u, "play:follow_me_pos_in_ms:%u", follow_me_position_in_ms);

                            if(stat == X_OK)
                            {
                                stat= Play_GetDest(play_handle,&dest_loc);

                                XDEBUG_LOW_REPORT_2 (0u, "PLAY:dest_loc Type:%x context_id:%x",
                                            dest_loc.type,
                                            dest_loc.type.context.context_id);
                            }
                        }
                    }
                }
                else
                {
                    XDEBUG_LOW_REPORT_1(0u, "follow me does not trigger for recorded content playback. stat:%d", stat);
                }
            }
        }
        break;

        default:
            XDEBUG_LOW_REPORT_1(0u, "invalid xcon type[%d] to start follow me..", xcon_type);
            break;
    }

    if (stat == X_OK)
    {
        XDEBUG_LOW_REPORT_1(0u, "Initiating Retain RB follow_me_pos_in_ms:%u", follow_me_position_in_ms);

        rb_start_param.start_param.rb_streaming.follow_me_pos_in_ms = follow_me_position_in_ms;
        rb_start_param.start_param.rb_streaming.retain_duration = RETAIN_DURATION_FOR_FOLLOW_ME;

        /* currently source locator as
            Service Locator--only when Follow Me initiated after RB started
            Event Locator-- when Follow me initiated before RB start or in RB playback
            */
        XMW_LOCATOR_Copy(
            &rb_start_param.start_param.rb_streaming.rb_src,
            &src_loc);

        TYPE2STR_Xlocator(
            &rb_start_param.start_param.rb_streaming.rb_src,
            (XSTRING)src_locator_string);
        XDEBUG_LOW_REPORT_1(0u, "Initiaing retain RB on event rb_src:%s", src_locator_string );

        XDEBUG_LOW_REPORT_9 (0u, "src_loc tag:%x [%x,%x : %x,%x : %x,%x :%x,%x]",
                rb_start_param.start_param.rb_streaming.rb_src.type.event.tag,
                rb_start_param.start_param.rb_streaming.rb_src.type.event.service_id[0],rb_start_param.start_param.rb_streaming.rb_src.type.event.service_id[1],
                rb_start_param.start_param.rb_streaming.rb_src.type.event.transport_stream_id[0],rb_start_param.start_param.rb_streaming.rb_src.type.event.transport_stream_id[1],
                rb_start_param.start_param.rb_streaming.rb_src.type.event.original_network_id[0],rb_start_param.start_param.rb_streaming.rb_src.type.event.original_network_id[1],
                rb_start_param.start_param.rb_streaming.rb_src.type.event.event_id[0],rb_start_param.start_param.rb_streaming.rb_src.type.event.event_id[1]);

        XMW_LOCATOR_Copy(
            &rb_start_param.start_param.rb_streaming.rb_dest,
            &dest_loc);

        XDEBUG_LOW_REPORT_3 (0u, "RB_Start: final dest_loc: Type:%x tag:%x context_id:%x",
            rb_start_param.start_param.rb_streaming.rb_dest.type,
            rb_start_param.start_param.rb_streaming.rb_dest.type.context.tag,
            rb_start_param.start_param.rb_streaming.rb_dest.type.context.context_id);

        stat = RBRetainerStart(&rb_start_param, &player_handle);

        if (stat == X_OK)
        {
            XDEBUG_LOW_REPORT_0(0u, "follow me is successfully triggered!");
        }
    }
    else
    {
        XDEBUG_LOW_REPORT_1(0u, "follow me is not triggered! stat:%d", stat );
        stat = XSTATUS_ERROR;
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
#endif

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetFollowMeInfo(_in_ XLOCATOR *pSrc, _out_ XPVR_FOLLOW_ME_INFO *pInfo)
{
    XDEBUG_DEFINE_FUNC("XPVR_GetFollowMeInfo")

    XSTATUS stat = XSTATUS_ERROR;

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    XDURATION follow_me_pos_in_ms = XDURATION_NULL;

    XDEBUG_EAPIENTER_0(0u, "");

    if (pInfo == NULL || pSrc == NULL)
    {
        XDEBUG_LOW_REPORT_0(0u, "Incorrect parameter");
        stat= XSTATUS_ERROR;
        return stat;
    }

    /* here, source locator is Service Locator for all cases..*/
    XDEBUG_LOW_REPORT_9 (0u, "pSrc tag:%x [%x,%x : %x,%x : %x,%x: %x,%x]",
                    pSrc->type.event.tag,
                    pSrc->type.event.service_id[0], pSrc->type.event.service_id[1],
                    pSrc->type.event.transport_stream_id[0],pSrc->type.event.transport_stream_id[1],
                    pSrc->type.event.original_network_id[0],pSrc->type.event.original_network_id[1],
                    pSrc->type.event.event_id[0],pSrc->type.event.event_id[1]);

    stat = RBRetainerGetFollowMePosition(pSrc, &follow_me_pos_in_ms);

    if(stat == X_OK)
    {
        pInfo->follow_me_position = follow_me_pos_in_ms;
        pInfo->is_follow_me = XTRUE;
    }
    else if (stat == XSTATUS_NOT_AVAILABLE)
    {
        stat = XSTATUS_OK;
        pInfo->follow_me_position = XDURATION_NULL;
        pInfo->is_follow_me = XFALSE;
    }
    else
    {
        stat = XSTATUS_ERROR;
    }

    XDEBUG_EAPIEXIT_2(0u, "follow_me_position:%u is_follow_me:%d",pInfo->follow_me_position, pInfo->is_follow_me);
#endif

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}


/* NOTE: speed and offset functions search only for the first playback on the given xconnection */
/*===========================================================================*/
PUBFUNC XSTATUS XPVR_SetSpeed(_in_ XCONNECTION xcon,   _in_ XLONG       speed )
{
    XDEBUG_DEFINE_FUNC("XPVR_SetSpeed")

        XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;

    PVR_HANDLE      pvr_handle;

    XDEBUG_EAPIENTER_2(0u, "xcon:%u, speed:%d", xcon, speed);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    if (stat == X_OK) {
        /* Obtain a handle to the object. */
        stat = PvrGetPvrHandle( xcon, PVR_PLAY | PVR_VOD_PLAY | PVR_LIVE, &pvr_handle);
        if (stat == X_OK) { /* If found... */
            switch (pvr_handle.pvr_type) {
                case PVR_PLAY:
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT					
                    stat = Play_SetSpeed (pvr_handle.pvr_internal_handle.play_handle, speed);
#else
			stat = PPlay_SetSpeed (pvr_handle.pvr_internal_handle.uplay_handle, speed);
#endif
                    break;

                case PVR_VOD_PLAY:
                    stat = VODPlay_SetSpeed (pvr_handle.pvr_internal_handle.VODPlay_handle, speed);
                    break;

                case PVR_LIVE:
                    stat = Live_SetSpeed(pvr_handle.pvr_internal_handle.live_handle, speed);
                    break;

                default:
                    stat = PVR_ERR_NOT_RUNNING;
                    break;
            }

        } 
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT		
		else if (stat == PLAY_ERR_NOT_FOUND) 
#else
		else if (stat == PPLAY_ERR_NOT_FOUND) 
#endif
		{
            stat = PVR_ERR_NOT_RUNNING;
        }
		
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetSpeed(_in_ XCONNECTION xcon, _out_ XLONG      *pSpeed )
{
    XDEBUG_DEFINE_FUNC("XPVR_GetSpeed")

        XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;
    PVR_HANDLE      pvr_handle;

    XDEBUG_EAPIENTER_1(0u, "xcon:%u", xcon);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* initialize return value */
    *pSpeed = 0;

    if (stat == X_OK) {
        /* Obtain a handle to the object. */
        stat = PvrGetPvrHandle( xcon, PVR_PLAY | PVR_VOD_PLAY | PVR_LIVE , &pvr_handle);
        if (stat == X_OK) { /* If found... */
            switch (pvr_handle.pvr_type) {
                case PVR_PLAY:
                    /* Call the play module to get the speed. */
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT	
                    stat = Play_GetSpeed (pvr_handle.pvr_internal_handle.play_handle, pSpeed);
#else
			stat = PPlay_GetSpeed (pvr_handle.pvr_internal_handle.uplay_handle, pSpeed);
#endif
                    break;

                case PVR_VOD_PLAY:
                    /* Call the VOD Play module to get the speed. */
                    stat = VODPlay_GetSpeed (pvr_handle.pvr_internal_handle.VODPlay_handle, pSpeed);
                    break;

                case PVR_LIVE:
                    /* Call the live module. */
                    stat = Live_GetSpeed (pvr_handle.pvr_internal_handle.live_handle, pSpeed);
                    break;

                default:
                    break;
            }
        }
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT		
		else if (stat == PLAY_ERR_NOT_FOUND) 
#else
		else if (stat == PPLAY_ERR_NOT_FOUND) 
#endif
		{
            /* No play or VOD Play or live found on the given xconnection - return error. */
            stat = PVR_ERR_NOT_RUNNING;
        }

    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_2(0u, "status:%d, speed:%d", stat, *pSpeed);

    return stat;

}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_SetPosition(_in_ XCONNECTION      xcon,
                                 _in_ XPOSITION_OFFSET origin, _in_ XLONG            position_in_ms )
{
    XDEBUG_DEFINE_FUNC("XPVR_SetPosition")

        XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;
    PVR_HANDLE      pvr_handle;

    XDEBUG_EAPIENTER_3(0u, "xcon:%u, origin:%d, position:%d", xcon, origin, position_in_ms);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    if (stat == X_OK) {
        /* Obtain a handle to the object. */
        stat = PvrGetPvrHandle( xcon, PVR_PLAY | PVR_VOD_PLAY|PVR_LIVE, &pvr_handle);
        if (stat == X_OK) { /* If found... */
            switch (pvr_handle.pvr_type) {
                case PVR_PLAY:
                    /* Call the play module. */
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT	
                    	stat = Play_SetPosition(pvr_handle.pvr_internal_handle.play_handle,origin, position_in_ms);
#else
			stat = PPlay_SetPosition(pvr_handle.pvr_internal_handle.uplay_handle,origin, position_in_ms);
#endif
                    break;

                case PVR_VOD_PLAY:
                    /* Call the VOD Play module. */
                    stat = VODPlay_SetPosition (pvr_handle.pvr_internal_handle.VODPlay_handle,
                        origin, position_in_ms);
                    break;

                case PVR_LIVE:
                    stat = Live_SetPosition(pvr_handle.pvr_internal_handle.live_handle,origin, position_in_ms);
                    break;

                default:
                    break;
            }
        }
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT		
		else if(stat == PLAY_ERR_NOT_FOUND) 
#else
		else if(stat == PPLAY_ERR_NOT_FOUND) 
#endif
		{
            /* if not found disk or VOD Play or live on the given xconnection - return error */
            stat = PVR_ERR_NOT_RUNNING;
        }
		
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;

}
/* 22032013: Change done for MRDVR CD:Bill On View Start */
/*===========================================================================*/
PUBFUNC XSTATUS  XPVR_StoreToCatalog( _in_ XPROGRAM_ID prog_id, XLONG last_play_pos)
{
    XDEBUG_DEFINE_FUNC("XPVR_StoreToCatalog")

    XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;

    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;  /* program handle for the program to stop */

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }
    /* fetch handle to the DB for the program */
    if (stat == X_OK)
    {
        stat = PVR_GetCatalogHandle (&cat_handle);
    }
    if (stat == X_OK)
    {
        stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
    }
    if(stat == X_OK)
    {
       stat = XCATALOG_SetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_LAST_POSITION, last_play_pos);
    }
    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_PlaySetTriggerOffset(
                        _in_    XCONNECTION         play_handle,
                        _in_    XLONG               position_in_secs,
                        _in_    XPOSITION_OFFSET    position_offset,
                        _in_    XUSHORT             user_param,
                        _in_    XPVR_OFFSET_NOTIFY_TYPE                 notification_type  )
{
    XDEBUG_DEFINE_FUNC("XPVR_PlaySetTriggerOffset")

    XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;
    PVR_HANDLE      pvr_handle;

    XDEBUG_EAPIENTER_5(
        0u,
        "xcon:%u, position_in_secs:%d, position_offset:%d user_param:%d notification_type:%d",
        play_handle,
        position_in_secs,
        position_offset,
        user_param,
        notification_type);

    stat = PSC_GetFatalError();

    XDEBUG_LOW_REPORT_3 (0u, "play_handle:%d position:%d offset:%d",play_handle, position_in_secs, position_offset );

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    if (stat == X_OK) {
        /* Obtain a handle to the object. */
        stat = PvrGetPvrHandle( play_handle, PVR_PLAY | PVR_VOD_PLAY|PVR_LIVE, &pvr_handle);

        if ((stat == X_OK) && (pvr_handle.pvr_type==PVR_PLAY)){
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            XDEBUG_LOW_REPORT_5 (0u,
                        "Calling Play_SetTriggerOffset play_handle:%d, position_in_secs:%d, position_offset:%d, user_param:%d, notification_type:%d",
                        pvr_handle.pvr_internal_handle.play_handle,
                        position_in_secs,
                        position_offset,
                        user_param,
                        notification_type);

            stat = Play_SetTriggerOffset (pvr_handle.pvr_internal_handle.play_handle, position_in_secs, position_offset, user_param, notification_type );
#else
            XDEBUG_LOW_REPORT_5 (0u,
                        "Calling PPlay_SetTriggerOffset uplay_handle:%d, position_in_secs:%d, position_offset:%d, user_param:%d, notification_type:%d",
                        pvr_handle.pvr_internal_handle.uplay_handle,
                        position_in_secs,
                        position_offset,
                        user_param,
                        notification_type );

            stat = PPlay_SetTriggerOffsetEx(pvr_handle.pvr_internal_handle.uplay_handle,
                        position_in_secs,
                        position_offset,
                        user_param,
                        notification_type );
#endif	/* XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT */
        }
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
        else if(stat == PLAY_ERR_NOT_FOUND)
#else
        else if(stat == PPLAY_ERR_NOT_FOUND)
#endif
        {
            XDEBUG_LOW_REPORT_1 ( 0u, "PlayHandle:%d not found", pvr_handle );

            /* if not found disk or VOD Play or live on the given xconnection - return error */
            stat = XSTATUS_CONNECTION_ISNT_USED;
        }
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/* 22032013: Change done for MRDVR CD:Bill On View End*/
/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetRecordTime(_in_  XCONNECTION play_xcon,
                                   _out_ XTIME    *pRecord_time )
{
    XDEBUG_DEFINE_FUNC("XPVR_GetRecordTime")

        XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;
    XLONG   offset = 0;
    PVR_HANDLE  pvr_handle;

    XDEBUG_EAPIENTER_1(0u, "play_xcon:%u", play_xcon);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* initialize return value */
    pRecord_time->time = 0;
    pRecord_time->milli = 0;

    if (stat == X_OK) {
        /* Obtain a handle to the object. */
        stat = PvrGetPvrHandle (play_xcon, PVR_PLAY | PVR_VOD_PLAY, &pvr_handle);
        if (stat == X_OK) {
            switch(pvr_handle.pvr_type) {
                case PVR_PLAY:
                    #ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                        stat = Play_GetOffsetAndRecordTime (pvr_handle.pvr_internal_handle.play_handle,
                            &offset, pRecord_time);
                    #else
                        stat = PPlay_GetOffsetAndRecordTime (pvr_handle.pvr_internal_handle.uplay_handle,
                            &offset, pRecord_time);
                    #endif

                    break;
                    /* Detect an invalid request */
                case PVR_VOD_PLAY:  /* If found: param error */
                    stat = PVR_ERR_PARAM_ERROR;
                    break;

                default:
                    break;
            }
        }
        #ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            else if (stat == PLAY_ERR_NOT_FOUND)
        #else
            else if (stat == PPLAY_ERR_NOT_FOUND)
        #endif
        {  /* If not found... */
            stat = PVR_ERR_NOT_RUNNING;
        }
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_3(0u, "status:%d, record time:(time:%u, milli:%u)", stat, pRecord_time->time, pRecord_time->milli);
    return stat;
}

/*===========================================================================*/
XSTATUS XPVR_GetProgramStartEndRecordTime(  _in_ XPROGRAM_ID prog_id,
                                            _out_ XTIME *pStartTime,
                                            _out_ XTIME *pEndTime)
{
    XDEBUG_DEFINE_FUNC("XPVR_GetProgramStartEndRecordTime")

    XSTATUS      stat = X_OK;
    XSTATUS      handle_stat = X_ERROR;
    XCATHANDLE   cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE  prog_handle = XPROGHANDLE_ILLEGAL;
    static XTIME zero_time  = XTIME_ZERO;
    #ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    XUCHAR file_name[XFILE_FULL_PATH_NAME_MAX_LEN];
    #else
    XUCHAR file_name[XFILE_NAME_MAX_LEN]; /* name of the program file */
    #endif

    XDEBUG_EAPIENTER_1(0u, "prog_id:%u", prog_id);

    *pStartTime = zero_time;
    *pEndTime   = zero_time;

    if (stat == X_OK) {
        stat = PVR_GetCatalogHandle (&cat_handle);
    }

    if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
        stat = handle_stat;
    }

    if (stat == X_OK) {
        if (EVENT_IsRecorded(cat_handle, prog_handle) ||
            EVENT_IsRecording(cat_handle, prog_handle))
        {
           if(stat == X_OK)
            {
#ifndef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
            stat = CATALOG_GetProgramFileName (cat_handle, prog_handle, file_name);
#else
            stat = XPVR_GetFileNameProperty(cat_handle, prog_handle, file_name);
#endif
            }
#ifndef XTVSER_ENABLE_ANDROID_PLATFORM
            if (stat == X_OK) {
                stat = MetaSrvGetBeginAndEndAnsiTimeByDir (
                            (META_FILE_DIR)file_name,
                            &pStartTime->time,
                            &pEndTime->time);
                XDEBUG_LOW_REPORT_1(0u,"MetaSrvGetBeginAndEndAnsiTimeByDir called : prog_id %d\n", prog_id);

            }
#endif
        } else {
            stat = XSTATUS_EVENT_FAIL;
        }
    }


    if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
    }

    XDEBUG_EAPIEXIT_5(0u, "status:%d. start:(time:%u, milli:%u), end:(time:%u, milli:%u)",
        stat, pStartTime->time, pStartTime->milli, pEndTime->time, pEndTime->milli);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetPosition(_in_  XCONNECTION xcon, _out_ XLONG *pPosition_in_ms )
{
    XDEBUG_DEFINE_FUNC("XPVR_GetPosition")

    XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;
    PVR_HANDLE  pvr_handle;

    XDEBUG_EAPIENTER_1(0u, "xcon:%u", xcon);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* initialize return value */
    *pPosition_in_ms = 0;

    if (stat == X_OK) {
        /* Obtain a handle to the object. */
        stat = PvrGetPvrHandle( xcon, PVR_PLAY | PVR_VOD_PLAY|PVR_LIVE, &pvr_handle);
        if (stat == X_OK) { /* If found... */
            switch (pvr_handle.pvr_type) {
                case PVR_PLAY:
                    /* Call the play module. */
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT	
                    stat = Play_GetPosition (pvr_handle.pvr_internal_handle.play_handle,pPosition_in_ms);
#else
                    stat = PPlay_GetPosition (pvr_handle.pvr_internal_handle.uplay_handle,pPosition_in_ms);
#endif
                    break;

                case PVR_VOD_PLAY:
                    /* Call the VOD Play module. */
                    stat = VODPlay_GetPosition (pvr_handle.pvr_internal_handle.VODPlay_handle,
                        pPosition_in_ms);
                    break;

                case PVR_LIVE:
                    /* Call the live module. */
                    stat = Live_GetPosition (pvr_handle.pvr_internal_handle.live_handle,
                    pPosition_in_ms);
                    break;

                default:
                    break;
            }
        }
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT		
		else if (stat == PLAY_ERR_NOT_FOUND)
#else
		else if (stat == PPLAY_ERR_NOT_FOUND)
#endif
		{
            /* If play or VOD Play or live not found on the given xconnection - return error. */
            stat = PVR_ERR_NOT_RUNNING;
        }
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }
    XDEBUG_EAPIEXIT_2(0u,"status:%d, position:%d", stat, *pPosition_in_ms);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetOffsetBasedPosition(_in_  XCONNECTION xcon,_in_ XPOSITION_OFFSET from_where, _out_ XLONG *pPosition_in_ms )
{
    XDEBUG_DEFINE_FUNC("XPVR_GetOffsetBasedPosition")

        XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;
    PVR_HANDLE  pvr_handle;

    XDEBUG_EAPIENTER_1(0u, "xcon:%u", xcon);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* initialize return value */
    *pPosition_in_ms = 0;

    if (stat == X_OK) {
        /* Obtain a handle to the object. */
        stat = PvrGetPvrHandle( xcon,PVR_LIVE, &pvr_handle);
        if (stat == X_OK) { /* If found... */
            switch (pvr_handle.pvr_type) {

                case PVR_LIVE:
                    /* Call the live module. */
                    stat = Live_GetOffsetBasedPosition (pvr_handle.pvr_internal_handle.live_handle,
                                                from_where,pPosition_in_ms);
                    break;

                default:
                    break;
            }
        }else if (stat == X_ERROR) {
            /* If play or VOD Play or live not found on the given xconnection - return error. */
            stat = PVR_ERR_NOT_RUNNING;
        }
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }
    XDEBUG_EAPIEXIT_2(0u,"status:%d, position:%d", stat, *pPosition_in_ms);

    return stat;
}

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetPlayInterruptionReason (_in_  XCONNECTION play_xcon,
                                                _out_ XRECORD_REASON *pLast_reason)
{
    XDEBUG_DEFINE_FUNC("XPVR_GetPlayInterruptionReason")

        XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;

    PVR_HANDLE  pvr_handle;

    XDEBUG_EAPIENTER_1(0u, "xcon:%u", play_xcon);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* Initialize the return value. */
    *pLast_reason = E_REC_ERR_REASON_OKAY;

    if (stat == X_OK) {
        stat = PvrGetPvrHandle (play_xcon, PVR_PLAY | PVR_VOD_PLAY, &pvr_handle);

        if (stat == X_OK) {
            switch(pvr_handle.pvr_type) {
                case PVR_PLAY:
                    /* Get the stored reason for the (last) interruption. */
                    stat = Play_GetInterruptionReason (pvr_handle.pvr_internal_handle.play_handle,
                        pLast_reason);
                    break;

                    /* Detect an invalid request */
                case PVR_VOD_PLAY: /* If found: param error */
                    stat = PVR_ERR_PARAM_ERROR;
                    break;

                default:
                    break;
            }

        } 
		else if (stat == PLAY_ERR_NOT_FOUND)
		{  /* If not found... */
            stat = PVR_ERR_NOT_RUNNING;
        }
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_2(0u,"status:%d, last reason:%d", stat, *pLast_reason);
    return stat;
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetNewPvrRbHandle(_out_ XPVR_RB_HANDLE *rbPvrHandle)
{
    static XPVR_RB_HANDLE pvrRbHandl = 0;

    XSTATUS stat = X_OK;

    /* Range: 1 - 254:  Stored as an XUCHAR in the properties database. */

    pvrRbHandl++;

    if (pvrRbHandl == 255) {/* illegal */
        pvrRbHandl = 1;
    }

    *rbPvrHandle = pvrRbHandl;

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XPVR_RB_StartReviewBuffer ( _in_ XLOCATOR           *pSrc,
                                           _in_ XLOCATOR            *pDest,
                                           _in_ XPVR_RB_CONFIG      *pRb_config,
                                           _out_ XPVR_RB_HANDLE *pRb_handle)
{
    XDEBUG_DEFINE_FUNC("XPVR_RB_StartReviewBuffer")
    XSTATUS     stat = X_OK;
    XSTATUS pbag_stat = X_OK;
    XSTATUS     pvr_lock_stat = X_ERROR;
    RB_HANDLE   rbHndl=RB_HANDLE_ILLEGAL;
    PBAG_HANDLE pbag_handle = PBAG_HANDLE_ILLEGAL;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing src */
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR (pSrc, src_str);
    TYPE2STR_EAPI_XLOCATOR (pDest, dest_str);

    RB_GetDefaultRBConfigValues(pRb_config);

    XDEBUG_EAPIENTER_6(0u,"src:%s, dest:%s, version:%d, split_duration:%d, buffer_size:%d, timer_cut_duration:%d",
        src_str, dest_str, pRb_config->version, pRb_config->split_duration, pRb_config->buffer_size, pRb_config->timer_cut_duration);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* Verify that there is no RB already running on the destination. */
    if (stat == X_OK) {
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
        stat = RB_FindByDestinationEx(pDest,pRb_config->ClientProfile,&rbHndl);
#else
        stat = RB_FindByDestination(pDest, &rbHndl);
#endif

        if ((stat == X_OK) && (rbHndl != RB_HANDLE_ILLEGAL)) {
            XDEBUG_ASSERT_ZERO("Already a RB on the destination.\n");
            stat = X_ERROR;
        }

        /* Reset the stat so that RB Start proceeds normally. */
        if (stat == RB_ERR_NOT_FOUND) {
            stat = X_OK;
        }
    }

    /* call RB module to start */
    if (stat == X_OK) {
        pbag_stat = Rb_Pbag_CreateFromRbConfig( &pbag_handle, pRb_config);
        stat = pbag_stat;
    }

    if( X_OK == stat )
    {
        XDEBUG_LOW_REPORT_1(0u,"Calling RB_Start pbag_handle=%d\n",pbag_handle);
        stat = RB_Start (pSrc, pDest, pbag_handle, &rbHndl);
    }

    if( X_OK == pbag_stat )
    {
        pbag_stat = Rb_Pbag_Destroy( pbag_handle );
    }

    if (stat == X_OK)
        stat = RB_GetPvrRbHandle(rbHndl, pRb_handle);

    XDEBUG_LOW_REPORT_2(0u,"rbPvrHndl=%d,rbHndl=%d\n",*pRb_handle,rbHndl);

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_2(0u, "status:%d, rb_handle:%u", stat, *pRb_handle);

    return stat;
}

PUBFUNC XSTATUS XPVR_RB_StartReviewBufferEx(
            _in_  XLOCATOR      *pSrc,
            _in_ XLOCATOR           *pDest,
            _in_  XPVR_RB_PARAMS_HANDLE       rb_params,
            _out_ XPVR_RB_HANDLE           *pRb_handle)
{
    XDEBUG_DEFINE_FUNC("XPVR_RB_StartReviewBufferEx")
    XSTATUS     stat = X_OK;
    XSTATUS     pvr_lock_stat = X_ERROR;
    RB_HANDLE   rbHndl=RB_HANDLE_ILLEGAL;
    XPVR_RB_CONFIG rb_config;
    XBOOL       split_duration_flag=XFALSE;
    XBOOL       buffer_size_flag=XFALSE;
    XBOOL       timer_cut_duration_flag=XFALSE;
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
    XBOOL       IsClientProfileSet = XFALSE;
#endif
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing src */
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR (pSrc, src_str);
    TYPE2STR_EAPI_XLOCATOR (pDest, dest_str);

    XDEBUG_EAPIENTER_3(0u,"src:%s, dest:%s, rb_params:%u", src_str, dest_str, rb_params);

    if( rb_params == XPVR_RB_PARAMS_HANDLE_ILLEGAL )
    {
        stat = XSTATUS_INVALID_PARAMS;
    }

    if(stat == X_OK)
    {
    /* get default values for rb_config and assign to each
        unset field of pbag its default value*/
        RB_GetDefaultRBConfigValues(&rb_config);

#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
        Rb_Pbag_GetAllSetItems((PBAG_HANDLE)rb_params,
            XNULL,
            &split_duration_flag,
            XNULL,
            &buffer_size_flag,
            XNULL,
            &timer_cut_duration_flag,
            XNULL,
            &IsClientProfileSet,
            XNULL,
            XNULL);
#else
        Rb_Pbag_GetAllSetItems((PBAG_HANDLE)rb_params,
            XNULL,
            &split_duration_flag,
            XNULL,
            &buffer_size_flag,
            XNULL,
            &timer_cut_duration_flag);
#endif
        if(split_duration_flag==XFALSE)
        {
            Rb_Pbag_SetSplitDuration((PBAG_HANDLE)rb_params, rb_config.split_duration);
        }
        if(buffer_size_flag==XFALSE)
        {
            Rb_Pbag_SetBufferSize((PBAG_HANDLE)rb_params, rb_config.buffer_size);
        }
        if(timer_cut_duration_flag==XFALSE)
        {
            Rb_Pbag_SetTimerCutDuration((PBAG_HANDLE)rb_params, rb_config.timer_cut_duration);
        }
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
        if(IsClientProfileSet==XFALSE)
        {
            Rb_Pbag_SetClientProfile((PBAG_HANDLE) rb_params, rb_config.ClientProfile);
        }
#endif
    }
    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* Verify that there is no RB already running on the destination. */
    if (stat == X_OK) {
#ifdef XTVSER_FEATURE_RBSTREAMING_SUPPORT
        stat = RB_FindByDestinationEx(pDest,rb_config.ClientProfile,&rbHndl);
#else
        stat = RB_FindByDestination(pDest, &rbHndl);
#endif
        if ((stat == X_OK) && (rbHndl != RB_HANDLE_ILLEGAL)) {
            XDEBUG_ASSERT_ZERO("Already a RB on the destination.\n");
            stat = X_ERROR;
        }

        /* Reset the stat so that RB Start proceeds normally. */
        if (stat == RB_ERR_NOT_FOUND) {
            stat = X_OK;
        }
    }

    /* call RB module to start */

    if( X_OK == stat )
    {
        /*by default; rb access mode is set to record; this is starting of review buffer;
        need just the record fucntionality at this point*/
        stat = RB_Start (pSrc, pDest, ((PBAG_HANDLE)rb_params), &rbHndl);
    }

    if (stat == X_OK)
        stat = RB_GetPvrRbHandle(rbHndl, pRb_handle);

    XDEBUG_LOW_REPORT_2(0u,"rbPvrHndl=%d,rbHndl=%d\n",*pRb_handle,rbHndl);

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_2(0u, "status:%d, rb_handle", stat, *pRb_handle);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_RB_StopReviewBuffer (_in_ XPVR_RB_HANDLE rb_handle)
{
    XDEBUG_DEFINE_FUNC("XPVR_RB_StopReviewBuffer")

        XSTATUS     stat = X_OK;
    RB_HANDLE   rbHndl=RB_HANDLE_ILLEGAL;

    XDEBUG_EAPIENTER_1(0u, "rb_handle:%u", rb_handle);

    stat = PSC_GetFatalError();

    if (stat == X_OK) {
        stat = RB_GetHandleByPvrRbHandle(rb_handle, &rbHndl);
    }

    /* call RB module */
    if (stat == X_OK) {
        stat = RB_Stop (rbHndl);
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}
/*===========================================================================*/
XSTATUS XPVR_RB_CleanupReviewBuffer (   _in_ XPVR_RB_HANDLE     rb_handle)
{
    XDEBUG_DEFINE_FUNC("XPVR_RB_CleanReviewBuffer")

    XSTATUS     stat = X_OK;
    RB_HANDLE   rbHndl=RB_HANDLE_ILLEGAL;
    XMSG        msg;

    XDEBUG_EAPIENTER_1(0u, "rb_handle:%u", rb_handle);

    stat = PSC_GetFatalError();

    if (stat == X_OK)
    {
        stat = RB_GetHandleByPvrRbHandle(rb_handle, &rbHndl);
    }

    if(stat == RB_ERR_NOT_FOUND)
    {
    XDEBUG_ERROR_1( 0u,"did not find RB handle %d", rb_handle);
        return XSTATUS_INVALID_HANDLE;
    }

    /* Send the request message to RB module */
    if (stat == X_OK) {
        msg.XTYPE=E_PSC_NOTIFY_INTERNAL_RB_CLEAN_FILE_REQUEST;
        msg.info.l[0]=rbHndl;
        stat=PvrSendMessage(&msg);
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}
/*===========================================================================*/

XSTATUS XPVR_RBParamsSetSplitDuration (XPVR_RB_PARAMS_HANDLE rb_params, XDURATION split_duration)
{
    XDEBUG_DEFINE_FUNC("XPVR_RBParamsSetSplitDuration")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "rb_params:%u, split_duration:%d", rb_params, split_duration);

    stat = Rb_Pbag_SetSplitDuration((PBAG_HANDLE) rb_params, split_duration);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

XSTATUS XPVR_RBParamsSetBufferSize (XPVR_RB_PARAMS_HANDLE rb_params, XDURATION buffer_size)
{
    XDEBUG_DEFINE_FUNC("XPVR_RBParamsSetBufferSize")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "rb_params:%u, buffer_size:%d", rb_params, buffer_size);

    stat =  Rb_Pbag_SetBufferSize((PBAG_HANDLE) rb_params, buffer_size);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

XSTATUS XPVR_RBParamsSetTimerCutDuration (XPVR_RB_PARAMS_HANDLE rb_params, XDURATION timer_cut_duration)
{
    XDEBUG_DEFINE_FUNC("XPVR_RBParamsSetTimerCutDuration")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "rb_params:%u, timer_cut_duration:%d", rb_params, timer_cut_duration);

    stat =  Rb_Pbag_SetTimerCutDuration((PBAG_HANDLE) rb_params, timer_cut_duration);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

XSTATUS XPVR_RBParamsCreate (XPVR_RB_PARAMS_HANDLE *pRb_params /* \XRPC OUT */)
{
    XDEBUG_DEFINE_FUNC("XPVR_RBParamsCreate")

    XSTATUS stat = XSTATUS_OK;

    stat =  Rb_Pbag_Create((PBAG_HANDLE *) pRb_params);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, rb_params:%u", stat, *pRb_params);
    return stat;
}

XSTATUS XPVR_RBParamsDestroy (XPVR_RB_PARAMS_HANDLE rb_params)
{
    XDEBUG_DEFINE_FUNC("XPVR_RBParamsDestroy")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "rb_params:%u", rb_params);

    stat =  Rb_Pbag_Destroy((PBAG_HANDLE) rb_params);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_IsInReviewBufferDepth (_in_ XCONNECTION rb_play_xconn,
                                            _out_ XBOOL * pb_IsInRBDepth)
{
    XDEBUG_DEFINE_FUNC("XPVR_IsInReviewBufferDepth")

        XSTATUS     stat = X_OK;

    XDEBUG_EAPIENTER_1(0u, "xcon:%u", rb_play_xconn);

    stat = PSC_GetFatalError();

    /* call RB module */
    if (stat == X_OK) {
        stat = RB_IsInDepth (rb_play_xconn, pb_IsInRBDepth);
    }

    XDEBUG_EAPIEXIT_2(0u, "status:%d, is_in_rb_depth:%s", stat, XBOOL_TO_STRING(*pb_IsInRBDepth));

    return stat;
}

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
/*===========================================================================*/
PUBFUNC XSTATUS XPVR_RB_StartPlayReviewBuffer(
    _in_  XPVR_RB_HANDLE    rb_handle,
    _in_  XLOCATOR          *pPlay_dest,
    _in_  XLONG             speed,
    _in_  XPOSITION_OFFSET  origin,
    _in_  XLONG             position_in_ms,
    _out_ XCONNECTION       *pRb_play_xcon )
{
    XDEBUG_DEFINE_FUNC("XPVR_RB_StartPlayReviewBuffer")

        XSTATUS         stat = X_OK;
    XSTATUS         pvr_lock_stat = X_ERROR;
    XLOCATOR        dest;

    XLOCATOR_EVENT  srcLocator;
    RB_HANDLE       rbHndl=RB_HANDLE_ILLEGAL;
    E_JOB_PRIORITY  live_priority = E_JOB_PRIORITY_INVALID;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR play_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    PBAG_HANDLE     pbag_handle = PBAG_HANDLE_ILLEGAL;
    XSTATUS         pbag_stat = X_OK;
    XLOCATOR        temp_locator1;
    LIVE_HANDLE     live_handle;
#endif

    TYPE2STR_EAPI_XLOCATOR (pPlay_dest, play_str);

    XDEBUG_EAPIENTER_5(0u, "rb_handle:%u, play locator:%s, speed:%d, origin:%d, position:%d",
        rb_handle, play_str, speed, origin, position_in_ms);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    if (stat == X_OK) {
        stat = RB_GetHandleByPvrRbHandle(rb_handle, &rbHndl);
    }

    /* search for the RB object */
    if (stat == X_OK) {
        stat = RB_GetSource(rbHndl, &srcLocator);
    }

    /* Get the destination */
    if (stat == X_OK) {
        stat = RB_GetDestination(rbHndl, &dest);
    }

#ifdef XTVSER_CONFIG_PROJECT_DIRECTV
    /* In DirecTV there is a different priority for a live tuner.
    Note: This should be removed when PSC will work with RCM */
    live_priority = 0x50000000;
#error "this patch should be in RCM"
#else
    live_priority = E_JOB_PRIORITY_LIVE_VIEWING;
#endif
    /*
     * Change live to allocate tuner only in order to provide decoder for playback.
     *  EPG is reasonable for allocate Tuner when leaving playback
     */
    /* Note: only live_priority is used, not running_priority (the second priority setting in the Pbag) */
    /* ??? REUVEN: do know if it should be taken care by PVR module */

    /* call RB module to start playback */
    if (stat == X_OK) {

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT

        pbag_stat = Live_Pbag_CreateFullPbag(
                                    &pbag_handle,
                                    F_XPVR_LIVE_TUNER_ALLOCATE,
                                    F_XPVR_LIVE_STRATEGY_MONITOR,
                                    live_priority,
                                    live_priority,
                                    0,
                                    XSTOP_MODE_DEFAULT,
                                    XPVR_IP_LIVE_SPEED_ILLEGAL,
                                    XPVR_IP_LIVE_ORIGIN_ILLEGAL,
                                    XPVR_IP_LIVE_OFFSET_ILLEGAL,
                                    XPVR_LIVE_TYPE_RB/*Live type*/);
        stat = pbag_stat;

        XDEBUG_LOW_REPORT_1 (0u, "starting live stat:%d", stat );

        if( X_OK == pbag_stat )
        {
            stat = LIVE_Start(
                        XMW_LOCATOR_MakeFromLocatorEvent(&srcLocator, &temp_locator1),
                        pPlay_dest,
                        pbag_handle,
                        &live_handle );
        }

        XDEBUG_LOW_REPORT_1 (0u, "After starting live stat:%d", stat );

        if( X_OK == pbag_stat )
        {
            pbag_stat = Live_Pbag_Destroy( pbag_handle );
        }

        /*There are edge cases that we can recieve a conflict (SKY CQ95488)*/
        XDEBUG_ASSERT ((stat == X_OK) || (stat == XSTATUS_TUNER_CONFLICT));

        stat = RB_Play ((XLOCATOR *)&srcLocator,rbHndl, pPlay_dest, speed, origin, position_in_ms, XDURATION_NULL, XDURATION_NULL,XFALSE );
#else
        stat = RB_Play (rbHndl, pPlay_dest, speed, origin, position_in_ms);
#endif
    }
    /* obtain playback connection */
    if (stat == X_OK) {
        stat = RB_GetPlayXcon (rbHndl, pRb_play_xcon);
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_2(0u, "status:%d, xcon:%u", stat, *pRb_play_xcon);

    return stat;
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_RB_GetReviewBufferInfo (
    _in_ XPVR_RB_HANDLE rb_handle,
    _out_ XPVR_RB_INFO *pRb_info)
{
    XDEBUG_DEFINE_FUNC("XPVR_RB_GetReviewBufferInfo")

        XSTATUS     stat = X_OK;
    XSTATUS     pvr_lock_stat = X_ERROR;
    RB_HANDLE   rbHndl=RB_HANDLE_ILLEGAL;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
    int i = 0;
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    XDEBUG_EAPIENTER_1(0u, "rb_handle:%u", rb_handle);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    if (stat == X_OK)
        stat = RB_GetHandleByPvrRbHandle(rb_handle, &rbHndl);

    if (stat == X_OK && rbHndl!=RB_HANDLE_ILLEGAL){
        stat = RB_GetProgram(rbHndl, &(pRb_info->current_prog_id));
        if (stat == X_OK)
            stat = RB_GetDestination(rbHndl, &(pRb_info->dest));
        if (stat == X_OK)
            stat = RB_GetNumSaveItems (rbHndl, &(pRb_info->num_save_items), &(pRb_info->num_items));
        if (stat == X_OK){
            stat = RB_GetRecordXcon (rbHndl, &(pRb_info->rec_xcon[0]));
            if (stat == X_OK)
                pRb_info->num_rec_xcons = 1;
        }
        if (stat == X_OK){
            stat = RB_GetPlayXcon (rbHndl, &(pRb_info->play_xcon[0]));
            if (stat == X_OK)
                pRb_info->num_play_xcons = 1;
        }
    }

    /* Unlock the PVR module data. */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    TYPE2STR_EAPI_XLOCATOR (&(pRb_info->dest), dest_str);

    for (i=0; i<pRb_info->num_rec_xcons; i++) {
        XDEBUG_EAPIEXIT_2(0u, "rec_xcon[%d]:%u", i, pRb_info->rec_xcon[i]);
    }
    for (i=0; i<pRb_info->num_play_xcons; i++) {
        XDEBUG_EAPIEXIT_2(0u, "play_xcon[%d]:%u", i, pRb_info->play_xcon[i]);
    }
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    XDEBUG_EAPIEXIT_7(0u, "status:%d, dest:%s, num_rec_xcons:%d, num_play_xcons:%d, current_prog_id:%u"
        "num_items:%d, num_save_items:%d", stat, dest_str, pRb_info->num_rec_xcons, pRb_info->num_play_xcons,
        pRb_info->current_prog_id, pRb_info->num_items, pRb_info->num_save_items);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_IsXconUsedByReviewBuffer (_in_ XCONNECTION xcon, _out_ XBOOL *pIsUsed)
{
    XDEBUG_DEFINE_FUNC("XPVR_IsXconUsedByReviewBuffer")

        XSTATUS     stat = X_OK;
    XSTATUS     pvr_lock_stat = X_ERROR;
    RB_HANDLE   rb_handle = RB_HANDLE_ILLEGAL;  /* handle to the RB module for the given Review Buffer */

    XDEBUG_EAPIENTER_1(0u, "xcon:%u", xcon);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    *pIsUsed = XFALSE;

    if (stat==X_OK && xcon!=XCONNECTION_INVALID){
        stat=RB_FindByXconn(xcon,&rb_handle);
        if (stat == RB_ERR_NOT_FOUND) {
            stat=X_OK;
        }
        else if (rb_handle != RB_HANDLE_ILLEGAL){
            *pIsUsed = XTRUE;
        }
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_2(0u, "status:%d, is used:%s", stat, XBOOL_TO_STRING(*pIsUsed));

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_QueryMWInfo (_in_  XCONNECTION  connection,
                                  _out_ MW_XCONN_INFO *pMW_xconn_info)
{
    XDEBUG_DEFINE_FUNC("XPVR_QueryMWInfo")

        XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_1(0u, "xcon:%u", connection);


    /* call panel directly to obtain MW specific info */
    if (stat == X_OK) {
        stat = PANEL_GetXconMWInfo (connection, pMW_xconn_info);
    }

    XDEBUG_EAPIEXIT_2(0u, "status:%d, mw_xconn_info:0x%p", stat, pMW_xconn_info);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_QueryStreamComponent (_in_  XCONNECTION  connection,
                                           _in_  MW_STREAM_COMPONENT_REF *pComponent_ref,
                                           _out_ XBOOL *pIs_present,
                                           _out_ MW_STREAM_COMPONENT_DATA *pComponent_data)
{
    XDEBUG_DEFINE_FUNC("XPVR_QueryStreamComponent")

        XSTATUS stat = X_OK;
    MW_STREAM_COMPONENT_DATA componentData;

    XDEBUG_EAPIENTER_2(0u, "xcon:%u, comp ref:0x%p", connection, pComponent_ref);

    stat = PSC_GetFatalError();

    /* call panel directly to obtain MW stream component specific info */
    if (stat == X_OK) {
        stat = PANEL_GetStreamComponentInfo (connection, pComponent_ref, pIs_present, &componentData);
    }

    if (stat == X_OK) {
        memcpy(pComponent_data, &(componentData), sizeof(MW_STREAM_COMPONENT_DATA));
    }
    else {
        memset(pComponent_data, 0, sizeof (MW_STREAM_COMPONENT_DATA));
    }

    XDEBUG_EAPIEXIT_3(0u, "status:%d, is_preset:%s, component_data:0x%p",
        stat, XBOOL_TO_STRING(*pIs_present), pComponent_data);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetXconnInfo (XCONNECTION connection, XPVR_XCON_INFO *pXcon_info)
{
    XDEBUG_DEFINE_FUNC("XPVR_GetXconnInfo")

        XSTATUS             stat       = X_OK;
    XSTATUS             pvr_lock_stat = X_ERROR;
        XINIT_STATE         pState;
    PANEL_XCON_STATUS   con_status = PANEL_XCON_STATUS_UNDEFINED; /* status of the given connection */
    PANEL_XCON_TYPE     con_type   = PANEL_XCON_TYPE_UNDEFINED;   /* type of the given connection */
    PVR_HANDLE          pvr_handle;
    XBOOL is_mrdvr = XFALSE; /* Session is MRDVR */
    XBOOL is_abrVod = XFALSE; /* Session is abrvod*/

    XDEBUG_EAPIENTER_1(0u, "xcon:%u", connection);



    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PVR_Lock();
        stat = pvr_lock_stat;
    }

    XINIT_GetState(&pState);

    XDEBUG_HIGH_REPORT_1(0u,"PVRINT: pState=%d", pState);

    if(pState == E_XINIT_STATE_PVR_MODE)
    {
        /* Verify the input handle, and get an internal handle to the object. */
        stat = PvrGetPvrHandle (connection, PVR_ALL, &pvr_handle);
    }
    else if(pState == E_XINIT_STATE_PVR_INITIALIZED)
    {
        /*check if there is play connection, also check for live*/
        stat = PvrGetPvrHandle (connection, (PVR_PLAY | PVR_LIVE), &pvr_handle);
    }
    else
    {
#ifdef XTVSER_FEATURE_SUPPORT_PLAY_IN_LIVE
        stat = PvrGetPvrHandle (connection, (PVR_PLAY | PVR_LIVE), &pvr_handle);
#else
        stat = PvrGetPvrHandle (connection, PVR_LIVE, &pvr_handle);
#endif
    }
    XDEBUG_HIGH_REPORT_2(0u,"con_status: %d, con_type: %d", con_status,con_type);
    /* Obtain the panel data. */
    if (stat == X_OK) {
        stat = PANEL_GetXConStatus(connection, &con_status);
    }
    if (stat == X_OK) {
        stat = PANEL_GetXConType (connection, &con_type);
    }

    /* Call other PVR functions to obtain information. */
    if (stat == X_OK) {
        switch (con_type) {
            case PANEL_XCON_TYPE_UNDEFINED :
                pXcon_info -> xcon_type = XPVR_XCON_TYPE_UNDEFINED;
                break;
            case PANEL_XCON_TYPE_RECORD :
                pXcon_info -> xcon_type = XPVR_XCON_TYPE_RECORD;
                break;
#ifdef FEATURE_USB_CAM
            case PANEL_XCON_TYPE_USB_CAM_LIVE:
#endif
            case PANEL_XCON_TYPE_LIVE :
                pXcon_info -> xcon_type = XPVR_XCON_TYPE_LIVE;
                break;
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT				
            case PANEL_XCON_TYPE_PLAY :
#else
            case PANEL_XCON_TYPE_UPLAY:
#endif
                pXcon_info -> xcon_type = XPVR_XCON_TYPE_PLAY;
                break;
            case PANEL_XCON_TYPE_VOD_PLAY :
                pXcon_info -> xcon_type = XPVR_XCON_TYPE_VOD_PLAY;
                break;
            default:
                XDEBUG_HIGH_REPORT_2(0u,"Error xcon=%d,con_type=%d", connection, con_type);
                pXcon_info -> xcon_type = XPVR_XCON_TYPE_UNDEFINED;
                break;
        } /* switch (con_status) */
    }

    if (stat == X_OK) {
        switch (con_status) {
            case PANEL_XCON_STATUS_UNDEFINED :
                pXcon_info -> stream_status = XPVR_XCON_STATUS_UNDEFINED;
                break;
            case PANEL_XCON_STATUS_CONFIGURING :
            case PANEL_XCON_STATUS_CONFIGURED :
            case PANEL_XCON_STATUS_ACTIVATING :
                pXcon_info -> stream_status = XPVR_XCON_STATUS_CONFIG_ONLY;
                break;
            case PANEL_XCON_STATUS_ACTIVE :
            case PANEL_XCON_STATUS_STOPPING :
                pXcon_info -> stream_status = XPVR_XCON_STATUS_ACTIVE;
                break;
            case PANEL_XCON_STATUS_STOPPED :
            case PANEL_XCON_STATUS_RELEASING :
                pXcon_info -> stream_status = XPVR_XCON_STATUS_STOPPED; /* TODO: should talk with danny about this new stat */
                break;
            default:
                XDEBUG_HIGH_REPORT_2(0u,"Error xcon=%d,con_status=%d", connection, con_status);
                pXcon_info -> stream_status = XPVR_XCON_STATUS_UNDEFINED;
                break;
        } /* switch (con_status) */
    }

    if (stat == X_OK) {
        stat = XPVR_GetConnId (connection, &(pXcon_info -> conn_id));
    }

    if (stat == X_OK) {
        stat = XPVR_QueryMWInfo (connection, &(pXcon_info -> mw_xconn_info));
    }
    if(stat == X_OK && pvr_handle.pvr_type == PVR_PLAY)
    {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT    
        if(con_type == PANEL_XCON_TYPE_PLAY)
        {
        stat = Play_IsMRDVR(pvr_handle.pvr_internal_handle.play_handle,&is_mrdvr);
        XDEBUG_HIGH_REPORT_1(0u," is play is MRDVR %d",is_mrdvr);

        stat = Play_IsAbrVod(pvr_handle.pvr_internal_handle.play_handle,&is_abrVod);
            XDEBUG_HIGH_REPORT_1(0u," is play is ABRVOD %d",is_abrVod);
    }
#else
        if(con_type == PANEL_XCON_TYPE_UPLAY)
        {
            stat = PPlay_IsMRDVR(pvr_handle.pvr_internal_handle.uplay_handle,&is_mrdvr);
            XDEBUG_HIGH_REPORT_1(0u," is play is MRDVR %d",is_mrdvr);

            stat = PPlay_IsAbrVod(pvr_handle.pvr_internal_handle.uplay_handle,&is_abrVod);
                XDEBUG_HIGH_REPORT_1(0u," is play is ABRVOD %d",is_abrVod);
        }
#endif
    }

    pXcon_info -> prog_id = XPROGRAM_ID_ILLEGAL;
    if ((stat == X_OK) && (pvr_handle.pvr_type != PVR_LIVE) && (is_mrdvr== XFALSE) && (is_abrVod == XFALSE)) {
        stat = PvrGetProgramId (pvr_handle, &(pXcon_info -> prog_id));
    }

    pXcon_info -> file_duration = XDURATION_MAX;
    if ((stat == X_OK) && (pvr_handle.pvr_type != PVR_LIVE) && (pvr_handle.pvr_type != PVR_VOD_PLAY)&& (is_mrdvr== XFALSE)&& (is_abrVod == XFALSE)) {
        stat = PvrGetDuration (pvr_handle, &(pXcon_info -> file_duration));
    }

    pXcon_info -> file_cut_position = XDURATION_NULL;
    if((stat == X_OK) && (pState == E_XINIT_STATE_PVR_MODE)&& (is_mrdvr== XFALSE) && (is_abrVod == XFALSE)){
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
        /*
        * AppEngine treats both normal playback and RB playback as one and the same.
        * The legacy behaviour is when we initiate a playback of content from RB, record xconn corresponding to RB will be stopped
        * and RB chop and save would have happened.
        * But in MGW, RB will remain intact and we treat the playback of content from RB as RB playback.
        * During playback, AppEngine fetches current position and subracts it with file_cut_position to display the playback time.
        * In case of playback of a content from RB, this logic goes wrong and displays playback time as negative.
        * This code is a workaround where if the content to be played back is from RB, we dont return the last cut position. So PB time will be displayed properly.
        */
        stat = PvrGetFileCutPosition (connection, &(pXcon_info -> file_cut_position));
#else
        stat = PvrGetLastCutPosition (connection, &(pXcon_info -> file_cut_position));
#endif
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PVR_Unlock();
    }

    XDEBUG_EAPIEXIT_8(0u,"status:%d, progId:%d, duration:%d, cut_position:%d, xcon_type:%s, stream_status:%s, conn_id:%d, mw_info:0x%p",
        stat, (pXcon_info -> prog_id),
        pXcon_info->file_duration,
        pXcon_info->file_cut_position,
        TYPE2STR_XpvrXconType(pXcon_info -> xcon_type),
        TYPE2STR_XpvrXconStatus(pXcon_info -> stream_status),
        pXcon_info->conn_id,
        &(pXcon_info -> mw_xconn_info));

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_FindXconnByDest(_in_  XLOCATOR *pDest, _out_ int *pNum_items_found,
                                     _out_ XCONNECTION *pConnections)
{
    XDEBUG_DEFINE_FUNC("XPVR_FindXconnByDest")

        XSTATUS stat = X_OK;
    XULONG  num_handles = 0;
    int i = 0;

    /* TODO: Find some way to lock that works in DigiBox mode */

    LIVE_HANDLE live_handles[LIVE_MAX_NUM_OF_HANDLES_PER_DEST];
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT	
    PLAY_HANDLE     play_handles[PLAY_MAX_NUM_OF_HANDLES_PER_DEST];
#else
	PPLAY_HANDLE 	play_handles[PPLAY_MAX_NUM_OF_HANDLES_PER_DEST];
#endif
    VOD_PLAY_HANDLE VODPlay_handles[VOD_PLAY_MAX_NUM_OF_HANDLES_PER_DEST];

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    int j = 0;
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR(pDest, dest);

    XDEBUG_EAPIENTER_1(0u, "dest:%s", dest);

    *pNum_items_found = 0;

    stat = PSC_GetFatalError();

    /* Obtain live Xconnections for the destination. */
    if ((stat == X_OK) && (*pNum_items_found < XPVR_MAX_DESTINATION_XCONNECTIONS)) {
        stat = LIVE_FindByDest( pDest, &num_handles, live_handles );
    }

    for( i = 0; (stat == X_OK) &&
        (i < (int)(num_handles)) &&
        (*pNum_items_found < XPVR_MAX_DESTINATION_XCONNECTIONS); i++ )
    {
        stat = LIVE_GetXcon( live_handles[ i ], &(pConnections[*pNum_items_found]) );
        if (stat == X_OK) {
            (*pNum_items_found)++;
        }
    }

    /* Obtain playback Xconnections for the destination.*/
    if ((stat == X_OK) && (*pNum_items_found < XPVR_MAX_DESTINATION_XCONNECTIONS)) {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
        stat = Play_FindByDest( pDest, &num_handles, play_handles );
#else
        stat = PPlay_FindByDest( pDest, &num_handles, play_handles );
#endif
    }

    for( i = 0; (stat == X_OK) &&
        (i < (int)(num_handles)) &&
        (*pNum_items_found < XPVR_MAX_DESTINATION_XCONNECTIONS); i++ )
    {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT    
        stat = Play_GetXcon( play_handles[ i ], &(pConnections[*pNum_items_found]) );
#else
		stat = PPlay_GetXcon( play_handles[ i ], &(pConnections[*pNum_items_found]) );
#endif
        if (stat == X_OK) {
            (*pNum_items_found)++;
        }
    }

    /* Obtain VODPlay Xconnections for the destination. */
    if ((stat == X_OK) && (*pNum_items_found < XPVR_MAX_DESTINATION_XCONNECTIONS)) {
        stat = VODPlay_FindByDest( pDest, &num_handles, VODPlay_handles );
    }

    for( i = 0; (stat == X_OK) &&
        (i < (int)(num_handles)) &&
        (*pNum_items_found < XPVR_MAX_DESTINATION_XCONNECTIONS); i++ )
    {
        stat = VODPlay_GetXcon( play_handles[ i ], &(pConnections[*pNum_items_found]) );
        if (stat == X_OK) {
            (*pNum_items_found)++;
        }
    }

    XDEBUG_ASSERT ((*pNum_items_found) <= XPVR_MAX_DESTINATION_XCONNECTIONS);

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    for (j=0; j<*pNum_items_found; j++) {
        XDEBUG_EAPIEXIT_2(0u, "connections[%d]:%u", j, pConnections[i]);
    }
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetTuningState(_out_ XPVR_TUNING_STATE *pTuningConnState,
                                    _out_ XDURATION *pStateDuration)
{
    XDEBUG_DEFINE_FUNC("XPVR_GetTuningState")

        XTIME   curTime;
    XSTATUS lock_stat = X_ERROR;
    XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_0(0u, "");

    stat = PSC_GetFatalError();

    /* Lock the module data. */
    if( stat == X_OK )
    {
        lock_stat = PvrLock();
        stat = lock_stat;
    }

    if( stat == X_OK )
    {
        if( AllSignalStatus )
        {
            *pTuningConnState = E_XPVR_TUNING_STATE_SUCCEEDED;
        }
        else
        {
            *pTuningConnState = E_XPVR_TUNING_STATE_FAILED;
        }

        /* Calculate the duration of the signal state. */
        TDATE_GetCurrent( & curTime );
        *pStateDuration = TDATE_Diff( curTime, LastSignalChange );
    }

    if( lock_stat == X_OK ) {
        lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_3(0u, "status:%d, tuning state:%d, state duration:%d",
        stat, *pTuningConnState, *pStateDuration);

    return stat;
}

/*===========================================================================*/
XSTATUS XPVR_GetXconnectionInfoEx (
                _in_ XCONNECTION            xcon,
                _in_ XPVR_XCON_INFO_TYPE    info_type,
                _out_ void                  *pXcon_info)

{
    XDEBUG_DEFINE_FUNC("XPVR_GetXconnectionInfoEx")

    XSTATUS     stat = X_OK;
    PANEL_XCON_TYPE xcon_type;

    if(pXcon_info==XNULL)
        stat = XSTATUS_INVALID_PARAMS;

    if(stat==X_OK)
    {
        switch (info_type)
        {
            case XPVR_XCON_INFO_TYPE_CONEXT_ID:
            {
                stat = PANEL_GetXConType(xcon, &xcon_type);

                if(stat==X_OK)
                {
                    switch (xcon_type)
                    {
#ifdef FEATURE_USB_CAM
                        case PANEL_XCON_TYPE_USB_CAM_LIVE:
#endif
                        case PANEL_XCON_TYPE_LIVE:
                        {
                            stat = LIVE_GetContext(xcon, (XUSHORT*)pXcon_info);
                        }
                        break;

                        /*
                        *   NOTE: It is expected that engine won't call this API for any other xconnection types as it is not required
                        *
                        */
                        default:
                            stat = XSTATUS_NOT_SUPPORTED;
                    }
                }
            }
            break;

            default:
                stat = XSTATUS_NOT_SUPPORTED;
        }
    }
    return stat;

}



/*===========================================================================*/
/* This function is not compatible with unified player feature since it is not able to accept the speed and offset for ip live */
PUBFUNC XSTATUS XPVR_StartLive(
                               _in_  XLOCATOR           *pSrc,
                               _in_  XLOCATOR           *pDest,
                               _in_  XPVR_LIVE_CONFIG  *pConfig_params,
                               _out_ XCONNECTION        *pLive_xconn)
{
    XDEBUG_DEFINE_FUNC("XPVR_StartLive")

        XSTATUS     stat = X_OK;
    XSTATUS     stat1 = X_OK;
    XSTATUS     pbag_stat = X_OK;
    LIVE_HANDLE live_handle;

    PBAG_HANDLE pbag_handle = PBAG_HANDLE_ILLEGAL;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR dest [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR(pSrc, src);
    TYPE2STR_EAPI_XLOCATOR(pDest, dest);

    XDEBUG_EAPIENTER_7(0u, "src:%s, dest:%s, version:%d, action:%u, strategy:%u, priority:%u, specific_physical_tuner:%d",
        src, dest, pConfig_params->version, pConfig_params->action, pConfig_params->strategy, pConfig_params->priority,
        pConfig_params->specific_physical_tuner);

    pbag_stat = Live_Pbag_CreateFromLiveConfig( &pbag_handle, pConfig_params);
    stat = pbag_stat;

    if( X_OK == stat )
    {
        stat = LIVE_Start( pSrc, pDest, pbag_handle, &live_handle );
    }

    if( X_OK == pbag_stat )
    {
        pbag_stat = Live_Pbag_Destroy( pbag_handle );
    }

    switch( stat )
    {
    case XSTATUS_OK_TUNER_CHANGED:
    case XSTATUS_OK_NO_RETUNE:
        /* Hani N. Fix for CQ#ULive00032603 - Failed to play events from the Catalog
        case XSTATUS_TUNER_CONFLICT: */
    case X_OK:
        stat1 = LIVE_GetXcon( live_handle, pLive_xconn );
        break;
    default:
        break;
    }

    if( X_OK != stat1 )
    {
        stat = stat1;
    }

    XDEBUG_EAPIEXIT_2(0u, "status:%d, xcon:%u", stat, *pLive_xconn);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_StartLiveEx(
                                 _in_  XLOCATOR                 *pSrc,
                                 _in_  XLOCATOR                 *pDest,
                                 _in_  XPVR_LIVE_PARAMS_HANDLE  live_params,
                                 _out_ XCONNECTION              *pLive_handle )
{
    XDEBUG_DEFINE_FUNC("XPVR_StartLiveEx")

    XSTATUS             stat = X_OK;
    XSTATUS             stat1 = X_OK;

    LIVE_HANDLE         internal_live_handle;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR dest [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR(pSrc, src);
    TYPE2STR_EAPI_XLOCATOR(pDest, dest);

    XDEBUG_EAPIENTER_3(0u, "src:%s, dest:%s, param_handle:%u", src, dest, live_params);

    if( live_params == XPVR_LIVE_PARAMS_HANDLE_ILLEGAL )
    {
        stat = XSTATUS_INVALID_PARAMS;
    }

    if( X_OK == stat )
    {
        stat = LIVE_Start( pSrc, pDest, ((PBAG_HANDLE)live_params), &internal_live_handle );

        switch( stat )
        {
        case XSTATUS_OK_TUNER_CHANGED:
        case XSTATUS_OK_NO_RETUNE:
            /* Hani N. Fix for CQ#ULive00032603 - Failed to play events from the Catalog
            case XSTATUS_TUNER_CONFLICT: */
        case X_OK:
            stat1 = LIVE_GetXcon( internal_live_handle, pLive_handle );
            break;
        default:
            break;
        }

        if( X_OK != stat1 )
        {
            stat = stat1;
        }
    }

    XDEBUG_EAPIEXIT_2(0u, "status:%d, xcon:%u", stat, *pLive_handle);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_ConfigLiveViewing( _in_  XLOCATOR *pSrc, _in_  XLOCATOR *pDest,
                                        _in_  XULONG action,  _in_  XULONG strategy,
                                        _in_ XULONG priority,
                                        _out_ XCONNECTION *pLive_xcon,
                                        _out_ XPROGRAM_ID *pConflict_prog_id  )
{
    XDEBUG_DEFINE_FUNC("XPVR_ConfigLiveViewing")

    XPVR_LIVE_CONFIG    live_configuration;
    XSTATUS stat = XSTATUS_OK;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing source */
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    UNUSED_ARG(*pConflict_prog_id)

    TYPE2STR_EAPI_XLOCATOR (pSrc, src_str);
    TYPE2STR_EAPI_XLOCATOR (pDest, dest_str);

    XDEBUG_EAPIENTER_5(0u, "src:%s, dest:%s, action:%u, strategy:%u, priority:%d",
        src_str, dest_str, action, strategy, priority);

    live_configuration.version = E_XPVR_LIVE_CONFIG_TYPE_VERSION1;
    live_configuration.action = action;
    live_configuration.priority = priority;
    /* DANT INT10 */
    /*  live_configuration.specific_physical_tuner =
    ( strategy & F_XPVR_LIVE_STRATEGY_USE_TUNER ) ? 1 : 0;*/
    live_configuration.specific_physical_tuner = 0;

    live_configuration.strategy = strategy;

    stat = XPVR_StartLive( pSrc, pDest, &live_configuration, pLive_xcon );

    XDEBUG_EAPIEXIT_3(0u, "status:%d, xcon:%u, conflict prog id:%u", stat, *pLive_xcon, *pConflict_prog_id);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_StopLiveViewing( _in_ XCONNECTION live_xcon )
{
    XDEBUG_DEFINE_FUNC("XPVR_StopLiveViewing")

    XSTATUS stat = X_OK;
    PVR_HANDLE pvr_handle;
#ifdef  XTVSER_FEATURE_FAST_CHANNEL_ZAP
    LIVE_HANDLE live_handles[LIVE_MAX_NUM_OF_HANDLES];
    XSTATUS find_stat = X_OK;
    XUSHORT no_of_live_waiting_for_xcon=0;
#endif

    XDEBUG_EAPIENTER_1(0u, "live_xcon:%u", live_xcon);

    /* for DIGIbox */
    /*  stat = PSC_GetFatalError(); */

#ifdef  XTVSER_FEATURE_FAST_CHANNEL_ZAP
    /* Here when engine/epg calls XPVR_StopLiveViewing() we should be stopping the last live created on this xcon
    since while creating the last live PVR must have send STOP message to other lives
    So befor checking for the live which owns that xcon check for the live which is waiting for it
    and then send the stop for the live which was created last in that list*/

    find_stat = LIVE_FindByWaitForXcon( live_xcon,LIVE_MAX_NUM_OF_HANDLES,live_handles,
                                            &no_of_live_waiting_for_xcon);
    if((find_stat == X_OK) && no_of_live_waiting_for_xcon )
    {
        stat = LIVE_Stop( live_handles[0]); /* Here the index at zero will be the last one created */
    }
    else /*Nobody is waiting. so the live owning the xcon is the live which is created last*/
#endif
    {
        if (stat == X_OK) {
            stat = PvrGetPvrHandle (live_xcon, PVR_LIVE, &pvr_handle);
        }

        if (stat == X_OK) {
            stat = LIVE_Stop( pvr_handle.pvr_internal_handle.live_handle );
        }
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_StopLiveOnDestination( _in_ XLOCATOR *pDest )
{
    XDEBUG_DEFINE_FUNC("XPVR_StopLiveOnDestination")

        XSTATUS     stat = X_OK;
    XULONG      Num_live_handles, i;
    LIVE_HANDLE Live_handle_buf[LIVE_MAX_NUM_OF_HANDLES_PER_DEST];

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR(pDest, dest);

    XDEBUG_EAPIENTER_1(0u, "dest:%s", dest);
    /* for DIGIbox */
    /*  stat = PSC_GetFatalError(); */

    if( stat == X_OK )
    {
        stat = LIVE_FindByDest( pDest, &Num_live_handles, Live_handle_buf );
    }

    for( i = 0; ( stat == X_OK ) && ( i < Num_live_handles ); i++ )
    {
        stat = LIVE_Stop( Live_handle_buf[ i ] );
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

/*===========================================================================*/
XSTATUS XPVR_LiveConfigUpdate(_in_ XCONNECTION xconn,
                              _in_ XPVR_LIVE_HANDLE live_handle,
                              _in_ XPVR_LIVE_PARAMS_HANDLE live_params)
{
    XDEBUG_DEFINE_FUNC("XPVR_LiveConfigUpdate")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_3(0u, "xcon:%u, live_handle:%u, live_params:%u", xconn, live_handle, live_params);

    stat = LIVE_ConfigUpdate(xconn, (LIVE_HANDLE) live_handle, (PBAG_HANDLE) live_params);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

/*==========================================================================*/
/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetLiveXconnection( _in_ XLOCATOR *pDest, _out_ XCONNECTION *pLive_xcon)
{
    XDEBUG_DEFINE_FUNC("XPVR_GetLiveXconnection")

        XSTATUS     stat = X_OK;
    XLOCATOR    *pD;
#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
    XLOCATOR    MyDest;
#endif
    XULONG      Num_live_handles, i;
    LIVE_HANDLE Live_handle_buf[LIVE_MAX_NUM_OF_HANDLES_PER_DEST];

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR (pDest, dest_str);

    XDEBUG_EAPIENTER_1(0u, "dest:%s", dest_str);

    /* for DIGIbox */
    /*  stat = PSC_GetFatalError(); */
    if( X_OK == stat )
    {
        if( XNULL != pDest )
        {
            pD = pDest;
        }
        else
        {
#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR

            /* use default destination [decoder:0] */
            XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_MakeDecoder. decoder_id:%u", 0);

            stat = XMW_LOCATOR_MakeDecoder( 0, &MyDest );

            TYPE2STR_EAPI_XLOCATOR(&MyDest, dest_str);
            XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeDecoder. status:%d, xlocator:%s", stat, dest_str);

            pD = &MyDest;
#else
           stat = XSTATUS_INVALID_PARAMS;
#endif

        }
    }
    if( X_OK == stat )
    {
        stat = LIVE_FindByDest( pD, &Num_live_handles, Live_handle_buf );
    }

    *pLive_xcon = XCONNECTION_INVALID;
    if( ( Num_live_handles > 0 ) && ( X_OK == stat ) )
    {
        for( i = 0; i < Num_live_handles; i++ )
        {
            stat = LIVE_GetXcon( Live_handle_buf[ i ], pLive_xcon );
            if( ( X_OK == stat ) && ( XCONNECTION_INVALID != (*pLive_xcon) ) )
            {
                break;
            }
        }
    }

    XDEBUG_EAPIEXIT_2(0u, "status:%d, xcon:%u", stat, *pLive_xcon);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetLiveTuner( _in_ XLOCATOR *pDest, _out_ XULONG *pTuner_num)
{
    XDEBUG_DEFINE_FUNC("XPVR_GetLiveTuner")

        XSTATUS             stat = X_OK;
    XLOCATOR            *pD;
#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
    XLOCATOR            MyDest;
#endif
    XULONG              Num_live_handles, i;
    LIVE_HANDLE         Live_handle_buf[LIVE_MAX_NUM_OF_HANDLES_PER_DEST];
    PSC_RCM_JOB_HANDLE  Job_handle;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR (pDest, dest_str);

    XDEBUG_EAPIENTER_1(0u, "dest:%s", dest_str);

    /* for DIGIbox */
    /*  stat = PSC_GetFatalError(); */

    if( X_OK == stat )
    {
        if( XNULL != pDest )
        {
            pD = pDest;
        }
        else
        {
            /* use default destination [decoder:0] */
#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR

            XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_MakeDecoder. decoder_id:%u", 0);

            stat = XMW_LOCATOR_MakeDecoder( 0, &MyDest );

            TYPE2STR_EAPI_XLOCATOR(&MyDest, dest_str);
            XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeDecoder. status:%d, xlocator:%s", stat, dest_str);

            pD = &MyDest;
#else
            stat = XSTATUS_INVALID_PARAMS;
#endif

        }
    }
    if( X_OK == stat )
    {
        stat = LIVE_FindByDest( pD, &Num_live_handles, Live_handle_buf );
    }

    *pTuner_num = 0;
    if( ( Num_live_handles > 0 ) && ( X_OK == stat ) )
    {
        for( i = 0; i < Num_live_handles; i++ )
        {
            *pTuner_num = 0;
            stat = LIVE_GetJobHandle( Live_handle_buf[ i ], &Job_handle );
            if( X_OK == stat )
            {
#ifdef XTVSER_FEATURE_FAST_CHANNEL_ZAP
                /* This becomes a valid case when the live is in the wait for other stop state */
                if(PSC_RCM_JOB_HANDLE_ILLEGAL == Job_handle)
                {
                    stat = LIVE_GetWaitForJobHandle(Live_handle_buf[ i ],&Job_handle );
                    if(stat != X_OK)
                        continue;
                }
#endif
                if ( PSC_RCM_JOB_HANDLE_ILLEGAL != Job_handle )
                {
                    stat = PSC_RCM_GetTunerId( Job_handle, pTuner_num );
                    if( ( X_OK == stat ) && ( 0 != (*pTuner_num) ) )
                    {
                        break;
                    }
                }
            }
        }
    }

    /* DANT INT10 */
    if (*pTuner_num == 0)
        stat = X_ERROR;

    XDEBUG_EAPIEXIT_2(0u, "status:%d, tuner:%u", stat, *pTuner_num);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_SetEnabled(_in_ XBOOL enabled, _in_ XPVR_ENABLED_INFO *pEnabledInfo)
{
    XDEBUG_DEFINE_FUNC("XPVR_SetEnabled")

        XBOOL isActive = XFALSE;
    XBOOL PendingStop = XFALSE;
    XBOOL is_cancel = XFALSE;
    XSTATUS stat=X_OK;
    XSTATUS psc_fatal_error = X_OK;
    XULONG          num = 0,num_play=0;
    int             i = 0;
    RB_HANDLE       rb_handles[RB_MAX_HANDLE];
    RECORD_HANDLE   recHandles[RECORD_MAX_HANDLES_NUM];
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT  	
    PLAY_HANDLE     playHandles[PLAY_MAX_HANDLES_NUM];
#endif
    VOD_PLAY_HANDLE VODPlayHandles[VOD_PLAY_MAX_HANDLES_NUM];
#ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    PPLAY_HANDLE    ppayHandles[PPLAY_MAX_HANDLES_NUM];
#endif
    XCONNECTION     tmpXconn = XCONNECTION_INVALID;
#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
    XLOCATOR        decoder;
#endif
#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u) /* if some debug code needs to be generated */
    XUCHAR          *reason_str;
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
    XULONG          num_live_handles = 0;
    LIVE_HANDLE     Live_handle_buf[LIVE_MAX_NUM_OF_HANDLES_PER_DEST];
    XSTATUS         lock_stat=X_ERROR;
    XULONG              ticks_per_sec=0;


#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    ticks_per_sec=X_NDS_OS_Time_Tick_Per_Sec();

    XDEBUG_EAPIENTER_3(0u, "enabled:%s, enabled_type:%d, enable_reason:%d",
        XBOOL_TO_STRING(enabled), pEnabledInfo->enabled_type, pEnabledInfo->enable_reason);

    if ((pEnabledInfo->enabled_type != XPVR_ENABLED_TYPE_ALL) &&
        (pEnabledInfo->enabled_type != XPVR_ENABLED_TYPE_RECORD_PLAY))
    {
        stat = X_ERROR; /* not yet implemented */
    }

    if (stat == X_OK)
    {
        psc_fatal_error = PSC_GetFatalError();
    }

    /* Obtain a catalog handle for lock. */
    if (stat == X_OK)
    {
        lock_stat = PVR_Lock ();
    stat = lock_stat;
    }

    /* Don't allow "nested" setting, so the set enabled must change
    in each call to the function */
    if (
    (stat == X_OK) &&
    (PVR_Enabled == enabled) &&
    ((PVR_Enabled_Type == pEnabledInfo->enabled_type)||
     ((PVR_Enabled_Type == XPVR_ENABLED_TYPE_ALL) && (pEnabledInfo->enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY)))
    )
    {
        XDEBUG_LOW_REPORT_2(0u,"ERROR! requested %d while already %d.\n", enabled, PVR_Enabled);
#ifndef XTVSER_SUPPORT_UNSAFE_REMOVAL_NO_REBOOT
        stat = X_ERROR;
#endif
    }

    if ((stat == X_OK) && (enabled == XFALSE)) {
        XDEBUG_LOW_REPORT_0(0u,"Set enabled to FALSE.\n");

        PVR_Enabled = XFALSE;
        PVR_Enabled_Type = pEnabledInfo->enabled_type;

        if ((stat == X_OK) &&
            (PVR_Enabled_Type == XPVR_ENABLED_TYPE_ALL ||
            PVR_Enabled_Type == XPVR_ENABLED_TYPE_RECORD_PLAY)&&(psc_fatal_error == X_OK)) {

                /* Block the scheduler so no new recordings will start */
                if (stat == X_OK)
                    stat = SCHEDULER_SetIsSchedulerDisabled(XTRUE);

                /* Stop playback. */
                XDEBUG_LOW_REPORT_0(0u,"stopping playbacks:");
                
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT				
                stat = Play_GetHandles(PLAY_MAX_HANDLES_NUM, playHandles, &num);      
                if (stat == X_OK) {
                    for (i=0 ; i<num && i<PLAY_MAX_HANDLES_NUM ; i++) {
                        stat = Play_Stop(playHandles[i]);

                        if (stat == X_OK) {
                            PendingStop = XTRUE;
                        }
                    }
                }
				
                XDEBUG_LOW_REPORT_2(0u,"stopped %d playbacks: PendingStop=%d",num,PendingStop);

                if (lock_stat==X_OK)
                {
                    lock_stat=PVR_Unlock();
                }

                while (PendingStop == XTRUE)
                {
                    PendingStop = XFALSE;
                    stat = Play_GetHandles(PLAY_MAX_HANDLES_NUM, playHandles, &num_play);
                    if (stat == X_OK)
                    {
                            PendingStop = (num_play > 0) ? XTRUE : XFALSE;
                    }

                            X_NDS_OS_Time_Delay(ticks_per_sec/10);
                }
#else
                stat = PPlay_GetHandles(PPLAY_MAX_HANDLES_NUM, ppayHandles, &num);
                if (stat == X_OK)
                {
                    for (i=0 ; i<num && i<PPLAY_MAX_HANDLES_NUM ; i++)
                    {
                        stat = Play_StopInternal(ppayHandles[i]);

                        if (stat == X_OK)
                        {
                            PendingStop = XTRUE;
                        }
                    }
                }
				
                XDEBUG_LOW_REPORT_2(0u,"stopped %d Uplaybacks: PendingStop=%d",num,PendingStop);

                /* Unlock */
                if (lock_stat==X_OK) {
                    lock_stat=PVR_Unlock();
                }

                if (stat==X_OK) {
                    stat=lock_stat;
                }

                while (PendingStop == XTRUE)
                {
                 PendingStop = XFALSE;
                    stat = PPlay_GetHandles(PPLAY_MAX_HANDLES_NUM, ppayHandles, &num_play);
                    if (stat == X_OK)
                    {
                        PendingStop = (num_play > 0) ? XTRUE : XFALSE;
                }

                            X_NDS_OS_Time_Delay(ticks_per_sec/10);
                    }
#endif
                /* Following code is added to terminate content streaming and transcodeing and transfer */
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
                Cstreaming_Term(XFALSE, pEnabledInfo->enable_reason);
#endif
#ifdef XTVSER_FEATURE_TRANSCODE_SUPPORT
                Transcode_Term(XFALSE, pEnabledInfo->enable_reason);
#endif
#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
                Transfer_Term(XFALSE, pEnabledInfo->enable_reason);
#endif

#ifdef  XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT
                LiveToHorizontal_Term(XFALSE, pEnabledInfo->enable_reason);
#endif
#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
		  CS_Play2Hor_NoTranscoding_Term(XFALSE, pEnabledInfo->enable_reason);
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
                Ltohrb_Notc_Term(XFALSE, pEnabledInfo->enable_reason);
#endif

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                 RBstreaming_Term(XFALSE, pEnabledInfo->enable_reason);
#endif

#ifdef  XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
        if (stat == X_OK)
            stat = PlayHttp_Term(XFALSE, pEnabledInfo->enable_reason);
#endif

                /* Obtain a catalog handle for lock. */
                if (stat == X_OK)
                {
                    stat = PVR_Lock ();
                    lock_stat = stat;

                }

                /* stop RB */
                XDEBUG_HIGH_REPORT_0(0u,"stopping RBs:");
                stat = RB_GetHandles(RB_MAX_HANDLE, rb_handles, &num);
                if (stat == X_OK) {
                    for (i=0 ; i<(int)(num) && i<RB_MAX_HANDLE ; i++) {
                        stat = RB_GetRecordXcon(rb_handles[i], &tmpXconn);
                        if (stat == X_OK) {
                            stat = RB_IsXconnActive(tmpXconn, &isActive);
                            if ((stat == X_OK) && (isActive == XTRUE)) {
                                stat = RB_Stop(rb_handles[i]);
                                if (stat == X_OK) {
                                    PendingStop = XTRUE;
                                }
                            }
                        }
                    }
                }
                XDEBUG_HIGH_REPORT_2(0u,"stoped %d RBs: PendingStop=%d",num,PendingStop);

                /* Stop record. */
                /* (set recordings reason.) */
                if(stat == X_OK) {
                    stat = PVR_UpdateAllCurrentlyRecordingsReason (pEnabledInfo->enable_reason);
                }

                if (pEnabledInfo->enable_reason == E_XREC_ERR_REASON_OK) {
                    is_cancel = XTRUE;
                } else {
                    is_cancel = XFALSE;
                }

                XDEBUG_HIGH_REPORT_0(0u,"stopping records:");
                stat = Record_GetHandles(RECORD_MAX_HANDLES_NUM, recHandles, &num);
                if (stat == X_OK) {
                    for (i=0 ; i<(int)(num) && i<RECORD_MAX_HANDLES_NUM ; i++) {
                        stat = Record_Stop(recHandles[i], is_cancel);
                        if (stat == X_OK) {
                            PendingStop = XTRUE;
                        }
                    }
                }
                XDEBUG_HIGH_REPORT_2(0u,"stopped %d records: PendingStop=%d",num,PendingStop);


                /* Stop VOD Play. */
                XDEBUG_LOW_REPORT_0(0u,"stopping VOD Plays:");
                stat = VODPlay_GetHandles(VOD_PLAY_MAX_HANDLES_NUM, VODPlayHandles, &num);
                if (stat == X_OK) {
                    for (i = 0 ; i < (int)(num) && i < VOD_PLAY_MAX_HANDLES_NUM ; i++) {
                        stat = VODPlay_Stop(VODPlayHandles[i], XSTOP_MODE_DEFAULT);
                        if (stat == X_OK) {
                            PendingStop = XTRUE;
                        }
                    }
                }
                XDEBUG_HIGH_REPORT_2(0u,"stopped %d VOD Plays: PendingStop=%d", num, PendingStop);

        }

        if ((stat == X_OK) && (PVR_Enabled_Type == XPVR_ENABLED_TYPE_ALL)&&(InitStage>=E_PVR_INIT_STAGE_2))
        {
            /* Stop live. */
            XDEBUG_HIGH_REPORT_0(0u,"stopping lives");
#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR

            for( i = 0, num = XPVR_DEST_FIRST_DECODER_ID; (stat == X_OK) && ( i < MW_MAX_DECODERS );i++, num++ )
            {
                XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_MakeDecoder. decoder_id:%u", num);

                stat = XMW_LOCATOR_MakeDecoder( num, &decoder );

                TYPE2STR_EAPI_XLOCATOR(&decoder, src_str);
                XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeDecoder. status:%d, xlocator:%s", stat, src_str);

                if ( stat == X_OK )
                {
                    stat = LIVE_FindByDest(&decoder, &num_live_handles, Live_handle_buf);
                    if (num_live_handles > 0) {
                        stat = XPVR_StopLiveOnDestination( &decoder );
                        stat = X_OK;
                        PendingStop = XTRUE;
                    }
                }
            }
            XDEBUG_HIGH_REPORT_1(0u,"stopped %d lives: ",num);
#else
                        LIVE_GetHandles(LIVE_MAX_NUM_OF_HANDLES_PER_DEST, Live_handle_buf,(int *) &num_live_handles );
                        if (num_live_handles > 0)
                        {
                            for (i=0; i<num_live_handles; ++i)
                                LIVE_Stop(Live_handle_buf[i]);
                            PendingStop = XTRUE;
                        }
                        XDEBUG_HIGH_REPORT_1(0u,"stopped %d lives: ",num_live_handles);
#endif

        }

#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u) /* if some debug code needs to be generated */
        if (stat == X_OK) {
            reason_str = (unsigned char *)TYPE2STR_XrecordReason(pEnabledInfo->enable_reason);
        }
        else {
            reason_str = (unsigned char *)"N/A";
        }
        XDEBUG_LOW_REPORT_3(0u,"PVR was disabled with reason %s. NOT-notifying = %d stat = %d",
            reason_str, PendingStop, stat);
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
        /* If nothing stopped, send notification. */
        if ((stat == X_OK) && (PendingStop == XFALSE)) {
            /*
            * If the disable request is called as apart of PVR stop device activity request,
            * invoke the callback function of XINIT
            */
            if(xinit_cb_func!=XNULL)
            {
                XDEBUG_LOW_REPORT_0 ( 0u, "XINIT callback is valid so calling the callback function" );
                xinit_cb_func(hDevHandle, X_OK, xinit_pvr_comp_tag );
                xinit_cb_func = XNULL;
            }
            else
            {
            XDEBUG_HIGH_REPORT_0(0u,"sending E_XPVR_NOTIFY_ENABLE XFALSE");
            XCLIENT_NotifyEvent(E_XPVR_NOTIFY_ENABLE, 0, XFALSE, XCLIENT_ILLEGAL_ID);
        }
        }

    } else if (stat == X_OK) { /* enabled == XTRUE */

        if (stat == X_OK)
        {
            PVR_Enabled = XTRUE;
            PVR_Enabled_Type = pEnabledInfo->enabled_type;
        }

        /* re-enable scheduler */
        if (stat == X_OK)
            stat = SCHEDULER_SetIsSchedulerDisabled(XFALSE);

        if ((stat == X_OK)&&(psc_fatal_error == X_OK)) {
            stat = SCHEDULER_Update();
            /* override time/svl unavailable error code, since
            Enabled can be set to true even if no signal/svl.
            When SVL is ready the SCHEDULER_Update() is being called
            again by PSC */
            if (stat == E_PSC_TIME_NOT_AVAILABLE)
                stat = X_OK;
        }
#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u) /* if some debug code needs to be generated */
        if (stat == X_OK) {
            reason_str = (unsigned char *) TYPE2STR_XrecordReason(pEnabledInfo->enable_reason);
        }
        else {
            reason_str = (unsigned char *)"N/A";
        }
        XDEBUG_LOW_REPORT_2(0u,"PVR was enabled with reason %s. stat = %d",reason_str, stat);
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */
        /* send notification */
        XDEBUG_HIGH_REPORT_0(0u,"sending E_XPVR_NOTIFY_ENABLE XTRUE");
        XCLIENT_NotifyEvent(E_XPVR_NOTIFY_ENABLE, 0, XTRUE, XCLIENT_ILLEGAL_ID);
    }

    /* Unlock */
    if (lock_stat==X_OK) {
        lock_stat=PVR_Unlock();
    }
    if (stat==X_OK) {
        stat=lock_stat;
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetEnabled(_out_ XBOOL * pEnabled, _out_ XPVR_ENABLED_INFO *pEnabledInfo)
{
    XDEBUG_DEFINE_FUNC("XPVR_GetEnabled")

    XSTATUS     lock_stat=X_ERROR;

    XDEBUG_EAPIENTER_0(0u, "");

    lock_stat = PSC_GetFatalError();

    if (lock_stat == X_OK) {
        lock_stat=PvrLock();
    }

    if (pEnabled != XNULL ) {
        *pEnabled = PVR_Enabled;
    }

    if (pEnabledInfo != XNULL) {
        pEnabledInfo->enabled_type = PVR_Enabled_Type; /* support for cases that enable
                                                       type is not XPVR_ENABLED_TYPE_ALL */
    }
    /* Unlock */
    if (lock_stat==X_OK) {
        lock_stat=PvrUnlock();
    }

    /* make sure in debug, that we don't derefrence the following pointers if null*/
    XDEBUG_ASSERT(pEnabled);
    XDEBUG_ASSERT(pEnabledInfo);

    XDEBUG_EAPIEXIT_4(0u, "status:%d, enabled:%s, enabled_type:%d, enable_reason:%d",
        X_OK, XBOOL_TO_STRING(*pEnabled), pEnabledInfo->enabled_type, pEnabledInfo->enable_reason);

    return X_OK;
}


/*----------------------------------------------------------------------------*\
Other external functions
\*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PVR_Init(void)
{
    XDEBUG_DEFINE_FUNC("PVR_Init")

    XSTATUS stat=X_OK;  /*function status*/

#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u) /* if some debug code needs to be generated */
    char * version_str = (char *) XPVR_VersionString; /* for compilers that may optimize away variables that are not used */
#ifdef XDEBUG_CONFIG_RUNTIME_SUPPORT
    stat = XDEBUG_REGISTER(PVR, XFALSE, EXTRA_DEBUG, version_str, XDEBUG_UNIT_TEST_NONE);
#else
    stat = XDEBUG_REGISTER(PVR, XTRUE, EXTRA_DEBUG, version_str, XDEBUG_UNIT_TEST_NONE);
#endif
#endif /* (XDEBUG_CONFIG_COMPILE_LEVEL > XDEBUG_LEVEL_NONE) */

    InitStage = E_PVR_INIT_STAGE_0;

#ifdef USE_OSAL_INTERFACE_API
    /* Create pvr sync data mutex only once. */
    if (OSAL_CreateMutex(&pvr_live_mode_access_mutex,NULL) == OSAL_STATUS_OK )
    {
        stat = X_OK;
    }
#endif

    stat = PANEL_Init(SYSTEM_MODE_LIVE_ONLY);

#if (XDEBUG_CONFIG_COMPILE_LEVEL+1u > XDEBUG_LEVEL_NONE+1u) /* if some debug code needs to be generated */
    XDEBUG_LOW_REPORT_1(0u,"=========XPVR INIT STARTED:%s\n", version_str);
#endif

    /* register for notifications in the panel */
    if (stat==X_OK)
        stat=PANEL_AddNotifyClient(PvrSendMessage);

    if (stat==X_OK)  {
        stat = pvrDestClientInfoInit();
    }

        if(stat == X_OK)
        InitStage = E_PVR_INIT_STAGE_1;

        XDEBUG_HIGH_REPORT_2 (0u,"PVR_Init state: %d, stat: %d",InitStage, stat);

    return stat;

}

PUBFUNC void PVR_Catalog_Close (void ){

    XDEBUG_DEFINE_FUNC("PVR_Catalog_Close ")
    XSTATUS stat = X_OK;

    if (PvrCatHandle != XCATHANDLE_ILLEGAL) {
        stat = XCATALOG_Close (PvrCatHandle);
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
        PvrCatHandle = XCATHANDLE_ILLEGAL;
#endif
    }
    if ( stat != X_OK )
    {
        XDEBUG_ERROR_0(0u,"PVR_Catalog_Close status != X_OK");
    }


}

/*-----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PVR_EnterMode(
    _in_ XSYSTEM_MODE_BITMASK       mode,
    _in_ XSYSTEM_MODE_ACTION        action,
    _in_ XINIT_CHANGE_MODE_CALLBACK cb,
    _in_ XULONG tag){

    XDEBUG_DEFINE_FUNC("PVR_EnterMode")

    XSTATUS stat=X_OK;  /*function status*/
    XDEBUG_HIGH_REPORT_0 (0u,"=========PVR_EnterMode STARTED========\n");

       CHECK_PVR_INIT_STAGE(E_PVR_INIT_STAGE_1);


    /* Box is in Live Mode*/
    if(((mode &(E_XMODE_PVR|E_XMODE_PDL))==0)&&(mode & E_XMODE_LIVE)){

        if ((action == E_XMODE_ACTION_PREPARE) && (InitStage < E_PVR_INIT_STAGE_2)){
            stat = LIVE_Init();
            if (stat==X_OK)  {
                stat = PSC_RCM_Init();
            }
            if (stat==X_OK)  {
                    stat = Pbag_Init();
            }

            XERR_OK_GO(stat);
        }
        else if(action == E_XMODE_ACTION_RUN){
            if(InitStage>E_PVR_INIT_STAGE_2){
                PVR_Catalog_Close();
                   XERR_OK_GO(stat);

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
                               PVR_Enabled = XTRUE;// added this
                               PVR_Enabled_Type = XPVR_ENABLED_TYPE_ALL;// added this .
#endif
                     }

            InitStage = E_PVR_INIT_STAGE_2;

#ifdef XTVSER_FEATURE_SUPPORT_PLAY_IN_LIVE  /*For MRDVR this XTVSER FEATURE Flag will be set*/
            XDEBUG_LOW_REPORT_0(0u," -- MRDVR call PLAY INIT  --");
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            if (stat == X_OK)
                stat = Play_Init (SYSTEM_MODE_LIVE_ONLY);
#endif
#endif
#ifdef XTVSER_FEATURE_HTTP_NONTS_PLAYBACK
            if (stat == X_OK)
                stat = HTTPNonTSPlay_Init();
#endif
#ifdef  XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
            HttpPlay_Init();
#endif
#ifdef  XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
            LiveHttp_Init();
            PlayHttp_Init();
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT
            LiveToHorizontal_Init();
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
            if(stat==X_OK)
                stat = CS_Play2Hor_NoTranscoding_Init();
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
            Ltohrb_Notc_Init();
#endif

#ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            if (stat == X_OK)
                stat = PPlay_Init (SYSTEM_MODE_LIVE_ONLY);
#endif

#ifdef  XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
            if (stat == X_OK)
                stat = ABRCONT_Init();
#endif
         }
    }
    /* only PVR enabled*/
    else if ((mode & E_XMODE_PVR)&&((mode & E_XMODE_PDL)==0)){

    }
    /*only PDL enabled*/
    else if ((mode & E_XMODE_PDL)&&((mode & E_XMODE_PVR)==0)){

    }
    /*PVR and PDL both enabled*/
    else if (mode == SYSTEM_MODE_FULL_PVR){
        if ((action == E_XMODE_ACTION_PREPARE) && (InitStage < E_PVR_INIT_STAGE_3)){
            if (stat==X_OK)
                stat=PANEL_Init(SYSTEM_MODE_FULL_PVR);
            if (stat == X_OK)
                stat = DTUNE_Init ();
            if (stat == X_OK)
                stat = Record_Init ();
#ifdef XTVSER_FEATURE_BDL
            if (stat == X_OK)
                stat = RecordBDL_Init ();
#endif /* XTVSER_FEATURE_BDL */
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            if (stat == X_OK)
                stat = Play_Init (SYSTEM_MODE_FULL_PVR);
#else
            if (stat == X_OK)
                stat = PPlay_Init (SYSTEM_MODE_FULL_PVR);
#endif
            if (stat == X_OK)
                stat = VODPlay_Init ();
            #ifdef XTVSER_FEATURE_PDL
                if (stat == X_OK)
                    stat = ImportTracker_Init ();

                if (stat == X_OK)
                    stat = ImportListener_Init ();

                if (stat == X_OK)
                    stat = PPC_Init();
            #endif

            XERR_OK_GO(stat);

            }

            else if (action==E_XMODE_ACTION_RUN){

                CHECK_PVR_INIT_STAGE(E_PVR_INIT_STAGE_2);

                if (stat == X_OK)
                 stat = RB_Init ();

#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
            if (stat == X_OK)
                    stat = Transcode_Init ();
#endif

#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
                if(stat == X_OK)
                 stat = Transfer_Init();
#endif
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
                if(stat==X_OK)
                    stat = Cstreaming_Init();
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                if(stat==X_OK)
                {
                    XDEBUG_LOW_REPORT_0(0u, "Initializing RB streaming");
                    stat = RBstreaming_Init();
                }
                if(stat==X_OK)
                {
                    XDEBUG_LOW_REPORT_0(0u, "Initializing RB retain module");
                    stat = RBRetainerInit();
                }
#endif
                if (stat == X_OK)
                    stat = PSC_RCM_Run ();

                XERR_OK_GO(stat);

                InitStage = E_PVR_INIT_STAGE_3;

        }
    }
    else
        XDEBUG_HIGH_REPORT_0(0u,"mode not supported\n");


       XDEBUG_EXIT_POINT;

    XDEBUG_HIGH_REPORT_2 (0u,"PVR_state: %d, stat: %d",InitStage, stat);

    return stat;

}

/*------------------------------------------------------------------*/

PUBFUNC XSTATUS PVR_StopDeviceActivity(
    _in_    XDEVMAN_LOGICAL_DEVICE_HANDLE   hDevice,
    _in_    XSTOP_DEVICE_REASON             reason,
    _in_    XINIT_STOP_DEVICE_CALLBACK      cb_func,
    _in_    XULONG                          compTag)
{
    XDEBUG_DEFINE_FUNC ("PVR_StopDeviceActivity")
    XSTATUS stat = X_OK;
    XPVR_ENABLED_INFO enable_info;


#ifdef XTVSER_FEATURE_PDL
    if (stat == X_OK)
        stat = PPC_Term();
    if (stat == X_OK)
        stat = ImportListener_Term ();
    if (stat == X_OK)
        stat = ImportTracker_Term ();
#endif

#if 0
    PVR_Enabled = XFALSE;
    PVR_Enabled_Type = XPVR_ENABLED_TYPE_RECORD_PLAY;

    /* Block the scheduler so no new recordings will start */
     if (stat == X_OK)
         stat = SCHEDULER_SetIsSchedulerDisabled(XTRUE);

      XDEBUG_HIGH_REPORT_0(0u,"stopping RBs:");

     if (stat == X_OK) {
         stat = RB_Term();
     }

     XDEBUG_HIGH_REPORT_0(0u,"stopping records:");
     if(stat == X_OK) {
         stat = Record_Term();

     }

    if (stat == X_OK)
        stat = DTUNE_Term();
#else
    /* Block the scheduler so no new recordings will start */
    if (stat == X_OK)
        stat = SCHEDULER_SetIsSchedulerDisabled(XTRUE);

    XDEBUG_LOW_REPORT_0 (0u, "XPVR_SetEnabled(XFALSE)" );

    enable_info.enabled_type = XPVR_ENABLED_TYPE_RECORD_PLAY;
    enable_info.enable_reason = E_XREC_WARN_REASON_DEVICE_ACTIVITY_STOPPED;


    /* Store xinit callback function. Invoke this function after the completion of all PVR activities  */
    xinit_cb_func = cb_func;
    xinit_pvr_comp_tag = compTag;
    hDevHandle = hDevice;

    stat = PvrCleanup_ClearTimer();

    stat = PSC_RCM_ResetTimer();

    stat = XPVR_SetEnabled ( XFALSE, &enable_info );





#endif
    return stat;

}

#ifdef XTVSER_FEATURE_SAFE_REMOVAL
PUBFUNC XSTATUS PVR_ReleaseRecordResources(void)

{
   int i =0;

   XSTATUS stat =X_OK;
   /*Free the PSC_RCM jobs*/


   stat = Record_ReleaseFsm();

   if (stat == X_OK);
    stat = PSC_RCM_FreeRecordJobs();

  return stat;

}
#endif

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
#ifdef FEATURE_XTV_CMM_RUNTIME_MEMORY_SUPPORT
#ifdef XTVSER_FEATURE_SAFE_REMOVAL
PUBFUNC XSTATUS PVR_ReleasePlayResources(void)

{
   int i =0;

   XSTATUS stat =X_OK;


   stat = Play_ReleaseFsm();



  return stat;

}
#endif
#endif
#endif
/*===========================================================================*/
PUBFUNC XSTATUS PVR_Term(void) {
    /* This function must not be called by PSC itself. */
     XDEBUG_DEFINE_FUNC ("PVR_Term")
    XSTATUS       stat = X_OK;
  XBOOL       term_play_fsm = XTRUE;

#ifdef XTVSER_FEATURE_PDL
    if (stat == X_OK)
        stat = PPC_Term();

    if (stat == X_OK)
        stat = ImportListener_Term ();

    if (stat == X_OK)
        stat = ImportTracker_Term ();
#endif

#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
  if (stat == X_OK)
      stat = Transcode_Term(XTRUE, E_XREC_ERR_REASON_REQUESTED);
#endif

#ifdef  XTVSER_FEATURE_TRANSFER_SUPPORT
  if(stat == X_OK)
      stat = Transfer_Term(XTRUE, E_XREC_ERR_REASON_REQUESTED);
#endif
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
    if(stat==X_OK)
        stat=Cstreaming_Term(XTRUE, E_XREC_ERR_REASON_REQUESTED);
#endif
#ifdef XTVSER_FEATURE_HTTP_NONTS_PLAYBACK
    if (stat == X_OK)
        stat = HTTPNonTSPlay_Term(TRUE);
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
  if (stat == X_OK)
    {
        XDEBUG_LOW_REPORT_0 (0u, "Terminating RB streaming" );
        stat =  RBstreaming_Term(XTRUE, E_XREC_ERR_REASON_OK);
    }
    if(stat==X_OK)
    {
        XDEBUG_LOW_REPORT_0(0u, "Terminating RB retainer" );
        stat = RBRetainerTerm(XTRUE, E_XREC_ERR_REASON_OK);
    }
#endif
#ifdef  XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
    if (stat == X_OK)
        stat = ABRCONT_Term(XTRUE);  /*rejil*/
#endif

  if (stat == X_OK)
      stat = VODPlay_Term();

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    if (stat == X_OK)
      stat = Play_Term(term_play_fsm);
#else
    if(stat == X_OK)
        stat = PPlay_Term(term_play_fsm);
#endif
    if (stat == X_OK)
    stat = RB_Term();

  if (stat == X_OK)
      stat = Record_Term();
#ifdef XTVSER_FEATURE_BDL
    if (stat == X_OK)
        stat = RecordBDL_Term();
#endif /* XTVSER_FEATURE_BDL */

    if (stat == X_OK)
        stat = DTUNE_Term();

#ifdef  XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
        if (stat == X_OK)
            stat = HttpPlay_Term(XTRUE);
#endif

#ifdef  XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
        if(stat==X_OK)
            stat = LiveHttp_Term(XTRUE);

        if (stat == X_OK)
            stat = PlayHttp_Term(XTRUE, E_XREC_ERR_REASON_REQUESTED);
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT
        if(stat==X_OK)
            stat = LiveToHorizontal_Term(XTRUE, E_XREC_ERR_REASON_REQUESTED);
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
    if(stat==X_OK)
        stat = CS_Play2Hor_NoTranscoding_Term(XTRUE, E_XREC_ERR_REASON_REQUESTED);
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
    if (stat == X_OK)
        stat = Ltohrb_Notc_Term(XTRUE, E_XREC_ERR_REASON_REQUESTED);
#endif

    if (stat == X_OK)
        stat = LIVE_Term();
    else
        LIVE_Term();

    if (PvrCatHandle != XCATHANDLE_ILLEGAL)
    {
        stat = XCATALOG_Close (PvrCatHandle);
        PvrCatHandle = XCATHANDLE_ILLEGAL;
    }

#ifndef USE_OSAL_INTERFACE_API
    if( XFALSE == use_cat_sem )
    {
        XDEBUG_ASSERT( 0 == sync_data.num_entrees );
    }
#endif

    return stat;
}

#ifdef USE_OSAL_INTERFACE_API
/*===========================================================================*/
PUBFUNC XSTATUS PVR_Lock(void)
{
    XDEBUG_DEFINE_FUNC("PVR_Lock")

    XSTATUS     stat = X_ERROR;
    XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;

    /* if PSC is in fatal error don't attempt lock - temporary code for supporting
    behaviour in fatal error until a more robust lock solution will be implemented */

    if( XTRUE == use_cat_sem )
    {
        stat = PSC_GetFatalError();
        if( X_OK == stat )
        {
            /* obtain a catalog handle */
            stat = PVR_GetCatalogHandle( &cat_handle );
        }

        /* do the actual lock */
        if( X_OK == stat )
        {
            stat = XCATALOG_Lock( cat_handle );
        }

        /* switch to DIGIbox */
        if( X_OK != stat )
        {
            use_cat_sem = XFALSE;
            stat = X_OK;
            XDEBUG_LOW_REPORT_0(0u,"Set DIGIbox mode");
        }
    }

    if( XFALSE == use_cat_sem )
    {
        if ( OSAL_LOCK_MUTEX(pvr_live_mode_access_mutex) == OSAL_STATUS_OK )
        {
            stat = X_OK;
        }
        XERR_AB(stat == X_OK);
    }

    XDEBUG_EXIT_POINT;

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_Unlock(void)
{
    XDEBUG_DEFINE_FUNC("PVR_Unlock")

    XSTATUS     stat = X_ERROR;
    XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;

    if( XTRUE == use_cat_sem )
    {
        /* if PSC is in fatal error don't attempt lock - temporary code for supporting
        behaviour in fatal error until a more robust lock solution will be implemented */

        stat = PSC_GetFatalError();
        if( X_OK == stat )
        {
            /* obtain a catalog handle */
            stat = PVR_GetCatalogHandle( &cat_handle );
        }
        /* do the actual unlock */
        if( X_OK == stat )
        {
            stat = XCATALOG_Unlock( cat_handle );
        }

    }
    else /* DIGIbox */
    {
        if ( OSAL_UNLOCK_MUTEX(pvr_live_mode_access_mutex) == OSAL_STATUS_OK )
        {
            stat = X_OK;
        }
    }

    return stat;
}
#else
/*===========================================================================*/
PUBFUNC XSTATUS PVR_Lock(void)
{
    XDEBUG_DEFINE_FUNC("PVR_Lock")

        XSTATUS     stat = X_OK;
    XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;

    /* if PSC is in fatal error don't attempt lock - temporary code for supporting
    behaviour in fatal error until a more robust lock solution will be implemented */

    if( XTRUE == use_cat_sem )
    {

    stat = PSC_GetFatalError();
    if( X_OK == stat )
    {
        /* obtain a catalog handle */
        stat = PVR_GetCatalogHandle( &cat_handle );
    }
    /* do the actual lock */
    if( X_OK == stat )
    {
        stat = XCATALOG_Lock( cat_handle );
    }

        /* switch to DIGIbox */
        if( X_OK != stat )
        {
            /* create semaphore ONLY if DIGIbox mode */
            PvrInitSemaphore();
            use_cat_sem = XFALSE;
            sync_data.allow_task_reentrance = XTRUE;
            stat = X_OK;
            XDEBUG_LOW_REPORT_0(0u,"Set DIGIbox mode");
        }
    }

    if( XFALSE == use_cat_sem )
    {
        if( sync_data.current_task_id == X_NDS_OS_Get_Task_Handle() )
        {
            XDEBUG_ASSERT( sync_data.allow_task_reentrance );
            XDEBUG_ASSERT( sync_data.num_entrees > 0 );
        }
        else
        {
            stat = X_NDS_OS_RequestSemaphore( sync_data.sem_handle );
            XERR_AB( stat == X_NDS_OS_STATUS_OK );

            sync_data.current_task_id = X_NDS_OS_Get_Task_Handle();
        }
        sync_data.num_entrees++;
    }

    XDEBUG_EXIT_POINT;

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_Unlock(void)
{
    XDEBUG_DEFINE_FUNC("PVR_Unlock")

        XSTATUS     stat = X_OK;
    XCATHANDLE  cat_handle = XCATHANDLE_ILLEGAL;

    if( XTRUE == use_cat_sem )
    {
        /* if PSC is in fatal error don't attempt lock - temporary code for supporting
        behaviour in fatal error until a more robust lock solution will be implemented */

    stat = PSC_GetFatalError();
    if( X_OK == stat )
    {
        /* obtain a catalog handle */
        stat = PVR_GetCatalogHandle( &cat_handle );
    }
    /* do the actual unlock */
    if( X_OK == stat )
    {
        stat = XCATALOG_Unlock( cat_handle );
    }

    }
    else /* DIGIbox */
    {
        XDEBUG_ASSERT( sync_data.num_entrees > 0 );
        sync_data.num_entrees--;
        if(sync_data.num_entrees == 0)
        {
            /* that is currently the definition of illegal task in xporting.h */
            sync_data.current_task_id = 0;
            stat = X_NDS_OS_ReleaseSemaphore(sync_data.sem_handle);
        }
    }

    return stat;
}
#endif

#ifdef XTVSER_FEATURE_EXTERNAL_DRIVE_PLAYABILITY


/*===========================================================================*/
PUBFUNC XSTATUS PVR_SetPlayability (_in_ XCATHANDLE cat_handle, _in_ XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC("Record_SetPlayability")
    XSTATUS             stat                = X_OK;
    XSTATUS             catalog_lock_stat           = X_ERROR;
    XPROGHANDLE             prog_handle;
    XDATA               PlayabilityCode;

    XUCHAR  key_buf[E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH];
    XUSHORT out_desc_len = E_XCA_RECORDING_COMPATIBILITY_INFO_MAX_LENGTH;


    XDEBUG_HIGH_REPORT_0(0u,"Start Record_SetPlayability\n");

       stat = XCA_GetPlayabilityCode (&key_buf,&out_desc_len);

       XDEBUG_HIGH_REPORT_0(0u,"Got the Playability Code from Verifier\n");

    if (stat == X_OK)
        catalog_lock_stat = XCATALOG_Lock (cat_handle);

    else
        stat = X_ERROR;

    if (stat == X_OK && catalog_lock_stat == X_OK) {
        PlayabilityCode.data = (XUCHAR *)&key_buf;
        PlayabilityCode.length = out_desc_len;

        XDEBUG_HIGH_REPORT_0(0u,"Set Playability Code in Catalog\n");

        stat = XCATALOG_FindById(cat_handle, &prog_handle, prog_id);

              if(stat == X_OK)
            stat = XCATALOG_SetPropData(cat_handle,prog_handle, E_XCATALOG_PROP_CA_COMPATIBILTY_KEY,(XCDATA*)&PlayabilityCode);

    }
    if (stat == X_OK)
        XDEBUG_HIGH_REPORT_0(0u,"Set Playability Code  finished\n");

    else
        stat = X_ERROR;

    if (catalog_lock_stat == X_OK)
        XCATALOG_Unlock (cat_handle);

    return stat;

}

#endif

/*===========================================================================*/
PUBFUNC XSTATUS PVR_GetCatalogHandle (_in_ XCATHANDLE *pCat_handle)
{
    XDEBUG_DEFINE_FUNC("PVR_GetCatalogHandle")
        XSTATUS stat = X_OK;

#ifdef XTVSER_FEATURE_PDL
    sortFUNC   timeSort;
    filterFUNC xpvrFilter;
    XCLIENT_ID clientID;
#endif


    if ( (PvrCatHandle == XCATHANDLE_ILLEGAL) && (InitStage >= E_PVR_INIT_STAGE_3 ) )
    {
#ifdef XTVSER_FEATURE_PDL

            stat = APPFUNC_GetSortByType(E_XSORT_TIME_EXTENDED, &timeSort);

            if (stat == X_OK)
                stat = APPFUNC_GetFilterByType(E_XFILTER_XPVR, &xpvrFilter);

            if (stat == X_OK)
                stat = XCATALOG_OpenInternal(&PvrCatHandle, xpvrFilter, timeSort, (const XUCHAR*)"XPVR_CAT_HANDLE");

            if (stat == X_OK)
                stat = XINIT_GetClient(&clientID);

            if (stat == X_OK)
                stat = XCATALOG_SetClient(PvrCatHandle, clientID);
#else
        stat = CATALOG_GetHandle (&PvrCatHandle);
#endif
    }

    *pCat_handle = PvrCatHandle;


    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_Notify(_in_  E_PSC_EVENT event,
                           _in_  PSC_EVENT_DATA * pEventData)
{
    XDEBUG_DEFINE_FUNC("PVR_Notify")

        XPVR_ENABLED_INFO einfo;
    XBOOL enabled=XTRUE;
    XSTATUS stat = X_OK;

    stat = PSC_GetFatalError ();

      if(InitStage == E_PVR_INIT_STAGE_3){
    /* call the notify functions of the other modules */
    /* WARNING: the order of notifications between the different modules might be important. */
    if (stat == X_OK) {
        stat = RB_Notify (event, pEventData);
    }
    if (stat == X_OK) {
        stat = Record_Notify (event, pEventData);
    }

#ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    if (stat == X_OK) {
        stat = PPlay_Notify (event, pEventData);
    }
#else
    if (stat == X_OK) {
        stat = Play_Notify (event, pEventData);
    }
#endif

#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
    if (stat == X_OK) {
        stat = Transcode_Notify (event, pEventData);
    }
#endif

#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
    if(stat == X_OK){

        stat = Transfer_Notify(event,pEventData);
    }
#endif

#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
    if(stat==X_OK)

    {
        stat = Cstreaming_Notify(event,pEventData);
    }
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    if(stat==X_OK)
    {
        stat = RBstreaming_Notify(event,pEventData);
    }

    if(stat==X_OK)
    {
        stat = RBRetainerNotify(event, pEventData);
    }

#endif
    if (stat == X_OK) {
        stat = DTUNE_Notify (event, pEventData); /* L.R. */
    }

    if (stat == X_OK) {
        stat = VODPlay_Notify (event, pEventData);
    }

#ifdef PPC_MOCK_ENVIRONMENT
    if (stat == X_OK) {
        stat = ImpExp_Mock_Notify(event, pEventData);
    }

    if (stat == X_OK) {
        stat = Metadata_Mock_Notify(event, pEventData);
    }
#endif

#ifdef XTVSER_FEATURE_PDL
    if (stat == X_OK) {
        stat = ImportTracker_Notify(event, pEventData);
    }
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
    if (stat == X_OK) {
        stat = PlayHttp_Notify (event, pEventData);
    }
#endif

        }

#ifdef XTVSER_FEATURE_SUPPORT_PLAY_IN_LIVE
/*Since for MRDVR only in E_PVR_INIT_STAGE_2, Play module is initialised , notify only if system is in E_PVR_INIT_STAGE_2  */
    if(InitStage == E_PVR_INIT_STAGE_2)
    {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT    
        if (stat == X_OK)
        {
            stat = Play_Notify (event, pEventData);
        }
#else
        if (stat == X_OK)
        {
            stat = PPlay_Notify (event, pEventData);
        }
#endif
    }
#endif

#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
    if(stat == X_OK)
    {
        stat = AbrcontNotify(event,pEventData);
    }
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT

    if (stat == X_OK) {
        stat = HttpPlay_Notify (event, pEventData);
    }

#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
  if (stat == X_OK) {
        stat = LiveHttp_Notify (event, pEventData);
    }
#endif
#if XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT
  if (stat == X_OK) {
        stat = LiveToHorizontal_Notify (event, pEventData);
    }
#endif


#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
  if (stat == X_OK) {
        stat = CS_Play2Hor_NoTranscoding_Notify (event, pEventData);
    }
#endif
#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
  if (stat == X_OK) {
        stat = Ltohrb_Notc_Notify(event, pEventData);
    }
#endif
    /* if PSC is in fatal error still need to pass notifications to the live and psc_rcm modules  */
    stat = LIVE_Notify( event, pEventData ); /* L.R. */
    stat &= PvrUpdateSignalInfo( event, pEventData ); /* L.R. */

    switch (event) {
        case E_PSC_EVENT_CACONVERT_ENDED:
            /* if a program has been deleted during record or playback the actual deletion needs to be done after it
            ended record or playback. If this is a RB item, it will be deleted also, but the file deletion code will ensure
            that actual file deletion is done only after it is not in use any more. */
            stat = PvrHandleDeletedProgram (pEventData->play_record_data.prog_id,
                pEventData->play_record_data.xcon);
            break;

        case E_PSC_EVENT_RECORD_ENDED:
        case E_PSC_EVENT_PLAY_ENDED:
            stat = XPVR_GetEnabled(&enabled, &einfo);
            if ((stat == X_OK) && (enabled == XFALSE) &&
                ((einfo.enabled_type == XPVR_ENABLED_TYPE_ALL) ||
                (einfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY))) {
                    PvrCheckEnabled(LIVE_HANDLE_ILLEGAL, XCONNECTION_INVALID,
                        pEventData->play_record_data.prog_id, &einfo);
            }
            stat = PvrHandleDeletedProgram (pEventData->play_record_data.prog_id,
                pEventData->play_record_data.xcon);
            break;

case E_PSC_EVENT_VOD_PLAY_ENDED:
            stat = XPVR_GetEnabled(&enabled, &einfo);
            if ((stat == X_OK) && (enabled == XFALSE) &&
                ((einfo.enabled_type == XPVR_ENABLED_TYPE_ALL) ||
                (einfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY))) {
                    PvrCheckEnabled(LIVE_HANDLE_ILLEGAL, pEventData->VODPlay_data.xcon,
                        XPROGRAM_ID_ILLEGAL, &einfo);
            }
            if (pEventData->VODPlay_data.prog_id != XPROGRAM_ID_ILLEGAL) {
                stat = PvrHandleDeletedProgram (pEventData->VODPlay_data.prog_id,
                    pEventData->VODPlay_data.xcon);
            }
            break;

        case E_PSC_EVENT_LIVE_ENDED:
            /* Check enabled only if live is a disabled type. */
            stat = XPVR_GetEnabled(&enabled, &einfo);
            if ((stat == X_OK) && (enabled == XFALSE) && (einfo.enabled_type == XPVR_ENABLED_TYPE_ALL)) {
                /* Send E_XPVR_NOTIFY_ENABLE if I am last active xcon */
                PvrCheckEnabled((LIVE_HANDLE) pEventData->live_data.live_handle, XCONNECTION_INVALID,
                    (XPROGRAM_ID) XPROGRAM_ID_ILLEGAL, &einfo);
            }
            break;

        case E_PSC_EVENT_RB_CLEANED_UP:
        {
            /* Check enabled only if live is a disabled type. */
            stat = XPVR_GetEnabled(&enabled, &einfo);

            if ((stat == X_OK) && (enabled == XFALSE) && ((einfo.enabled_type == XPVR_ENABLED_TYPE_ALL) ||(einfo.enabled_type == XPVR_ENABLED_TYPE_RECORD_PLAY) ))
            {

                /* Send E_XPVR_NOTIFY_ENABLE if I am last active xcon */
                PvrCheckEnabled(
                        LIVE_HANDLE_ILLEGAL,
                        XCONNECTION_INVALID,
                        XPROGRAM_ID_ILLEGAL,
                        &einfo);
            }

        }
            break;

        default:
            break;
    }

    return stat;
}

/*===========================================================================*/
PKGFUNC XSTATUS PVR_ReceiveMsg (XMSG *msg)
{
    XDEBUG_DEFINE_FUNC("PVR_ReceiveMessage")

        XSTATUS stat=X_OK;

    /* Handle panel notifications which are directed to the PSC. */
    if ((msg -> XTYPE >= PANEL_MSG_FIRST) && (msg -> XTYPE <= PANEL_MSG_LAST)) {
        PvrHandlePanelMsg (msg);
    }

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS PVR_InitRecovery(  _in_ XCATHANDLE  cat_handle)
{
    XSTATUS         stat = XSTATUS_OK;             /*function status*/

#ifdef XTVSER_FEATURE_POWER_FAILURE_RECOVERY
     stat = PvrRecover_Init(cat_handle);
#endif /*XTVSER_FEATURE_POWER_FAILURE_RECOVERY*/

    stat = PVR_DeleteCleanup(cat_handle);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_StartRecovery(  _in_ XCATHANDLE  cat_handle)
{
    XSTATUS         stat = XSTATUS_OK;             /*function status*/

    UNUSED_ARG(cat_handle)

#ifdef XTVSER_FEATURE_POWER_FAILURE_RECOVERY
    stat = PvrRecover_Start();
#endif /*XTVSER_FEATURE_POWER_FAILURE_RECOVERY*/

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_DeleteCleanup(_in_ XCATHANDLE cat_handle)
{
    XDEBUG_DEFINE_FUNC("PVR_DeleteCleanup")

    XHISTORY_STATE history_state = E_XHISTORY_STATE_UNDEF;
    XPROGHANDLE prog_handle  = XPROGHANDLE_ILLEGAL; /* program handle */
    XULONG      size = 0;                           /* number of items in catalog */
    int         i = 0;                              /* pvr_index in catalog */
    XBOOL       is_reviewBuffer = XFALSE;           /* is program marked as Review Buffer */
    XBOOL       pbSaveRequested = XFALSE;
    XBOOL       is_to_del       = XFALSE;           /* is program should have been deleted */
    XBOOL       is_temp         = XFALSE;           /* is program temporary*/
    XBOOL       is_only_temp;
    XBOOL       is_fg_to_delete = XFALSE;           /* whether the program is a FG program that needs to be deleted */
    XBOOL       deleted         = XFALSE;
    XBOOL       is_changes_loop = XFALSE;
    XBOOL       isIpvod         = XFALSE;
    XSTATUS     stat            = XSTATUS_OK;       /* function status */
    XSTATUS     pvr_lock_stat   = XSTATUS_ERROR;
    XSTATUS     temp_stat       =XSTATUS_ERROR;
#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
    XPROGRAM_ID prog_id;                            /* prog_id of program */
#endif /* XDEBUG_LEVEL_LOW_REPORT_ENABLED */

    noOfCleanupProgHndles = 0;

    /* lock the PVR module data */
    pvr_lock_stat = PvrLock ();
    XERR_GO(pvr_lock_stat == XSTATUS_OK);
    UNUSED_ARG(temp_stat)

    /* Clear left over review buffer files and catalog items. */
    stat = RB_CleanReviewBufferFilesAndItems(cat_handle);       XERR_GO(stat == XSTATUS_OK);

    stat = XCATALOG_GetNumItems(cat_handle, (XULONG*)&size);    XERR_GO(stat == XSTATUS_OK);

    for (i = 0; i < size; i++)
    {   /*pass on all programs and do cleanup for each program. */
        stat = XCATALOG_GetItem(cat_handle, &prog_handle, i);               XERR_GO(stat == XSTATUS_OK);

#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
        stat = XCATALOG_GetProgramId(cat_handle, prog_handle, &prog_id);    XERR_GO(stat == XSTATUS_OK);
#endif /* XDEBUG_LEVEL_LOW_REPORT_ENABLED */

        stat = XCATALOG_GetPropBool(cat_handle, prog_handle,
                                    E_XCATALOG_PROP_IS_IP_PROGRAM_ASSET,
                                    &isIpvod);                              XERR_GO(stat == XSTATUS_OK);

        if(isIpvod == XTRUE)
            continue; /* continue to next item */

        stat = PvrCleanup_GetIsFgToDelete(cat_handle, prog_handle, &is_fg_to_delete);                   XERR_GO(stat == XSTATUS_OK);
        stat = CATALOG_IsReviewBufferItem (cat_handle, prog_handle, &is_reviewBuffer);                  XERR_GO(stat == XSTATUS_OK);
        stat = CATALOG_IsSavedOrSaveingItemFromRB (cat_handle, prog_handle, &pbSaveRequested);          XERR_GO(stat == XSTATUS_OK);
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_DELETED, &is_to_del);   XERR_GO(stat == XSTATUS_OK);
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_TEMP, &is_temp);           XERR_GO(stat == XSTATUS_OK);
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_HISTORY_STATE, (XULONG *)&history_state);
        XERR_GO(stat == XSTATUS_OK);
        /* Only if "display disappeared" is NOT defined, call PvrCleanup_DeleteDisappearedRec()
          * to delete the disappeared events.*/
#ifndef XTVSER_CONFIG_DISPLAY_DISAPPEARED
        stat = PvrCleanup_DeleteDisappearedRec(cat_handle, prog_handle);
        XERR_GO(stat == XSTATUS_OK);
#endif

#ifdef XTVSER_FEATURE_CLEANUP_INVALID_LOCATOR_ENTRY
        stat= PvrCleanup_DeleteInvalidLocatorItem(cat_handle, prog_handle);
        XERR_GO(stat == XSTATUS_OK);
#endif
        if (((is_reviewBuffer == XTRUE) && (pbSaveRequested == XFALSE)) ||
            /*(is_fg_to_delete == XTRUE)    || removed since it caused problems on MBOT pushvod */
            (is_to_del == XTRUE)        ||
            (is_temp == XTRUE))
        {   /*if program is live, to be deleted, or temp delete it*/
#ifdef XDEBUG_LEVEL_LOW_REPORT_ENABLED
            XDEBUG_LOW_REPORT_1(0u, "[%d] Delete prog because it's live, temp or to be deleted", prog_id);
#endif
            XDEBUG_WARNING_5(0u,"is_to_del:%d,is_temp:%d,is_reviewBuffer:%d,pbSaveRequested:%d,is_fg_to_delete:%d",
                is_to_del,is_temp,is_reviewBuffer,pbSaveRequested,is_fg_to_delete);

            CATALOG_SetChangesLoop(XTRUE);  /*set deletion to on to save disk flushes*/
            is_changes_loop = XTRUE;

            /* we must do commit here because the change we make to properties effect their sort,
            and delete will fail otherwise */
            stat = CATALOG_SetPropNumberInternal(cat_handle, prog_handle, E_XCATALOG_PROP_INTERNAL_RECORD_STATUS,
                (XULONG)E_INTERNAL_REC_RECORDED, XTRUE);     XERR_GO(stat == XSTATUS_OK);

            stat = PvrCleanup_HandleReviewBuffer(cat_handle, prog_handle, is_reviewBuffer);
            XERR_GO(stat == XSTATUS_OK);

            is_only_temp = ((((is_reviewBuffer == XFALSE) || (pbSaveRequested == XTRUE)) &&
                /*(is_fg_to_delete == XFALSE) &&  removed since it caused problems on MBOT pushvod */
                (is_to_del == XFALSE))       ||
                (is_temp == XTRUE))         ? XTRUE : XFALSE;

            stat = PvrCleanup_DeleteProg(cat_handle, prog_handle, is_only_temp, &deleted);
            XERR_GO(stat == XSTATUS_OK);
        }
        else
        {
            CleanupProgHndle[noOfCleanupProgHndles] = prog_handle;
            noOfCleanupProgHndles++;
        }
        if(is_reviewBuffer)
        {
            stat = CATALOG_SetIsReviewBuffer(cat_handle, prog_handle, XPVR_RB_HANDLE_ILLEGAL, XFALSE);
            XERR_GO(stat == XSTATUS_OK);

            stat = CATALOG_SetTempSRBInternal(cat_handle, prog_handle,XFALSE);
            XERR_GO(stat == XSTATUS_OK);
        }

        if (prog_handle != XPROGHANDLE_ILLEGAL)
        {   /* free program handle if needed */
            stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);    XERR_GO(stat == XSTATUS_OK);
            prog_handle = XPROGHANDLE_ILLEGAL;
        }
    } /*for*/

    stat = CATALOG_ChangeLoopCommit(cat_handle);

    if (stat == E_PSC_TIME_NOT_AVAILABLE) {
        /*since this function is only called in init time, it isn't an error*/
        stat = XSTATUS_OK;
    }

    XDEBUG_EXIT_POINT;

    if (prog_handle != XPROGHANDLE_ILLEGAL)  /* free program handle if needed */
    {
        temp_stat = XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
        stat      = (stat == XSTATUS_OK) ? temp_stat : stat;
    }

    if (is_changes_loop == XTRUE)                  /*set change loop flag to off */
    {
        CATALOG_SetChangesLoop(XFALSE);
    }

    if (pvr_lock_stat == XSTATUS_OK) {
        pvr_lock_stat = PvrUnlock();
        temp_stat = pvr_lock_stat;
    }

    stat = (stat == XSTATUS_OK) ? temp_stat : stat;

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_TimeArrived(void)
{
    XDEBUG_DEFINE_FUNC("PVR_TimeArrived")
    XSTATUS     stat            = XSTATUS_OK;

    if(noOfCleanupProgHndles > 0)
    {
        stat = PvrCleanup_SetTimer();
    }
    return stat;
}


/*===========================================================================*/
PUBFUNC XBOOL PVR_IsReasonOK (XRECORD_REASON  rec_reason)
{
    XBOOL is_reason_ok = XTRUE; /* whether the reason code is not an error */

    switch (rec_reason){
        case E_REC_ERR_REASON_OKAY:
        case E_REC_ERR_REASON_REQUESTED:
            is_reason_ok=XTRUE;
            break;
        default:/*for any other reason*/
            is_reason_ok=XFALSE;
            break;
    }

    return is_reason_ok;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_CreateDirectoryName (_in_  XPROGRAM_ID prog_id,
                                         _out_ XSTRING directory_name)
{
    XSTATUS stat = X_OK;

    stat = CATALOG_ConvertProgramIdToFileName(prog_id, directory_name);

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS PVR_IsFileExist(_in_ XCATHANDLE cat_handle,
                                _in_ XPROGHANDLE prog_handle,
                                _in_ XDURATION file_duration,
                                _out_ XBOOL *pIs_exist )
{
    XDEBUG_DEFINE_FUNC("PVR_IsFileExist")

    XSTATUS     stat=X_OK;/*function status*/
    XUSHORT pvr_min_file_duration=0;
#ifdef XTVSER_FEATURE_BDL
    XBOOL strategy_bdl=XFALSE;
    XBOOL data_xpush=XFALSE;
    stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_BDL, &strategy_bdl);
    // TBD - to uncomment when catalog is ready
    //stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_DATA_CONTENT, &data_xpush);
#endif

#ifdef XTVSER_FEATURE_BDL
    if(strategy_bdl==XTRUE)
    {
        if(data_xpush==XTRUE)
            pvr_min_file_duration = PVR_MIN_DATA_XPUSH_FILE_DURATION;
        else
            pvr_min_file_duration = PVR_MIN_BDL_FILE_DURATION;
    }
    else
        pvr_min_file_duration = PVR_MIN_FILE_DURATION;
#else
    pvr_min_file_duration = PVR_MIN_FILE_DURATION;
#endif

    if ((stat == X_OK) && (file_duration==XDURATION_MAX)) {
        /* if the file duration is not availble, get it using a direct call to the file system  */
        stat=PVR_GetFileDuration(cat_handle,prog_handle,&file_duration);
    }

    /* compare with the minimum file duration for deciding whether the file exists or not */
    if ( (stat==X_OK) && (file_duration > pvr_min_file_duration)) {
        *pIs_exist=XTRUE;
    } else {
        *pIs_exist=XFALSE;
    }
    XDEBUG_HIGH_REPORT_3(0u,"stat=%d, duration=%d, is_exist=%d\n",stat,file_duration,*pIs_exist);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_GetFileDuration(_in_ XCATHANDLE cat_handle,
                                    _in_ XPROGHANDLE prog_handle, _out_ XDURATION *pFile_duration )
{
    XDEBUG_DEFINE_FUNC("PVR_GetFileDuration")

    XSTATUS     stat=X_OK;/*function status*/
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    XUCHAR file_name[XFILE_FULL_PATH_NAME_MAX_LEN] = "";
#else
    XUCHAR file_name[XFILE_NAME_MAX_LEN] = ""; /* name of the program file */
#endif
#if defined(XTVSER_FEATURE_PDL) || defined(XTVSER_FEATURE_BDL)
    XBOOL               strategy_cimp     = XFALSE;
#endif
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
    XBOOL               is_fusion_rec = XFALSE;
#endif

    /* get the name of the file on which the program is recording */
  if (stat == X_OK) {
    stat = XPVR_GetFileNameProperty(cat_handle, prog_handle, file_name);
  }
  if((stat == X_OK)&&(strcmp(file_name,"")==0))
  {
        *pFile_duration = 0;
        return stat;
  }

#if defined(XTVSER_FEATURE_PDL) || defined(XTVSER_FEATURE_BDL)
    if (stat==X_OK ) {
        stat=XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, &strategy_cimp);
    }

    /* get the file size */
    if (stat==X_OK) {
      if (strategy_cimp) {
            stat=PANEL_GetFileDurationEx ((XUCHAR *)file_name, pFile_duration);
      }
      else {
                XDEBUG_HIGH_REPORT_0(0u, "[DURATIONDBG]: PANEL_GetFileDuration get file duration called from PVR_GetFileDuration\n");
          stat=PANEL_GetFileDuration ((XUCHAR *)file_name, pFile_duration);
      }
  }
#else

    if (stat==X_OK) {

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        stat = XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_IS_FUSION_RECORDING, &(is_fusion_rec));

        if((stat==X_OK) && (is_fusion_rec == XTRUE))
        {
            stat = XCATALOG_GetPropNumber (cat_handle,prog_handle, E_XCATALOG_PROP_DURATION, (XULONG *) pFile_duration);
        }
        else
#endif
        {
            stat=PANEL_GetFileDuration ((XUCHAR *)file_name, pFile_duration);
        }
    }
#endif

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_SetStopPlayFileName(_in_ XCATHANDLE         cat_handle,
                                        _in_ XPROGHANDLE        prog_handle,
                                        _in_ XCONNECTION        xconn)
{
    XDEBUG_DEFINE_FUNC("PVR_SetStopPlayFileName")

        XSTATUS         stat = X_OK;
    XSTATUS         lock_stat=X_ERROR;                      /*catalog lock*/
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
    XUCHAR          file_name[XFILE_NAME_MAX_LEN];
    XUCHAR          rec_file_name[XFILE_NAME_MAX_LEN];
    XUCHAR          id_file_name[XFILE_NAME_MAX_LEN];
    XUCHAR          save_file_name[XFILE_NAME_MAX_LEN];
  XUCHAR            full_path_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
  XUCHAR            full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
  XUCHAR            full_save_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XBOOL           fileIsInRec=XFALSE;
    XBOOL           b_IsReviewBufferDefaultFile=XFALSE;
    XBOOL           isActive=XFALSE;
    XBOOL           b_isFileInUse=XFALSE;
    RECORD_HANDLE   recHandles[RECORD_MAX_HANDLES_NUM];
    XCONNECTION     recXconn=XCONNECTION_INVALID;
    XULONG          num=0;
    int             i=0;

    UNUSED_ARG(xconn)

    if (stat==X_OK) {
        lock_stat=XCATALOG_Lock(cat_handle);
        stat=lock_stat;
    }

    if ((stat==X_OK) && (CATALOG_IsReviewBuffer(cat_handle,prog_handle)==XFALSE)) {  //NEW_RB
        stat=XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,file_name);
        if (stat==X_OK)
      stat=XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FULL_FILE_PATH,full_path_name);
        if (stat==X_OK)
            stat=RB_IsDefaultFile (file_name, &b_IsReviewBufferDefaultFile);

        if (stat == X_OK && b_IsReviewBufferDefaultFile) {
            stat=Record_GetHandles(RECORD_MAX_HANDLES_NUM,recHandles,&num);
            for (i=0; (stat==X_OK) && (i<(int)(num)) && (fileIsInRec==XFALSE) ;i++){ /* for each record connection */
                stat=Record_GetXcon(recHandles[i],&recXconn);
                if (stat==X_OK)
                    stat=RB_IsXconnActive(recXconn,&isActive);
                if ((stat==X_OK)&&(isActive==XTRUE)){
                    stat=Record_GetFileName(recHandles[i],rec_file_name);
                    if (stat==X_OK && isActive && !strcmp((char*)file_name,(char*)rec_file_name))
                        fileIsInRec=XTRUE;

                    stat=X_OK;
                }/*if is busy*/
            }/*for loop*/

            if (stat==X_OK && fileIsInRec==XFALSE){
                stat=XCATALOG_GetProgramId(cat_handle,prog_handle,&prog_id);

                if (stat==X_OK)
                    stat=CATALOG_ConvertProgramIdToFileName(prog_id, id_file_name) ;

                if (stat==X_OK)
                    stat=RB_GetGlobalNewFileName(cat_handle, prog_handle, id_file_name, save_file_name); //should change to %s%l6c

                if (stat == X_OK)
                    stat=CATALOG_IsFileNameInCatalog(cat_handle, prog_id, save_file_name, &b_isFileInUse);

                if (stat==X_OK && b_isFileInUse)
                    strncpy((char *)save_file_name,(char *)id_file_name,PSC_MAX_FILE_NAME);
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
                XPVR_GetSaveFullFileName(file_name, full_path_name, full_save_file_name);
                strncpy(full_file_name, full_path_name, XFILE_FULL_PATH_NAME_MAX_LEN);
#else
                if (stat == X_OK)
                    stat = XPVR_AddDriveLetterFromFullFileName(file_name,full_path_name,full_file_name);
                if (stat == X_OK)
                    stat = XPVR_AddDriveLetterFromFullFileName(save_file_name,full_path_name,full_save_file_name);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */

                if (stat == X_OK)
                    stat=PANEL_RenameFile(full_file_name,full_save_file_name);

                if (stat==X_OK)
                    stat=XCATALOG_SetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,save_file_name);
            }
        }/*if b_IsReviewBufferDefaultFile==XTRUE*/
    }

    if (lock_stat==X_OK) {
        lock_stat=XCATALOG_Unlock(cat_handle);
    }
    if (stat==X_OK) {
        stat=lock_stat;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_SetStopRecordFileName(  _in_ XCATHANDLE         cat_handle,
                                          _in_ XPROGHANDLE      prog_handle,
                                          _in_ XCONNECTION      xconn)
{

    XDEBUG_DEFINE_FUNC("PVR_SetStopRecordFileName")

        XSTATUS         stat = X_OK;
    XSTATUS         cat_lock_stat=X_ERROR;                      /*catalog lock*/
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
    XUCHAR          file_name[XFILE_NAME_MAX_LEN];
    XUCHAR          id_file_name[XFILE_NAME_MAX_LEN];
    XUCHAR          glb_file_name[XFILE_NAME_MAX_LEN];
  XUCHAR            full_path_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
  XUCHAR            full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
  XUCHAR            full_save_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XBOOL           bIsPropFileInCat=XFALSE;
    XBOOL           bIsFileInXconUse=XFALSE;
    XBOOL           bIsFileInUse=XFALSE;
    XBOOL           b_IsReviewBufferDefaultFile=XFALSE;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;
    XCONNECTION     usedXconn=XCONNECTION_INVALID;


    /*lock catalog*/
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (stat==X_OK){
        stat=RB_FindByXconn(xconn,&rbHandle);
        if (stat == RB_ERR_NOT_FOUND) {
            XDEBUG_LOW_REPORT_0(0u,"RbHandle not found.");
            stat=X_OK;
        }
    }

    if (!(CATALOG_IsReviewBuffer(cat_handle,prog_handle) && rbHandle!=RB_HANDLE_ILLEGAL))
    {
        if (stat==X_OK)
            stat=XCATALOG_GetProgramId(cat_handle,prog_handle,&prog_id);
        if (stat==X_OK)
            stat=XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,file_name);
    if (stat==X_OK)
      stat=XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FULL_FILE_PATH,full_path_name);
        XDEBUG_HIGH_REPORT_3(0u,"recording file name - prog_id=%d, file_name=%s, stat=%d\n",prog_id,file_name,stat);

        if (stat == X_OK)
            stat=CATALOG_IsFileNameInCatalog(cat_handle, prog_id, file_name, &bIsPropFileInCat);
        if (stat==X_OK)
            stat=PVR_isFileUsedByXcon(xconn,file_name,&bIsFileInXconUse,&usedXconn);

        if (stat==X_OK)
            stat=CATALOG_ConvertProgramIdToFileName(prog_id, id_file_name) ;
        if (stat==X_OK)
            stat=RB_GetGlobalNewFileName(cat_handle, prog_handle, id_file_name, glb_file_name); //should change to %s%l6c

        if (stat==X_OK)
            stat=RB_IsDefaultFile (file_name, &b_IsReviewBufferDefaultFile);

        if (stat == X_OK && b_IsReviewBufferDefaultFile) {

            stat=CATALOG_IsFileNameInCatalog(cat_handle, prog_id, glb_file_name, &bIsFileInUse);

            if (stat==X_OK && bIsFileInUse)
                strncpy((char *)glb_file_name,(char *)id_file_name,XFILE_NAME_MAX_LEN);

            if (stat == X_OK && bIsPropFileInCat==XFALSE && bIsFileInXconUse==XFALSE)   //Msky3857
      {
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
            XPVR_GetSaveFullFileName(glb_file_name, full_path_name, full_save_file_name);
            strncpy(full_file_name, full_path_name, XFILE_FULL_PATH_NAME_MAX_LEN);
#else
            if (stat == X_OK)
                stat = XPVR_AddDriveLetterFromFullFileName(file_name,full_path_name,full_file_name);
            if (stat == X_OK)
                stat = XPVR_AddDriveLetterFromFullFileName(glb_file_name,full_path_name,full_save_file_name);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
        if (stat == X_OK)
                  stat=PANEL_RenameFile(full_file_name,full_save_file_name);
      }
            else
                strncpy((char*)glb_file_name,(char*)file_name,XFILE_NAME_MAX_LEN);

            if (stat==X_OK)
                stat=XCATALOG_SetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,glb_file_name);

            XDEBUG_HIGH_REPORT_3(0u,"store file name - prog_id=%d, file_name=%s, stat=%d\n",prog_id,glb_file_name,stat);
        }
        else{
            if ( stat==X_OK && bIsFileInXconUse==XFALSE && (bIsPropFileInCat==XFALSE && (strncmp((char*)file_name,(char*)id_file_name,XFILE_NAME_MAX_LEN)==0) &&
                (strncmp((char*)file_name,(char*)glb_file_name,XFILE_NAME_MAX_LEN)!=0))){
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
            XPVR_GetSaveFullFileName(glb_file_name, full_path_name, full_save_file_name);
            strncpy(full_file_name, full_path_name, XFILE_FULL_PATH_NAME_MAX_LEN);
#else
        if (stat == X_OK)
          stat = XPVR_AddDriveLetterFromFullFileName(file_name,full_path_name,full_file_name);
        if (stat == X_OK)
          stat = XPVR_AddDriveLetterFromFullFileName(glb_file_name,full_path_name,full_save_file_name);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
        if (stat == X_OK)
                  PANEL_RenameFile(full_file_name,full_save_file_name);
                    if (stat==X_OK)
                        stat=XCATALOG_SetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,glb_file_name);

                    XDEBUG_HIGH_REPORT_3(0u,"store file name - prog_id=%d, file_name=%s, stat=%d\n",prog_id,glb_file_name,stat);
            }
            else if (stat==X_OK && bIsFileInXconUse==XFALSE && bIsPropFileInCat==XFALSE && EVENT_IsPast(cat_handle,prog_handle)){
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
            XPVR_GetSaveFullFileName(id_file_name, full_path_name, full_save_file_name);
            strncpy(full_file_name, full_path_name, XFILE_FULL_PATH_NAME_MAX_LEN);
#else
        if (stat == X_OK)
          stat = XPVR_AddDriveLetterFromFullFileName(file_name,full_path_name,full_file_name);
        if (stat == X_OK)
          stat = XPVR_AddDriveLetterFromFullFileName(id_file_name,full_path_name,full_save_file_name);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
        if (stat == X_OK)
                  stat=PANEL_RenameFile(full_file_name,full_save_file_name);

                if (stat==X_OK)
                    stat=XCATALOG_SetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,id_file_name);

                XDEBUG_HIGH_REPORT_3(0u,"store file name - prog_id=%d, file_name=%s, stat=%d\n",prog_id,id_file_name,stat);
            }
        }
    }

    /*unlock catalog*/
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS PVR_SetStartRecordFileName( _in_ XCATHANDLE         cat_handle,
                                           _in_ XPROGHANDLE     prog_handle)
{

    XDEBUG_DEFINE_FUNC("PVR_SetStartRecordFileName")

        XSTATUS         stat = X_OK;
    XSTATUS         cat_lock_stat=X_ERROR;                      /*catalog lock*/
    XSTATUS         pvr_lock_stat = X_ERROR;
    XPROGRAM_ID     prog_id=XPROGRAM_ID_ILLEGAL;
    XUCHAR          file_name[XFILE_NAME_MAX_LEN];
    XUCHAR          default_RB_file_name[XFILE_NAME_MAX_LEN];
    XUCHAR          glb_file_name[XFILE_NAME_MAX_LEN];
    XUCHAR          play_file_name[XFILE_NAME_MAX_LEN];
  XUCHAR            full_path_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
  XUCHAR            full_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
  XUCHAR            full_save_file_name[XFILE_FULL_PATH_NAME_MAX_LEN]="";
    XCONNECTION     playXcon=XCONNECTION_INVALID;
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT	
    PLAY_HANDLE     playHandle=PLAY_HANDLE_ILLEGAL;
#else
	PPLAY_HANDLE 	playHandle=PPLAY_HANDLE_ILLEGAL;
#endif
    XBOOL           bIsFileInPlay=XFALSE;
    XBOOL           bIsFileInUse=XFALSE;
    XBOOL           newFile=XFALSE;
    XBOOL           bIsPlayActive=XFALSE;

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /*lock catalog*/
    if (stat==X_OK) {
        cat_lock_stat=XCATALOG_Lock (cat_handle);
        stat=cat_lock_stat;
    }

    if (CATALOG_IsReviewBuffer(cat_handle,prog_handle)==XFALSE)
    {
        if (stat==X_OK)
            stat=XCATALOG_GetProgramId(cat_handle,prog_handle,&prog_id);

        if (stat==X_OK)
            stat=CATALOG_GetProgramFileName(cat_handle, prog_handle, file_name);

    if (stat==X_OK)
      stat=XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FULL_FILE_PATH,full_path_name);

        XDEBUG_HIGH_REPORT_3(0u,"store file name - prog_id=%d, file_name=%s, stat=%d\n",prog_id,file_name,stat);

        if (stat==XCATALOG_ERR_FILE_DOESNT_EXIST) {
            newFile=XTRUE;
            stat = CATALOG_ConvertProgramIdToFileName(prog_id, file_name);
        }

        if (stat==X_OK)
            stat=RB_GetGlobalNewFileName(cat_handle, prog_handle, file_name, glb_file_name);    //RB_SAVE_TEMP should change to %s%l6c

        if (stat==X_OK){
            stat=PvrGetPlayBackXcon(&playXcon);
            if (stat==X_OK)
                stat=RB_IsXconnActive(playXcon,&bIsPlayActive);
            if (stat==X_OK && bIsPlayActive){
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                stat=Play_FindByXcon(playXcon,PLAY_HANDLE_ILLEGAL,&playHandle);
#else
                stat=PPlay_FindByXcon(playXcon,PPLAY_HANDLE_ILLEGAL,&playHandle);
#endif
                stat=X_OK;
            }
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT			
            if (stat==X_OK && playHandle!=PLAY_HANDLE_ILLEGAL)
			{
                stat=Play_GetFileName(playHandle,play_file_name);
                if (stat==X_OK && bIsPlayActive && !strcmp((char*)file_name,(char*)play_file_name))
                    bIsFileInPlay=XTRUE;
            }
#else
			if (stat==X_OK && playHandle!=PPLAY_HANDLE_ILLEGAL)
			{
				stat=PPlay_GetFileName(playHandle,play_file_name);
				if (stat==X_OK && bIsPlayActive && !strcmp((char*)file_name,(char*)play_file_name))
					bIsFileInPlay=XTRUE;
			}
#endif
            stat=X_OK;
        }

        if (stat==X_OK)
            stat=CATALOG_IsFileNameInCatalog(cat_handle, prog_id, glb_file_name, &bIsFileInUse);

        if (stat==X_OK && bIsFileInUse){
            stat=RB_getNewFileName (0, default_RB_file_name);
            if (stat==X_OK){
                strncpy((char *)glb_file_name,(char *)default_RB_file_name,XFILE_NAME_MAX_LEN);
            }
        }

        if (stat == X_OK && newFile==XFALSE && bIsFileInPlay==XFALSE) {
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
            XPVR_GetSaveFullFileName(glb_file_name, full_path_name, full_save_file_name);
            strncpy(full_file_name, full_path_name, XFILE_FULL_PATH_NAME_MAX_LEN);
#else
        if (stat == X_OK)
          stat = XPVR_AddDriveLetterFromFullFileName(file_name,full_path_name,full_file_name);
        if (stat == X_OK)
          stat = XPVR_AddDriveLetterFromFullFileName(glb_file_name,full_path_name,full_save_file_name);
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */
      if (stat == X_OK)
              stat=PANEL_RenameFile(full_file_name,full_save_file_name);
            stat=X_OK;  //Ignore Rename err
        }
        else if (stat == X_OK && bIsFileInPlay==XTRUE){
            strncpy((char*)glb_file_name,(char*)file_name,XFILE_NAME_MAX_LEN);
        }

        if (stat==X_OK) {
            stat=XCATALOG_SetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,glb_file_name);
        }

        XDEBUG_HIGH_REPORT_3(0u,"recording file name - prog_id=%d, file_name=%s, stat=%d\n",prog_id,glb_file_name,stat);
    }

    /*unlock catalog*/
    if (cat_lock_stat==X_OK)
        cat_lock_stat=XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat!=X_OK)&&(stat==X_OK))
        stat=cat_lock_stat;

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS PVR_isFileUsedByXcon(   _in_ XCONNECTION        xconn,
                                     _in_ XUCHAR                *file_name,
                                     _out_ XBOOL                *is_used,
                                     _out_ XCONNECTION        *usedXconn)
{
                                         /*!<
                                         \Description: Notify the module about a received message
                                         \Parameters:
                                         \- msg :
                                         \Returns: XSTATUS_OK on successful completion
                                         other XSTATUS value if error occured
                                         \*===========================================================================*/

                                         XDEBUG_DEFINE_FUNC("PVR_isFileUsedByXcon")

                                             XSTATUS            stat=X_OK;
                                         XSTATUS            pvr_lock_stat = X_ERROR;
                                         int                i=0;
                                         XUCHAR         conn_file_name[XFILE_NAME_MAX_LEN];
                                         RECORD_HANDLE  recHandles[RECORD_MAX_HANDLES_NUM];
                                         XULONG         num=0;
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT										 
                                         PLAY_HANDLE        playHandles[PLAY_MAX_HANDLES_NUM];
#else
										 PPLAY_HANDLE 	    playHandles[PPLAY_MAX_HANDLES_NUM];
#endif
                                         XCONNECTION        tmpXconn=XCONNECTION_INVALID;
                                         XBOOL          isActive=XFALSE;

                                         *is_used=XFALSE;
                                         *usedXconn = XCONNECTION_INVALID;

                                         /* lock the PVR module data */
                                         if (stat == X_OK) {
                                             pvr_lock_stat = PvrLock ();
                                             stat = pvr_lock_stat;
                                         }

                                         if (stat==X_OK)
                                             stat=Record_GetHandles(RECORD_MAX_HANDLES_NUM,recHandles,&num);

                                         if (stat==X_OK) {
                                             for (i=0 ; i < (int)(num) && i < RECORD_MAX_HANDLES_NUM ; i++) {
                                                 stat=Record_GetXcon(recHandles[i],&tmpXconn);
                                                 if ((stat==X_OK) && (xconn != tmpXconn)){
                                                     stat=RB_IsXconnActive(tmpXconn,&isActive);
                                                     if (stat!=X_OK) {isActive=XFALSE; stat=X_OK;}
                                                 }
                                                 if ((stat==X_OK) && (xconn != tmpXconn) && isActive) {
                                                     stat=Record_GetFileName(recHandles[i],conn_file_name);
                                                     if ((stat==X_OK)  && (!strncmp((char *)file_name,(char *)conn_file_name,XFILE_NAME_MAX_LEN))) {
                                                         *is_used=XTRUE;
                                                         *usedXconn = tmpXconn;
                                                     }
                                                 }
                                             }
                                         }

                                         if (stat==X_OK) {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                                             stat=Play_GetHandles(PLAY_MAX_HANDLES_NUM,playHandles,&num);
#else
                                             stat=PPlay_GetHandles(PPLAY_MAX_HANDLES_NUM,playHandles,&num);
#endif
                                         }

                                         if (stat==X_OK) {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT										 	
                                             for (i=0 ; i < (int)(num) && i < PLAY_MAX_HANDLES_NUM ; i++) 
#else
											 for (i=0 ; i < (int)(num) && i < PPLAY_MAX_HANDLES_NUM ; i++) 
#endif
											 {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                                                 stat=Play_GetXcon(playHandles[i],&tmpXconn);
#else
                                                 stat=PPlay_GetXcon(playHandles[i],&tmpXconn);
#endif
                                                 if ((stat==X_OK) && (xconn != tmpXconn)){
                                                     stat=RB_IsXconnActive(tmpXconn,&isActive);
                                                     if (stat!=X_OK) {isActive=XFALSE; stat=X_OK;}
                                                 }
                                                 if ((stat==X_OK) && (xconn != tmpXconn) && isActive) {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                                                     stat=Play_GetFileName(playHandles[i],conn_file_name);
#else
                                                     stat=PPlay_GetFileName(playHandles[i],conn_file_name);
#endif
                                                     if ((stat==X_OK)  && (!strncmp((char *)file_name,(char *)conn_file_name,XFILE_NAME_MAX_LEN))) {
                                                         *is_used=XTRUE;
                                                         *usedXconn = tmpXconn;
                                                     }
                                                 }
                                             }
                                         }
                                         XDEBUG_LOW_REPORT_2(0u,"PPlay : is_used:%d stat:%d ",*is_used, stat);
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
                                         if(stat==X_OK)
                                         {
                                            stat = PlayHttpIsFileUsedByAnyOtherActiveXcon(xconn, (XCHAR*)file_name, is_used, usedXconn );
                                            XDEBUG_LOW_REPORT_2(0u,"PlayHttp : is_used:%d stat:%d ",*is_used, stat);
                                         }
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
    if(stat==X_OK)
    {
        stat = RBstreamingIsFileUsedByAnyOtherActiveXcon(xconn, (XCHAR*)file_name, is_used, usedXconn );
    }
#endif

#ifdef  XTVSER_FEATURE_RB_EVENT_SYNC_AND_GO
         if((stat==X_OK) && (*is_used == XFALSE))
         {
             stat = TranscodeIsFileUsedByAnyOtherActiveXcon(xconn, (XCHAR*)file_name, is_used, usedXconn);
         }
#endif


                                         XDEBUG_ASSERT (stat == X_OK);

                                         /* unlock the PVR module data */
                                         if (pvr_lock_stat == X_OK) {
                                             pvr_lock_stat = PvrUnlock();
                                         }

                                         return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS  XPVR_StopCurrentRecording_internal( _in_  XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC("XPVR_StopCurrentRecording_internal")

        XSTATUS stat = X_OK;
    XSTATUS         pvr_lock_stat = X_ERROR;
    RECORD_HANDLE rec_handle = RECORD_HANDLE_ILLEGAL;  /* record handle for the program to stop */
    RECORD_HANDLE rec_next_handle = RECORD_HANDLE_ILLEGAL;  /* record handle for the program to stop */
    XSTATUS handle_stat = X_ERROR;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE prog_handle = XPROGHANDLE_ILLEGAL;  /* program handle for the program to stop */
    RECORD_STATE    recState=E_RECORD_STATE_UNDEF;
    XCONNECTION     recXconn=XCONNECTION_INVALID;
    XCONNECTION     rbRecXconn=XCONNECTION_INVALID;
    RB_HANDLE       rbHandle=RB_HANDLE_ILLEGAL;

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* fetch handle to the DB for the program */
    if (stat == X_OK) {
        stat = PVR_GetCatalogHandle (&cat_handle);
    }
    if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id);
        stat = handle_stat;
    }
    /* fetch record handle for the program */
    if (stat == X_OK) {
        stat = Record_FindByProgram (prog_id, &rec_handle);
    }
    /* if program is not recording - return error */
    if (stat == RECORD_ERR_NOT_FOUND) {
        stat = PVR_ERR_NOT_RUNNING;
    }
    if ((stat == X_OK) && (CATALOG_IsReviewBuffer (cat_handle, prog_handle) == XTRUE)) {
        stat=Record_GetXcon(rec_handle,&recXconn);
        if (stat == X_OK){
            stat=RB_FindByXconn(recXconn,&rbHandle);
            if (stat == X_OK){
                stat=RB_GetRecordXcon(rbHandle,&rbRecXconn);    /* In case of play review buffer but rec continue (non RB) */
            }                                                   /* For example - In advance clash */
            else{
                XDEBUG_LOW_REPORT_0(0u,"RbHandle not found.");
                stat = X_OK;
            }
        }

        /* RB recording has been stopped, but there is still a record event on it */
        /* Stop here the record then the flag SFRB will be removed in RB module when */
        /* receiving the notification RECORD_ENDED */
        if (rbRecXconn!=recXconn){
            if (stat == X_OK) {
                stat = Record_Stop (rec_handle, XFALSE);
                XDEBUG_LOW_REPORT_2(0u,"Record stopped - prog_id= %d, stat = %d  \n", prog_id, stat);
            }
        } else if (stat==X_OK) {
            /* if this is a RB program - only set it as not SFRB */
            stat=RB_SetSaveItemFromRBInternal (cat_handle,prog_handle,XFALSE);
            XDEBUG_LOW_REPORT_2(0u,"Current/Future event - unsign SFRB - prog_id= %d, stat = %d  \n", prog_id, stat);

            if (stat==X_OK){
                stat=Record_GetState(rec_handle,&recState);
#ifdef RECORD_EXTENSIONS
                if (stat==X_OK && (recState==E_RECORD_STATE_SGT ||  recState==E_RECORD_STATE_PRE_TUNE || recState==E_RECORD_STATE_SREX)){
#else
                if (stat==X_OK && (recState==E_RECORD_STATE_SGT ||  recState==E_RECORD_STATE_PRE_TUNE)){
#endif
                    if (stat==X_OK){
                        stat=Record_FindByXcon(recXconn,rec_handle,&rec_next_handle);
                        stat=X_OK;
                    }
                    if (stat==X_OK && rec_handle!=RECORD_HANDLE_ILLEGAL && rec_next_handle!=RECORD_HANDLE_ILLEGAL)
                        stat = Record_Stop (rec_handle, XFALSE);
                }
            }
        }
    } else {
        /* if it is a regular program - stop it */
        if (stat == X_OK) {
            stat = Record_Stop (rec_handle, XFALSE);
        }
        XDEBUG_HIGH_REPORT_2(0u,"Record stopped - prog_id= %d, stat = %d  \n", prog_id, stat);
    }

    /* free program and catalog handle */
    if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    return stat;
}

/*==========================================================================*/

#ifdef XTVSER_FEATURE_PDL
XSTATUS XPVR_CTRANSFER_IsPlaybackPossible(
    XPROGRAM_ID prog_id,
    XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
    XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pState)
{
    XDEBUG_DEFINE_FUNC("XPVR_CTRANSFER_IsPlaybackPossible")
    XSTATUS stat = X_OK;
    PPC_STATE ppc_state;

    XDEBUG_EAPIENTER_2(0u, "prog_id:%u, param_handle:%u", prog_id, params);
    /*
    * Check validity of Prog Id (XSTATUS_NO_SUCH_PROG),
    * check whether appropriate for PPC check (XSTATUS_PROGRAM_NOT_SUPPORTED)
    * check validity of params bag (XSTATUS_INVALID_PARAMS).
    * If all of the above pass, then determine whether there is "enough content".
    */

    *pState = XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ILLEGAL;

    stat = PPC_StateQuery(
        PPC_STATE_QUERY_ENOUGH_CONTENT_TO_PLAY,
        prog_id, (PBAG_HANDLE) params, &ppc_state);

    if (stat == X_OK) {
        switch (ppc_state) {
            case PPC_STATE_ENOUGH_CONTENT:
                *pState = XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ENOUGH_CONTENT_TO_PLAY;
                break;
            case PPC_STATE_NOT_ENOUGH_CONTENT:
                *pState = XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_NOT_ENOUGH_CONTENT_TO_PLAY;
                break;
            default:
                *pState = XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ILLEGAL;
                XDEBUG_ASSERT_ZERO("Unknown PPC state returned");
                stat = X_ERROR;
                break;
        }
    }
    XDEBUG_LOW_REPORT_2(0u,"stat= %d, pState= %d", stat, *pState);
    return stat;
}

/*==========================================================================*/
XSTATUS XPVR_CTRANSFER_GetTimetoReadyForPlayback(
                                    _in_ XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle,
                                    _out_ XDURATION *pReady_for_playback_in_ms)
{
    XSTATUS stat = X_OK;

    XDEBUG_DEFINE_FUNC("XPVR_CTRANSFER_GetTimetoReadyForPlayback")

    XDEBUG_EAPIENTER_1(0u, "monitor_handle : %u", monitor_handle);

    stat = PPC_GetTimetoReadyForPlayback(
                            (PPC_MONITOR_HANDLE) monitor_handle,
                            pReady_for_playback_in_ms );



    return stat;
}

/*==========================================================================*/

XSTATUS XPVR_CTRANSFER_CreatePlaybackPossibleMonitor(
    XPROGRAM_ID prog_id,
    XLOCATOR *pDest,
    XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
    XPVR_CTRANSFER_MONITOR_HANDLE *pMonitor_handle,
    XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE *pMonitor_state)
{
    XDEBUG_DEFINE_FUNC("XPVR_CTRANSFER_CreatePlaybackPossibleMonitor")

    XSTATUS stat = X_OK;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR(pDest, dest);

    XDEBUG_EAPIENTER_3(0u, "prog_id:%u, dest:%s, params:%u", prog_id, dest, params);

    *pMonitor_handle = XPVR_CTRANSFER_MONITOR_HANDLE_ILLEGAL;

    /* See comments to this function for handling program or parameter errors. */

    /* The spec says that XSTATUS_NO_SUCH_PROG is returned if no catalog entry.
    * Also, XSTATUS_PROGRAM_NOT_SUPPORTED is returned if PPC is not appropriate for the
    * given program. Finally, if the parameters in the bag are invalid in some way
    * then XSTATUS_INVALID_PARAMS is returned here.
    */
    stat = XPVR_CTRANSFER_IsPlaybackPossible(prog_id, params, pMonitor_state);

    if (stat == X_OK) {
        switch (*pMonitor_state) {
            case XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_ENOUGH_CONTENT_TO_PLAY:
                /* Do nothing. Pass back "ILLEGAL monitor handle, set above. */
                break;

            case XPVR_CTRANSFER_PLAYBACK_POSSIBLE_STATE_NOT_ENOUGH_CONTENT_TO_PLAY:
                /*
                * Start the monitor. If there is no room for more monitors,
                * return PPC_ERR_CANT_ALLOCATE which is equal to XSTATUS_LIST_FULL
                * (see PPC.H).
                */
                stat = PPC_StartMonitoringDownload(
                    prog_id,
                    (PBAG_HANDLE) params,
                    pDest,
                    (PPC_MONITOR_HANDLE *) pMonitor_handle);
                XDEBUG_LOW_REPORT_3(0u,"Monitor started for prog_id= %ld, pMonitor_handle= %d, stat= %d",
                    prog_id, *pMonitor_handle, stat);
                break;

            default:
                break;
        }
    }

    XDEBUG_EAPIEXIT_3(0u, "status:%d, monitor handle:%u, state:%d", stat, *pMonitor_handle, *pMonitor_state);

    return stat;
}

/*==========================================================================*/

XSTATUS XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor(
    XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle)
{
    XDEBUG_DEFINE_FUNC("XPVR_CTRANSFER_DestroyPlaybackPossibleMonitor")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u,"monitor_handle= %d", monitor_handle);

    stat = PPC_StopMonitoringDownload((PPC_MONITOR_HANDLE) monitor_handle);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/

XSTATUS XPVR_CTRANSFER_GetMonitorProgramId(
    XPVR_CTRANSFER_MONITOR_HANDLE monitor_handle,
    XPROGRAM_ID *pProg_id)
{
    XDEBUG_DEFINE_FUNC("XPVR_CTRANSFER_GetMonitorProgramId")

    XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_1(0u,"monitor_handle= %d", monitor_handle);

    stat =  PPC_GetProgramByMonitorHandle((PPC_MONITOR_HANDLE) monitor_handle, pProg_id);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, prog_id:%u", stat, *pProg_id);

    return stat;
}
#endif

/*==========================================================================*/
PUBFUNC  XSTATUS XPVR_PlayParamsCreate (XPVR_PLAY_PARAMS_HANDLE *pPlay_params) {

    XDEBUG_DEFINE_FUNC("XPVR_PlayParamsCreate")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_0(0u, "");

    stat = Play_Pbag_Create((PBAG_HANDLE *) pPlay_params);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, param_handle:%u", stat, *pPlay_params);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_PlayParamsDestroy (XPVR_PLAY_PARAMS_HANDLE play_params) {

    XDEBUG_DEFINE_FUNC("XPVR_PlayParamsDestroy")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "play_params:%u", play_params);

    stat = Play_Pbag_Destroy((PBAG_HANDLE) play_params);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_PlayParamsSetSpeed (XPVR_PLAY_PARAMS_HANDLE play_params, XLONG speed) {

    XDEBUG_DEFINE_FUNC("XPVR_PlayParamsSetSpeed")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "play_params:%u, speed:%d", play_params, speed);

    stat = Play_Pbag_SetSpeed((PBAG_HANDLE) play_params, speed);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_PlayParamsSetPosition (XPVR_PLAY_PARAMS_HANDLE play_params,
                                            XPOSITION_OFFSET origin,
                                            XLONG position_in_ms) {
    XDEBUG_DEFINE_FUNC("XPVR_PlayParamsSetPosition")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_3(0u, "play_params:%u, origin%d, position:%d", play_params, origin, position_in_ms);

    stat = Play_Pbag_SetPosition((PBAG_HANDLE) play_params, origin, position_in_ms);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_PlayParamsSetPreviewMode (XPVR_PLAY_PARAMS_HANDLE play_params, XBOOL is_preview_mode) {
    XDEBUG_DEFINE_FUNC("XPVR_PlayParamsSetPreviewMode")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "play_params:%u, is_preview_mod:%s", play_params, XBOOL_TO_STRING(is_preview_mode));

    stat = Play_Pbag_SetIsPreviewMode((PBAG_HANDLE) play_params, is_preview_mode);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_PlayParamsSetLedMode (XPVR_PLAY_PARAMS_HANDLE play_params, XLED_MODE led_mode) {
    XDEBUG_DEFINE_FUNC("XPVR_PlayParamsSetLedMode")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "play_params:%u, led_mode:%d", play_params, led_mode);

    stat = Play_Pbag_SetLedMode((PBAG_HANDLE) play_params, led_mode);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/

PUBFUNC XSTATUS XPVR_PlayParamsSetStopMode (XPVR_PLAY_PARAMS_HANDLE play_params, XSTOP_MODE stop_mode) {
    XDEBUG_DEFINE_FUNC("XPVR_PlayParamsSetStopMode")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "play_params:%u, stop_mode:%d", play_params, stop_mode);

    stat = Play_Pbag_SetStopMode((PBAG_HANDLE) play_params, stop_mode);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/

PUBFUNC XSTATUS XPVR_PlayParamsSetDecoderType (XPVR_PLAY_PARAMS_HANDLE play_params, XDECODER_TYPE decoder_type) {
    XDEBUG_DEFINE_FUNC("XPVR_PlayParamsSetDecoderType")
    XSTATUS stat = XSTATUS_OK;
    XDEBUG_EAPIENTER_2(0u, "play_params:%u, decoder_type:%d", play_params, decoder_type);
    stat = Play_Pbag_SetDecoderType((PBAG_HANDLE) play_params, decoder_type);
    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}
PUBFUNC XSTATUS XPVR_PlayParamsSetProgramType (XPVR_PLAY_PARAMS_HANDLE play_params, XPVR_PLAY_PROGRAM_TYPE program_type){
        XDEBUG_DEFINE_FUNC("XPVR_PlayParamsSetProgramType")

        XSTATUS stat = XSTATUS_OK;

        XDEBUG_EAPIENTER_2(0u, "play_params:%u, program_type:%d", play_params, program_type);

        stat = Play_Pbag_SetProgramType((PBAG_HANDLE) play_params, program_type);

        XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

        return stat;
}

/*==========================================================================*/

XSTATUS XPVR_PlayParamsSetProgID (XPVR_PLAY_PARAMS_HANDLE play_params, XPROGRAM_ID prog_id){
        XDEBUG_DEFINE_FUNC("XPVR_PlayParamsSetProgID")

        XSTATUS stat = XSTATUS_OK;

        XDEBUG_EAPIENTER_2(0u, "play_params:%u, prog_id:%d", play_params, prog_id);

        stat = Play_Pbag_SetProgID((PBAG_HANDLE) play_params, prog_id);

        XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

        return stat;
}


XSTATUS XPVR_PlayParamsSetOfferID (XPVR_PLAY_PARAMS_HANDLE play_params, XULONG offer_id){
    XDEBUG_DEFINE_FUNC("XPVR_PlayParamsSetOfferID")

        XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "play_params:%u, offer_id:%d", play_params, offer_id);

    stat = Play_Pbag_SetOfferID((PBAG_HANDLE) play_params, offer_id);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;

}

XSTATUS XPVR_PlayParamSetDRMflags  (XPVR_PLAY_PARAMS_HANDLE play_params, XSHORT flags){
    XDEBUG_DEFINE_FUNC("XPVR_PlayParamSetDRMflags")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "play_params:%u, flags:%d", play_params, flags);

    stat = Play_Pbag_SetDRMFlags((PBAG_HANDLE) play_params, flags);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;

}


XSTATUS XPVR_PlayParamSetHFECM (XPVR_PLAY_PARAMS_HANDLE play_params, _in_ HFECM_TYPE* phfecm){
    XDEBUG_DEFINE_FUNC("XPVR_PlayParamSetHFECM")

    XSTATUS stat = XSTATUS_OK;

    stat = Play_Pbag_SetHFCEM((PBAG_HANDLE) play_params, phfecm);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;

}
XSTATUS XPVR_PlayParamSetContentID (XPVR_PLAY_PARAMS_HANDLE play_params, XUCHAR* content_id,int length){

    XDEBUG_DEFINE_FUNC("XPVR_PlayParamSetContentID")

        XSTATUS stat = XSTATUS_OK;

    stat = Play_Pbag_SetContentID((PBAG_HANDLE) play_params, content_id,length);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}


XSTATUS XPVR_PlayParamsSetRemoteLoggingContent (_in_ XPVR_PLAY_PARAMS_HANDLE play_params, _in_ XUCHAR* ex_content_logging_details, _in_ XULONG num_of_bytes) {

    XDEBUG_DEFINE_FUNC("XPVR_PlayParamsSetRemoteLoggingContent")

    XSTATUS stat = XSTATUS_OK;
    stat = Play_Pbag_SetRemoteLoggingContent((PBAG_HANDLE) play_params, ex_content_logging_details, num_of_bytes);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

#ifdef XTVSER_FEATURE_DRM_ABR_VOD

#if 0

//following function commented, it may be used in future

XSTATUS XPVR_PlayParamSetKeyFileURI (
                                    _in_ XPVR_PLAY_PARAMS_HANDLE    play_params,
                                    _in_ KEY_FILE_URI *keyFileURI ) {

    XDEBUG_DEFINE_FUNC("XPVR_PlayParamSetKeyFileURI")


    XSTATUS stat = XSTATUS_OK;

    stat = Play_Pbag_SetKeyFileURI((PBAG_HANDLE)play_params,keyFileURI);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;

}
#endif

XSTATUS XPVR_PlayParamSetPhysicalContentID (
                                    _in_ XPVR_PLAY_PARAMS_HANDLE      play_params,
                                    _in_ PHYSICAL_CONTENT_ID *physicalContentID ) {

    XDEBUG_DEFINE_FUNC("XPVR_PlayParamSetPhysicalContentID")

    XSTATUS stat = XSTATUS_OK;

    stat = Play_Pbag_SetPhysicalContentID((PBAG_HANDLE)play_params,physicalContentID);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;

}

XSTATUS XPVR_PlayParamSetDeliveryType (
                                    _in_ XPVR_PLAY_PARAMS_HANDLE      play_params,
                                    _in_ XULONG delivery_type ) {

    XDEBUG_DEFINE_FUNC("XPVR_PlayParamSetDeliveryType")

    XSTATUS stat = XSTATUS_OK;

    stat = Play_Pbag_SetDeliveryType((PBAG_HANDLE)play_params,delivery_type);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;

}

#endif

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_LiveParamsCreate (XPVR_LIVE_PARAMS_HANDLE *pLive_params) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveParamsCreate")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_0(0u, "");

    stat = Live_Pbag_Create((PBAG_HANDLE *) pLive_params);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, param_handle:%u", stat, *pLive_params);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_LiveParamsDestroy (XPVR_LIVE_PARAMS_HANDLE live_params) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveParamsDestroy")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "live_params:%u", live_params);

    stat = Live_Pbag_Destroy((PBAG_HANDLE) live_params);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_LiveParamsSetAction (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG action) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveParamsSetAction")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "live_params:%u, action:%u", live_params, action);

    stat = Live_Pbag_SetAction((PBAG_HANDLE) live_params, action);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_LiveParamsSetStrategy (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG strategy) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveParamsSetStrategy")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "live_params:%u, strategy:%u", live_params, strategy);

    stat = Live_Pbag_SetStrategy((PBAG_HANDLE) live_params, strategy);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_LiveParamsSetPriority (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG priority) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveParamsSetPriority")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "live_params:%u, priority:%u", live_params, priority);

    stat = Live_Pbag_SetPriority((PBAG_HANDLE) live_params, (E_JOB_PRIORITY)priority);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_LiveParamsSetRunningPriority (XPVR_LIVE_PARAMS_HANDLE live_params, XULONG running_priority) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveParamsSetRunningPriority")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "live_params:%u, running_priority:%u", live_params, running_priority);

    stat = Live_Pbag_SetRunningPriority((PBAG_HANDLE) live_params, (E_JOB_PRIORITY)running_priority);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_LiveParamsSetPhysicalTuner (XPVR_LIVE_PARAMS_HANDLE live_params, int specific_physical_tuner)  {
    XDEBUG_DEFINE_FUNC("XPVR_LiveParamsSetPhysicalTuner")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "live_params:%u, specific_physical_tuner:%d", live_params, specific_physical_tuner);

    stat = Live_Pbag_SetSpecificPhysicalTuner((PBAG_HANDLE) live_params, specific_physical_tuner);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_LiveParamsSetStopMode (XPVR_LIVE_PARAMS_HANDLE live_params, XSTOP_MODE  stop_mode) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveParamsSetStopMode")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "live_params:%u, stop_mode:%d", live_params, stop_mode);

    stat = Live_Pbag_SetStopMode((PBAG_HANDLE) live_params, stop_mode);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_LiveParamsSetSpeed (XPVR_LIVE_PARAMS_HANDLE live_params, XLONG speed) {

    XDEBUG_DEFINE_FUNC("XPVR_LiveParamsSetSpeed")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "live_params:%u, speed:%d", live_params, speed);

    stat = Live_Pbag_SetSpeed((PBAG_HANDLE) live_params, speed);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_LiveParamsSetPosition (XPVR_LIVE_PARAMS_HANDLE live_params,
                                            XPOSITION_OFFSET origin,
                                            XLONG position_in_ms) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveParamsSetPosition")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_3(0u, "live_params:%u, origin%d, position:%d", live_params, origin, position_in_ms);

    stat = Live_Pbag_SetPosition((PBAG_HANDLE) live_params, origin, position_in_ms);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_LiveParamsSetDecoderType (XPVR_LIVE_PARAMS_HANDLE live_params,
                                            XDECODER_TYPE  dec_type) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveParamsSetPosition")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "live_params:%u, dec_type:%d", live_params, dec_type);

    stat = Live_Pbag_SetDecoderType((PBAG_HANDLE) live_params, dec_type);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}


XSTATUS XPVR_LiveParamsSetLiveType (XPVR_LIVE_PARAMS_HANDLE live_params, XLONG live_type)
{
    XDEBUG_DEFINE_FUNC("XPVR_LiveParamsSetLiveType")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "live_params:%u, live_type:%d", live_params, live_type);

    stat = Live_Pbag_SetLiveType((PBAG_HANDLE) live_params, live_type);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}


/*==========================================================================*/
PUBFUNC XSTATUS XPVR_DtuneParamsCreate (XPVR_DTUNE_PARAMS_HANDLE *pDtune_params) {
    XDEBUG_DEFINE_FUNC("XPVR_DtuneParamsCreate")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_0(0u, "");

    stat = Dtune_Pbag_Create((PBAG_HANDLE *) pDtune_params);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, param_handle:%u", stat, *pDtune_params);
    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_DtuneParamsDestroy (XPVR_DTUNE_PARAMS_HANDLE dtune_params) {
    XDEBUG_DEFINE_FUNC("XPVR_DtuneParamsDestroy")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "dtune_params:%u", dtune_params);

    stat = Dtune_Pbag_Destroy((PBAG_HANDLE) dtune_params);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_DtuneParamsSetPriority (XPVR_DTUNE_PARAMS_HANDLE dtune_params, E_JOB_PRIORITY priority) {
    XDEBUG_DEFINE_FUNC("XPVR_DtuneParamsSetPriority")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "dtune_params:%u, job priority:%d", dtune_params, priority);

    stat = Dtune_Pbag_SetPriority((PBAG_HANDLE) dtune_params, priority);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetDtuneHandles(int max_handles_num,
                                     XPVR_DTUNE_HANDLE *pDtune_handles,
                                     int *pNum_handles)
{
    XDEBUG_DEFINE_FUNC("XPVR_GetDtuneHandles")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "max_handles:%d, pDtune_handles:0x%p", max_handles_num, pDtune_handles);

    stat = DTUNE_GetHandles(max_handles_num, (DTUNE_HANDLE *)pDtune_handles, pNum_handles);

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    {
        int i = 0;
        for (i=0; i<*pNum_handles; i++) {
            XDEBUG_EAPIEXIT_2(0u, "dtune handle[%d]:%u", i, pDtune_handles[i]);
        }
    }
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    XDEBUG_EAPIEXIT_2(0u, "status:%d, num_handles", stat, *pNum_handles);

    return stat;
}
/*===========================================================================*/
XSTATUS XPVR_DtuneInfoCreate(XPVR_DTUNE_HANDLE dtune_handle,
                             XPVR_DTUNE_INFO_HANDLE *pDtune_info_handle )
{
    XDEBUG_DEFINE_FUNC("XPVR_DtuneInfoCreate")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "dtune_handle:%u", dtune_handle);

    stat = DTUNE_CreateInfoBag((DTUNE_HANDLE) dtune_handle, (PBAG_HANDLE *) pDtune_info_handle);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, dtune_info_handle", stat, *pDtune_info_handle);

    return stat;
}
/*==========================================================================*/
XSTATUS XPVR_DtuneInfoDestroy(XPVR_DTUNE_INFO_HANDLE dtune_info_handle)
{
    XDEBUG_DEFINE_FUNC("XPVR_DtuneInfoDestroy")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "dtune_info_handle:%u", dtune_info_handle);

    stat = DtuneInfo_Pbag_Destroy((PBAG_HANDLE) dtune_info_handle);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}
/*===========================================================================*/
XSTATUS XPVR_DtuneInfoGetStatus(XPVR_DTUNE_INFO_HANDLE dtune_info_handle ,
                                XPVR_DTUNE_STATUS *pStatus )
{
    XDEBUG_DEFINE_FUNC("XPVR_DtuneInfoGetStatus")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "dtune_info_handle:%u", dtune_info_handle);

    stat = DtuneInfo_Pbag_GetStatus((PBAG_HANDLE) dtune_info_handle, pStatus);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, dtune_status:%d", stat, *pStatus);

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetLiveHandles(int max_handles_num,
                                    XPVR_LIVE_HANDLE *pLive_handles,
                                    int *pNum_handles) {
    XDEBUG_DEFINE_FUNC("XPVR_GetLiveHandles")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "max_handles:%d, pLive_handles:0x%p", max_handles_num, pLive_handles);

    stat = LIVE_GetHandles(max_handles_num, (LIVE_HANDLE *)pLive_handles, pNum_handles);

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    {
        int i = 0;
        for (i=0; i<*pNum_handles; i++) {
            XDEBUG_EAPIEXIT_2(0u, "live handle[%d]:%u", i, pLive_handles[i]);
        }
    }
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    XDEBUG_EAPIEXIT_2(0u, "status:%d, num_handles:%d", stat, *pNum_handles);

    return stat;
}
/*===========================================================================*/
PUBFUNC XSTATUS XPVR_LiveInfoCreate(XPVR_LIVE_HANDLE live_handle, XPVR_LIVE_INFO_HANDLE *pLive_info_handle ) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveInfoCreate")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "live_handle:%u", live_handle);

    stat = LIVE_CreateInfoBag((LIVE_HANDLE) live_handle, (PBAG_HANDLE *) pLive_info_handle);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, live_info_handle:%u", stat, *pLive_info_handle);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_LiveInfoDestroy(XPVR_LIVE_INFO_HANDLE live_info_handle) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveInfoDestroy")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "live_info_handle:%u", live_info_handle);

    stat = LiveInfo_Pbag_Destroy((PBAG_HANDLE) live_info_handle);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_LiveInfoGetSource(XPVR_LIVE_INFO_HANDLE live_info_handle, XLOCATOR *pSrc) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveInfoGetSource")

    XSTATUS stat = XSTATUS_OK;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    XDEBUG_EAPIENTER_1(0u, "live_info_handle:%u", live_info_handle);

    stat = LiveInfo_Pbag_GetSrc((PBAG_HANDLE) live_info_handle, pSrc);

    TYPE2STR_EAPI_XLOCATOR(pSrc, src);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, src:%s", stat, src);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_LiveInfoGetDestination(XPVR_LIVE_INFO_HANDLE live_info_handle, XLOCATOR *pDest) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveInfoGetDestination")

    XSTATUS stat = XSTATUS_OK;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    XDEBUG_EAPIENTER_1(0u, "live_info_handle:%u", live_info_handle);

    stat = LiveInfo_Pbag_GetDest((PBAG_HANDLE) live_info_handle, pDest);

    TYPE2STR_EAPI_XLOCATOR(pDest, dest);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, dest:%s", stat, dest);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_LiveInfoGetXconn(XPVR_LIVE_INFO_HANDLE live_info_handle, XCONNECTION *pXconn) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveInfoGetXconn")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "live_info_handle:%u", live_info_handle);

    stat = LiveInfo_Pbag_GetXconn((PBAG_HANDLE) live_info_handle, pXconn);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, xcon:%u", stat, *pXconn);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_LiveInfoGetStrategy(XPVR_LIVE_INFO_HANDLE live_info_handle, XULONG *pStrategy) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveInfoGetStrategy")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "live_info_handle:%u", live_info_handle);

    stat = LiveInfo_Pbag_GetStrategy((PBAG_HANDLE) live_info_handle, pStrategy);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, strategy:%u", stat, *pStrategy);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_LiveInfoGetStatus(XPVR_LIVE_INFO_HANDLE live_info_handle, XPVR_LIVE_STATUS *pStatus) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveInfoGetStatus")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "live_info_handle:%u", live_info_handle);

    stat = LiveInfo_Pbag_GetStatus((PBAG_HANDLE) live_info_handle, pStatus);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, live status:%d", stat, *pStatus);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_LiveInfoGetAction(XPVR_LIVE_INFO_HANDLE live_info_handle, XULONG *pAction) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveInfoGetAction")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "live_info_handle:%u", live_info_handle);

    stat = LiveInfo_Pbag_GetAction((PBAG_HANDLE) live_info_handle, pAction);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, action:%u", stat, *pAction);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_LiveInfoGetSpeed(XPVR_LIVE_INFO_HANDLE live_info_handle, XLONG *pSpeed) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveInfoGetSpeed")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "live_info_handle:%u", live_info_handle);

    stat = LiveInfo_Pbag_GetSpeed((PBAG_HANDLE) live_info_handle, pSpeed);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, live speed:%d", stat, *pSpeed);

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_LiveInfoGetPosition(XPVR_LIVE_INFO_HANDLE live_info_handle, XLONG *pPosition_in_ms) {
    XDEBUG_DEFINE_FUNC("XPVR_LiveInfoGetPosition")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "live_info_handle:%u", live_info_handle);

    stat = LiveInfo_Pbag_GetPosition((PBAG_HANDLE) live_info_handle, pPosition_in_ms);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, Position:%d", stat, *pPosition_in_ms);

    return stat;
}


/*===========================================================================*/
#ifdef XTVSER_FEATURE_PDL
PUBFUNC XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsCreate(
    XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE *pParams) {

    XDEBUG_DEFINE_FUNC("XPVR_CTRANSFER_PlaybackPossibleParamsCreate")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_0(0u, "");

    stat = PPC_PlaybackPossible_Pbag_Create((PBAG_HANDLE *) pParams);

    XDEBUG_EAPIEXIT_2(0u, "status:%d, handle:%u", stat, *pParams);

    return stat;
}

/*==========================================================================*/
PUBFUNC XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsDestroy(
    XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params) {

    XDEBUG_DEFINE_FUNC("XPVR_CTRANSFER_PlaybackPossibleParamsDestroy")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_1(0u, "params handle:%u", params);

    stat = PPC_PlaybackPossible_Pbag_Destroy((PBAG_HANDLE) params);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
/* Set the parameter mode. */
PUBFUNC XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMode(
    XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
    XPVR_CTRANSFER_PLAYBACK_POSSIBLE_MODE mode) {

    XDEBUG_DEFINE_FUNC("XPVR_CTRANSFER_PlaybackPossibleParamsSetMode")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "params handle:%u, mode:%d", params, mode);

    stat = PPC_PlaybackPossible_Pbag_SetMode((PBAG_HANDLE) params, mode);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
/* Set the desired play position to be checked for enough content. */
PUBFUNC XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetPosition(
    XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
    XPOSITION_OFFSET offset, XLONG position_in_ms) {

    XDEBUG_DEFINE_FUNC("XPVR_CTRANSFER_PlaybackPossibleParamsSetPosition")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_3(0u, "params handle:%u, offset:%d, position:%d",
        params, offset, position_in_ms);

    stat = PPC_PlaybackPossible_Pbag_SetPosition(
            (PBAG_HANDLE) params, offset, position_in_ms);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
/*
* Set the desired Tr value  how much resident content must be on disk
* beyond the desired play position. Must be set with Tf.
*/
PUBFUNC XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayDuration(
    XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
    XDURATION duration) {

    XDEBUG_DEFINE_FUNC("XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayDuration")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "params handle:%u, duration:%d", params, duration);

    stat = PPC_PlaybackPossible_Pbag_SetMinPlaybackDuration(
            (PBAG_HANDLE) params, duration);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
/*
* Set the desired Tf value  how much future content must be on disk
* beyond the desired play position. Must be set with Tr.
*/
PUBFUNC XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayFutureDuration(
    XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
    XDURATION duration) {

    XDEBUG_DEFINE_FUNC("XPVR_CTRANSFER_PlaybackPossibleParamsSetMinPlayFutureDuration")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "params handle:%u, duration:%d", params, duration);

    stat = PPC_PlaybackPossible_Pbag_SetMinPlaybackFutureDuration(
            (PBAG_HANDLE) params, duration);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

/*==========================================================================*/
/*
* Set the desired T0 value how long the download must be active before
* taking into account download progress (e.g. bit rate).
*/
PUBFUNC XSTATUS XPVR_CTRANSFER_PlaybackPossibleParamsSetMinDownloadTime(
    XPVR_CTRANSFER_PLAYBACK_POSSIBLE_PARAMS_HANDLE params,
    XDURATION duration) {

    XDEBUG_DEFINE_FUNC("XPVR_CTRANSFER_PlaybackPossibleParamsSetMinDownloadTime")

    XSTATUS stat = XSTATUS_OK;

    XDEBUG_EAPIENTER_2(0u, "params handle:%u, duration:%d", params, duration);

    stat = PPC_PlaybackPossible_Pbag_SetMinDownloadDuration(
            (PBAG_HANDLE) params, duration);

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}

#endif
/*===========================================================================*/
/*----------------------------------------------------------------------------*\
Internal functions
\*----------------------------------------------------------------------------*/

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS pvrDestClientInfoInit(void)
/*!<
\Description: initiate pvrDestClientInfo array with default values
\Parameters:
\Returns: XSTATUS_OK on successful completion
other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("pvrDestClientInfoInit")

        XSTATUS stat=X_OK;  /*function status*/
    int     i = 0;
    int     j = 0;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    for (i = 0 ; i < XPVR_MAX_DESTINATIONS ; i++){

        XDEBUG_EXTBEFORE_0(0u, "XMW_LOCATOR_MakeNull");

        XMW_LOCATOR_MakeNull(&(pvrDestClientInfo[i].dest)); /* TODO: should change to illegal value */

        TYPE2STR_EAPI_XLOCATOR(&(pvrDestClientInfo[i].dest) , src_str);
        XDEBUG_EXTAFTER_1(0u, "XMW_LOCATOR_MakeNull. xlocator:%s", src_str);
        /* Should check if need to set to default dest values */

        for (j = 0 ; j < XPVR_MAX_DESTINATION_XCLIENTS ; j++){
            pvrDestClientInfo[i].xclient_id[j] = XCLIENT_ILLEGAL_ID;
        }
    }

    /* Set that data is initialized. */
    IsPvrDestClientInfoInit = XTRUE;


    return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrHandleDeletedProgram (_in_ XPROGRAM_ID prog_id,
                                         _in_ XCONNECTION stopped_xcon)
                                         /*!<
                                         \Description: check if program needs to be deleted, and if it is, and it can be deleted, deletes it.
                                         This function will normally be called after recording, playback or PullVOD Play of the
                                         program has stopped.
                                         \Parameters:
                                         prog_id - the program that needs to be deleted.
                                         stopped_xcon - the stopped xconnection which caused the call.
                                         \Returns: XSTATUS_OK on successful completion
                                         other XSTATUS value if error occured
                                         \*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PvrHandleDeletedProgram")

        XBOOL               is_deleted      = XFALSE;           /* whether the program needs to be deleted*/
    XBOOL               is_free         = XTRUE;            /* whether the program is free to be deleted */
    XBOOL               is_in_del = XFALSE;         /*whether it is already in deletion process*/
    XPVR_PROGRAM_INFO   progInfo;
    XCATHANDLE          cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle = XPROGHANDLE_ILLEGAL;

    XHISTORY_STATE      history_state = E_XHISTORY_STATE_UNDEF;
    XULONG              delete_strategy = 0;                /* strategy for deleting programs */

    XSTATUS             stat=X_OK;              /*function status*/
    XSTATUS             handle_stat = X_ERROR;
    int                 i=0;

    /* fetch handle to the DB for the program */
    if (stat == X_OK) {
        stat = PVR_GetCatalogHandle (&cat_handle);
    }
    if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle,prog_id);
        stat = handle_stat;
    }

    /*Check whether is already in deletion process*/
    if (stat == X_OK) {
        stat = XCATALOG_GetPropBool (cat_handle, prog_handle,
            E_XCATALOG_PROP_IS_TO_BE_REMOVED, &is_in_del);
    }

    if((stat == X_OK) && (is_in_del == XFALSE))
    {
        /* check whether the program needs to be deleted - but not in case of a RB program */
        if (stat==X_OK) {
            stat=CATALOG_IsToBeDeletedItem (cat_handle,prog_handle,&is_deleted);
        }
        if (stat == X_OK) {
            stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
                E_XCATALOG_PROP_HISTORY_STATE, (XULONG *)&history_state);
        }

        /* check whether the program is free from record and playback */
        if ((stat==X_OK) && ((is_deleted == XTRUE)|| (history_state == E_XHISTORY_STATE_SAVING))) {
            stat = XPVR_GetProgramInfo (prog_id, &progInfo);
        }
        if ((stat==X_OK) && ((is_deleted == XTRUE)|| (history_state == E_XHISTORY_STATE_SAVING))) {

            /* Search recordings. */
            for ( i = 0 ; (i < XPVR_MAX_PROGRAM_RECORDINGS) ; i++){
                if ((progInfo.rec_xcon[i] != XCONNECTION_INVALID) && (progInfo.rec_xcon[i] != stopped_xcon)) {
                    is_free = XFALSE;
                    break;
                }
            }

            /* Search playbacks from disk and VOD Plays. */
            if (is_free == XTRUE) {
                for ( i = 0 ; i < XPVR_MAX_PROGRAM_PLAYBACKS ; i++){
                    if ((progInfo.play_xcon[i] != XCONNECTION_INVALID) && (progInfo.play_xcon[i] != stopped_xcon)) {
                        is_free = XFALSE;
                        break;
                    }
                }
            }
        }

        /* If program is free then delete it. */
        if ((stat==X_OK) && ((is_deleted == XTRUE) || (history_state == E_XHISTORY_STATE_SAVING)) &&
            (is_free == XTRUE)) {
                stat = XCATALOG_GetPropNumber (cat_handle, prog_handle,
                    E_XCATALOG_PROP_DELETE_STRATEGY, &delete_strategy);

                if (stat == X_OK) {
                    XDEBUG_HIGH_REPORT_1(0u,"DeleteInt prog_handle=%d \n",prog_handle);
                    /* set ignore running strategy, because program may still be counted as recording or playing */
                    stat=CATALOG_CommitDeleteItemInternal (cat_handle,prog_handle,
                        delete_strategy);
                }
        }
    }

    /* Free program and catalog handle. */
    if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrSendMessage (XMSG *pMsg)
/*!<
\Description: Send a message to the PSC task.
\Parameters:
pMsg - the message to be sent.
\Returns: XSTATUS_OK on successful completion
other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PvrSendMessage")

        XSTATUS stat = X_OK;

    pMsg -> XCLASS = PSC_MSG_CLASS;

    if (stat==X_OK) {
        stat=XTV_SendMessage (pMsg);
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrHandlePanelMsg (XMSG *pMsg)
/*!<
\Description: Process panel messages and forward the notifications to other messages
\Parameters:
pMsg - the panel message.
\Returns: XSTATUS_OK on successful completion
other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PvrHandlePanelMsg")

        XSTATUS stat = X_OK;
    E_PSC_EVENT psc_event = E_PSC_EVENT_NULL; /* the event to notify the other modules about */
    PSC_EVENT_DATA event_data; /* the data related to that event */
    XBOOL           is_DTune = XFALSE;
    PANEL_XCON_TYPE con_type = PANEL_XCON_TYPE_UNDEFINED; /* connection type */

    event_data.xcon_data.extra = E_XREC_ERR_REASON_OK;
    if (stat == X_OK) {
        event_data.xcon_data.xcon = PANEL_MSG_XCON (pMsg);
        stat = PvrIsDTune( event_data.xcon_data.xcon, &is_DTune );
    }

    if (stat == X_OK) {
        switch (PANEL_MSG_TYPE (pMsg)) {
            /* process connection general notifications according to connection type */
            case  PANEL_MSG_XCON_CONFIGURED:
                switch (PANEL_MSG_XCON_TYPE (pMsg))
                {
            case PANEL_XCON_TYPE_RECORD:
                psc_event = E_PSC_EVENT_XCON_RECORD_CREATED;
                break;

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            case PANEL_XCON_TYPE_PLAY:
#else
            case PANEL_XCON_TYPE_UPLAY:
#endif
                psc_event = E_PSC_EVENT_XCON_PLAY_CREATED;
                break;

#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
                    case PANEL_XCON_TYPE_TRANSCODE:
                        psc_event = E_PSC_EVENT_XCON_TRANSCODE_CREATED;
                        break;
#endif

#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
                    case PANEL_XCON_TYPE_TRANSFER:
                        psc_event = E_PSC_EVENT_XCON_TRANSFER_CREATED;
                        break;
#endif

                    case PANEL_XCON_TYPE_CSTREAMING:
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
                        if(Cstreaming_IsInUse(event_data.xcon_data.xcon))
                        {
                        psc_event = E_PSC_EVENT_XCON_CSTREAMING_CREATED;
                        }
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                        if(RBStreaming_IsInUse(event_data.xcon_data.xcon))
                        {
                            psc_event = E_PSC_EVENT_XCON_RBSTREAMING_CREATED;
                        }
#endif
                        break;

#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
                    case PANEL_XCON_TYPE_ABRCONTENT:
                        psc_event = E_PSC_EVENT_XCON_ABRCONTPLAY_CREATED;
                        break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
            case  PANEL_XCON_TYPE_HTTPPLAY:
                    psc_event = E_PSC_EVENT_XCON_HTTPPLAY_CREATED;
                    break;
#endif

#ifdef  XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
            case  PANEL_XCON_TYPE_LIVEHTTP:
                    psc_event = E_PSC_EVENT_XCON_LIVEHTTP_CREATED;
                    break;
            case  PANEL_XCON_TYPE_PLAYHTTP:
                if(PlayHttp_IsInUse(event_data.xcon_data.xcon))
                {
                     psc_event = E_PSC_EVENT_XCON_PLAYHTTP_CREATED;
                }
                break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT
            case  PANEL_XCON_TYPE_LIVETOHORIZONTAL:
                psc_event = E_PSC_EVENT_XCON_LIVETOHORIZONTAL_CREATED;
                break;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
            case  PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING:
                psc_event = E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_CREATED;
                break;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
            		case  PANEL_XCON_TYPE_LTOHRB_NOTC:
                    	psc_event = E_PSC_EVENT_XCON_LTOHRB_NOTC_CREATED;
                    	break;
#endif

            case PANEL_XCON_TYPE_VOD_PLAY:
                psc_event = E_PSC_EVENT_XCON_VOD_PLAY_CREATED;
                break;

#ifdef FEATURE_USB_CAM
            case PANEL_XCON_TYPE_USB_CAM_LIVE:
#endif
            case PANEL_XCON_TYPE_LIVE:
                if( XFALSE == is_DTune )
                {
                    psc_event = E_PSC_EVENT_XCON_LIVE_CREATED;
                }
                else
                {
                    psc_event = E_PSC_EVENT_XCON_DTUNE_CREATED;
                }
                break;

            default:
                break;
                }
                break;

            case PANEL_MSG_LIVE_XCONN_FULLY_CONFIGURED:
                psc_event = E_PSC_EVENT_XCON_LIVE_CONFIGURED;
                break;

            case  PANEL_MSG_XCON_ACTIVE:
                switch (PANEL_MSG_XCON_TYPE (pMsg))
                {
            case PANEL_XCON_TYPE_RECORD:
                psc_event = E_PSC_EVENT_XCON_RECORD_START;
                #ifdef XTVSER_FEATURE_PMON_ON
                PMON_PERF_RECORD_START_INFO(event_data.xcon_data.xcon,event_data.play_record_data.prog_id)
                PMON_PERF_RECORD_START_NOTIFY(event_data.xcon_data.xcon)
                #endif
                break;

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            case PANEL_XCON_TYPE_PLAY:
#else
            case PANEL_XCON_TYPE_UPLAY:
#endif
                psc_event = E_PSC_EVENT_XCON_PLAY_START;
                break;

#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
                    case PANEL_XCON_TYPE_TRANSCODE:
                        psc_event = E_PSC_EVENT_XCON_TRANSCODE_START;
                        break;
#endif

#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
                    case PANEL_XCON_TYPE_TRANSFER:
                        psc_event = E_PSC_EVENT_XCON_TRANSFER_START;
                        break;
#endif

                    case PANEL_XCON_TYPE_CSTREAMING:
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
                    if(Cstreaming_IsInUse(event_data.xcon_data.xcon))
                    {
                        psc_event = E_PSC_EVENT_XCON_CSTREAMING_START;
                    }
#endif

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                        if(RBStreaming_IsInUse(event_data.xcon_data.xcon))
                    {
                        psc_event = E_PSC_EVENT_XCON_RBSTREAMING_START;
                    }
#endif
                        break;

#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
                    case PANEL_XCON_TYPE_ABRCONTENT:
                        psc_event = E_PSC_EVENT_XCON_ABRCONTPLAY_START;
                        break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
            case  PANEL_XCON_TYPE_HTTPPLAY:
                psc_event = E_PSC_EVENT_XCON_HTTPPLAY_START;
                break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
            case  PANEL_XCON_TYPE_LIVEHTTP:
                 psc_event = E_PSC_EVENT_XCON_LIVEHTTP_START;
                break;
            case  PANEL_XCON_TYPE_PLAYHTTP:
                if(PlayHttp_IsInUse(event_data.xcon_data.xcon))
                {
                     psc_event = E_PSC_EVENT_XCON_PLAYHTTP_START;
                }
                break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT
            case  PANEL_XCON_TYPE_LIVETOHORIZONTAL:
                 psc_event = E_PSC_EVENT_XCON_LIVETOHORIZONTAL_START;
                break;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
            case  PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING:
                 psc_event = E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_START;
                break;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
                    case  PANEL_XCON_TYPE_LTOHRB_NOTC:
                        psc_event = E_PSC_EVENT_XCON_LTOHRB_NOTC_START;
                        break;
#endif
            case PANEL_XCON_TYPE_VOD_PLAY:
                psc_event = E_PSC_EVENT_XCON_VOD_PLAY_START;
                break;
#ifdef FEATURE_USB_CAM
                case PANEL_XCON_TYPE_USB_CAM_LIVE:
#endif
            case PANEL_XCON_TYPE_LIVE:
                XDEBUG_ASSERT( !is_DTune );
                psc_event = E_PSC_EVENT_XCON_LIVE_START;
                break;

            default:
                break;
                } /* switch */
                break;

            case PANEL_MSG_XCON_UNEXPECTED_ACTIVE:
                switch (PANEL_MSG_XCON_TYPE (pMsg))
                {
#ifdef FEATURE_USB_CAM
                    case PANEL_XCON_TYPE_USB_CAM_LIVE:
#endif
                    case PANEL_XCON_TYPE_LIVE:
                        if( !is_DTune )
                        {
                            psc_event = E_PSC_EVENT_XCON_LIVE_UNEXPECTED_ACTIVE;
                        }
                        break;

                    case PANEL_XCON_TYPE_RECORD:
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                    case PANEL_XCON_TYPE_PLAY:
#else
                    case PANEL_XCON_TYPE_UPLAY:
#endif
                    case PANEL_XCON_TYPE_VOD_PLAY:
                    default:
                        break;
                }
                break;

            case  PANEL_MSG_XCON_STOPPED:
                switch (PANEL_MSG_XCON_TYPE (pMsg))
                {
            case PANEL_XCON_TYPE_RECORD:
                psc_event = E_PSC_EVENT_XCON_RECORD_STOPPED;
                #ifdef XTVSER_FEATURE_PMON_ON
                PMON_PERF_RECORD_END_NOTIFY(event_data.xcon_data.xcon)
                PMON_PERF_RECORD_END_INFO(event_data.xcon_data.xcon,0,0)
                #endif
                break;

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
			case PANEL_XCON_TYPE_PLAY:
#else
            case PANEL_XCON_TYPE_UPLAY:
#endif
                psc_event = E_PSC_EVENT_XCON_PLAY_STOPPED;
                break;

#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
                    case PANEL_XCON_TYPE_TRANSCODE:
                        psc_event = E_PSC_EVENT_XCON_TRANSCODE_STOPPED;
                        break;
#endif

#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
                    case PANEL_XCON_TYPE_TRANSFER:
                        psc_event = E_PSC_EVENT_XCON_TRANSFER_STOPPED;
                        break;
#endif

                    case PANEL_XCON_TYPE_CSTREAMING:
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
                    if(Cstreaming_IsInUse(event_data.xcon_data.xcon))
                    {
                        psc_event = E_PSC_EVENT_XCON_CSTREAMING_STOPPED;
                    }
#endif

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                        if(RBStreaming_IsInUse(event_data.xcon_data.xcon))
                    {
                        psc_event = E_PSC_EVENT_XCON_RBSTREAMING_STOPPED;
                    }
#endif
                        break;

#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
                    case PANEL_XCON_TYPE_ABRCONTENT:
                        psc_event = E_PSC_EVENT_XCON_ABRCONTPLAY_STOPPED;
                        break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
            case  PANEL_XCON_TYPE_HTTPPLAY:
                psc_event = E_PSC_EVENT_XCON_HTTPPLAY_STOPPED;
                break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
            case  PANEL_XCON_TYPE_LIVEHTTP:
                  psc_event = E_PSC_EVENT_XCON_LIVEHTTP_STOPPED;
                  break;
            case  PANEL_XCON_TYPE_PLAYHTTP:
                if(PlayHttp_IsInUse(event_data.xcon_data.xcon))
                {
                     psc_event = E_PSC_EVENT_XCON_PLAYHTTP_STOPPED;
                }
                break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT
            case  PANEL_XCON_TYPE_LIVETOHORIZONTAL:
                psc_event = E_PSC_EVENT_XCON_LIVETOHORIZONTAL_STOPPED;
                break;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
            case  PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING:
                psc_event = E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_STOPPED;
                break;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
                    case  PANEL_XCON_TYPE_LTOHRB_NOTC:
                        psc_event = E_PSC_EVENT_XCON_LTOHRB_NOTC_STOPPED;
                        break;
#endif

            case PANEL_XCON_TYPE_VOD_PLAY:
                psc_event = E_PSC_EVENT_XCON_VOD_PLAY_STOPPED;

                break;
#ifdef FEATURE_USB_CAM
            case PANEL_XCON_TYPE_USB_CAM_LIVE:
#endif
            case PANEL_XCON_TYPE_LIVE:
                XDEBUG_ASSERT( !is_DTune );
                psc_event = E_PSC_EVENT_XCON_LIVE_STOPPED;
                break;
            default:
                break;
                } /* switch */
                break;

            case  PANEL_MSG_XCON_RELEASED:
                switch (PANEL_MSG_XCON_TYPE (pMsg))
                {
            case PANEL_XCON_TYPE_RECORD:
                psc_event = E_PSC_EVENT_XCON_RECORD_DESTROYED;
                break;

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
			case PANEL_XCON_TYPE_PLAY:
#else
            case PANEL_XCON_TYPE_UPLAY:
#endif
                psc_event = E_PSC_EVENT_XCON_PLAY_DESTROYED;
                break;

#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
                    case PANEL_XCON_TYPE_TRANSCODE:
                        psc_event = E_PSC_EVENT_XCON_TRANSCODE_DESTROYED;
                        break;
#endif

#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
                    case PANEL_XCON_TYPE_TRANSFER:
                        psc_event = E_PSC_EVENT_XCON_TRANSFER_DESTROYED;
                        break;
#endif

                    case PANEL_XCON_TYPE_CSTREAMING:
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
                if(Cstreaming_IsInUse(event_data.xcon_data.xcon))
                {
                        psc_event = E_PSC_EVENT_XCON_CSTREAMING_DESTROYED;
                }
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                        if(RBStreaming_IsInUse(event_data.xcon_data.xcon))
                {
                    psc_event = E_PSC_EVENT_XCON_RBSTREAMING_DESTROYED;
                }
#endif
                break;


#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
                    case PANEL_XCON_TYPE_ABRCONTENT:
                        psc_event = E_PSC_EVENT_XCON_ABRCONTPLAY_DESTROYED;
                break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
            case  PANEL_XCON_TYPE_HTTPPLAY:
                    psc_event = E_PSC_EVENT_XCON_HTTPPLAY_DESTROYED;
                    break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
            case  PANEL_XCON_TYPE_LIVEHTTP:
                psc_event = E_PSC_EVENT_XCON_LIVEHTTP_DESTROYED;
                break;
            case PANEL_XCON_TYPE_PLAYHTTP:
                if(PlayHttp_IsInUse(event_data.xcon_data.xcon))
                {
                     psc_event = E_PSC_EVENT_XCON_PLAYHTTP_DESTROYED;
                }
                break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT
            case  PANEL_XCON_TYPE_LIVETOHORIZONTAL:
                psc_event = E_PSC_EVENT_XCON_LIVETOHORIZONTAL_DESTROYED;
                break;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
            case  PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING:
                psc_event = E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_DESTROYED;
                break;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
                    case  PANEL_XCON_TYPE_LTOHRB_NOTC:
                            psc_event = E_PSC_EVENT_XCON_LTOHRB_NOTC_DESTROYED;
                            break;
#endif
            case PANEL_XCON_TYPE_VOD_PLAY:
                psc_event = E_PSC_EVENT_XCON_VOD_PLAY_DESTROYED;
                break;
#ifdef FEATURE_USB_CAM
            case PANEL_XCON_TYPE_USB_CAM_LIVE:
#endif
            case PANEL_XCON_TYPE_LIVE:
                if( XFALSE == is_DTune )
                {
                    psc_event = E_PSC_EVENT_XCON_LIVE_DESTROYED;
                }
                else
                {
                    psc_event = E_PSC_EVENT_XCON_DTUNE_DESTROYED;
                }
                break;
            default:
                break;
                }
                break;

#ifdef XTVSER_FEATURE_KAROKE_ZERO_TOLERANCE
        case  PANEL_MSG_XCON_EVENT:
            event_data.xcon_data.extra = PANEL_MSG_REASON (pMsg);
            stat = PANEL_GetXConType (event_data.xcon_data.xcon, &con_type);
            if(stat == X_OK){
            switch (con_type) {
                case PANEL_XCON_TYPE_RECORD:
                psc_event = E_PSC_EVENT_XCON_RECORD_EVENT;
                break;
                    default:
                break;
            }
        }

    XDEBUG_MILESTONE_2( 0u, "PANEL_MSG_XCON_EVENT xcon:%d, reason:%d\n",
        event_data.xcon_data.xcon, event_data.xcon_data.extra);
    break;
#endif

            case  PANEL_MSG_XCON_ERROR:
                event_data.xcon_data.extra = PANEL_MSG_REASON (pMsg);
                stat = PANEL_GetXConType (event_data.xcon_data.xcon, &con_type);
                if (stat == X_OK)
                {
                    switch (con_type)
                    {
            case PANEL_XCON_TYPE_RECORD:
                psc_event = E_PSC_EVENT_XCON_RECORD_ERROR;
                break;

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            case PANEL_XCON_TYPE_PLAY:
#else
            case PANEL_XCON_TYPE_UPLAY:
#endif
                psc_event = E_PSC_EVENT_XCON_PLAY_ERROR;
                break;

#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
                    case PANEL_XCON_TYPE_TRANSCODE:
                        psc_event = E_PSC_EVENT_XCON_TRANSCODE_ERROR;
                        break;
#endif

#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
                    case PANEL_XCON_TYPE_TRANSFER:
                        psc_event = E_PSC_EVENT_XCON_TRANSFER_ERROR;
                        break;
#endif

                    case PANEL_XCON_TYPE_CSTREAMING:
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
                if(Cstreaming_IsInUse(event_data.xcon_data.xcon))
                {
                        psc_event = E_PSC_EVENT_XCON_CSTREAMING_ERROR;
                }
#endif

#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                if(RBStreaming_IsInUse(event_data.xcon_data.xcon))
                {
                    psc_event = E_PSC_EVENT_XCON_RBSTREAMING_ERROR;
                }
#endif
                        break;

#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
                    case PANEL_XCON_TYPE_ABRCONTENT:
                        psc_event = E_PSC_EVENT_XCON_ABRCONTPLAY_ERROR;
                        break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
            case  PANEL_XCON_TYPE_HTTPPLAY:
                    psc_event = E_PSC_EVENT_XCON_HTTPPLAY_ERROR;
                    break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
            case  PANEL_XCON_TYPE_LIVEHTTP:
            psc_event = E_PSC_EVENT_XCON_LIVEHTTP_ERROR;
            break;
            case PANEL_XCON_TYPE_PLAYHTTP:
                if(PlayHttp_IsInUse(event_data.xcon_data.xcon))
                {
                     psc_event = E_PSC_EVENT_XCON_PLAYHTTP_ERROR;
                }
                break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT
            case  PANEL_XCON_TYPE_LIVETOHORIZONTAL:
                psc_event = E_PSC_EVENT_XCON_LIVETOHORIZONTAL_ERROR;
                break;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
            case  PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING:
                psc_event = E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_ERROR;
                break;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
            case  PANEL_XCON_TYPE_LTOHRB_NOTC:
                    psc_event = E_PSC_EVENT_XCON_LTOHRB_NOTC_ERROR;
                    break;
#endif

            case PANEL_XCON_TYPE_VOD_PLAY:
                psc_event = E_PSC_EVENT_XCON_VOD_PLAY_ERROR;
                break;
#ifdef FEATURE_USB_CAM
            case PANEL_XCON_TYPE_USB_CAM_LIVE:
#endif
            case PANEL_XCON_TYPE_LIVE:
                if( XFALSE == is_DTune )
                {
                    psc_event = E_PSC_EVENT_XCON_LIVE_ERROR;
                }
                else
                {
                    psc_event = E_PSC_EVENT_XCON_DTUNE_ERROR;
                }
                break;
            default:
                break;
                    } /* switch */
                }
                XDEBUG_MILESTONE_2( 0u, "PANEL_MSG_XCON_ERROR xcon:%d, reason:%d\n",
                    event_data.xcon_data.xcon, event_data.xcon_data.extra);
                break;
            case  PANEL_MSG_XCON_WARNING:
                event_data.xcon_data.extra = PANEL_MSG_REASON (pMsg);
                stat = PANEL_GetXConType (event_data.xcon_data.xcon, &con_type);
                if (stat == X_OK) {
                    switch (con_type) {
            case PANEL_XCON_TYPE_RECORD:
                psc_event = E_PSC_EVENT_XCON_RECORD_WARNING;
                break;
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            case PANEL_XCON_TYPE_PLAY:
#else
            case PANEL_XCON_TYPE_UPLAY:
#endif
                psc_event = E_PSC_EVENT_XCON_PLAY_WARNING;
                break;
#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
            case PANEL_XCON_TYPE_TRANSCODE:
                psc_event = E_PSC_EVENT_XCON_TRANSCODE_WARNING;
                break;
#endif
#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
            case PANEL_XCON_TYPE_TRANSFER:
                psc_event = E_PSC_EVENT_XCON_TRANSFER_WARNING;
                break;
#endif

            case PANEL_XCON_TYPE_CSTREAMING:
#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
                if(Cstreaming_IsInUse(event_data.xcon_data.xcon))
                {
                psc_event = E_PSC_EVENT_XCON_CSTREAMING_WARNING;
                }
#endif
#ifdef XTVSER_FEATURE_TRANSCODING_RBSTREAMING_SUPPORT
                if(RBStreaming_IsInUse(event_data.xcon_data.xcon))
                {
                    psc_event = E_PSC_EVENT_XCON_RBSTREAMING_WARNING;
                }
#endif
                break;

#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT

            case PANEL_XCON_TYPE_ABRCONTENT:
                psc_event = E_PSC_EVENT_XCON_ABRCONTPLAY_WARNING;
                break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
            case  PANEL_XCON_TYPE_HTTPPLAY:
                    psc_event = E_PSC_EVENT_XCON_HTTPPLAY_WARNING;
                    break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
             case  PANEL_XCON_TYPE_LIVEHTTP:
                   psc_event = E_PSC_EVENT_XCON_LIVEHTTP_WARNING;
                   break;
            case PANEL_XCON_TYPE_PLAYHTTP:
                if(PlayHttp_IsInUse(event_data.xcon_data.xcon))
                {
                     psc_event = E_PSC_EVENT_XCON_PLAYHTTP_WARNING;
                }
                break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_LIVE_CDCLIENT
            case  PANEL_XCON_TYPE_LIVETOHORIZONTAL:
                psc_event = E_PSC_EVENT_XCON_LIVETOHORIZONTAL_WARNING;
                break;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_CONTENTSTREAMING
            case  PANEL_XCON_TYPE_PLAYTOHORIZONTAL_NOTRANSCODING:
                psc_event = E_PSC_EVENT_XCON_PLAYTOHORIZONTAL_NOTRANSCODING_WARNING;
                break;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
            case  PANEL_XCON_TYPE_LTOHRB_NOTC:
                    psc_event = E_PSC_EVENT_XCON_LTOHRB_NOTC_WARNING;
                    break;
#endif

            case PANEL_XCON_TYPE_VOD_PLAY:
                psc_event = E_PSC_EVENT_XCON_VOD_PLAY_WARNING;
                break;
#ifdef FEATURE_USB_CAM
            case PANEL_XCON_TYPE_USB_CAM_LIVE:
#endif
            case PANEL_XCON_TYPE_LIVE:
                if( XFALSE == is_DTune )
                {
                    psc_event = E_PSC_EVENT_XCON_LIVE_WARNING;
                }
                else
                {
                    psc_event = E_PSC_EVENT_XCON_DTUNE_WARNING;
                }
                break;
            default:
                break;
                    } /* switch */
                }
                XDEBUG_MILESTONE_2( 0u, "PANEL_MSG_XCON_WARNING xcon:%d, reason:%d\n",
                    event_data.xcon_data.xcon, event_data.xcon_data.extra);
                break;

#ifdef XTVSER_FEATURE_CSTREAMING_SUPPORT
            case PANEL_MSG_CSTREAMING_EOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_CSTREAMING_EOF;
                break;

            case PANEL_MSG_CSTREAMING_BOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_CSTREAMING_BOF;
                break;
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_CLIENT
            case PANEL_MSG_HTTPPLAY_EOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_HTTPPLAY_EOF;
                break;

            case PANEL_MSG_HTTPPLAY_BOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_HTTPPLAY_BOF;
                break;

            case PANEL_MSG_HTTPPLAY_SPEED_CHANGED:
                psc_event = E_PSC_EVENT_XCON_HTTPPLAY_SPEED_CHANGED;
                break;
#endif
#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
case PANEL_MSG_PLAYHTTP_EOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_PLAYHTTP_EOF;
                break;

            case PANEL_MSG_PLAYHTTP_BOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_PLAYHTTP_BOF;
                break;
#endif

#ifdef XTVSER_FEATURE_PASSTHROUGH_RBSTREAMING_SUPPORT
            case PANEL_MSG_LTOHRB_NOTC_EOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_LTOHRB_NOTC_EOF;
                break;

            case PANEL_MSG_LTOHRB_NOTC_BOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_LTOHRB_NOTC_BOF;
                break;
#endif

#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
            case PANEL_MSG_ABRCONTPLAY_EOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_ABRCONTPLAY_EOF;
                break;
            case PANEL_MSG_ABRCONTPLAY_BOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_ABRCONTPLAY_BOF;
                break;
            case PANEL_MSG_ABRCONTPLAY_SERVER_BUFFER_DEPTH_EXPIRED:
                psc_event = E_PSC_EVENT_XCON_ABRCONTPLAY_SERVER_BUFFER_DEPTH_EXPIRED;
                break;
            case PANEL_MSG_ABRCONTPLAY_BUFFER_UNDERFLOW:
                psc_event = E_PSC_EVENT_XCON_ABRCONTPLAY_BUFFER_UNDERFLOW;
                break;
            case PANEL_MSG_ABRCONTPLAY_BUFFER_UNDERFLOW_RECOVERED:
                psc_event = E_PSC_EVENT_XCON_ABRCONTPLAY_BUFFER_UNDERFLOW_RECOVERED;
                break;
            case PANEL_MSG_ABRCONTPLAY_POSITION_CHANGED:
                psc_event = E_PSC_EVENT_XCON_ABRCONTPLAY_POSITION_CHANGED;
                event_data.xcon_data.extra = PANEL_MSG_OFFSET (pMsg);
                break;
#endif

            case  PANEL_MSG_LIVE_SPEED_CHANGED:
                psc_event = E_PSC_EVENT_XCON_LIVE_SPEED_CHANGED;
                event_data.xcon_data.extra = PANEL_MSG_SPEED (pMsg);
                break;

            case  PANEL_MSG_LIVE_OFFSET_CHANGED:
                psc_event = E_PSC_EVENT_XCON_LIVE_OFFSET_CHANGED;
                event_data.xcon_data.extra = PANEL_MSG_OFFSET (pMsg);
                break;
            case PANEL_MSG_LIVE_SERVER_BUFFER_DEPTH_EXPIRED:
                psc_event = E_PSC_EVENT_XCON_LIVE_SERVER_BUFFER_DEPTH_EXPIRED;
                break;
            case PANEL_MSG_LIVE_BOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_LIVE_BOF_REACHED;
                break;
            case PANEL_MSG_LIVE_EOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_LIVE_EOF_REACHED;
                break;
            case  PANEL_MSG_PLAY_SPEED_CHANGED:
                psc_event = E_PSC_EVENT_XCON_PLAY_SPEED_CHANGED;
                event_data.xcon_data.extra = PANEL_MSG_SPEED (pMsg);

                break;
            case  PANEL_MSG_PLAY_OFFSET_CHANGED:
                psc_event = E_PSC_EVENT_XCON_PLAY_OFFSET_CHANGED;
                event_data.xcon_data.extra = PANEL_MSG_OFFSET (pMsg);
                break;

            case  PANEL_MSG_PLAY_INTERRUPTION_REACHED_PART_1:
                psc_event = E_PSC_EVENT_XCON_INTERRUPTION_REACHED_1;
                event_data.xcon_data.extra = PANEL_MSG_REASON (pMsg);
                break;
            case  PANEL_MSG_PLAY_INTERRUPTION_REACHED_PART_2:
                psc_event = E_PSC_EVENT_XCON_INTERRUPTION_REACHED_2;
                event_data.xcon_data.extra = PANEL_MSG_DURATION (pMsg);
                break;
            case  PANEL_MSG_PLAY_NEW_EVENT_REACHED_PART_1:
                psc_event = E_PSC_EVENT_XCON_NEW_EVENT_REACHED_1;  /* RB */
                event_data.xcon_data.extra = PANEL_MSG_NEW_EVENT_PAYLOAD (pMsg);
                break;
            case  PANEL_MSG_PLAY_NEW_EVENT_REACHED_PART_2:
                psc_event = E_PSC_EVENT_XCON_NEW_EVENT_REACHED_2;  /* RB */
                event_data.xcon_data.extra = PANEL_MSG_DURATION (pMsg);
                break;

            case  PANEL_MSG_PLAY_CONTENT_INFO_REACHED:
                psc_event = E_PSC_EVENT_XCON_CONTENT_INFO_REACHED;
                event_data.xcon_data.extra = PANEL_MSG_CONTENT_INFO (pMsg);
                break;

            case  PANEL_MSG_PLAY_BOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_PLAY_BEGIN_REACHED;
                break;
            case  PANEL_MSG_PLAY_EOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_PLAY_END_REACHED;
                #ifdef XTVSER_FEATURE_PMON_ON
                PMON_PERF_PLAY_EOF(event_data.xcon_data.xcon)
                #endif
                break;
            case  PANEL_MSG_VOD_PLAY_SPEED_CHANGED:
                psc_event = E_PSC_EVENT_XCON_VOD_PLAY_SPEED_CHANGED;
                event_data.xcon_data.extra = PANEL_MSG_SPEED (pMsg);
                break;

#ifdef XTVSER_FEATURE_ABRCONTPLUGIN_SUPPORT
            case  PANEL_MSG_ABRCONTPLAY_SPEED_CHANGED:
            psc_event = E_PSC_EVENT_XCON_ABRCONTPLAY_SPEED_CHANGED;
            event_data.xcon_data.extra = PANEL_MSG_SPEED (pMsg);
            break;
#endif

            case  PANEL_MSG_VOD_PLAY_OFFSET_CHANGED:
                psc_event = E_PSC_EVENT_XCON_VOD_PLAY_OFFSET_CHANGED;
                event_data.xcon_data.extra = PANEL_MSG_OFFSET (pMsg);
                break;
            case  PANEL_MSG_VOD_PLAY_BOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_VOD_PLAY_BEGIN_REACHED;
                break;
            case  PANEL_MSG_VOD_PLAY_EOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_VOD_PLAY_END_REACHED;
                break;
            case  PANEL_MSG_RECORD_EVENT_UPDATED:
                psc_event = E_PSC_EVENT_XCON_EIT_CHANGED;
                break;
            case  PANEL_MSG_RECORD_EVENT_NEW:
                psc_event = E_PSC_EVENT_XCON_EIT_NEW_EVENT;
                break;
            case  PANEL_MSG_RECORD_EVENT_LINKED_AVAILABLE:
                psc_event = E_PSC_EVENT_XCON_EIT_CHANGED;
                break;
            case  PANEL_MSG_RECORD_EVENT_UNAVAILABLE:
                psc_event = E_PSC_EVENT_XCON_EIT_STATE_CHANGED;
                break;
            case  PANEL_MSG_SIGNAL_CHANGE:
                psc_event = E_PSC_EVENT_SIGNAL_CHANGED;
                event_data.signal_data.signal_status = (PANEL_SIGNAL_STATUS)(PANEL_MSG_SIGNAL (pMsg));
                event_data.signal_data.tuner_num     = PANEL_MSG_TUNER (pMsg);
                break;
            case PANEL_MSG_NETWORK_PLAY_EOB_REACHED:
                psc_event = E_PSC_EVENT_NETWORK_PLAY_EOB_REACHED;
                break;

            case PANEL_MSG_ABR_VOD_BUFFER_UNDERFLOW:
                psc_event = E_PSC_EVENT_ABR_BUFFER_UNDERFLOW;
                break;

            case PANEL_MSG_ABR_VOD_UNDERFLOW_RECOVERED:
                psc_event = E_PSC_EVENT_ABR_BUFFER_UNDERFLOW_RECOVERED;
                break;

#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
            case PANEL_MSG_TRANSCODE_OFFSET_CHANGED:
                psc_event = E_PSC_EVENT_XCON_TRANSCODE_OFFSET_CHANGED;
                event_data.xcon_data.extra = PANEL_MSG_OFFSET (pMsg);
                break;
            case PANEL_MSG_TRANSCODE_EOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_TRANSCODE_END_REACHED;
                break;
#endif

#ifdef XTVSER_FEATURE_TRANSFER_SUPPORT
            case  PANEL_MSG_TRANSFER_EOF_REACHED:
                psc_event = E_PSC_EVENT_XCON_TRANSFER_END_REACHED;
                break;
            case PANEL_MSG_NETWORK_TRANSFER_EOB_REACHED:
                psc_event = E_PSC_EVENT_NETWORK_TRANSFER_EOB_REACHED;
                break;
            case  PANEL_MSG_TRANSFER_OFFSET_CHANGED:
                psc_event = E_PSC_EVENT_XCON_TRANSFER_OFFSET_CHANGED;
                event_data.xcon_data.extra = PANEL_MSG_OFFSET (pMsg);
                break;
#endif

            case PANEL_MSG_PLAY_OFFSET_REACHED:
                psc_event = E_PSC_EVENT_OFFSET_REACHED;
                event_data.xcon_data.extra = PANEL_MSG_OFFSET (pMsg);
                break;
            default:
                XDEBUG_ASSERT_ZERO ("unrecognized panel notification\n");
                stat = X_ERROR;
                break;
        } /* switch */
    }
    if (stat == X_OK) {
        stat = XTV_Notify (psc_event, &event_data);
    }

    return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrGetPlayBackXcon(_out_ XCONNECTION        *pXcon)
/*!<
\Description:
\Parameters:
\Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PvrGetPlayBackXcon")

        XSTATUS             stat = X_OK;
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT 	
    XCONNECTION         xconArray[PLAY_MAX_HANDLES_NUM];
#else
    XCONNECTION         xconArray[PPLAY_MAX_HANDLES_NUM];
#endif
    XBOOL               bIsActive=XFALSE;
    XUSHORT             arraySize=0;
    int                 i=0;

    *pXcon=XCONNECTION_INVALID;

    if (stat==X_OK)
    {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT    
        stat=PANEL_GetXConsByType(PANEL_XCON_TYPE_PLAY,PLAY_MAX_HANDLES_NUM,xconArray,&arraySize);
#else
		stat=PANEL_GetXConsByType(PANEL_XCON_TYPE_UPLAY,PPLAY_MAX_HANDLES_NUM,xconArray,&arraySize);
#endif
    }

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    for (i = 0 ; i < arraySize && i < PLAY_MAX_HANDLES_NUM && bIsActive==XFALSE ; i++)
#else
	for (i = 0 ; i < arraySize && i < PPLAY_MAX_HANDLES_NUM && bIsActive==XFALSE ; i++)
#endif
	{
        stat = RB_IsXconnActive(xconArray[i],&bIsActive);
        if (stat == X_OK && bIsActive == XTRUE)
            break;
    }

    if (stat == X_OK && bIsActive == XTRUE)
        *pXcon = xconArray[i];

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS XPVR_ResolveSameContent(_in_ XPROGRAM_ID    ProgId,
                                        _out_ int           *pNumProg,
                                        _out_ XPROGRAM_ID   *pProgDeleteList)
{
    XDEBUG_DEFINE_FUNC("XPVR_ResolveSameContent")

        XSTATUS         stat = X_OK;
    XSTATUS         pvr_lock_stat = X_ERROR;
    XSTATUS         handle_stat = X_ERROR;
    XSTATUS         cat_lock_stat = X_ERROR; /*catalog lock*/
    XCATHANDLE      cat_handle = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle = XPROGHANDLE_ILLEGAL;
    XLOCATOR_EVENT  event_locator;
    XTIME           pvr_time = XTIME_NULL;
    XPROGHANDLE     prog_handles[XCATALOG_MAX_SAME_REF_ITEMS];
    XPROGHANDLE     tmp_prog_handle = XPROGHANDLE_ILLEGAL;
    XPROGRAM_ID     item_prog_id = XPROGRAM_ID_ILLEGAL;
    int             num_items_found = 0;
    int             i,j = 0;
    XLONG           result_compare=0;

    stat = PSC_GetFatalError();

    *pNumProg = 0;

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* fetch handle to the DB for the program */
    if (stat == X_OK)
        stat = PVR_GetCatalogHandle (&cat_handle);

    /*lock catalog*/
    if (stat == X_OK) {
        cat_lock_stat = XCATALOG_Lock (cat_handle);
        stat = cat_lock_stat;
    }

    /* Init array */
    for ( i = 0 ; i < XCATALOG_MAX_SAME_REF_ITEMS ; i++ ){
        prog_handles[i] = XPROGHANDLE_ILLEGAL;
    }

    if (stat == X_OK) {
        handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, ProgId);
        stat = handle_stat;
    }

    if (stat == X_OK) {
        stat = CATALOG_GetEventRef (cat_handle, prog_handle, &event_locator);
    }

    if (stat == X_OK) {
        stat = XCATALOG_GetPropNumber (cat_handle, prog_handle, E_XCATALOG_PROP_START_TIME_EXTENDED,(XULONG *) & (pvr_time.time));
    }

    /* Find all prog_handles which have the same locator. */
    if (stat == X_OK){
        stat = XCATALOG_FindByRefAll(cat_handle, &event_locator, &pvr_time, &num_items_found, prog_handles);
    }

    /* Filter out non relevant programs. */
    for ( i = 0 ; i < num_items_found && prog_handles[i]!=XPROGHANDLE_ILLEGAL ; i++ ){
        if (PvrFilterRecordingConflict (cat_handle, ProgId, prog_handles[i])==XFALSE){
            for (j = i ; j < num_items_found ; j++){
                if (j==num_items_found-1)
                    prog_handles[j] = XPROGHANDLE_ILLEGAL;
                else
                    prog_handles[j] = prog_handles[j+1];
            }
            num_items_found--;
            i--;
        }
    }

    /* Sort Array - The highest program is last. */
    if (stat == X_OK && num_items_found > 1){
        for ( i = 0 ; i < num_items_found ; i++ ){
            for ( j = 0 ; j < num_items_found-i-1 ; j++ ){
                result_compare = PvrSortRecordingConflict(cat_handle,prog_handles[j],prog_handles[j+1]);
                XDEBUG_LOW_REPORT_3(0u,"compare prog_handle1:%d and prog_handle2:%d return %d",prog_handles[j], prog_handles[j+1], result_compare);
                if (result_compare > 0){
                    tmp_prog_handle = prog_handles[j];
                    prog_handles[j] = prog_handles[j+1];
                    prog_handles[j+1] = tmp_prog_handle;
                }
            }
        }
    }

    /* Fill up the program IDs and free programs handles. */
    if (stat == X_OK){
        *pNumProg = num_items_found-1;  /* The highest priority program should not be deleted */
        for (i = 0 ; stat == X_OK && i < num_items_found ; i++){
            stat = XCATALOG_GetProgramId(cat_handle, prog_handles[i], &item_prog_id);
            if (i < num_items_found-1){
                if (stat == X_OK)
                    pProgDeleteList[i] = item_prog_id;
                if (stat == X_OK && item_prog_id!=ProgId) {
                    XCATALOG_FreeProgramHandle (cat_handle, prog_handles[i]);
                }
            }
            else if (i == num_items_found-1 && item_prog_id!=ProgId){
                XCATALOG_FreeProgramHandle (cat_handle, prog_handles[i]);
            }
        }
    }

    /* Free the program and catalog handles. */
    if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
    }

    /* Unlock catalog. */
    if (cat_lock_stat == X_OK)
        cat_lock_stat = XCATALOG_Unlock (cat_handle);
    if ((cat_lock_stat != X_OK) && (stat == X_OK))
        stat = cat_lock_stat;

    /* Unlock the PVR module data. */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    return stat;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XLONG PvrSortRecordingConflict( XCATHANDLE cat_handle,
                                       XPROGHANDLE progHandle1,
                                       XPROGHANDLE progHandle2)
                                       /*!<
                                       \Description:        sort by recording conflict
                                       \Parameters:
                                       \- cat_handle :
                                       \- progHandle1 :
                                       \- progHandle2 :
                                       \Returns:
                                       \*---------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PvrSortRecordingConflict")
/* This function is obsolete for dual */
        XPROGRAM_ID progId1 = XPROGRAM_ID_ILLEGAL;      /*programs id's*/
    XPROGRAM_ID progId2 = XPROGRAM_ID_ILLEGAL;      /*programs id's*/
    XBOOL   isRecording1=XFALSE, isRecording2=XFALSE;
    XBOOL   isPlaying1=XFALSE, isPlaying2=XFALSE;
    XBOOL   isBG1=XFALSE, isBG2=XFALSE;
    XBOOL   isHidden1=XFALSE, isHidden2=XFALSE;
    XBOOL   isCopy1=XFALSE, isCopy2=XFALSE;
    XBOOL   isRb1=XFALSE, isRb2=XFALSE;
    XBOOL   isSfrb1=XFALSE, isSfrb2=XFALSE;
    XBOOL   is_deleted1=XFALSE, is_deleted2=XFALSE;
    XBOOL   is_to_del1=XFALSE, is_to_del2=XFALSE;
    XBOOL   is_temp1=XFALSE, is_temp2=XFALSE;
    XSTATUS stat1=X_OK, stat2=X_OK, stat=X_OK ;
    XDURATION rduration1 = XDURATION_NULL;  /*program real duration*/
    XDURATION rduration2 = XDURATION_NULL;  /*program real duration*/
    XDURATION endDuration1 = XDURATION_NULL;
    XDURATION endDuration2 = XDURATION_NULL;
    XDURATION lastSavePoint1 = XDURATION_NULL;
    XDURATION lastSavePoint2 = XDURATION_NULL;
    XBOOL   end_auto_guard_time = XFALSE;

    /* Prevent compiler warnings for unused variables ("nondebug" build) */
    stat1++;    stat1--;
    stat2++;    stat2--;

    XDEBUG_LOW_REPORT_2(0u,"Compare prog handle1:%d and prog handle2:%d", progHandle1, progHandle2);

    stat1 = XCATALOG_GetPropNumber (cat_handle,
        progHandle1, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId1);

    stat2 = XCATALOG_GetPropNumber (cat_handle,
        progHandle2, E_XCATALOG_PROP_PROGRAM_ID, (XULONG *) & progId2);

    XDEBUG_LOW_REPORT_2(0u,"Compare prog id1:%d and prog id2:%d", progId1, progId2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (progId1 == progId2){ /*same program*/
        XDEBUG_ASSERT_ZERO("Same programs \n");
        return 0;
    }

    stat1 = XCATALOG_GetPropBool (cat_handle, progHandle1, E_XCATALOG_PROP_STRATEGY_BACKGROUND, &isBG1);
    stat2 = XCATALOG_GetPropBool (cat_handle, progHandle2, E_XCATALOG_PROP_STRATEGY_BACKGROUND, &isBG2);

    XDEBUG_LOW_REPORT_2(0u,"BG1:%d and BG2:%d", isBG1, isBG2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    stat1 = CATALOG_IsDeletedItem (cat_handle, progHandle1, &is_deleted1);
    stat2 = CATALOG_IsDeletedItem (cat_handle, progHandle2, &is_deleted2);

    XDEBUG_LOW_REPORT_2(0u,"deleted1:%d and deleted2:%d", is_deleted1, is_deleted2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (is_deleted1==XTRUE && is_deleted2==XFALSE)
        return -1;
    else if (is_deleted1==XFALSE && is_deleted2==XTRUE)
        return 1;

    stat1 = CATALOG_IsToBeDeletedItem (cat_handle, progHandle1, &is_to_del1);
    stat2 = CATALOG_IsToBeDeletedItem (cat_handle, progHandle2, &is_to_del2);

    XDEBUG_LOW_REPORT_2(0u,"is_to_del1:%d and is_to_del2:%d", is_to_del1, is_to_del2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (is_to_del1==XTRUE && is_to_del2==XFALSE)
        return -1;
    else if (is_to_del1==XFALSE && is_to_del2==XTRUE)
        return 1;

    stat1 = CATALOG_IsTempItem (cat_handle, progHandle1, &is_temp1);
    stat2 = CATALOG_IsTempItem (cat_handle, progHandle2, &is_temp2);

    XDEBUG_LOW_REPORT_2(0u,"is_temp1:%d and is_temp2:%d", is_temp1, is_temp2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (is_temp1==XTRUE && is_temp2==XFALSE)
        return -1;
    else if (is_temp1==XFALSE && is_temp2==XTRUE)
        return 1;

    isRecording1 = EVENT_InRecordingState(cat_handle,   progHandle1);
    isRecording2 = EVENT_InRecordingState(cat_handle,   progHandle2);

    XDEBUG_LOW_REPORT_2(0u,"isRecording1:%d and isRecording2:%d", isRecording1, isRecording2);

    isPlaying1 = EVENT_InPlayingState(cat_handle,   progHandle1);
    isPlaying2 = EVENT_InPlayingState(cat_handle,   progHandle2);

    XDEBUG_LOW_REPORT_2(0u,"isPlaying1:%d and isPlaying2:%d", isPlaying1, isPlaying2);

    stat1 = XCATALOG_GetPropBool (cat_handle,   progHandle1, E_XCATALOG_PROP_COPY, &isCopy1);
    stat2 = XCATALOG_GetPropBool (cat_handle,   progHandle2, E_XCATALOG_PROP_COPY, &isCopy2);

    XDEBUG_LOW_REPORT_2(0u,"isCopy1:%d and isCopy2:%d", isCopy1, isCopy2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (((isBG1 && isRecording1) || (isBG1 && isPlaying1) || isCopy1) && ( isRecording2==XFALSE && (isBG2 && isPlaying2)==XFALSE && isCopy2==XFALSE))
        return 1;
    if (((isBG2 && isRecording2) || (isBG2 && isPlaying2) || isCopy2) && ( isRecording1==XFALSE && (isBG1 && isPlaying1)==XFALSE && isCopy1==XFALSE))
        return -1;

    stat1 = CATALOG_IsReviewBufferItem (cat_handle, progHandle1, &isRb1);
    stat2 = CATALOG_IsReviewBufferItem (cat_handle, progHandle2, &isRb2);

    XDEBUG_LOW_REPORT_2(0u,"isRb1:%d and isRb2:%d", isRb1, isRb2);

    XDEBUG_ASSERT ((!stat1) && (!stat2));

    if (stat == X_OK)
        /* This code is obsolete for dual, no need to change to new APIs for guard time (CR38)*/
        stat=XSETUP_GetEndAutoRecordGuardTime (&end_auto_guard_time);

    if (stat == X_OK && end_auto_guard_time==XTRUE){
        stat1 = XCATALOG_GetPropNumber (cat_handle, progHandle1, E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG *) & endDuration1);
        stat2 = XCATALOG_GetPropNumber (cat_handle, progHandle2, E_XCATALOG_PROP_EIT_END_OFFSET, (XULONG *) & endDuration2);
        XDEBUG_ASSERT ((!stat1) && (!stat2));
    }
    else if (stat == X_OK && end_auto_guard_time==XFALSE){
        stat1 = XCATALOG_GetPropNumber (cat_handle, progHandle1, E_XCATALOG_PROP_RECORD_END_REX_OFFSET, (XULONG *) & endDuration1);
        stat2 = XCATALOG_GetPropNumber (cat_handle, progHandle2, E_XCATALOG_PROP_RECORD_END_REX_OFFSET, (XULONG *) & endDuration2);
        XDEBUG_ASSERT ((!stat1) && (!stat2));
    }

    if (isRb1){
        stat1 = CATALOG_IsSaveRequestFromRB(cat_handle, progHandle1, &isSfrb1);
        if (isSfrb1){
            stat1 = XCATALOG_GetPropNumber (cat_handle, progHandle1,  E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG *)& lastSavePoint1);
            if (lastSavePoint1!=XDURATION_NULL && lastSavePoint1 > endDuration1)
                endDuration1 = lastSavePoint1;
        }
    }
    if (isRb2){
        stat2 = CATALOG_IsSaveRequestFromRB(cat_handle, progHandle2, &isSfrb2);
        if (isSfrb2){
            stat2 = XCATALOG_GetPropNumber (cat_handle, progHandle2,  E_XCATALOG_PROP_RB_EVENT_LAST_SAVE_POINT, (XULONG *)& lastSavePoint2);
            if (lastSavePoint2!=XDURATION_NULL && lastSavePoint2 > endDuration2)
                endDuration2 = lastSavePoint2;
        }
    }

    XDEBUG_LOW_REPORT_2(0u,"endDuration1:%d and endDuration2:%d", endDuration1, endDuration2);

    if (endDuration1 > endDuration2)
        return 1;
    if (endDuration1 < endDuration2)
        return -1;

    stat1 = XCATALOG_GetRealDuration( cat_handle, progHandle1, &rduration1 );
    stat2 = XCATALOG_GetRealDuration( cat_handle, progHandle2, &rduration2 );

    /* TODO: need to check real duration (file duration) in case of recording or RB event */
    XDEBUG_ASSERT ((!stat1) && (!stat2));

    XDEBUG_LOW_REPORT_2(0u,"rduration1:%d and rduration2:%d", rduration1, rduration2);

    if (rduration1 > rduration2)
        return 1;
    if (rduration1 < rduration2)
        return -1;

    stat1 = CATALOG_IsHiddenItem (cat_handle, progHandle1, &isHidden1);
    stat2 = CATALOG_IsHiddenItem (cat_handle, progHandle2, &isHidden2);

    XDEBUG_LOW_REPORT_2(0u,"isHidden1:%d and isHidden2:%d", isHidden1, isHidden2);

    if ((isRb1==XFALSE && isHidden1==XFALSE) && (isRb2==XTRUE || isHidden2==XTRUE))
        return 1;
    else if ((isRb2==XFALSE && isHidden2==XFALSE) && (isRb1==XTRUE || isHidden1==XTRUE))
        return -1;

    /* If we got here this means it's the same event with different entries,
    so we sort by program id, unless we get a different requirement. */
    if (progId1 < progId2) {
        return -1;
    }
    else if (progId1 > progId2) {
        return 1;
    }

    XDEBUG_ASSERT_ZERO("Two events with same priority \n");
    return 0;
}

/*---------------------------------------------------------------------------*/
PRVFUNC XBOOL PvrFilterRecordingConflict (XCATHANDLE cat_handle,    XPROGRAM_ID rel_prog_id, XPROGHANDLE prog_handle)
/*!<
\Description: filter function filters
\Parameters:
\- cat_handle :
\- prog_handle :
\Returns:
\*---------------------------------------------------------------------------*/
{

    XDEBUG_DEFINE_FUNC("PvrFilterRecordingConflict")

        XSTATUS         stat = X_OK;
    XBOOL           retVal = XTRUE;
    XBOOL           isBG = XFALSE;
    XBOOL           isTemp = XFALSE;
    XPROGRAM_ID     prog_id = XPROGRAM_ID_ILLEGAL;    /*program id*/

    XBOOL strategy_record;

    stat = XCATALOG_GetPropBool(cat_handle,
        prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, &strategy_record);

    if (stat == X_OK){
        if (strategy_record == XFALSE) {
            retVal = XFALSE;
        }
    }

    if (stat == X_OK){
        stat = XCATALOG_GetProgramId (cat_handle, prog_handle, &prog_id);

        if (stat == X_OK && rel_prog_id!=prog_id){
            stat = XCATALOG_GetPropBool (cat_handle,prog_handle, E_XCATALOG_PROP_STRATEGY_BACKGROUND, &isBG);

            if (stat == X_OK) {
                if (isBG==XFALSE) {
                    retVal = XFALSE;
                } else { /* filtering out temp bg which are not with the same prog_id */
                    stat = CATALOG_IsTempItem (cat_handle, prog_handle, &isTemp);
                    if ((stat == X_OK) && (isTemp == XTRUE)) {
                        retVal = XFALSE;
                    }
                }
            }
        }
    }

    return retVal;
}

/*----------------------------------------------------------------------------*/
#ifndef PVR_LOCK_DEBUG
PRVFUNC XSTATUS PvrLock(void)
#else
PRVFUNC XSTATUS DEBUG_PvrLock(char * File,XLONG Line)
#endif
/*!<
\Description:
\Parameters:
\- void :
\Returns: XSTATUS_OK on successful completion
other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PvrLock")

        XSTATUS stat = X_OK;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

    // obtain a catalog handle
    if (stat == X_OK) {
        stat = PVR_GetCatalogHandle(&cat_handle);
    }

#ifdef PVR_LOCK_DEBUG
    pvr_lock_counter++;
    XDEBUG_HIGH_REPORT_4(0u," ***PVR_LOCKED at %s,%d, counter %d, handle %x*** \n",
        File, Line, pvr_lock_counter, X_NDS_OS_Get_Task_Handle());
#endif

    /* Do the actual lock. */
    if (stat == X_OK) {
        stat = XCATALOG_Lock (cat_handle);
    } else {
        /* Need to support locking when the catalog is not available. */
        stat = X_OK;
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
#ifndef PVR_LOCK_DEBUG
PRVFUNC XSTATUS PvrUnlock(void)
#else
PRVFUNC XSTATUS DEBUG_PvrUnlock(char * File,XLONG Line)
#endif
/*!<
\Description:
\Parameters:
\- void :
\Returns: XSTATUS_OK on successful completion
other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/

{
    XDEBUG_DEFINE_FUNC("PvrUnlock")

        XSTATUS stat = X_OK;
    XCATHANDLE cat_handle = XCATHANDLE_ILLEGAL;

    // obtain a catalog handle
    if (stat == X_OK) {
        stat = PVR_GetCatalogHandle(&cat_handle);
    }

#ifdef PVR_LOCK_DEBUG
    pvr_lock_counter--;
    XDEBUG_HIGH_REPORT_4(0u," ***PVR_UNLOCKED at %s,%d, counter %d, handle %x*** \n",
        File, Line, pvr_lock_counter, X_NDS_OS_Get_Task_Handle());
#endif

    // do the actual unlock
    if (stat == X_OK) {
        stat = XCATALOG_Unlock (cat_handle);
    } else {
        /* need to support behaviour also when catalog not available */
        stat = X_OK;
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_AddDestinationClient(_in_ XLOCATOR * pDest,
                                          _in_ XCLIENT_ID xclient_id)
{
    XDEBUG_DEFINE_FUNC("XPVR_AddDestinationClient")

        XSTATUS         stat = X_OK;
    XSTATUS         pvr_lock_stat = X_ERROR;
    int             i = 0;
    int             free_client_index = (-1);
    int             free_locator_index = (-1);
    int             found_client_index = (-1);
    int             found_locator_index = (-1);
    XBOOL           is_same_locator = XFALSE;
    XUCHAR          locator_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];
    XLOCATOR        tmpNullDestLocator;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR (pDest, dest_str);

    XDEBUG_EAPIENTER_2(0u, "dest:%s, xclient_id:%u", dest_str, xclient_id);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* check if data initialized */
    if ((stat==X_OK) && (IsPvrDestClientInfoInit == XFALSE)) {
        stat = PVR_ERR_NOT_INITIALIZED;
    }

    /* search for destination in array, or for an empty place */
    if (stat == X_OK) {
        XDEBUG_EXTBEFORE_0(0u, "XMW_LOCATOR_MakeNull");

        stat = XMW_LOCATOR_MakeNull(&tmpNullDestLocator);

        TYPE2STR_EAPI_XLOCATOR(&tmpNullDestLocator , src_str);
        XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeNull. status:%d, xlocator:%s", stat, src_str);
    }

    if (stat == X_OK) {
        for (i = 0 ; i < XPVR_MAX_DESTINATIONS ; i++){
            TYPE2STR_EAPI_XLOCATOR(pDest, src_str);
            TYPE2STR_EAPI_XLOCATOR(&(pvrDestClientInfo[i].dest), dest_str);
            XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

            stat = XMW_LOCATOR_IsSame (pDest, &(pvrDestClientInfo[i].dest), &is_same_locator);

            XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same_locator));

            if ((stat == X_OK) && (is_same_locator == XTRUE)) {
                found_locator_index = i;
                break;
            } else if (stat == X_OK) {
                TYPE2STR_EAPI_XLOCATOR(&(pvrDestClientInfo[i].dest), src_str);
                TYPE2STR_EAPI_XLOCATOR(&(tmpNullDestLocator), dest_str);
                XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

                stat = XMW_LOCATOR_IsSame (&(pvrDestClientInfo[i].dest), &(tmpNullDestLocator), &is_same_locator);

                XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same_locator));

                if ((stat == X_OK) && (is_same_locator == XTRUE) && (free_locator_index == (-1))) {
                    free_locator_index = i;
                }
            }
        }
    }

    /* If not found locator and found an empty place - set it to the locator. */
    if ((stat == X_OK) && (found_locator_index == (-1))) {
        found_locator_index = free_locator_index;
        XDEBUG_ASSERT (found_locator_index != (-1));
        if (found_locator_index != (-1)) {

            TYPE2STR_EAPI_XLOCATOR(pDest, src_str);
            XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

            stat = XMW_LOCATOR_Copy (&(pvrDestClientInfo[found_locator_index].dest), pDest);

            TYPE2STR_EAPI_XLOCATOR(&(pvrDestClientInfo[found_locator_index].dest), dest_str);
            XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_Copy. status:%d, dest:%s", stat, dest_str);
        }
    }

    /* Look for an empty place or for the same client already registered for the destination. */
    if ((stat == X_OK) && (found_locator_index != (-1))){
        for (i = 0 ; (i < XPVR_MAX_DESTINATION_XCLIENTS) ; i++){
            if (pvrDestClientInfo[found_locator_index].xclient_id[i] == XCLIENT_ILLEGAL_ID){
                if (free_client_index == (-1)) {
                    free_client_index = i;
                }
            } else if (pvrDestClientInfo[found_locator_index].xclient_id[i] == xclient_id) {
                found_client_index = i;
                break;
            }
        }
    }

    /* If client not already registered for the destination. */
    if ((stat == X_OK) && (found_locator_index != (-1)) && (found_client_index == (-1))) {
        XDEBUG_ASSERT (free_client_index != (-1));
        if ((stat == X_OK) && (free_client_index != (-1))) {
            pvrDestClientInfo[found_locator_index].xclient_id[free_client_index] = xclient_id;
        }
        TYPE2STR_Xlocator (pDest, locator_str);
        XDEBUG_HIGH_REPORT_2(0u,"Dest=%s, xclient_id=%d \n", locator_str, xclient_id);
    }

    /* Unlock the PVR module data. */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_RemoveDestinationClient(_in_ XLOCATOR * pDest,
                                             _in_ XCLIENT_ID xclient_id)
{
    XDEBUG_DEFINE_FUNC("XPVR_RemoveDestinationClient")

        XSTATUS         stat = X_OK;
    XSTATUS         pvr_lock_stat = X_ERROR;
    int             i = 0;
    int             j = 0;
    XBOOL           is_same_locator = XFALSE;
    XUCHAR          locator_str[PSCTYPE_MAX_LOCATOR_STRING_LEN];

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR (pDest, dest_str);

    XDEBUG_EAPIENTER_2(0u, "dest:%s, xclient_id:%u", dest_str, xclient_id);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* check if data initialized */
    if ((stat==X_OK) && (IsPvrDestClientInfoInit == XFALSE)) {
        stat = PVR_ERR_NOT_INITIALIZED;
    }

    for (i = 0 ; i < XPVR_MAX_DESTINATIONS ; i++){
        TYPE2STR_EAPI_XLOCATOR(pDest, src_str);
        TYPE2STR_EAPI_XLOCATOR(&(pvrDestClientInfo[i].dest), dest_str);
        XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

        stat = XMW_LOCATOR_IsSame (pDest, &(pvrDestClientInfo[i].dest), &is_same_locator);

        XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same_locator));

        if (stat == X_OK && is_same_locator == XTRUE){
            for (j = 0 ; (j < XPVR_MAX_DESTINATION_XCLIENTS) ; j++){
                if (pvrDestClientInfo[i].xclient_id[j] == xclient_id){
                    TYPE2STR_Xlocator (pDest, locator_str);
                    XDEBUG_HIGH_REPORT_2(0u,"Dest=%s, xclient_id=%d \n", locator_str, xclient_id);

                    while (j < (XPVR_MAX_DESTINATION_XCLIENTS-1)){
                        pvrDestClientInfo[i].xclient_id[j] = pvrDestClientInfo[i].xclient_id[j+1];
                        j++;
                    }
                    pvrDestClientInfo[i].xclient_id[j] = XCLIENT_ILLEGAL_ID;
                }   /* if (xclient_id[j] == xclient_id) */
            }   /* for (j < XPVR_MAX_DESTINATION_XCLIENTS) */
        }   /* if (is_same_locator == XTRUE) */
    }   /* for (i < XPVR_MAX_DESTINATIONS) */

    /* Unlock the PVR module data. */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetDestinationClients(_in_ XLOCATOR * pDest,
                                           _out_ int * pNum_xclients,
                                           _out_ XCLIENT_ID * pXclient_id)
{
    XDEBUG_DEFINE_FUNC("XPVR_GetDestinationClients")

        XSTATUS         stat = X_OK;
    XSTATUS         pvr_lock_stat = X_ERROR;
    int             i = 0;
    int             j = 0;
    XBOOL           is_same_locator = XFALSE;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    int k=0;
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    TYPE2STR_EAPI_XLOCATOR (pDest, dest_str);

    XDEBUG_EAPIENTER_1(0u, "dest:%s", dest_str);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    *pNum_xclients = 0;

    /* Verify that client data is initialized. */
    if ((stat==X_OK) && (IsPvrDestClientInfoInit == XFALSE)) {
        stat = PVR_ERR_NOT_INITIALIZED;
    }

    for (i = 0 ; (stat == X_OK) && (i < XPVR_MAX_DESTINATIONS) ; i++) {
        TYPE2STR_EAPI_XLOCATOR(pDest, src_str);
        TYPE2STR_EAPI_XLOCATOR(&(pvrDestClientInfo[i].dest), dest_str);
        XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);

        stat = XMW_LOCATOR_IsSame (pDest, &(pvrDestClientInfo[i].dest), &is_same_locator);

        XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same_locator));

        if (stat == X_OK && is_same_locator == XTRUE){
            for (j = 0 ; (stat == X_OK) && (j < XPVR_MAX_DESTINATION_XCLIENTS) ; j++) {
                if (pvrDestClientInfo[i].xclient_id[j] != XCLIENT_ILLEGAL_ID){
                    if (*pNum_xclients < XPVR_MAX_DESTINATION_XCLIENTS) {
                        pXclient_id[(*pNum_xclients)] = pvrDestClientInfo[i].xclient_id[j];
                        (*pNum_xclients)++;
                    } else {
                        stat = XSTATUS_LIST_FULL;
                    }
                }   /* if (xclient_id[j] != XCLIENT_ILLEGAL_ID) */
            }   /* for (j < XPVR_MAX_DESTINATION_XCLIENTS) */
        }   /* if (is_same_locator == XTRUE) */
    }   /* for (i < XPVR_MAX_DESTINATIONS) */

    /* Unlock the PVR module data. */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    for (k=0; k<(*pNum_xclients); k++) {
        XDEBUG_EAPIEXIT_2(0u, "client_id[%d]:%u", k, pXclient_id[k]);
    }
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */


    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetClientDestinations(_in_ XCLIENT_ID xclient_id,
                                           _out_ int * pNum_dest,
                                           _out_ XLOCATOR * pDest)

{
    XDEBUG_DEFINE_FUNC("XPVR_GetClientDestinations")

        XSTATUS         stat = X_OK;
    XSTATUS         pvr_lock_stat = X_ERROR;
    int             i = 0;
    int             j = 0;
    XBOOL           is_same_locator = XFALSE;
    XLOCATOR        tmpNullDestLocator;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR dest_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing destination */
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
    int k=0;
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */
    /* Commented for MSCQ:796320 */
#if 0
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XDEBUG_EAPIENTER_1(0u, "client_id:%u", xclient_id);
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */
#endif
    stat = PSC_GetFatalError();

    *pNum_dest = 0;

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* check if data initialized */
    if ((stat==X_OK) && (IsPvrDestClientInfoInit == XFALSE)) {
        stat = PVR_ERR_NOT_INITIALIZED;

    }

    if (stat == X_OK) {
/* Commented for MSCQ:796320 */
#if 0
        XDEBUG_EXTBEFORE_0(0u, "XMW_LOCATOR_MakeNull");
#endif
        stat = XMW_LOCATOR_MakeNull(&tmpNullDestLocator);
#if 0
        TYPE2STR_EAPI_XLOCATOR(&tmpNullDestLocator , src_str);
        XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeNull. status:%d, xlocator:%s", stat, src_str);
#endif
    }

    for (i = 0 ; i < XPVR_MAX_DESTINATIONS ; i++){
        /* Commented for MSCQ:796320 */
#if 0
        TYPE2STR_EAPI_XLOCATOR(&(pvrDestClientInfo[i].dest), src_str);
        TYPE2STR_EAPI_XLOCATOR(&(tmpNullDestLocator), dest_str);
        XDEBUG_EXTBEFORE_2(0u, "XMW_LOCATOR_IsSame. first:%s, second:%s", src_str, dest_str);
#endif

        stat = XMW_LOCATOR_IsSame (&(pvrDestClientInfo[i].dest), &(tmpNullDestLocator), &is_same_locator);

        /* Commented for MSCQ:796320 */
#if 0
        XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_IsSame. status:%d, is_same:%s", stat, XBOOL_TO_STRING(is_same_locator));
#endif

        if (stat == X_OK && is_same_locator != XTRUE){  /* not null locator */
            for (j = 0 ; (stat == X_OK) && (j < XPVR_MAX_DESTINATION_XCLIENTS) ; j++) {
                if (pvrDestClientInfo[i].xclient_id[j] == xclient_id){
                    if (*pNum_dest < XPVR_MAX_XCLIENT_DESTINATIONS) {

                        TYPE2STR_EAPI_XLOCATOR(&(pvrDestClientInfo[i].dest), src_str);
                        XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_Copy. src:%s", src_str);

                        stat = XMW_LOCATOR_Copy (&(pDest[(*pNum_dest)]), &(pvrDestClientInfo[i].dest));

                        TYPE2STR_EAPI_XLOCATOR(&(pDest[(*pNum_dest)]), dest_str);
                        XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_Copy. status:%d, dest:%s", stat, dest_str);

                        (*pNum_dest)++;
                    }
                    else {
                        stat = XSTATUS_LIST_FULL;
                    }
                    break;
                }   /* if (xclient_id[j] == xclient_id) */
            }   /* for (j < XPVR_MAX_DESTINATION_XCLIENTS) */
        }   /* if (is_same_locator != XTRUE) */
    }   /* for (i < XPVR_MAX_DESTINATIONS) */

    /* Unlock the PVR module data. */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    for (k=0; k<(*pNum_dest); k++) {
        TYPE2STR_EAPI_XLOCATOR (&(pDest[k]), dest_str);
        XDEBUG_EAPIEXIT_2(0u, "dest[%d]:%s", k, dest_str);
    }
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);

    return stat;
}


/*===========================================================================*/
PUBFUNC XSTATUS PVR_UpdateAllCurrentlyRecordingsReason ( _in_ XRECORD_REASON rec_reason)
{
    XDEBUG_DEFINE_FUNC("PVR_UpdateAllCurrentlyRecordingsReason")

        XSTATUS stat = X_OK;

    if (stat == X_OK) {
        stat = Record_UpdateAllCurrentlyRecordingsReason(rec_reason);
    }

    return stat;
}


/*----------------------------------------------------------------------------*/
PRVFUNC void PvrCheckEnabled(_in_ LIVE_HANDLE  live_handle, _in_ XCONNECTION VODPlay_xcon,
                             _in_ XPROGRAM_ID prog_id, _in_ XPVR_ENABLED_INFO *pEnabledInfo)
                             /*!<
                             \Description: Send E_XPVR_NOTIFY_ENABLE notification if PSC is in the 'disabled' state and
                             there are no active PVR uses.
                             \Parameters:
                             void
                             \Returns: void
                             \*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PvrCheckEnabled")

        XSTATUS         stat = X_OK;
    XULONG          numRecord = 0;
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT	
    XULONG          numPlay = 0;
#endif
    XULONG          numLive = 0;
    XULONG          numVODPlay = 0;
    XULONG          numRbHandles = 0;
#ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    XULONG          numpplay = 0;
#endif
    RECORD_HANDLE   recHandles[RECORD_MAX_HANDLES_NUM];
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    PLAY_HANDLE     playHandles[PLAY_MAX_HANDLES_NUM];
#else
    PPLAY_HANDLE    pplayHandles[PPLAY_MAX_HANDLES_NUM];
#endif
    VOD_PLAY_HANDLE VODPlayHandles[VOD_PLAY_MAX_HANDLES_NUM];
    LIVE_HANDLE     liveHandles[LIVE_MAX_NUM_OF_HANDLES_PER_DEST];
    RB_HANDLE       rbHandles[RB_MAX_HANDLE];
#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR
    XLOCATOR        decoder;
    int             j,num;
#endif
    XPROGRAM_ID     tmp_prog_id = XPROGRAM_ID_ILLEGAL;
    XCONNECTION     tmp_xcon;
    XBOOL           doNotify = XTRUE;
    int             i;
#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    if (PVR_Enabled == XFALSE)  {
        /* Do not check active RBs, which will be found as play or record. */

        /* Check if there are any more recordings. */
        if (doNotify == XTRUE)  {
            stat = Record_GetHandles(RECORD_MAX_HANDLES_NUM, recHandles, &numRecord);
            if (stat == X_OK) {
                for (i=0 ; i<(int)(numRecord) && i<RECORD_MAX_HANDLES_NUM ; i++) {
                    stat = Record_GetProgram(recHandles[i], &tmp_prog_id);
                    /*if found another prog_id or was not looking for prog_id but found one*/
                    if ((stat == X_OK) && ((tmp_prog_id != prog_id) || (prog_id == XPROGRAM_ID_ILLEGAL))) {
                        doNotify = XFALSE;
                        break;
                    }
                }
            }
        }

        /* Check if there are any more playbacks. */
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT		
        if (doNotify == XTRUE)  {
            stat = Play_GetHandles(PLAY_MAX_HANDLES_NUM, playHandles, &numPlay);
            if(stat == X_OK){
            for (i=0 ; i<(int)(numPlay) && i<PLAY_MAX_HANDLES_NUM ; i++) {
                stat = Play_GetProgram(playHandles[i], &tmp_prog_id);
                /*if found another prog_id or was not looking for prog_id but found one*/
                if ((stat == X_OK) && ((tmp_prog_id != prog_id) || (prog_id == XPROGRAM_ID_ILLEGAL))) {
                    doNotify = XFALSE;
                    break;
                }
            }
        }
}
#else
        if (doNotify == XTRUE)  {
            stat = PPlay_GetHandles(PPLAY_MAX_HANDLES_NUM, pplayHandles, &numpplay);
			if(stat == X_OK){
            for (i=0 ; i<(int)(numpplay) && i<PPLAY_MAX_HANDLES_NUM ; i++) {
                stat = PPlay_GetProgram(pplayHandles[i], &tmp_prog_id);
                /*if found another prog_id or was not looking for prog_id but found one*/
                if ((stat == X_OK) && ((tmp_prog_id != prog_id) || (prog_id == XPROGRAM_ID_ILLEGAL))) {
                    doNotify = XFALSE;
                    break;
                }
            }
        }
}			
#endif
        /* Check if there are any more VOD Plays. */
        if (doNotify == XTRUE)  {
            stat = VODPlay_GetHandles(VOD_PLAY_MAX_HANDLES_NUM, VODPlayHandles, &numVODPlay);
            if(stat == X_OK){
            for (i = 0 ; i < (int)(numVODPlay) && i < VOD_PLAY_MAX_HANDLES_NUM ; i++) {
                stat = VODPlay_GetXcon(VODPlayHandles[i], &tmp_xcon);
                /* If another VOD Play is found, or was not looking for a VOD Play but found one. */
                if ((stat == X_OK) && ((tmp_xcon != VODPlay_xcon) ||
                    (VODPlay_xcon == XCONNECTION_INVALID))) {
                        doNotify = XFALSE;
                        break;
                }
            }
        }
        }

        /* Check if notification is disabled or not previously*/
        if(doNotify == XTRUE)
        {
            /* Get the number of RB instances */
            stat = RB_GetHandles(RB_MAX_HANDLE, rbHandles,&numRbHandles);

            if(stat==X_OK)
            {
                /* If atleast one valid RB exists, do not notify it */
                if(numRbHandles!=0)
                {
                    doNotify = XFALSE;
                }
            }
            else
            {
                XDEBUG_LOW_REPORT_0 (0u, "Error in getting RB handles" );
            }
        }


        /* Check if there are any more lives.Only if live is enabled. */
        /* If enabled type is not XPVR_ENABLED_TYPE_ALL, don't look for live connections. */
        if ((doNotify == XTRUE) &&
            (pEnabledInfo == NULL ||
            (pEnabledInfo != NULL && pEnabledInfo->enabled_type == XPVR_ENABLED_TYPE_ALL)))
        {
#ifndef XTVSER_CONFIG_USE_CONTEXT_LOCATOR

            for( i = 0, num = XPVR_DEST_FIRST_DECODER_ID;
                (stat == X_OK) && ( i < MW_MAX_DECODERS );i++, num++ ) {
                    XDEBUG_EXTBEFORE_1(0u, "XMW_LOCATOR_MakeDecoder. decoder_id:%u", num);

                    stat = XMW_LOCATOR_MakeDecoder( num, &decoder );

                    TYPE2STR_EAPI_XLOCATOR(&decoder, src_str);
                    XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_MakeDecoder. status:%d, xlocator:%s", stat, src_str);

                    if(stat == X_OK)
                    {
                        stat = LIVE_FindByDest (&decoder, &numLive, liveHandles);
                        for (j = 0 ; j < (int)(numLive) && j < LIVE_MAX_NUM_OF_HANDLES_PER_DEST ; j++) {
                            /*if found another live_handle or was not looking for live_handle but found one*/
                            if((stat == X_OK) && ((liveHandles[j] != live_handle) || (live_handle == LIVE_HANDLE_ILLEGAL)))
                            {
                                doNotify = XFALSE;
                                break;
                            }
                        }

                        if (doNotify == XFALSE) {
                            break;
                        }
                    }
            }
#else

              LIVE_GetHandles(LIVE_MAX_NUM_OF_HANDLES_PER_DEST, (LIVE_HANDLE *)liveHandles, (int *)&numLive );
              XDEBUG_HIGH_REPORT_1(0u, "No of lives %d", numLive );
              if (numLive > 0)
                  {
                       for (i=0; i<numLive; ++i)
                          {
                            if((stat == X_OK) \
                                        && ((liveHandles[i] != live_handle) || (live_handle == LIVE_HANDLE_ILLEGAL)))
                                    {
                                        doNotify = XFALSE;
                                        break;
                                    }
                                }
                            }
#endif

        }

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
        XDEBUG_HIGH_REPORT_6(0u,"doNotify %d, numRecord %d, numPlay %d, numVODPlay %d, numLive %d numRb:%d",
            doNotify,  numRecord, numPlay, numVODPlay, numLive, numRbHandles);
#else
		XDEBUG_HIGH_REPORT_6(0u,"doNotify %d, numRecord %d, numpplay %d, numVODPlay %d, numLive %d numRb:%d",
			doNotify,  numRecord, numpplay, numVODPlay, numLive, numRbHandles);
#endif

        if (doNotify == XTRUE) {
            XDEBUG_LOW_REPORT_0(0u,"sending E_XPVR_NOTIFY_ENABLE XFALSE");
            /*
            * If the disable request is called as apart of PVR stop device activity request,
            * invoke the callback function of XINIT
            */
            if(xinit_cb_func!=XNULL)
            {
                XDEBUG_LOW_REPORT_0 ( 0u, "XINIT callback is valid so calling the callback function" );
                xinit_cb_func(hDevHandle, X_OK, xinit_pvr_comp_tag );
                xinit_cb_func = XNULL;
            }
            /* Otherwise (ifthe disable request is from EPG invoke the EPG callback )  */
            else
            {
                XCLIENT_NotifyEvent(E_XPVR_NOTIFY_ENABLE, 0, XFALSE, XCLIENT_ILLEGAL_ID);
            }
        }
    }
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrGetDuration(_in_ PVR_HANDLE pvr_handle, _out_ XDURATION *pDuration)
/*!<
\Description: get duration of file running on the xconnection
\Parameters:
\Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PvrGetDuration")

  XSTATUS               stat = X_OK;
    XUCHAR file_name[XFILE_FULL_PATH_NAME_MAX_LEN] = "";        /* file name\full path running on the connection */
#ifdef XTVSER_FEATURE_BDL
    XBOOL strategy_cimp = XFALSE;
#endif
#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        XCONN_EXT_INFO xconn_ext_info;
        UBYTE          vfile_locator[FUSION_VFILE_LOCATOR_LEN] = {'\0'};
        XCONNECTION xconn;
#endif

    stat = PSC_GetFatalError();

    /* initialize return value */
    *pDuration = XDURATION_NULL;

    if (stat == X_OK) {
        switch (pvr_handle.pvr_type) {
            case PVR_RECORD:
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
                stat = Record_GetFullFilePath (pvr_handle.pvr_internal_handle.record_handle, file_name);
#else
                stat = Record_GetFileName (pvr_handle.pvr_internal_handle.record_handle, file_name);
#endif

#ifdef XTVSER_FEATURE_BDL
              stat = Record_GetStrategyCimp (pvr_handle.pvr_internal_handle.record_handle, &strategy_cimp);
#endif
            break;


            case PVR_PLAY:
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                if(pvr_handle.pvr_internal_handle.play_handle != PLAY_HANDLE_ILLEGAL)
                {
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
                stat = Play_GetFileFullPath (pvr_handle.pvr_internal_handle.play_handle, file_name);
#else
                stat = Play_GetFileName (pvr_handle.pvr_internal_handle.play_handle, file_name);
#endif
                }
#else
                if(pvr_handle.pvr_internal_handle.uplay_handle != PPLAY_HANDLE_ILLEGAL)
                {
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
                	stat = PPlay_GetFileFullPath (pvr_handle.pvr_internal_handle.uplay_handle, file_name);
#else
                	stat = PPlay_GetFileName (pvr_handle.pvr_internal_handle.uplay_handle, file_name);
#endif
                }
#endif
            break;

            default:
            break;
        }
    }
#ifdef XTVSER_FEATURE_BDL
    if (strategy_cimp) {
        stat=PANEL_GetFileDurationEx (file_name, pDuration);
    }
    else {

        XDEBUG_HIGH_REPORT_0(0u, "[DURATIONDBG]: PANEL_GetFileDuration get file duration called from PvrGetDuration\n");
        stat=PANEL_GetFileDuration (file_name, pDuration);
    }
#else
    if (stat == X_OK) {

#ifdef FUSION_PVR_PLAYBACK_SUPPORT
        memset(&xconn_ext_info, 0x00, sizeof(xconn_ext_info));

#ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
        stat = PPlay_GetXcon(pvr_handle.pvr_internal_handle.uplay_handle, &xconn);
        if (stat == X_OK)
        {
            xconn_ext_info.INFO.program.prog_info_type = PROGRAM_INFO_FUSION_VFILE_LOCATOR;
            xconn_ext_info.INFO.program.prog_info.fusion_vfile_locator = vfile_locator;

            PPlay_GetFusionVfileLocator(xconn, &xconn_ext_info);
        }
        if(xconn_ext_info.INFO.program.prog_info.fusion_vfile_locator[0] != '\0')
        {
            stat = PPlay_GetFusionFileDuration(xconn, pDuration);
        }
        else
#endif
#endif
        {
            stat = PANEL_GetFileDuration (file_name, pDuration);
        }
    }
#endif /* XTVSER_FEATURE_BDL */
    return stat;
}

/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrIsDTune(_in_ XCONNECTION  xcon, _out_ XBOOL *pIs_DTune )
/*!<
\Description:
\- xcon : xconnection
\- pIs_DTune : pointer to boolean result
\Returns: XSTATUS_OK on successful completion
other XSTATUS value if error occured
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PvrIsDTune")

        XSTATUS         stat = X_OK;
    DTUNE_HANDLE    DTune_handle = DTUNE_HANDLE_ILLEGAL;

    *pIs_DTune = XFALSE;

    if( X_OK == stat )
    {
        stat = DTUNE_FindByXcon( xcon, &DTune_handle );
    }

    *pIs_DTune = ( ( X_OK == stat ) && ( DTUNE_HANDLE_ILLEGAL != DTune_handle ) ) ? XTRUE : XFALSE;

    /* digibox mode ... */
    return X_OK;
}

#ifndef USE_OSAL_INTERFACE_API
/*===========================================================================*/
PRVFUNC void PvrInitSemaphore(void)
/*!<
\Description: Creates the PVR semaphore
\Parameters:
\- void :
\Returns:
\*===========================================================================*/
{
    XDEBUG_DEFINE_FUNC ("PvrInitSemaphore")

        int stat = X_OK;

    sync_data.sem_handle = XNULL;
    sync_data.allow_task_reentrance = XTRUE;
    sync_data.current_task_id = 0;
    sync_data.num_entrees = 0;

    /*
    Create a Semaphore. The '1' means that the semaphore is created as free,
    and admits a single process to enter critical sections */
#ifndef SEM_DEBUG
    stat = X_NDS_OS_CreateSemaphore( &sync_data.sem_handle, 1 );
#else
    stat = X_NDS_OS_CreateSemaphore( &sync_data.sem_handle, 1, "PVR::PVR_Sem" );
#endif

    XERR_AB( stat == X_NDS_OS_STATUS_OK );

    XDEBUG_HIGH_REPORT_1(0u, " succeeded. Created sempahorte 0x%x", sync_data.sem_handle );

    XDEBUG_EXIT_POINT;

    return;
}
#endif

#ifdef XTVSER_FEATURE_MEDIA_GATEWAY_SERVER
/*----------------------------------------------------------------------------*/
/*!<
\Description: get last cut position of file running on xconnection
\Parameters:
    \- In case of playback of content from RB, pLastCutPosition is set to XDURATION_NULL.
    \- Else pLastCutPosition will be set to the last cut position if the xconnection
       is used by the review buffer; otherwise, it is set to XDURATION_NULL.
\Returns: X_OK if the operation succeed
\*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PvrGetFileCutPosition(_in_ XCONNECTION  xcon, _out_ XDURATION *pLastCutPosition)
{
    XDEBUG_DEFINE_FUNC("PvrGetFileCutPosition")
    XSTATUS     stat = X_OK;
    *pLastCutPosition = XDURATION_NULL;

    if(Play_IsContentPlayedFromRB(xcon) != XTRUE)
    {
        stat = PvrGetLastCutPosition (xcon, pLastCutPosition);
    }
    XDEBUG_HIGH_REPORT_2(0u, " xcon = %lu, LastCutPosition= %ld", xcon, *pLastCutPosition );

    return stat;

}
#endif
/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PvrGetLastCutPosition(_in_ XCONNECTION  xcon, _out_ XDURATION *pLastCutPosition)
/*!<
\Description: get last cut position of file running on xconnection
\Parameters: pLastCutPosition will be set to the last cut position if the xconnection
is used by the review buffer; otherwise, it is set to XDURATION_NULL.
\Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PvrGetLastCutPosition")

        XSTATUS     stat = X_OK;
    RB_HANDLE   rb_handle = RB_HANDLE_ILLEGAL;   /* handle to review buffer object of the connection */
    XBOOL       IsInDepth=XFALSE;
#if defined (XDEBUG_LAB_COMPILE_LEVEL) || defined (XDEBUG_FLD_COMPILE_LEVEL)
    int         isSplit = 0; /* for debug printout */
#endif

    stat = PSC_GetFatalError();

    /* If the connection is *not* used for RB, cut position is XDURATION_NULL. */
    *pLastCutPosition = XDURATION_NULL;

    /* If the connection *is* used for RB, then what exactly the last cut position should
    * be depends on which connection (record or play) of the RB we're querying, and on
    * whether or not the RB is 'in depth' (i.e., recording to the same file from which
    * playback is taking place):
    */
    if (stat == X_OK) {
        stat = RB_FindByRecordXcon(xcon, &rb_handle);
        /* If this is an RB record xconnection, use last cut position. */
        if (stat == X_OK && rb_handle != RB_HANDLE_ILLEGAL)
            stat = RB_GetLastCutPositionByXcon(xcon, pLastCutPosition);
        /* Otherwise, ... */
        else if (stat == RB_ERR_NOT_FOUND) {
            stat = RB_FindByPlayXcon(xcon, &rb_handle);
            /* ... if this is an RB play connection... */
            if (stat == X_OK && rb_handle != RB_HANDLE_ILLEGAL) {
                stat = RB_IsInDepth(xcon, &IsInDepth);
                /* ... and if playback is on the same file as the recording ('in depth'),
                * then use last cut position.
                */
                if (stat == X_OK && IsInDepth==XTRUE)
                    stat = RB_GetLastCutPositionByXcon(xcon, pLastCutPosition);
                /* Otherwise, this is an RB play connection on a different file than the recording,
                * so we use Last Split Cut Position.*/
                else if (stat == X_OK) {
                    stat = RB_GetLastSplitCutPositionByXcon(xcon, pLastCutPosition);
#if defined(XDEBUG_LAB_COMPILE_LEVEL) || defined(XDEBUG_FLD_COMPILE_LEVEL)
                    isSplit = 1; /* for debugging */
#endif
                }
            }
            /* if this is not an RB connection, that's OK; just ignore */
            else if (stat == RB_ERR_NOT_FOUND) {
                stat = XSTATUS_OK;
            }
        }
        /* If there is an error, print a warning, but continue... */
        if (stat != X_OK) {
            XDEBUG_WARNING_1(0u,"stat inside PvrGetLastCutPosition is %d; continuing anyway\n", stat);
            stat = X_OK;
        }
    }

#if defined (XDEBUG_LAB_COMPILE_LEVEL) || defined (XDEBUG_FLD_COMPILE_LEVEL)
    XDEBUG_HIGH_REPORT_1(0u,"isSplit %d\n", isSplit);
#endif

    return stat;
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS XPVR_XCLIENT_NotifyEventByDestination(  _in_ XUSHORT    event,
                                                      _in_ XULONG       id,
                                                      _in_ XULONG       msg_param,
                                                      _in_ XULONG       clientId,
                                                      _in_ XLOCATOR *pDestination)
{
    XDEBUG_DEFINE_FUNC("XPVR_XCLIENT_NotifyEventByDestination")

        XSTATUS stat = X_OK;
    XCLIENT_NOTIFY_FILTER_DATA notify_filter_data;

    UNUSED_ARG(clientId)

    notify_filter_data.type = XCLIENT_NOTIFY_FILTER_TYPE_DESTINATION;
    notify_filter_data.filter_data.destination = pDestination;

    if(stat == X_OK)
    {
        stat = XCLIENT_SendNotification(XCLIENT_ILLEGAL_ID, XCLIENT_ILLEGAL_ID,
            event, id, msg_param, &notify_filter_data);
    }

    XDEBUG_HIGH_REPORT_1(0u,"finished stat=%d\n",(XLONG)stat);
    return stat;

}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PVR_SetLED(void)
/*!<
\Description: Handles setting the correct spin LED state.
\Parameters:
none.
\Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PVR_SetLED")

        XSTATUS         stat = X_OK;
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT	
    PLAY_HANDLE     play_handles[PLAY_MAX_HANDLES_NUM];
#else
    PPLAY_HANDLE        pplay_handles[PPLAY_MAX_HANDLES_NUM];
#endif
    VOD_PLAY_HANDLE VODPlay_handles[VOD_PLAY_MAX_HANDLES_NUM];

    XULONG          handles_num = 0;
    XULONG          i           = 0;

    XBOOL           is_trigger  = XFALSE;
    XLONG           speed       = 0;
    XBOOL           found       = XFALSE;
    XLED_REQUEST    led_request;

    memset(&led_request, 0, sizeof(led_request));

    /* Check the current playback sessions for LED triggers. */
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT	
    if( stat == X_OK )  {
        stat = Play_GetHandles( PLAY_MAX_HANDLES_NUM, play_handles, &handles_num );
        for (i = 0; (stat == X_OK) && (i < handles_num); i++) {
            stat = Play_IsTriggerForLED (play_handles[i], &is_trigger);
            if ((stat == X_OK) && (is_trigger == XTRUE)) {
                stat = Play_GetSpeed(play_handles[i], &speed);
                if (stat == X_OK) {  /* Valid speed obtained from running Xconn. */
                    found = XTRUE;
                    break;
                }
                stat = X_OK;  /* Ignore stat from PlayGetSpeed. */
            }
        }
    }
#else
    if( stat == X_OK )  {
        stat = PPlay_GetHandles( PPLAY_MAX_HANDLES_NUM, pplay_handles, &handles_num );
        for (i = 0; (stat == X_OK) && (i < handles_num); i++) {
            stat = PPlay_IsTriggerForLED (pplay_handles[i], &is_trigger);
            if ((stat == X_OK) && (is_trigger == XTRUE)) {
                stat = PPlay_GetSpeed((PLAYER_SESSION_HANDLE)pplay_handles[i], &speed);
                if (stat == X_OK) {  /* Valid speed obtained from running Xconn. */
                    found = XTRUE;
                    break;
                }
                stat = X_OK;  /* Ignore stat from PlayGetSpeed. */
            }
        }
    }
#endif
    /* Check the current VODPlay sessions for LED triggers. */
    if( (stat == X_OK) && (found == XFALSE) )   {
        stat = VODPlay_GetHandles( VOD_PLAY_MAX_HANDLES_NUM, VODPlay_handles, &handles_num );
            for (i = 0; (stat == X_OK) && (i < handles_num); i++) {
            stat = VODPlay_IsTriggerForLED (VODPlay_handles[i], &is_trigger);
            if ((stat == X_OK) && (is_trigger == XTRUE)) {
                stat = VODPlay_GetSpeed(VODPlay_handles[i], &speed);
                if (stat == X_OK) {  /* Valid speed obtained from running Xconn. */
                    found = XTRUE;
                    break;
                }
                stat = X_OK;  /* Ignore stat from VODPlayGetSpeed. */
            }
        }
    }

  if (stat == X_OK) {
        if (found == XTRUE) {
            /* Led Play ON */
            led_request.mode    = E_XLED_OP_MODE_ON;
            led_request.led_id  = XLED_ID_PLAY;

            XDEBUG_EXTBEFORE_3(0u, "XMW_LED_Request. id:%d, mode:%d, speed:%d",
                led_request.led_id, led_request.mode, led_request.request_data.speed);

            stat = XMW_LED_Request(led_request);

            XDEBUG_EXTAFTER_1(0u, "XMW_LED_Request. status:%d", stat);
            /* Led Spin + Speed */
            stat = PvrSetSpinSpeedLED (speed);
        }
        else { /* Turn LEDs off. */
            led_request.mode = E_XLED_OP_MODE_OFF;
            /* Led Play OFF */
            led_request.led_id = XLED_ID_PLAY;

            XDEBUG_EXTBEFORE_3(0u, "XMW_LED_Request. id:%d, mode:%d, speed:%d",
                led_request.led_id, led_request.mode, led_request.request_data.speed);

            stat = XMW_LED_Request(led_request);

            XDEBUG_EXTAFTER_1(0u, "XMW_LED_Request. status:%d", stat);

            /* Led Spin OFF */
            led_request.led_id = XLED_ID_SPIN;

            XDEBUG_EXTBEFORE_3(0u, "XMW_LED_Request. id:%d, mode:%d, speed:%d",
                led_request.led_id, led_request.mode, led_request.request_data.speed);

            stat = XMW_LED_Request(led_request);

            XDEBUG_EXTAFTER_1(0u, "XMW_LED_Request. status:%d", stat);
        }
    }
    XDEBUG_HIGH_REPORT_2(0u,"finished setting led %s, stat=0x%x\n", (found == XTRUE) ? "ON" : "OFF", stat);

    return stat;
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PVR_SetSpeedLED(_in_ XCONNECTION xcon, _in_ XLONG speed)
/*!<
\Description: Sets the speed led according to the speed received from the drivers.
\Parameters:
xcon -  the Xconnection on which the LED setting is based.
speed - the new speed of play.
\Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PVR_SetSpeedLed")

        XSTATUS             stat        = X_OK;
    XBOOL               is_trigger  = XFALSE;

    XLED_MODE           led_mode;

    PVR_HANDLE          pvr_handle;

    /* Check if the LED Mode is OFF. If so, return without setting. */
    stat = XSETUP_GetLedMode(&led_mode);

    if ((stat == X_OK) && (led_mode != E_XLED_OP_MODE_OFF)) {

        stat = PvrGetPvrHandle(xcon, PVR_PLAY | PVR_VOD_PLAY, &pvr_handle);

        /* If found.. */
        if (stat == X_OK) {
            switch (pvr_handle.pvr_type) {

                /* Mark if the session's Xconnection is associated with the LEDs. */
                case PVR_PLAY:
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                    stat = Play_IsTriggerForLED(pvr_handle.pvr_internal_handle.play_handle, &is_trigger);
#else
                    	stat = PPlay_IsTriggerForLED(pvr_handle.pvr_internal_handle.uplay_handle,&is_trigger);
#endif
                    break;

                case PVR_VOD_PLAY:
                    stat = VODPlay_IsTriggerForLED(pvr_handle.pvr_internal_handle.VODPlay_handle, &is_trigger);
                    break;

                default:
                    break;
            }
        }
    } /* if led_mode not OFF */

    if ((stat == X_OK) && (is_trigger == XTRUE)) {
        stat = PvrSetSpinSpeedLED(speed);
        XDEBUG_HIGH_REPORT_1(0u,"PvrSetSpinSpeedLED return status: %d \n",stat);
    }

    return stat;
}

/*----------------------------------------------------------------------------*/
#if defined(XTVSER_FEATURE_PDL)
PUBFUNC XSTATUS PVR_TransferJobOwnership(XPROGRAM_ID prog_id, XRCM_JOB_HANDLE job_handle)
{
    XDEBUG_DEFINE_FUNC("PVR_TransferJobOwnership")
    XSTATUS             stat              = X_OK;
    XSTATUS             catalog_lock_stat = X_ERROR;
    XSTATUS             handle_stat       = X_ERROR;

    XCATHANDLE          cat_handle        = XCATHANDLE_ILLEGAL;
    XPROGHANDLE         prog_handle       = XPROGHANDLE_ILLEGAL;

    XBOOL               strategy_cimp     = XFALSE;
  XBOOL       is_failed       = XFALSE;

    PSC_RCM_JOB_HANDLE  new_job_handle    = PSC_RCM_JOB_HANDLE_ILLEGAL;

    XRECORD_REASON reason = E_XREC_ERR_REASON_OK;


    XDEBUG_LOW_REPORT_2(0u,"prog_id= %ld, job_handle= %ld", prog_id, job_handle);


    XPVR_STAT_GO( PVR_GetCatalogHandle (&cat_handle) );
    XPVR_STAT_GO( catalog_lock_stat = XCATALOG_Lock (cat_handle) );
    XPVR_STAT_GO( handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id) );

    /* Determine what type of transfer is taking place, and update the catalog appropriately. */
    XPVR_STAT_GO( XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, &strategy_cimp) );
    if (strategy_cimp)
      {
        /* Content import - will become a record job. */
        /* Set needed properties. */

      XPVR_STAT_GO( XCATALOG_GetPropBool(cat_handle, prog_handle,   E_XCATALOG_PROP_IS_FAILED, &is_failed) );
    /* Set event status to failed\recorded accroding to is_failed property */
            if (is_failed)
        {
            XPVR_STAT_GO( CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
                              E_XCATALOG_PROP_EVENT_STATUS, (XULONG )E_XEVENT_STAT_FAILED_RECORDING, XTRUE) );

          /* if failed, need to call CATALOG_SetFailedEvent for deletion of file. IMPEXP has already set the reason.
           * Note that CATALOG_SetFailedEvent also sets E_XCATALOG_PROP_EVENT_STATUS but with do_commit == XFALSE */
          XPVR_STAT_GO( XCATALOG_GetPropNumber(cat_handle,prog_handle,E_XCATALOG_PROP_RECORD_REASON, (XULONG *)&reason) );

          XPVR_STAT_GO( CATALOG_SetFailedEvent(cat_handle, prog_handle, reason, E_XREC_REASON_POLICY_DEFAULT) );
            }
            else
        {
            XPVR_STAT_GO( CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
            E_XCATALOG_PROP_EVENT_STATUS, (XULONG )E_XEVENT_STAT_RECORDED, XTRUE) );
            }

    /*cq603354- Playback in the Planner is allowed for an  asset which had failed to download - Changing the order of execution
     because in case of failed PDL events if this property is set before event status then the calculation of event booking status is not
     proper which leads to junk values in many properties eg content partial status*/
/* Set needed properties. */
        XPVR_STAT_GO( CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
            E_XCATALOG_PROP_INTERNAL_RECORD_STATUS, (XULONG )E_INTERNAL_REC_RECORDED, XTRUE) );

    }
    else
    {
        XDEBUG_ASSERT_ZERO("Unknown transfer.");
        XPVR_GO(0);
    }

    XPVR_STAT_GO( PSC_RCM_TransferJobOwnership(job_handle, &new_job_handle) );

    XPVR_STAT_GO( XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_RECORD, XTRUE) );
    XPVR_STAT_GO( XCATALOG_SetPropBool (cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, XFALSE) );
    XDEBUG_HIGH_REPORT_1(0u,"job transfer completed successfully for prog_id= %ld", prog_id);

    XPVR_EXIT_POINT;

    /* free program handle */
    if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
        XPVR_STAT_UPDATE(handle_stat);
    }

    if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
        XPVR_STAT_UPDATE(catalog_lock_stat);
    }

    return stat;
}

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PVR_AssignDiskLabel(_in_  XRCM_JOB_HANDLE  job,_in_ XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC("PVR_AssignDiskLabel");
    XSTATUS         stat                = X_OK;
    XSTATUS         catalog_lock_stat   = X_ERROR;
    XSTATUS         handle_stat         = X_OK;

    XCATHANDLE      cat_handle          = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle         = XPROGHANDLE_ILLEGAL;

    XUCHAR num_of_assignments;
    XUCHAR num_of_uses;
    RCM_JOB_INFO pJobInfo;
    XQUOTA_PART_HANDLE          partHandle;

    XDEVMAN_LOGICAL_DEVICE_HANDLE logicalDevHandle;
    XDEVMAN_LOGICAL_DEVICE_INFO  logicalDevInfo;

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
  XUCHAR disk_id[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
  XDATA device_data;
#endif
    XDEBUG_HIGH_REPORT_1 (0u,"Start - prog_id= %d", prog_id);

    XPVR_STAT_GO( PVR_GetCatalogHandle (&cat_handle) );
    XPVR_STAT_GO( catalog_lock_stat = XCATALOG_Lock (cat_handle) );
    XPVR_STAT_GO( handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id) );


    XPVR_STAT_GO(RCM_GetJobInfo (job, &pJobInfo));


    for (num_of_assignments = 0; num_of_assignments < pJobInfo.assignment.num_assignments; num_of_assignments++) {

    if (0 == (pJobInfo.assignment.resource_assignments[num_of_assignments].resource_identifier.resource_type & F_RCM_RESOURCE_TYPE_DISK))
    continue;

        for ( num_of_uses = 0; num_of_uses < pJobInfo.assignment.resource_assignments[num_of_assignments].num_uses; num_of_uses++) {

            if ((E_RCM_USE_TYPE_DISK_RESERVATION == pJobInfo.assignment.resource_assignments[num_of_assignments].use_assignments[num_of_uses].resource_use.use_type)||
                (E_RCM_USE_TYPE_DISK_OPEN_CREDIT_SPACE == pJobInfo.assignment.resource_assignments[num_of_assignments].use_assignments[num_of_uses].resource_use.use_type))
            {

               if (E_RCM_USE_ASSIGNMENT_STATE_ASSIGNED == pJobInfo.assignment.resource_assignments[num_of_assignments].use_assignments[num_of_uses].state)
                {
                    XPVR_STAT_GO(RCM_GetDiskQuotaPartId (pJobInfo.assignment.resource_assignments[num_of_assignments].resource_identifier.instance_id, &partHandle));
                    XDEBUG_HIGH_REPORT_2 (0u,"RCM_GetDiskQuotaPartId returns partHandle = %ld, stat = 0x%x\n", partHandle, stat);
                }
            }
        }

    }

      XPVR_STAT_GO(XQUOTA_GetPartDeviceHandle (partHandle, &logicalDevHandle));


#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    device_data.data = disk_id;
    device_data.length = XDEVMAN_MAX_UNIQUE_DISK_ID_LEN;
    XPVR_STAT_GO(XDEVMAN_GetLogicalDeviceProp(logicalDevHandle, XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,&device_data));
    XDEBUG_LOW_REPORT_1(0u,"Disk id %s",disk_id);
    XPVR_STAT_GO(CATALOG_SetPropStringInternal(cat_handle,prog_handle,E_XCATALOG_PROP_UNIQUE_DISK_ID,disk_id,XTRUE));
#elif defined (XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK)
      XPVR_STAT_GO(XDEVMAN_GetDeviceInfo(logicalDevHandle, &logicalDevInfo));
      XPVR_STAT_GO(CATALOG_SetPropStringInternal (cat_handle,prog_handle, E_XCATALOG_PROP_DISK_LABEL,
                                                  (XUCHAR*)logicalDevInfo.deviceSpec.diskInfo.diskLabel, XTRUE));
#endif

      XPVR_EXIT_POINT;

    if (handle_stat == X_OK) {

        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
        XPVR_STAT_UPDATE(handle_stat);
    }

    if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
        XPVR_STAT_UPDATE(catalog_lock_stat);
    }
    return stat;

}

#endif

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PVR_ContentTransferStarted(_in_ XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC("PVR_ContentTransferStarted")
    /* IMPEXP should call this function when entering STARTED state. */
    /* Placeholder for future enhancement. See PVR_CreateTransferDirectory() */
    UNUSED_ARG(prog_id)
    XDEBUG_LOW_REPORT_1(0u,"Start - prog_id= %ld", prog_id);
    return X_OK;
}

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PVR_ContentTransferComplete(_in_ XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC("PVR_ContentTransferComplete")

    /* IMPEXP should call this function when entering COMPLETE state. */
    XDEBUG_HIGH_REPORT_1(0u,"Start - prog_id= %ld", prog_id);
    return PVR_ContentTransferStopped(prog_id);

    /*
    * Nothing else to do. In the future, with chunk support there may be
    * more to do here. Also, there will possibly be a new API needed
    * to handle when IMPEXP reaches Done state for a particular chunk.
    * i.e. PUBFUNC XSTATUS PVR_ContentTransferDone(XPROGRAM_ID prog_id)...
    */
}

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PVR_DeleteTransferDirectory(_in_ XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC("PVR_DeleteTransferDirectory")

    UNUSED_ARG(prog_id)

    XDEBUG_ASSERT_ZERO("Not implemented!");
    return X_ERROR;
}

/*----------------------------------------------------------------------------*/

PUBFUNC XSTATUS PVR_NewTransferProgram(_in_ XPROGRAM_ID prog_id)
{
  XDEBUG_DEFINE_FUNC("PVR_NewTransferProgram")

    XSTATUS         stat                = X_OK;
    XSTATUS         catalog_lock_stat   = X_ERROR;
    XSTATUS         handle_stat         = X_OK;
  XBOOL strategy_cimp = XFALSE;
    XCATHANDLE      cat_handle          = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle         = XPROGHANDLE_ILLEGAL;
  XQUOTA_PART_HANDLE part_handle = XQUOTA_PART_ILLEGAL;
  XDEVMAN_LOGICAL_DEVICE_HANDLE      logical_device_handle;
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
  XDEVMAN_LOGICAL_DEVICE_INFO        logical_device_info;
#endif

  #ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XUCHAR disk_id[XDEVMAN_MAX_UNIQUE_DISK_ID_LEN];
    XDATA device_data;
  #endif

  XDEBUG_HIGH_REPORT_1(0u,"Start - prog_id= %ld", prog_id);

    XPVR_STAT_GO( PVR_GetCatalogHandle (&cat_handle) );
    XPVR_STAT_GO( catalog_lock_stat = XCATALOG_Lock (cat_handle) );
    XPVR_STAT_GO( handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id) );

    XPVR_STAT_GO( XCATALOG_GetPropBool(cat_handle, prog_handle, E_XCATALOG_PROP_STRATEGY_CIMP, &strategy_cimp) );
    if (strategy_cimp)
  {
    XPVR_STAT_GO( PSC_RCM_GetPartHandle (prog_id, &part_handle) );
    XPVR_STAT_VERIFY (part_handle != XQUOTA_PART_ILLEGAL, X_ERROR);
    XPVR_STAT_GO( XQUOTA_GetPartDeviceHandle (part_handle, &logical_device_handle) );

#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    device_data.data = disk_id;
    device_data.length = XDEVMAN_MAX_UNIQUE_DISK_ID_LEN;
    XPVR_STAT_GO(XDEVMAN_GetLogicalDeviceProp(logical_device_handle, XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,&device_data));
    XDEBUG_LOW_REPORT_1(0u,"Disk id %s",disk_id);
    XPVR_STAT_GO(CATALOG_SetPropNumberInternal(cat_handle,prog_handle,E_XCATALOG_PROP_UNIQUE_DISK_ID,disk_id,XTRUE));
#elif defined (XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK)
    XPVR_STAT_GO( XDEVMAN_GetDeviceInfo(logical_device_handle,  &logical_device_info) );
    XPVR_STAT_GO( XCATALOG_SetPropString (cat_handle,prog_handle, E_XCATALOG_PROP_DISK_LABEL,
                                             (XUCHAR*) logical_device_info.deviceSpec.diskInfo.diskLabel) );
    XDEBUG_LOW_REPORT_2(0u,"Disk label = %s, part_handle = %ld\n",
                 logical_device_info.deviceSpec.diskInfo.diskLabel, part_handle);

#endif
  }
  else
  {
        XDEBUG_ASSERT_ZERO("Not a CIMP strategy");
        XPVR_GO(0);
  }



  XPVR_EXIT_POINT;
    if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
        XPVR_STAT_UPDATE(handle_stat);
    }

    if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
        XPVR_STAT_UPDATE(catalog_lock_stat);
    }
  return stat;
}

#endif  /* XTVSER_FEATURE_PDL */
#if defined(XTVSER_FEATURE_PDL)|| defined(XTVSER_FEATURE_BDL)
PUBFUNC XSTATUS PVR_CreateTransferDirectory(_in_ XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC("PVR_CreateTransferDirectory")
    XSTATUS         stat                = X_OK;
    XSTATUS         catalog_lock_stat   = X_ERROR;
    XSTATUS         handle_stat         = X_OK;

    XCATHANDLE      cat_handle          = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle         = XPROGHANDLE_ILLEGAL;

    XBOOL           strategy_cimp       = XFALSE;
    XBOOL           directory_exists    = XFALSE;

    XUCHAR          directory_name[XFILE_NAME_MAX_LEN];
    XLOCATOR_FILE   file_locator;
    XCDATA          xcdata_file_name;

    XBOOL           file_name_was_set = XFALSE;
    XUCHAR          file_name_check[XFILE_FULL_PATH_NAME_MAX_LEN] = "";

    #ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    XUCHAR          driveletter[XDEVMAN_MAX_DRIVE_LETTER_LENGTH + 1] = "";
    XUCHAR          full_directory_name[XFILE_FULL_PATH_NAME_MAX_LEN] = "";
    XDEVMAN_LOGICAL_DEVICE_HANDLE   hLDevice = XDEVMAN_ILLEGAL_HANDLE;
    XDEVMAN_LOGICAL_DEVICE_INFO devInfo;
    #endif

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */

    XDEBUG_LOW_REPORT_1(0u,"Start - prog_id= %d", prog_id);

    XPVR_STAT_GO( PVR_GetCatalogHandle (&cat_handle) );
    XPVR_STAT_GO( catalog_lock_stat = XCATALOG_Lock (cat_handle) );
    XPVR_STAT_GO( handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id) );

    /* Check that the program is of an "Import Type". */
    XPVR_STAT_GO( XCATALOG_GetPropBool(cat_handle, prog_handle,
        E_XCATALOG_PROP_STRATEGY_CIMP, &strategy_cimp) );

    XPVR_STAT_VERIFY(strategy_cimp, XSTATUS_PROGRAM_NOT_SUPPORTED);

    XPVR_STAT_GO( PVR_CreateDirectoryName (prog_id, directory_name) );

    #ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    /* PVR_CreateTransferDirectory is beling called from both BDL and PDL before assigning a disk for the recording.
    So, we can not find out drive letter from catalog.*/
    /* TBD - to change to appropriate one while supporting more than one PVRable drives */
    stat = XINIT_GetPVRLogicalDeviceHandle(&hLDevice);
    if(hLDevice == XDEVMAN_ILLEGAL_HANDLE){
        XDEBUG_ASSERT_ZERO("hLDevice == XDEVMAN_ILLEGAL_HANDLE");
        stat = X_ERROR;
    }
    if(stat == X_OK)
        stat = XDEVMAN_GetDeviceInfo(hLDevice,&devInfo);
    if(stat == X_OK)
    {
        strncpy((char*)driveletter,(char*)devInfo.deviceSpec.diskInfo.driveLetter,XDEVMAN_MAX_DRIVE_LETTER_LENGTH);
        strcat((char*)driveletter,(const char*)"\\");
    }
    stat = XPVR_AddDriveLetterFromFullFileName(directory_name,driveletter,full_directory_name);
    XPVR_STAT_GO(stat);

    XDEBUG_LOW_REPORT_1(0u,"full_directory_name= %s", full_directory_name);

    xcdata_file_name.data = full_directory_name;
    xcdata_file_name.length = strlen((char *)full_directory_name);
    #else

    XDEBUG_LOW_REPORT_1(0u,"directory_name= %s", directory_name);

    xcdata_file_name.data = directory_name;
    xcdata_file_name.length = strlen((char *)directory_name);
    #endif

    XDEBUG_EXTBEFORE_3(0u, "XMW_LOCATOR_FILE_Make. file_name_length:%u, file_name:%s, file_open_type:%u",
        xcdata_file_name.length, xcdata_file_name.data, XFILE_OPEN_MODE_LINEAR_APPEND);

    stat = XMW_LOCATOR_FILE_Make(&xcdata_file_name, XFILE_OPEN_MODE_LINEAR_APPEND,&file_locator);

    TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
    XDEBUG_EXTAFTER_2(0u, "XMW_LOCATOR_FILE_Make. status:%d, xlocator:%s", stat, src_str);

    XPVR_STAT_GO(stat);

    /* Ignore stat because of OCP bug */
    TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
    XDEBUG_EXTBEFORE_1(0u, "XMW_PROGRAM_IsExist. file_loc:%s", src_str);

    XMW_PROGRAM_IsExist(&file_locator, &directory_exists);

    XDEBUG_EXTAFTER_1(0u, "XMW_PROGRAM_IsExist. is exist:%s", XBOOL_TO_STRING(directory_exists));

    if (directory_exists == XFALSE) {
        XPVR_STAT_GO( XCATALOG_SetPropString(cat_handle, prog_handle,
            E_XCATALOG_PROP_FILE_NAME, directory_name) );

        file_name_was_set = XTRUE;

        TYPE2STR_EAPI_XLOCATOR_FILE(&file_locator, src_str);
        XDEBUG_EXTBEFORE_1(0u, "XMW_PROGRAM_Create. file_loc:%s", src_str);

        stat = XMW_PROGRAM_Create(&file_locator);

        XDEBUG_EXTAFTER_1(0u, "XMW_PROGRAM_Create. status:%d", stat);

        XPVR_STAT_GO(stat);
    } else {
        stat = XSTATUS_ALREADY_EXIST;
        XCATALOG_GetPropString(cat_handle,prog_handle,E_XCATALOG_PROP_FILE_NAME,file_name_check);
        if(strncmp((char*)file_name_check , (char*)directory_name,XFILE_FULL_PATH_NAME_MAX_LEN)!=0)
        {
            XPVR_STAT_GO(XMW_PROGRAM_Delete(&file_locator));

            XPVR_STAT_GO( XCATALOG_SetPropString(cat_handle, prog_handle,E_XCATALOG_PROP_FILE_NAME, directory_name) );
            file_name_was_set = XTRUE;

            XPVR_STAT_GO( XMW_PROGRAM_Create(&file_locator) );
                  XDEBUG_LOW_REPORT_0(0u,"Old file locator was deleted and a new file locator has been created\n");
         }

    }

    XPVR_EXIT_POINT;
    if ((stat != X_OK) && (file_name_was_set)) {
        XCATALOG_SetPropString(cat_handle, prog_handle, E_XCATALOG_PROP_FILE_NAME, (XUCHAR*)"");
    }

    if (handle_stat == X_OK) {

        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
        XPVR_STAT_UPDATE(handle_stat);
    }

    if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
        XPVR_STAT_UPDATE(catalog_lock_stat);
    }
    return stat;
}

/*----------------------------------------------------------------------------*/
PUBFUNC XSTATUS PVR_ContentTransferStopped(_in_ XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC("PVR_ContentTransferStopped")

    /* IMPEXP should call this function when entering STOPPED state. */
    XSTATUS         stat                = X_OK;
    XSTATUS         catalog_lock_stat   = X_ERROR;
    XSTATUS         handle_stat         = X_OK;

    XCATHANDLE      cat_handle          = XCATHANDLE_ILLEGAL;
    XPROGHANDLE     prog_handle         = XPROGHANDLE_ILLEGAL;

    XBOOL           strategy_cimp       = XFALSE;
    XULONG          size_KB             = 0;
    XDURATION       duration_MS         = XDURATION_NULL;

    XDEBUG_HIGH_REPORT_1(0u,"Start - prog_id= %ld", prog_id);

    UNUSED_ARG(prog_id)

    XPVR_STAT_GO( PVR_GetCatalogHandle (&cat_handle) );
    XPVR_STAT_GO( catalog_lock_stat = XCATALOG_Lock (cat_handle) );
    XPVR_STAT_GO( handle_stat = XCATALOG_FindById (cat_handle, &prog_handle, prog_id) );

    /* Check that the program is of an "Import Type". */
    XPVR_STAT_GO( XCATALOG_GetPropBool(cat_handle, prog_handle,
        E_XCATALOG_PROP_STRATEGY_CIMP, &strategy_cimp) );

    XPVR_STAT_VERIFY(strategy_cimp, XSTATUS_PROGRAM_NOT_SUPPORTED);

    /* Set Program Size */
    XPVR_STAT_GO( CATALOG_GetProgramSizeInKB (cat_handle, prog_handle, &size_KB) );
    XPVR_STAT_GO( CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
        E_XCATALOG_PROP_PROGRAM_SIZE_KB, size_KB, XTRUE) );

    /* Set Real Duration */
    XPVR_STAT_GO( PVR_GetFileDuration(cat_handle, prog_handle, &duration_MS) );
    XPVR_STAT_GO( CATALOG_SetPropNumberInternal (cat_handle, prog_handle,
        E_XCATALOG_PROP_DURATION_REAL, (XULONG) duration_MS, XTRUE) );

    XDEBUG_LOW_REPORT_2(0u,"size_KB= %ld, duration_MS= %ld", size_KB, duration_MS);


    XPVR_EXIT_POINT;
    if (handle_stat == X_OK) {
        XCATALOG_FreeProgramHandle (cat_handle, prog_handle);
        XPVR_STAT_UPDATE(handle_stat);
    }

    if (catalog_lock_stat == X_OK) {
        XCATALOG_Unlock (cat_handle);
        XPVR_STAT_UPDATE(catalog_lock_stat);
    }

    return X_OK;
}


#endif /* #if defined(XTVSER_FEATURE_PDL)|| defined(XTVSER_FEATURE_BDL) */


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrSetSpinSpeedLED(_in_ XLONG speed)
/*!<
\Description: Unconditionally sets the LED speed.
\Parameters:
speed - the new speed
\Returns:
\*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PvrSetSpinSpeedLed")

    XSTATUS      stat = X_OK;
    XLED_REQUEST led_request;
    XLED_MODE    led_mode;

    if (stat == X_OK) {

        led_request.led_id  = XLED_ID_SPIN;
        led_request.mode    = E_XLED_OP_MODE_ANIMATE;

        led_request.request_data.speed = speed;

        /* Set LEDs. */
        /* If the LedMode is OFF, the SPIN Led has not to be switch on */
        stat = XSETUP_GetLedMode(&led_mode);

        if( ( X_OK == stat ) && ( E_XLED_OP_MODE_OFF != led_mode ) ){
            stat = XMW_LED_Request(led_request);
        }

        /* Sometimes LED request returns status 1. Ignore this. */
        if (stat != X_OK){
            XDEBUG_ERROR_0(0u,"error with leds\n");
            stat = X_OK;
        }

    } /* if trigger */

    return stat;
}
/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrUpdateSignalInfo(_in_  E_PSC_EVENT event,
                                    _in_  PSC_EVENT_DATA * pEventData)
                                    /*!<
                                    \Description: Notify the module about an signal info changed
                                    \Parameters:
                                    \- event : event
                                    \- eventData : event data
                                    \Returns: XSTATUS_OK on successful completion
                                    other XSTATUS value if error occured
                                    \*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PvrUpdateSignalInfo")

        XSTATUS             stat = X_OK;
    XULONG              tunerNumber = PANEL_TUNER_UNDEFINED;
    //PANEL_TUNER           j = PANEL_TUNER_UNDEFINED;
    XULONG                  j = 0;
    XTIME               curTime = XTIME_NULL;
    XBOOL               is_other_signal = XFALSE;
    PANEL_SIGNAL_STATUS temp_signal_status = PANEL_SIGNAL_STATUS_UNDEFINED;


    if( E_PSC_EVENT_SIGNAL_CHANGED != event )
        return X_OK;

    tunerNumber = pEventData->signal_data.tuner_num;

    /* This version of the following tunerNumber check compiles without warning. - Moshe */
    if( !( ( tunerNumber > PANEL_TUNER_UNDEFINED ) &&
           ( tunerNumber <= MW_MAX_TUNERS) ) )
        return X_ERROR;

    switch( pEventData->signal_data.signal_status )
    {
    case PANEL_SIGNAL_STATUS_UNDEFINED:
        break;

    case PANEL_SIGNAL_STATUS_LOST:
        /* check if signal is gained on any other tuners  */
        for( j = 0; j < MW_MAX_TUNERS; j++ )
        {
            if( j != ( tunerNumber-1 ) )
            {
                if( PANEL_IsTunerUsed( (PANEL_TUNER)j ) )
                {
                    stat = PANEL_GetSignalStatus( (PANEL_TUNER) (j + 1), &temp_signal_status );
                    if( ( stat == X_OK ) && ( temp_signal_status == PANEL_SIGNAL_STATUS_GAINED ) )
                    {
                    is_other_signal = XTRUE;
                    break;
                    }
                }
                /* set to OK for undefined tuners */
                stat = X_OK;
            }
        }
        /* if signal is not gained on any other tuner then that means signal has been lost */
        if (is_other_signal == XFALSE)
        {
            XDEBUG_LOW_REPORT_0(0u,"Signal LOST\n");

            TDATE_GetCurrent( &curTime );
            LastSignalChange = curTime;
            AllSignalStatus = XFALSE;

            XCLIENT_NotifyEvent( E_XPVR_NOTIFY_TUNING_STATE_CHANGED,
                tunerNumber,
                E_XPVR_TUNING_STATE_FAILED,
                XCLIENT_ILLEGAL_ID );
        }
        break;

    case PANEL_SIGNAL_STATUS_GAINED:
        /* signal is gained at least for one of the tuners so all we need to check is whether this is a change
        from previous run and if so, send notification */
        if (AllSignalStatus == XFALSE)
        {
            XDEBUG_LOW_REPORT_0(0u,"Signal RECOVERED\n");

            TDATE_GetCurrent( &curTime );
            LastSignalChange = curTime;
            AllSignalStatus = XTRUE;

            XCLIENT_NotifyEvent( E_XPVR_NOTIFY_TUNING_STATE_CHANGED,
                tunerNumber,
                E_XPVR_TUNING_STATE_SUCCEEDED,
                XCLIENT_ILLEGAL_ID );
        }
        break;

    default:
        break;
    }

    return X_OK;
}

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
/*===========================================================================*/
PUBFUNC XSTATUS XPVR_StopAllPlay( void )
{
    XDEBUG_DEFINE_FUNC("XPVR_StopAllPlay")
        XSTATUS stat = X_OK;
    PLAY_HANDLE play_handles[PLAY_MAX_HANDLES_NUM];
    VOD_PLAY_HANDLE VODPlay_handles[VOD_PLAY_MAX_HANDLES_NUM];

    XULONG handles_num = 0;
    XULONG i=0;

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    /* Stop all current playbacks. */
    if( stat == X_OK )  {
        stat = Play_GetHandles( PLAY_MAX_HANDLES_NUM, play_handles, &handles_num );
    }

    if( stat == X_OK )  {
        for( i = 0; i < handles_num; i++ )  {
            stat = Play_Stop( play_handles[ i ] );
        }
    }

    /* Stop all current VODPlays. */
    if( stat == X_OK )  {
        stat = VODPlay_GetHandles( VOD_PLAY_MAX_HANDLES_NUM, VODPlay_handles, &handles_num );
    }

    if( stat == X_OK )  {
        for( i = 0; i < handles_num; i++ )  {
            stat = VODPlay_Stop( VODPlay_handles[ i ], XSTOP_MODE_DEFAULT );
        }
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_SetDisabled(XBOOL disable)
{
    XDEBUG_DEFINE_FUNC("XPVR_SetDisabled")
        XSTATUS stat = X_OK;

    XDEBUG_HIGH_REPORT_0(0u,": Start");

    /* Forbid/allow new playback. */
    if (stat == X_OK)
        stat = Play_SetIsPlaybackDisabled( disable );

#ifdef  XTVSER_FEATURE_TRANSCODE_SUPPORT
    /* Forbid/allow new Transcode. */
    if (stat == X_OK)
        stat = Transcode_SetIsTranscodeDisabled( disable );
#endif

    /* Forbid/allow new VOD Play. */
    if (stat == X_OK)
        stat = VODPlay_SetIsVODPlayDisabled( disable );

    /* Forbid/allow new record. */
    if (stat == X_OK)
        stat = Record_SetIsRecordDisabled( disable );

    return stat;
}
#endif

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetPlaybackDestination( _in_ XCONNECTION playXcon, _out_ XLOCATOR *pDest)
{
    XDEBUG_DEFINE_FUNC("XPVR_GetPlaybackDestination")

        XSTATUS  stat = X_OK;

    PVR_HANDLE      pvr_handle;

    XDEBUG_HIGH_REPORT_0(0u,": Start");


    stat = PvrGetPvrHandle(playXcon, PVR_PLAY | PVR_VOD_PLAY, &pvr_handle);

    if (stat == X_OK) {
        switch (pvr_handle.pvr_type) {
            case PVR_PLAY:
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
                if(pvr_handle.pvr_internal_handle.play_handle!= PLAY_HANDLE_ILLEGAL)
                stat = Play_GetDest(pvr_handle.pvr_internal_handle.play_handle, pDest);
#else
				if(pvr_handle.pvr_internal_handle.uplay_handle != PPLAY_HANDLE_ILLEGAL)
        	        stat = PPlay_GetDest(pvr_handle.pvr_internal_handle.uplay_handle, pDest);
#endif
                break;

            case PVR_VOD_PLAY:
                stat = VODPlay_GetDest(pvr_handle.pvr_internal_handle.VODPlay_handle, pDest);
                break;

            default:
                stat = X_ERROR;
        }
    }

    return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_IsDisappearAllowed(_in_    XCATHANDLE  cat_handle,
                                        _in_    XPROGHANDLE prog_handle,
                                        _out_   XBOOL       *pIsDisappearAllowed)
{
    XDEBUG_DEFINE_FUNC("XPVR_IsDisappearAllowed")

    XSTATUS stat = X_OK;
    XSTATUS lock_stat = X_ERROR;

    *pIsDisappearAllowed = XTRUE;

    if (stat==X_OK) {
        lock_stat=XCATALOG_Lock(cat_handle);
        stat=lock_stat;
    }

    *pIsDisappearAllowed = CATALOG_IsReviewBuffer(cat_handle,prog_handle) == XTRUE ? XFALSE : XTRUE;

    if (lock_stat==X_OK) {
        lock_stat=XCATALOG_Unlock(cat_handle);
    }
    if (stat==X_OK) {
        stat=lock_stat;
    }


    return stat;
}

/*===========================================================================*/
#ifdef XTVSER_ENABLE_ANDROID_PLATFORM
PRVFUNC void XPVR_GetSaveFullFileName(_in_ XUCHAR *file_name,
                                                   _in_ XUCHAR *full_path_name,
                                                   _out_ XUCHAR *full_file_name)
{
    char *temp = strrchr(full_path_name, '/');

    strncpy((char*)full_file_name, (char*)full_path_name, (strlen(full_path_name) - strlen(temp) + 1));
    strcat(full_file_name, file_name);
}
#endif /* XTVSER_ENABLE_ANDROID_PLATFORM */

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_AddDriveLetterFromFullFileName(_in_    XUCHAR  *file_name,
                                                                  _in_  XUCHAR  *full_path_name,
                                                            _out_   XUCHAR  *full_file_name)
{
  XDEBUG_DEFINE_FUNC("XPVR_AddDriveLetterFromFullFileName")

    XSTATUS stat = X_OK;
#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
  strncpy((char*)full_file_name,(char*)full_path_name,DRIVE_LETTER_PREFIX_LEN);
  strcat((char*)full_file_name,(char*)file_name);
#else
  strncpy((char*)full_file_name,(const char*)file_name,XFILE_NAME_MAX_LEN);
  UNUSED_ARG(*full_path_name)
#endif

  return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetPartHandleFromDiskLabel( _in_     XUCHAR  *disk_label,
                                                 _in_   XQUOTA_ID quota_id,
                                                               _out_    XQUOTA_PART_HANDLE *part_handle)
{
  XDEBUG_DEFINE_FUNC("XPVR_GetPartHandleFromDiskLabel")

    XSTATUS stat = X_OK;
  XDEVMAN_LOGICAL_DEVICE_SEARCH_INFO logical_device_search_info;
  XDEVMAN_LOGICAL_DEVICE_HANDLE      logical_device_handle;
#ifdef XTVSER_ENABLE_MULTIPLE_DEVICES_SUPPORT
    XDATA   value;
    value.length = strlen(disk_label);
    value.data = disk_label;
    stat = XDEVMAN_FindLogicalDeviceHandleEx(XDEVMAN_LOGICAL_DEVICE_PROP_DISK_UNIQUE_ID,&value,&logical_device_handle);
#else
  logical_device_search_info.key = E_XDEVMAN_LOGICAL_DEVICE_SEARCH_KEY_TYPE_LABEL;
  strncpy((char*)logical_device_search_info.value.diskLabel, (char*)disk_label, XCATALOG_DISK_LABEL_LEN);
  stat = XDEVMAN_FindLogicalDeviceHandle (&logical_device_search_info, &logical_device_handle);
#endif
  if (stat == X_OK)
    stat = XQUOTA_GetPartHandle(logical_device_handle, quota_id, part_handle);

  return stat;
}

/*===========================================================================*/
PUBFUNC XSTATUS XPVR_GetFileNameProperty( _in_ XCATHANDLE cat_handle,
                                          _in_ XPROGHANDLE prog_handle,
                                          _out_ XUCHAR *file_name)
{
  XDEBUG_DEFINE_FUNC("XPVR_GetFileNameProperty")

    XSTATUS stat = X_OK;
  XCATALOG_PROP file_name_prop_num;

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
  file_name_prop_num = E_XCATALOG_PROP_FULL_FILE_PATH;
#else
  file_name_prop_num = E_XCATALOG_PROP_FILE_NAME;
#endif

  stat = XCATALOG_GetPropString(cat_handle,prog_handle,file_name_prop_num,file_name);
  return stat;
}

/*===========================================================================*\
XSI request
\*===========================================================================*/
XSTATUS XPVR_StartDtune(
                        _in_  XLOCATOR                  *pSrc,
                        _in_  XPVR_DTUNE_PARAMS_HANDLE  dtune_params,
                        _out_ XPVR_DTUNE_HANDLE         *pDtune_handle )
{
    XDEBUG_DEFINE_FUNC("XPVR_StartDtune")

    XSTATUS     stat = X_OK;
    E_JOB_PRIORITY  priority;
    XBOOL singleTuner = XFALSE;

#ifdef XDEBUG_LEVEL_EAPI_ENABLED
    XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";   /* string representing source */
#endif /* XDEBUG_LEVEL_EAPI_ENABLED */



    UNUSED_ARG(singleTuner)



    TYPE2STR_EAPI_XLOCATOR (pSrc, src_str);
    XDEBUG_EAPIENTER_2(0u, "src:%s, dtune_params:%u", src_str, dtune_params);

    XDEBUG_ASSERT( NULL != pSrc );
    XDEBUG_ASSERT( NULL != pDtune_handle );


/* idle tune mode is possible only in opentv (ocp) projects (XMW_ActivateIdleTuningMode is not implemented in Core) */
#ifdef  XTVSER_CONFIG_MW_OPENTV
  if (stat == X_OK)
  {
    stat = XSETUP_GetSingleTuner(&singleTuner);
  }

  if (stat == X_OK)
  {
    if (singleTuner == XTRUE)
    {
      *pDtune_handle = (XPVR_DTUNE_HANDLE)DTUNE_HANDLE_ILLEGAL;
      XDEBUG_LOW_REPORT_0(0u,"Single tuner mode. Activating idle tuning mode\n");

      XDEBUG_EXTBEFORE_0(0u, "XMW_ActivateIdleTuningMode.");
      stat = XMW_ActivateIdleTuningMode();
      XDEBUG_EXTAFTER_1(0u, "XMW_ActivateIdleTuningMode. status:%d", stat);

      XERR_GO(0);
    }
  }
#endif

    if( X_OK == stat )
    {
        stat = Dtune_Pbag_GetPriority( (PBAG_HANDLE)dtune_params, &priority );
    }
    XDEBUG_ASSERT( X_OK == stat );

    if( X_OK == stat )
    {
        stat = DTUNE_Start( pSrc, priority, (DTUNE_HANDLE*)pDtune_handle );
    }
    XERR_GO( X_OK == stat );

  XDEBUG_EXIT_POINT;

  XDEBUG_EAPIEXIT_2(0u, "status:%d, dtune handle:%u", stat, *pDtune_handle);
    return stat;
}
/*===========================================================================*/
XSTATUS XPVR_StopDtune( _in_ XPVR_DTUNE_HANDLE dtune_handle )
{
    XDEBUG_DEFINE_FUNC("XPVR_StopDtune")

    XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_1(0u, "dtune_handle:%u", dtune_handle);

    if( X_OK == stat )
    {
        stat = DTUNE_Stop( (DTUNE_HANDLE)dtune_handle );
    }
    XDEBUG_ASSERT( X_OK == stat );

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

/*===========================================================================*/
XSTATUS XPVR_GetDtuneTuner( _in_ XPVR_DTUNE_HANDLE  dtune_handle,
                           _out_ XULONG         *pTuner_num )
{
    XDEBUG_DEFINE_FUNC("XPVR_GetDtuneTuner")

        XSTATUS stat = X_OK;
    size_t  size_of_result = sizeof(XCONNID);
    XCONNID connID;
    PSC_RCM_JOB_HANDLE  job_handle;

    XDEBUG_EAPIENTER_1(0u, "dtune_handle:%u", dtune_handle);

    XDEBUG_ASSERT( NULL != pTuner_num );

    if( X_OK == stat )
    {
        stat = DTUNE_GetInfo(   (DTUNE_HANDLE)dtune_handle,
            E_DTUNE_GET_XCONNID,
            &size_of_result,
            (void*)&connID );
    }
    XDEBUG_ASSERT( X_OK == stat );
    XDEBUG_ASSERT( sizeof(XCONNID) == size_of_result );

    *pTuner_num = 0;
    if( X_OK == stat )
    {
        size_of_result = sizeof(PSC_RCM_JOB_HANDLE);
        stat = DTUNE_GetInfo(   (DTUNE_HANDLE)dtune_handle,
            E_DTUNE_GET_PSC_RCM_JOB_HANDLE,
            &size_of_result,
            (void*)&job_handle );
    }
    XDEBUG_ASSERT( X_OK == stat );
    XDEBUG_ASSERT( sizeof(PSC_RCM_JOB_HANDLE) == size_of_result );
    XDEBUG_ASSERT( PSC_RCM_JOB_HANDLE_ILLEGAL != job_handle );

    if( ( X_OK == stat ) && ( PSC_RCM_JOB_HANDLE_ILLEGAL != job_handle ) )
    {
        stat = PSC_RCM_GetTunerId( job_handle, pTuner_num );
    }
    XDEBUG_ASSERT( X_OK == stat );

    XDEBUG_EAPIEXIT_2(0u, "status:%d, dtune tuner:%d", stat, *pTuner_num);
    return stat;
}

/*===========================================================================*/
XSTATUS XPVR_SetDtunePriority(  _in_ XPVR_DTUNE_HANDLE  dtune_handle,
                                _in_ E_JOB_PRIORITY     priority )
{
    XDEBUG_DEFINE_FUNC("XPVR_SetDtunePriority")

    XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_2(0u, "dtune_handle:%u, priority:%d", dtune_handle, priority);

    if( X_OK == stat )
    {
        stat = DTUNE_SetPriority( (DTUNE_HANDLE)dtune_handle, priority );
    }
    XDEBUG_ASSERT( X_OK == stat );

    XDEBUG_EAPIEXIT_1(0u, "status:%d", stat);
    return stat;
}

/*===========================================================================*/

XSTATUS XPVR_SetLivePriority(   _in_ XPVR_LIVE_HANDLE   live_handle,
                                _in_ E_JOB_PRIORITY     priority )
{
    XDEBUG_DEFINE_FUNC("XPVR_SetLivePriority")

    XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_1(0u, "live_handle:%u", live_handle);

    if( X_OK == stat )
    {
        stat = LIVE_SetPriority( (LIVE_HANDLE)live_handle, priority );
    }
    XDEBUG_ASSERT( X_OK == stat );

    XDEBUG_EAPIEXIT_2(0u, "status:%d, priority:%d", stat, priority);
    return stat;
}

/*===========================================================================*/

XSTATUS XPVR_SetLiveStrategy(   _in_ XPVR_LIVE_HANDLE   live_handle,
                                _in_ XULONG strategy )
{
    XDEBUG_DEFINE_FUNC("XPVR_SetLiveStrategy")

    XSTATUS stat = X_OK;

    XDEBUG_EAPIENTER_1(0u, "live_handle:%u", live_handle);

    if( X_OK == stat )
    {
        stat = LIVE_SetStrategy( (LIVE_HANDLE)live_handle, strategy );
    }
    XDEBUG_ASSERT( X_OK == stat );

    XDEBUG_EAPIEXIT_2(0u, "status:%d, strategy:%d", stat, strategy);

    return stat;
}

/*===========================================================================*/


/*----------------------------------------------------------------------------*/
PRVFUNC XSTATUS PvrGetPvrHandle (_in_ XCONNECTION xcon, _in_ PVR_TYPE_LIST pvr_type_list,
                                 _out_ PVR_HANDLE *pvr_handle)
                                 /*!<
                                 \Description: Return a handle to the object referred to by the Xconnection
                                 \Parameters:
                                 \- xcon : The Xconnection.
                                 \- pvr_type_list : The expected type(s) of the Xconnection (where to search).
                                 \- pvr_handle: The internal pvr handle.
                                 \Returns: X_OK if the object is found
                                 If not successful, the error code is taken from the last
                                 module searched.


                                 \*----------------------------------------------------------------------------*/
{
    XDEBUG_DEFINE_FUNC("PvrGetPvrHandle")

        XSTATUS         stat        = X_OK; /* Function status. */
    XSTATUS         search_stat = X_OK; /* Module search status */
    XSTATUS         error_stat  = X_OK; /* Module error status */

    XBOOL           found = XFALSE;

    LIVE_HANDLE     live_handle;
    RECORD_HANDLE   record_handle;
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT	
    PLAY_HANDLE     play_handle;
#endif
    VOD_PLAY_HANDLE VODPlay_handle;
#ifdef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
    PPLAY_HANDLE    uplay_handle;
#endif
    PANEL_XCON_TYPE     con_type   = PANEL_XCON_TYPE_UNDEFINED;   /* type of the given connection */

    /* If requested, search Live Sessions. */
    if ( (found == XFALSE) && (pvr_type_list & PVR_LIVE) ) {
        search_stat = LIVE_FindByXcon( xcon, &live_handle );
        switch (search_stat) {
            case X_OK:  /* Object found. Set the type and object and status OK. */
                pvr_handle->pvr_type = PVR_LIVE;
                pvr_handle->pvr_internal_handle.live_handle = live_handle;
                stat = X_OK;
                found = XTRUE;
                break;

            case X_ERROR:            /* Not found */
                stat = search_stat;  /* Set status: Not found. */
                break;

            default: /* Error */
                error_stat = search_stat;  /* Save last error status. */
        }
    }

    /* If requested, search Record Sessions. */
    if ( (found == XFALSE) && (pvr_type_list & PVR_RECORD) ) {
        search_stat = Record_FindByXcon (xcon, RECORD_HANDLE_ILLEGAL, &record_handle);
        switch (search_stat) {
            case X_OK:  /* Object found. Set the type and object and status OK. */
                pvr_handle->pvr_type = PVR_RECORD;
                pvr_handle->pvr_internal_handle.record_handle = record_handle;
                stat = X_OK;
                found = XTRUE;
                break;

            case RECORD_ERR_NOT_FOUND:  /* Not found */
                stat = search_stat;     /* Set status: Not found. */
                break;

            default:  /* Error */
                error_stat = search_stat;  /* Save last error status. */
        }
    }

    /* If requested, search Play Sessions. */
    if ( (found == XFALSE) && (pvr_type_list & PVR_PLAY) ) 
	{
        PANEL_GetXConType (xcon, &con_type);
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
        if(con_type == PANEL_XCON_TYPE_PLAY)
#else
		if(con_type == PANEL_XCON_TYPE_UPLAY)
#endif
		{
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
        search_stat = Play_FindByXcon (xcon, PLAY_HANDLE_ILLEGAL, &play_handle);
#else
        	search_stat = PPlay_FindByXcon (xcon, PPLAY_HANDLE_ILLEGAL, &uplay_handle);
#endif
        	switch (search_stat) 
			{
            case X_OK:  /* Object found. Set the type and object and status OK. */
                pvr_handle->pvr_type = PVR_PLAY;
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT				
                pvr_handle->pvr_internal_handle.play_handle = play_handle;
#else
					pvr_handle->pvr_internal_handle.uplay_handle = uplay_handle;
#endif
                stat = X_OK;
                found = XTRUE;
                break;

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            case PLAY_ERR_NOT_FOUND:  /* Not found */
#else
                case PPLAY_ERR_NOT_FOUND:  /* Not found */
#endif
                    stat = search_stat;   /* Set status: Not found. */
                    break;

                default:  /* Error */
                    error_stat = search_stat;  /* Save last error status. */
            }
			
        }

    }
	
    /* If requested, search VODPlay Sessions. */
    if ( (found == XFALSE) && (pvr_type_list & PVR_VOD_PLAY) ) {
        search_stat = VODPlay_FindByXcon (xcon, &VODPlay_handle);
        switch (search_stat) {
            case X_OK:  /* Object found. Set the type and object and status OK. */
                pvr_handle->pvr_type = PVR_VOD_PLAY;
                pvr_handle->pvr_internal_handle.VODPlay_handle = VODPlay_handle;
                stat = X_OK;
                found = XTRUE;
                break;

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            case PLAY_ERR_NOT_FOUND: /* Not found */
                stat = search_stat;  /* Set status: Not found. */
                break;
#endif				

            default:
                error_stat = search_stat;  /* Save last error status. */
        }
    }

    /* If the object was found, use the search_stat as the return status. Other-   */
    /* wise, if the object was not found, use the error_stat as the return status. */
    if (found == XFALSE) {
        if (error_stat != X_OK) {  /* If there was a search error, return that. */
            stat = error_stat;
        }
        pvr_handle->pvr_type = PVR_NONE;  /* Set the object type as none. */
    }

    return stat;
}

/*----------------------------------------------------------------------------*/

PRVFUNC XSTATUS PvrGetProgramId(_in_ PVR_HANDLE pvr_handle, _out_ XPROGRAM_ID *pProg_id) {
    XSTATUS stat = X_OK;

    switch (pvr_handle.pvr_type) {
        case PVR_RECORD:
            stat = Record_GetProgram (pvr_handle.pvr_internal_handle.record_handle, pProg_id);
            break;

        case PVR_PLAY:
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
            if(pvr_handle.pvr_internal_handle.play_handle != PLAY_HANDLE_ILLEGAL)
            stat = Play_GetProgram (pvr_handle.pvr_internal_handle.play_handle, pProg_id);
#else
			if(pvr_handle.pvr_internal_handle.uplay_handle != PPLAY_HANDLE_ILLEGAL)
				stat = PPlay_GetProgram(pvr_handle.pvr_internal_handle.uplay_handle, pProg_id);
#endif
            break;

        case PVR_VOD_PLAY:
            stat = VODPlay_GetProgram (pvr_handle.pvr_internal_handle.VODPlay_handle, pProg_id);
            break;

        default:
            stat = PVR_ERR_PARAM_ERROR;
            break;
    }
    return stat;
}

XSTATUS XPVR_RecordStart(_in_  XPROGRAM_ID prog_id)
{
    XDEBUG_DEFINE_FUNC("XPVR_RecordStart")


    RECORD_HANDLE pRec_handle;
#ifdef XTVSER_FEATURE_BDL
    if (!Record_IsBDLEvent(prog_id)) {
        XDEBUG_HIGH_REPORT_1 (0u,"Regular event prog_id=%d. Calling Record_Start", prog_id);
        return Record_Start(prog_id, &pRec_handle);
    }
    else
    {
        XDEBUG_HIGH_REPORT_1 (0u,"BDL event prog_id=%d. Calling RecordBDL_Start", prog_id);
        return RecordBDL_Start(prog_id, &pRec_handle);
    }
#else /* XTVSER_FEATURE_BDL */
    return Record_Start(prog_id, &pRec_handle);
#endif /* XTVSER_FEATURE_BDL */

}

#ifdef XTVSER_FEATURE_BDL
XBOOL XPVR_IsBDLEvent( _in_ XPROGRAM_ID prog_id)
{
 return(Record_IsBDLEvent(prog_id));
}
#endif


PUBFUNC XSTATUS XPVR_SwapLiveContext(_in_ XPVR_LIVE_SWAP_INFO* p_context_first, _in_ XPVR_LIVE_SWAP_INFO* p_context_second )
{
	XDEBUG_DEFINE_FUNC("XPVR_SwapLiveContext")

	XSTATUS stat = X_OK;

	if(p_context_first == XNULL || p_context_second == XNULL)
	{
		stat = XSTATUS_INVALID_PARAMS;
	}

	stat = LIVE_SwapLiveContext(p_context_first, p_context_second);
	XERR_OK_AB(stat);

	XDEBUG_EXIT_POINT;
	return stat;
}

#ifdef XTVSER_FEATURE_PVR_WITH_DRM

XSTATUS XPVR_CopyLicenseData (_in_ XUCHAR *src_record_folder_name, _in_ XUCHAR *dest_record_folder_name)
{
    XDEBUG_DEFINE_FUNC("XPVR_CopyLicenseData")
    XCHAR           src_file_name[50]="";
    XCHAR           dest_file_name[50]="";
    XSTATUS         stat = XSTATUS_OK;
    xtvfsFile       src_file_handle = 0xFFFFFFFF;
    xtvfsFile       dest_file_handle = 0xFFFFFFFF;
    XTVFSSTATUS     fs_stat = XTVFS_SUCCEED;
    XUCHAR          *license_data;
    XULONG          license_size;
    XULONG          bytes_read=0;
    XULONG          bytes_written = 0;

    XDEBUG_LOW_REPORT_2 (0u,"src_record_folder_name:%s dest_record_folder_name:%s", src_record_folder_name, dest_record_folder_name );

    license_data = xcalloc(sizeof(XUCHAR),MAX_DRM_LICENSE_LEN);

    if(license_data!=NULL)
    {
        if((src_record_folder_name!=NULL)&&(dest_record_folder_name!=NULL))
        {
            sprintf(src_file_name, "%s\\license.dat", src_record_folder_name );
            sprintf(dest_file_name, "%s\\license.dat", dest_record_folder_name );
            XDEBUG_LOW_REPORT_2(0u,"src_file:%s dest_file:%s", src_file_name, dest_file_name);

            fs_stat = XTVFS_Open(src_file_name, XFS_MODE_RD_ONLY, 0, &src_file_handle);

            if((XTVFS_SUCCEED==fs_stat)&&(src_file_handle!=0xFFFFFFFF))
            {
                XDEBUG_LOW_REPORT_0 (0u, "source file opened successfully" );
                fs_stat = XTVFS_Open( dest_file_name, XFS_MODE_CREATE|XFS_MODE_WR_ONLY, 0, &dest_file_handle);

                if((XTVFS_SUCCEED==fs_stat)&&(dest_file_handle!=0xFFFFFFFF))
                {
                    XDEBUG_LOW_REPORT_0(0u, "destination file opened successfully");
                    bytes_read = XTVFS_Read(src_file_handle, license_data, MAX_DRM_LICENSE_LEN);
                    if(bytes_read!=0)
                    {
                        XDEBUG_LOW_REPORT_1(0u,"Bytes readed:%d", bytes_read);
                        bytes_written = XTVFS_Write(dest_file_handle, license_data, bytes_read, (XTVFS_Trans) (-1));
                        XTVFS_Flush(dest_file_handle);
                        XDEBUG_LOW_REPORT_1 (0u, "bytes written:%d", bytes_written );
                        if(bytes_written==bytes_read)
                        {
                            XDEBUG_LOW_REPORT_0 (0u, "Data copied successfully" );
                        }
                        else
                        {
                            XDEBUG_LOW_REPORT_0(0u,"Failed to copy data");
                            stat = XSTATUS_FILE_WRITE_FAIL;
                        }

                    }
                    else
                    {
                       XDEBUG_LOW_REPORT_0(0u, "failed to read src file");
                       stat = XSTATUS_FILE_READ_FAIL;
                    }
                    XTVFS_Close(dest_file_handle);
                }
                else
                {
                    XDEBUG_LOW_REPORT_1(0u, "failed to open dest file. stat:%d", stat );
                }
                XTVFS_Close(src_file_handle);
            }
            else
            {
                XDEBUG_LOW_REPORT_1(0u,"failed to open src file. stat:%d", fs_stat );
                stat = XSTATUS_INVALID_PARAMS;
            }
        }
        else
        {
            XDEBUG_LOW_REPORT_0(0u, "Invalid param");
            stat = XSTATUS_INVALID_PARAMS;
        }
        xcfree(license_data);
    }
    else
    {
        XDEBUG_LOW_REPORT_0(0u, "Memory allocation failed");
        stat = XSTATUS_MALLOC_FAILED;
    }
    return stat;
}

XSTATUS XPVR_SetLicenseData (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ XUCHAR *license_data, _in_ XULONG license_length )
{
    XDEBUG_DEFINE_FUNC("XPVR_SetLicenseData")

    XSTATUS         stat = X_OK;
    XCATALOG_PROP   file_name_prop_num;
    XCHAR           file_name[50]="";
    xtvfsFile       file_handle = 0xFFFFFFFF;
    XTVFSSTATUS     fs_stat = XTVFS_SUCCEED;
    int             bytes_written = 0;

#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    file_name_prop_num = E_XCATALOG_PROP_FULL_FILE_PATH;
#else
    file_name_prop_num = E_XCATALOG_PROP_FILE_NAME;
#endif

    XDEBUG_LOW_REPORT_4(
                    0u,
                    "cat_handle:%d prog_handle:%d data:%x length:%d",
                    cat_handle,
                    prog_handle,
                    license_data,
                    license_length );

    if(license_data==NULL || license_length == 0)
    {
        XDEBUG_LOW_REPORT_0 (0u, "Wrong param" );
        stat = XSTATUS_INVALID_PARAMS;
    }

    if(stat==X_OK)
    {
        stat = XCATALOG_GetPropString(cat_handle,prog_handle,file_name_prop_num,file_name);
        if(stat!=XSTATUS_OK)
        {
            XDEBUG_LOW_REPORT_3 (0u, "failed to get file name prop(cat_handle:%d prog_handle:%d) stat:%d", cat_handle, prog_handle, stat );
        }
    }

    if((stat==X_OK)&&(file_name[0]!=XNULL))
    {
        strcat(file_name,"\\license.dat");

        XDEBUG_LOW_REPORT_1 (0u, "Dumping license in to file :%s", file_name );

        fs_stat = XTVFS_Open(file_name,XFS_MODE_CREATE|XFS_MODE_WR_ONLY, 0, &file_handle);

        if((XTVFS_SUCCEED==fs_stat)&&(file_handle!=0xFFFFFFFF))
        {
            XDEBUG_LOW_REPORT_0 (0u, "file opened successfully" );
            bytes_written = XTVFS_Write(file_handle, license_data, license_length, (XTVFS_Trans) (-1));
            XDEBUG_LOW_REPORT_1 (0u, "bytes written:%d", bytes_written );
            XTVFS_Flush(file_handle);
            XTVFS_Close(file_handle);

        }
        else
        {
            XDEBUG_LOW_REPORT_1 (0u, "failed to open file. fs status :%d", fs_stat );
            stat = XSTATUS_FILE_OPEN_FAIL;
        }
    }
    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat);
    return stat;
}

XSTATUS XPVR_GetLicenseData (_in_ XCATHANDLE cat_handle, _in_ XPROGHANDLE prog_handle, _in_ XUCHAR *license_data, _in_ XULONG *license_length )
{
    XDEBUG_DEFINE_FUNC("XPVR_GetLicenseData")

    XSTATUS         stat = X_OK;
    XCATALOG_PROP   file_name_prop_num;
    XCHAR           file_name[50]="";
    xtvfsFile       file_handle = 0xFFFFFFFF;
    XTVFSSTATUS     fs_stat = XTVFS_SUCCEED;
    int             bytes_read = 0;
    XI64            file_size;
    XLONG           file_size_high = 0;
    XULONG          file_size_low = 0;

    XI64SetLong(&file_size, 0, 0);


#ifdef XTVSER_FEATURE_EXTERNAL_EXPANSION_DISK
    file_name_prop_num = E_XCATALOG_PROP_FULL_FILE_PATH;
#else
    file_name_prop_num = E_XCATALOG_PROP_FILE_NAME;
#endif

    XDEBUG_LOW_REPORT_4(
                    0u,
                    "cat_handle:%d prog_handle:%d data:%d length:%d",
                    cat_handle,
                    prog_handle,
                    license_data,
                    *license_length );

    if(license_length == NULL)
    {
        XDEBUG_LOW_REPORT_0 (0u, "Wrong param" );
        stat = XSTATUS_INVALID_PARAMS;
    }

    if(stat==X_OK)
    {
        stat = XCATALOG_GetPropString(cat_handle,prog_handle,file_name_prop_num,file_name);
        if(stat!=XSTATUS_OK)
        {
            XDEBUG_LOW_REPORT_3 (0u, "failed to get file name prop(cat_handle:%d prog_handle:%d) stat:%d", cat_handle, prog_handle, stat );
        }
    }

    if((stat==X_OK)&&(file_name[0]!=XNULL))
    {
        strcat(file_name,"\\license.dat");

        XDEBUG_LOW_REPORT_1 (0u, "Reading from file :%s", file_name );

        fs_stat = XTVFS_Open(file_name,XFS_MODE_RD_ONLY, 0, &file_handle);

        if((XTVFS_SUCCEED==fs_stat)&&(file_handle!=0xFFFFFFFF))
        {
            fs_stat = XTVFS_GetSize(file_handle, &file_size);

            if(XTVFS_SUCCEED==fs_stat)
            {
                XI64GetLong(&file_size, &file_size_high, &file_size_low);
                XDEBUG_LOW_REPORT_2 (0u, "file opened successfully. size(%d:%d)", file_size_high, file_size_low );

                if(*license_length>0 && license_data!=XNULL)
                {
                    if(file_size_low<= *license_length)
                    {
                        bytes_read = XTVFS_Read(file_handle, license_data, *license_length);
                        if(bytes_read==0)
                        {
                           stat = XSTATUS_FILE_READ_FAIL;
                        }
                        *license_length = bytes_read;
                        XDEBUG_LOW_REPORT_1 (0u, "bytes readed:%d", bytes_read );
                    }
                    else
                    {
                        XDEBUG_LOW_REPORT_2 (0u, "Buffer insuffecient(given:%d needed:%d", *license_length, file_size_low);
                        stat = XSTATUS_INVALID_PARAMS;
                    }
                }
                else
                {
                    *license_length = file_size_low;
                }
                XTVFS_Close(file_handle);
            }
            else
            {
                XDEBUG_LOW_REPORT_1 (0u, "failed to get file size", fs_stat);
                stat = XSTATUS_FILE_READ_FAIL;
            }
        }
        else
        {
            XDEBUG_LOW_REPORT_1 (0u, "failed to open file. fs status :%d", fs_stat );
             stat = XSTATUS_FILE_OPEN_FAIL;
        }
    }
    XDEBUG_LOW_REPORT_1 (0u, "stat:%d", stat);
    return stat;
}

#endif

PUBFUNC XSTATUS XPVR_IsMRDVR(_in_ XCONNECTION play_xcon, _out_ XBOOL *pIsMrdvr)
{
    XDEBUG_DEFINE_FUNC("XPVR_IsMRDVR")

    XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;
    PVR_HANDLE  pvr_handle;

    XDEBUG_EAPIENTER_1(0u, "play_xcon:%u", play_xcon);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    /* initialize return value */
    *pIsMrdvr = XFALSE;

    if (stat == X_OK) {
        /* Obtain a handle to the object. */
        stat = PvrGetPvrHandle (play_xcon, PVR_PLAY | PVR_VOD_PLAY, &pvr_handle);

        if(stat == X_OK && pvr_handle.pvr_type == PVR_PLAY) {
#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT			
            stat = Play_IsMRDVR(pvr_handle.pvr_internal_handle.play_handle, pIsMrdvr);
#else
			stat = PPlay_IsMRDVR(pvr_handle.pvr_internal_handle.uplay_handle, pIsMrdvr);
#endif
            //XDEBUG_HIGH_REPORT_1(0u," is play is MRDVR %d",is_mrdvr);
        }

        XDEBUG_HIGH_REPORT_1(0u,"PVR_type = %d", pvr_handle.pvr_type);
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    //XDEBUG_EAPIEXIT_3(0u, "status:%d, record time:(time:%u, milli:%u)", stat, pRecord_time->time, pRecord_time->milli);
    return stat;
}

#ifndef XTVSER_FEATURE_HDDPLAYPLUGIN_SUPPORT
PUBFUNC XSTATUS XPVR_GetRemotePlaybackDetails(_in_ XCONNECTION play_xcon, _out_ XPVR_REMOTE_PLAYBACK_DETAILS *remote_playback_det)
{
    XDEBUG_DEFINE_FUNC("XPVR_GetRemotePlaybackDetails")

    XSTATUS stat = X_OK;
    XSTATUS pvr_lock_stat = X_ERROR;
    PVR_HANDLE pvr_handle;

    XDEBUG_EAPIENTER_1(0u, "play_xcon:%u", play_xcon);

    stat = PSC_GetFatalError();

    /* lock the PVR module data */
    if (stat == X_OK) {
        pvr_lock_stat = PvrLock ();
        stat = pvr_lock_stat;
    }

    if (stat == X_OK) {
        /* Obtain a handle to the object. */
        stat = PvrGetPvrHandle (play_xcon, PVR_PLAY | PVR_VOD_PLAY, &pvr_handle);

        if(stat == X_OK && pvr_handle.pvr_type == PVR_PLAY) {
            stat = Play_GetRemotePlaybackDetails(pvr_handle.pvr_internal_handle.play_handle, remote_playback_det);
        }

        XDEBUG_HIGH_REPORT_1(0u,"PVR_type = %d", pvr_handle.pvr_type);
    }

    /* unlock the PVR module data */
    if (pvr_lock_stat == X_OK) {
        pvr_lock_stat = PvrUnlock();
    }

    return stat;
}
#endif

