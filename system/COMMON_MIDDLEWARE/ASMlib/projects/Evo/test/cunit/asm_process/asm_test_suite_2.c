/*
    Copyright (c) NDS Limited 2006

    P R O P R I E T A R Y  & C O N F I D E N T I A L

    The copyright of this code and related documentation together with
    any other associated intellectual property rights are vested in
    NDS Limited and may not be used except in accordance with the terms
    of the licence that you have entered into with NDS Limited.
    Use of this material without an express licence from NDS Limited
    shall be an infringement of copyright and any other intellectual
    property rights that may be incorporated with this material.
*/

/*
*********************************************************************
Revision Properties:
--------------------
$User:$
$Revision:$
$Date:$
$Activity:$
$Comments:$
*********************************************************************
*/

/******************************************************************************\
  \Include files
\******************************************************************************/
#include <fcntl.h>

#include "sysinit_api.h"
#include "systemobject.h"
#include "systemlocator.h"
#include "systemobject_sci.h"
#include "systemtime.h"
#include "memman.h"
#include "memman_api.h"
#include "diag.h"
#include "asm_test_suites.h"
#include "asm_session.h"
#include "asm_playlist.h"
#include "asm_mpl_session.h"
#include "asm_test_utils.h"
#include "asmlib_mpl_api.h"
#include "asm_test_debug.h"
#include "asm_deviceman_event.h"
#include "asmlib_so.h"
#include "asmlib_sd_conn_session.h"
#include "asmlib_sd_event.h"
#include "asmlib_sd_os_port.h"
#include "asmlib_sd_matcher_port.h"
#include "asmlib_sd_shared_session.h"
#ifdef INCREASE_GCOV
#include "asmlib_fsm.h"
#include "asm_mpl_fsm.h"
#endif

/******************************************************************************\
  \Definitions
\******************************************************************************/

#define TEST_ASMLIB_CONFIG_FILE "/NDS/config/asmlib.cfg"
#define TEST_ASMLIB_CONFIG_FILE_BACKUP "/NDS/config/asmlib_backup.cfg"
#define TEST_ASMLIB_CONFIG_FILE_BAD1 "/NDS/config/asmlib_bad1.cfg"

#ifdef INCREASE_GCOV
typedef struct fsm_trans {
    uint16_t new_state;           /* new state */
    ASM_FSM_ACTION action;       /* action on this transition */
} FSM_TRANS;

/*********  FSM defenitions ************************************************************/
typedef struct fsm_timer 
{
    uint32_t   milli;
    uint16_t input;
} FSM_TIMER;

typedef struct _fsm_definition 
{ 
  ASM_FSM_DEFINITION_INFO def_info;

  uint16_t     min_state, max_state, num_states;
  uint16_t     min_input, max_input, num_inputs;
  FSM_TRANS   *table;        /* transitions table in size of states_num*inputs_num */
  FSM_TIMER   *timeouts;     /* timeouts array in size of states_num */
  uint16_t 	  instances_count;   /* number of live instances of this FSM definition */
  
} FSM_DEFINITION; 

typedef struct _fsm
{  
    ASM_FSM_INIT    init;                /* initialization data */ 
	int8_t		name[ASMLIB_FSM_MAX_INSTANCE_NAME_LEN];  /* name of instance */
    uint16_t    state_offset;        /* current state of the FSM */
    uint16_t    input_offset;        /* input value that will be processed */
    bool		input_available;     /* true if input is available, false otherwise */
	uint16_t     timeout_input;		  /* input to be sent as callback paramter when timeout */
    SYSTEMALARM_ALARM_HANDLE   alarm_handle;	 /* alarm used for timeout */	
	bool		 alarm_expected;	  /* true after alarm is set, false if alarm is not set, cancled or timed out */
	bool         in_action;           /* when action is preformed this flag is true */
	
} FSM;
#endif

/*****************************************************************************\
  \Variables
\*****************************************************************************/
ASM_TEST_DEFINE_LOGGING_ID

static ASM_COMMON_SESSION_HANDLE LiveSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
static MCM_MEDIACONN_HANDLE LiveSessionConnection1 = 0U;
static ASM_COMMON_SESSION_HANDLE RecordSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
static MCM_MEDIACONN_HANDLE RecordSessionConnection1 = 0U;
static ASM_COMMON_SESSION_HANDLE RecordSession2 = ASM_COMMON_SESSION_HANDLE_INVALID;
static MCM_MEDIACONN_HANDLE RecordSessionConnection2 = 0U;
static ASM_COMMON_SESSION_HANDLE PlaybackSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
static MCM_MEDIACONN_HANDLE PlaybackSessionConnection1 = 0U;


char *AsmTest2_ShrecPath1 = "AsmTest2 shrec_path 1";
char *AsmTest2_ShrecPath2 = "AsmTest2 shrec_path 2";
char *AsmTest2_ShrecPath3 = "AsmTest2 shrec_path 3";


char *AsmTest2_VFilePath1 = "AsmTest2 vfile_path 1";
char *AsmTest2_VFilePath2 = "AsmTest2 vfile_path 2";
char *AsmTest2_VFilePath3 = "AsmTest2 vfile_path 3";

bool bAsyncRequestReceived = false;

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/
static int asmTestSuiteInit_2(void);
static int asmTestSuiteCleanup_2(void);

static void asmTest2_0(void);
static void asmTest2_1(void);
static void asmTest2_2(void);
static void asmTest2_3(void);
static void asmTest2_4(void);
static void asmTest2_5(void);
static void asmTest2_6(void);
static void asmTest2_7(void);
static void asmTest2_8(void);
static void asmTest2_9(void);
static void asmTest2_10(void);
static void asmTest2_11(void);
static void asmTest2_12(void);
static void asmTest2_13(void);
static void asmTest2_14(void);
static void asmTest2_15(void);
static void asmTest2_16(void);
static void asmTest2_17(void);
static void asmTest2_18(void);
static void asmTest2_19(void);
static void asmTest2_20(void);
static void asmTest2_21(void);
static void asmTest2_22(void);
static void asmTest2_23(void);
static void asmTest2_24(void);
static void asmTest2_25(void);
static void asmTest2_26(void);
static void asmTest2_27(void);
static void asmTest2_28(void);
static void asmTest2_29(void);
static void asmTest2_4_reports(void);
static void asmTest2_15_reports(void);



static void ASM_TEST2_SessionDestroyCallback (ASM_COMMON_SESSION_HANDLE hSession, 
									   SYSTEM_STATUS nStatus, 
									   void* pUserData);

static void ASM_TEST_CompletionCallback (ASM_COMMON_SESSION_HANDLE hSession, 
										 SYSTEM_STATUS nStatus, 
										 void* pUserData);

static void ASM_TEST_CheckAsyncSuspend(ASM_COMMON_SESSION_HANDLE hSession);

/******************************************************************************\
  \Constants
\******************************************************************************/
static const CU_TestInfo asmTestSuiteTestsArray_2[] = {
	{ "[2.0] asm session API init", asmTest2_0 },
	{ "[2.1] asm session API term", asmTest2_1 },
	{ "[2.2] asm create live session", asmTest2_2 },
	{ "[2.3] asm attach live connection", asmTest2_3 },
	{ "[2.4] asm destroy live session", asmTest2_4 },
	{ "[2.5] asm create record session", asmTest2_5 },
	{ "[2.6] asm attach record connection", asmTest2_6 },
	{ "[2.7] asm destroy record session", asmTest2_7 },
	{ "[2.8] asm create record_2 session", asmTest2_8 },
	{ "[2.9] asm attach record_2 connection", asmTest2_9 },
	{ "[2.10] asm destroy record_2 session", asmTest2_10 },
	{ "[2.11] check live and record are not shared", asmTest2_11 },
	{ "[2.12] check live and record are shared", asmTest2_12 },
	{ "[2.13] asm create playback session", asmTest2_13 },
	{ "[2.14] asm attach playback connection", asmTest2_14 },
	{ "[2.15] asm destroy playback session", asmTest2_15 },
	{ "[2.16] check playback and record are not shared", asmTest2_16 },
	{ "[2.17] asm create playback with invalid params session", asmTest2_17 },
	{ "[2.18] asm attach playback with invalid params connection", asmTest2_18 },
	{ "[2.19] asm destroy playback with invalid params session", asmTest2_19 },
	{ "[2.20] asm create live session with missing data", asmTest2_20 },
	{ "[2.21] asm create record session with missing data", asmTest2_21 },
	{ "[2.22] asm create playback session with missing data", asmTest2_22 },
	{ "[2.23] asm session destroyed", asmTest2_23 },
	{ "[2.24] asm session destroyed 2", asmTest2_23 },
	{ "[2.25] asm session destroyed 3", asmTest2_23 },
	{ "[2.26] Create Max+1 number of sessions", asmTest2_24 },
	{ "[2.27] asm session API init with default values", asmTest2_25 },
	{ "[2.28] asm destroy live session with session reports", asmTest2_4_reports },
	{ "[2.29] asm destroy playback session with session reports", asmTest2_15_reports },
	{ "[2.30] asmlib invalid parameters", asmTest2_26 }

};


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/

static void asmTest2_0(void)
{
  DIAG_DECLARE_FUNCTION("asmTest2_0");

  ASM_TEST_LOG_FN_ENTRY();
	ASM_TEST_TRY(ASM_SESSION_Init());
	return;
}
/*===========================================================================*/
static void asmTest2_1(void)
{
  DIAG_DECLARE_FUNCTION("asmTest2_1");

  ASM_TEST_LOG_FN_ENTRY();
	ASM_TEST_TRY(ASM_SESSION_Terminate());
	return;
}

/*===========================================================================*/
static void asmTest2_2(void)
{
	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	SYSTEMLOCATOR_Handle hSourceLocator;
	ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	uint32_t numOfReports = 0;
	ASM_ATM_STUB_SESSION_REPORT sessionReport;
	SYSTEMOBJECT_HANDLE sciHandle;

	DIAG_DECLARE_FUNCTION("asmTest2_2");

	ASM_TEST_LOG_FN_ENTRY();
	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_LIVE));

	ASMTestCreateServiceLocator(1, &hSourceLocator);
	
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,hSourceLocator));

	ASM_TEST_TRY(SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SCI, &sciHandle));

	ASM_TEST_TRY(SYSTEMOBJECT_SetInteger(sciHandle, 
							SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS, 
							SYSTEMOBJECT_SCI_SERVICE_STATUS_SERVICE_COMPONENTS_AVAILABLE));

	ASM_TEST_TRY(ASM_SESSION_PBagSetSCISystemObject(hSessionPBag,sciHandle));
	ASM_TEST_TRY(SYSTEMOBJECT_Delete(sciHandle));

	ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, &hSession));
	ASM_CHECK_TRUE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_CHECK_TRUE((numOfReports + 1) == ASM_ATM_STUB_GetNumOfSessionReports());

	memset(&sessionReport, 0U, sizeof(sessionReport));
	/* POP Report - Pops Oldest which should be StartSession-Live */
	ASM_ATM_STUB_PopNextSessionReport(&sessionReport);
	ASM_CHECK_TRUE(sessionReport.sessionEventType == E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_START);
	ASM_CHECK_TRUE(sessionReport.sessionType == ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	ASM_CHECK_TRUE(sessionReport.sessionHandle == hSession);

	ASM_TEST_TRY(ASM_SESSION_Resume(hSession));

	ASM_TEST_TRY(SYSTEMOBJECT_Create(SYSTEMOBJECT_TYPE_SCI, &sciHandle));

	ASM_TEST_TRY(SYSTEMOBJECT_SetInteger(sciHandle,
							SYSTEMOBJECT_SCI_PROPID_I_SERVICE_STATUS, 
							SYSTEMOBJECT_SCI_SERVICE_STATUS_SERVICE_COMPONENTS_AVAILABLE));

	ASM_TEST_TRY(ASM_SESSION_UpdateLiveSessionSCI(hSession,sciHandle));
	ASM_TEST_TRY(SYSTEMOBJECT_Delete(sciHandle));

	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));

	LiveSession1 = hSession;
}

/*===========================================================================*/
static void asmTest2_24(void)
{
	int i = 0;
	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	SYSTEMLOCATOR_Handle hSourceLocator;
	ASM_COMMON_SESSION_HANDLE hSessions[ASMLIB_SESSION_MAX_SHARED_SESSIONS_DEFAULT];// = ASM_COMMON_SESSION_HANDLE_INVALID;
	ASM_COMMON_SESSION_HANDLE hSession_extra = ASM_COMMON_SESSION_HANDLE_INVALID;
	SYSTEMCONFIG_HANDLE		cfg_handle = SYSTEMCONFIG_HANDLE_INVALID; 
	unsigned int nMaxSessions = 0U;
	ASM_TEST_SESSION_DESTROY_NOTIFICATION notification;

	DIAG_DECLARE_FUNCTION("asmTest2_24");
	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_LOG_LOW_REPORT_0("ASM MAX SESSIONS + 1 ERROR START");

	ASM_TEST_TRY(SYSTEMCONFIG_OpenFile("asmlib.cfg",&cfg_handle));

	/* currently there are not shared sessions exist, so the max number of sessions 
	actually limited by max number of Shared sessions */
	ASM_TEST_TRY(SYSTEMCONFIG_GetIntegerValue(cfg_handle, ASMLIB_SECTION_SESSION, 
		ASMLIB_SESSION_MAX_SHARED_SESSIONS, &nMaxSessions));

	ASM_TEST_TRY(SYSTEMCONFIG_CloseFile(cfg_handle));


	/* create Max number of sessions */
	for(i=0; i<nMaxSessions; i++)
	{
		hSessions[i]=ASM_COMMON_SESSION_HANDLE_INVALID;

		ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
		ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

		ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_LIVE));

		ASM_TEST_TRY (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &hSourceLocator));
		ASM_TEST_TRY (SYSTEMLOCATOR_SetIntegerProperty(hSourceLocator, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, i));
		ASM_TEST_TRY (SYSTEMLOCATOR_SetIntegerProperty(hSourceLocator, SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID, i));
		ASM_TEST_TRY (SYSTEMLOCATOR_SetIntegerProperty(hSourceLocator, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, i));	 
		
		ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,hSourceLocator));

		ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, &hSessions[i]));
		ASM_CHECK_TRUE(hSessions[i] != ASM_COMMON_SESSION_HANDLE_INVALID);

		ASM_TEST_TRY(ASM_SESSION_Resume(hSessions[i]));

		ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));
		ASM_TEST_TRY(SYSTEMLOCATOR_Delete(hSourceLocator));
	}

	/*Create One more session which should fail*/

	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_LIVE));

	ASM_TEST_TRY (SYSTEMLOCATOR_CreateEmpty(SYSTEMLOCATOR_PROTOCOL_DVB, SYSTEMLOCATOR_TYPE_PROGRAMME_INSTANCE, &hSourceLocator));
	ASM_TEST_TRY (SYSTEMLOCATOR_SetIntegerProperty(hSourceLocator, SYSTEMLOCATOR_PROPID_I_ORIGINAL_NETWORK_ID, nMaxSessions));
	ASM_TEST_TRY (SYSTEMLOCATOR_SetIntegerProperty(hSourceLocator, SYSTEMLOCATOR_PROPID_I_CARRIER_NETWORK_ID, nMaxSessions));
	ASM_TEST_TRY (SYSTEMLOCATOR_SetIntegerProperty(hSourceLocator, SYSTEMLOCATOR_PROPID_I_SERVICE_ID, nMaxSessions));	 
	
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,hSourceLocator));

	ASM_TEST_FAILURE(ASM_SESSION_Create(hSessionPBag, &hSession_extra));
	ASM_CHECK_TRUE(hSession_extra == ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));
	ASM_TEST_TRY(SYSTEMLOCATOR_Delete(hSourceLocator));

	/* destroy all the sessions */
	for(i=0; i<nMaxSessions; i++)
	{
		ASM_TEST_TRY(ASM_SESSION_Destroy(hSessions[i], ASM_TEST2_SessionDestroyCallback, NULL));
		
		ASM_TEST_Time_DelayMilli(250U);

		notification.m_nStatus = ASM_COMMON_STATUS_FAILURE;
		ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
			ASM_TEST_ASYNC_EVENT_TYPE_SESSION_DESTROYED,
			sizeof(notification), &notification);	
		ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(notification.m_nStatus));
		ASM_TEST_LOG_LOW_REPORT_1("Got SESSION_DESTROYED on session=%d", notification.m_hSession);
	}

	ASM_TEST_LOG_LOW_REPORT_0("ASM MAX SESSIONS + 1 ERROR END");

}

static void asmTest2_25(void)
{
  /* uses modified asmlib.cfg, should use default values for creating memory pool */
  int res=0;

  DIAG_DECLARE_FUNCTION("asmTest2_25");

  ASM_TEST_LOG_FN_ENTRY();
  
 #ifndef STBS
  res = link(TEST_ASMLIB_CONFIG_FILE,TEST_ASMLIB_CONFIG_FILE_BACKUP);
  printf("after link(%s,%s) res=%d\n",TEST_ASMLIB_CONFIG_FILE,TEST_ASMLIB_CONFIG_FILE_BACKUP,res);
  res = unlink(TEST_ASMLIB_CONFIG_FILE);
  printf("after unlink(%s) res=%d\n",TEST_ASMLIB_CONFIG_FILE,res);
  res = link(TEST_ASMLIB_CONFIG_FILE_BAD1,TEST_ASMLIB_CONFIG_FILE);
  printf("after link(%s,%s) res=%d\n",TEST_ASMLIB_CONFIG_FILE_BAD1,TEST_ASMLIB_CONFIG_FILE,res);

  ASM_TEST_TRY(ASM_SESSION_Init());
  
  res = unlink(TEST_ASMLIB_CONFIG_FILE);
  printf("after unlink(%s) res=%d\n",TEST_ASMLIB_CONFIG_FILE,res);
  res = link(TEST_ASMLIB_CONFIG_FILE_BACKUP,TEST_ASMLIB_CONFIG_FILE);
  printf("after link(%s,%s) res=%d\n",TEST_ASMLIB_CONFIG_FILE_BACKUP,TEST_ASMLIB_CONFIG_FILE,res);
  res = unlink(TEST_ASMLIB_CONFIG_FILE_BACKUP);
  printf("after unlink(%s) res=%d\n",TEST_ASMLIB_CONFIG_FILE_BACKUP,res);
#endif
  
  return;
}

/*===========================================================================*/
static void asmTest2_3(void)
{
  DIAG_DECLARE_FUNCTION("asmTest2_3");

  ASM_TEST_LOG_FN_ENTRY();
  LiveSessionConnection1 = 1U;

	ASM_CHECK_TRUE(LiveSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Attach(LiveSession1,LiveSessionConnection1));
}

/*===========================================================================*/
static void asmTest2_4(void)
{
    DIAG_DECLARE_FUNCTION("asmTest2_4");

    ASM_TEST_LOG_FN_ENTRY();
	ASM_CHECK_TRUE(LiveSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(LiveSession1, ASM_TEST2_SessionDestroyCallback, NULL));
}

/*===========================================================================*/
static void asmTest2_4_reports(void)
{
	uint32_t numOfReports = 0;
    ASM_ATM_STUB_SESSION_REPORT sessionReport;

    DIAG_DECLARE_FUNCTION("asmTest2_4");

    ASM_TEST_LOG_FN_ENTRY();
	ASM_CHECK_TRUE(LiveSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(LiveSession1, ASM_TEST2_SessionDestroyCallback, NULL));

	ASM_CHECK_TRUE((numOfReports + 1) == ASM_ATM_STUB_GetNumOfSessionReports());

	memset(&sessionReport, 0U, sizeof(sessionReport));
	/* POP Report - Pops Oldest which should be StartSession-Live */
	ASM_ATM_STUB_PopNextSessionReport(&sessionReport);
	ASM_CHECK_TRUE(sessionReport.sessionEventType == E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP);
	ASM_CHECK_TRUE(sessionReport.sessionType == ATM_COMMON_REPORT_SESSION_TYPE_LIVE);
	ASM_CHECK_TRUE(sessionReport.sessionHandle == LiveSession1);

}

/*===========================================================================*/
static void asmTest2_23(void)
{
	ASM_TEST_SESSION_DESTROY_NOTIFICATION notification;
  
  DIAG_DECLARE_FUNCTION("asmTest2_23");

  ASM_TEST_LOG_FN_ENTRY();

	notification.m_nStatus = ASM_COMMON_STATUS_FAILURE;

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SESSION_DESTROYED,
		sizeof(notification), &notification);	

	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(notification.m_nStatus));
  ASM_TEST_LOG_LOW_REPORT_1("Got SESSION_DESTROYED on session=%d", notification.m_hSession);

	if(notification.m_hSession == LiveSession1)
	{
		LiveSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
		LiveSessionConnection1 = 0U;
	}
	else if(notification.m_hSession == RecordSession1)
	{
		RecordSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
		RecordSessionConnection1 = 0U;
	}
	else if(notification.m_hSession == RecordSession2)
	{
		RecordSession2 = ASM_COMMON_SESSION_HANDLE_INVALID;
		RecordSessionConnection2 = 0U;
	}
	else if(notification.m_hSession == PlaybackSession1)
	{
		PlaybackSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
		PlaybackSessionConnection1 = 0U;
	}
	

}

/*===========================================================================*/
static void asmTest2_5(void)
{
	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	SYSTEMLOCATOR_Handle hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;

  DIAG_DECLARE_FUNCTION("asmTest2_5");

  ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_RECORD));

	ASMTestCreateServiceLocator(1, &hLocator);
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,hLocator));

	ASM_TEST_TRY(ASM_SESSION_PBagSetPCatEntry(hSessionPBag,5U));

	hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASMTestCreateShrecLocator((uint8_t*)AsmTest2_ShrecPath1, &hLocator);
	ASM_TEST_TRY(ASM_SESSION_PBagSetShrec(hSessionPBag,hLocator));

	ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, &hSession));
	ASM_CHECK_TRUE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_Resume(hSession));

	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));

	RecordSession1 = hSession;
}

/*===========================================================================*/
static void asmTest2_6(void)
{
  DIAG_DECLARE_FUNCTION("asmTest2_6");

  ASM_TEST_LOG_FN_ENTRY();
	RecordSessionConnection1 = 1U;

	ASM_CHECK_TRUE(RecordSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Attach(RecordSession1,RecordSessionConnection1));
}

/*===========================================================================*/
static void asmTest2_7(void)
{
  DIAG_DECLARE_FUNCTION("asmTest2_7");

  ASM_TEST_LOG_FN_ENTRY();
	ASM_CHECK_TRUE(RecordSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(RecordSession1, ASM_TEST2_SessionDestroyCallback, NULL));
}

/*===========================================================================*/
static void asmTest2_8(void)
{
	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	SYSTEMLOCATOR_Handle hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;

  DIAG_DECLARE_FUNCTION("asmTest2_8");

  ASM_TEST_LOG_FN_ENTRY();
	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_RECORD));

	ASMTestCreateServiceLocator(2, &hLocator);
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,hLocator));

	ASM_TEST_TRY(ASM_SESSION_PBagSetPCatEntry(hSessionPBag,7U));

	hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASMTestCreateShrecLocator((uint8_t*)AsmTest2_ShrecPath2, &hLocator);
	ASM_TEST_TRY(ASM_SESSION_PBagSetShrec(hSessionPBag,hLocator));

	ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, &hSession));
	ASM_CHECK_TRUE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_Resume(hSession));

	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));

	RecordSession2 = hSession;
}

/*===========================================================================*/
static void asmTest2_9(void)
{
  DIAG_DECLARE_FUNCTION("asmTest2_9");

  ASM_TEST_LOG_FN_ENTRY();
  RecordSessionConnection2 = 2U;

	ASM_CHECK_TRUE(RecordSession2 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Attach(RecordSession2,RecordSessionConnection2));
}

/*===========================================================================*/
static void asmTest2_10(void)
{
  DIAG_DECLARE_FUNCTION("asmTest2_10");

  ASM_TEST_LOG_FN_ENTRY();
	ASM_CHECK_TRUE(RecordSession2 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(RecordSession2, ASM_TEST2_SessionDestroyCallback, NULL));
}

/*===========================================================================*/
static void asmTest2_11(void)
{
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MPL_MAX_SHARED_SESSIONS];
	uint32_t nSessionsNumber = ASM_MPL_MAX_SHARED_SESSIONS;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;

  DIAG_DECLARE_FUNCTION("asmTest2_11");

  ASM_TEST_LOG_FN_ENTRY();
	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessionHandle(LiveSession1, &hSharedSession));

	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions, &nSessionsNumber));
	ASM_CHECK_TRUE(nSessionsNumber==1U);
	if(nSessionsNumber>0)
	{
		ASM_CHECK_TRUE(phSessions[0]==LiveSession1);
	}

	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessionHandle(RecordSession2, &hSharedSession));
	nSessionsNumber = ASM_MPL_MAX_SHARED_SESSIONS;
	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions, &nSessionsNumber));
	ASM_CHECK_TRUE(nSessionsNumber==1U);
	if(nSessionsNumber>0)
	{
		ASM_CHECK_TRUE(phSessions[0]==RecordSession2);
	}
}

/*===========================================================================*/
static void asmTest2_12(void)
{
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MPL_MAX_SHARED_SESSIONS];
	uint32_t nSessionsNumber = 0U;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;
  
  DIAG_DECLARE_FUNCTION("asmTest2_12");

  ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessionHandle(LiveSession1, &hSharedSession));
	nSessionsNumber = ASM_MPL_MAX_SHARED_SESSIONS;
	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions, &nSessionsNumber));

	/* Temporary removed due to WP409 - playlists are not ready for shared sessions */
	ASM_CHECK_TRUE(nSessionsNumber==2U);
	if(nSessionsNumber>0)
	{
		ASM_CHECK_TRUE((((phSessions[0]==LiveSession1) && (phSessions[1]==RecordSession1)) || ((phSessions[1]==LiveSession1) && (phSessions[0]==RecordSession1))));
	}

	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessionHandle(RecordSession1, &hSharedSession));
	nSessionsNumber = ASM_MPL_MAX_SHARED_SESSIONS;
	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions, &nSessionsNumber));

	/* Temporary removed due to WP409 - playlists are not ready for shared sessions */
	ASM_CHECK_TRUE(nSessionsNumber==2U);
	if(nSessionsNumber>0)
	{
		ASM_CHECK_TRUE((((phSessions[0]==LiveSession1) && (phSessions[1]==RecordSession1)) || ((phSessions[1]==LiveSession1) && (phSessions[0]==RecordSession1))));
	}
	
}

/*===========================================================================*/
static void asmTest2_13(void)
{
	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	SYSTEMLOCATOR_Handle hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;
	uint32_t numOfReports = 0;
    ASM_ATM_STUB_SESSION_REPORT sessionReport;

	DIAG_DECLARE_FUNCTION("asmTest2_13");

	ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_PLAYBACK));

	ASMTestCreateVFileLocator((uint8_t*)AsmTest2_VFilePath1, &hLocator);
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,hLocator));

	ASM_TEST_TRY(ASM_SESSION_PBagSetPCatEntry(hSessionPBag,8U));

	hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASMTestCreateShrecLocator((uint8_t*)AsmTest2_ShrecPath1, &hLocator);
	ASM_TEST_TRY(ASM_SESSION_PBagSetShrec(hSessionPBag,hLocator));

	ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, &hSession));
	ASM_CHECK_TRUE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_CHECK_TRUE((numOfReports + 1) == ASM_ATM_STUB_GetNumOfSessionReports());

	memset(&sessionReport, 0U, sizeof(sessionReport));
	/* POP Report - Pops Oldest which should be StartSession-Live */
	ASM_ATM_STUB_PopNextSessionReport(&sessionReport);
	ASM_CHECK_TRUE(sessionReport.sessionEventType == E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_START);
	ASM_CHECK_TRUE(sessionReport.sessionType == ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	ASM_CHECK_TRUE(sessionReport.sessionHandle == hSession);


	ASM_TEST_TRY(ASM_SESSION_Resume(hSession));

	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));

	PlaybackSession1 = hSession;
}

/*===========================================================================*/
static void asmTest2_14(void)
{
  DIAG_DECLARE_FUNCTION("asmTest2_14");

  ASM_TEST_LOG_FN_ENTRY();

	PlaybackSessionConnection1 = 1U;

	ASM_CHECK_TRUE(PlaybackSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Attach(PlaybackSession1,PlaybackSessionConnection1));
}

/*===========================================================================*/
static void asmTest2_15(void)
{
	DIAG_DECLARE_FUNCTION("asmTest2_15");

	ASM_TEST_LOG_FN_ENTRY();
	ASM_CHECK_TRUE(PlaybackSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(PlaybackSession1, ASM_TEST2_SessionDestroyCallback, NULL));
}

/*===========================================================================*/
static void asmTest2_15_reports(void)
{
	uint32_t numOfReports = 0;
    ASM_ATM_STUB_SESSION_REPORT sessionReport;

	DIAG_DECLARE_FUNCTION("asmTest2_15");

	ASM_TEST_LOG_FN_ENTRY();
	ASM_CHECK_TRUE(PlaybackSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_TRY(ASM_SESSION_Destroy(PlaybackSession1, ASM_TEST2_SessionDestroyCallback, NULL));

	ASM_CHECK_TRUE((numOfReports + 1) == ASM_ATM_STUB_GetNumOfSessionReports());

	memset(&sessionReport, 0U, sizeof(sessionReport));
	/* POP Report - Pops Oldest which should be StartSession-Live */
	ASM_ATM_STUB_PopNextSessionReport(&sessionReport);
	ASM_CHECK_TRUE(sessionReport.sessionEventType == E_ATM_COMMON_REPORT_SESSION_EVENT_TYPE_STOP);
	ASM_CHECK_TRUE(sessionReport.sessionType == ATM_COMMON_REPORT_SESSION_TYPE_PLAYBACK);
	ASM_CHECK_TRUE(sessionReport.sessionHandle == PlaybackSession1);

}

/*===========================================================================*/
static void asmTest2_16(void)
{
	ASM_COMMON_SESSION_HANDLE phSessions[ASM_MPL_MAX_SHARED_SESSIONS];
	uint32_t nSessionsNumber = 0U;
	ASMLIB_SHARED_SESSION_HANDLE hSharedSession = ASMLIB_SHARED_SESSION_HANDLE_INVALID;

  DIAG_DECLARE_FUNCTION("asmTest2_16");

  ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessionHandle(PlaybackSession1, &hSharedSession));
	nSessionsNumber = ASM_MPL_MAX_SHARED_SESSIONS;
	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions, &nSessionsNumber));

	ASM_CHECK_TRUE(nSessionsNumber==1U);
	if(nSessionsNumber>0)
	{
		ASM_CHECK_TRUE(phSessions[0]==PlaybackSession1);
	}

	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessionHandle(RecordSession2, &hSharedSession));
	nSessionsNumber = ASM_MPL_MAX_SHARED_SESSIONS;
	ASM_TEST_TRY(ASMLIB_MPL_API_GetSharedSessions(hSharedSession, phSessions, &nSessionsNumber));

	ASM_CHECK_TRUE(nSessionsNumber==1U);
	if(nSessionsNumber>0)
	{
		ASM_CHECK_TRUE(phSessions[0]==RecordSession2);
	}
}

/*===========================================================================*/
static void asmTest2_17(void)
{

	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	SYSTEMLOCATOR_Handle hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;

  DIAG_DECLARE_FUNCTION("asmTest2_17");

	ASM_TEST_LOG_LOW_REPORT_0("ASM SESSION TESTS WITH ERROR PARAMS START!!!");

	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_FAILURE(ASM_SESSION_PBagSetSessionType(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID,E_ASM_TYPES_SESSION_TYPE_PLAYBACK));
	ASM_TEST_FAILURE(ASM_SESSION_PBagSetSessionType(17886900U,E_ASM_TYPES_SESSION_TYPE_PLAYBACK));
	ASM_TEST_FAILURE(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_UNDEF));
	ASM_TEST_FAILURE(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_LAST));
	ASM_TEST_FAILURE(ASM_SESSION_PBagSetSessionType(hSessionPBag,62728));
	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_PLAYBACK));

	ASMTestCreateVFileLocator((uint8_t*)AsmTest2_VFilePath1, &hLocator);
	ASM_TEST_FAILURE(ASM_SESSION_PBagSetSessionType(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID,hLocator));
	ASM_TEST_FAILURE(ASM_SESSION_PBagSetSessionType(182902U,hLocator));
	ASM_TEST_FAILURE(ASM_SESSION_PBagSetSource(hSessionPBag,0U));
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,hLocator));

	ASM_TEST_FAILURE(ASM_SESSION_PBagSetPCatEntry(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID,8U));
	ASM_TEST_FAILURE(ASM_SESSION_PBagSetPCatEntry(89389349U,8U));
	ASM_TEST_TRY(ASM_SESSION_PBagSetPCatEntry(hSessionPBag,8U));

	hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASMTestCreateShrecLocator((uint8_t*)AsmTest2_ShrecPath1, &hLocator);
	ASM_TEST_FAILURE(ASM_SESSION_PBagSetShrec(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID,hLocator));
	ASM_TEST_FAILURE(ASM_SESSION_PBagSetShrec(92929902U,hLocator));
	ASM_TEST_FAILURE(ASM_SESSION_PBagSetShrec(hSessionPBag,0U));
	ASM_TEST_TRY(ASM_SESSION_PBagSetShrec(hSessionPBag,hLocator));

	ASM_TEST_FAILURE(ASM_SESSION_Create(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, &hSession));
	ASM_TEST_FAILURE(ASM_SESSION_Create(7686897U, &hSession));
	ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, &hSession));
	ASM_CHECK_TRUE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_FAILURE(ASM_SESSION_Resume(ASM_COMMON_SESSION_HANDLE_INVALID));
	ASM_TEST_FAILURE(ASM_SESSION_Resume(91786356U));
	ASM_TEST_TRY(ASM_SESSION_Resume(hSession));
	ASM_TEST_TRY(ASM_SESSION_Resume(hSession));

	ASM_TEST_FAILURE(ASM_SESSION_PBagDestroy(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID));
	ASM_TEST_FAILURE(ASM_SESSION_PBagDestroy(786897686U));
	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));

	PlaybackSession1 = hSession;
}

/*===========================================================================*/
static void asmTest2_18(void)
{
	DIAG_DECLARE_FUNCTION("asmTest2_18");

  ASM_TEST_LOG_FN_ENTRY();

	PlaybackSessionConnection1 = 1U;

	ASM_CHECK_TRUE(PlaybackSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);
	ASM_TEST_FAILURE(ASM_SESSION_Attach(ASM_COMMON_SESSION_HANDLE_INVALID,PlaybackSessionConnection1));
	ASM_TEST_FAILURE(ASM_SESSION_Attach(2929298U,PlaybackSessionConnection1));
	ASM_TEST_TRY(ASM_SESSION_Attach(PlaybackSession1,PlaybackSessionConnection1));
}

/*---------------------------------------------------------------------------*/
void ASM_TEST_SUITE_2_ReceiveMessage (uint32_t event, 
									  const void *payload, 
									  uint32_t payloadsize)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;


	return (status);
}

/*===========================================================================*/
static void asmTest2_19(void)
{
  DIAG_DECLARE_FUNCTION("asmTest2_19");

  ASM_TEST_LOG_FN_ENTRY();

	ASM_CHECK_TRUE(PlaybackSession1 != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_FAILURE(ASM_SESSION_Suspend(ASM_COMMON_SESSION_HANDLE_INVALID, NULL, NULL));
	ASM_TEST_FAILURE(ASM_SESSION_Suspend(8272355U, NULL, NULL));
	ASM_TEST_TRY(ASM_SESSION_Suspend(PlaybackSession1, ASM_TEST_CompletionCallback, NULL));

	ASM_TEST_CheckAsyncSuspend(PlaybackSession1);

	ASM_TEST_TRY(ASM_PLAYLIST_Init());
	ASM_TEST_TRY(ASM_PLAYLIST_Clear(PlaybackSession1));
	ASM_TEST_TRY(ASM_PLAYLIST_Terminate());
	ASM_TEST_TRY(ASM_SESSION_Resume(PlaybackSession1));

	ASM_TEST_FAILURE(ASM_SESSION_Destroy(ASM_COMMON_SESSION_HANDLE_INVALID, ASM_TEST2_SessionDestroyCallback, NULL));
	ASM_TEST_FAILURE(ASM_SESSION_Destroy(37738898U, ASM_TEST2_SessionDestroyCallback, NULL));
	ASM_TEST_TRY(ASM_SESSION_Destroy(PlaybackSession1, ASM_TEST2_SessionDestroyCallback, NULL));
}

/*===========================================================================*/
static void asmTest2_20(void)
{
	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	SYSTEMLOCATOR_Handle hSourceLocator;
	ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;

  DIAG_DECLARE_FUNCTION("asmTest2_20");

  ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_FAILURE(ASM_SESSION_Create(hSessionPBag, &hSession));

	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_LIVE));

	ASM_TEST_FAILURE(ASM_SESSION_Create(hSessionPBag, &hSession));

	ASMTestCreateServiceLocator(1, &hSourceLocator);
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,hSourceLocator));

	ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, &hSession));
	ASM_CHECK_TRUE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID);
	LiveSession1 = hSession;

	ASM_TEST_TRY(ASM_SESSION_Resume(hSession));

	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));
}

/*===========================================================================*/
static void asmTest2_21(void)
{
	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	SYSTEMLOCATOR_Handle hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;

  DIAG_DECLARE_FUNCTION("asmTest2_21");

  ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_FAILURE(ASM_SESSION_Create(hSessionPBag, &hSession));

	ASM_TEST_TRY(ASM_SESSION_PBagSetPCatEntry(hSessionPBag,5U));
	ASM_TEST_FAILURE(ASM_SESSION_Create(hSessionPBag, &hSession));

	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_RECORD));
	ASM_TEST_FAILURE(ASM_SESSION_Create(hSessionPBag, &hSession));

	ASMTestCreateServiceLocator(1, &hLocator);
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,hLocator));

	ASM_TEST_FAILURE(ASM_SESSION_Create(hSessionPBag, &hSession));

	hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASMTestCreateShrecLocator((uint8_t*)AsmTest2_ShrecPath1, &hLocator);
	ASM_TEST_TRY(ASM_SESSION_PBagSetShrec(hSessionPBag,hLocator));

	ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, &hSession));
	ASM_CHECK_TRUE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID);
	RecordSession1 = hSession;

	ASM_TEST_TRY(ASM_SESSION_Resume(hSession));

	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));

}

/*===========================================================================*/
static void asmTest2_22(void)
{
	ASM_TYPES_SESSION_PBAG_HANDLE hSessionPBag = ASM_TYPES_SESSION_PBAG_HANDLE_INVALID;
	SYSTEMLOCATOR_Handle hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASM_COMMON_SESSION_HANDLE hSession = ASM_COMMON_SESSION_HANDLE_INVALID;

  DIAG_DECLARE_FUNCTION("asmTest2_22");

  ASM_TEST_LOG_FN_ENTRY();

	ASM_TEST_TRY(ASM_SESSION_PBagCreate(&hSessionPBag));
	ASM_CHECK_TRUE(hSessionPBag != ASM_TYPES_SESSION_PBAG_HANDLE_INVALID);

	ASM_TEST_FAILURE(ASM_SESSION_Create(hSessionPBag, &hSession));

	ASMTestCreateShrecLocator((uint8_t*)AsmTest2_ShrecPath1, &hLocator);
	ASM_TEST_TRY(ASM_SESSION_PBagSetShrec(hSessionPBag,hLocator));

	ASM_TEST_FAILURE(ASM_SESSION_Create(hSessionPBag, &hSession));

	ASM_TEST_TRY(ASM_SESSION_PBagSetSessionType(hSessionPBag,E_ASM_TYPES_SESSION_TYPE_PLAYBACK));

	ASM_TEST_FAILURE(ASM_SESSION_Create(hSessionPBag, &hSession));

	hLocator = SYSTEMLOCATOR_ILLEGAL_HANDLE;
	ASMTestCreateVFileLocator((uint8_t*)AsmTest2_VFilePath1, &hLocator);
	ASM_TEST_TRY(ASM_SESSION_PBagSetSource(hSessionPBag,hLocator));

	ASM_TEST_TRY(ASM_SESSION_Create(hSessionPBag, &hSession));
	ASM_CHECK_TRUE(hSession != ASM_COMMON_SESSION_HANDLE_INVALID);

	ASM_TEST_TRY(ASM_SESSION_Resume(hSession));

	ASM_TEST_TRY(ASM_SESSION_PBagDestroy(hSessionPBag));

	PlaybackSession1 = hSession;

	ASM_TEST_LOG_LOW_REPORT_0("ASM SESSION TESTS WITH ERROR PARAMS END!!!");

}

/*===========================================================================*/
static void asmTest2_26(void)
{	
#ifdef INCREASE_GCOV
	ASMLIB_SO_PLAYLIST_ENTRY 	*pEntry;
	SD_CONN_SESSION 			connSession;
	bool 						isStateRunning;
	ASMLIB_SD_EVENT 			sdEvent;
	ASMLIB_SD_SPLICE_EVENT		spliceEvent;
	SD_SHARED_SESSION			sharedSession;
	SD_SHARED_SESSION			*pSharedSession;
	FSM 						fsm;
	FSM_DEFINITION				fsmDef;
	char 						str[]="name\0";
	uint16_t					state;
	ASMLIB_SO_PLAYLIST_ENTRY    soEntry;
	xint64_t					offset;
	bool 						boolValue;
	ASMLIB_SO_SPOT_INFO			spotInfo;
	SYSTEMUTIL_CTX_Context 		hContext;
#endif

	DIAG_DECLARE_FUNCTION("asmTest2_26");

	ASM_TEST_LOG_FN_ENTRY();
#ifdef INCREASE_GCOV
	ASM_TEST_FAILURE(ASMLIB_SO_Term());
	ASM_TEST_FAILURE(ASMLIB_SO_CreateSpot(ASM_COMMON_SESSION_HANDLE_INVALID, ASMLIB_METADATA_INDEX_INVALID, NULL, i64zero, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_CreateSpot(1U, ASMLIB_METADATA_INDEX_INVALID, NULL, i64zero, NULL));	
	ASM_TEST_FAILURE(ASMLIB_SO_CreateSpot(1U, 1U, NULL, i64zero, NULL));	
	ASM_TEST_FAILURE(ASMLIB_SO_StoreRules(ASMLIB_SHARED_SESSION_HANDLE_INVALID, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_StoreRules(1U, NULL));	
	ASM_TEST_FAILURE(ASMLIB_SO_StoreSpliceInfo(ASMLIB_SHARED_SESSION_HANDLE_INVALID, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_StoreSpliceInfo(1U, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_StoreIndex(ASMLIB_SHARED_SESSION_HANDLE_INVALID, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_StoreIndex(1U, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_GetEntriesCount(ASMLIB_SHARED_SESSION_HANDLE_INVALID, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_GetEntriesCount(1U, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_CreateEntry(ASMLIB_SHARED_SESSION_HANDLE_INVALID, 0U, 0U, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_InsertEntry(ASMLIB_SHARED_SESSION_HANDLE_INVALID, pEntry, 0U, 0U, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_AttachEntry(NULL, 1U));
	ASM_TEST_FAILURE(ASMLIB_SO_AttachEntry(pEntry, E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_NONE));
	ASM_TEST_FAILURE(ASMLIB_SO_DetachEntry(NULL, 1U));
	ASM_TEST_FAILURE(ASMLIB_SO_DetachEntry(pEntry, E_ASMLIB_SO_PLAYLIST_ENTRY_USE_TYPE_NONE));
	ASM_TEST_FAILURE(ASMLIB_SO_DestroyEntry(ASMLIB_SHARED_SESSION_HANDLE_INVALID, NULL));

	ASM_TEST_FAILURE(ASMLIB_SO_SetLastViewedOffset(ASMLIB_SHARED_SESSION_HANDLE_INVALID, &soEntry, i64zero));
	ASM_TEST_FAILURE(ASMLIB_SO_SetLastViewedOffset(1U, NULL, i64zero));
	ASM_TEST_FAILURE(ASMLIB_SO_SetLastViewedOffset(1U, &soEntry, i64zero));

	ASM_TEST_FAILURE(ASMLIB_SO_GetLastViewedOffset(ASMLIB_SHARED_SESSION_HANDLE_INVALID, &soEntry, &offset, &boolValue));
	ASM_TEST_FAILURE(ASMLIB_SO_GetLastViewedOffset(1U, NULL, &offset, &boolValue));
	ASM_TEST_FAILURE(ASMLIB_SO_GetLastViewedOffset(1U, &soEntry, NULL, &boolValue));
	ASM_TEST_FAILURE(ASMLIB_SO_GetLastViewedOffset(1U, &soEntry, &offset, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_GetLastViewedOffset(1U, &soEntry, &offset, &boolValue));
	
	soEntry.m_eType = E_ASM_COMMON_PLAYLIST_ENTRY_TYPE_MAIN_ASSET;
	ASM_TEST_FAILURE(ASMLIB_SO_StoreCalculatedIndexInExisitngItem(NULL, i64zero));
	ASM_TEST_FAILURE(ASMLIB_SO_StoreCalculatedIndexInExisitngItem(&soEntry, i64zero));
	ASM_TEST_FAILURE(ASMLIB_SO_SetSkipReason(ASMLIB_SHARED_SESSION_HANDLE_INVALID, 0, 0));
	ASM_TEST_FAILURE(ASMLIB_SO_GetPrevEntry(NULL, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_GetLastEntry(NULL, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_MergeEntries(NULL, NULL, NULL, false));
	ASM_TEST_FAILURE(ASMLIB_SO_GetIsRequestDrivenSpot(ASMLIB_SHARED_SESSION_HANDLE_INVALID, 0, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_SetRequestDrivenSpot(ASMLIB_SHARED_SESSION_HANDLE_INVALID, ASMLIB_SO_SPOT_ID_INVALID, 0));
	ASM_TEST_FAILURE(ASMLIB_SO_GetSpotInfo(ASMLIB_SHARED_SESSION_HANDLE_INVALID, 1, &spotInfo));
	ASM_TEST_FAILURE(ASMLIB_SO_GetSpotInfo(1U, 1, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_FindSpotByMetadataID(ASMLIB_SHARED_SESSION_HANDLE_INVALID, 1, &boolValue, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_GetEntriesCount(ASMLIB_SHARED_SESSION_HANDLE_INVALID, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_IsReadyToProcess(ASMLIB_SHARED_SESSION_HANDLE_INVALID, 1, &boolValue));
	ASM_TEST_FAILURE(ASMLIB_SO_IsReadyToProcess(1U, ASMLIB_SO_SPOT_ID_INVALID, &boolValue));
	ASM_TEST_FAILURE(ASMLIB_SO_IsReadyToProcess(1U, 1, NULL));
	ASM_TEST_FAILURE(ASMLIB_SO_GetAdsList(ASMLIB_SHARED_SESSION_HANDLE_INVALID, 1, NULL, NULL));
		
	ASM_TEST_FAILURE(ASM_MPL_Session_PBagCreate(NULL));
	ASM_TEST_FAILURE(ASM_MPL_Session_PBagSetSessionType(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, E_ASM_TYPES_SESSION_TYPE_UNDEF));
	ASM_TEST_FAILURE(ASM_MPL_Session_PBagSetSource(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, SYSTEMLOCATOR_ILLEGAL_HANDLE));
	ASM_TEST_FAILURE(ASM_MPL_Session_PBagSetPCatEntry(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, 0U));
	ASM_TEST_FAILURE(ASM_MPL_Session_PBagSetShrec(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, SYSTEMLOCATOR_ILLEGAL_HANDLE));
	ASM_TEST_FAILURE(ASM_MPL_Session_PBagSetRbSource(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, ASM_COMMON_SESSION_HANDLE_INVALID));
	ASM_TEST_FAILURE(ASM_MPL_Session_PBagDestroy(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID));
	ASM_TEST_FAILURE(ASM_MPL_Session_Store(ASM_COMMON_SESSION_HANDLE_INVALID, ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, NULL, NULL, NULL));
	ASM_TEST_FAILURE(ASM_MPL_Session_Attach(ASM_COMMON_SESSION_HANDLE_INVALID, 0));
	ASM_TEST_FAILURE(ASM_MPL_Session_Destroy(ASM_COMMON_SESSION_HANDLE_INVALID, NULL, NULL));
	
/*	ASM_TEST_TRY(ASM_MPL_Session_Init(&hContext));
	ASM_TEST_TRY(ASM_MPL_Session_Term());
	ASM_TEST_FAILURE(ASM_MPL_Session_PBagCreate(NULL));
	ASM_TEST_FAILURE(ASM_MPL_Session_PBagSetRbSource(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, ASM_COMMON_SESSION_HANDLE_INVALID));
	ASM_TEST_FAILURE(ASM_MPL_Session_PBagSetRbSource(1U, ASM_COMMON_SESSION_HANDLE_INVALID));
	ASM_TEST_FAILURE(ASM_MPL_Session_PBagGetSessionType(1U, NULL));
	ASM_TEST_FAILURE(ASM_MPL_Session_PBagGetPCatEntry(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, NULL));
	ASM_TEST_FAILURE(ASM_MPL_Session_PBagGetShrec(ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, NULL));
	ASM_TEST_FAILURE(ASM_MPL_Session_Store(ASM_COMMON_SESSION_HANDLE_INVALID, ASM_TYPES_SESSION_PBAG_HANDLE_INVALID, NULL, NULL, NULL));
	ASM_TEST_FAILURE(ASM_MPL_Session_Destroy(ASM_COMMON_SESSION_HANDLE_INVALID, NULL, NULL));*/

	ASM_TEST_FAILURE(SD_EVENT_Term());
	
	connSession.asm_session_handle = ASM_COMMON_SESSION_HANDLE_INVALID;
	ASM_TEST_FAILURE(SD_CONN_SESSION_Close(&connSession));
	ASM_TEST_FAILURE(SD_CONN_SESSION_Activate(&connSession));
	ASM_TEST_FAILURE(SD_CONN_SESSION_DeActivate(&connSession));
	ASM_TEST_FAILURE(SD_CONN_SESSION_SetState(&connSession, 1U));
	ASM_TEST_FAILURE(SD_CONN_SESSION_IsStateRunning(&connSession, &isStateRunning));
	
	connSession.asm_session_handle = 1U;
	connSession.is_active = true;
	ASM_TEST_TRY(SD_CONN_SESSION_Close(&connSession));
	connSession.is_active = false;
	ASM_TEST_TRY(SD_CONN_SESSION_DeActivate(&connSession));

	sdEvent.signaling_data.type_flags = ASM_SESSION_EVENT_TYPE_SPLICE_EVENT;
	sdEvent.signaling_data.p_splice_event = &spliceEvent;
	sdEvent.signaling_data.p_splice_event->num_specific_ids = 0U;
	ASM_TEST_FAILURE(SD_MATCHER_SetMatch(&sdEvent));
	sdEvent.signaling_data.type_flags = ASM_SESSION_EVENT_TYPE_LAST;
	ASM_TEST_FAILURE(SD_MATCHER_SetMatch(&sdEvent));
	ASM_TEST_FAILURE(SD_OS_PORT_CreateThread(NULL, NULL, 0, 0, NULL, NULL, NULL));
	sharedSession.num_valid_sessions = 100U;
	ASM_TEST_FAILURE(SD_SHARED_SESSION_AddSession(&sharedSession, 1U, 1U, NULL));
	ASM_TEST_FAILURE(SD_SHARED_SESSION_AddSession(&sharedSession, 1U, 1U, NULL));
	ASM_TEST_FAILURE(SD_SHARED_SESSION_LIST_NewSession(&pSharedSession, ASMLIB_SHARED_SESSION_HANDLE_INVALID));

	ASM_TEST_FAILURE(ASM_DEVICEMAN_EVENT_Term());
	ASM_TEST_FAILURE(ASM_DEVICEMAN_EVENT_Init());

	ASM_TEST_FAILURE(ASM_FSM_SetName(NULL, NULL));
	ASM_TEST_TRY(ASM_FSM_SetName((ASM_FSM_INSTANCE_HANDLE)&fsm, (int8_t*)str));	
	//ASM_TEST_FAILURE(ASM_FSM_GetState(NULL, NULL));
	fsmDef.min_state = 0U;
	fsmDef.min_input = 1U;
	fsmDef.max_input = 2U;
	fsm.init.fsm_definition_handle = &fsmDef;
	fsm.state_offset = 0U;
	//ASM_TEST_TRY(ASM_FSM_GetState((ASM_FSM_INSTANCE_HANDLE)&fsm, &state));
	ASM_TEST_FAILURE(ASM_FSM_Input(NULL, 0U));
	fsm.in_action = true;
//	ASM_TEST_FAILURE(ASM_FSM_Input((ASM_FSM_INSTANCE_HANDLE)&fsm, 1U));
	fsm.in_action = false;
	ASM_TEST_FAILURE(ASM_FSM_Input((ASM_FSM_INSTANCE_HANDLE)&fsm, 3U));
	fsm.input_available = true;
	ASM_TEST_FAILURE(ASM_FSM_Input((ASM_FSM_INSTANCE_HANDLE)&fsm, 1U));
	ASM_TEST_FAILURE(ASM_FSM_SetNextInput(NULL, 1U));
	ASM_TEST_FAILURE(ASM_FSM_SetNextInput((ASM_FSM_INSTANCE_HANDLE)&fsm, 3U));
	ASM_TEST_FAILURE(ASM_FSM_SetNextInput((ASM_FSM_INSTANCE_HANDLE)&fsm, 1U));
	fsm.in_action = true;
	ASM_TEST_TRY(ASM_FSM_SetNextInput((ASM_FSM_INSTANCE_HANDLE)&fsm, 1U));
#endif		
	ASM_TEST_LOG_FN_EXIT("end");
}


/*===========================================================================*/
void ASM_TEST_addSuite_2(const char *suiteName, int numOfTests, ...){
	int testNumber = 0;
	int i = 0;
	CU_pSuite pSuite = NULL;
	va_list argumentPointer;

	pSuite = CU_add_suite(suiteName, asmTestSuiteInit_2, asmTestSuiteCleanup_2); //== null
    
	if (numOfTests == ALL_SUITE_TESTS)
	{
		/* this suite requires specific order to call tests */
		return;
	}
	else{
		va_start(argumentPointer, numOfTests);
		for (i=1; i<=numOfTests; i++){
			testNumber = va_arg(argumentPointer, int);
			CU_add_test(pSuite, asmTestSuiteTestsArray_2[testNumber].pName, asmTestSuiteTestsArray_2[testNumber].pTestFunc);
		}
		va_end(argumentPointer);
	}
}

/*===========================================================================*/
static int asmTestSuiteInit_2(void)
{
	LiveSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
	LiveSessionConnection1 = 0U;
	RecordSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
	RecordSessionConnection1 = 0U;
	RecordSession2 = ASM_COMMON_SESSION_HANDLE_INVALID;
	RecordSessionConnection2 = 0U;
	PlaybackSession1 = ASM_COMMON_SESSION_HANDLE_INVALID;
	PlaybackSessionConnection1 = 0U;

	return 0; /* SUCCESS */
}
/*===========================================================================*/
static int asmTestSuiteCleanup_2(void)
{
	return 0; /* SUCCESS */
}

static void ASM_TEST2_SessionDestroyCallback (ASM_COMMON_SESSION_HANDLE hSession, 
									   SYSTEM_STATUS nStatus, 
									   void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	ASM_TEST_SESSION_DESTROY_NOTIFICATION notification;

	notification.m_hSession = hSession;
	notification.m_nStatus = nStatus;
	notification.m_pUserData = pUserData;

	printf("session destroy callback called \n");
	status = ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SESSION_DESTROYED,(void*)&notification, sizeof(notification));
}

static void ASM_TEST_CompletionCallback (ASM_COMMON_SESSION_HANDLE hSession, 
										 SYSTEM_STATUS nStatus, 
										 void* pUserData)
{
	SYSTEM_STATUS status = ASM_COMMON_STATUS_OK;
	ASM_TEST_SESSION_DESTROY_NOTIFICATION notification;

	notification.m_hSession = hSession;
	notification.m_nStatus = nStatus;
	notification.m_pUserData = pUserData;

	status = ASM_TEST_SYSTEMITC_API_PostEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SESSION_SUSPENDED,(void*)&notification, sizeof(notification));
}

static void ASM_TEST_CheckAsyncSuspend(ASM_COMMON_SESSION_HANDLE hSession)
{
	ASM_TEST_SESSION_DESTROY_NOTIFICATION notification;

	DIAG_DECLARE_FUNCTION("ASM_TEST_CheckAsyncSuspend");

	notification.m_nStatus = ASM_COMMON_STATUS_FAILURE;

	ASM_TEST_asyncEventQueue_readEvent(ASM_TEST_asyncEventQueue_getQueue(),
		ASM_TEST_ASYNC_EVENT_TYPE_SESSION_SUSPENDED,
		sizeof(notification), &notification);	

	ASM_CHECK_TRUE(SYSTEM_STATUS_IS_OK(notification.m_nStatus));
	ASM_CHECK_TRUE(notification.m_hSession==hSession);
}
