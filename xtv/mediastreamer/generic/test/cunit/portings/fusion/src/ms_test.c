/* 
   Copyright (c) NDS Limited 2005 
   P R O P R I E T A R Y  & C O N F I D E N T I A L 
   The copyright of this code and related documentation together with 
   any other associated intellectual property rights are vested in 
   NDS Limited and may not be used except in accordance with the terms 
   of the licence that you have entered into with NDS Limited. 
   Use of this material without an express licence from NDS Limited 
   shall be an infringement of copyright and any other intellectual 
   property rights that may be incorporated with this material. 
*/

/** @addtogroup ms_test ms_test
 * @{
 */
/**
 * 
 * @file   ms_test.c
 * @author Adi Katz
 * @date   Tue Sep 20 14:40:46 2010
 * 
 * @brief  Porting of ms_test.h to FUSION environment
 * 
 * 
 */
/*****************************************************************************\
 \Include files								    
 \*****************************************************************************/
 
#define MSL_TUNE_TIMEOUT 30
#define MSL_CALL_TIMEOUT 60*10
/* system include files */							    
#include <string.h> /* for memcpy() */
#include <stdio.h> /* for sprintf() */
#include <pthread.h> /* for pthread_mutex calls */
#include <unistd.h> /* sleep() */
#include <assert.h>
/* #include <sys/types.h>
   #include <sys/stat.h> */
#include <fcntl.h>


/* project include files */						    
#include "ms_test.h"
#include "helpers.h"
#include "CUnit.h" /* for CU_FAIL - @todo remove it from here*/
#include "rec_params.h"
#include "xdebug.h"

#include "diag_log.h"
#include "nds/xstd.h"

#include "mcm_mediaconn.h"
#include "mcm_common.h"
#include "systemobject_common.h"
#include "systemobject.h"
#include "systemobject_eoci.h"
#include "systemlocator.h"
#include "msl_srv_stream.h"
#include "msl_srv_util.h"
#include "msl_srv_conn_record.h"
#include "msl_srv_conn_play.h"
#include "msl_srv_conn_live.h"
#include "msl_srv_mfs.h"
#include "msl_srv_mdm.h"
#include "msl_srv_bem.h"
#include "msl_srv_conn.h"
#include "msl_srv_conn_int.h"
#include "msl_srv_subst.h"
#include "msl_srv_conn_live.h"
#include "msl_srv_sysinit.h"
#include "msl_srv.h"
#include "sim_mock.h"
#include "msl_srv_db.h"
#include "systemconfig_common.h" /*for reading cfg files*/
#include "xi64_conversion.h"
#include "xtvtypes.h"


/* forward declaration from xdebug */
XSTATUS RUNTIME_SetLowestCompLevel(XUCHAR group_id, XUCHAR level);

/*****************************************************************************\
\Definitions								    
\*****************************************************************************/
#define MSL_SUBST_CFG_FILE_NAME "msl_subst.cfg"    /*@todo ask MSL for include, defined in _subst.c now */

#define MS_TEST_ASSERT(cond) if (!(cond)) printf("MS_TEST ERROR: %s\n", #cond);


#define MS_TEST_SEGMENT_NAME   "MS_TEST"
#define MS_TEST_TRACE_ALL ((uint32_t)DIAG_CMN_TRACE_FATAL    | \
			   (uint32_t)DIAG_CMN_TRACE_ERROR    | \
			   (uint32_t)DIAG_CMN_TRACE_WARN     | \
			   (uint32_t)DIAG_CMN_TRACE_INFO     | \
			   (uint32_t)DIAG_CMN_TRACE_FN_ENTRY | \
			   (uint32_t)DIAG_CMN_TRACE_FN_EXIT  | \
			   (uint32_t)DIAG_CMN_TRACE_EVENT    | \
			   (uint32_t)DIAG_CMN_TRACE_PARAMS   | \
			   (uint32_t)DIAG_CMN_TRACE_RETURN   )

#define MS_TEST_MAX_OPENED_SESSIONS (MS_MAX_CONCURRENT_MEDIA_CONNECTIONS)
#define MS_TEST_MAX_PATH			(255)
#define MS_TEST_MAX_FILENAME (50)

#define MSL_STORAGE_DB_SIZE (100) /* Hard coded for now. Must be "100" as per MSL API. Requested a define from MSL. */


typedef struct _RECORD_SESSION_PARAMS
{
    MSL_REC_PARAMS  msl_record_params;
} RECORD_SESSION_PARAMS;

typedef struct _LOCAL_PLAY_SESSION_PARAMS
{
    MSL_PLAY_PARAMS  msl_play_params;
} LOCAL_PLAY_SESSION_PARAMS;

typedef struct _NON_TS_PLAY_SESSION_PARAMS
{
    MCM_MEDIACONN_HANDLE   mcm_handle;
    uint32_t               mdm_handle;
    SYSTEMLOCATOR_Handle   source;
    SYSTEMLOCATOR_Handle   destination;
} NON_TS_PLAY_SESSION_PARAMS;

typedef struct _STREAM_FROM_NET_SESSION_PARAMS
{
    MCM_MEDIACONN_HANDLE   mcm_handle;
    uint32_t               mdm_handle;
    SYSTEMLOCATOR_Handle   source;
    SYSTEMLOCATOR_Handle   destination;
} STREAM_FROM_NET_SESSION_PARAMS;

typedef struct _LIVE_TO_NET_SESSION_PARAMS
{
    MCM_MEDIACONN_HANDLE   mcm_handle;
    uint32_t               mdm_handle;
    SYSTEMLOCATOR_Handle   source;
    SYSTEMLOCATOR_Handle   destination;
} LIVE_TO_NET_SESSION_PARAMS;

typedef struct _PLAY_TO_NET_SESSION_PARAMS
{
    MCM_MEDIACONN_HANDLE   	mcm_handle;
    char                        file_name[MAX_FILE_NAME];
} PLAY_TO_NET_SESSION_PARAMS;


typedef struct _SUBSTITUTION_SESSION_PARAMS
{
    MCM_MEDIACONN_HANDLE main_handle; 
    MSL_SUBST_PARAMS      msl_subst_params; 
} SUBSTITUTION_SESSION_PARAMS;

typedef struct _LIVE_SESSION_PARAMS
{
    MSL_LIVE_PARAMS msl_live_params; 
} LIVE_SESSION_PARAMS;

typedef struct _MS_TEST_SESSION_ENTRY
{
    MS_TEST_SESSION_TYPE      session_type;
    XBOOL                     is_entry_in_use;
    union {
 	RECORD_SESSION_PARAMS       	record_params;
	LOCAL_PLAY_SESSION_PARAMS   	play_params;
	NON_TS_PLAY_SESSION_PARAMS  	non_ts_play_params;
	PLAY_TO_NET_SESSION_PARAMS  	play_to_net_params;
	STREAM_FROM_NET_SESSION_PARAMS 	stream_from_net_params;
	SUBSTITUTION_SESSION_PARAMS     substitution_params;
	LIVE_SESSION_PARAMS             live_params; 
	LIVE_TO_NET_SESSION_PARAMS 	live_to_net_params;
    } u;

} MS_TEST_SESSION_ENTRY;

typedef struct _CHANNEL_PROPERTIES
{
    MS_TEST_CHANNEL_TYPE channel_type;
    char                *channel_name;
    MSL_SRV_STREAM_SVL   msl_service_id;
} CHANNEL_PROPERTIES;

/*****************************************************************************\
\Globals								    
\*****************************************************************************/

#define NumChannels (sizeof(ChannelPropertiesArray)/sizeof(CHANNEL_PROPERTIES))

static CHANNEL_PROPERTIES ChannelPropertiesArray[] =
{
    {
	MS_TEST_CHANNEL_TYPE_MPEG2_CLEAR,
	"mpeg2 clear travel", /* channel_name */
	MSL_MASTER_SRV_1
    },
    {
	MS_TEST_CHANNEL_TYPE_MPEG2_SCRAMBLED,
	/*	"mpeg2 scrambled monsters", */ /* channel_name */
	"mpeg2 high bitrate",
	MSL_MASTER_SRV_61
    },
    {
	MS_TEST_CHANNEL_TYPE_MPEG4_SCRAMBLED,
	"mpeg4 scrambled canal+", /* channel_name */
	MSL_MASTER_SRV_91
    },
    {
	MS_TEST_CHANNEL_TYPE_AUDIO_ONLY_CLEAR,
	"mpeg2 clear audio only", /* channel_name */
	MSL_MASTER_SRV_141
    },
    {
	MS_TEST_CHANNEL_TYPE_AUDIO_ONLY_SCRAMBLED,
	"mpeg2 scrambled audio only", /* channel_name */
	MSL_MASTER_SRV_151
    },
    {
	MS_TEST_CHANNEL_TYPE_MPEG4_CLEAR,
	"mpeg4 clear canal+ (not default on dek-tek)", /* channel_name */
	MSL_MASTER_SRV_31
    },
    {
	MS_TEST_CHANNEL_TYPE_LIVE_SD_FOR_SUBST,
	"live SD for subst",
	MSL_MASTER_SRV_1
    },
    {
	MS_TEST_CHANNEL_TYPE_ABR_LIVE,
	"Abr live channel",
	MSL_MASTER_SRV_161
    },
    {
	MS_TEST_CHANNEL_TYPE_ABR_VOD,
	"Abr live channel",
	MSL_MASTER_SRV_161
    }           
};

static MS_TEST_SESSION_ENTRY  sessions[MS_TEST_MAX_OPENED_SESSIONS];


static const char ms_test_storage_name[] = "ms_tests.stg";

static MCM_MEDIACONN_SESSION  	MsTestMcmSession    = MCM_MEDIACONN_SESSION_INVALID;	/* MCM session handle */

static int                              audio_offset = 0;
static int                              subs_offset = 0;

static int g_num_media_connections=0; /* needed for MS_TEST_SESSION_TYPE_PLAY_MS_DIRECTLY, until we use MSL play_to_net connection */
static MS_TEST_SPLICE_EVENT_MESSAGES s_ms_test_splice_event_cb = NULL; 
ms_test_nfy_eof_cb                      g_eof_nfy_cb = 0;

XDEBUG_DEFINE_FILE_INFO(200, "MS_TEST");

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
static MSL_SUBST_MODE  MsTestConvertModeToMslMode(MS_TEST_SUBST_MODE       strategy); 


static void MsTestMsoListener(MCM_MEDIACONN_HANDLE	mediaConnHandle, 
			      SYSTEMOBJECT_TYPE		msoType, 
			      SYSTEM_STATUS		msoStatus, 
			      SYSTEMOBJECT_HANDLE	msoHandle);

static MS_TEST_STATUS ConvertSystemStatusToMsTestStatus(SYSTEM_STATUS system_status);

static MS_TEST_SESSION MsTestGetNewSession(MS_TEST_SESSION_TYPE session_type);
static void MsTestReleaseSession(MS_TEST_SESSION session);

static MS_TEST_STATUS MS_TEST_PlaybackUserContentOpen(MS_TEST_SESSION ms_test_session, char *p_url);
static MS_TEST_STATUS MS_TEST_PlaybackUserContentClose(MS_TEST_SESSION ms_test_session);
static MS_TEST_STATUS MS_TEST_PlaybackUserContentStopAndFree(MS_TEST_SESSION ms_test_session);
static MS_TEST_STATUS MS_TEST_PlaybackUserContentPrepareAndStart(MS_TEST_SESSION ms_test_session);

/* Stream from net functions */
static MS_TEST_STATUS MS_TEST_PlaybackStreamFromNetOpen(MS_TEST_SESSION ms_test_session, char *p_url);
static MS_TEST_STATUS MS_TEST_PlaybackStreamFromNetClose(MS_TEST_SESSION ms_test_session);
static MS_TEST_STATUS MS_TEST_PlaybackStreamFromNetStopAndFree(MS_TEST_SESSION ms_test_session);
static MS_TEST_STATUS MS_TEST_PlaybackStreamFromNetPrepareAndStart(MS_TEST_SESSION ms_test_session);

static MS_TEST_STATUS MS_TEST_PlaybackAbrOpen(MS_TEST_SESSION ms_test_session, char *p_url, XBOOL is_live);
static MS_TEST_STATUS MS_TEST_PlaybackAbrClose(MS_TEST_SESSION ms_test_session);
static MS_TEST_STATUS MS_TEST_PlaybackAbrStopAndFree(MS_TEST_SESSION ms_test_session);
static MS_TEST_STATUS MS_TEST_PlaybackAbrPrepareAndStart(MS_TEST_SESSION ms_test_session);

static MS_TEST_SESSION FindSessionByMcon(MCM_MEDIACONN_HANDLE mediaConnHandle);

static MCM_MEDIACONN_HANDLE GetSessionMcmHandle(int session_id);

static MSL_SRV_STREAM_SVL MsTestChannelTypeToMslServicId(MS_TEST_CHANNEL_TYPE channel_type);

/* Part of play to net HACK */
static void	MsTestInitializeCatalog(void);
static MS_TEST_STATUS RunPlaybackMSDirectly(char *file_name, MS_TEST_SESSION test_session);
static MS_TEST_STATUS StopPlaybackMSDirectly(MS_TEST_SESSION ms_test_session);
static void	MslSrvInteractiveReleaseBooking(int32_t bookingId);
static pthread_mutex_t g_api_mutex; /* mutex for blocking until the async call to MS completes  */
void PBToNetResponseListener(MCM_MEDIACONN_HANDLE h_media_con,
			     MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
			     MSM_DEVICEMAN_Activity activity,
			     MSM_DEVICEMAN_STATUS status);
void PBToNetSpeedListener(MCM_MEDIACONN_HANDLE   h_media_con,
			  MSM_SP_NFY_REASON      nfy_reason,
			  MSM_SP_STATUS          status,
			  int32_t                speed);

void SharedPlannerServerResponseListener(MCM_MEDIACONN_HANDLE h_media_con,
			     MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
			     MSM_DEVICEMAN_Activity activity,
			     MSM_DEVICEMAN_STATUS status);
MS_TEST_STATUS StopSharedPlannerServer(MS_TEST_SESSION ms_test_session);
MS_TEST_STATUS RunSharedPlannerServer(char *file_name, MS_TEST_SESSION test_session);              
              
MS_TEST_SPLICE_EVENT MsmSpliceEventTypeToMsTestType(MSM_SPLICER_EVENT event_type); 
void MsmSplicerEventListener(MSM_SPLICER_EVENT_MESSAGE message); 
              

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/


/** @} end addtogroup ms_test
 */

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_Init(void)
{
    static int 			g_initialized 	    = 0;
    SYSTEM_STATUS		status = MSL_SRV_STATUS_OK;
    SYSINIT_API_ActivityState 	state  = 0; 

/*     DIAG_DECLARE_FUNCTION("MS_TEST_Init"); */
    XDEBUG_DEFINE_FUNC_INFO("MS_TEST_Init");
    
    printf(MS_TEST_PRINT_HEADER "MS_TEST_Init\n");
    
    if (g_initialized)
    {
	return MS_TEST_ERROR;
    }    

    memset(sessions, 0, sizeof(sessions));
   
    /* Switch STB to PVR state */
    status = MSL_SRV_SYSINIT_GetActivityState(&state);
    if (state != SYSINIT_API_ActivityStatePVR){
	status = MSL_SRV_SYSINIT_SetActivityState(SYSINIT_API_ActivityStateRequestPVR);
	sleep(5);
    }
    
    MSL_SRV_CONN_UnregisterMsoListener();
    status = MSL_SRV_CONN_RegisterMsoListener(MsTestMsoListener);
    assert(SYSTEM_STATUS_IS_OK(status));
    
    /* Open MCM session */
    status = MSL_SRV_CONN_OpenSession(&MsTestMcmSession);
    assert(SYSTEM_STATUS_IS_OK(status));

    status = MSL_SRV_CONN_RECORD_InitStorage((char*)ms_test_storage_name);
    MS_TEST_ASSERT(SYSTEM_STATUS_IS_OK(status));

    MsTestInitializeCatalog();

    g_initialized = 1;

    return MS_TEST_OK;
}

void MS_TEST_RegisterEofNfyCb(ms_test_nfy_eof_cb eof_nfy_cb)
{
    g_eof_nfy_cb = eof_nfy_cb;
}


MS_TEST_STATUS MS_TEST_GetOutputFileName(_out_ char* p_file_name)
{
    strcpy (p_file_name, "/host/fs/NDS/bin/mscunit");
    return MS_TEST_OK;
}


/*===========================================================================*/
MS_TEST_STATUS MS_TEST_DecreaseDebugLevel(void)
{
/* #if defined(DEBUG) */
/*     RUNTIME_SetLowestCompLevel(XDEBUG_G_DBG, XDEBUG_LEVEL_WARNING); */
/*     RUNTIME_SetLowestCompLevel(XDEBUG_G_XFS, XDEBUG_LEVEL_WARNING); */
/*     RUNTIME_SetLowestCompLevel(XDEBUG_G_XUTL, XDEBUG_LEVEL_WARNING); */
/*     RUNTIME_SetLowestCompLevel(XDEBUG_G_MDI, XDEBUG_LEVEL_WARNING); */
/*     RUNTIME_SetLowestCompLevel(XDEBUG_G_STB, XDEBUG_LEVEL_WARNING); */
/*     RUNTIME_SetLowestCompLevel(XDEBUG_G_MS, XDEBUG_LEVEL_WARNING); */
/* #endif */
    
    return MS_TEST_OK;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_IncreaseDebugLevel(void)
{
/* #if defined(DEBUG) */
/*     RUNTIME_SetLowestCompLevel(XDEBUG_G_DBG, XDEBUG_LEVEL_HIGH_REPORT); */
/*     RUNTIME_SetLowestCompLevel(XDEBUG_G_XFS, XDEBUG_LEVEL_HIGH_REPORT); */
/*     RUNTIME_SetLowestCompLevel(XDEBUG_G_XUTL, XDEBUG_LEVEL_HIGH_REPORT); */
/*     RUNTIME_SetLowestCompLevel(XDEBUG_G_MDI, XDEBUG_LEVEL_HIGH_REPORT); */
/*     RUNTIME_SetLowestCompLevel(XDEBUG_G_STB, XDEBUG_LEVEL_HIGH_REPORT); */
/*     RUNTIME_SetLowestCompLevel(XDEBUG_G_MS, XDEBUG_LEVEL_HIGH_REPORT); */
/* #endif */

    return MS_TEST_OK;
}



MS_TEST_STATUS MS_TEST_ValidateRecordedFileSize(char* file_name)
{
    printf(MS_TEST_PRINT_HEADER "-MS_TEST- MS_TEST_ValidateRecordedFileSize\n");
    /* @todo, get shrec name from the given file name and check XTTVFS_stat on it */

    return MS_TEST_OK;
}

MS_TEST_STATUS MS_TEST_LiveSubstBegin(
    MS_TEST_CHANNEL_TYPE         channel_type,
    int                          scenario_number,
    int                          switch_def_timeout_sec,
    int         		 *p_ms_test_session)
{
    SYSTEM_STATUS	status = MS_TEST_OK;
    
    *p_ms_test_session = MsTestGetNewSession(MS_TEST_SESSION_TYPE_LOCAL_LIVE);   
    sessions[*p_ms_test_session].u.substitution_params.msl_subst_params.mainMediaConnType = MCM_MEDIACONN_TYPE_LIVEVIEWING ; 
    sessions[*p_ms_test_session].u.substitution_params.msl_subst_params.scenarioNo = scenario_number; 
    sessions[*p_ms_test_session].u.substitution_params.msl_subst_params.masterSrv = MsTestChannelTypeToMslServicId(channel_type) ; 
    sessions[*p_ms_test_session].u.substitution_params.msl_subst_params.switchDefTimeSendingSec = switch_def_timeout_sec; 

#ifdef FUSION_DYNAMIC_TSA_SUPPORTED
    status = MSL_SRV_SUBST_Start(&sessions[*p_ms_test_session].u.substitution_params.msl_subst_params,&sessions[*p_ms_test_session].u.substitution_params.main_handle); 
#endif
    return ConvertSystemStatusToMsTestStatus(status);
}

MS_TEST_STATUS MS_TEST_PlaybackSubstBegin(
    char*                    filename,
    int                      scenario_number,
    int                      switch_def_timeout_sec,
    MS_TEST_SUBST_MODE       strategy, 
    int         	     *p_ms_test_session)
{
    SYSTEM_STATUS	status = MS_TEST_OK;

    *p_ms_test_session = MsTestGetNewSession(MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK);   

    sessions[*p_ms_test_session].u.substitution_params.msl_subst_params.mainMediaConnType = MCM_MEDIACONN_TYPE_PLAYBACK ; 
    sessions[*p_ms_test_session].u.substitution_params.msl_subst_params.scenarioNo = scenario_number; 
    sessions[*p_ms_test_session].u.substitution_params.msl_subst_params.mode = MsTestConvertModeToMslMode(strategy); 
    sessions[*p_ms_test_session].u.substitution_params.msl_subst_params.masterSrv = MSL_MASTER_SRV_1 ; 
    sessions[*p_ms_test_session].u.substitution_params.msl_subst_params.switchDefTimeSendingSec = switch_def_timeout_sec; 

    strcpy(sessions[*p_ms_test_session].u.substitution_params.msl_subst_params.playParams.fileName, filename);
    strcpy(sessions[*p_ms_test_session].u.substitution_params.msl_subst_params.playParams.storageName, ms_test_storage_name);

    sessions[*p_ms_test_session].u.substitution_params.msl_subst_params.playParams.speed = 1000; 
    sessions[*p_ms_test_session].u.substitution_params.msl_subst_params.playParams.positionMilSeconds = 0; 

#ifdef FUSION_DYNAMIC_TSA_SUPPORTED
    status = MSL_SRV_SUBST_Start(&sessions[*p_ms_test_session].u.substitution_params.msl_subst_params,&sessions[*p_ms_test_session].u.substitution_params.main_handle); 
#endif

    return ConvertSystemStatusToMsTestStatus(status);
}

MS_TEST_STATUS MS_TEST_PlaybackSubstSetSpeed(int ms_test_session, int speed) 
{
    SYSTEM_STATUS	status = MS_TEST_OK;

#ifdef FUSION_DYNAMIC_TSA_SUPPORTED
    status = MSL_SRV_SUBST_SetSpeed(GetSessionMcmHandle(ms_test_session), speed);
#endif
    return ConvertSystemStatusToMsTestStatus(status);
}

MS_TEST_STATUS MS_TEST_PlaybackSubstSetPosition(int ms_test_session, XLONG position) 
{
    SYSTEM_STATUS	status = MS_TEST_OK;

#ifdef FUSION_DYNAMIC_TSA_SUPPORTED
    status = MSL_SRV_SUBST_SetPosition(GetSessionMcmHandle(ms_test_session), position);
#endif
    return ConvertSystemStatusToMsTestStatus(status);
}


MS_TEST_STATUS MS_TEST_SubstEnd(int ms_test_session)
{
   SYSTEM_STATUS	  status = MS_TEST_OK;
#ifdef FUSION_DYNAMIC_TSA_SUPPORTED
   MCM_MEDIACONN_HANDLE mainHandle = sessions[ms_test_session].u.substitution_params.main_handle;
   status = MSL_SRV_SUBST_End(mainHandle); 
#endif
   return ConvertSystemStatusToMsTestStatus(status);
}

void MS_TEST_WaitForEndLiveScenario(int ms_test_session, uint32_t timeout, MS_TEST_STATUS* status)
{
    SYSTEM_STATUS local_status = MS_TEST_OK;
#ifdef FUSION_DYNAMIC_TSA_SUPPORTED
    MCM_MEDIACONN_HANDLE mainHandle   = sessions[ms_test_session].u.substitution_params.main_handle;
    MSL_SRV_SUBST_WaitForEndLiveScenario(mainHandle, timeout, &local_status); 
#endif
    *status = ConvertSystemStatusToMsTestStatus(local_status); 
}

MS_TEST_STATUS MS_TEST_RecordBegin(
    MS_TEST_CHANNEL_TYPE     channel_type,
    char                    *file_name,
    XULONG                   is_append,
    MS_TEST_SESSION          *p_ms_test_session)
{
    SYSTEM_STATUS	  status = MS_TEST_OK;
    MSL_REC_PARAMS        *p_msl_record_params = 0;

    MSL_SRV_STREAM_SVL msl_service_id = MsTestChannelTypeToMslServicId(channel_type);

    *p_ms_test_session = MsTestGetNewSession(MS_TEST_SESSION_TYPE_RECORD);
    p_msl_record_params = &(sessions[*p_ms_test_session].u.record_params.msl_record_params);

    if(*p_ms_test_session == MS_TEST_SESSION_ILLEGAL)
    {
	return MS_TEST_ERROR;
    }

    p_msl_record_params->recMod=(is_append)?MSL_RECORDING_MODE_APPEND:MSL_RECORDING_MODE_NORMAL;
    p_msl_record_params->mediaConnType=MCM_MEDIACONN_TYPE_RECORDING;
    strcpy(p_msl_record_params->fileName, file_name);
    strcpy(p_msl_record_params->storageName, ms_test_storage_name);
   
    printf(MS_TEST_PRINT_HEADER "MS_TEST_RecordOpen, session = %d, channel_type = %d,"
	   " file_name =%s is_append = %lu\n", *p_ms_test_session, channel_type, file_name, is_append);
   
    status = MSL_SRV_CONN_RECORD_Start(msl_service_id,
				       1,
				       0x66,
				       p_msl_record_params);

    printf(MS_TEST_PRINT_HEADER "returned from MSL_SRV_CONN_RECORD_Start with status = %d", status);

    return ConvertSystemStatusToMsTestStatus(status);
    
}

MS_TEST_STATUS MS_TEST_RecordEnd(MS_TEST_SESSION          ms_test_session)
{
    SYSTEM_STATUS	status = MS_TEST_OK;
    MSL_REC_PARAMS      *p_msl_record_params =&(sessions[ms_test_session].u.record_params.msl_record_params);
    
    status = MSL_SRV_CONN_RECORD_End(p_msl_record_params);
    printf(MS_TEST_PRINT_HEADER "returned from MSL_SRV_CONN_RECORD_End with status = %d", status);

    MsTestReleaseSession(ms_test_session);

    /* refersh the catalog - needed at start of playback */
    MsTestInitializeCatalog();
    
    return ConvertSystemStatusToMsTestStatus(status);
}


MS_TEST_STATUS MS_TEST_LiveToNetBegin(
    MS_TEST_CHANNEL_TYPE     	 channel_type,
    int 			 cm_id,
    int 			 uri_tag,
    MS_TEST_SESSION          	*p_ms_test_session)
{
    SYSTEM_STATUS	  	 status 	     = MS_TEST_OK;
    SYSTEMOBJECT_TYPE  		 dsi_type;
    SYSTEMOBJECT_HANDLE 	 dsi_handle;
    SYSTEMOBJECT_HANDLE 	 sci_handle;
    SYSTEMOBJECT_HANDLE 	 scsi_handle;
    SYSTEMOBJECT_HANDLE 	 psi_handle;
    SYSTEMOBJECT_HANDLE 	 ssi_handle;
    BROADCASTER_CONFIGURATION 	 broadcaster_configuration;
    JOB_CONCURRENT_INFO		 job_info;
    SYSTEM_EXCEPTION_Type	exception_type;

    MSL_SRV_STREAM_SVL msl_service_id = MsTestChannelTypeToMslServicId(channel_type);

    *p_ms_test_session = MsTestGetNewSession(MS_TEST_SESSION_TYPE_LIVE_TO_NET);
    
    if(*p_ms_test_session == MS_TEST_SESSION_ILLEGAL)
    {
	return MS_TEST_ERROR;
    }
    
    printf(MS_TEST_PRINT_HEADER "MS_TEST_LiveToNetOpen, session = %d, channel_type = %d,"
	   " \n", *p_ms_test_session, channel_type);
    
    /* start live to net connection*/

    cm_id = ((cm_id << 16) & 0xFFFF0000  ) + (uri_tag & 0x0000FFFF);

    status = MSL_SRV_CONN_PLAY_CreateNetworkDestLocator(cm_id,
							&sessions[*p_ms_test_session].u.live_to_net_params.destination);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_CONN_PLAY_CreateNetworkDestLocator failed");
    
    status = MSL_SRV_STREAM_CreateLocatorByServiceId(msl_service_id,
						     &sessions[*p_ms_test_session].u.live_to_net_params.source);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_STREAM_CreateLocatorByServiceId failed");
    
    status = MSL_SRV_STREAM_GetBroadcasterConfigurationByServiceId(
	msl_service_id, 
	&(broadcaster_configuration.transportStreamType),
	&(broadcaster_configuration.spectrumInversion), 
	&(broadcaster_configuration.carrierNetworkId));
	
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_STREAM_GetBroadcasterConfigurationByServiceId failed");

    status = MSL_SRV_STREAM_GetDsiObjectTypeByServiceId(msl_service_id, &dsi_type);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_STREAM_GetDsiObjectTypeByServiceId failed");

    status = MSL_SRV_STREAM_CreateMsoByServiceId(msl_service_id, dsi_type, &dsi_handle);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_STREAM_CreateMsoByServiceId failed");

    status = SimDeliveryMockSetMsoByLocator("blabla", 
					    sessions[*p_ms_test_session].u.live_to_net_params.source, 
					    dsi_handle);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "SimDeliveryMockSetMsoByLocator failed");

    status = SimDeliveryMockSetBroadcasterConfiguration(
	sessions[*p_ms_test_session].u.live_to_net_params.source, 
	broadcaster_configuration);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "SimDeliveryMockSetBroadcasterConfiguration failed");

    status = MSL_SRV_STREAM_CreateMsoByServiceId(msl_service_id, SYSTEMOBJECT_TYPE_SCI, &sci_handle);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_STREAM_CreateMsoByServiceId failed");

    status = SimDevicemanMockSetMsoByLocator (sessions[*p_ms_test_session].u.live_to_net_params.source, sci_handle);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "SimDevicemanMockSetMsoByLocator failed");
    
    status = SYSTEMOBJECT_Delete(sci_handle);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "SYSTEMOBJECT_Delete failed");

    status = SimDevicemanMockSetServiceIdByLocator(sessions[*p_ms_test_session].u.live_to_net_params.source, msl_service_id);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "SimDevicemanMockSetServiceIdByLocator failed");

    job_info.job_type		 = SYSTEMJOB_TYPE_LIVE_TO_HTTP;
    job_info.source_locator	 = sessions[*p_ms_test_session].u.live_to_net_params.source;
    job_info.destination_locator = sessions[*p_ms_test_session].u.live_to_net_params.destination;
    job_info.reuse_mdm_handle	 = MDM_HANDLE_INVALID;
    job_info.preserve_mdm_handle = MDM_HANDLE_INVALID;
    job_info.mdm_handle		 = MDM_HANDLE_INVALID;

    status = MSL_SRV_MDM_QueryConcurrency(job_info, &sessions[*p_ms_test_session].u.live_to_net_params.mdm_handle);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_MDM_QueryConcurrency failed");

    status = MSL_SRV_CONN_PLAY_Create_Ex(MsTestMcmSession,
					 sessions[*p_ms_test_session].u.live_to_net_params.source,
					 sessions[*p_ms_test_session].u.live_to_net_params.destination,
					 sessions[*p_ms_test_session].u.live_to_net_params.mdm_handle,
					 MCM_MEDIACONN_TYPE_LIVE_TO_HTTP,
					 &sessions[*p_ms_test_session].u.live_to_net_params.mcm_handle);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_CONN_PLAY_Create_Ex failed");

    /* preapre */
    status = MSL_SRV_CONN_LIVE_Prepare(sessions[*p_ms_test_session].u.live_to_net_params.mcm_handle);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_CONN_LIVE_Prepare failed");
    
    status = MSL_SRV_UTIL_TuneToService(sessions[*p_ms_test_session].u.live_to_net_params.mcm_handle, 10, &ssi_handle ); /* 10 sec timeout */
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_UTIL_TuneToService failed");
    
    status = SYSTEMOBJECT_Delete(ssi_handle);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "SYSTEMOBJECT_Delete failed");

    status= MSL_SRV_CONN_LIVE_WaitForMso(sessions[*p_ms_test_session].u.live_to_net_params.mcm_handle,
					 SYSTEMOBJECT_TYPE_SCI, 
					 SYSTEMOBJECT_STATUS_OK, 
					 20,
					 &sci_handle);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_CONN_LIVE_WaitForMso failed");
    
    status = MSL_SRV_STREAM_CreateSCSIbySCI(sci_handle, &scsi_handle);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_STREAM_CreateSCSIbySCI failed");
 
    status = MSL_SRV_CONN_LIVE_SetMso(sessions[*p_ms_test_session].u.live_to_net_params.mcm_handle, scsi_handle);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_CONN_LIVE_SetMso failed");
    
    status = MSL_SRV_CONN_LIVE_WaitForMso(sessions[*p_ms_test_session].u.live_to_net_params.mcm_handle,
					  SYSTEMOBJECT_TYPE_PSI, 
					  SYSTEMOBJECT_STATUS_OK, 
					  30,
					  &psi_handle);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_CONN_LIVE_WaitForMso failed");
    
    
/* #TODO: make this work when scramled needed */
/* # status, isValid = MSL_SRV_UTIL_ValidateSystemObject(casiHandle, self.gateway.MSL_SRV_VALID_AUTHORIZED) */
/* # MSL_ASSERT(status==MSL.MSL_SRV_STATUS_OK, "gateway.UTIL_ValidateSystemObject failed") */
/* # status = self.gateway.SYSTEMOBJECT_Delete(casiHandle) */
/* # MSL_ASSERT(status==MSL.SYSTEMOBJECT_STATUS_OK, "gateway.SYSTEMOBJECT_Delete failed") */
    
/*         if not self.autoRestart: */

    status = MSL_SRV_CONN_PLAY_WaitForState(sessions[*p_ms_test_session].u.live_to_net_params.mcm_handle,
					    MCM_MEDIACONN_STATE_PREPARED,
					    MSL_CALL_TIMEOUT,
					    &exception_type);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_CONN_LIVE_WaitForState failed");

    status = SYSTEMOBJECT_Delete(psi_handle);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "SYSTEMOBJECT_Delete failed");

    status = SYSTEMOBJECT_Delete(scsi_handle);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetBegin",
		    "SYSTEMOBJECT_Delete failed");

/* @todo when we wish to pass PAT & PMT to the client side, use these functions*/
/*         status = MSL_SRV_GetPATDetails(SYSTEMOBJECT_PSI_BA_MAX_BYTES,pat_details); */
/*         MSL_ASSERT(status==MSL.SIM_DEVICEMAN_STATUS_OK, "gateway.GetPATDetails failed") */
        
/*         status = MSL_SRV_GetPMTDetails(SYSTEMOBJECT_PSI_BA_MAX_BYTES, pmt_details); */
/*         MSL_ASSERT(status==MSL.SIM_DEVICEMAN_STATUS_OK, "gateway.GetPMTDetails failed") */


    status = MSL_SRV_CONN_LIVE_Run(sessions[*p_ms_test_session].u.live_to_net_params.mcm_handle);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetBegin",
		    "MSL_SRV_CONN_LIVE_Run failed");

    printf(MS_TEST_PRINT_HEADER "returned from LIVE_TO_NET_Start with status = %d", status);

    return ConvertSystemStatusToMsTestStatus(status);
    
}

MS_TEST_STATUS MS_TEST_LiveToNetEnd(MS_TEST_SESSION          ms_test_session)
{
    SYSTEM_STATUS		status 	   = MS_TEST_OK;
    SYSTEM_EXCEPTION_Type	exception_type;
    MCM_MEDIACONN_HANDLE 	mcm_hanlde = GetSessionMcmHandle(ms_test_session);

    printf(MS_TEST_PRINT_HEADER "MS_TEST_LiveToNetEnd, session = %d, \n", ms_test_session);


    status = MSL_SRV_CONN_LIVE_Stop(mcm_hanlde);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetEnd",
		    "MSL_SRV_CONN_LIVE_Stop failed");
        
    status = MSL_SRV_CONN_LIVE_WaitForState(mcm_hanlde,
					    MCM_MEDIACONN_STATE_STOPPED, 
					    10,
					    &exception_type);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetEnd",
		    "MSL_SRV_CONN_LIVE_WaitForState failed");

    status = MSL_SRV_CONN_LIVE_Free(mcm_hanlde);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetEnd",
		    "MSL_SRV_CONN_LIVE_Free failed");

    status = MSL_SRV_CONN_LIVE_WaitForState(mcm_hanlde,
					    MCM_MEDIACONN_STATE_FREED, 
					    10,
					    &exception_type);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetEnd",
		    "MSL_SRV_CONN_LIVE_WaitForState failed");

    status = MSL_SRV_CONN_LIVE_Destroy(mcm_hanlde);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetEnd",
		    "MSL_SRV_CONN_LIVE_Destroy failed");

    status = SimDeliveryMockReleaseLocator("blabla", sessions[ms_test_session].u.live_to_net_params.source);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetEnd",
		    "SimDeliveryMockReleaseLocator failed");
    sessions[ms_test_session].u.live_to_net_params.source = NULL;
    
    status = SimDevicemanMockReleaseLocator(sessions[ms_test_session].u.live_to_net_params.source);
/* wait for ilya's fix for same channel problems */
/* 		MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK, */
/* 				"MS_TEST_LiveToNetEnd", */
/* 				"SimDevicemanMockReleaseLocator failed"); */
    
    
    
    status = SYSTEMLOCATOR_Delete(sessions[ms_test_session].u.live_to_net_params.destination);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_LiveToNetEnd",
		    "SYSTEMLOCATOR_Delete failed");

    sessions[ms_test_session].u.live_to_net_params.destination = NULL;

    status = MSL_SRV_MDM_DeleteMdmHandle(sessions[ms_test_session].u.live_to_net_params.mdm_handle);
    MS_CUNIT_ASSERT(status== MSL_SRV_STATUS_OK,
		    "MS_TEST_LiveToNetEnd",
		    "MSL_SRV_MDM_DeleteMdmHandle failed");
    sessions[ms_test_session].u.live_to_net_params.mdm_handle = NULL;


    printf(MS_TEST_PRINT_HEADER "returned from LIVE_TO_NET_End with status = %d", status);

    MsTestReleaseSession(ms_test_session);

    /* refersh the catalog - needed at start of playback */
    MsTestInitializeCatalog();
    
    return ConvertSystemStatusToMsTestStatus(status);
}



MS_TEST_STATUS MS_TEST_PlaybackBegin(
    MS_TEST_SESSION_TYPE 	 session_type,
    char	    		*file_name,
    int          		 speed,
    MS_TEST_SEEK_MODE 	 	 seek_mode,
    int          		 position,
    int         		*p_ms_test_session)
{
    SYSTEM_STATUS   	 status 	   = MS_TEST_OK;
    MSL_PLAY_PARAMS     *p_msl_play_params = 0;
    MSM_POSITION 	 msm_position; 
    int                  adapted_position;

    printf(MS_TEST_PRINT_HEADER "MS_TEST_PlaybackBegin, session = %d, file_name =%s "
	   "speed = %d, seek_mode = %d, position = %d \n", 
	   *p_ms_test_session, 
	   file_name, 
	   speed,
	   seek_mode,
	   position);

    *p_ms_test_session = MsTestGetNewSession(session_type);   
    p_msl_play_params = &(sessions[*p_ms_test_session].u.play_params.msl_play_params);

    if(*p_ms_test_session == MS_TEST_SESSION_ILLEGAL)
    {
	return MS_TEST_ERROR;
    }

    switch (session_type)
    {
	case MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK:
	    memset(p_msl_play_params, 0, sizeof(MSL_PLAY_PARAMS));
	    strcpy(p_msl_play_params->storageName, ms_test_storage_name);
	    strcpy(p_msl_play_params->fileName, file_name);
	    
	    switch (seek_mode)
	    {
		case MS_TEST_SEEK_START:
		    msm_position.vfile_offset_msec.relative_to = MSM_REF_POINT_VSTART;
		    adapted_position = position;
		    break;
		case MS_TEST_SEEK_CURRENT:
		    msm_position.vfile_offset_msec.relative_to = MSM_REF_POINT_CURRENT;
		    adapted_position = position;
		    break;
		case MS_TEST_SEEK_END:
		    msm_position.vfile_offset_msec.relative_to = MSM_REF_POINT_VEND;
		    adapted_position = position * -1; /* see comment on MS_TEST_SEEK_END definition */
		    break;
	    }

	    msm_position.vfile_offset_msec.offset = (xint64_t)adapted_position;
	    msm_position.abs_position_msec=0;
	    msm_position.utc=0;
	    msm_position.abs_bytes=0;
	    
	    status = MSL_SRV_CONN_PLAY_StartSetPosAndSpeed(MSM_UNIT_V_OFFSET,msm_position,speed,p_msl_play_params);	        

	    break;
	case MS_TEST_SESSION_TYPE_NON_TS_PLAYBACK:
	    status = MS_TEST_PlaybackUserContentOpen(*p_ms_test_session, file_name);
	    MS_TEST_ASSERT(status == MS_TEST_OK);

	    if (status == MS_TEST_OK)
	    {
		status = MS_TEST_SetSpeed(*p_ms_test_session,
					  speed /* speed */);
		MS_TEST_ASSERT(status == MS_TEST_OK);

		status = MS_TEST_Seek(*p_ms_test_session,
				      position, /* offset */
				      seek_mode /* seek mode */);
		MS_TEST_ASSERT(status == MS_TEST_OK);

		status = MS_TEST_PlaybackUserContentPrepareAndStart(*p_ms_test_session);
		MS_TEST_ASSERT(status == MS_TEST_OK);
	    }
	    else
	    {
		MS_TEST_ASSERT(0);
		/* MS_CU_FAIL("MS_TEST_PlaybackUserContentOpen failed"); */
	    }

	    break;
	case MS_TEST_SESSION_TYPE_STREAM_FROM_NET:
	    status = MS_TEST_PlaybackStreamFromNetOpen(*p_ms_test_session, file_name);
	    assert(status == MS_TEST_OK);

	    if (status == MS_TEST_OK)
	    {
		status = MS_TEST_PlaybackStreamFromNetPrepareAndStart(*p_ms_test_session);
		assert(status == MS_TEST_OK);
	    }
	    else
	    {
		assert(0);
		/* MS_CU_FAIL("MS_TEST_PlaybackStreamFromNetOpen failed"); */
	    }

	    break;
	case MS_TEST_SESSION_TYPE_STREAM_ABR_LIVE:	    
	    status = MS_TEST_PlaybackAbrOpen(*p_ms_test_session, file_name, XTRUE);
	    assert(status == MS_TEST_OK);
	    
	    if (status == MS_TEST_OK)
	    {
		status = MS_TEST_PlaybackAbrPrepareAndStart(*p_ms_test_session);
		assert(status == MS_TEST_OK);
	    }
	    else
	    {
		assert(0);
	    }
	    
	    break;
	case MS_TEST_SESSION_TYPE_STREAM_ABR_VOD:

	    status = MS_TEST_PlaybackAbrOpen(*p_ms_test_session, file_name, XFALSE);
	    assert(status == MS_TEST_OK);
	    
	    if (status == MS_TEST_OK)
	    {
		status = MS_TEST_PlaybackAbrPrepareAndStart(*p_ms_test_session);
		assert(status == MS_TEST_OK);
	    }
	    else
	    {
		assert(0);
	    }

	    break;
	case MS_TEST_SESSION_TYPE_PLAY_MS_DIRECTLY:
	    status = RunPlaybackMSDirectly(file_name, *p_ms_test_session);
	    return status;
	    break;
	case MS_TEST_SESSION_TYPE_SHARED_PLANNER_SERVER:
	    status = RunSharedPlannerServer(file_name, *p_ms_test_session);
	    break;
	case MS_TEST_SESSION_TYPE_SHARED_PLANNER_CLIENT:
	    status = MS_TEST_PlaybackStreamFromNetOpen(*p_ms_test_session, file_name);
	    assert(status == MS_TEST_OK);

	    if (status == MS_TEST_OK)
	    {
		status = MS_TEST_PlaybackStreamFromNetPrepareAndStart(*p_ms_test_session);
		assert(status == MS_TEST_OK);
	    }
	    else
	    {
		assert(0);
	    }
	    break;
	default:
	    MS_TEST_ASSERT(0);
	    break;
    }
    
    return ConvertSystemStatusToMsTestStatus(status);

}

MS_TEST_STATUS MS_TEST_PlaybackEnd(int ms_test_session)
{
    SYSTEM_STATUS   status = MS_TEST_OK;
    
    switch(sessions[ms_test_session].session_type)
    {
	case MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK:
	    status = MSL_SRV_CONN_PLAY_End(&(sessions[ms_test_session].u.play_params.msl_play_params));
	    MS_TEST_ASSERT(ConvertSystemStatusToMsTestStatus(status) == MS_TEST_OK);
	    break;

	case MS_TEST_SESSION_TYPE_NON_TS_PLAYBACK:
	    status = MS_TEST_PlaybackUserContentStopAndFree(ms_test_session);
	    MS_TEST_ASSERT(status == MS_TEST_OK);
	    
	    status = MS_TEST_PlaybackUserContentClose(ms_test_session);
	    MS_TEST_ASSERT(status == MS_TEST_OK);

	    break;
	case MS_TEST_SESSION_TYPE_PLAY_MS_DIRECTLY:
	    status = StopPlaybackMSDirectly(ms_test_session);
	    MS_TEST_ASSERT(status == MS_TEST_OK);
	    break;
	case MS_TEST_SESSION_TYPE_STREAM_FROM_NET:
	    status = MS_TEST_PlaybackStreamFromNetStopAndFree(ms_test_session);
	    assert(status == MS_TEST_OK);
	    
	    status = MS_TEST_PlaybackStreamFromNetClose(ms_test_session);
	    assert(status == MS_TEST_OK);

	    break;
	case MS_TEST_SESSION_TYPE_STREAM_ABR_LIVE:
	case MS_TEST_SESSION_TYPE_STREAM_ABR_VOD:	    	    
	    status = MS_TEST_PlaybackAbrStopAndFree(ms_test_session);
	    assert(status == MS_TEST_OK);
	    
	    status = MS_TEST_PlaybackAbrClose(ms_test_session);
	    assert(status == MS_TEST_OK);
	    break;
    case MS_TEST_SESSION_TYPE_SHARED_PLANNER_SERVER:
	    status = StopSharedPlannerServer(ms_test_session);
        break;
	case MS_TEST_SESSION_TYPE_SHARED_PLANNER_CLIENT:
	    status = MS_TEST_PlaybackStreamFromNetStopAndFree(ms_test_session);
	    assert(status == MS_TEST_OK);

	    if (status == MS_TEST_OK)
	    {
	    status = MS_TEST_PlaybackStreamFromNetClose(ms_test_session);
            assert(status == MS_TEST_OK);
	    }
	    else
	    {
            assert(0);
	    }
        break;
        default:
	    break;
    }
    
    MsTestReleaseSession(ms_test_session);

    return ConvertSystemStatusToMsTestStatus(status);
}


void MS_TEST_EnumerateRecordings(recording_enumeration_callback callback)
{
    int                 i;
    static MSL_STORAGE_DB storage[MSL_STORAGE_DB_SIZE]; /* Hard coded for now. Must be "100" as per MSL API. Requested a define from MSL. */

    /* empty entries can be identified only by being "zeroed"  */
    memset(storage, 0, sizeof(storage));

    /* read from storage */
    MSL_SRV_CONN_RECORD_GetStorage((char *)ms_test_storage_name, storage, sizeof(storage)/sizeof(MSL_STORAGE_DB));

    for (i=0; i< MSL_STORAGE_DB_SIZE; i++)
    {
	if (storage[i].fileName[0] != 0)
	{
	    callback(storage[i].fileName);
	}
    }
}

/***************************************************************************** \
\ Private functions
\*****************************************************************************/

static MS_TEST_STATUS MS_TEST_PlaybackUserContentOpen(MS_TEST_SESSION ms_test_session, char *p_url)
{
#ifdef ENABLE_PLAY_FROM_NON_TS

    JOB_CONCURRENT_INFO		job_info;
    
    printf(MS_TEST_PRINT_HEADER "MS_TEST_PlaybackUserContentOpen\n");
    printf(MS_TEST_PRINT_HEADER "URL[%s].\n", p_url);

    sessions[ms_test_session].u.non_ts_play_params.mdm_handle = MDM_HANDLE_INVALID;

    if (MSL_SRV_CONN_PLAY_CreateURILocator(p_url, &sessions[ms_test_session].u.non_ts_play_params.source) != MSL_SRV_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "Failed to create URI locator\n");
	return MS_TEST_ERROR;
    }		     

    if (MSL_SRV_BEM_CreateDestLocator(1, &sessions[ms_test_session].u.non_ts_play_params.destination) != MSL_SRV_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "Failed to create BEM dest locator\n");
	return MS_TEST_ERROR;
    }

    job_info.job_type		 = SYSTEMJOB_TYPE_PLAY_FROM_HORIZONTAL_FILE;
    job_info.source_locator	 = sessions[ms_test_session].u.non_ts_play_params.source;
    job_info.destination_locator = sessions[ms_test_session].u.non_ts_play_params.destination;
    job_info.reuse_mdm_handle	 = MDM_HANDLE_INVALID;
    job_info.preserve_mdm_handle = MDM_HANDLE_INVALID;
    job_info.mdm_handle		 = MDM_HANDLE_INVALID;
    if (MSL_SRV_MDM_QueryConcurrency(job_info, &sessions[ms_test_session].u.non_ts_play_params.mdm_handle) != MSL_SRV_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_MDM_QueryConcurrency Failed.\n");
	return MS_TEST_ERROR;
    }

    /* create connection */
    if (MSL_SRV_CONN_PLAY_Create_Ex(MsTestMcmSession,
				    sessions[ms_test_session].u.non_ts_play_params.source,
				    sessions[ms_test_session].u.non_ts_play_params.destination,
				    sessions[ms_test_session].u.non_ts_play_params.mdm_handle,
				    MCM_MEDIACONN_TYPE_PLAY_FROM_HORIZONTAL_FILE,
				    &sessions[ms_test_session].u.non_ts_play_params.mcm_handle) != MSL_SRV_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_Create_Ex Failed.\n");
	return MS_TEST_ERROR;
    }
    
    return MS_TEST_OK;
#else
    printf(MS_TEST_PRINT_HEADER "user content playback not supported\n");
    return MS_TEST_ERROR;
#endif
}

/*===========================================================================*/
static MS_TEST_STATUS MS_TEST_PlaybackUserContentPrepareAndStart(MS_TEST_SESSION ms_test_session)
{
#ifdef ENABLE_PLAY_FROM_NON_TS

    SYSTEM_STATUS		status 	      = MSL_SRV_STATUS_OK;
    SYSTEM_EXCEPTION_Type	exception_type;
    SYSTEMOBJECT_HANDLE		msci_handle;
    SYSTEMOBJECT_HANDLE         scsi_handle;
    MCM_MEDIACONN_HANDLE        mcm_handle = GetSessionMcmHandle(ms_test_session);
    
    printf(MS_TEST_PRINT_HEADER "MS_TEST_PlaybackUserContentPrepareAndStart\n");

    /* prepare */
    status = MSL_SRV_CONN_PLAY_Prepare(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_Prepare Failed.\n");
	return MS_TEST_ERROR;
    }

    status = MSL_SRV_CONN_PLAY_WaitForMso(mcm_handle,
					  SYSTEMOBJECT_TYPE_MSCI,
					  SYSTEMOBJECT_STATUS_OK,
					  MSL_CALL_TIMEOUT,
					  &msci_handle);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_WaitForMso Failed.\n");
        return MS_TEST_ERROR;
    }


    status = MSL_SRV_STREAM_CreateSCSIbyMSCI(msci_handle,&scsi_handle);
    if (status != MSL_SRV_STATUS_OK){
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_STREAM_CreateSCSIbyMSCI Failed.\n");
	return MS_TEST_ERROR;
    }

    if (audio_offset != 0)    
    {
	printf("setting audio offset to %d\n", audio_offset);
	status = SYSTEMOBJECT_SetInteger(scsi_handle,
					 SYSTEMOBJECT_SCSI_PROPID_I_AUDIO_OFFSET,
					 audio_offset);
	
	if (!SYSTEM_STATUS_IS_OK(status))
	{
	    printf(MS_TEST_PRINT_HEADER "SYSTEMOBJECT_SetInteger (audio offset) failed\n");
	    return MS_TEST_ERROR;
	}
    }

    if (subs_offset != 0)
    {
	printf("setting subtitles offset to %d\n", subs_offset);
	status = SYSTEMOBJECT_SetInteger(scsi_handle,
					 SYSTEMOBJECT_SCSI_PROPID_I_SUBTITLES_OFFSET,
					 subs_offset);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
	    printf(MS_TEST_PRINT_HEADER "SYSTEMOBJECT_SetInteger (subs offset) failed\n");
	    return MS_TEST_ERROR;
	}
    }

            
    status = MSL_SRV_CONN_PLAY_SetMso(mcm_handle, scsi_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_SetMso Failed.\n");
	return MS_TEST_ERROR;
    }

    
    
    status = MSL_SRV_CONN_PLAY_WaitForState(mcm_handle,
					    MCM_MEDIACONN_STATE_PREPARED,
					    MSL_CALL_TIMEOUT,
					    &exception_type);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_WaitForState Failed.\n");
	return MS_TEST_ERROR;
    }
    /* run */
    status = MSL_SRV_CONN_PLAY_Run(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_Run Failed.\n");
	return MS_TEST_ERROR;
    }
    status = MSL_SRV_CONN_PLAY_WaitForState(mcm_handle,
					    MCM_MEDIACONN_STATE_RUNNING,
					    MSL_CALL_TIMEOUT,
					    &exception_type);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_WaitForState Failed.\n");
	return MS_TEST_ERROR;
    }
    status = MSL_SRV_BEM_MakeVisible(true);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_BEM_MakeVisible Failed.\n");
	return MS_TEST_ERROR;
    }
    
    return ConvertSystemStatusToMsTestStatus(status);
#else
    printf(MS_TEST_PRINT_HEADER "user content playback not supported\n");
    return MS_TEST_ERROR;
#endif

}


/*===========================================================================*/
static MS_TEST_STATUS MS_TEST_PlaybackUserContentStopAndFree(MS_TEST_SESSION ms_test_session)
{
#ifdef ENABLE_PLAY_FROM_NON_TS

    SYSTEM_STATUS		status 	      = MSL_SRV_STATUS_OK;
    SYSTEM_EXCEPTION_Type	exception_type;
    MCM_MEDIACONN_HANDLE        mcm_handle =  GetSessionMcmHandle(ms_test_session);
    
    printf(MS_TEST_PRINT_HEADER "MS_TEST_PlaybackUserContentStopAndFree\n");
 
    status = MSL_SRV_CONN_PLAY_Stop(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_Stop Failed.\n");
		return MS_TEST_ERROR;
    }
    status = MSL_SRV_CONN_PLAY_WaitForState(mcm_handle,
					    MCM_MEDIACONN_STATE_STOPPED,
					    MSL_CALL_TIMEOUT,
					    &exception_type);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_WaitForState Failed.\n");
	return MS_TEST_ERROR;
    }
    status = MSL_SRV_CONN_PLAY_Free(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_Free Failed.\n");
	return MS_TEST_ERROR;
    }
    status = MSL_SRV_CONN_PLAY_WaitForState(mcm_handle,
					    MCM_MEDIACONN_STATE_FREED,
					    MSL_CALL_TIMEOUT,
					    &exception_type);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_WaitForState Failed.\n");
	return MS_TEST_ERROR;
    }
      
    return ConvertSystemStatusToMsTestStatus(status);
#else
    printf(MS_TEST_PRINT_HEADER "user content playback not supported\n");
    return MS_TEST_ERROR;
#endif

}


/*===========================================================================*/
static MS_TEST_STATUS MS_TEST_PlaybackUserContentClose(MS_TEST_SESSION ms_test_session)
{
#ifdef ENABLE_PLAY_FROM_NON_TS

    SYSTEM_STATUS		status 	      = MSL_SRV_STATUS_OK;
    MCM_MEDIACONN_HANDLE        mcm_handle =  GetSessionMcmHandle(ms_test_session);
    
    printf(MS_TEST_PRINT_HEADER "MS_TEST_PlaybackUserContentClose\n");

    status = MSL_SRV_CONN_PLAY_Destroy(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_Destroy Failed.\n");
	return MS_TEST_ERROR;
    }
    status = MSL_SRV_MDM_DeleteMdmHandle(sessions[ms_test_session].u.non_ts_play_params.mdm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_MDM_DeleteMdmHandle Failed.\n");
	return MS_TEST_ERROR;
    }
    status = SYSTEMLOCATOR_Delete(sessions[ms_test_session].u.non_ts_play_params.source);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "SYSTEMLOCATOR_Delete Failed.\n");
	return MS_TEST_ERROR;
    }
    status = SYSTEMLOCATOR_Delete(sessions[ms_test_session].u.non_ts_play_params.destination);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "SYSTEMLOCATOR_Delete Failed.\n");
	return MS_TEST_ERROR;
    }

    return ConvertSystemStatusToMsTestStatus(status);
#else
    printf(MS_TEST_PRINT_HEADER "user content playback not supported\n");
    return MS_TEST_ERROR;
#endif
}



static MS_TEST_STATUS MS_TEST_PlaybackStreamFromNetOpen(MS_TEST_SESSION ms_test_session, char *p_url)
{

    printf(MS_TEST_PRINT_HEADER "MS_TEST_PlaybackStreamFromNetOpen\n");
    printf(MS_TEST_PRINT_HEADER "URL[%s].\n", p_url);
    uint32_t cmid = 123;
    JOB_CONCURRENT_INFO		job_info;

    sessions[ms_test_session].u.stream_from_net_params.mdm_handle = MDM_HANDLE_INVALID;

    /* @todo, this msl function assuems the ip is less then 40 char and adds "http://" and ":80/msl". 
       in order to use it without eclipse - need to talk with msl team */
    if (MSL_SRV_CONN_PLAY_CreateNetworkSrcLocator(p_url,cmid, &sessions[ms_test_session].u.stream_from_net_params.source) != MSL_SRV_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "Failed to create URI locator\n");
	return MS_TEST_ERROR;
    } 

    if (MSL_SRV_BEM_CreateDestLocator(1, &sessions[ms_test_session].u.stream_from_net_params.destination) != MSL_SRV_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "Failed to create BEM dest locator\n");
	return MS_TEST_ERROR;
    }

    job_info.job_type		 = SYSTEMJOB_TYPE_STREAM_FROM_HTTP;
    job_info.source_locator	 = sessions[ms_test_session].u.stream_from_net_params.source;
    job_info.destination_locator = sessions[ms_test_session].u.stream_from_net_params.destination;
    job_info.reuse_mdm_handle	 = MDM_HANDLE_INVALID;
    job_info.preserve_mdm_handle = MDM_HANDLE_INVALID;
    job_info.mdm_handle		 = MDM_HANDLE_INVALID;
    if (MSL_SRV_MDM_QueryConcurrency(job_info, &sessions[ms_test_session].u.stream_from_net_params.mdm_handle) != MSL_SRV_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_MDM_QueryConcurrency Failed.\n");
	return MS_TEST_ERROR;
    }

    /* create connection */
    if (MSL_SRV_CONN_PLAY_Create_Ex(MsTestMcmSession,
				    sessions[ms_test_session].u.stream_from_net_params.source,
				    sessions[ms_test_session].u.stream_from_net_params.destination,
				    sessions[ms_test_session].u.stream_from_net_params.mdm_handle,
				    MCM_MEDIACONN_TYPE_STREAM_FROM_HTTP,
				    &sessions[ms_test_session].u.stream_from_net_params.mcm_handle) != MSL_SRV_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_Create_Ex Failed.\n");
	return MS_TEST_ERROR;
    }
    
    return MS_TEST_OK;
}

static MS_TEST_STATUS MS_TEST_PlaybackStreamFromNetClose(MS_TEST_SESSION ms_test_session)
{

    SYSTEM_STATUS		status 	      = MSL_SRV_STATUS_OK;
    MCM_MEDIACONN_HANDLE        mcm_handle =  GetSessionMcmHandle(ms_test_session);
    
    printf(MS_TEST_PRINT_HEADER "MS_TEST_PlaybackStreamFromNetClose\n");

    status = MSL_SRV_CONN_PLAY_Destroy(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_Destroy Failed.\n");
	return MS_TEST_ERROR;
    }
    status = MSL_SRV_MDM_DeleteMdmHandle(sessions[ms_test_session].u.stream_from_net_params.mdm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_MDM_DeleteMdmHandle Failed.\n");
	return MS_TEST_ERROR;
    }
    status = SYSTEMLOCATOR_Delete(sessions[ms_test_session].u.stream_from_net_params.source);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "SYSTEMLOCATOR_Delete Failed.\n");
	return MS_TEST_ERROR;
    }
    status = SYSTEMLOCATOR_Delete(sessions[ms_test_session].u.stream_from_net_params.destination);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "SYSTEMLOCATOR_Delete Failed.\n");
	return MS_TEST_ERROR;
    }

    return ConvertSystemStatusToMsTestStatus(status);
}

static MS_TEST_STATUS MS_TEST_PlaybackStreamFromNetPrepareAndStart(MS_TEST_SESSION ms_test_session)
{
    SYSTEM_STATUS		status 	      = MSL_SRV_STATUS_OK;
    SYSTEM_EXCEPTION_Type	exception_type;
    SYSTEMOBJECT_HANDLE		sci_handle;
    /* SYSTEMOBJECT_HANDLE         scsi_handle; */
    MCM_MEDIACONN_HANDLE        mcm_handle = GetSessionMcmHandle(ms_test_session);
    
    printf(MS_TEST_PRINT_HEADER "MS_TEST_PlaybackStreamFromNetPrepareAndStart\n");

    /* prepare */
    status = MSL_SRV_CONN_PLAY_Prepare(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_Prepare Failed.\n");
	return MS_TEST_ERROR;
    }

/*     MSL_SRV_CONN_PLAY_CreatePsiAndSetIt  */

    status = MSL_SRV_CONN_PLAY_WaitForMso(mcm_handle,
					  SYSTEMOBJECT_TYPE_SCI,
					  SYSTEMOBJECT_STATUS_OK,
					  MSL_CALL_TIMEOUT,
					  &sci_handle);

    if (!SYSTEM_STATUS_IS_OK(status))
    {
        printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_WaitForMso Failed.\n");
        return MS_TEST_ERROR;
    }

/*     status = MSL_SRV_STREAM_CreateSCSIbyMSCI(msci_handle,&scsi_handle); */
/*     if (status != MSL_SRV_STATUS_OK){ */
/* 	printf(MS_TEST_PRINT_HEADER "MSL_SRV_STREAM_CreateSCSIbyMSCI Failed.\n"); */
/* 	return MS_TEST_ERROR; */
/*     } */

            
/*     status = MSL_SRV_CONN_PLAY_SetMso(mcm_handle, scsi_handle); */
/*     if (!SYSTEM_STATUS_IS_OK(status)) */
/*     { */
/* 	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_SetMso Failed.\n"); */
/* 	return MS_TEST_ERROR; */
/*     } */

    
    
    status = MSL_SRV_CONN_PLAY_WaitForState(mcm_handle,
					    MCM_MEDIACONN_STATE_PREPARED,
					    MSL_CALL_TIMEOUT,
					    &exception_type);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_WaitForState Failed.\n");
	return MS_TEST_ERROR;
    }
    /* run */
    status = MSL_SRV_CONN_PLAY_Run(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_Run Failed.\n");
	return MS_TEST_ERROR;
    }
    status = MSL_SRV_CONN_PLAY_WaitForState(mcm_handle,
					    MCM_MEDIACONN_STATE_RUNNING,
					    MSL_CALL_TIMEOUT,
					    &exception_type);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_WaitForState Failed.\n");
	return MS_TEST_ERROR;
    }
    status = MSL_SRV_BEM_MakeVisible(true);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_BEM_MakeVisible Failed.\n");
	return MS_TEST_ERROR;
    }
    
    return ConvertSystemStatusToMsTestStatus(status);

}

static MS_TEST_STATUS MS_TEST_PlaybackStreamFromNetStopAndFree(MS_TEST_SESSION ms_test_session)
{
    printf(MS_TEST_PRINT_HEADER "MS_TEST_PlaybackStreamFromNetStopAndFree session [%d]. Not implemented, returning MS_TEST_OK \n", 
	   ms_test_session);
    return MS_TEST_OK;
}

/*===========================================================================*/
static MS_TEST_STATUS MS_TEST_PlaybackAbrOpen(MS_TEST_SESSION ms_test_session, char *p_url, XBOOL is_live)
{
    printf(MS_TEST_PRINT_HEADER "MS_TEST_PlaybackAbrOpen\n");
    printf(MS_TEST_PRINT_HEADER "URL[%s].\n", p_url);

    JOB_CONCURRENT_INFO	job_info;
    MCM_MEDIACONN_TYPE 	mc_type;
    int 		i = 0;
    MSL_SRV_STREAM_SVL 	msl_service_id;

    SYSTEMOBJECT_TYPE 	dsi_type;
    SYSTEMOBJECT_HANDLE dsi_handle;
    SYSTEMOBJECT_HANDLE sci_handle;

    sessions[ms_test_session].u.stream_from_net_params.mdm_handle = MDM_HANDLE_INVALID;
    
    if(is_live == XTRUE)
    {
	msl_service_id = MsTestChannelTypeToMslServicId(MS_TEST_CHANNEL_TYPE_ABR_LIVE);    
    }
    else
    {
	msl_service_id = MsTestChannelTypeToMslServicId(MS_TEST_CHANNEL_TYPE_ABR_VOD);    
    }
    

    if (MSL_SRV_STREAM_CreateLocatorByServiceId(msl_service_id, &sessions[ms_test_session].u.stream_from_net_params.source) != MSL_SRV_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "Failed to create ABR locator\n");
	return MS_TEST_ERROR;
    }

    printf(MS_TEST_PRINT_HEADER "source locator hanlde %d\n",sessions[ms_test_session].u.stream_from_net_params.source);

    if (MSL_SRV_STREAM_GetDsiObjectTypeByServiceId (msl_service_id, &dsi_type) != MSL_SRV_STATUS_OK)
    {
	 printf(MS_TEST_PRINT_HEADER "Failed to get DSI object type\n");
	return MS_TEST_ERROR;
    }
    
    if (MSL_SRV_STREAM_CreateMsoByServiceId (msl_service_id, dsi_type, &dsi_handle) != MSL_SRV_STATUS_OK)
    {
	    printf(MS_TEST_PRINT_HEADER "Failed to create dsi MSO\n");
	    return MS_TEST_ERROR;
    }

    if (SimDeliveryMockSetMsoByLocator("JOB1", sessions[ms_test_session].u.stream_from_net_params.source, dsi_handle) != SIM_DELIVERY_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "Failed set dsi MSO\n");	
	return MS_TEST_ERROR;
    }
    
    if (MSL_SRV_STREAM_CreateMsoByServiceId(msl_service_id, SYSTEMOBJECT_TYPE_SCI, &sci_handle) != MSL_SRV_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "Failed create sci MSO\n");
	return MS_TEST_ERROR;
    }
    
    if (SimDevicemanMockSetMsoByLocator(sessions[ms_test_session].u.stream_from_net_params.source, sci_handle) != SIM_DEVICEMAN_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "Failed set sci MSO\n");
	return MS_TEST_ERROR;
    }

    if (SYSTEMOBJECT_Delete(sci_handle) != SYSTEMOBJECT_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "Failed set delete sci MSO\n");
	return MS_TEST_ERROR;
    }

    if (SimDevicemanMockSetServiceIdByLocator(sessions[ms_test_session].u.stream_from_net_params.source, msl_service_id) != SIM_DEVICEMAN_STATUS_OK)
    {
	    printf(MS_TEST_PRINT_HEADER "Failed set service id by locator MSO\n");
	    return MS_TEST_ERROR;
    }

    if (MSL_SRV_BEM_CreateDestLocator(1, &sessions[ms_test_session].u.stream_from_net_params.destination) != MSL_SRV_STATUS_OK)
    {
	printf(MS_TEST_PRINT_HEADER "Failed to create BEM dest locator\n");       	
	return MS_TEST_ERROR;
    }
    
    if(is_live == XTRUE)
    {
	printf("starting live ABR session\n");
	mc_type  = MCM_MEDIACONN_TYPE_OTT_ABR_LIVE;
	job_info.job_type=SYSTEMJOB_TYPE_OTT_ABR_LIVE;
    }
    else
    {
	printf("starting vod ABR session\n");
	mc_type  = MCM_MEDIACONN_TYPE_OTT_ABR_VOD;
	job_info.job_type=SYSTEMJOB_TYPE_OTT_ABR_VOD;    	
    }
    
    job_info.source_locator	 = sessions[ms_test_session].u.stream_from_net_params.source;
    job_info.destination_locator = sessions[ms_test_session].u.stream_from_net_params.destination;
    job_info.reuse_mdm_handle	 = MDM_HANDLE_INVALID;
    job_info.preserve_mdm_handle = MDM_HANDLE_INVALID;
    job_info.mdm_handle		 = MDM_HANDLE_INVALID;
    if (MSL_SRV_MDM_QueryConcurrency(job_info, &sessions[ms_test_session].u.stream_from_net_params.mdm_handle) != MSL_SRV_STATUS_OK)
    {
	for(i=0; i<100; i++)
	{
	    printf(MS_TEST_PRINT_HEADER "MSL_SRV_MDM_QueryConcurrency Failed.\n");	
	    usleep(1000*10);
	}	
	return MS_TEST_ERROR;
    }

    printf(MS_TEST_PRINT_HEADER "going to call MSL_SRV_CONN_LIVE_Create_Ex\n");       	    
    /* create connection */
    if (MSL_SRV_CONN_LIVE_Create_Ex(MsTestMcmSession,
				    sessions[ms_test_session].u.stream_from_net_params.source,
				    sessions[ms_test_session].u.stream_from_net_params.destination,
				    sessions[ms_test_session].u.stream_from_net_params.mdm_handle,
				    mc_type,
				    &sessions[ms_test_session].u.stream_from_net_params.mcm_handle) != MSL_SRV_STATUS_OK)
    {
	for(i=0; i<100; i++)
	{
	    printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_LIVE_Create_Ex Failed.\n");	
	    usleep(1000*10);
	}
	return MS_TEST_ERROR;
    }
    
    return MS_TEST_OK;
}

/*===========================================================================*/
static MS_TEST_STATUS MS_TEST_PlaybackAbrPrepareAndStart(MS_TEST_SESSION ms_test_session)
{
    SYSTEM_STATUS		status 	      = MSL_SRV_STATUS_OK;
    SYSTEM_EXCEPTION_Type	exception_type;
    SYSTEMOBJECT_HANDLE		sci_handle;
    SYSTEMOBJECT_HANDLE         scsi_handle;
    MCM_MEDIACONN_HANDLE        mcm_handle = GetSessionMcmHandle(ms_test_session);
    
    printf(MS_TEST_PRINT_HEADER "MS_TEST_PlaybackAbrPrepareAndStart\n");
    
    /* prepare */
    status = MSL_SRV_CONN_LIVE_Prepare(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_Prepare Failed.\n");
	return MS_TEST_ERROR;
    }
  
    status = MSL_SRV_CONN_LIVE_WaitForMso(mcm_handle,
					  SYSTEMOBJECT_TYPE_SCI,
					  SYSTEMOBJECT_STATUS_OK,
					  MSL_CALL_TIMEOUT,
					  &sci_handle);


    if (!SYSTEM_STATUS_IS_OK(status))
    {
        printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_WaitForMso Failed.\n");
        return MS_TEST_ERROR;
    }
    
    status = MSL_SRV_STREAM_CreateSCSIbySCI(sci_handle, &scsi_handle);    
    if (status != MSL_SRV_STATUS_OK){
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_STREAM_CreateSCSIbySCI Failed.\n");
	return MS_TEST_ERROR;
    }
            
    status = MSL_SRV_CONN_LIVE_SetMso(mcm_handle, scsi_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_SetMso Failed.\n");
	return MS_TEST_ERROR;
    }    
    
    status = MSL_SRV_CONN_LIVE_WaitForState(mcm_handle,
					    MCM_MEDIACONN_STATE_PREPARED,
					    MSL_CALL_TIMEOUT,
					    &exception_type);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_WaitForState (prepared) Failed.\n");
	return MS_TEST_ERROR;
    }
    /* run */
    status = MSL_SRV_CONN_LIVE_Run(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_Run Failed.\n");
	return MS_TEST_ERROR;
    }
    status = MSL_SRV_CONN_LIVE_WaitForState(mcm_handle,
					    MCM_MEDIACONN_STATE_RUNNING,
					    MSL_CALL_TIMEOUT,
					    &exception_type);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_WaitForState (running) Failed.\n");
	return MS_TEST_ERROR;
    }
    status = MSL_SRV_BEM_MakeVisible(true);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_BEM_MakeVisible Failed.\n");
	return MS_TEST_ERROR;
    }
    
    return ConvertSystemStatusToMsTestStatus(status);
   
}

/*===========================================================================*/
static MS_TEST_STATUS MS_TEST_PlaybackAbrStopAndFree(MS_TEST_SESSION ms_test_session)
{


    SYSTEM_STATUS		status 	      = MSL_SRV_STATUS_OK;
    SYSTEM_EXCEPTION_Type	exception_type;
    MCM_MEDIACONN_HANDLE        mcm_handle =  GetSessionMcmHandle(ms_test_session);
    
    printf(MS_TEST_PRINT_HEADER "MS_TEST_PlaybackAbrStopAndFree\n");
    
    status = MSL_SRV_CONN_LIVE_Stop(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_LIVE_Stop Failed.\n");
		return MS_TEST_ERROR;
    }
    status = MSL_SRV_CONN_LIVE_WaitForState(mcm_handle,
					    MCM_MEDIACONN_STATE_STOPPED,
					    MSL_CALL_TIMEOUT,
					    &exception_type);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_LIVE_WaitForState Failed.\n");
	return MS_TEST_ERROR;
    }
    status = MSL_SRV_CONN_LIVE_Free(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_LIVE_Free Failed.\n");
	return MS_TEST_ERROR;
    }
    status = MSL_SRV_CONN_LIVE_WaitForState(mcm_handle,
					    MCM_MEDIACONN_STATE_FREED,
					    MSL_CALL_TIMEOUT,
					    &exception_type);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_LIVE_WaitForState Failed.\n");
	return MS_TEST_ERROR;
    }
      
    return ConvertSystemStatusToMsTestStatus(status);

}

/*===========================================================================*/
static MS_TEST_STATUS MS_TEST_PlaybackAbrClose(MS_TEST_SESSION ms_test_session)
{
    SYSTEM_STATUS		status 	      = MSL_SRV_STATUS_OK;
    MCM_MEDIACONN_HANDLE        mcm_handle =  GetSessionMcmHandle(ms_test_session);
    
    printf(MS_TEST_PRINT_HEADER "MS_TEST_PlaybackAbrClose\n");
    
    printf(MS_TEST_PRINT_HEADER "source locator hanlde %d\n",sessions[ms_test_session].u.stream_from_net_params.source);

    status = MSL_SRV_CONN_LIVE_Destroy(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_CONN_PLAY_Destroy Failed.\n");
	return MS_TEST_ERROR;
    }

    status = SimDeliveryMockReleaseLocator("JOB1", sessions[ms_test_session].u.stream_from_net_params.source);
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_PlaybackAbrStopAndFree",
		    "SimDeliveryMockReleaseLocator failed");
   
    status = SimDevicemanMockReleaseLocator(sessions[ms_test_session].u.stream_from_net_params.source);    
    MS_CUNIT_ASSERT(SYSTEM_STATUS_IS_OK(status),
		    "MS_TEST_PlaybackAbrStopAndFree",
		    "SimDevicemanMockReleaseLocator failed");

    sessions[ms_test_session].u.stream_from_net_params.source = NULL;

    status = MSL_SRV_MDM_DeleteMdmHandle(sessions[ms_test_session].u.stream_from_net_params.mdm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "MSL_SRV_MDM_DeleteMdmHandle Failed.\n");
	return MS_TEST_ERROR;
    }
    sessions[ms_test_session].u.live_to_net_params.mdm_handle = NULL;


    status = SYSTEMLOCATOR_Delete(sessions[ms_test_session].u.stream_from_net_params.destination);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	printf(MS_TEST_PRINT_HEADER "SYSTEMLOCATOR_Delete Failed.\n");
	return MS_TEST_ERROR;
    }
    
    return ConvertSystemStatusToMsTestStatus(status);
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_Seek(MS_TEST_SESSION     ms_test_session,
			    XLONG           	position,
			    MS_TEST_SEEK_MODE  	seekMode)
{
    
    SYSTEM_STATUS	status 	      = MSL_SRV_STATUS_OK;
    MSM_UNITS 		msm_units;
    MSM_POSITION 	msm_position;
    xint64_t 		pos_xint64;
    XI64 		pos_64;

    MCM_MEDIACONN_HANDLE        mcm_handle =  GetSessionMcmHandle(ms_test_session);
    XLONG       adapted_position = -1; 

    printf(MS_TEST_PRINT_HEADER "MS_TEST_Seek session [%d] position [%d] seek mode [%d]\n", 
	   ms_test_session, (int)position, seekMode);


    switch (sessions[ms_test_session].session_type)
    {
	case MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK:
	case MS_TEST_SESSION_TYPE_NON_TS_PLAYBACK:
	    
	    switch (seekMode)
	    {
		case MS_TEST_SEEK_START: 
		    printf(MS_TEST_PRINT_HEADER "SEEK_START\n");
		    msm_position.vfile_offset_msec.relative_to = MSM_REF_POINT_VSTART; 
		    adapted_position = position;
		    break;
		case MS_TEST_SEEK_CURRENT: 
		    printf(MS_TEST_PRINT_HEADER "SEEK_CURRENT\n");
		    msm_position.vfile_offset_msec.relative_to = MSM_REF_POINT_CURRENT; 
		    adapted_position = position;
		    break;
		case MS_TEST_SEEK_END: 
		    adapted_position = position * -1; /* see comment on MS_TEST_SEEK_END definition */
		    printf(MS_TEST_PRINT_HEADER "SEEK_END\n");
		    msm_position.vfile_offset_msec.relative_to = MSM_REF_POINT_VEND; 
		    break;
	    }
    
	    msm_units = MSM_UNIT_V_OFFSET;
	    XI64SetLong(&pos_64,0,adapted_position); /* must be after the switch on seekMode, becuase position is changed.*/
	    XI64_to_xint64_t(&pos_64, &pos_xint64);
	    msm_position.vfile_offset_msec.offset = pos_xint64;
    
	    printf(MS_TEST_PRINT_HEADER "going to set position with msm_unit=%d, offset = (%d,%d), relative_to=%d\n", 
		   msm_units, 
		   xint64_t_high(&msm_position.vfile_offset_msec.offset),
		   xint64_t_low(&msm_position.vfile_offset_msec.offset),
		   msm_position.vfile_offset_msec.relative_to);

	    status = MSL_SRV_CONN_PLAY_SetPosition(
		mcm_handle, 
		msm_units, 
		&msm_position);

	    status = MSL_SRV_CONN_PLAY_WaitForPosition(
		mcm_handle,
		MSM_SP_NFY_REASON_UPDATE,
		MSM_SP_STATUS_OK,
		MSL_CALL_TIMEOUT,
		&msm_units,
		&msm_position);

	    break;
	case MS_TEST_SESSION_TYPE_PLAY_MS_DIRECTLY:
	    printf(MS_TEST_PRINT_HEADER "MS_TEST_Seek not supported yet\n");
	    break;

	default:
	    printf(MS_TEST_PRINT_HEADER "MS_TEST_Seek not supported for play to net\n");
	    break;
    }
    
    return ConvertSystemStatusToMsTestStatus(status);
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_SetSpeed(MS_TEST_SESSION ms_test_session,
				XLONG		speed)
{
    SYSTEM_STATUS	status 	      = MSL_SRV_STATUS_OK;
    int32_t		ret_speed      = 0;
    MCM_MEDIACONN_HANDLE        mcm_handle =  GetSessionMcmHandle(ms_test_session);
    
    
    printf(MS_TEST_PRINT_HEADER "MS_TEST_SetSpeed %ld \n",speed);

    if (sessions[ms_test_session].session_type == MS_TEST_SESSION_TYPE_PLAY_MS_DIRECTLY)
    {
	status = MSM_SP_SetSpeed(mcm_handle,speed);
	if (SYSTEM_STATUS_IS_OK(status))
	{
	    pthread_mutex_lock(&g_api_mutex);
	}
    }
    else
    {
	status = MSL_SRV_CONN_PLAY_SetSpeed(mcm_handle, speed);
	status = MSL_SRV_CONN_PLAY_WaitForSpeed(mcm_handle,
						MSM_SP_NFY_REASON_UPDATE,
						MSM_SP_STATUS_OK,
						MSL_CALL_TIMEOUT,
						&ret_speed);
	if (speed != ret_speed)
	{
	    return MS_TEST_ERROR;
	}
    }
    
    return ConvertSystemStatusToMsTestStatus(status);
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_GetPosition(MS_TEST_SESSION   ms_test_session,
				   XLONG            *p_position)
{
    
    SYSTEM_STATUS	  status 	  = MSL_SRV_STATUS_OK;
    MSM_UNITS 		  msm_units;
    MSM_POSITION 	  msm_position;
    MSM_REF_POINT   	  msm_ref_point;
    MCM_MEDIACONN_HANDLE  mcm_handle =  GetSessionMcmHandle(ms_test_session);

    
    printf(MS_TEST_PRINT_HEADER "-MS_TEST- MS_TEST_GetPosition\n");

    msm_units = MSM_UNIT_V_OFFSET;
    msm_ref_point = MSM_REF_POINT_VSTART;
    status = MSL_SRV_CONN_PLAY_GetPosition(mcm_handle,
					   msm_units,
					   msm_ref_point);

    status = MSL_SRV_CONN_PLAY_WaitForPosition(mcm_handle,
					       MSM_SP_NFY_REASON_QUERY,
					       MSM_SP_STATUS_OK,
					       MSL_CALL_TIMEOUT,
					       &msm_units,
					       &msm_position);
    
    *p_position = msm_position.vfile_offset_msec.offset;
    return ConvertSystemStatusToMsTestStatus(status);
}

MS_TEST_STATUS MS_TEST_AbrSetAndGetPosition(MS_TEST_SESSION     ms_test_session,
					    XLONG           	position_to_set,
					    MS_TEST_SEEK_MODE  	seekMode,
					    XLONG              *p_actual_new_position)
{
    MS_TEST_STATUS      ms_test_status = MS_TEST_OK;
    SYSTEM_STATUS	status 	      = MSL_SRV_STATUS_OK;
    MSM_UNITS 		msm_units;
    MSM_POSITION 	msm_position;
    xint64_t 		pos_xint64;
    XI64 		pos_64;

    MCM_MEDIACONN_HANDLE        mcm_handle =  GetSessionMcmHandle(ms_test_session);
    XLONG       adapted_position = -1; 
    
    printf(MS_TEST_PRINT_HEADER "MS_TEST_AbrSetAndGetPosition session [%d] position_to_set [%d] seek mode [%d]\n", 
	   ms_test_session, (int)position_to_set, seekMode);
    
    switch (seekMode)
    {
	case MS_TEST_SEEK_START: 
	    printf(MS_TEST_PRINT_HEADER "SEEK_START\n");
	    msm_position.vfile_offset_msec.relative_to = MSM_REF_POINT_VSTART; 
	    adapted_position = position_to_set;
	    break;
	case MS_TEST_SEEK_CURRENT: 
	    printf(MS_TEST_PRINT_HEADER "SEEK_CURRENT\n");
	    msm_position.vfile_offset_msec.relative_to = MSM_REF_POINT_CURRENT; 
	    adapted_position = position_to_set;
	    break;
	case MS_TEST_SEEK_END: 
	    adapted_position = position_to_set * -1; /* see comment on MS_TEST_SEEK_END definition */
	    printf(MS_TEST_PRINT_HEADER "SEEK_END\n");
	    msm_position.vfile_offset_msec.relative_to = MSM_REF_POINT_VEND; 
	    break;
    }
    
    msm_units = MSM_UNIT_V_OFFSET;
    XI64SetLong(&pos_64,0,adapted_position); /* must be after the switch on seekMode, becuase position is changed.*/
    XI64_to_xint64_t(&pos_64, &pos_xint64);
    msm_position.vfile_offset_msec.offset = pos_xint64;
    
    printf(MS_TEST_PRINT_HEADER "going to set position with msm_unit=%d, offset = (%d,%d), relative_to=%d\n", 
	   msm_units, 
		   xint64_t_high(&msm_position.vfile_offset_msec.offset),
	   xint64_t_low(&msm_position.vfile_offset_msec.offset),
	   msm_position.vfile_offset_msec.relative_to);
    
    status = MSL_SRV_CONN_PLAY_SetPosition(
	mcm_handle, 
	msm_units, 
	&msm_position);
    
    
    if(SYSTEM_STATUS_IS_OK(status))
    {
	ms_test_status = MS_TEST_GetPosition(ms_test_session, p_actual_new_position);
    }
    else
    {
	printf(MS_TEST_PRINT_HEADER "MS_TEST_AbrSetAndGetPosition failed to perform SetPosition \n");
	ms_test_status = MS_TEST_ERROR;
    }
    
    return ms_test_status;
}
   


/*===========================================================================*/

MS_TEST_STATUS MS_TEST_LiveBegin(
    MS_TEST_CHANNEL_TYPE channel_type,
    MS_TEST_SESSION *p_ms_test_session)
{
    SYSTEM_STATUS status ; 
    printf("-MS_TEST- MS_TEST_LiveBegin was called");

    *p_ms_test_session = MsTestGetNewSession(MS_TEST_SESSION_TYPE_LOCAL_LIVE);   

    status = MSL_SRV_CONN_LIVE_Start(MsTestChannelTypeToMslServicId(channel_type), &sessions[*p_ms_test_session].u.live_params.msl_live_params); 
    return ConvertSystemStatusToMsTestStatus(status);

}

MS_TEST_STATUS MS_TEST_LiveEnd(MS_TEST_SESSION ms_test_session)
{
   SYSTEM_STATUS	  status = MS_TEST_OK;
   printf("-MS_TEST- MS_TEST_LiveEnd supported");

   status = MSL_SRV_CONN_LIVE_End(&sessions[ms_test_session].u.live_params.msl_live_params); 
   return ConvertSystemStatusToMsTestStatus(status);

}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_DownloadOpen(
    XUCHAR      *url,
    XULONG       downloadOffset,
    XULONG       downloadLength,
    XBOOL        is_stream,
    XUCHAR      *file_name,
    XCONNECTION	 xconnection)
{
   
    printf("-MS_TEST- MS_TEST_DownloadOpen  xcon=%ld url=%s downloadOffset=%lu downloadLength=%lu file_name=%s\n", 
	   xconnection,
	   url,
	   downloadOffset,
	   downloadLength,
	   file_name);

    return MS_TEST_OK;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_DownloadSetParams(
    XULONG           max_bit_per_sec,
    XULONG           granularity_bytes)
{
    printf("-MS_TEST- max_bit_per_sec=%lu, granularity_bytes=%lu\n", 
	   max_bit_per_sec, 
	   granularity_bytes);
  
   
    return MS_TEST_OK;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_DownloadRun(XCONNECTION xconnection)
{
    printf("-MS_TEST- MS_TEST_DownloadRun  xcon=%ld\n", xconnection);

    return MS_TEST_OK;
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_DownloadStop(XCONNECTION xconnection)
{
    printf("-MS_TEST- MS_TEST_DownloadStop  xcon=%ld\n", xconnection);
    
    return MS_TEST_OK;
 
}

/*===========================================================================*/
MS_TEST_STATUS MS_TEST_DownloadClose(XCONNECTION xconnection)
{
    printf("-MS_TEST- MS_TEST_DownloadClose  xcon=%ld\n", xconnection);

    return MS_TEST_OK;
}

int MS_TEST_GetNumChannels(void)
{
    return NumChannels;
}

const char* MS_TEST_GetChannelName(int channel_index)
{
    if (channel_index < 0 || channel_index > NumChannels)
	return NULL;
    
    return ChannelPropertiesArray[channel_index].channel_name;
}

MS_TEST_CHANNEL_TYPE MS_TEST_GetChannelTypeByName(char *channel_name)
{
    int i;
    MS_TEST_CHANNEL_TYPE channel_type = MS_TEST_CHANNEL_TYPE_INVALID;
    
    for (i=0 ; i<NumChannels ; ++i)
    {
        if (strcmp(channel_name, ChannelPropertiesArray[i].channel_name) == 0)
        {
	    channel_type = ChannelPropertiesArray[i].channel_type;
	    break;
	}
    }    
    
    return channel_type;
}
   
MS_TEST_STATUS MS_TEST_LiveDummyBegin(MS_TEST_SESSION *p_ms_test_session)
{
	printf(MS_TEST_PRINT_HEADER "ERROR not implemented .\n");
	return MS_TEST_ERROR; 
}

MS_TEST_STATUS MS_TEST_LiveDummyEnd(MS_TEST_SESSION ms_test_session)
{
	printf(MS_TEST_PRINT_HEADER "ERROR not implemented .\n");
	return MS_TEST_ERROR; 
}

MS_TEST_STATUS MS_TEST_SwitchDef(MS_TEST_SESSION main_asset,
				 MS_TEST_SESSION ms_from_session,
				 MS_TEST_SESSION ms_to_session,
				 unsigned int from_playlist_entry_id,
				 unsigned int to_playlist_entry_id,
				 MS_TEST_TRANSITION_POINT_DEFINITION from_transition_point,
				 MS_TEST_TRANSITION_POINT_DEFINITION to_transition_point,
				 MS_TEST_TRANSITION_POINT_DEFINITION main_transition_point) 
{
    printf(MS_TEST_PRINT_HEADER "ERROR not implemented .\n");
    return MS_TEST_ERROR; 
}

MS_TEST_SPLICE_EVENT MsmSpliceEventTypeToMsTestType(MSM_SPLICER_EVENT event_type)
{
    MS_TEST_SPLICE_EVENT ret_val = MS_TEST_SPLICE_EVENT_INVALID ; 
    switch (event_type) 
    {
	case MSM_SPLICER_EVENT_START_DISPLAYING_ASSET:
	    ret_val = MS_TEST_SPLICE_EVENT_START_DISPLAYING_ASSET; 
	    break ; 
	case MSM_SPLICER_EVENT_STOP_DISPLAYING_ASSET:
	    ret_val = MS_TEST_SPLICE_EVENT_STOP_DISPLAYING_ASSET; 
	    break ; 
	case MSM_SPLICER_EVENT_SET_POSITION:
	    ret_val = MS_TEST_SPLICE_EVENT_SET_POSITION; 
	    break ; 
	case MSM_SPLICER_EVENT_SPLICE:
	    ret_val = MS_TEST_SPLICE_EVENT_SPLICE; 
	    break ; 
	case MSM_SPLICER_EVENT_SPEED_CHANGE:
	    ret_val = MS_TEST_SPLICE_EVENT_SPEED_CHANGE; 
	    break ; 
	case MSM_SPLICER_EVENT_MISSED:
	    ret_val = MS_TEST_SPLICE_EVENT_MISSED; 
	    break ; 
	case MSM_SPLICER_EVENT_TOO_LATE:
	    ret_val = MS_TEST_SPLICE_EVENT_TOO_LATE; 
	    break ; 
	case MSM_SPLICER_EVENT_TOO_CLOSE_TO_LIVE:
	    ret_val = MS_TEST_SPLICE_EVENT_TOO_CLOSE_TO_LIVE; 
	    break ; 

	case MSM_SPLICER_EVENT_INVALID:
	case MSM_SPLICER_EVENT_LAST:
	    printf(MS_TEST_PRINT_HEADER "ERROR splice message invalid/last .\n");
	    break ; 
    }

    return ret_val ; 
}

void MsmSplicerEventListener(MSM_SPLICER_EVENT_MESSAGE message)
{
    XI64 pos_in_cur_entry ; 
    XI64 pos_in_prev_entry ; 
    if (NULL != s_ms_test_splice_event_cb)
    {
	xint64_t_to_XI64(&message.position_in_cur_entry, &pos_in_cur_entry);
	xint64_t_to_XI64(&message.position_in_prev_entry, &pos_in_prev_entry);

	s_ms_test_splice_event_cb(message.main_asset_media_connection,
				  ConvertSystemStatusToMsTestStatus(message.event_status),
				  message.speed,
				  MsmSpliceEventTypeToMsTestType(message.event_type),
				  message.cur_displayed_playlist_entry_id,
				  message.cur_media_connection,
				  pos_in_cur_entry,
				  message.previous_displayed_play_list_entry_id,
				  message.previous_media_connection,
				  pos_in_prev_entry,
				  message.to_playlist_entry_id_too_late,
				  message.from_playlist_entry_id_too_late); 
    }
    else
    {
	printf(MS_TEST_PRINT_HEADER "ERROR MsmSplicerEventListener callback not registered .\n");
    }
}

MS_TEST_STATUS MS_TEST_RegisterSpliceEventCallback(MS_TEST_SPLICE_EVENT_MESSAGES func)
{
#ifdef FUSION_DYNAMIC_TSA_SUPPORTED
    s_ms_test_splice_event_cb = func; 
    MSL_SRV_SUBST_RegisterSpliceEventListener(MsmSplicerEventListener); 
    return MS_TEST_OK;
#else
    return MS_TEST_ERROR;
#endif

}


/***************************************************************************** \
\ Private functions
\*****************************************************************************/
    


/*---------------------------------------------------------------------------*/
/* Internal functions pool													 */
/*---------------------------------------------------------------------------*/



/*---------------------------------------------------------------------------*/
static void MsTestMsoListener(MCM_MEDIACONN_HANDLE	mediaConnHandle, 
			      SYSTEMOBJECT_TYPE		msoType, 
			      SYSTEM_STATUS		msoStatus, 
			      SYSTEMOBJECT_HANDLE	msoHandle)
{
    uint32_t is_end_of_content;
    XBOOL is_eof = XTRUE;

    switch(msoType){
	case SYSTEMOBJECT_TYPE_EOCI: printf(MS_TEST_PRINT_HEADER "got eoci\n");
	    SYSTEMOBJECT_GetInteger(msoHandle,        
				    SYSTEMOBJECT_EOCI_PROPID_I_TYPE,
				    &is_end_of_content);
	    switch (is_end_of_content)
	    {
		case SYSTEMOBJECT_EOCI_END_OF_CONTENT:
		    is_eof = XTRUE;
		    break;
		case SYSTEMOBJECT_EOCI_BEGINNING_OF_CONTENT:
		    is_eof = XFALSE;
		    break;
	    }

	    printf(MS_TEST_PRINT_HEADER "got eoci with is_end_of_content = %d\n", is_eof);
	    
	    g_eof_nfy_cb(FindSessionByMcon(mediaConnHandle), is_eof);

	    /* @hack, I know that playabck usaly works on xcon=1 (other then live pause tests!!)
	       the hack should be remove when xcon on mstest_openPlayabck will be out param */
	case SYSTEMOBJECT_TYPE_ASI:
	case SYSTEMOBJECT_TYPE_VSI: MSL_SRV_CONN_INT_WaitForMso(mediaConnHandle, msoType, MSL_CALL_TIMEOUT, 1, msoStatus, &msoHandle);
	    SYSTEMOBJECT_Delete(msoHandle);
    }
}

/*---------------------------------------------------------------------------*/
static MS_TEST_STATUS ConvertSystemStatusToMsTestStatus(SYSTEM_STATUS system_status)
{

    MS_TEST_STATUS ms_status;

    if (SYSTEM_STATUS_IS_OK(system_status))
    {
	printf(MS_TEST_PRINT_HEADER "systeam status is ok, set status to ms_test_ok .\n");
	ms_status = MS_TEST_OK;
    }
    else
    {
	printf(MS_TEST_PRINT_HEADER "systeam status is NOT ok, set status to ms_test_error .\n");
	ms_status = MS_TEST_ERROR;
    }
    return ms_status;
}


static MS_TEST_SESSION MsTestGetNewSession(MS_TEST_SESSION_TYPE session_type)
{
    int i;
    int session = MS_TEST_SESSION_ILLEGAL;

    for(i=1; i < MS_TEST_MAX_OPENED_SESSIONS; i++)
    {
	if(sessions[i].is_entry_in_use == XFALSE)
	{
	    break;
	}
    }

    MS_TEST_ASSERT(i < MS_TEST_MAX_OPENED_SESSIONS);

    if (i < MS_TEST_MAX_OPENED_SESSIONS)
    {
	session = i;
	sessions[i].session_type = session_type;
	sessions[i].is_entry_in_use = XTRUE;
	g_num_media_connections++;
    }

    return session;
}

static MCM_MEDIACONN_HANDLE GetSessionMcmHandle(int session_id)
{
    
    switch(sessions[session_id].session_type)
    {
	case MS_TEST_SESSION_TYPE_RECORD:
	    return sessions[session_id].u.record_params.msl_record_params.mediaConnHandle;
	    break;
	case MS_TEST_SESSION_TYPE_LOCAL_PLAYBACK:
	    return sessions[session_id].u.play_params.msl_play_params.mediaConnHandle;
	    break;
	case MS_TEST_SESSION_TYPE_LIVE_TO_NET:
	    return sessions[session_id].u.live_to_net_params.mcm_handle;
	    break;
	case MS_TEST_SESSION_TYPE_NON_TS_PLAYBACK:
	    return sessions[session_id].u.non_ts_play_params.mcm_handle;
	    break;
	case MS_TEST_SESSION_TYPE_PLAY_MS_DIRECTLY:
	    return sessions[session_id].u.play_to_net_params.mcm_handle;
	    break;
	case MS_TEST_SESSION_TYPE_STREAM_FROM_NET:
	case MS_TEST_SESSION_TYPE_STREAM_ABR_LIVE: 
	case MS_TEST_SESSION_TYPE_STREAM_ABR_VOD:
	    return sessions[session_id].u.stream_from_net_params.mcm_handle;
	    break;
	default:
	    MS_TEST_ASSERT(0);
	    break;
    }
    return -1;
}

static MS_TEST_SESSION FindSessionByMcon(MCM_MEDIACONN_HANDLE mediaConnHandle)
{
    int i=0;
    int ret_session=MS_TEST_SESSION_ILLEGAL;

    for(i=0; i<MS_TEST_MAX_OPENED_SESSIONS; i++)
    {
	if ((sessions[i].is_entry_in_use == XTRUE) &&
	    (GetSessionMcmHandle(i) == mediaConnHandle))
	{
	    ret_session=i;
	    break;
	}
    }
    
    return ret_session;
}

static void MsTestReleaseSession(MS_TEST_SESSION session)
{
    MS_TEST_ASSERT(sessions[session].is_entry_in_use == XTRUE);
    sessions[session].is_entry_in_use = XFALSE;
}

static MSL_SRV_STREAM_SVL MsTestChannelTypeToMslServicId(MS_TEST_CHANNEL_TYPE channel_type)
{
    int i;
    MSL_SRV_STREAM_SVL service_id=-1;

    for (i=0 ; i<NumChannels ; ++i)
    {
        if (ChannelPropertiesArray[i].channel_type == channel_type)
        {
	    service_id = ChannelPropertiesArray[i].msl_service_id;
	    break;
	}
    }
        
    return service_id;
}


/*****************************************************************************\
\    PLAY TO NET HACKS
\*****************************************************************************/


/* catalog */
typedef struct _MSL_SRV_INTERACTIVE_CATALOG{
    char			booking[MAX_FILE_NAME];
    MSL_SRV_STREAM_SVL		service;
    SYSTEMLOCATOR_Handle 	recVfileLocator;
    MSM_MFS_VFILE_HANDLE 	recVfileHandle;
    SYSTEMLOCATOR_Handle 	playVfileLocator;
    MSM_MFS_VFILE_HANDLE 	playVfileHandle;
    int32_t			playSpeed;
    xint64_t			playPosition;
}MSL_SRV_INTERACTIVE_CATALOG;

/* TBD: we would like to get rid of this catalog and only use MSL catalog. */
static MSL_SRV_INTERACTIVE_CATALOG	MslSrvInteractiveCatalog[MSL_STORAGE_DB_SIZE];	/* catalog holder */

static int32_t MslSrvInteractiveGetBooking(char* bookingName);



static void	MslSrvInteractiveReleaseBooking(int32_t bookingId)
{
	/* lock semaphore */

	/* set illegal values */
	strcpy(MslSrvInteractiveCatalog[bookingId].booking,"\0");
	MslSrvInteractiveCatalog[bookingId].service			= MSL_SRV_STREAM_LAST_SERVICE;		
	MslSrvInteractiveCatalog[bookingId].recVfileLocator	= SYSTEMLOCATOR_ILLEGAL_HANDLE;
	MslSrvInteractiveCatalog[bookingId].recVfileHandle	= MSM_MFS_HANDLE_ILLEGAL;
	MslSrvInteractiveCatalog[bookingId].playVfileLocator= SYSTEMLOCATOR_ILLEGAL_HANDLE;
	MslSrvInteractiveCatalog[bookingId].playVfileHandle	= MSM_MFS_HANDLE_ILLEGAL;
	MslSrvInteractiveCatalog[bookingId].playSpeed		= 1000;
    MslSrvInteractiveCatalog[bookingId].playPosition	= i32_to_xint64_t(0,0);

	/* release semaphore */
}

static int32_t MslSrvInteractiveGetBooking(char* bookingName)
{
	int32_t	i;

	/* lock semaphore */

	/* seek the list */
	for (i=0; i<MSL_STORAGE_DB_SIZE; i++){
		if (strcmp(bookingName,MslSrvInteractiveCatalog[i].booking) == 0){
			/* match */
			return i;
		}
	}

	return -1;
        
	/* release semaphore */
}


/*---------------------------------------------------------------------------*/

static void     MsTestInitializeCatalog(void)
{
    int32_t i;
    static MSL_STORAGE_DB storage[MSL_STORAGE_DB_SIZE];
    uint32_t        bufferSize = 0;

    memset(storage, 0, sizeof(storage));

    /* read from storage */
    MSL_SRV_CONN_RECORD_GetStorage((char *)ms_test_storage_name, storage, sizeof(storage)/sizeof(MSL_STORAGE_DB));

    for (i=0; i<MSL_STORAGE_DB_SIZE; i++){
	/* initialize with default values */
	MslSrvInteractiveReleaseBooking(i);

	/* for valid records, copy name and locator */
	if (storage[i].fileName != 0)
	{
	    /* get catalog entry */
	    strcpy(MslSrvInteractiveCatalog[i].booking, storage[i].fileName);
	    SYSTEMLOCATOR_DeSerialize((uint8_t *)storage[i].vfileLocSer, &MslSrvInteractiveCatalog[i].recVfileLocator, &bufferSize);
	}	
    }
}

/*  just for tesTing the pb_to_net feature */
MS_TEST_STATUS RunPlaybackMSDirectly(char *file_name, MS_TEST_SESSION test_session)
{   
    SYSTEMLOCATOR_Type 		locator_type;
    SYSTEM_STATUS 		status 	   	       = MSL_SRV_STATUS_OK;
    int32_t	        	catalogIdx;
    MCM_MEDIACONN_HANDLE 	mcm_handle 	       = (MCM_MEDIACONN_HANDLE)g_num_media_connections;
    static int 			g_is_registered_to_msm = 0;


    sessions[test_session].u.play_to_net_params.mcm_handle = mcm_handle;

    MS_TEST_ASSERT(strlen(file_name) < MAX_FILE_NAME);
    strcpy(sessions[test_session].u.play_to_net_params.file_name, file_name);   
    
    /* init mutex */
    pthread_mutex_init(&g_api_mutex, NULL);
    /* have to lock so that the next lock will block the calling thread until the state callback is called */
    pthread_mutex_lock(&g_api_mutex);
    
    printf(MS_TEST_PRINT_HEADER "RunPlaybackMSDirectly mcm handle = %d, test_session = %d\n", mcm_handle, test_session);

    /* Get the booking entry */
    catalogIdx = MslSrvInteractiveGetBooking(file_name);
    if (catalogIdx < 0)
    {
	return MS_TEST_ERROR;
    }
    if (MslSrvInteractiveCatalog[catalogIdx].recVfileHandle == MSM_MFS_HANDLE_ILLEGAL)
    {
	MSL_SRV_MFS_CloneVfileByLocator(MslSrvInteractiveCatalog[catalogIdx].recVfileLocator, 
					true, true,
					&MslSrvInteractiveCatalog[catalogIdx].playVfileHandle,
					&MslSrvInteractiveCatalog[catalogIdx].playVfileLocator);
    }
    else
    {
	MSL_SRV_MFS_CloneVfileByHandle(MslSrvInteractiveCatalog[catalogIdx].recVfileHandle, 
				       true,
				       true,
				       &MslSrvInteractiveCatalog[catalogIdx].playVfileHandle,
				       &MslSrvInteractiveCatalog[catalogIdx].playVfileLocator);
    }
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	return MS_TEST_ERROR;
    }
   
    /* try to use the system locator before MS */
    /* Get the type of the locator */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetType(MslSrvInteractiveCatalog[catalogIdx].playVfileLocator, &locator_type)))
    {
	return MS_TEST_ERROR;
    }
    /* make sure we have a V-file locator */
    if (locator_type != SYSTEMLOCATOR_TYPE_VFILE)
    {
	return MS_TEST_ERROR;
    }
    
    if (g_is_registered_to_msm == 0) /*  perform registering for notification against MSM only on the first client */
    {
	g_is_registered_to_msm = 1;
	MSM_DEVICEMAN_UnRegisterActivityResponseListener(PBToNetResponseListener);
	MSM_DEVICEMAN_RegisterActivityResponseListener(PBToNetResponseListener);
	/*add registration to set speed call back msm */
	MSM_SP_UnregisterSpeedListener(PBToNetSpeedListener);
	MSM_SP_RegisterSpeedListener(PBToNetSpeedListener);
    }
    MSM_DEVICEMAN_Open(mcm_handle,
		       0,
		       MCM_MEDIACONN_TYPE_PLAYBACK,
		       MslSrvInteractiveCatalog[catalogIdx].playVfileLocator,
		       0);
    /*call set speed */
    MSM_SP_SetSpeed(mcm_handle,1000);
    /* wait until setspeed done */
    /* lock sem until seting speed */
    pthread_mutex_lock(&g_api_mutex);

    /* open the MDI */
    MSM_DEVICEMAN_Prepare(mcm_handle,
			  MSM_MC_ACT_OPEN_INDEX_FILES);
    /* wait until prepared */
    pthread_mutex_lock(&g_api_mutex);    
    MSM_DEVICEMAN_Prepare(mcm_handle,
			  MSM_MC_ACT_BUFFER_STREAM);
    /* wait until prepared */
    pthread_mutex_lock(&g_api_mutex);
    

    MSM_DEVICEMAN_Run(mcm_handle);
    /*why not locking after run - beacuse we will not get "running" until the client connects */

    return ConvertSystemStatusToMsTestStatus(status);
    /*now the mutex is locked! */
}

/*handles set stop in play to network. calls msm directly
in order to make the calls to msm synchronous we lock a mutex after each call and release it in the callback function defined bellow  */
MS_TEST_STATUS StopPlaybackMSDirectly(MS_TEST_SESSION ms_test_session)
{
    SYSTEM_STATUS  	  	status;
    int32_t 			catalogIdx = 0;    
    MCM_MEDIACONN_HANDLE  	mcm_handle = (MCM_MEDIACONN_HANDLE) sessions[ms_test_session].u.play_to_net_params.mcm_handle;

    status = MSM_DEVICEMAN_Stop(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	return MS_TEST_ERROR;
    }
    pthread_mutex_lock(&g_api_mutex);
    status = MSM_DEVICEMAN_Free(mcm_handle,MSM_MC_ACT_BUFFER_STREAM);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	return MS_TEST_ERROR;
    }
    pthread_mutex_lock(&g_api_mutex);
    status = MSM_DEVICEMAN_Free(mcm_handle,MSM_MC_ACT_OPEN_INDEX_FILES);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	return MS_TEST_ERROR;
    }
    pthread_mutex_lock(&g_api_mutex);

    status = MSM_DEVICEMAN_Close(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	return MS_TEST_ERROR;
    }
    /* mkae handle ileagal  */
    
    catalogIdx = MslSrvInteractiveGetBooking(sessions[ms_test_session].u.play_to_net_params.file_name);
    if(catalogIdx <0)
    {
	return MS_TEST_ERROR;
    }
    MslSrvInteractiveCatalog[catalogIdx].playVfileHandle = MSM_MFS_HANDLE_ILLEGAL;

    return ConvertSystemStatusToMsTestStatus(status);    
}

/* response listener for pb to net. it releases the mutex we use to make the calls to msm synchronous. it is being registered on the first run of runpbtonet function */
void PBToNetResponseListener(MCM_MEDIACONN_HANDLE h_media_con,
			     MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
			     MSM_DEVICEMAN_Activity activity,
			     MSM_DEVICEMAN_STATUS status)
    
{


    /*in case of run event we dont want to unlock the mutex*/
    if (activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_RUN)
    {
	return;
    }
    /*unlock the mutex that was locked before the call */
    pthread_mutex_unlock(&g_api_mutex);

}

/* response listener for pb to net. it releases the mutex we use to make the calls to msm synchronous. it is being registered on the first run of runpbtonet function */
void PBToNetSpeedListener(MCM_MEDIACONN_HANDLE   h_media_con,
			  MSM_SP_NFY_REASON      nfy_reason,
			  MSM_SP_STATUS          status,
			  int32_t                speed)
{


    /*unlock the mutex that was locked before the call */
    pthread_mutex_unlock(&g_api_mutex);
}


/*===========================================================================*/
/* Shared Planner Server */

MS_TEST_STATUS RunSharedPlannerServer(char *file_name, MS_TEST_SESSION test_session)
{   
    SYSTEMLOCATOR_Type 		locator_type;
    SYSTEM_STATUS 		status 	   	       = MSL_SRV_STATUS_OK;
    int32_t	        	catalogIdx;
    MCM_MEDIACONN_HANDLE 	mcm_handle 	       = test_session;
    static int 			g_is_registered_to_msm = 0;

    assert(strlen(file_name) < MAX_FILE_NAME);
    strcpy(sessions[test_session].u.play_to_net_params.file_name, file_name);   
    
    /* init mutex */
    pthread_mutex_init(&g_api_mutex, NULL);
    /* have to lock so that the next lock will block the calling thread until the state callback is called */
    pthread_mutex_lock(&g_api_mutex);
    
    printf(MS_TEST_PRINT_HEADER "RunSharedPlannerServer mcm handle = %d, test_session = %d\n", mcm_handle, test_session);

    /* Get the booking entry */
    catalogIdx = MslSrvInteractiveGetBooking(file_name);
    if (catalogIdx < 0)
    {
        printf(MS_TEST_PRINT_HEADER "failed at line %d", __LINE__);
        return MS_TEST_ERROR;
    }
    if (MslSrvInteractiveCatalog[catalogIdx].recVfileHandle == MSM_MFS_HANDLE_ILLEGAL)
    {
	MSL_SRV_MFS_CloneVfileByLocator(MslSrvInteractiveCatalog[catalogIdx].recVfileLocator, 
					true, true,
					&MslSrvInteractiveCatalog[catalogIdx].playVfileHandle,
					&MslSrvInteractiveCatalog[catalogIdx].playVfileLocator);
    }
    else
    {
	MSL_SRV_MFS_CloneVfileByHandle(MslSrvInteractiveCatalog[catalogIdx].recVfileHandle, 
				       true,
				       true,
				       &MslSrvInteractiveCatalog[catalogIdx].playVfileHandle,
				       &MslSrvInteractiveCatalog[catalogIdx].playVfileLocator);
    }
    if (!SYSTEM_STATUS_IS_OK(status))
    {
        printf(MS_TEST_PRINT_HEADER "failed at line %d", __LINE__);
        return MS_TEST_ERROR;
    }
   
    /* try to use the system locator before MS */
    /* Get the type of the locator */
    if (!SYSTEM_STATUS_IS_OK(SYSTEMLOCATOR_GetType(MslSrvInteractiveCatalog[catalogIdx].playVfileLocator, &locator_type)))
    {
        printf(MS_TEST_PRINT_HEADER "failed at line %d", __LINE__);
        return MS_TEST_ERROR;
    }
    /* make sure we have a V-file locator */
    if (locator_type != SYSTEMLOCATOR_TYPE_VFILE)
    {
        printf(MS_TEST_PRINT_HEADER "failed at line %d", __LINE__);
        return MS_TEST_ERROR;
    }
    
    if (g_is_registered_to_msm == 0) /*  perform registering for notification against MSM only on the first client */
    {
	g_is_registered_to_msm = 1;
	MSM_DEVICEMAN_UnRegisterActivityResponseListener(SharedPlannerServerResponseListener);
	MSM_DEVICEMAN_RegisterActivityResponseListener(SharedPlannerServerResponseListener);
    }
    MSM_DEVICEMAN_Open(mcm_handle,
		       0,
		       MCM_MEDIACONN_TYPE_PLAYBACK,
		       MslSrvInteractiveCatalog[catalogIdx].playVfileLocator,
		       0);

    /* open the MDI */
    MSM_DEVICEMAN_Prepare(mcm_handle,
			  MSM_MC_ACT_OPEN_INDEX_FILES);
    /* wait until prepared */
    pthread_mutex_lock(&g_api_mutex);    
    MSM_DEVICEMAN_Prepare(mcm_handle,
			  MSM_MC_ACT_BUFFER_STREAM);
    /* wait until prepared */
    pthread_mutex_lock(&g_api_mutex);
    

    MSM_DEVICEMAN_Run(mcm_handle);
    /*why not locking after run - beacuse we will not get "running" until the client connects */

    return ConvertSystemStatusToMsTestStatus(status);
    /*now the mutex is locked! */
}

/*handles set stop  in play to network. calls msm directly
in order to make the calls to msm synchronous we lock a mutex after each call and release it in the callback function defined bellow  */
MS_TEST_STATUS StopSharedPlannerServer(MS_TEST_SESSION ms_test_session)
{
    SYSTEM_STATUS  	  	status;
    MCM_MEDIACONN_HANDLE  	mcm_handle = (MCM_MEDIACONN_HANDLE)ms_test_session;

    int32_t catalogIdx = 0;    


    status = MSM_DEVICEMAN_Stop(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	return MS_TEST_ERROR;
    }
    pthread_mutex_lock(&g_api_mutex);
    status = MSM_DEVICEMAN_Free(mcm_handle,MSM_MC_ACT_BUFFER_STREAM);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	return MS_TEST_ERROR;
    }
    pthread_mutex_lock(&g_api_mutex);
    status = MSM_DEVICEMAN_Free(mcm_handle,MSM_MC_ACT_OPEN_INDEX_FILES);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	return MS_TEST_ERROR;
    }
    pthread_mutex_lock(&g_api_mutex);

    status = MSM_DEVICEMAN_Close(mcm_handle);
    if (!SYSTEM_STATUS_IS_OK(status))
    {
	return MS_TEST_ERROR;
    }
    /* mkae handle ileagal  */
    
    catalogIdx = MslSrvInteractiveGetBooking(sessions[ms_test_session].u.play_to_net_params.file_name);
    if(catalogIdx <0)
    {
	return MS_TEST_ERROR;
    }
    MslSrvInteractiveCatalog[catalogIdx].playVfileHandle = MSM_MFS_HANDLE_ILLEGAL;

    return ConvertSystemStatusToMsTestStatus(status);    
}

/* response listener for pb to net. it releases the mutex we use to make the calls to msm synchronous. it is being registered on the first run of runpbtonet function */
void SharedPlannerServerResponseListener(MCM_MEDIACONN_HANDLE h_media_con,
			     MCM_MEDIACONN_ACTIVITY_TYPE activity_type,
			     MSM_DEVICEMAN_Activity activity,
			     MSM_DEVICEMAN_STATUS status)
    
{


    /*in case of run event we dont want to unlock the mutex*/
    if (activity_type == MCM_MEDIACONN_ACTIVITY_TYPE_RUN)
    {
	return;
    }
    /*unlock the mutex that was locked before the call */
    pthread_mutex_unlock(&g_api_mutex);

}

MS_TEST_STATUS MS_TEST_Setup_DB_for_Dynamic(MS_TEST_SESSION *ms_test_session){
    SYSTEM_STATUS status;
    SYSTEMCONFIG_HANDLE         fileHandle;
    char ad[6]; /*AD_xx*/
    char main_buf[7]; 
    char cur_filename[255]; 
    unsigned int adn = 0;
    unsigned int len = 0;
    unsigned int mainn = 0; 
    unsigned int buf_size = SYSTEMLOCATOR_MAX_SIZE_VFILE;

    SYSTEMLOCATOR_Handle   	recVfileLoc;
    MSM_MFS_VFILE_HANDLE        ms_test_handle ;  

    status = SYSTEMCONFIG_OpenFile(MSL_SUBST_CFG_FILE_NAME, &fileHandle);
    if (! SYSTEM_STATUS_IS_OK(status) )
    {
	printf("failed to open MSL Stream Config file: %s\n",MSL_SUBST_CFG_FILE_NAME);
	return status;
    }
    len = sizeof(cur_filename);
    /* copy the ads */
    do {
	sprintf(ad, "AD_%d", adn);
        ++adn;  
	status = SYSTEMCONFIG_GetStringValue(fileHandle, ad, "FILE_NAME", &len, &cur_filename[0]); /*,section,keyword,length,value*/
        if (status == SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND)
        {
	    printf("no FILE_NAME for %s ??\n", ad);
            return status;
	}
	else if (status == SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND)
	{
	    printf("Found total of %d ads in %s\n", adn, MSL_SUBST_CFG_FILE_NAME); 
	    break;
	}
	else if (!SYSTEM_STATUS_IS_OK(status))
	{
	    printf("failed to read FILE_NAME on %s from %s\n", ad, MSL_SUBST_CFG_FILE_NAME);
	    return status;
	}

	status = MSL_SRV_CONN_RECORD_GetVfileLoc( (char *) ms_test_storage_name, cur_filename, &recVfileLoc);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
	    printf("creating vfile locator\n");
	    MSM_MFS_CreateNewEntry(cur_filename,"RECORDING",&ms_test_handle); 
	    MSM_MFS_Vfile_CreateLocator(ms_test_handle, &recVfileLoc);
	    MSL_SRV_CONN_RECORD_SaveVfileLoc(MSL_MASTER_SRV_2, 
					     ms_test_storage_name,
					     cur_filename,
					     recVfileLoc); 
	    MSM_MFS_Vfile_Close(ms_test_handle);         
	    printf("Added a record to db %s for %s.. \n", ms_test_storage_name, cur_filename); /*msl replaces on add unconditionally*/
	}

    }while(1);

    do {
	sprintf(main_buf, "MAIN_%d", mainn);
	++mainn; 
	status = SYSTEMCONFIG_GetStringValue(fileHandle, main_buf, "FILE_NAME", &len, &cur_filename[0]); /*,section,keyword,length,value*/
        if (status == SYSTEMCONFIG_STATUS_KEYWORD_NOT_FOUND)
        {
	    printf("no FILE_NAME for %s ??\n", ad);
            return status;
	}
	else if (status == SYSTEMCONFIG_STATUS_SECTION_NOT_FOUND)
	{
	    printf("Found total of %d ads in %s\n", adn, MSL_SUBST_CFG_FILE_NAME); 
	    break;
	}
	else if (!SYSTEM_STATUS_IS_OK(status))
	{
	    printf("failed to read FILE_NAME on %s from %s\n", ad, MSL_SUBST_CFG_FILE_NAME);
	    return status;
	}
	status = MSL_SRV_CONN_RECORD_GetVfileLoc( (char *) ms_test_storage_name, cur_filename, &recVfileLoc);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
	    printf("creating vfile locator\n");
	    MSM_MFS_CreateNewEntry(cur_filename,"RECORDING",&ms_test_handle); 
	    MSM_MFS_Vfile_CreateLocator(ms_test_handle, &recVfileLoc);
	    MSL_SRV_CONN_RECORD_SaveVfileLoc(MSL_MASTER_SRV_1, 
					     ms_test_storage_name,
					     cur_filename,
					     recVfileLoc); 
	    MSM_MFS_Vfile_Close(ms_test_handle);         
	    printf("Added a record to db %s for %s.. \n", ms_test_storage_name, cur_filename); /*msl replaces on add unconditionally*/
	}
    } while(1); 
	
    return MS_TEST_OK;
}


static MSL_SUBST_MODE  MsTestConvertModeToMslMode(MS_TEST_SUBST_MODE       strategy)
{
    MSL_SUBST_MODE ret_val = MSL_SUBST_MDOE_UNDEF ; 
    if (MS_TEST_SUBST_MODE_WINDOW == strategy)
    {
	ret_val = MSL_SUBST_MDOE_WINDOW; 
    }
    if (MS_TEST_SUBST_MODE_TIMING == strategy)
    {
	ret_val = MSL_SUBST_MDOE_TIMING; 
    }
    return ret_val; 
}

/*===========================================================================*/
/* Shared Planner Client */
