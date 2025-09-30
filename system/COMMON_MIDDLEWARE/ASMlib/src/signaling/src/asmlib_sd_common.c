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

/** @addtogroup sd_common sd_common
 * @{
 */
/**
 *
 * @file   sd_common.c
 * @author Keren Tal
 * @date   Sun Dec 14 13:56:01 2008
 *
 * @brief common helper functions
 */
/*****************************************************************************\
 \Include files
 \*****************************************************************************/
 

/* system include files */
#include <string.h>
#include <stdarg.h> /* for va_list */
#include <assert.h>
 
/* project include files */
#include "asmlib_sd_common.h"
#include "asm_debug.h"
#include "asmlib_sd_client_nfy.h"
#include "asmlib_sd_initerm.h"
#include "asmlib_sd_os_port.h"
#include "asmlib_sd_reactor.h"
#include "asmlib_sd_conn_session.h"
#include "asmlib_sd_shared_session.h"
#include "asmlib_sd_index.h"
#include "asmlib_sd_inpoint_delayer.h"
#include "asmlib_sd_record.h"
#include "asmlib_sd_playback.h"

/*****************************************************************************\
\Definitions
\*****************************************************************************/

#define DSD_GENERAL_SECTION "DSD_GENERAL"
#define SD_MAX_CLLIENTS "SD_MAX_CLIENTS"
#define SD_MAX_SIMULTANEOUS_SPOTS "SD_MAX_SIMULTANEOUS_SPOTS"
#define ASMLIB_MAX_SD_CLIENTS_DEFAULT 5u
#define ASMLIB_MAX_SIMULTANEOUS_SPOTS_DEFAULT 5u

sem_t      InitFuncSyncSem;
static SYSTEM_STATUS  SdCommonStatus  = ASM_COMMON_STATUS_OK;
uint32_t nMaxAsmlibSessions=0u;
uint32_t nMaxAsmlibSharedSessions=0u;
uint32_t nMaxAsmlibSessionsInSharedSession=0u;
uint32_t nMaxPlaybackSessionsInSharedSession=0u;
uint32_t nMaxRecordSessionsInSharedSession=0u;
uint32_t nMaxSdClients=0u;
uint32_t nMaxSimultaneousSpots=0u;
uint32_t nMaxSpliceEvents=0u;
uint32_t nMaxIndexEvents=0u;
uint32_t nMaxRulesEvents=0u;
uint32_t nMaxInterruptEvents=0u;
uint32_t nMaxEvents=0u;
bool bSignalExceptionEnabled = false;
xint64_t AsmlibPtsInMilliSecond;
xint64_t AsmlibMaxPtsValue;
uint32_t AsmlibMinimumMainDurationPts=0u;
uint32_t AsmMaxSpotDurationDifference=0u;


ASM_DEFINE_LOGGING_ID

/*****************************************************************************\
\Constants
\*****************************************************************************/

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
static void SdReactorInitCallback(SD_REACTOR_NFY_DATA nfy_data);

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

uint32_t SD_GetMaxAsmlibSessions(void)
{
	return nMaxAsmlibSessions;
}
uint32_t SD_GetMaxAsmlibSharedSessions(void)
{
	return nMaxAsmlibSharedSessions;
}
uint32_t SD_GetMaxAsmlibSessionsInSharedSession(void)
{
	return nMaxAsmlibSessionsInSharedSession;
}
uint32_t SD_GetMaxAsmlibPlaybackSessionsInSharedSession(void)
{
	return nMaxPlaybackSessionsInSharedSession;
}
uint32_t SD_GetMaxAsmlibRecordSessionsInSharedSession(void)
{
	return nMaxRecordSessionsInSharedSession;
}
uint32_t SD_GetMaxSdClients(void)
{
	return nMaxSdClients;
}
uint32_t SD_GetMaxSimultaneousSpots(void)
{
	return nMaxSimultaneousSpots;
}
uint32_t SD_GetMaxSpliceEvents(void)
{
	return nMaxSpliceEvents;
}
uint32_t SD_GetMaxIndexEvents(void)
{
	return nMaxIndexEvents;
}
uint32_t SD_GetMaxRulesEvents(void)
{
	return nMaxRulesEvents;
}
uint32_t SD_GetMaxInterruptEvents(void)
{
	return nMaxInterruptEvents;
}
uint32_t SD_GetMaxEvents(void)
{
	return nMaxEvents;
}
bool SD_GetIsSignalExceptionEnabled(void)
{
	return bSignalExceptionEnabled;
}

xint64_t SD_GetAsmlibPtsInMilliSecond(void)
{
	return AsmlibPtsInMilliSecond;
}

xint64_t SD_GetAsmlibMaxPtsValue(void)
{
	return AsmlibMaxPtsValue;
}

uint32_t SD_GetAsmlibMinimumMainDurationPts(void)
{
	DIAG_DECLARE_FUNCTION("SD_GetAsmlibMinimumMainDurationPts");
	ASM_LOG_LOW_REPORT_1("SD_GetAsmlibMinimumMainDurationPts = %d", AsmlibMinimumMainDurationPts);
	return AsmlibMinimumMainDurationPts;
}

uint32_t SD_GetAsmMaxSpotDurationDifference(void)
{
	DIAG_DECLARE_FUNCTION("SD_GetAsmMaxSpotDurationDifference");
	ASM_LOG_LOW_REPORT_1("SD_GetAsmMaxSpotDurationDifference = %d", AsmMaxSpotDurationDifference);
	return AsmMaxSpotDurationDifference;
}

/*===========================================================================*/
SYSTEM_STATUS SD_COMMON_Init()
{
	SYSTEM_STATUS            status = ASM_COMMON_STATUS_OK;
	SYSTEMCONFIG_HANDLE	cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
	uint32_t intVal = 0U;

	DIAG_DECLARE_FUNCTION("SD_COMMON_Init");

	ASM_LOG_LOW_REPORT_1("SD_COMMON_Init called. status=%d",status);

	status = SYSTEMCONFIG_OpenFile(ASMLIB_CONFIG_FILE,&cfg_handle);

	if ((!SYSTEM_STATUS_IS_OK(status)) || (SYSTEMCONFIG_HANDLE_INVALID == cfg_handle))
	{
		ASM_LOG_FATAL_1 ("ASMLIB Open Config File failed return status 0x%x",status);
		status = ASM_COMMON_STATUS_FAILURE;
	}
	ASM_ERR_OK_GO(status);
	
	status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION, 
		ASMLIB_SESSION_MAX_SESSIONS, &nMaxAsmlibSessions);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_SESSION, ASMLIB_SESSION_MAX_SESSIONS, status);

		/* In non debug version we still want to load default values */
		nMaxAsmlibSessions = ASMLIB_SESSION_MAX_SESSIONS_DEFAULT;
	}

	status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION, 
		ASMLIB_SESSION_MAX_SHARED_SESSIONS, &nMaxAsmlibSharedSessions);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_SESSION, ASMLIB_SESSION_MAX_SHARED_SESSIONS, status);

		/* In non debug version we still want to load default values */
		nMaxAsmlibSharedSessions = ASMLIB_SESSION_MAX_SHARED_SESSIONS_DEFAULT;
	}

	status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION, 
		ASMLIB_SESSION_MAX_SESSIONS_IN_SHARED_SESSION, &nMaxAsmlibSessionsInSharedSession);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_SESSION, ASMLIB_SESSION_MAX_SESSIONS_IN_SHARED_SESSION, status);

		/* In non debug version we still want to load default values */
		nMaxAsmlibSessionsInSharedSession = ASMLIB_SESSION_MAX_SESSIONS_IN_SHARED_SESSION_DEFAULT;
	}
	
	status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION, 
		ASMLIB_SESSION_MAX_PLAYBACK_SESSIONS, &nMaxPlaybackSessionsInSharedSession);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_SESSION, ASMLIB_SESSION_MAX_PLAYBACK_SESSIONS, status);

		/* In non debug version we still want to load default values */
		nMaxPlaybackSessionsInSharedSession = ASMLIB_SESSION_MAX_PLAYBACK_SESSIONS_DEFAULT;
	}


	status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION, 
		ASMLIB_SESSION_MAX_RECORD_SESSIONS_IN_SHARED, &nMaxRecordSessionsInSharedSession);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_SESSION, ASMLIB_SESSION_MAX_RECORD_SESSIONS_IN_SHARED, status);
		
		/* In non debug version we still want to load default values */
		nMaxRecordSessionsInSharedSession = ASMLIB_SESSION_MAX_RECORD_SESSIONS_IN_SHARED_DEFAULT;
	}

	status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, DSD_GENERAL_SECTION, 
		SD_MAX_CLLIENTS, &nMaxSdClients);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			DSD_GENERAL_SECTION, SD_MAX_CLLIENTS, status);

		/* In non debug version we still want to load default values */
		nMaxSdClients = ASMLIB_MAX_SD_CLIENTS_DEFAULT;
	}

	status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, DSD_GENERAL_SECTION, 
		SD_MAX_SIMULTANEOUS_SPOTS, &nMaxSimultaneousSpots);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			DSD_GENERAL_SECTION, SD_MAX_SIMULTANEOUS_SPOTS, status);

		/* In non debug version we still want to load default values */
		nMaxSimultaneousSpots = ASMLIB_MAX_SIMULTANEOUS_SPOTS_DEFAULT;
	}

	status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_PLAYLIST,
		ASMLIB_PLAYLIST_SIGNAL_EXCEPTION_ENABLED, &intVal);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_SIGNAL_EXCEPTION_ENABLED, status);

		/* In non debug version we still want to load default values */
		bSignalExceptionEnabled = ASMLIB_PLAYLIST_SIGNAL_EXCEPTION_ENABLED_DEFAULT;
	}
	else
	{
		bSignalExceptionEnabled=(intVal==1U) ? true : false;
	}

	status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_PLAYLIST,
			ASMLIB_PLAYLIST_MINIMUM_MAIN_DURATION_PTS, &AsmlibMinimumMainDurationPts);
	if(!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_MINIMUM_MAIN_DURATION_PTS, status);
		/* In non debug version we still want to load default values */
		AsmlibMinimumMainDurationPts = ASMLIB_PLAYLIST_MINIMUM_MAIN_DURATION_PTS_DEFAULT;
	}

	status = SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_PLAYLIST,
                ASMLIB_PLAYLIST_MAX_SPOT_DURATION_DIFF, &AsmMaxSpotDurationDifference);
        if (!SYSTEM_STATUS_IS_OK(status))
        {
                ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
                        ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_MAX_SPOT_DURATION_DIFF, status);

                /* In non debug version we still want to load default values */
                AsmMaxSpotDurationDifference = ASMLIB_PLAYLIST_MAX_SPOT_DURATION_DIFF_DEFAULT;
        }

	status = SYSTEMCONFIG_GetInt64Value(cfg_handle, ASMLIB_SECTION_PLAYLIST,
		ASMLIB_PLAYLIST_PTS_IN_MILLISECOND, (xuint64_t*)&AsmlibPtsInMilliSecond);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_PTS_IN_MILLISECOND, status);

		/* In non debug version we still want to load default values */
		AsmlibPtsInMilliSecond = i32_to_xint64_t(ASMLIB_PLAYLIST_PTS_IN_MILLISECOND_DEFAULT_HIGH, 
			ASMLIB_PLAYLIST_PTS_IN_MILLISECOND_DEFAULT_LOW);
	}

	status = SYSTEMCONFIG_GetInt64Value(cfg_handle, ASMLIB_SECTION_PLAYLIST,
		ASMLIB_PLAYLIST_MAX_PTS_VALUE, (xuint64_t*)&AsmlibMaxPtsValue);
	if (!SYSTEM_STATUS_IS_OK(status))
	{
		ASM_LOG_FATAL_3("Unable read section: %s ,Key: %s ,Stat: 0x%x Using Default",
			ASMLIB_SECTION_PLAYLIST, ASMLIB_PLAYLIST_MAX_PTS_VALUE, status);

		/* In non debug version we still want to load default values */
		AsmlibMaxPtsValue = i32_to_xint64_t(ASMLIB_PLAYLIST_MAX_PTS_VALUE_DEFAULT_HIGH, 
			ASMLIB_PLAYLIST_MAX_PTS_VALUE_DEFAULT_LOW);
	}

	nMaxSpliceEvents = nMaxAsmlibSessions*2u*nMaxSimultaneousSpots; /* 2 splice events per session (to support in and out) */
	nMaxIndexEvents = nMaxAsmlibSessions*2u*nMaxSimultaneousSpots; /* 2 index events per session (to support in and out) */
	nMaxRulesEvents = nMaxAsmlibSessions*nMaxSimultaneousSpots; /* one rules event per session. @note rules event is ~4KB size! */
	nMaxInterruptEvents = nMaxAsmlibSessions*nMaxSimultaneousSpots; /* one interrupt event per session. */
	nMaxEvents = nMaxSpliceEvents+nMaxIndexEvents+nMaxRulesEvents/*+nMaxInterruptEvents*/;
	ASM_LOG_LOW_REPORT_5("nMaxSpliceEvents=%d nMaxIndexEvents=%d nMaxRulesEvents=%d nMaxInterruptEvents=%d nMaxEvents=%d",
		nMaxSpliceEvents,nMaxIndexEvents,nMaxRulesEvents,nMaxInterruptEvents,nMaxEvents);

    status = SD_OS_PORT_Init(cfg_handle);
	ASM_LOG_LOW_REPORT_1("SD_OS_PORT_Init returned status=%d",status);
    ASM_ERR_OK_GO(status);

    status = SD_INITERM_Init();
	ASM_LOG_LOW_REPORT_1("SD_INITERM_Init returned status=%d",status);
    ASM_ERR_OK_GO(status);

    status =  SD_REACTOR_Init();
	ASM_LOG_LOW_REPORT_1("SD_REACTOR_Init returned status=%x",status);
    ASM_ERR_OK_GO(status);

	ASM_LOG_LOW_REPORT_0("Calling SD_CLIENT_NFY_Init");
    status =  SD_CLIENT_NFY_Init();
	ASM_LOG_LOW_REPORT_1("SD_CLIENT_NFY_Init returned status=%d",status);
    ASM_ERR_OK_GO(status);

	ASM_LOG_LOW_REPORT_0("Calling SD_RECORD_Init");
	status = SD_RECORD_Init();
	ASM_LOG_LOW_REPORT_1("SD_RECORD_Init returned status=%d",status);
    ASM_ERR_OK_GO(status);

	ASM_LOG_LOW_REPORT_0("Calling SD_PLAYBACK_Init");
	status = SD_PLAYBACK_Init();
	ASM_LOG_LOW_REPORT_1("SD_PLAYBACK_Init returned status=%d",status);
    ASM_ERR_OK_GO(status);


ASM_EXIT_POINT
	if(cfg_handle != SYSTEMCONFIG_HANDLE_INVALID)
	{
		status=SYSTEMCONFIG_CloseFile(cfg_handle);
		cfg_handle = SYSTEMCONFIG_HANDLE_INVALID;
	}
    return status;
}

SYSTEM_STATUS SD_COMMON_Prepare()
{
	SYSTEM_STATUS            status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_COMMON_Prepare");

    /* Create semaphore for synching threads and blocking user
       created locked. */
	status=SD_OS_PORT_CreateSemaphore(&InitFuncSyncSem, 1u);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	ASM_LOG_LOW_REPORT_0("Aquiring InitFuncSyncSem");
	status=SD_OS_PORT_AcquireSemaphore(&InitFuncSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /* The rest of the init is done on the event manager thread */
    status = SD_REACTOR_CallMeNow(SdReactorInitCallback, NULL, NULL, 0u);
    ASM_ERR_OK_GO(status);

    ASM_LOG_HIGH_REPORT_0("user blocking on semaphore: InitFuncSyncSem");
    /* block caller until initialization status updated, this semaphore will
       be released in the function SdReactorInitCallback() */
	ASM_LOG_LOW_REPORT_0("Aquiring InitFuncSyncSem");
    status=SD_OS_PORT_AcquireSemaphore(&InitFuncSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
    ASM_LOG_HIGH_REPORT_0("user unblocked: InitFuncSyncSem");

    /* check the reactor init status */
    status = SdCommonStatus;
    ASM_ERR_OK_GO(status);

ASM_EXIT_POINT
	
    return status;
}

/*===========================================================================*/
SYSTEM_STATUS SD_COMMON_Term()
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;

	DIAG_DECLARE_FUNCTION("SD_COMMON_Term");
	
    ASM_LOG_LOW_REPORT_0("SD Term called");
	
 	status = SD_INPOINT_DELAYER_Term();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	status = SD_PARSER_Term();
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	status = SD_CONN_SESSION_Term();
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	status = SD_SHARED_SESSION_LIST_Term();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	status = SD_SHARED_SESSION_Term();
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	status = SD_EVENT_Term();
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
    status=SD_OS_PORT_Term();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	status = SYSTEMTIME_Term();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	status =  SYSTEMALARM_Term();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
    ASM_LOG_LOW_REPORT_1("SD Term Done. status=0x%x",status);

	ASM_EXIT_POINT

    return status;
}

/*===========================================================================*/
uint32_t SD_XI64Low(const xint64_t *value)
{
    return xint64_t_low(value);
}

/*===========================================================================*/
int32_t SD_XI64Hi(const xint64_t *value)
{
    return xint64_t_high(value);
}

void SD_XI64SetLong(xint64_t* ptarget, int32_t high, uint32_t low)
{
	*ptarget = i32_to_xint64_t(high, low);
}
void SD_XI64Add(xint64_t* presult, const xint64_t* porigin, const xint64_t* poffset) /* *presult = *porigin + *poffset */
{
	*presult = xint64_t_add(porigin,poffset);
	
}
void	SD_XI64Sub(xint64_t* presult, const xint64_t* porigin, const xint64_t* poffset) /* *presult = *porigin - *poffset */
{
	*presult = xint64_t_sub(porigin,poffset);
}

void SD_XI64Set(xint64_t* ptarget, const xint64_t* porigin)
{
	*ptarget = i32_to_xint64_t(xint64_t_high(porigin), xint64_t_low(porigin));
}

char*	SD_XI64ToChar(const xint64_t* ptarget)
{ /* can't be used more than one at a time */
	static char string[50];

	sprintf(string, "(%d,%u)", xint64_t_high(ptarget), xint64_t_low(ptarget));

	return string;
}

/*****************************************************************************/
/** @name Private Functions                                                   */
/* @{                                                                        */
/*****************************************************************************/
/**
 * @brief continue of the init function on the SD_REACTOR thread
 * @pre SD_COMMON_Init
 *
 * @param nfy_data init data to the thread
 *
 * @temporal synchronous, immediate
 * @sa SD_COMMON_Init, SD_REACTOR_Init
 */
static void SdReactorInitCallback(
								  SD_REACTOR_NFY_DATA nfy_data)
{
    SYSTEM_STATUS      status = ASM_COMMON_STATUS_OK;
	uint32_t size_of_uint32_t;
	uint32_t size_of_uint8_t_p;
	
	DIAG_DECLARE_FUNCTION("SdReactorInitCallback");

    ASM_LOG_HIGH_REPORT_0("IN");
	
	status =  SYSTEMALARM_Init();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	status = SYSTEMTIME_Init();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
    status = SD_EVENT_Init();
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	status = SD_SHARED_SESSION_Init();
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    status = SD_SHARED_SESSION_LIST_Init();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
    status = SD_CONN_SESSION_Init();
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
    status = SD_PARSER_Init();
    ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));
	
	status = SD_INPOINT_DELAYER_Init();
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

    /*
	in various places in the code, assuming this
	(when calculating alignment of buffer's beginning)
    */
#if defined(__LP64__)
	size_of_uint32_t = sizeof(uintptr_t);
	size_of_uint8_t_p = sizeof(uint8_t*);
#else
	size_of_uint32_t = sizeof(uint32_t);
	size_of_uint8_t_p = sizeof(uint8_t*);
#endif
    ASM_ERR_CHECK_RAISE((size_of_uint32_t==size_of_uint8_t_p),status,ASM_COMMON_STATUS_FAILURE);
	
	ASM_EXIT_POINT
    ASM_LOG_HIGH_REPORT_0("Reactor context init completed");
	
    /* release the semaphore, to unblock SD_COMMON_Init,
	with the correct status */
	ASM_LOG_LOW_REPORT_0("Releasing InitFuncSyncSem");
	status=SD_OS_PORT_ReleaseSemaphore(&InitFuncSyncSem);
	ASM_ERR_AB(SYSTEM_STATUS_IS_OK(status));

	SdCommonStatus=status;
	
    return;
}

/*****************************************************************************/
/* @}                                                                        */
/* End of Private Functions                                                   */
/*****************************************************************************/

/** @} end addtogroup sd_common
 */
