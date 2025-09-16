/******************************************************************************\

  Copyright (C) 2003: NDS Ltd.

  P R O P R I E T A R Y   C O N F I D E N T I A L
    The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published, adapted,
  or reproduced in any form or disclosed or issued to any third party

  ==============================================================================
  Module Name       :   ABrcontent play XTV plug-in
  Originated by     :       On  : 18/02/2015
  $Version          :
  $$From            :
  $$By          :   veerakumars

  ==============================================================================
  \Implementation Details:
        This module is responsible for management abr content play back inside xtv module.

\******************************************************************************/

/******************************************************************************\
  \Include files
\******************************************************************************/

/* system include files */
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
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
#include "pvr_type2str.h"
#include "type2str.h"
#include "pvr_utils.h"
#include "xutils.h"
#include "xinit_int.h"
#include "uplayer.h"
#include "uplugin.h"
#include "content_util.h"
#include "apicontext.h"
#include "xca.h"
#include "live.h"
#include "rb.h"
#include "psc_rcm.h"
#ifdef XTVSER_FEATURE_XADS
#include "dsm_api.h"
#endif
#include "uplayer.h"
#include "prmc_api.h"
#include "abrcontplay.h"
#include "pvp_abrcontentplay.h"
#include "apicagen.h"
#include "apiprov.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "dupm_api.h"
#include "locator.h"
#include "api_cmm.h"
#include <nds/xstd.h>
#include "systemtime.h"
#include "systemstring.h"
#include "systemlocator.h"
#include "apimdm.h"
#ifdef FEATURE_EMD_SUPPORT
#include "sqlite3.h"
#include "dp_api.h"
#endif
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
#include "prmc_api.h"
#endif

/******************************************************************************\
  \Macros
\******************************************************************************/
/* Parts of a message sent to the transfer Module */
#define ABRCONTPLAY_MSG_TYPE          XTYPE              /* The TYPE of message being sent to the playing abr vod/live session */
#define ABRCONTPLAY_INSTANCE_HANDLE   info.l[1]   /* The ID of the abr vod/live play session */
#define ABRCONTPLAY_MSG_FSM_INPUT     info.s[1]     /* The input to be sent to the abr vod/live play session's FSM */
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
#define ABRCONTPLAY_MSG_PRMC_RESP_PTR info.vfp[0] /*to hold the pointer of playabck url received from prmc */
#endif

#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
/*PRM client request related*/
#define CONTENT_ID_TYPE                     "URL"
#define MAX_DEVICE_ID_LENGTH                64
#define MAX_PRMC_CONTENT_ID_LENGTH          256
#define CONTENT_ID_BASE_URI                 "http://path/file.m3u8?"
#define MAX_OFFER_ID_LENGTH                 64
#define MAX_CONTENT_ID_LENGTH               64
#define MAX_CONTENT_INST_ID_LENGTH          64
#endif

#define PLAYER_SESSION_HANDLE_INVALID       (-1)
#define ABRCONTPLAY_SESSION_ID_INVALID      (-1)

#ifdef FEATURE_EMD_SUPPORT
#define CMDC_SERVICE_ID_COL_INDEX           (0)
#define SYSTEM_FLAG_COL_INDEX               (1)
#define BIT_FREE_CA_MODE                    (64)
#define SQL_STMT_GET_SERVICE_INFO_BY_TRIPLET \
        "SELECT s_ServiceID, s_SystemFlags FROM Service WHERE s_ServiceTriplet=:A;"

#define SQL_STMT_PRAGMA_READ_UNCOMMITTED \
            "PRAGMA read_uncommitted=true;"

#define MAX_CMDC_SERVICE_ID_LENGTH       (50)
#define GET_SERVICE_TRIPLET(on_id, ts_id, service_id) \
    ((((sqlite_int64)service_id << 32) & 0x0000FFFF00000000ULL) | \
    (((sqlite_int64)ts_id << 16) & 0x00000000FFFF0000ULL) | \
    (((sqlite_int64)on_id) & 0x000000000000FFFFULL))
#endif

#define BITPOSITION(_position_)				(1 << _position_)

typedef XULONG ABRCONTPLAY_SESSION_ID;

typedef enum _ABRCONT_SESSION_TYPE_
{
    ABRCONT_SESSION_TYPE_INVALID = 0,
    ABRCONT_SESSION_TYPE_OTTLIVE,
    ABRCONT_SESSION_TYPE_VOD
}ABRCONT_SESSION_TYPE;

/* possible state machine inputs */
typedef enum E_ABRCONTPLAY_EVT_TYPE_ {
    /* Start new abr vod/live playback */
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
    E_ABRCONTPLAY_SEND_PRMC_REQ,
    E_ABRCONTPLAY_PRM_ERROR,
#endif
    E_ABRCONTPLAY_CONFIGURE_XCONN,          /* Start xconnection configuration */
    E_ABRCONTPLAY_XCONN_CONFIGURED,     /* Panel configured successfully and move to run state */
    E_ABRCONTPLAY_XCONN_RUNNING,                  /* Callback for run request received and entered in to RUNNING state*/
    E_ABRCONTPLAY_STOP_SESSION,              /* Stop the abrvod/live play. Request core to stop the xconnection */
    E_ABRCONTPLAY_XCONN_STOPPED,                  /* Callback for stop request received and proceed to free the xconnection */
    E_ABRCONTPLAY_XCONN_DESTROYED,                 /* Abrvod/live playback XCONNECTION released and core callback received */
    E_ABRCONTPLAY_XCONN_ERROR                     /* Last/invalid input */
} E_ABRCONTPLAY_EVT_TYPE;

/* ABR VOD/live play FSM states */
typedef enum E_ABRCONTPLAY_STATES_ {
    ABRCONTPLAY_STATE_NONE,                  /* Default state */
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
    ABRCONTPLAY_STATE_QUERYING_PLAYBACK_URL,  /* Create RCM job and move to ALLOCATING RESOURCES  */
#endif
    ABRCONTPLAY_STATE_XCONN_CONFIGURING,           /* Request panel to configure xconnection and move to wait for core callback */
    ABRCONTPLAY_STATE_XCONN_REQUESTING_RUN,          /* After panel configuration is success proceed to panel run and wait for panel run callback */
    ABRCONTPLAY_STATE_XCONN_RUNNING,               /* Received callback for RUN request and entered in to RUN state */
    ABRCONTPLAY_STATE_FATAL,                 /* Received some error from core (irrecoverable) */
    ABRCONTPLAY_STATE_XCONN_STOPPING,              /* Stop request received ask core to stop the xconnection */
    ABRCONTPLAY_STATE_XCONN_DESTROYING,             /* Stop completed ask core to free the xconnection */
} E_ABRCONTPLAY_STATES;

typedef enum E_ABRCONTPLAY_MSG_TYPE_ {
    E_ABRCONTPLAY_MSG_TYPE_FSM       = E_PSC_NOTIFIY_INTERNAL_ABRCONTPLAY_MODULE_RANGE_START,   /* message containing FSM input */
    E_ABRCONTPLAY_MSG_TYPE_PRMC_RESP = E_PSC_NOTIFIY_INTERNAL_ABRCONTPLAY_MODULE_RANGE_START + 1
} E_ABRCONTPLAY_MSG_TYPE;

#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
typedef struct SESSION_PRMC_RESP_
{
    XUCHAR                        content_url[MAX_URI_LEN];
    PRMC_API_REQUEST_HANDLE       prmc_request_handle;
    XSTATUS                       prmc_resp_status;
    UBYTE                         *drm_token;
    UBYTE                         assetid[MAX_ASSET_ID_LEN];
    UBYTE                         content_type[MAX_CONTENT_TYPE_LEN];
} SESSION_PRMC_RESP;
#endif

/* anr play session params*/
typedef struct ABRCONTPLAY_SESSION_{
    ABRCONTPLAY_SESSION_ID  session_id;             /* local id of the current playback session */
    XBOOL                   is_in_use;                /* Whether the module is active or not */
    ABRCONT_SESSION_TYPE    session_type;       /* session type Ex. vod, live, cDVR playback etc.*/
    /* internal data */
    XUCHAR                  content_url[MAX_URI_LEN]; /* source url of the content to be played back*/
    XULONG                  offer_id;
    XUCHAR                  content_id[MAX_CONENTID_STRING_SIZE];
    XUCHAR                  content_id_len;                 /* length of the content id not more than 64 bytes */
    XLOCATOR                src_loc;                    /* abr content source locator*/
    XLOCATOR                dest_loc;                   /* ABRVOD/live Play destination */
    XCONNID                 conn_id;                 /* xconn type */
    XCONNECTION             xcon;                   /* Xconnection on which the item is playing */
    XRECORD_REASON          last_xcon_reason;       /* Status: reason for (last) stop/error/warning. */
    XSTOP_MODE              stop_mode;              /* Selection: stop mode (freeze/black/default) */
    LONG                    unique_id;              /* Unique ID passed by uplayer */
    XHANDLE                 fsm_handle;                        /* Handle of the state machine that manages VOD/live Play */
    XUSHORT                 drm_flags;
    XBOOL                   isCatchUp;
    XBOOL                   isStopRequested;
    XULONG                  delivery_type;
    LONG                    stop_error;             /* reason set by uplayer while stopping the session*/
    PLAYER_ERROR_REASON     player_reason;          /* xcon error set by pvr*/
    XLONG                   position_in_ms;         /* initial position uplayer requested to start the session with */
    XLONG                   speed;                  /* initial speed uplayer requested to start the session with */
    PLAYER_OFFSET           origin;                 /* initial origin for the play position which uplayer requested to start the session with */
    XULONG                  context_id;
    union {
        ABR_VOD_CONFIG_PARAM abrcont_vod_xcon_info;
        ABR_LIVE_PARAM       abrcont_live_xcon_info;
    }abrcont_xcon_info;
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
    PRMC_API_REQUEST_HANDLE prmc_request_handle;
#endif
    XBOOL                   isStopUnWanted; /*on getting E_PSC_EVENT_XCON_ABRCONTPLAY_ERROR only XCconn release is required*/

} ABRCONTPLAY_SESSION;

static XBOOL               is_plugin_initialized = XFALSE;
static ABRCONTPLAY_SESSION Abrcontplayingsession[ABRCONTPLAY_MAX_SESSIONS]; /* ABRCONT PLAYBACK sessions */

#ifdef FEATURE_EMD_SUPPORT
static sqlite3_stmt *g_stmt_get_service_info   = NULL;
static sqlite3      *g_service_db_handle       = NULL;
#endif

/******************************************************************************\
  \Function prototypes
\******************************************************************************/
extern STATUS DBUTIL_GetCMDCServiceID(SERVICE_REF *serv_ref, UBYTE *cmdc_serv_id);
PRVFUNC STATUS AbrcontPlayStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* player_handle);
PRVFUNC STATUS AbrcontPlayStop ( _in_ PLAYER_SESSION_HANDLE player_handle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error);
PRVFUNC STATUS AbrcontSetSpeed( PLAYER_SESSION_HANDLE player_handle, LONG speed );
PRVFUNC STATUS AbrcontSetPosition( PLAYER_SESSION_HANDLE player_handle, PLAYER_OFFSET offset, LONG position );
PRVFUNC STATUS AbrcontSetConfig( PLAYER_SESSION_HANDLE player_handle, PLAYER_CONFIG_PARAM *config_param );
PRVFUNC STATUS AbrcontGetSpeed( PLAYER_SESSION_HANDLE player_handle, LONG *speed);
PRVFUNC STATUS AbrcontGetDuration( PLAYER_SESSION_HANDLE player_handle, LONG *duration);
PRVFUNC STATUS AbrcontGetPosition( PLAYER_SESSION_HANDLE player_handle, PLAYER_OFFSET origin, LONG *position);
PRVFUNC STATUS AbrcontGetConfig( PLAYER_SESSION_HANDLE player_handle, PLAYER_CONFIG_PARAM *pconfig_param);
PRVFUNC STATUS AbrcontExcCmd( PLAYER_SESSION_HANDLE player_handle, PLAYER_COMMAND cmd, void *cmd_data);
PRVFUNC STATUS AbrcontPlayStartNew(_in_ PLUGIN_SESSION_START_PARAM* st_param, ABRCONTPLAY_SESSION *this);
PRVFUNC STATUS AbrcontPlayConvXstatToPlayerStat(XSTATUS Xstat);
PRVFUNC STATUS  AbrcontGetCatalogId(UBYTE  *catalogue_id);
PRVFUNC STATUS AbrcontGetSessionFromUhandle(PLAYER_SESSION_HANDLE session_handle, ABRCONTPLAY_SESSION  **this);
PRVFUNC XSTATUS AbrcontPlayAllocateNew (_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ ABRCONTPLAY_SESSION **ppnew_abrcontplaying_session, _out_ XBOOL *pis_new );
PRVFUNC XSTATUS AbrcontPlayFree(_in_ ABRCONTPLAY_SESSION * this);
PRVFUNC void AbrcontResetSessionParams(_in_ ABRCONTPLAY_SESSION * this);
PRVFUNC XSTATUS AbrcontPlayHandleXconnChanged(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA *pEventData);
PRVFUNC XSTATUS AbrcontPlaySendMessage(_in_  XMSG *pMsg);
PRVFUNC XSTATUS AbrcontGetFSMState( _in_ ABRCONTPLAY_SESSION *this, _out_ E_ABRCONTPLAY_STATES *pInternal_ABRcont_state);
PRVFUNC XSTATUS AbrcontPlayFSMInput(ABRCONTPLAY_SESSION *this, E_ABRCONTPLAY_EVT_TYPE fsm_input, XBOOL is_async);
PRVFUNC void AbrcontPlayLock(void);
PRVFUNC void AbrcontPlayUnlock(void);
PRVFUNC void AbrcontConfigureConnection (ABRCONTPLAY_SESSION *this);
PRVFUNC void AbrcontRunConnection (ABRCONTPLAY_SESSION *this);
PRVFUNC void AbrcontHandleRunning (ABRCONTPLAY_SESSION *this);
PRVFUNC void AbrcontHandlePlayRecovery (ABRCONTPLAY_SESSION *this);
PRVFUNC void AbrcontHandleErrorInRun (ABRCONTPLAY_SESSION *this);
PRVFUNC void AbrcontHandleErrorOnConfiguring  (ABRCONTPLAY_SESSION *this);
PRVFUNC void AbrcontHandleStopRequest (ABRCONTPLAY_SESSION *this);
PRVFUNC void AbrcontReleaseConnection (ABRCONTPLAY_SESSION *this);
PRVFUNC void AbrcontCleanUp (ABRCONTPLAY_SESSION *this);

#ifdef FEATURE_EMD_SUPPORT
static STATUS AbrContGetServiceInfo(SERVICE_REF *serv_ref, UBYTE *cmdc_serv_id, BOOLEAN *is_drm_protected);
#endif

#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
PRVFUNC STATUS AbrcontVODRequest(ABRCONTPLAY_SESSION *this);
PRVFUNC STATUS AbrcontOTTLiveRequest(PRMC_API_REQUEST_HANDLE *prmc_request_handle, XUCHAR *content_id);
PRVFUNC STATUS AbrcontDestroyPrmRequestHandle(ABRCONTPLAY_SESSION *this);
PRVFUNC XSTATUS AbrcontPrmcReq(ABRCONTPLAY_SESSION *this);
PRVFUNC void AbrcontHandlePrmError(ABRCONTPLAY_SESSION *this);
PRVFUNC XSTATUS AbrcontHandlePrmcResp(_in_ XMSG *msg);
PRVFUNC PRMC_API_STATUS AbrcontPrmcResponseCallback(PRMC_API_RESPONSE *client_response);
extern int hfecm_base64_decode(UBYTE *out, const UBYTE *in, int out_size);
#endif


/* File name */
XDEBUG_DEFINE_FILE("AbrcontPlay", PVR)

static FSM_ENTRY AbrcontplayEntries[] = {
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
    E( ABRCONTPLAY_STATE_NONE,
       E_ABRCONTPLAY_SEND_PRMC_REQ,
       ABRCONTPLAY_STATE_QUERYING_PLAYBACK_URL,
       (FSM_ACTION)AbrcontPrmcReq ),

    E( ABRCONTPLAY_STATE_QUERYING_PLAYBACK_URL,
       E_ABRCONTPLAY_CONFIGURE_XCONN,
       ABRCONTPLAY_STATE_XCONN_CONFIGURING,
       (FSM_ACTION) AbrcontConfigureConnection ),

    E( ABRCONTPLAY_STATE_QUERYING_PLAYBACK_URL,
       E_ABRCONTPLAY_STOP_SESSION,
       ABRCONTPLAY_STATE_NONE,
       (FSM_ACTION) AbrcontHandleStopRequest ),

    E( ABRCONTPLAY_STATE_QUERYING_PLAYBACK_URL,
       E_ABRCONTPLAY_PRM_ERROR,
       ABRCONTPLAY_STATE_FATAL,
       (FSM_ACTION) AbrcontHandlePrmError ),
#else
    E(  ABRCONTPLAY_STATE_NONE,
        E_ABRCONTPLAY_CONFIGURE_XCONN,
        ABRCONTPLAY_STATE_XCONN_CONFIGURING,
        (FSM_ACTION) AbrcontConfigureConnection ),
#endif

    E(  ABRCONTPLAY_STATE_XCONN_CONFIGURING,
        E_ABRCONTPLAY_XCONN_CONFIGURED,
        ABRCONTPLAY_STATE_XCONN_REQUESTING_RUN,
        (FSM_ACTION) AbrcontRunConnection ),

    E(  ABRCONTPLAY_STATE_XCONN_CONFIGURING,
        E_ABRCONTPLAY_STOP_SESSION,
        ABRCONTPLAY_STATE_XCONN_STOPPING,
        (FSM_ACTION) AbrcontHandleStopRequest ),

    E(  ABRCONTPLAY_STATE_XCONN_CONFIGURING,
        E_ABRCONTPLAY_XCONN_ERROR,
        ABRCONTPLAY_STATE_FATAL,
        (FSM_ACTION) AbrcontHandleErrorOnConfiguring ),

    E(  ABRCONTPLAY_STATE_XCONN_REQUESTING_RUN,
        E_ABRCONTPLAY_XCONN_RUNNING,
        ABRCONTPLAY_STATE_XCONN_RUNNING,
        (FSM_ACTION) AbrcontHandleRunning   ),

    E(  ABRCONTPLAY_STATE_XCONN_REQUESTING_RUN,
        E_ABRCONTPLAY_STOP_SESSION,
        ABRCONTPLAY_STATE_XCONN_STOPPING,
        (FSM_ACTION) AbrcontHandleStopRequest ),

    E(  ABRCONTPLAY_STATE_XCONN_REQUESTING_RUN,
        E_ABRCONTPLAY_XCONN_ERROR,
        ABRCONTPLAY_STATE_FATAL,
        (FSM_ACTION) AbrcontHandleErrorInRun ),
     /* Below two states happens when there is signal unlock happens and XCONN
        state moves from running to configured. On signal lock again XCONN
        moves to running */
     E(  ABRCONTPLAY_STATE_XCONN_RUNNING,
        E_ABRCONTPLAY_XCONN_CONFIGURED,
        ABRCONTPLAY_STATE_XCONN_RUNNING,
        (FSM_ACTION) XNULL ),

    E(  ABRCONTPLAY_STATE_XCONN_RUNNING,
        E_ABRCONTPLAY_XCONN_RUNNING,
        ABRCONTPLAY_STATE_XCONN_RUNNING,
        (FSM_ACTION) AbrcontHandlePlayRecovery ),

    E(  ABRCONTPLAY_STATE_XCONN_RUNNING,
        E_ABRCONTPLAY_STOP_SESSION,
        ABRCONTPLAY_STATE_XCONN_STOPPING,
        (FSM_ACTION) AbrcontHandleStopRequest ),

    E(  ABRCONTPLAY_STATE_XCONN_RUNNING,
        E_ABRCONTPLAY_XCONN_ERROR,
        ABRCONTPLAY_STATE_FATAL,
        (FSM_ACTION) AbrcontHandleErrorInRun ),

    E(  ABRCONTPLAY_STATE_XCONN_STOPPING,
        E_ABRCONTPLAY_XCONN_STOPPED,
        ABRCONTPLAY_STATE_XCONN_DESTROYING,
        (FSM_ACTION) AbrcontReleaseConnection ),

    E(  ABRCONTPLAY_STATE_XCONN_STOPPING,
        E_ABRCONTPLAY_XCONN_ERROR,
        ABRCONTPLAY_STATE_XCONN_DESTROYING,
        (FSM_ACTION) AbrcontReleaseConnection ),

    E(  ABRCONTPLAY_STATE_FATAL,
        E_ABRCONTPLAY_STOP_SESSION,
        ABRCONTPLAY_STATE_XCONN_STOPPING,
        (FSM_ACTION) AbrcontHandleStopRequest ),

    E(  ABRCONTPLAY_STATE_XCONN_DESTROYING,
        E_ABRCONTPLAY_XCONN_DESTROYED,
        ABRCONTPLAY_STATE_NONE,
        (FSM_ACTION) AbrcontCleanUp ),

    E(  ABRCONTPLAY_STATE_XCONN_DESTROYING,
        E_ABRCONTPLAY_XCONN_ERROR,
        ABRCONTPLAY_STATE_NONE,
        (FSM_ACTION) AbrcontCleanUp ),
};

/******************************************************************************\
  \Function definitions
\******************************************************************************/

/*===========================================================================*/
/* plug-in module initialization and registration with uplayer .
    called as part of PVR_EnterMode
    System should be in LIVE mode with PVR or PDL mode enabled */
/*===========================================================================*/

PUBFUNC XSTATUS ABRCONT_Init(void)
{
    XDEBUG_DEFINE_FUNC("ABRCONTPLAY_Init")
    XSTATUS                 stat = X_OK;
#ifdef  FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
    PRMC_API_STATUS         prmc_stat;
#endif
    FSM_INIT                init;
    int                     loop_count;
    PLAYER_PLUGIN_PARAMS    player_param = {NULL};
    XCHAR    name_str[20] = "";

    if( is_plugin_initialized == XFALSE )
    {
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
        prmc_stat = PRMC_API_Init();
        if(prmc_stat != PRMC_API_STATUS_OK)
        {
            stat = XSTATUS_ERROR;
            XDEBUG_ERROR_1(0u,"PRM API Init failed with error: %d", prmc_stat);
            return stat;
        }
#endif

        /*callback functions for uplayer*/
        player_param.fp_player_start       = AbrcontPlayStart;
        player_param.fp_player_stop        = AbrcontPlayStop;
        player_param.fp_player_setspeed    = AbrcontSetSpeed;
        player_param.fp_player_setposition = AbrcontSetPosition;
        player_param.fp_player_setconfig   = AbrcontSetConfig;
        player_param.fp_player_getspeed    = AbrcontGetSpeed;
        player_param.fp_player_getconfig   = AbrcontGetConfig;
        player_param.fp_player_execute_cmd = AbrcontExcCmd;
        player_param.fp_player_getpositionEx = AbrcontGetPosition;
        player_param.fp_player_getduration = AbrcontGetDuration;

        /*register the plugin with uplayer*/
        stat = (XSTATUS)PLAYER_RegisterPlugin(PLAYER_SESSION_TYPE_ABRCONTENT, &player_param);

        if(stat == X_OK)
        {
            /* Initialize the entire abr vod/live play session instances to null values. */
            memset(Abrcontplayingsession, 0, sizeof(ABRCONTPLAY_SESSION) * ABRCONTPLAY_MAX_SESSIONS );
            /*Set the common parts of the FSM Initialization for all abr vod/live play sessions*/
            memset(&init, 0, sizeof(FSM_INIT));

            init.num_entries = XELEMENTS(AbrcontplayEntries);
            init.entries     = AbrcontplayEntries ;
            strcpy((char *)init.name, "ABRCONTPLAY_FSM" );
            for (loop_count = 0; loop_count < ABRCONTPLAY_MAX_SESSIONS; loop_count++)
            {
                init.data = (void *)( &(Abrcontplayingsession[loop_count]));
                Abrcontplayingsession[loop_count].fsm_handle = FSM_Init(&init);
                Abrcontplayingsession[loop_count].session_id = loop_count;
                sprintf ((char *)name_str, "AbrcontPlay: %lu", Abrcontplayingsession[loop_count].session_id);
                FSM_SetName (Abrcontplayingsession[loop_count].fsm_handle, name_str);
            }
            is_plugin_initialized = XTRUE;
        }
        else
        {
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
            prmc_stat = PRMC_API_Terminate();
            if(prmc_stat != PRMC_API_STATUS_OK)
            {
                stat = XSTATUS_ERROR;
                XDEBUG_ERROR_1(0u,"PRM API Terminate failed with error: %d", prmc_stat);
            }
#endif
        }
        XDEBUG_LOW_REPORT_2 (0u, "ModuleInitialized:%d stat:%d", is_plugin_initialized, stat );
    }
    else
    {
        XDEBUG_ERROR_0(0u,"ABR VOD/CONT PLAY module is already initialized");
        stat = XSTATUS_OK;
    }
    XDEBUG_HIGH_REPORT_1(0u,": End Stat:%d", stat);
    return stat;
}

/*===========================================================================*/
/* Called when pvr is terminated.
     Unregisters with uplayer and resets the session fsm    */
/*===========================================================================*/

PUBFUNC XSTATUS ABRCONT_Term(XBOOL is_term)
{
    XDEBUG_DEFINE_FUNC("ABRCONTPLAY_Term")

    XSTATUS          stat = X_OK;
    XULONG           ticks_per_tenth_sec = 0;
    XBOOL            pending_stop = XTRUE;
    ULONG            stop_reason = PLAYER_ERROR_REASON_USER_REQUESTED;
    USHORT           loop_count;
#ifdef  FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
    PRMC_API_STATUS  prmc_stat;
#endif

    XDEBUG_ERROR_0(0u,"Entering ABRCONT_Term");

    if( is_plugin_initialized == XTRUE)
    {
        ticks_per_tenth_sec = X_NDS_OS_Time_Tick_Per_Sec() / 10;
        while (pending_stop == XTRUE)
        {
            pending_stop = XFALSE;
            for (loop_count = 0 ; loop_count < ABRCONTPLAY_MAX_SESSIONS; loop_count++)
            {
                if(Abrcontplayingsession[loop_count].is_in_use)
                {
                    pending_stop = XTRUE;
                    AbrcontPlayStop((PLAYER_SESSION_HANDLE)&Abrcontplayingsession[loop_count], PLAYER_STOP_MODE_DEFAULT, stop_reason);
                    XDEBUG_LOW_REPORT_1(0u,"Stopping Abrcontent play session = %d ", &Abrcontplayingsession[loop_count]);
                }
            }
            if(pending_stop == XTRUE)
            {
                X_NDS_OS_Time_Delay(ticks_per_tenth_sec);
            }
        }

        if(is_term == XTRUE)
        {
            /* unregister the plugin from unified player */
            stat = (XSTATUS)PLAYER_UnRegisterPlugin(PLAYER_SESSION_TYPE_ABRCONTENT);

            /* clear finite state machines for all abrvod/live play sessions*/
            for(loop_count = 0; loop_count < ABRCONTPLAY_MAX_SESSIONS; loop_count++ )
            {
                if( 0 != Abrcontplayingsession[loop_count].fsm_handle){
                    FSM_Term( Abrcontplayingsession[loop_count].fsm_handle);
                    Abrcontplayingsession[loop_count].fsm_handle = 0;
                }
            }
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
            prmc_stat = PRMC_API_Terminate();
            if(prmc_stat != PRMC_API_STATUS_OK)
            {
                stat = XSTATUS_ERROR;
                XDEBUG_ERROR_1(0u,"PRM API Terminate failed with error: %d", prmc_stat);
            }
#endif
            if(stat == X_OK)
            {
                is_plugin_initialized = XFALSE;
            }
        }
        XDEBUG_LOW_REPORT_1(0u,"abrvod/live play module is terminated with status =   %d",stat);
    }
    else {
        XDEBUG_ERROR_0(0u,"Module is already terminated");
    }
    return stat;
}


/*===========================================================================*/
/*receives notification on xconn changes and passes the msg to plug-in handler
    parameters:
        event - meg type
        pEventData - msg information */
/*===========================================================================*/
PUBFUNC XSTATUS AbrcontNotify(_in_  E_PSC_EVENT event, _in_  PSC_EVENT_DATA * pevent_data)
{
    XDEBUG_DEFINE_FUNC("AbrcontNotify")

    XSTATUS stat = X_OK;

    AbrcontPlayLock();

    /* Pass notification to the appropriate function according to type of change */
    switch (event)
    {
        case  E_PSC_EVENT_XCON_ABRCONTPLAY_CREATED:
        case  E_PSC_EVENT_XCON_ABRCONTPLAY_DESTROYED:
        case  E_PSC_EVENT_XCON_ABRCONTPLAY_START:
        case  E_PSC_EVENT_XCON_ABRCONTPLAY_STOPPED:
        case  E_PSC_EVENT_XCON_ABRCONTPLAY_WARNING:
        case  E_PSC_EVENT_XCON_ABRCONTPLAY_ERROR:
        case  E_PSC_EVENT_XCON_ABRCONTPLAY_BOF:
        case  E_PSC_EVENT_XCON_ABRCONTPLAY_EOF:
        case  E_PSC_EVENT_XCON_ABRCONTPLAY_POSITION_CHANGED:
        case  E_PSC_EVENT_XCON_ABRCONTPLAY_SPEED_CHANGED:
        case  E_PSC_EVENT_XCON_ABRCONTPLAY_SERVER_BUFFER_DEPTH_EXPIRED:
        case  E_PSC_EVENT_XCON_ABRCONTPLAY_BUFFER_UNDERFLOW:
        case  E_PSC_EVENT_XCON_ABRCONTPLAY_BUFFER_UNDERFLOW_RECOVERED:
            stat = AbrcontPlayHandleXconnChanged(event, pevent_data);
            break;
        default:
            XDEBUG_WARNING_1(0u," Invalid event received %d", event);
            break;
    } /* switch */

    AbrcontPlayUnlock();
    return stat;
}


/*===========================================================================*/
/* Starts abr session for vod/ live/cDVR/ catchup tv
    parameters:
        st_param - session params from uplayer
        player_handle   - abr session handle to be returned to uplayer for future reference */
/*===========================================================================*/

PRVFUNC STATUS AbrcontPlayStart (PLUGIN_SESSION_START_PARAM* st_param, PLAYER_SESSION_HANDLE* player_handle)
{
    XDEBUG_DEFINE_FUNC("ABRCONTPLAY_Start")

    XSTATUS                 stat = X_ERROR;
    ABRCONTPLAY_SESSION     *abr_session_info = XNULL; /* the Abrvod/live playback session object */
    XBOOL                   is_new = XFALSE; /* whether this is a new playabck or not */

    if((st_param == NULL) || (player_handle == NULL))
    {
        return AbrcontPlayConvXstatToPlayerStat(ABRCONTPLAY_ERR_BAD_PARAM);
    }
    AbrcontPlayLock();

    stat = AbrcontPlayAllocateNew(st_param, &abr_session_info, &is_new);
    if (stat == X_OK)
    {
        *player_handle = (PLAYER_SESSION_HANDLE)abr_session_info;
    }
    XDEBUG_LOW_REPORT_3(0u,"is_new: %d, session_id:%lu, stat: %d\n",is_new,*player_handle,stat);

    /* start the playback */
    if(is_new == XTRUE)
    {
        stat = AbrcontPlayStartNew(st_param, abr_session_info);

        if((stat != XSTATUS_OK) && (stat != XSTATUS_ASYNCHRONOUS))
        {
            AbrcontPlayFree(abr_session_info);
            *player_handle = PLAYER_SESSION_HANDLE_INVALID;
        }
    }
    else
    {
        XDEBUG_LOW_REPORT_0 (0u, "ERROR: Abrvod/live play is already running" );
        stat = ABRCONTPLAY_ERR_ALREADY_RUNNING;
    }

    AbrcontPlayUnlock();
    return AbrcontPlayConvXstatToPlayerStat(stat);
}

/*===========================================================================*/
/* updates the abr play session with received start params and calls prmc request builder
    parameters:
        st_param - session params from uplayer
        this        -  abr play session handler    */
/*===========================================================================*/

PRVFUNC STATUS AbrcontPlayStartNew(_in_ PLUGIN_SESSION_START_PARAM* st_param, ABRCONTPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("AbrcontPlayStartNew")

    XSTATUS             stat = X_OK;
    CU_CONTENT_TYPE     c_type;
    STATUS              cu_error_status;
    CU_CONTENT_SOURCE   content_source = CU_CONTENT_SOURCE_INVALID;

    cu_error_status = CU_GetContentType(st_param->content_id, &c_type);
    if(cu_error_status == X_OK)
    {
        this->unique_id         = st_param->unique_id;
        this->speed             = st_param->start_param.abrcontent.speed;
        this->origin            = st_param->start_param.abrcontent.offset;
        this->position_in_ms    = st_param->start_param.abrcontent.position_in_ms;
        this->context_id        = st_param->context_id;
        this->isCatchUp         = st_param->start_param.abrcontent.isCatchUp;
        this->isStopRequested   = XFALSE;
        this->isStopUnWanted = XFALSE;
        strncpy(((char *)this->content_id),((char *)st_param->content_id),MAX_CONENTID_STRING_SIZE);
        this->content_id[MAX_CONENTID_STRING_SIZE - 1] = '\0';
        cu_error_status         = CU_GetContentSource(this->content_id, &content_source);

        if (c_type == CU_CONTENT_TYPE_SERVICE)
        {
            this->session_type = ABRCONT_SESSION_TYPE_OTTLIVE;
        }
        else if (c_type == CU_CONTENT_TYPE_VOD)
        {
            this->session_type = ABRCONT_SESSION_TYPE_VOD;
            this->offer_id     = st_param->start_param.abrcontent.offer_id;
        }
        else if((c_type == CU_CONTENT_TYPE_PVR) && (content_source == CU_CONTENT_SOURCE_PPS))
        {
            this->session_type = ABRCONT_SESSION_TYPE_VOD;
        }
        else
        {
            stat = X_ERROR;
        }
        if(stat == X_OK)
        {
              if((this->session_type == ABRCONT_SESSION_TYPE_VOD) && (strlen((char*)st_param->start_param.abrcontent.content_url) > 0))
              {
                    strncpy(((char *)this->content_url),((char *)st_param->start_param.abrcontent.content_url), MAX_URI_LEN);
                    this->content_url[MAX_URI_LEN - 1] = '\0';
              }
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
              /* Send prm request to get the content url, if ABR session management enabled */
              stat = AbrcontPlayFSMInput(this, E_ABRCONTPLAY_SEND_PRMC_REQ, XTRUE);
#else
              stat = AbrcontPlayFSMInput(this, E_ABRCONTPLAY_CONFIGURE_XCONN, XTRUE);
#endif /*FEATURE_ENABLE_ABR_SESSION_MANAGEMENT*/
              if(stat == X_OK)
              {
                  stat =  XSTATUS_ASYNCHRONOUS;
              }
        }
    }
    else /* HLS Clear Content Path*/
    {
        this->unique_id         = st_param->unique_id;
        this->speed             = st_param->start_param.abrcontent.speed;
        this->origin            = st_param->start_param.abrcontent.offset;
        this->position_in_ms    = st_param->start_param.abrcontent.position_in_ms;
        this->context_id        = st_param->context_id;
        this->isStopRequested   = XFALSE;
        this->session_type = ABRCONT_SESSION_TYPE_VOD;
        this->content_id[0] = '\0';

        if(st_param->start_param.abrcontent.content_url[0] != '\0')
        {
            strncpy(((char *)this->content_url),((char *)st_param->start_param.abrcontent.content_url), MAX_URI_LEN);
            this->content_url[MAX_URI_LEN - 1] = '\0';
        }
        XDEBUG_LOW_REPORT_1 (0u, "content_url %s", (char *)this->content_url);
        stat = AbrcontPlayFSMInput(this, E_ABRCONTPLAY_CONFIGURE_XCONN, XTRUE);
        if(stat != X_OK)
        {
            XDEBUG_LOW_REPORT_0 (0u, "X_ERROR");
            stat = X_ERROR;
        }
    }
    return stat;
}

/*===========================================================================*/
/*registered call back function to provide session config details
   parameters:
    player_handle - abr play session handle
    pconfig_params - config details returned */
/*===========================================================================*/
PRVFUNC STATUS AbrcontGetConfig( PLAYER_SESSION_HANDLE session_handle, PLAYER_CONFIG_PARAM *pconfig_param)
{
    XDEBUG_DEFINE_FUNC("AbrcontGetConfig")

    XSTATUS                 stat            = X_OK;
    PLAYER_XCON_INFO        *abr_xconn_info = NULL;
    ABRCONTPLAY_SESSION     *this           = XNULL;
    E_ABRCONTPLAY_STATES    internal_ABRcont_state = ABRCONTPLAY_STATE_NONE;

    if((pconfig_param == NULL) || (session_handle == PLAYER_SESSION_HANDLE_INVALID) ||(pconfig_param->plugin_config_param == NULL))
    {
        return AbrcontPlayConvXstatToPlayerStat(ABRCONTPLAY_ERR_BAD_PARAM);
    }
    abr_xconn_info = (PLAYER_XCON_INFO*)(pconfig_param->plugin_config_param);
    AbrcontPlayLock();

    stat = AbrcontGetSessionFromUhandle(session_handle, &this);
    if(this != NULL)
    {
        abr_xconn_info->conn = this->xcon;

        stat = AbrcontGetFSMState (this, &internal_ABRcont_state);
        switch (internal_ABRcont_state)
        {
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
           case ABRCONTPLAY_STATE_QUERYING_PLAYBACK_URL:
#endif
           case ABRCONTPLAY_STATE_XCONN_CONFIGURING:
           case ABRCONTPLAY_STATE_XCONN_REQUESTING_RUN:
               abr_xconn_info->stream_status = XPVR_XCON_STATUS_CONFIG_ONLY;
               break;
           case ABRCONTPLAY_STATE_XCONN_RUNNING:
               abr_xconn_info->stream_status = XPVR_XCON_STATUS_ACTIVE;
               break;
           default:
               abr_xconn_info->stream_status = XPVR_XCON_STATUS_UNDEFINED;
               break;
        }
        switch(this->session_type)
        {
            case ABRCONT_SESSION_TYPE_OTTLIVE:
                abr_xconn_info->con_type = XPVR_XCON_TYPE_LIVE;
                break;
            case ABRCONT_SESSION_TYPE_VOD:
                abr_xconn_info->con_type = XPVR_XCON_TYPE_VOD_PLAY;
                break;
            default:
                abr_xconn_info->con_type = XPVR_XCON_TYPE_UNDEFINED;
                break;
        }
    }

    AbrcontPlayUnlock();
    return AbrcontPlayConvXstatToPlayerStat(stat);
}

/*===========================================================================*/
/* retrieves Abrcontent session pointer from uplayer session handle
   parameters:
    session_handle  = session handle received from uplayer
    *this = out param to hold session ptr */
/*===========================================================================*/
PRVFUNC STATUS AbrcontGetSessionFromUhandle(PLAYER_SESSION_HANDLE session_handle, ABRCONTPLAY_SESSION  **this)
{
    XDEBUG_DEFINE_FUNC("AbrcontGetSessionFromUhandle")

    XSTATUS    stat       = X_OK;
    USHORT     loop_count = ABRCONTPLAY_MAX_SESSIONS;;

    if( session_handle != PLAYER_SESSION_HANDLE_INVALID )
    {
      for(loop_count = 0; loop_count < ABRCONTPLAY_MAX_SESSIONS; loop_count++)
        {
            if((session_handle == (PLAYER_SESSION_HANDLE)(&(Abrcontplayingsession[loop_count]))) && ((Abrcontplayingsession[loop_count].is_in_use) == XTRUE))
            {
                *this = &(Abrcontplayingsession[loop_count]);
                break;
            }
        }
    }
    if(loop_count == ABRCONTPLAY_MAX_SESSIONS)
    {
        stat = AbrcontPlayConvXstatToPlayerStat(ABRCONTPLAY_BAD_HANDLE);
    }
    return stat;
}

/*===========================================================================*/
/* checks existance of requried play session and if its a fresh request, allocates new play session slot if available
    parameters
        st_param - plug-in start params received from uplayer for session
        ppNew_Abrcontplaying_session - allocated sesion handle if available
        pIs_new - if this is a fresh request */
/*===========================================================================*/

PRVFUNC STATUS AbrcontPlayAllocateNew (_in_ PLUGIN_SESSION_START_PARAM* st_param, _out_ ABRCONTPLAY_SESSION **ppnew_abrcontplaying_session, _out_ XBOOL *pis_new )
{
    XDEBUG_DEFINE_FUNC("AbrcontPlayAllocateNew")

    XSTATUS  stat = X_OK;
    int      loop_count ;
    int      new_index = -1;  /* index of the new object */
    int      old_index = -1;  /* index of the old object (if found) */
    XBOOL    is_same = XFALSE;

    for (loop_count = 0; loop_count < ABRCONTPLAY_MAX_SESSIONS; loop_count++)
    {
        if (Abrcontplayingsession[loop_count].is_in_use == XFALSE)
        {
            if (new_index == -1)
            {
                new_index = loop_count;
            }
        }
        else
        {
            stat = XMW_LOCATOR_IsSame(&Abrcontplayingsession[loop_count].src_loc,
                                            (XLOCATOR *)st_param->start_param.abrcontent.pSrc,&is_same);
            if((stat == X_OK) && (is_same == XTRUE))
            {
              old_index = loop_count;
              break;
            }
        }
    }

    if (old_index == -1)
    {
        /* If there is no free slot for a new session return error. */
        if (new_index == -1)
        {
            stat = ABRCONTPLAY_ERR_MAX_SESSIONS_REACHED;
        }
        else
        {
            /* Allocate a new session and initialize its members */
            Abrcontplayingsession[new_index].is_in_use = XTRUE;
            *pis_new = XTRUE;
        }
    }
    else /* There was a match - return its index. */
    {
        *pis_new  = XFALSE;
        new_index = old_index;
    }

    XDEBUG_LOW_REPORT_4(0u,"new_index:%d old_index:%d Is_new:%d stat:%d", new_index, old_index, *pis_new, stat );

    if (stat == X_OK)
    {
        *ppnew_abrcontplaying_session = &(Abrcontplayingsession[new_index]);
    }
    return stat;
}

/*===========================================================================*/
/* registered callabck function to stop a playig session.
    parameters:
        player_handle - handle for the abr playing session to be stopped
        stop_mode - play back stop mode given by uplayer
        stop_error -
*/
/*===========================================================================*/
PRVFUNC STATUS AbrcontPlayStop ( _in_ PLAYER_SESSION_HANDLE player_handle,_in_ PLAYER_STOP_MODE stop_mode, _in_ ULONG stop_error)
{
    XDEBUG_DEFINE_FUNC("AbrcontPlayStop")

    XSTATUS                 stat = X_OK;
    ABRCONTPLAY_SESSION     *this = XNULL;   /* Abrvod/live play session object */
    XBOOL session_in_use = XFALSE;

    if((player_handle == PLAYER_SESSION_HANDLE_INVALID) && ((stop_mode >= PLAYER_STOP_MODE_DEFAULT) && (stop_mode <= PLAYER_STOP_MODE_BLACK) ))
    {
        return AbrcontPlayConvXstatToPlayerStat(ABRCONTPLAY_ERR_BAD_PARAM);
    }

    XDEBUG_LOW_REPORT_1(0u,"Enter with session handle %d\n",player_handle);

    AbrcontPlayLock();

    /* Fetch the associated Abrvod/live playback session object. */
    stat = AbrcontGetSessionFromUhandle(player_handle, &this);
    if(this == NULL)
    {
        AbrcontPlayUnlock();
        return stat;
    }

    session_in_use = this->is_in_use;
    if(session_in_use== XTRUE)
    {
        /*Set the stop_mode and stop_error*/
        this->stop_mode = stop_mode;
        this->stop_error = stop_error;
        this->isStopRequested = XTRUE;
        /* Issue the STOP message  asynchronously. */
        stat = AbrcontPlayFSMInput (this, E_ABRCONTPLAY_STOP_SESSION, XTRUE);
    }
    else
    {
        stat = ABRCONTPLAY_ERR_BAD_PARAM;
    }

    if((stat == X_OK) && (this->content_id[0] != '\0'))
    {
        stat =  XSTATUS_ASYNCHRONOUS;
    }

    AbrcontPlayUnlock();
    XDEBUG_LOW_REPORT_2(0u,"stopped Abrvod/live handle:%d, stat:%d \n", player_handle, stat);
    return AbrcontPlayConvXstatToPlayerStat(stat);
}

/*===========================================================================*/
/* configure xcon for teh given session
    parameters
        this - abr play session*/
/*===========================================================================*/
    PRVFUNC void AbrcontConfigureConnection (ABRCONTPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("AbrcontConfigureConnection")

    XSTATUS         stat = XSTATUS_ERROR;
    XBOOL           is_uplayer = XTRUE;
    MW_EVENT_REF    mw_event_ref; /*to convert service ref to xlocator*/
    XBOOL           valid_event_id = XFALSE;
    SERVICE_REF     serv_ref = {0}; /*to get service ref from content id*/

    if(this != NULL)
    {
        /* configure destination from given context_id */
        stat = XMW_LOCATOR_MakeContext(this->context_id, &(this->dest_loc));
    }

    if(stat == XSTATUS_OK )
    {
        if(this->session_type == ABRCONT_SESSION_TYPE_VOD)
        {
            strncpy(((char *)this->src_loc.type.file.file_name),((char *)this->content_url),MAX_URI_LEN);
            this->src_loc.type.file.file_name[MAX_URI_LEN - 1] = '\0';
            this->src_loc.type.file.tag   = XLOCATOR_TYPE_IP_PROGRAM_URI;
            this->conn_id                 = E_XCONNID_ABR_VOD_PLAY;
            stat = PANEL_AbrVodConfigure(this->conn_id, &(this->src_loc), &(this->dest_loc),this->speed,this->origin,
                                                    this->position_in_ms, is_uplayer, &(this->xcon));
            XDEBUG_LOW_REPORT_3 (0u, "this->connid:%d, stat:%d xcon:%d", this->conn_id, stat, this->xcon );
        }

        else if(this->session_type == ABRCONT_SESSION_TYPE_OTTLIVE)
        {
            stat =  CU_GetContentReference(this->content_id,CU_GET_REF_TYPE_SERVICE_REF,
                          &serv_ref,sizeof(serv_ref));
            if(stat == X_OK)
            {
                mw_event_ref.service_id          = serv_ref.service_id;
                mw_event_ref.transport_stream_id = serv_ref.transport_stream_id;
                mw_event_ref.original_network_id = serv_ref.original_network_id;
#ifdef ENABLE_LP64_SUPPORT
                mw_event_ref.event_id            = 0;
#else
                mw_event_ref.event_id            = (int)XNULL;
#endif
                stat = XMW_LOCATOR_MakeEvent( valid_event_id, mw_event_ref, &(this->src_loc));
            }

            if(stat == X_OK)
            {
                this->conn_id = E_XCONNID_OTT_ABR1_LIVE1;
                stat = PANEL_AbrLiveConfigure(this->conn_id, &(this->src_loc), &(this->dest_loc),
                                                    this->speed,this->origin, this->position_in_ms, is_uplayer, &(this->xcon));
                XDEBUG_LOW_REPORT_3 (0u, "this->connid:%d, stat:%d xcon:%d", this->conn_id, stat, this->xcon );
            }
        }
        else
        {
           XDEBUG_ERROR_1(0u," Unexpected session type [%d]", this->session_type);
        }
    }
    if((stat == XSTATUS_OK) || (stat == XSTATUS_ASYNCHRONOUS))
    {
        /* Need to wait until callback comes from core */
        XDEBUG_LOW_REPORT_0(0u, "wait until callback comes from core" );
    }
    else if(this != NULL)
    {
        this->xcon = XCONNECTION_INVALID;
        XDEBUG_LOW_REPORT_1 (0u, "Posting FATAL notification to unified player from Abrvod/live play session %d", this );
        stat = AbrcontPlayFSMInput (this, E_ABRCONTPLAY_XCONN_ERROR, XFALSE );
    }

}

/*===========================================================================*/
/*calls panel run for the session xcon
   parameters
        this - abr play session*/
/*===========================================================================*/
PRVFUNC void AbrcontRunConnection (ABRCONTPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("AbrcontRunConnection")

    XSTATUS     stat = X_OK;

    XDEBUG_ERROR_1(0u," Starting run connection for session id [%d]", this->session_id);
    stat = PANEL_AllowRun(this->xcon);

    if((stat == X_OK)||(stat == XSTATUS_ASYNCHRONOUS))
    {
        /* No handling is requried. Wait for core's callback for run request and stay in STARTING state */
        XDEBUG_LOW_REPORT_0 (0u, "CORE returns ASYNCHRONOUS. wait for xcon running notification");
    }
    else
    {
        XDEBUG_LOW_REPORT_0 (0u, "CORE returns ERROR. post ERROR to FSM ");
        stat = AbrcontPlayFSMInput (this, E_ABRCONTPLAY_XCONN_ERROR, XFALSE );
    }
}

/*===========================================================================*/

/*===========================================================================*/

PUBFUNC XSTATUS AbrcontPlayFSMInput(    _in_ ABRCONTPLAY_SESSION *this,
                                    _in_ E_ABRCONTPLAY_EVT_TYPE fsm_input,
                                    _in_ XBOOL is_async)
{
    XDEBUG_DEFINE_FUNC("AbrcontPlayFSMInput")

    XSTATUS stat = X_OK;
    XMSG    msg;     /* message to be sent in case of asynchronous handling */

    XDEBUG_LOW_REPORT_2(0u,"new FSM state: %d, is_async:%d\n", fsm_input, is_async);

    if (is_async == XTRUE)
    {
        /* send message to handle state transitions */
        msg.ABRCONTPLAY_MSG_TYPE = E_ABRCONTPLAY_MSG_TYPE_FSM;
        msg.ABRCONTPLAY_INSTANCE_HANDLE = (long)this;
        msg.ABRCONTPLAY_MSG_FSM_INPUT   = fsm_input;
        stat = AbrcontPlaySendMessage (&msg);
    }
    else
    {
        /* Process the input by the FSM immediately. */
        stat = FSM_Input( this->fsm_handle, (XUSHORT)fsm_input );
    }
    return stat;
}

/*===========================================================================*/
/*
  \Description: Releases an entry of ABRCONTPLAY_SESSION session.
  \Parameters:
        this - the entry to free.
    Returns: XSTATUS_OK if ok, other if error. */
/*===========================================================================*/
PRVFUNC XSTATUS AbrcontPlayFree(_in_ ABRCONTPLAY_SESSION * this)
{
    XDEBUG_DEFINE_FUNC("AbrcontPlayFree")

    XSTATUS stat = X_OK;

    if ((this != NULL) && (this->is_in_use))
    {
        switch (this->session_type)
        {
            case ABRCONT_SESSION_TYPE_VOD:
                if(this->abrcont_xcon_info.abrcont_vod_xcon_info.fcem.data != NULL)
                {
                    APIFree(this->abrcont_xcon_info.abrcont_vod_xcon_info.fcem.data);
                    this->abrcont_xcon_info.abrcont_vod_xcon_info.fcem.data = NULL;
                }

                if(this->abrcont_xcon_info.abrcont_vod_xcon_info.physical_content_id.physical_content_identifier != NULL)
                {
                    APIFree(this->abrcont_xcon_info.abrcont_vod_xcon_info.physical_content_id.physical_content_identifier);
                    this->abrcont_xcon_info.abrcont_vod_xcon_info.physical_content_id.physical_content_identifier = NULL;
                }
             break;
            case ABRCONT_SESSION_TYPE_OTTLIVE:
                if(this->abrcont_xcon_info.abrcont_live_xcon_info.fcem.data != NULL)
                {
                    APIFree(this->abrcont_xcon_info.abrcont_live_xcon_info.fcem.data);
                    this->abrcont_xcon_info.abrcont_live_xcon_info.fcem.data = NULL;
                }

                if(this->abrcont_xcon_info.abrcont_live_xcon_info.physical_content_id.physical_content_identifier != NULL)
                {
                    APIFree(this->abrcont_xcon_info.abrcont_live_xcon_info.physical_content_id.physical_content_identifier);
                    this->abrcont_xcon_info.abrcont_live_xcon_info.physical_content_id.physical_content_identifier = NULL;
                }
              break;
             default:
                XDEBUG_LOW_REPORT_0(0u,"Invalid Session Type ");
             break;
        }

        AbrcontResetSessionParams(this);
    }

    return stat;
}

/*===========================================================================*/
 /* Clears/Resets the Abrcontplay session variables */
/*===========================================================================*/
PRVFUNC void AbrcontResetSessionParams(_in_ ABRCONTPLAY_SESSION * this)
{
    if(this != NULL)
    {
        this->last_xcon_reason    = E_XREC_ERR_REASON_OK;
#ifdef ENABLE_LP64_SUPPORT
        this->stop_error          = 0;
        this->unique_id           = 0;
#else
        this->stop_error          = (int)XNULL;
        this->unique_id           = (int)XNULL;
#endif
        this->stop_mode           = XSTOP_MODE_DEFAULT;
        this->player_reason       = PLAYER_ERROR_REASON_OK;
        this->xcon                = XCONNECTION_INVALID;
        this->conn_id             = E_XCONNID_UNDEF;
        this->session_type        = ABRCONT_SESSION_TYPE_INVALID;
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
        this->prmc_request_handle = PRMC_API_INVALID_REQUEST_HANDLE;
#endif
        FSM_SetState(this ->fsm_handle, ABRCONTPLAY_STATE_NONE );
        memset(this->content_url, 0, sizeof(this->content_url));
        memset(&(this->src_loc), 0, sizeof(XLOCATOR));
        memset(&(this->dest_loc), 0, sizeof(XLOCATOR));
        memset(&(this->abrcont_xcon_info),0,sizeof(this->abrcont_xcon_info));
        this->is_in_use = XFALSE;
    }
}

/*===========================================================================*/
 /* simply notifies the uplayer thet the given session has started running */
/*===========================================================================*/
PRVFUNC void AbrcontHandleRunning (ABRCONTPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("AbrcontHandleRunning")

    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_RUNNING, 0);
}

PRVFUNC void AbrcontHandlePlayRecovery (ABRCONTPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("AbrcontHandlePlayRecovery")

    XDEBUG_LOW_REPORT_0 ( 0u, "Notifying PLAYER_ERROR_REASON_OK recovered to Uplayer" );
    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_NOTIFY_WARNING, PLAYER_ERROR_REASON_OK, 0);
}

/*===========================================================================*/
/* notifies uplayer on error in a running session*/
/*===========================================================================*/
PRVFUNC void AbrcontHandleErrorInRun (ABRCONTPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("AbrcontHandleErrorInRun")

    XSTATUS     stat = X_OK;

    XDEBUG_ERROR_2(0u,"Error in running xcon [%d] for abr cont session id [%d]", this->xcon, this->session_id);

    stat = PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, this->player_reason);
}

/*----------------------------------------------------------------------------*/
PRVFUNC void AbrcontHandleErrorOnConfiguring  (ABRCONTPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("AbrcontHandleErrorOnConfiguring")

    XSTATUS     stat = X_OK;

    XDEBUG_LOW_REPORT_1 (0u, "Posting FATAL notification to unified player from Abrcont session %d", this );

    stat = PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, this->player_reason);
}


/*===========================================================================*/
/* notifies uplayer on stopping a session and calls for xcon stop*/
/*===========================================================================*/

PRVFUNC void AbrcontHandleStopRequest (ABRCONTPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("AbrcontHandleStopRequest")

    XSTATUS     stat = X_OK;

#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
    stat = AbrcontDestroyPrmRequestHandle(this);
#endif
    XDEBUG_ERROR_2(0u,"Request received to stop session id [%d] with xcon [%d]", this->session_id, this->xcon);

    if (this->xcon != XCONNECTION_INVALID)
    {
        if(this->isStopUnWanted == XTRUE )
        {
            PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, this->stop_error);
            stat = AbrcontPlayFSMInput (this, E_ABRCONTPLAY_XCONN_STOPPED, XTRUE);
            this->isStopUnWanted = XFALSE;
        }
        else
        {
            stat = PANEL_AbrContStop(this->xcon, this->stop_mode, this->stop_error);
            XDEBUG_LOW_REPORT_1(0u,"xconnection stop request sent to panel. return stat [%d]", stat);
            if((stat == X_OK) || (stat == XSTATUS_ASYNCHRONOUS))
            {
                PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_STOPPING, this->stop_error);
            }
        }
    }
    else
    {
        AbrcontCleanUp(this);
    }
}

/*===========================================================================*/
/* releases a stopped xcon*/
/*===========================================================================*/
PRVFUNC void AbrcontReleaseConnection (ABRCONTPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("AbrcontReleaseConnection")

    XSTATUS     stat = X_OK;

    XDEBUG_ERROR_1(0u,"Releasing session id [%d]", this->session_id);

    if(this->xcon != XCONNECTION_INVALID)
    {
        stat = PANEL_AbrcontAllowRelease(this->xcon, this->stop_error);
        XDEBUG_LOW_REPORT_1(0u,"xconnection release request sent to panel. return stat [%d]", stat);
    }
    if(stat == X_ERROR)
    {
        stat = AbrcontPlayFSMInput (this, E_ABRCONTPLAY_XCONN_ERROR, XFALSE );
    }
}

/*===========================================================================*/
/* resets the given session params*/
/*===========================================================================*/

PRVFUNC void AbrcontCleanUp (ABRCONTPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("AbrcontCleanUp")

    XSTATUS stat = X_OK;

    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_NONE, this->stop_error);

    AbrcontPlayLock();
    stat = AbrcontPlayFree(this);
    AbrcontPlayUnlock();

}

/*===========================================================================*/
/*handles the xcon changes
   parameter:
    event - type of change occured to xcon
    pEventData - event detail */
/*===========================================================================*/
PRVFUNC XSTATUS AbrcontPlayHandleXconnChanged(_in_ E_PSC_EVENT event, _in_ PSC_EVENT_DATA *pEventData)
{
    XDEBUG_DEFINE_FUNC("AbrcontPlayHandleXconnChanged")

    XSTATUS                 stat = X_OK;
    UBYTE                   loop_counter = 0;
    ABRCONTPLAY_SESSION     *xcon_abrcontplay_session   = XNULL;

    XDEBUG_ERROR_0(0u,"Entering AbrcontPlayHandleXconnChanged");
    XDEBUG_LOW_REPORT_3(0u, "xcon: %d, event:%d, extra:%d,", pEventData -> xcon_data.xcon, event, pEventData -> xcon_data.extra);

    for (loop_counter = 0; loop_counter < ABRCONTPLAY_MAX_SESSIONS; loop_counter++)
    {
        /* If the Xconnection matches ... */
        if ((Abrcontplayingsession[loop_counter].is_in_use)&&
            (Abrcontplayingsession[loop_counter].xcon == pEventData ->xcon_data.xcon))
            {
            xcon_abrcontplay_session = &(Abrcontplayingsession[loop_counter]);
            XDEBUG_LOW_REPORT_1 (0u, "Abrvod/live playing session index %d received the event", loop_counter );

            switch (event)
                {
                case E_PSC_EVENT_XCON_ABRCONTPLAY_CREATED:
                    stat = AbrcontPlayFSMInput (xcon_abrcontplay_session, E_ABRCONTPLAY_XCONN_CONFIGURED, XTRUE);
                    break;

                case E_PSC_EVENT_XCON_ABRCONTPLAY_DESTROYED:
                    stat = AbrcontPlayFSMInput (xcon_abrcontplay_session, E_ABRCONTPLAY_XCONN_DESTROYED, XTRUE);
                    break;

                case E_PSC_EVENT_XCON_ABRCONTPLAY_START:
                    stat = AbrcontPlayFSMInput (xcon_abrcontplay_session, E_ABRCONTPLAY_XCONN_RUNNING, XTRUE);
                    break;

                case E_PSC_EVENT_XCON_ABRCONTPLAY_STOPPED:
                    stat = AbrcontPlayFSMInput (xcon_abrcontplay_session, E_ABRCONTPLAY_XCONN_STOPPED, XTRUE);
                    break;

                case E_PSC_EVENT_XCON_ABRCONTPLAY_WARNING:
                    if(((XCONN_CONNECT_RESULT)pEventData -> xcon_data.extra)== PLAYER_ERROR_REASON_TUNE_FAILED)
                    {
                        xcon_abrcontplay_session->player_reason = PLAYER_ERROR_REASON_IP_NETWORK_DOWN;
                        XDEBUG_LOW_REPORT_0 ( 0u, "Notifying PLAYER_ERROR_REASON_TUNE_FAILED error to Uplayer" );
                        PLAYER_Notify((PLAYER_SESSION_HANDLE)(&(Abrcontplayingsession[loop_counter])), Abrcontplayingsession[loop_counter].unique_id, PLAYER_EVENT_NOTIFY_WARNING, PLAYER_ERROR_REASON_IP_NETWORK_DOWN, 0 );
                    }
                    else
                    {
                        PLAYER_Notify((PLAYER_SESSION_HANDLE)(&(Abrcontplayingsession[loop_counter])), Abrcontplayingsession[loop_counter].unique_id, PLAYER_EVENT_NOTIFY_WARNING, (PLAYER_ERROR_REASON)pEventData -> xcon_data.extra, 0 );
                    }
                    break;

                case  E_PSC_EVENT_XCON_ABRCONTPLAY_SPEED_CHANGED:
                    PLAYER_Notify((PLAYER_SESSION_HANDLE)(&(Abrcontplayingsession[loop_counter])), Abrcontplayingsession[loop_counter].unique_id, PLAYER_EVENT_NOTIFY_PROGRESS, PLAYER_SPEED, pEventData -> xcon_data.extra);
                    break;

                case E_PSC_EVENT_XCON_ABRCONTPLAY_ERROR:
                    xcon_abrcontplay_session->player_reason = (PLAYER_ERROR_REASON)pEventData->xcon_data.extra;
                    xcon_abrcontplay_session->isStopUnWanted = XTRUE;
                    PLAYER_Notify((PLAYER_SESSION_HANDLE)(&(Abrcontplayingsession[loop_counter])), Abrcontplayingsession[loop_counter].unique_id, PLAYER_EVENT_NOTIFY_WARNING, (PLAYER_ERROR_REASON)pEventData -> xcon_data.extra, 0 );
                    stat = AbrcontPlayFSMInput (xcon_abrcontplay_session, E_ABRCONTPLAY_XCONN_ERROR, XTRUE);
                    break;

                case E_PSC_EVENT_XCON_ABRCONTPLAY_POSITION_CHANGED:
                    PLAYER_Notify((PLAYER_SESSION_HANDLE)(&(Abrcontplayingsession[loop_counter])), Abrcontplayingsession[loop_counter].unique_id, PLAYER_EVENT_NOTIFY_PROGRESS, PLAYER_OFFSET_CURRENT,pEventData -> xcon_data.extra);
                    break;

                case E_PSC_EVENT_XCON_ABRCONTPLAY_BOF:
                    PLAYER_Notify((PLAYER_SESSION_HANDLE)(&(Abrcontplayingsession[loop_counter])), Abrcontplayingsession[loop_counter].unique_id, PLAYER_EVENT_NOTIFY_PROGRESS, PLAYER_OFFSET_BEGINNING, 0 );
                    break;

                case E_PSC_EVENT_XCON_ABRCONTPLAY_EOF:
                    PLAYER_Notify((PLAYER_SESSION_HANDLE)(&(Abrcontplayingsession[loop_counter])), Abrcontplayingsession[loop_counter].unique_id, PLAYER_EVENT_NOTIFY_PROGRESS, PLAYER_OFFSET_END, 0);
                    break;
                case E_PSC_EVENT_XCON_ABRCONTPLAY_SERVER_BUFFER_DEPTH_EXPIRED:
                    PLAYER_Notify((PLAYER_SESSION_HANDLE)(&(Abrcontplayingsession[loop_counter])), Abrcontplayingsession[loop_counter].unique_id, PLAYER_EVENT_NOTIFY_PROGRESS, PLAYER_DEPTH_REACHED, 0);
                    break;
                case E_PSC_EVENT_XCON_ABRCONTPLAY_BUFFER_UNDERFLOW:
                    PLAYER_Notify((PLAYER_SESSION_HANDLE)(&(Abrcontplayingsession[loop_counter])), Abrcontplayingsession[loop_counter].unique_id, PLAYER_EVENT_NOTIFY_WARNING, PLAYER_ERROR_REASON_UNDERFLOW, 0);
                    break;
                case E_PSC_EVENT_XCON_ABRCONTPLAY_BUFFER_UNDERFLOW_RECOVERED:
                    PLAYER_Notify((PLAYER_SESSION_HANDLE)(&(Abrcontplayingsession[loop_counter])), Abrcontplayingsession[loop_counter].unique_id, PLAYER_EVENT_NOTIFY_WARNING, PLAYER_ERROR_REASON_UNDERFLOW_RECOVERED, 0);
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

/*===========================================================================*/
/* Description: Converts XSTATUS to STATUS
  Parameters:
         Xstat -XTV status.
  Returns: STATUS. */
/*===========================================================================*/
PRVFUNC STATUS AbrcontPlayConvXstatToPlayerStat(XSTATUS Xstat)
{
    XDEBUG_DEFINE_FUNC("AbrcontPlayConvXstatToPlayerStat")

    STATUS Pstat = PLAYER_STATUS_OK;

    switch(Xstat)
    {
        case XSTATUS_OK:
            Pstat = PLAYER_STATUS_OK;
            break;
        case XSTATUS_ASYNCHRONOUS:
            Pstat = PLAYER_STATUS_ASYNCHRONOUS;
            break;
        case ABRCONTPLAY_ERR_ALREADY_RUNNING:
            Pstat = PLAYER_ERROR_ENTRY_EXISTS_ALREADY;
            break;
        case ABRCONTPLAY_ERR_MAX_SESSIONS_REACHED:
            Pstat = PLAYER_ERROR_MAX_LIMIT_REACHED;
            break;
        case ABRCONTPLAY_ERR_BAD_PARAM:
            Pstat = PLAYER_ERROR_BADPARAM;
            break;
        case ABRCONTPLAY_BAD_HANDLE:
            Pstat = PLAYER_ERROR_PROG_NOT_FOUND;
            break;
        case ABRCONTPLAY_NOT_RUNNING:
        case XSTATUS_NOT_RUNNING:
            Pstat = PLAYER_ERROR_INCORRECT_STATE;
            break;
        default:
            Pstat = PLAYER_ERROR_UNKNOWN;
    }
    return Pstat;
}

/*===========================================================================*/
/**/
/*===========================================================================*/
PRVFUNC XSTATUS AbrcontPlaySendMessage(_in_  XMSG *pMsg)
{
    XDEBUG_DEFINE_FUNC("AbrcontPlaySendMessage")

    XSTATUS stat = X_OK;

    XDEBUG_ERROR_0(0u,"Entering AbrcontPlaySendMessage");

    /* Add general fields used for all the messages of the transcode module. */
    pMsg -> XCLASS = PSC_MSG_CLASS;

    /* send the message */
    if (stat == X_OK)
    {
        stat = XTV_SendMessage (pMsg);
    }
    return stat;
}

/*===========================================================================*/
/* received plug-in specific msgs from xtv and puts it into abr play session fsm.*/
/*===========================================================================*/
PUBFUNC XSTATUS AbrcontPlayReceiveMsg (_in_  XMSG *msg)
{
    XDEBUG_DEFINE_FUNC("AbrcontPlay_ReceiveMsg")

    XSTATUS             stat  = X_OK;
    ABRCONTPLAY_SESSION *this = XNULL; /* Abrvod/live play session to receive the message */

    AbrcontPlayLock();
    /* Dispatch the message to the appropriate handler. */
    if (stat == X_OK)
    {
        switch (msg->ABRCONTPLAY_MSG_TYPE)
        {
            case E_ABRCONTPLAY_MSG_TYPE_FSM:
                this = (ABRCONTPLAY_SESSION *)msg ->ABRCONTPLAY_INSTANCE_HANDLE;
                stat = AbrcontPlayFSMInput (this, msg ->ABRCONTPLAY_MSG_FSM_INPUT, XFALSE);
                break;
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
            case E_ABRCONTPLAY_MSG_TYPE_PRMC_RESP:
                stat = AbrcontHandlePrmcResp(msg);
                break;
#endif
            default:
                XDEBUG_ASSERT_ZERO ("Unknown message type");
                break;
        }
    }
    AbrcontPlayUnlock();
    return stat;
}

#ifdef FEATURE_EMD_SUPPORT
/*===========================================================================*/
/* Prepares SQL statement to request DB for service info */
/*===========================================================================*/
static STATUS AbrContPlayOpenDBAndPrepareStmt(void)
{
    SYSTEM_STATUS sys_status;
    UBYTE         database_name[1024];
    uint32_t      database_name_length;
    int32_t sql_status = SQLITE_ERROR;
    STATUS        status     = X_ERROR;

    if(NULL == g_service_db_handle)
    {
        /* Open the Database */
        database_name_length = sizeof(database_name);
        sys_status = DP_API_GetDatabaseName(DP_API_DATA_TYPE_SERVICE, database_name, &database_name_length);
        if(sys_status == DP_API_STATUS_OK)
        {
            sql_status = sqlite3_open((char *)database_name, &g_service_db_handle);
            sql_status |= sqlite3_exec(g_service_db_handle,
                          SQL_STMT_PRAGMA_READ_UNCOMMITTED,
                          NULL,
                          NULL,
                          NULL);
        }
    }

    if ((SQLITE_OK == sql_status) && (g_service_db_handle != NULL) && (NULL == g_stmt_get_service_info))
    {
        /* prepare statement */
        sql_status = sqlite3_prepare_v2(g_service_db_handle, (char *)SQL_STMT_GET_SERVICE_INFO_BY_TRIPLET,
                                    -1, &g_stmt_get_service_info, 0);
    }
    if((g_service_db_handle != NULL) && (NULL != g_stmt_get_service_info))
    {
        status = X_OK;
    }
    return (status);
}

static STATUS AbrContGetServiceInfo(SERVICE_REF *serv_ref, UBYTE *cmdc_serv_id, BOOLEAN *is_drm_protected)
{
    STATUS        status          = X_ERROR;
    sqlite3_int64 service_triplet = 0;
    UBYTE         *text_field     = NULL;
    ULONG         system_flag     = 0;
    USHORT        str_length      = 0;
    STATUS        sql_status      = ERROR;

   do
   {
       if((serv_ref == NULL) || (cmdc_serv_id == NULL) || (is_drm_protected == NULL))
   {
           break;
       }

        if(AbrContPlayOpenDBAndPrepareStmt() == X_OK)
        {
           *is_drm_protected = FALSE;
           sqlite3_reset(g_stmt_get_service_info);
           service_triplet = GET_SERVICE_TRIPLET(
                                    serv_ref->original_network_id,
                                    serv_ref->transport_stream_id,
                                    serv_ref->service_id);

           sqlite3_bind_int64(g_stmt_get_service_info, 1, service_triplet);
           sql_status = sqlite3_step(g_stmt_get_service_info);
           if(SQLITE_ROW == sql_status)
           {
               text_field = (unsigned char *)sqlite3_column_text(
                      g_stmt_get_service_info, CMDC_SERVICE_ID_COL_INDEX);
               if (NULL != text_field)
               {
                  str_length = sqlite3_column_bytes(g_stmt_get_service_info, CMDC_SERVICE_ID_COL_INDEX);
                  str_length = (str_length > MAX_CMDC_SERVICE_ID_LENGTH) ?
                                       MAX_CMDC_SERVICE_ID_LENGTH : str_length;
                  memcpy(cmdc_serv_id, text_field, str_length);
               }
               else
               {
                   status = ERROR;
                   break;
               }
               /* get drm encrypted status */
               system_flag = sqlite3_column_int(g_stmt_get_service_info, SYSTEM_FLAG_COL_INDEX);
               if (system_flag & BIT_FREE_CA_MODE)
               {
                   *is_drm_protected = TRUE;
               }
               status = OK;
           }
        }
    }while(FALSE);

    return status;
}
#endif


#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
/*===========================================================================*/
    /*
      \Description: calls OTT / live specific APIs to get content specific params from PRM via prmc comp.
      \Parameters:
            this - the entry to handle.
        Returns: XSTATUS_OK if ok, other if error. */
/*===========================================================================*/
PRVFUNC XSTATUS AbrcontPrmcReq(ABRCONTPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("AbrcontPrmcReq")

    XSTATUS stat = X_ERROR;

    if(this->session_type == ABRCONT_SESSION_TYPE_OTTLIVE)
    {
        /* to prepare prmc request for populating the source */
        stat = AbrcontOTTLiveRequest(&(this->prmc_request_handle), (this->content_id));
    }
    else if(this->session_type == ABRCONT_SESSION_TYPE_VOD)
    {
        stat = AbrcontVODRequest(this);
    }
    if(stat == X_ERROR)
    {
        stat = AbrcontPlayFSMInput(this, E_ABRCONTPLAY_PRM_ERROR, XFALSE);
    }
    return stat;
}

/*===========================================================================*/
    /*
      \Description: parses the prmc response to extract the requested info. Ex. playback url, drm token etc.
      \Parameters:
            this - the entry to handle.
        Returns: XSTATUS_OK if ok, other if error. */
/*===========================================================================*/
PRVFUNC XSTATUS AbrcontHandlePrmcResp(_in_ XMSG *msg)
{
    XDEBUG_DEFINE_FUNC("AbrcontHandlePrmcResp")
    XSTATUS             stat               = X_OK;
    UBYTE               loop_counter;
    ABRCONTPLAY_SESSION *this              = NULL;
    SESSION_PRMC_RESP   *prmc_resp         = NULL;
    ULONG               drm_token_length   = 0;
    USHORT              converted_length   = 0;
    HFECM_TYPE          *xcon_fcem         = NULL;
    PHYSICAL_CONTENT_ID *xcon_phy_cont_id  = NULL;
    XUCHAR              *xcon_cont_type    = NULL;
    UBYTE               *temp_drmtoken     = NULL;


    prmc_resp = (SESSION_PRMC_RESP*)msg->ABRCONTPLAY_MSG_PRMC_RESP_PTR;

    if (prmc_resp != NULL)
    {
        for(loop_counter = 0; loop_counter < ABRCONTPLAY_MAX_SESSIONS; loop_counter++)
        {
            if((prmc_resp->prmc_request_handle == Abrcontplayingsession[loop_counter].prmc_request_handle) &&
                    (Abrcontplayingsession[loop_counter].is_in_use == XTRUE))
            {
                this = &(Abrcontplayingsession[loop_counter]);
                break;
            }
        }
    }

    if(this != NULL)
    {
        if(prmc_resp->prmc_resp_status == X_OK)
        {
            strncpy((char *)this->content_url,(char *)prmc_resp->content_url, MAX_URI_LEN);
            this->content_url[MAX_URI_LEN - 1] = '\0';
            XDEBUG_LOW_REPORT_2(0u,"Updated ABR content session [%d] with playback url [%s]", this->session_id, this->content_url);

            /* assign the vod/live xcon info structure member addr, based on the session type, to HFECM_TYPE and  PHYSICAL_CONTENT_ID pointers*/
            if(this->session_type == ABRCONT_SESSION_TYPE_VOD)
            {
                xcon_fcem        = &(this->abrcont_xcon_info.abrcont_vod_xcon_info.fcem);
                xcon_phy_cont_id = &(this->abrcont_xcon_info.abrcont_vod_xcon_info.physical_content_id);
                xcon_cont_type   = (char *)&(this->abrcont_xcon_info.abrcont_vod_xcon_info.content_type);
            }
            else if(this->session_type == ABRCONT_SESSION_TYPE_OTTLIVE)
            {
                xcon_fcem        = &(this->abrcont_xcon_info.abrcont_live_xcon_info.fcem);
                xcon_phy_cont_id = &(this->abrcont_xcon_info.abrcont_live_xcon_info.physical_content_id);
                xcon_cont_type   = (char *)&(this->abrcont_xcon_info.abrcont_live_xcon_info.content_type);
            }

            /* copy fcem data, asset id and content type to abrcont session structure */
            if(prmc_resp->drm_token != NULL)
            {
                drm_token_length = strlen((char *)prmc_resp->drm_token);
                temp_drmtoken = (UBYTE *) APIMalloc(drm_token_length +1);

                if(temp_drmtoken != NULL)
                {
                    /*Convert base64 DRM Token to HEX */
                    converted_length = hfecm_base64_decode(temp_drmtoken,prmc_resp->drm_token,drm_token_length);
                    xcon_fcem->data = temp_drmtoken;
                    xcon_fcem->length  = converted_length;
                }
            }

            xcon_phy_cont_id->physical_content_identifier = (UBYTE *) APIMalloc((strlen((char *)prmc_resp->assetid))+1);
            if(xcon_phy_cont_id->physical_content_identifier != NULL)
            {
                strncpy((char *)xcon_phy_cont_id->physical_content_identifier, (char *)prmc_resp->assetid, strlen((char *)prmc_resp->assetid));
                xcon_phy_cont_id->physical_content_identifier[strlen((char *)prmc_resp->assetid)] = '\0';
                xcon_phy_cont_id->length = strlen((char *)prmc_resp->assetid);
            }

            strncpy((char *)xcon_cont_type, (char *)prmc_resp->content_type, MAX_CONTENT_TYPE_LEN);
            xcon_cont_type[MAX_CONTENT_TYPE_LEN - 1] = '\0';

            XDEBUG_LOW_REPORT_1(0u,"Updated ABR content with Asset Id [%s]", xcon_phy_cont_id->physical_content_identifier);

            stat = AbrcontPlayFSMInput(this, E_ABRCONTPLAY_CONFIGURE_XCONN, XFALSE);
        }
        else
        {
            XDEBUG_LOW_REPORT_0 ( 0u, "Notifying error to Uplayer" );
            this->player_reason = PLAYER_ERROR_REASON_PRM_RESPONSE_PARAM_ERROR;
            stat = AbrcontPlayFSMInput(this, E_ABRCONTPLAY_PRM_ERROR, XFALSE);
        }
    }

    if(prmc_resp != NULL)
    {
       if(prmc_resp->drm_token != NULL)
       {
           APIFree(prmc_resp->drm_token);
       }
        APIFree(prmc_resp);
    }

    return stat;
}


/*===========================================================================*/
/* PRM server has returned error for session request. this function will notify uplayer
   parameters
   this - session for which prm returned erronous response*/
/*===========================================================================*/
PRVFUNC void AbrcontHandlePrmError(ABRCONTPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("AbrcontHandlePrmError")

    XDEBUG_LOW_REPORT_1(0u,"Notifying uplayer for fatal error on session id[%d]as as PRM request/response returns error", this->session_id );
    PLAYER_Notify((PLAYER_SESSION_HANDLE)this, this->unique_id, PLAYER_EVENT_STATE_CHANGED, PLAYER_SESSION_STATE_FATAL, this->player_reason);
}

/*===========================================================================*/
/* Prepares a request for prmc to get source content URL for OTT live
   parameters
   prmc_request_handle - to be returned by prmc for the request
   content_id - received from engine for session start param*/
/*===========================================================================*/
PRVFUNC STATUS AbrcontOTTLiveRequest(PRMC_API_REQUEST_HANDLE *prmc_request_handle, XUCHAR *content_id)
{
    XDEBUG_DEFINE_FUNC("AbrcontOTTLiveRequest")

    XBOOL                        is_managed_session = XFALSE;
    XBOOL                        is_drm_protected   = XFALSE;
    XBOOL                        is_drm_free        = XFALSE; /* TRUE if the service is not drm protected*/
    UBYTE                        device_id[MAX_DEVICE_ID_LENGTH];
    UBYTE                        catalogue_id[DUPM_MAX_VOD_CATALOGUE_ID_LEN];
    XUCHAR                       prmc_content_id[MAX_CONENTID_STRING_SIZE] = {0};
    UBYTE                        num_of_params      = 0;
    UBYTE                        loop_count         = 0;
    UBYTE                        cmdc_service_id[MAX_CMDC_SERVICE_ID_LENGTH + 1] = {0};
    STATUS                       status             = X_ERROR;
    SERVICE_REF                  serv_ref           = {0}; /* required by dbutil to get service id */
    GCA_STATUS                   gca_status;
    CA_STB_IDENTITY_INFO         identity;
    PRMC_API_STATUS              prmc_status        = PRMC_API_STATUS_NOT_OK;
    PRMC_API_REQUEST_PARAMETERS  request_params     = {0};
    PRMC_API_REQ_RESP_PARAM_TYPE ott_live_param[]   = {
                                                       PRMC_API_PARAM_TYPE_S_DEVICE_ID,
                                                       PRMC_API_PARAM_TYPE_S_CONTENT_ID_TYPE,
                                                       PRMC_API_PARAM_TYPE_S_CONTENT_ID,
                                                       PRMC_API_PARAM_TYPE_B_SESSION_TYPE,
                                                       PRMC_API_PARAM_TYPE_B_IS_DRM_FREE,
                                                       PRMC_API_PARAM_TYPE_S_CATALOGUE_ID
                                                      };

    num_of_params = sizeof(ott_live_param)/sizeof(PRMC_API_REQ_RESP_PARAM_TYPE);

    request_params.request.create_session_params =
        (PRMC_API_CREATE_SESSION_PARAMS*)APIMalloc(sizeof(PRMC_API_CREATE_SESSION_PARAMS));

    if(NULL != request_params.request.create_session_params)
    {
        request_params.request.create_session_params->params  =
                    (PRMC_API_REQ_RESP_PARAM*)APIMalloc(sizeof(PRMC_API_REQ_RESP_PARAM) * num_of_params);
        if( NULL != request_params.request.create_session_params->params)
        {
           request_params.request_type                                           = PRMC_API_REQUEST_TYPE_CREATE_SESSION;
           request_params.request.create_session_params->number_of_params = num_of_params;
           status = X_OK;

           for(; ((loop_count < num_of_params) && (status == X_OK)); loop_count++)
           {
               request_params.request.create_session_params->params[loop_count].param_type = ott_live_param[loop_count];
               switch(ott_live_param[loop_count])
               {
                   case PRMC_API_PARAM_TYPE_S_DEVICE_ID:
                       gca_status = APICAGetSTBIdentity(&identity);
                       if(gca_status == X_OK)
                       {
                            snprintf((char *)device_id, MAX_DEVICE_ID_LENGTH, "%lu", identity.chip_id);
                            request_params.request.create_session_params->params[loop_count].param.device_id = (char *)device_id;
                       }
                       else
                       {
                            status = X_ERROR;
                       }
                       XDEBUG_LOW_REPORT_2 (0u, "(PARAM:PRMC_API_PARAM_TYPE_S_DEVICE_ID) status:%d device_id:%s", status, device_id );
                       break;
                   case PRMC_API_PARAM_TYPE_S_CONTENT_ID_TYPE:
                       request_params.request.create_session_params->params[loop_count].param.content_id_type  = CONTENT_ID_TYPE;
                       XDEBUG_LOW_REPORT_1 (0u, "(PARAM:PRMC_API_PARAM_TYPE_S_CONTENT_ID_TYPE) content_id_type:%s",  CONTENT_ID_TYPE );
                       break;
                   case PRMC_API_PARAM_TYPE_S_CONTENT_ID:
                       status =  CU_GetContentReference(content_id,CU_GET_REF_TYPE_SERVICE_REF, &serv_ref,sizeof(serv_ref));
                       if(status == X_OK)
                       {
#ifdef FEATURE_EMD_SUPPORT
                           if (strlen((char *)cmdc_service_id) == 0) /* To avoid multiple sql queries */
                           {
                               status = AbrContGetServiceInfo(&serv_ref, (UBYTE *)&cmdc_service_id,(BOOLEAN *) &is_drm_protected);
                               XDEBUG_LOW_REPORT_2(0u,"status[0x%x] cmdc_service_id[%s]", status, cmdc_service_id);
                           }
#else
                           status = X_ERROR;
#endif
                           if(status == X_OK)
                           {
                               snprintf((char *)prmc_content_id, MAX_PRMC_CONTENT_ID_LENGTH, CONTENT_ID_BASE_URI"serviceKey=%s&type=SUBS", cmdc_service_id);
                               request_params.request.create_session_params->params[loop_count].param.content_id  = (char *)prmc_content_id;
                           }
                           XDEBUG_LOW_REPORT_2 (
                                0u,
                                "(PARAM:PRMC_API_PARAM_TYPE_S_CONTENT_ID) status:%d content_id:%s",
                                status,
                                request_params.request.create_session_params->params[loop_count].param.content_id );
                       }
                       break;
                   case PRMC_API_PARAM_TYPE_B_SESSION_TYPE:
                       request_params.request.create_session_params->params[loop_count].param.is_managed_session  = (bool *)&is_managed_session;
                       XDEBUG_LOW_REPORT_1 (0u, "PARAM(PRMC_API_PARAM_TYPE_B_SESSION_TYPE) is_managed_session:%d", request_params.request.create_session_params->params[loop_count].param.is_managed_session);
                       break;
                   case PRMC_API_PARAM_TYPE_B_IS_DRM_FREE:
#ifdef FEATURE_EMD_SUPPORT
                       status = X_OK;
                       if (strlen((char *)cmdc_service_id) == 0) /* To avoid multiple sql queries */
                       {
                           status = AbrContGetServiceInfo(&serv_ref, (UBYTE *)&cmdc_service_id,(BOOLEAN *)&is_drm_protected);
                       }
#else
                       status = X_ERROR;
#endif
                       if (status == X_OK)
                       {
                           is_drm_free = !(is_drm_protected);/* if drm_protected is FALSE, that means the service is drm_free.*/
                           request_params.request.create_session_params->params[loop_count].param.is_drm_free  = (bool *)&is_drm_protected;
                       }
                       XDEBUG_LOW_REPORT_4 (\
                            0u,
                            "(PARAM:PRMC_API_PARAM_TYPE_B_IS_DRM_FREE) status:%d cmdc_service_id:%s is_drm_protected:%d is_drm_free:%d",
                            status,
                            cmdc_service_id,
                            is_drm_protected,
                            request_params.request.create_session_params->params[loop_count].param.is_drm_free );
                       break;
                   case PRMC_API_PARAM_TYPE_S_CATALOGUE_ID:
                       status = AbrcontGetCatalogId(catalogue_id);
                       if(status == X_OK)
                       {
                           request_params.request.create_session_params->params[loop_count].param.catalogue_id  = (char *)catalogue_id;
                       }
                       else
                       {
                           status = X_ERROR;
                       }
                       XDEBUG_LOW_REPORT_2 (0u, "(PARAM:PRMC_API_PARAM_TYPE_S_CATALOGUE_ID) status:%d catalog_id:%s", status, request_params.request.create_session_params->params[loop_count].param.catalogue_id );
                       break;
                    default:
                        break;
               }
           }

           if(loop_count == num_of_params)
           {
                prmc_status = PRMC_API_PerformRequest(&request_params, (PRMC_API_USER_TAG)XNULL, AbrcontPrmcResponseCallback, prmc_request_handle);
                XDEBUG_LOW_REPORT_1(0u,"PRMC perform request returned status[%d]",prmc_status);
                if(prmc_status == PRMC_API_STATUS_OK)
                {
                    status = X_OK;
                }
                else
                {
                    status  = X_ERROR;
                }
           }
        }
    }
    if ( NULL != request_params.request.create_session_params->params)
    {
        APIFree(request_params.request.create_session_params->params);
    }
    if(NULL != request_params.request.create_session_params)
    {
        APIFree(request_params.request.create_session_params);
    }

    return status;
}

/*===========================================================================*/
/*gets the region catalog id  to be given to prmc
   parameters
*/
/*===========================================================================*/
PRVFUNC STATUS  AbrcontGetCatalogId(UBYTE  *catalogue_id)
{
    XDEBUG_DEFINE_FUNC("AbrcontGetCatalogId")

    STATUS                       status = X_ERROR;
    DUPM_API_HANDLE              request_handle;
    DUPM_API_PROPERTY_REQUEST    property_request;
    DUPM_API_PROPERTY_INFO       property_info;
    DUPM_API_PROVISION_INFO_LIST propety_info_list;
    DUPM_API_PROVISION_INFO      prov_info;

    /* get catalgue id from UPM */
    property_request.num_of_property   = 1;
    property_request.operation_type    = DUPM_API_OPERATION_TYPE_GET;
    property_request.property_info     = &property_info;
    property_info.type                 = DUPM_API_PROPERTY_PROVISIONING_INFO;
    propety_info_list.num_of_prov_info = 1;
    propety_info_list.prov_info        = &prov_info;
    prov_info.provision_info_type      = DUPM_API_PROVISION_INFO_TYPE_VOD_CATALOGUE_ID;
    property_info.property_data.provisioning_info_list = &propety_info_list;

    if(DUPM_API_STATUS_OK == DUPM_API_SendPropertyRequest(&property_request, NULL, &request_handle))
    {
        strncpy((char *)catalogue_id, (char *)prov_info.info.vod_catalogue_id, DUPM_MAX_VOD_CATALOGUE_ID_LEN);
        catalogue_id[DUPM_MAX_VOD_CATALOGUE_ID_LEN - 1] = '\0';
        status = X_OK;
    }
    return status;
}

/*===========================================================================*/
/* Prepares a request for prmc to get source content URL VOD
   parameters
   prmc_request_handle - to be returned by prmc for the request
   content_id - received from engine for session start param*/
/*===========================================================================*/
STATUS AbrcontVODRequest(ABRCONTPLAY_SESSION *this)
{
      XDEBUG_DEFINE_FUNC("AbrcontVODRequest")

      XULONG                       offer_id    = this->offer_id;
      XUCHAR                       *content_id = this->content_id;
      XUCHAR                       prmc_content_id[MAX_CONENTID_STRING_SIZE] = {0};
      STATUS                       status = X_ERROR;
      UBYTE                        device_id[MAX_DEVICE_ID_LENGTH];
      UBYTE                        catalogue_id[DUPM_MAX_VOD_CATALOGUE_ID_LEN];
      UBYTE                        cmdc_content_id[MAX_CONTENT_ID_LENGTH];
      UBYTE                        cmdc_content_inst_id[MAX_CONTENT_INST_ID_LENGTH];
      UBYTE                        ip_vod_offer_id[MAX_OFFER_ID_LENGTH];
      UBYTE                        num_of_params;
      UBYTE                        loop_count = 0;
      XBOOL                        is_managed_session = XFALSE;
      XBOOL                        is_drm_free        = XFALSE;
      CU_CONTENT_SOURCE            content_source     = CU_CONTENT_SOURCE_INVALID;
      PRMC_API_REQ_RESP_PARAM_TYPE *prmc_param = NULL;
      PRMC_API_STATUS              prmc_status = PRMC_API_STATUS_NOT_OK;
      PRMC_API_REQUEST_HANDLE      *prmc_request_handle = &(this->prmc_request_handle);
      PRMC_API_REQUEST_PARAMETERS  request_params = {0};
      CA_STB_IDENTITY_INFO         identity;
      GCA_STATUS                   gca_status = NOT_OK;

      PRMC_API_REQ_RESP_PARAM_TYPE ip_vod_param[] =
                                                   {
                                                       PRMC_API_PARAM_TYPE_S_DEVICE_ID,
                                                       PRMC_API_PARAM_TYPE_S_CONTENT_ID_TYPE,
                                                       PRMC_API_PARAM_TYPE_S_CONTENT_ID,
                                                       PRMC_API_PARAM_TYPE_B_SESSION_TYPE,
                                                       PRMC_API_PARAM_TYPE_B_IS_DRM_FREE,
                                                       PRMC_API_PARAM_TYPE_S_CATALOGUE_ID,
                                                       PRMC_API_PARAM_TYPE_S_OFFER_ID
                                                   };

      PRMC_API_REQ_RESP_PARAM_TYPE cdvr_content_param[] =
                                                   {
                                                       PRMC_API_PARAM_TYPE_S_DEVICE_ID,
                                                       PRMC_API_PARAM_TYPE_S_CONTENT_ID_TYPE,
                                                       PRMC_API_PARAM_TYPE_S_CONTENT_ID,
                                                       PRMC_API_PARAM_TYPE_B_SESSION_TYPE,
                                                       PRMC_API_PARAM_TYPE_B_IS_DRM_FREE,
                                                       PRMC_API_PARAM_TYPE_S_CATALOGUE_ID
                                                   };

    status =  CU_GetContentSource(content_id, &content_source);
    if (CU_CONTENT_SOURCE_PPS == content_source)
    {
        prmc_param    = cdvr_content_param;
        num_of_params = sizeof(cdvr_content_param)/sizeof(PRMC_API_REQ_RESP_PARAM_TYPE);
    }
    else
    {
        prmc_param    = ip_vod_param;
        num_of_params = sizeof(ip_vod_param)/sizeof(PRMC_API_REQ_RESP_PARAM_TYPE);
    }

    XDEBUG_LOW_REPORT_0( 0u,"Setting vod request params" );

   request_params.request.create_session_params =
       (PRMC_API_CREATE_SESSION_PARAMS*)APIMalloc(sizeof(PRMC_API_CREATE_SESSION_PARAMS));

   if(NULL != request_params.request.create_session_params)
   {
       request_params.request.create_session_params->params =
           (PRMC_API_REQ_RESP_PARAM*)APIMalloc(sizeof(PRMC_API_REQ_RESP_PARAM) * num_of_params);

       if( NULL != request_params.request.create_session_params->params)
       {
           request_params.request_type = PRMC_API_REQUEST_TYPE_CREATE_SESSION;
           request_params.request.create_session_params->number_of_params = num_of_params;
           status = X_OK;

           for(; (loop_count < num_of_params) && (status == X_OK); loop_count++)
           {
                request_params.request.create_session_params->params[loop_count].param_type = prmc_param[loop_count];
                switch(prmc_param[loop_count])
               {
                   case PRMC_API_PARAM_TYPE_S_DEVICE_ID:
                       gca_status = APICAGetSTBIdentity(&identity);
                       if(gca_status == X_OK)
                       {
                       snprintf((char *)device_id, MAX_DEVICE_ID_LENGTH, "%lu", identity.chip_id);
                       request_params.request.create_session_params->params[loop_count].param.device_id = (char *)device_id;
                       }
                       else
                       {
                            status = X_ERROR;
                       }
                       break;
                   case PRMC_API_PARAM_TYPE_S_CONTENT_ID_TYPE:
                       request_params.request.create_session_params->params[loop_count].param.content_id_type = CONTENT_ID_TYPE;
                       break;
                   case PRMC_API_PARAM_TYPE_S_CONTENT_ID:
                        if ((CU_CONTENT_SOURCE_PPS != content_source)&& (TRUE != this->isCatchUp))
                        {
                            status = CU_GetContentReference(content_id, CU_GET_REF_TYPE_CONTENT_ID, cmdc_content_id, MAX_CONTENT_ID_LENGTH);
                            if(status == X_OK )
                            {
                                status = CU_GetContentReference(content_id,CU_GET_REF_TYPE_CONTENT_INST_ID,cmdc_content_inst_id,MAX_CONTENT_INST_ID_LENGTH);
                            }
                            if(status == X_OK)
                            {
                               snprintf((char *)prmc_content_id, MAX_PRMC_CONTENT_ID_LENGTH, CONTENT_ID_BASE_URI"cid=%s&ciid=%s&type=VOD",cmdc_content_id,cmdc_content_inst_id);
                               request_params.request.create_session_params->params[loop_count].param.content_id  = (char *)prmc_content_id;
                            }
                            else
                            {
                                status = X_ERROR;
                            }
                         }
                         else /* CDVR content.content_url will have url from PPS*/
                         {
                            strncpy((char *)prmc_content_id, (char *)this->content_url, MAX_URI_LEN);
                            prmc_content_id[MAX_URI_LEN - 1] = '\0';
                            request_params.request.create_session_params->params[loop_count].param.content_id  = (char *)prmc_content_id;
                        }
                       break;
                   case PRMC_API_PARAM_TYPE_B_SESSION_TYPE:
                       request_params.request.create_session_params->params[loop_count].param.is_managed_session  = (bool *)&is_managed_session;
                       break;
                   case PRMC_API_PARAM_TYPE_B_IS_DRM_FREE:
                       request_params.request.create_session_params->params[loop_count].param.is_drm_free  = (bool *)&is_drm_free;
                       break;
                   case PRMC_API_PARAM_TYPE_S_CATALOGUE_ID:
                       status = AbrcontGetCatalogId(catalogue_id);
                       if(status == X_OK)
                       {
                            request_params.request.create_session_params->params[loop_count].param.catalogue_id  = (char *)catalogue_id;
                       }
                       else
                       {
                            status = X_ERROR;
                       }
                       break;
                   case PRMC_API_PARAM_TYPE_S_OFFER_ID:
                       snprintf((char *)ip_vod_offer_id, MAX_OFFER_ID_LENGTH, "%lu", offer_id);
                       request_params.request.create_session_params->params[loop_count].param.offer_id = (char *)ip_vod_offer_id;
                       break;
                   default:
                       break;
               }

           }

           if(loop_count == num_of_params)
           {
                prmc_status = PRMC_API_PerformRequest(&request_params,(PRMC_API_USER_TAG) NULL, AbrcontPrmcResponseCallback, prmc_request_handle);

                if(prmc_status == PRMC_API_STATUS_OK)
                {
                   status = X_OK;
                }
                else
                {
                  status  = X_ERROR;
                }
           }
       }
   }
   if( NULL != request_params.request.create_session_params->params)
   {
       APIFree(request_params.request.create_session_params->params);
   }
   if( NULL != request_params.request.create_session_params)
   {
       APIFree(request_params.request.create_session_params);
   }

   return status;
}

/*===========================================================================*/
/* call back function registered with prmc for request call back */
/*===========================================================================*/
PRVFUNC PRMC_API_STATUS AbrcontPrmcResponseCallback(PRMC_API_RESPONSE *client_response)
{
    XDEBUG_DEFINE_FUNC("AbrcontPrmcResponseCallback")

    PRMC_API_REQ_RESP_PARAM   *param_ptr;
    PRMC_API_STATUS           prmc_resp_stat  =  PRMC_API_STATUS_OK;
    XSTATUS                   stat            = X_OK;
    uint32_t                  count           = 0;
    SESSION_PRMC_RESP         *prmc_resp_ptr  = NULL;
    XMSG                      msg;
    /*
     * Each of enum PRMC_API_REQ_RESP_PARAM_TYPE is assigned a bit position.
     * When number of those entries becomes more than that
     */
    XULONG mandatory_param_mask = BITPOSITION(PRMC_API_PARAM_TYPE_S_PLAYBACK_URL)|
                                  BITPOSITION(PRMC_API_PARAM_TYPE_S_DRM_TOKEN)|
                                  BITPOSITION(PRMC_API_PARAM_TYPE_S_ASSET_ID)|
                                  BITPOSITION(PRMC_API_PARAM_TYPE_S_CONTENT_TYPE);
    XULONG received_param_mask = 0;

    XDEBUG_LOW_REPORT_1(0u,"session_response %d \n",client_response->response.create_session_response );

    if(client_response != NULL )
    {
        prmc_resp_ptr = (SESSION_PRMC_RESP*)APIMalloc(sizeof(SESSION_PRMC_RESP));
        if(prmc_resp_ptr != NULL)
        {
            memset(prmc_resp_ptr, 0, sizeof(SESSION_PRMC_RESP));
            prmc_resp_ptr->prmc_resp_status = X_ERROR;
            msg.ABRCONTPLAY_MSG_TYPE = E_ABRCONTPLAY_MSG_TYPE_PRMC_RESP;
            prmc_resp_ptr->prmc_request_handle = client_response->request_handle;
            msg.ABRCONTPLAY_MSG_PRMC_RESP_PTR = (void *)prmc_resp_ptr;
        }
        else
        {
            XDEBUG_ERROR_0(0u,"Memory allocation for prmc response has FAILED");
            return PRMC_API_STATUS_NOT_OK;
        }

        if(client_response->status == PRMC_API_STATUS_OK)
        {
            XDEBUG_LOW_REPORT_1(0u,"Received PRM response for request type %d \n",client_response->request_type );
            switch(client_response->request_type)
            {
                case PRMC_API_REQUEST_TYPE_CREATE_SESSION:
                    if((client_response->response.create_session_response != NULL))
                    {
                        param_ptr = client_response->response.create_session_response->params;
                        /* go through all create session params and cache valid param responses in local structure */
                        for(; (count < client_response->response.create_session_response->number_of_params); count++)
                        {
                            switch(param_ptr[count].param_type)
                            {
                                case PRMC_API_PARAM_TYPE_S_PLAYBACK_URL:
                                    XDEBUG_LOW_REPORT_1(0u, "PRMC client response param type PLAYBACK_URL. value [%s]",param_ptr[count].param.playback_url);
                                    if (param_ptr[count].param.playback_url != NULL)
                                    {
                                        strncpy((char *)(prmc_resp_ptr->content_url), param_ptr[count].param.playback_url, MAX_URI_LEN);
                                        prmc_resp_ptr->content_url[MAX_URI_LEN - 1]  = '\0';
                                        received_param_mask |= BITPOSITION(PRMC_API_PARAM_TYPE_S_PLAYBACK_URL);
                                    }
                                    break;

                                case PRMC_API_PARAM_TYPE_S_DRM_TOKEN:
                                    prmc_resp_ptr->drm_token = (UBYTE *) APIMalloc((strlen(param_ptr[count].param.drm_token))+1);
                                    if ((prmc_resp_ptr->drm_token != NULL) && (param_ptr[count].param.drm_token))
                                    {
                                        strncpy((char *)(prmc_resp_ptr->drm_token),param_ptr[count].param.drm_token,(strlen(param_ptr[count].param.drm_token)));
                                        prmc_resp_ptr->drm_token[(strlen(param_ptr[count].param.drm_token))] = '\0';
                                        XDEBUG_LOW_REPORT_1(0u, "PRMC client response param type DRM_TOKEN. value [%s]",param_ptr[count].param.drm_token);
                                        received_param_mask |= BITPOSITION(PRMC_API_PARAM_TYPE_S_DRM_TOKEN);
                                    }
                                    break;

                                case PRMC_API_PARAM_TYPE_S_ASSET_ID:
                                    if (param_ptr[count].param.asset_id != NULL)
                                    {
                                        strncpy((char *)(prmc_resp_ptr->assetid),param_ptr[count].param.asset_id,MAX_ASSET_ID_LEN);
                                        prmc_resp_ptr->assetid[MAX_ASSET_ID_LEN - 1] = '\0';
                                        XDEBUG_LOW_REPORT_1(0u, "PRMC client response param type PRMC_API_PARAM_TYPE_S_ASSET_ID. value [%s]",param_ptr[count].param.asset_id);
                                        received_param_mask |= BITPOSITION(PRMC_API_PARAM_TYPE_S_ASSET_ID);
                                    }
                                     break;
                                case PRMC_API_PARAM_TYPE_S_CONTENT_TYPE:
                                    if (param_ptr[count].param.content_type != NULL)
                                    {
                                        XDEBUG_LOW_REPORT_1(0u, "PRMC client response param type PRMC_API_PARAM_TYPE_S_CONTENT_TYPE. value [%s]",param_ptr[count].param.content_type);
                                        strncpy((char *)(prmc_resp_ptr->content_type),param_ptr[count].param.content_type,MAX_CONTENT_TYPE_LEN);
                                        prmc_resp_ptr->content_type[MAX_CONTENT_TYPE_LEN - 1] = '\0';
                                        received_param_mask |= BITPOSITION(PRMC_API_PARAM_TYPE_S_CONTENT_TYPE);
                                    }
                                    break;
                                default:
                                    XDEBUG_ERROR_0(0u,"Invalid response param type from prmc");
                                    break;
                            }
                        }
                        XDEBUG_LOW_REPORT_2(0u, "received_param_mask:%d mandatory_param_mask:%d", received_param_mask,mandatory_param_mask);

                        prmc_resp_ptr->prmc_resp_status = (received_param_mask == mandatory_param_mask) ? X_OK : X_ERROR;
                    }
                    break;
                default:
                    XDEBUG_ERROR_0(0u,"Unexpedted PRMC response type");
                    break;
            }
        }
        else
        {
            XDEBUG_ERROR_0(0u,"Received client response with status NOT_OK!!! will post an empty msg to self for handling");
        }

        stat = AbrcontPlaySendMessage (&msg);
        if( stat != X_OK )
        {
            APIFree(prmc_resp_ptr);
        }
    }
    else
    {
        prmc_resp_stat = PRMC_API_STATUS_INVALID_PARAMETER;
    }
    return prmc_resp_stat;
}

 /*===========================================================================*/
 /* For the given Abrcont play session, instruct PRMC to destroy all existing request sessions*/
/*===========================================================================*/
PRVFUNC STATUS AbrcontDestroyPrmRequestHandle(ABRCONTPLAY_SESSION *this)
{
    XDEBUG_DEFINE_FUNC("AbrcontDestroyPrmcSession")

    XSTATUS         stat  = X_OK;
    PRMC_API_STATUS prmc_stat;

    if(this->prmc_request_handle != PRMC_API_INVALID_REQUEST_HANDLE)
    {
        prmc_stat = PRMC_API_DestroyRequest(this->prmc_request_handle);
        if(prmc_stat != PRMC_API_STATUS_OK)
        {
            XDEBUG_ERROR_1(0u,"PRMC Destroy Request failed with error: %d", prmc_stat);
            stat = X_ERROR;
        }
        this->prmc_request_handle = PRMC_API_INVALID_REQUEST_HANDLE;
    }
    return stat;
}
#endif

/*===========================================================================*/
PRVFUNC void AbrcontPlayLock(void)
{
    XDEBUG_DEFINE_FUNC("AbrcontPlayLock")

    XSTATUS stat = X_OK;

    /* Obtain a catalog handle. */
    if (stat == X_OK)
    {
        stat = PVR_Lock();
        if(stat == X_OK)
        {
            XDEBUG_LOW_REPORT_0(0u,"PVR lock aquired");
        }
    }

    if (stat != X_OK)
    {
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"AbrcontPlayLock");
    }
}

/*===========================================================================*/

/*===========================================================================*/
PRVFUNC void AbrcontPlayUnlock(void)
{
    XDEBUG_DEFINE_FUNC("AbrcontPlayUnlock")

    XSTATUS stat = X_OK;

    /* Obtain a catalog handle. */
    if (stat == X_OK)
    {
        stat = PVR_Unlock();
        if(stat == X_OK)
        {
            XDEBUG_LOW_REPORT_0(0u,"PVR lock released");
        }
    }

    if (stat != X_OK)
    {
        PSC_SetFatalErrorInfo (stat, (XUCHAR *)"AbrcontPlayUnlock");
    }
}

/*===========================================================================*/
/*registered call back function for uplayer to set the speed of given abr play session.
parameters:
    player_handle - abr play session handle
    speed - speed to be set for the xcon    */
/*===========================================================================*/
PRVFUNC STATUS AbrcontSetSpeed( PLAYER_SESSION_HANDLE player_handle, LONG speed )
{
    XDEBUG_DEFINE_FUNC("AbrcontSetSpeed")

    XSTATUS                 stat                = X_OK;
    ABRCONTPLAY_SESSION     *this = XNULL;
    E_ABRCONTPLAY_STATES    internal_ABRcont_state = ABRCONTPLAY_STATE_NONE;
#ifdef XDEBUG_FLD_COMPILE_LEVEL
    static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif

    if(player_handle == PLAYER_SESSION_HANDLE_INVALID)
    {
        return AbrcontPlayConvXstatToPlayerStat(ABRCONTPLAY_ERR_BAD_PARAM);
    }
    XDEBUG_LOW_REPORT_2(0u, "Abrcont handle:0x%x ,  speed: %d",player_handle, speed);

    AbrcontPlayLock();

    stat = AbrcontGetSessionFromUhandle(player_handle, &this);
    if(this == NULL)
    {
        AbrcontPlayUnlock();
        return stat;
    }

    stat = AbrcontGetFSMState (this, &internal_ABRcont_state);
    if(stat != X_OK)
    {
        AbrcontPlayUnlock();
        return stat;
    }

    if(internal_ABRcont_state == ABRCONTPLAY_STATE_XCONN_RUNNING)
    {
        stat = PANEL_AbrContSetSpeed (this->xcon, speed);
    }
    else
    {
        stat = ABRCONTPLAY_NOT_RUNNING;
    }

    AbrcontPlayUnlock();

    #ifdef XDEBUG_FLD_COMPILE_LEVEL
    if(this != NULL)
    {
    TYPE2STR_Xlocator( &this->src_loc, src_str);
    XDEBUG_MILESTONE_5( 0u,
                    "src: %s, set speed:%d,  xcon:%d, Abrcont handle:0x%x, stat:%d \n",
                    src_str, speed,  this->xcon, player_handle, stat);
    }
    #endif

    return  AbrcontPlayConvXstatToPlayerStat(stat);
}

/*===========================================================================*/
/*registered call back function for uplayer to set the position of given abr play session.
parameters:
    player_handle - abr play session handle
    offset - offset type to set teh position
    position - position ot be set */
/*===========================================================================*/
PRVFUNC STATUS AbrcontSetPosition( PLAYER_SESSION_HANDLE player_handle, PLAYER_OFFSET offset, LONG position )
{
    XDEBUG_DEFINE_FUNC("AbrcontSetPosition")

    XSTATUS stat            = X_OK;
    ABRCONTPLAY_SESSION *this   = XNULL;   /* Abrcont session object */
    E_ABRCONTPLAY_STATES    internal_ABRcont_state = ABRCONTPLAY_STATE_NONE;
#ifdef XDEBUG_FLD_COMPILE_LEVEL
    static XUCHAR src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";    /* string representing source */
#endif

    if(player_handle == PLAYER_SESSION_HANDLE_INVALID)
    {
        return AbrcontPlayConvXstatToPlayerStat(ABRCONTPLAY_ERR_BAD_PARAM);
    }

    AbrcontPlayLock();
    stat = AbrcontGetSessionFromUhandle(player_handle, &this);

     if(this == NULL)
    {
        AbrcontPlayUnlock();
        return stat;
    }

    stat = AbrcontGetFSMState (this, &internal_ABRcont_state);
    if(stat != X_OK)
    {
        AbrcontPlayUnlock();
        return stat;
    }

    if(internal_ABRcont_state == ABRCONTPLAY_STATE_XCONN_RUNNING)
    {
        /* If currently running, call the PANEL to set the speed. */
        stat = PANEL_AbrcontSetPosition (this->xcon, offset, position);
    }
    else
    {
        stat = ABRCONTPLAY_NOT_RUNNING;
    }

    AbrcontPlayUnlock();

    #ifdef XDEBUG_FLD_COMPILE_LEVEL
    if(this != NULL)
    {
        TYPE2STR_Xlocator( &this->src_loc, src_str);
        XDEBUG_MILESTONE_6( 0u,
            "set position src: %s, origin:%d, position:%d, xcon:%d, VODPlay handle:0x%x, stat:%d \n",
            src_str, offset, position, this->xcon, player_handle, stat);
    }
    #endif

    return AbrcontPlayConvXstatToPlayerStat(stat);
}

/*===========================================================================*/
/*registered call back function for uplayer to request the duration of given abr play session.
parameters:
    player_handle - abr play session handle
    duration - returned duration value of the requested session xcon */
/*===========================================================================*/
PRVFUNC STATUS AbrcontGetDuration( PLAYER_SESSION_HANDLE player_handle, LONG *duration)
{

   XDEBUG_DEFINE_FUNC("AbrcontGetDuration")

   XSTATUS                 stat                   = X_OK;
   ABRCONTPLAY_SESSION     *this                  = XNULL;   /* Abrcont session object */
   E_ABRCONTPLAY_STATES    internal_ABRcont_state = ABRCONTPLAY_STATE_NONE;
   PANEL_XCON_STATUS       panel_state            = PANEL_XCON_STATUS_UNDEFINED;
   if((player_handle == PLAYER_SESSION_HANDLE_INVALID) || (duration == NULL ))
   {
       return AbrcontPlayConvXstatToPlayerStat(ABRCONTPLAY_ERR_BAD_PARAM);
   }

    AbrcontPlayLock();
    stat = AbrcontGetSessionFromUhandle(player_handle, &this);

     if(this == NULL)
    {
        AbrcontPlayUnlock();
        return stat;
    }

    stat = AbrcontGetFSMState (this, &internal_ABRcont_state);
    if(stat != X_OK)
    {
        AbrcontPlayUnlock();
        return stat;
    }

   /* Call the PANEL to get the speed. Only permitted if running or waiting to stop. */
   switch (internal_ABRcont_state)
   {
       case ABRCONTPLAY_STATE_XCONN_RUNNING:
           stat = PANEL_AbrcontGetDuration (this->xcon, duration);
           break;

       case ABRCONTPLAY_STATE_XCONN_STOPPING:
           stat = PANEL_GetXConStatus (this->xcon, &panel_state);
           if ((stat == X_OK) && (panel_state == PANEL_XCON_STATUS_STOPPING))
           {
               stat = PANEL_AbrcontGetDuration(this->xcon, duration);
           }
           break;

       default:
           stat = ABRCONTPLAY_NOT_RUNNING;
           break;
   }

   AbrcontPlayUnlock();
   return AbrcontPlayConvXstatToPlayerStat(stat);
}

/*===========================================================================*/
/*registered call back function for uplayer to request teh speed of given abr play session.
parameters:
    player_handle - abr play session handle
    speed - returned speed value of the requested session xcon */
/*===========================================================================*/
PRVFUNC STATUS AbrcontGetSpeed( PLAYER_SESSION_HANDLE player_handle, LONG *speed)
{

   XDEBUG_DEFINE_FUNC("AbrcontGetSpeed")

   XSTATUS                 stat                   = X_OK;
   ABRCONTPLAY_SESSION     *this                  = XNULL;   /* Abrcont session object */
   E_ABRCONTPLAY_STATES    internal_ABRcont_state = ABRCONTPLAY_STATE_NONE;
   PANEL_XCON_STATUS       panel_state            = PANEL_XCON_STATUS_UNDEFINED;

   if((player_handle == PLAYER_SESSION_HANDLE_INVALID) || (speed == NULL ))
   {
       return AbrcontPlayConvXstatToPlayerStat(ABRCONTPLAY_ERR_BAD_PARAM);
   }

    AbrcontPlayLock();
    stat = AbrcontGetSessionFromUhandle(player_handle, &this);

     if(this == NULL)
    {
        AbrcontPlayUnlock();
        return stat;
    }

    stat = AbrcontGetFSMState (this, &internal_ABRcont_state);
    if(stat != X_OK)
    {
        AbrcontPlayUnlock();
        return stat;
    }

   /* Call the PANEL to get the speed. Only permitted if running or waiting to stop. */
   switch (internal_ABRcont_state)
   {
       case ABRCONTPLAY_STATE_XCONN_RUNNING:
           stat = PANEL_AbrcontGetSpeed (this->xcon, speed);
           break;

       case ABRCONTPLAY_STATE_XCONN_STOPPING:
           stat = PANEL_GetXConStatus (this->xcon, &panel_state);
           if ((stat == X_OK) && (panel_state == PANEL_XCON_STATUS_STOPPING))
           {
               stat = PANEL_AbrcontGetSpeed (this->xcon, speed);
           }
           break;

       default:
           stat = ABRCONTPLAY_NOT_RUNNING;
           break;
   }

   AbrcontPlayUnlock();
   return AbrcontPlayConvXstatToPlayerStat(stat);
}

/*===========================================================================*/
 /*Dummy function definition to support uplayer call back function pointers. abrcont play requires no handling for this.*/
/*===========================================================================*/
PRVFUNC STATUS AbrcontSetConfig( PLAYER_SESSION_HANDLE player_handle, PLAYER_CONFIG_PARAM *config_param )
{
   XDEBUG_DEFINE_FUNC("AbrcontSetConfig")

   XSTATUS       stat = X_OK;
   if(player_handle == PLAYER_SESSION_HANDLE_INVALID)
   {
       return AbrcontPlayConvXstatToPlayerStat(ABRCONTPLAY_ERR_BAD_PARAM);
   }

   /* Dummy function definition to support uplayer  call back function pointers. abrcont play requires no handling for this. */
   return AbrcontPlayConvXstatToPlayerStat(stat);
}

/*===========================================================================*/
/*registered call back function for uplayer to get the position of a running abr play session.
parameters:
    player_handle - abr play session handle
    origin - offset value
    position - play position to be returned */
/*===========================================================================*/
PRVFUNC STATUS AbrcontGetPosition( PLAYER_SESSION_HANDLE player_handle, PLAYER_OFFSET origin, LONG *position)
{
    XDEBUG_DEFINE_FUNC("AbrcontGetPosition")

    XSTATUS               stat            = X_OK;
    ABRCONTPLAY_SESSION   *this   = XNULL;   /* VODPlay session object */
    E_ABRCONTPLAY_STATES  internal_ABRcont_state = ABRCONTPLAY_STATE_NONE;
#ifdef XDEBUG_FLD_COMPILE_LEVEL
    static XUCHAR         src_str [PSCTYPE_MAX_LOCATOR_STRING_LEN] = "";
#endif

    *position = 0;

    if((player_handle == PLAYER_SESSION_HANDLE_INVALID) || (position == NULL))
    {
        return AbrcontPlayConvXstatToPlayerStat(ABRCONTPLAY_ERR_BAD_PARAM);
    }

    AbrcontPlayLock();
    stat = AbrcontGetSessionFromUhandle(player_handle, &this);

     if(this == NULL)
    {
        AbrcontPlayUnlock();
        return stat;
    }

    stat = AbrcontGetFSMState (this, &internal_ABRcont_state);
    if(stat != X_OK)
    {
        AbrcontPlayUnlock();
        return stat;
    }
    AbrcontPlayUnlock();
    if (internal_ABRcont_state == ABRCONTPLAY_STATE_XCONN_RUNNING)
    {
       stat = PANEL_AbrcontGetPosition (this->xcon, (XPOSITION_OFFSET)origin, position);
    }
    else
    {
        stat = ABRCONTPLAY_NOT_RUNNING;
    }



    #ifdef XDEBUG_FLD_COMPILE_LEVEL
    TYPE2STR_Xlocator(&this->src_loc, src_str);
    XDEBUG_HIGH_REPORT_4(0u,"finished. src: %s, position:%d, VODPlay handle:0x%x, stat:%d \n",
                     src_str, *position, player_handle, stat);
    #endif
    return AbrcontPlayConvXstatToPlayerStat(stat);
}

/*===========================================================================*/
 /* updates the out param xconn info with ABR session management enabled status
    parameters
        xconn_ext_info - return param to hold the playback url */
/*===========================================================================*/
PUBFUNC XSTATUS AbrcontGetSessionManagementStatus(_out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XSTATUS       stat    = X_OK;
#ifdef FEATURE_ENABLE_ABR_SESSION_MANAGEMENT
    xconn_ext_info->INFO.abr_sm_enabled = XTRUE;
#endif
    return stat;
}


/*===========================================================================*/
 /* for now, returns only the content playback for the given xcon. this is required by core
    parameters
        xconnection - xcon for which the url is required
        xcon_type - xconnection type for extended info, currently unused
        xconn_ext_info - return param to hold the playback url */
/*===========================================================================*/
PUBFUNC XSTATUS AbrcontGetVODXconInfo(_in_  XCONNECTION xconnection, _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("AbrcontGetVODXconInfo")

    XSTATUS                stat            = X_ERROR;
    USHORT                 loop_count;
    ABR_VOD_CONFIG_PARAM   *src_pxcon_info;
    ABRCONTPLAY_SESSION    *this   = XNULL;
    USHORT                 data_length;

    if(xconn_ext_info == NULL)
    {
        return stat;
    }
    AbrcontPlayLock();

    for(loop_count = 0; loop_count < ABRCONTPLAY_MAX_SESSIONS; loop_count++)
    {
        if(xconnection == Abrcontplayingsession[loop_count].xcon)
        {
            this = &(Abrcontplayingsession[loop_count]);
            src_pxcon_info = (ABR_VOD_CONFIG_PARAM *)&(this->abrcont_xcon_info.abrcont_vod_xcon_info);
            if((xconn_ext_info->INFO.abrvod_param.fcem.data != NULL) && (src_pxcon_info->fcem.data != NULL))
            {
                data_length = src_pxcon_info->fcem.length;
                if((data_length > 0) && (data_length <= xconn_ext_info->INFO.abrvod_param.fcem.length))
                {
                    xconn_ext_info->INFO.abrvod_param.fcem.length = src_pxcon_info->fcem.length;
                    memcpy(xconn_ext_info->INFO.abrvod_param.fcem.data,(char *)src_pxcon_info->fcem.data,data_length);
                }
            }

            if((src_pxcon_info->physical_content_id.physical_content_identifier != NULL) &&
               (xconn_ext_info->INFO.abrvod_param.physical_content_id.physical_content_identifier != NULL))
            {
                data_length = src_pxcon_info->physical_content_id.length;
                if((data_length > 0) && (data_length <= xconn_ext_info->INFO.abrvod_param.physical_content_id.length))
                {
                    xconn_ext_info->INFO.abrvod_param.physical_content_id.length = data_length;
                    strncpy((char *)xconn_ext_info->INFO.abrvod_param.physical_content_id.physical_content_identifier,\
                                (char *)src_pxcon_info->physical_content_id.physical_content_identifier,data_length);
                    xconn_ext_info->INFO.abrvod_param.physical_content_id.physical_content_identifier[data_length ] = '\0';
                }
            }

            strncpy((char *)xconn_ext_info->INFO.abrvod_param.content_type,(char *)src_pxcon_info->content_type,MAX_CONTENT_TYPE_LEN);
            xconn_ext_info->INFO.abrvod_param.content_type[MAX_CONTENT_TYPE_LEN -1] = '\0';

            xconn_ext_info->INFO.abrvod_param.delivery_type = API_MDM_CONTENT_DELIVERY_TYPE_HLSABR;

            if( Abrcontplayingsession[loop_count].abrcont_xcon_info.abrcont_vod_xcon_info.fcem.length > 0 )
            {
                xconn_ext_info->INFO.abrvod_param.flags = DRM;
            }

            /* Set initial playback position */
            xconn_ext_info->INFO.abrvod_param.initial_playback_position = this->position_in_ms;

            stat = X_OK;
            break;
        }
    }
    AbrcontPlayUnlock();
    return stat;
}


/*===========================================================================*/
 /* for now, returns only the content playback for the given xcon. this is required by core
    parameters
        xconnection - xcon for which the url is required
        xcon_type - xconnection type for extended info, currently unused
        xconn_ext_info - return param to hold the playback url */
/*===========================================================================*/
PUBFUNC XSTATUS AbrcontGetLiveXconInfo(_in_  XCONNECTION xconnection, _out_ XCONN_EXT_INFO *xconn_ext_info)
{
    XDEBUG_DEFINE_FUNC("AbrcontGetLiveXconInfo")

    XSTATUS               stat    = X_ERROR;
    UBYTE                 loop_count;
    USHORT                data_length;
    ABRCONTPLAY_SESSION   *this   = XNULL;
    ABR_LIVE_PARAM        *src_pxcon_info;

    if(xconn_ext_info == NULL)
    {
        return stat;
    }

    AbrcontPlayLock();

    for(loop_count = 0; loop_count < ABRCONTPLAY_MAX_SESSIONS; loop_count++)
    {
        if(xconnection == Abrcontplayingsession[loop_count].xcon)
        {
            this = &(Abrcontplayingsession[loop_count]);
            src_pxcon_info = (ABR_LIVE_PARAM *)&(this->abrcont_xcon_info.abrcont_live_xcon_info);

            strncpy((char *)(xconn_ext_info->INFO.abr_live_param.abrcontent_url),
                (char *)(this->content_url),MAX_URI_LEN);
            xconn_ext_info->INFO.abr_live_param.abrcontent_url[MAX_URI_LEN - 1] = '\0';

            xconn_ext_info->INFO.abr_live_param.offset_type  = this->origin;
            xconn_ext_info->INFO.abr_live_param.offset_in_ms = this->position_in_ms;

            if((src_pxcon_info->fcem.data != NULL) &&
               (xconn_ext_info->INFO.abr_live_param.fcem.data != NULL))
            {
                data_length = src_pxcon_info->fcem.length;
                if((data_length > 0) && (data_length <= xconn_ext_info->INFO.abr_live_param.fcem.length))
                {
                    memcpy(xconn_ext_info->INFO.abr_live_param.fcem.data,(char *)src_pxcon_info->fcem.data,data_length);
                    xconn_ext_info->INFO.abr_live_param.fcem.length = data_length;
                }
            }

            if((src_pxcon_info->physical_content_id.physical_content_identifier != NULL) && \
                        (xconn_ext_info->INFO.abr_live_param.physical_content_id.physical_content_identifier != NULL))
            {
                data_length = src_pxcon_info->physical_content_id.length;
                if((data_length > 0) && (data_length <= xconn_ext_info->INFO.abr_live_param.physical_content_id.length))
                {
                    strncpy((char *)xconn_ext_info->INFO.abr_live_param.physical_content_id.physical_content_identifier,(char *)src_pxcon_info->physical_content_id.physical_content_identifier, data_length);
                    xconn_ext_info->INFO.abr_live_param.physical_content_id.physical_content_identifier[data_length] = '\0';
                    xconn_ext_info->INFO.abr_live_param.physical_content_id.length = data_length;
                }
            }

            strncpy((char *)xconn_ext_info->INFO.abr_live_param.content_type, (char *)src_pxcon_info->content_type,MAX_CONTENT_TYPE_LEN);
            xconn_ext_info->INFO.abr_live_param.content_type[MAX_CONTENT_TYPE_LEN-1] = '\0';

            stat = X_OK;
            break;
        }
    }
    AbrcontPlayUnlock();

    XDEBUG_LOW_REPORT_1(0u,"Get XCON-INFO called for xconnection id[%d]", xconnection);
    return stat;
}

/*===========================================================================*/
   /*Dummy function definition to support uplayer call back function pointers. abrcont play requires no handling for this.*/
/*===========================================================================*/

PRVFUNC STATUS AbrcontExcCmd( PLAYER_SESSION_HANDLE player_handle, PLAYER_COMMAND cmd, void *cmd_data)
{
    XSTATUS stat = X_OK;

    if(player_handle == PLAYER_SESSION_HANDLE_INVALID)
    {
       return AbrcontPlayConvXstatToPlayerStat(ABRCONTPLAY_ERR_BAD_PARAM);
    }

    /* Dummy function defiinition as currently uplayer Exc command supports only frame capturing and abrcont playback dont support it.*/
    return stat;
}

/*===========================================================================*/
/*Description: Returns internal state of ABR cont Play session.
   Parameters:
        this - the session to query its state.
        pInternal_VODPlay_state - the current internal state of the session.
  Returns:*/
/*===========================================================================*/
PRVFUNC XSTATUS AbrcontGetFSMState( _in_ ABRCONTPLAY_SESSION *this,
                                    _out_ E_ABRCONTPLAY_STATES *pinternal_abrcont_state)
{
    XDEBUG_DEFINE_FUNC("VODPlayGetFSMState")

    XSTATUS stat        = X_OK;
    XUSHORT short_state = 0; /* the internal state of the session as stored by the FSM module */

    /* get state from the FSM */
    if (stat == X_OK) {
        stat = FSM_GetState (this ->fsm_handle, &short_state);
    }
    /* convert to enum variable size */
    if (stat == X_OK) {
        *pinternal_abrcont_state = short_state;
    }
    return stat;
}


/*===========================================================================*/
 /* for now, returns only whether playback stop has been requested or not
 *     parameters
 *             xconnection - xcon for which the url is required
 *             xpvr_ext_info - return param to hold the playback data */
/*===========================================================================*/
PUBFUNC XSTATUS AbrcontQueryPlayStatus(_in_  XCONNECTION xconnection, _out_ XPVR_EXT_INFO *xpvr_ext_info)
{
    XDEBUG_DEFINE_FUNC("AbrcontQueryPlayStatus")

    XSTATUS                stat            = X_ERROR;
    USHORT                 loop_count;
    ABRCONTPLAY_SESSION    *this   = XNULL;

    if(xpvr_ext_info == NULL)
    {
        return stat;
    }
    /* Not Locking since we are only assigning the value */
    for(loop_count = 0; loop_count < ABRCONTPLAY_MAX_SESSIONS; loop_count++)
    {
        if(xconnection == Abrcontplayingsession[loop_count].xcon)
        {
            this = &(Abrcontplayingsession[loop_count]);
            xpvr_ext_info->INFO.abr_is_stop_requested  = this->isStopRequested;
            stat = X_OK;
            break;
        }
    }
    return stat;
}

