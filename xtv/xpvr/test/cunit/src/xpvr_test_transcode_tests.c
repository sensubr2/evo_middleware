/*****************************************************************************\
  Copyright (C) 2007  : NDS Ltd.
  
  P R O P R I E T A R Y        C O N F I D E N T I A L
  
  The copyright of this document is vested in NDS Ltd. without whose prior
  written permission its contents must not be published,adapted
  or reproduced in any form or disclosed or issued to any third party.
  
  ===========================================================================
  \Implementation details: 

  ===========================================================================
  VSS file:    $Workfile: $    $Revision: $
  VSS last change:    $Author: $    $Date: $    $Modtime: $
  
\*****************************************************************************/

/*****************************************************************************\
  \Include files
\*****************************************************************************/
/* system include files */
#include <stdio.h>
#include <string.h>

/* project include files */
#include "xdebug_ng.h"

/* xpvr include files */
#include "pvr.h"
#include "transcode.h"
#include "pvp_transcode.h"
#include "pvp_common.h"
#include "pvp_gen.h"
/* xutils include files */
//#include "alarm.h"
/* test utilities include files */
#include "CUnit.h"
#include "xpvr_test_transcode_tests.h"
#include "xpvr_test_common.h"
#include "sqlite_xcatalog_sim_test_support.h"
#include "xpvr_test_mw_simulation.h"
#include "xpvr_test_description.h"
#include "testDB.h"
#include "uplayer.h"
#include "uplugin.h"
#include "type.h"


extern PLAYER_PLUGIN_PARAMS pluginparam[PLAYER_SESSION_TYPE_MAXIMUM];



/*****************************************************************************\
  \Variables
\*****************************************************************************/

XBOOL bIsTranscodeStartedReceived = XFALSE;
XBOOL bIsTranscodeStoppedReceived = XFALSE;
XBOOL bIsTranscodeEndOfFileReceived = XFALSE;
XBOOL bIsTranscodeSuspendedReceived = XFALSE;

XBOOL isTranscodeTest = XFALSE;
XBOOL isDiskModeWarn  = XFALSE;

static unsigned int TranscodeTestCaseIndex = 0;
static PLAYER_SESSION_HANDLE handle;

#define NORMAL_START 1
#define TRANSCODE_DISABLED 2
#define ALRDY_COMP 3
#define TRANSCODE_AGAIN 4
#define TRANSCODE_EOF 5
#define NO_DECODER_STRAT 6
#define NO_DISK_STRAT 7
#define NO_DECODER_RUN 8
#define NO_DECODER_START_STOP 9 /*Dummy - NO_DECODER_STRAT used in this case too.*/
#define TRANSCODE_ERROR 10 
#define DISK_MODE_WARN 11 
#define TRANSCODE_RECOVERY 12 
#define NO_DECODER_RUN_STOP 13 /*Dummy - NO_DECODER_RUN used in this case too.*/
#define TRANSCODE_RECOVERY_SUSPEND 14 

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC void XInitEnterModeCallback	(_in_	XSYSTEM_MODE_BITMASK 	required_mode,
					 _in_	XSTATUS			mode_status,
					 _in_	XULONG 			compTag);

PRVFUNC void PVR_TESTS_TRANSCODE_InitDependentModules(void);

PRVFUNC void PVR_TESTS_TRANSCODE_InitPvr(void);

PRVFUNC void PVR_TESTS_TRANSCODE_StartTranscode(void);

PRVFUNC void PVR_TESTS_TRANSCODE_EnsureTranscodeStarted(void);

PRVFUNC void PVR_TESTS_TRANSCODE_StopTranscode(void);

PRVFUNC void PVR_TESTS_TRANSCODE_EnsureTranscodeStopped(void);

PRVFUNC void PVR_TESTS_TRANSCODE_TerminatePVR(void);

PRVFUNC void PVR_TESTS_TRANSCODE_TerminateDependentModules(void);

PRVFUNC void PVR_TESTS_TRANSCODE_DisableTranscode(void);

PRVFUNC void PVR_TESTS_TRANSCODE_AlrdyComp (void);

PRVFUNC void PVR_TESTS_TRANSCODE_TranscodeAgain(void);

PRVFUNC void PVR_TESTS_TranscodeSendEOF(void);

PRVFUNC void PVR_TESTS_TRANSCODE_EnsureTranscodeReachedEOF(void);

PRVFUNC void PVR_TESTS_TRANSCODE_EnsureTranscodeSuspended(void);

PRVFUNC void PVR_TESTS_TRANSCODE_SendRetry(void);

PRVFUNC void PVR_TESTS_TRANSCODE_SendResourceStop(void);

PRVFUNC void PVR_TESTS_TRANSCODE_SendError(void);

PRVFUNC int PreTranscodeStartTest ( void );
PRVFUNC int PreTranscodeDisableStartTest ( void );
PRVFUNC int PreTranscodeAlrdyCompTest ( void );
PRVFUNC int PreTranscodeAgainStartTest ( void );
PRVFUNC int PreTranscodeEOFTest ( void );
PRVFUNC int PreTranscodeDecoderUnavailibleStartTest ( void );
PRVFUNC int PreTranscodeDiskUnavailibleStartTest ( void );
PRVFUNC int PreTranscodeDecoderUnavailibleRunTest ( void );
PRVFUNC int PreTranscodeErrorTest ( void );
PRVFUNC int PreTranscodeDiskWarnTest ( void );
PRVFUNC int PreTranscodeRecoveryTest ( void );
PRVFUNC int PreTranscodeRecoverySuspendTest ( void );
PRVFUNC int PostTranscodeTest ( void );





/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo TestArray_TranscodeStart [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode },
		{ "[4] transcodetests -- Ensure transcode started", PVR_TESTS_TRANSCODE_EnsureTranscodeStarted},
		{ "[5] transcodetests -- Stop transcode", PVR_TESTS_TRANSCODE_StopTranscode },
		{ "[6] transcodetests -- Ensure transcode stopped", PVR_TESTS_TRANSCODE_EnsureTranscodeStopped},
		{ "[7] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[8] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_TranscodeStart_TranscodebackDisabled [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Disable Transcodeback" , PVR_TESTS_TRANSCODE_DisableTranscode },
		{ "[4] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode},
		{ "[5] transcodetests -- Stop transcode", PVR_TESTS_TRANSCODE_StopTranscode },
		{ "[6] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[7] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_TranscodeStart_AlrdyComp [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Disable Pvr" , PVR_TESTS_TRANSCODE_AlrdyComp },
		{ "[4] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode},
		{ "[5] transcodetests -- Stop transcode", PVR_TESTS_TRANSCODE_StopTranscode },
		{ "[6] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[7] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_TranscodeStart_TranscodeSame [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode},
		{ "[4] transcodetests -- Ensure transcode started", PVR_TESTS_TRANSCODE_EnsureTranscodeStarted},
		{ "[5] transcodetests -- Transcode it again" , PVR_TESTS_TRANSCODE_TranscodeAgain },
		{ "[6] transcodetests -- Stop transcode", PVR_TESTS_TRANSCODE_StopTranscode },
		{ "[7] transcodetests -- Ensure transcode stopped", PVR_TESTS_TRANSCODE_EnsureTranscodeStopped},
		{ "[8] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[9] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};


static CU_TestInfo TestArray_TranscodeStart_EndOfFile [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode },
		{ "[4] transcodetests -- Ensure transcode started", PVR_TESTS_TRANSCODE_EnsureTranscodeStarted},
		{ "[5] transcodetests -- Send end of file reached", PVR_TESTS_TranscodeSendEOF},
		{ "[6] transcodetests -- Ensure transcode reached end of file", PVR_TESTS_TRANSCODE_EnsureTranscodeReachedEOF},
		{ "[7] transcodetests -- Stop transcode", PVR_TESTS_TRANSCODE_StopTranscode },
		{ "[8] transcodetests -- Ensure transcode stopped", PVR_TESTS_TRANSCODE_EnsureTranscodeStopped},
		{ "[9] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[10] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
	};

static CU_TestInfo TestArray_TranscodeDecoderUnavailableStart [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode },
		{ "[4] transcodetests -- Ensure transcode suspended", PVR_TESTS_TRANSCODE_EnsureTranscodeSuspended},
		{ "[5] transcodetests -- Send retry", PVR_TESTS_TRANSCODE_SendRetry},
		{ "[6] transcodetests -- Ensure transcode started", PVR_TESTS_TRANSCODE_EnsureTranscodeStarted},
		{ "[7] transcodetests -- Stop transcode", PVR_TESTS_TRANSCODE_StopTranscode },
		{ "[8] transcodetests -- Ensure transcode stopped", PVR_TESTS_TRANSCODE_EnsureTranscodeStopped},
		{ "[9] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[10] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};


static CU_TestInfo TestArray_TranscodeDiskUnavailableStart [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode },
		{ "[4] transcodetests -- Ensure transcode suspended", PVR_TESTS_TRANSCODE_EnsureTranscodeSuspended},
		{ "[5] transcodetests -- Send retry", PVR_TESTS_TRANSCODE_SendRetry},
		{ "[6] transcodetests -- Ensure transcode started", PVR_TESTS_TRANSCODE_EnsureTranscodeStarted},
		{ "[7] transcodetests -- Stop transcode", PVR_TESTS_TRANSCODE_StopTranscode },
		{ "[8] transcodetests -- Ensure transcode stopped", PVR_TESTS_TRANSCODE_EnsureTranscodeStopped},
		{ "[9] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[10] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_TranscodeDecoderUnavailableRun [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode },
		{ "[4] transcodetests -- Ensure transcode started", PVR_TESTS_TRANSCODE_EnsureTranscodeStarted},
		{ "[5] transcodetests -- Send resource stop", PVR_TESTS_TRANSCODE_SendResourceStop },
		{ "[6] transcodetests -- Ensure transcode suspended", PVR_TESTS_TRANSCODE_EnsureTranscodeSuspended},
		{ "[7] transcodetests -- Send retry", PVR_TESTS_TRANSCODE_SendRetry},
		{ "[8] transcodetests -- Ensure transcode started", PVR_TESTS_TRANSCODE_EnsureTranscodeStarted},
		{ "[9] transcodetests -- Stop transcode", PVR_TESTS_TRANSCODE_StopTranscode },
		{ "[10] transcodetests -- Ensure transcode stopped", PVR_TESTS_TRANSCODE_EnsureTranscodeStopped},
		{ "[11] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[12] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_TranscodeDecoderUnavailableStartStop [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode },
		{ "[4] transcodetests -- Ensure transcode suspended", PVR_TESTS_TRANSCODE_EnsureTranscodeSuspended},
		{ "[5] transcodetests -- Stop transcode", PVR_TESTS_TRANSCODE_StopTranscode },
		{ "[6] transcodetests -- Ensure transcode stopped", PVR_TESTS_TRANSCODE_EnsureTranscodeStopped},
		{ "[7] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[8] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_TranscodeError [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode },
		{ "[4] transcodetests -- Ensure transcode started", PVR_TESTS_TRANSCODE_EnsureTranscodeStarted},
		{ "[5] transcodetests -- Send Error", PVR_TESTS_TRANSCODE_SendError },
		{ "[6] transcodetests -- Stop transcode", PVR_TESTS_TRANSCODE_StopTranscode },
		{ "[7] transcodetests -- Ensure transcode stopped", PVR_TESTS_TRANSCODE_EnsureTranscodeStopped},
		{ "[8] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[9] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_TranscodeDiskWarnTest [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode},
		{ "[4] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[5] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_TranscodeRecoveryTest [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode },
		{ "[4] transcodetests -- Ensure transcode started", PVR_TESTS_TRANSCODE_EnsureTranscodeStarted},
		{ "[5] transcodetests -- Start recovery", PVR_TESTS_TRANSCODE_SendError },		
		{ "[6] transcodetests -- Ensure transcode reached end of file", PVR_TESTS_TRANSCODE_EnsureTranscodeReachedEOF},
		{ "[7] transcodetests -- Stop transcode", PVR_TESTS_TRANSCODE_StopTranscode },
		{ "[8] transcodetests -- Ensure transcode stopped", PVR_TESTS_TRANSCODE_EnsureTranscodeStopped},
		{ "[9] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[10] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_TranscodeDecoderUnavailableRunStop [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode },
		{ "[4] transcodetests -- Ensure transcode started", PVR_TESTS_TRANSCODE_EnsureTranscodeStarted},
		{ "[5] transcodetests -- Send resource stop", PVR_TESTS_TRANSCODE_SendResourceStop },
		{ "[6] transcodetests -- Ensure transcode suspended", PVR_TESTS_TRANSCODE_EnsureTranscodeSuspended},
		{ "[7] transcodetests -- Stop transcode", PVR_TESTS_TRANSCODE_StopTranscode },
		{ "[8] transcodetests -- Ensure transcode stopped", PVR_TESTS_TRANSCODE_EnsureTranscodeStopped},
		{ "[9] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[10] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_TranscodeRecoverySuspendTest [] = {
		{ "[1] transcodetests -- Initialize dependent modules", PVR_TESTS_TRANSCODE_InitDependentModules },
		{ "[2] transcodetests -- Initialize PVR", PVR_TESTS_TRANSCODE_InitPvr },
		{ "[3] transcodetests -- Start transcode", PVR_TESTS_TRANSCODE_StartTranscode },
		{ "[4] transcodetests -- Ensure transcode started", PVR_TESTS_TRANSCODE_EnsureTranscodeStarted},
		{ "[5] transcodetests -- Start recovery", PVR_TESTS_TRANSCODE_SendError },
		{ "[6] transcodetests -- Send resource stop", PVR_TESTS_TRANSCODE_SendResourceStop },
		{ "[7] transcodetests -- Ensure transcode suspended", PVR_TESTS_TRANSCODE_EnsureTranscodeSuspended},
		{ "[8] transcodetests -- Send retry", PVR_TESTS_TRANSCODE_SendRetry},
		{ "[9] transcodetests -- Ensure transcode started", PVR_TESTS_TRANSCODE_EnsureTranscodeStarted},
		{ "[10] transcodetests -- Start recovery", PVR_TESTS_TRANSCODE_SendError },
		{ "[11] transcodetests -- Stop transcode", PVR_TESTS_TRANSCODE_StopTranscode },
		{ "[12] transcodetests -- Ensure transcode stopped", PVR_TESTS_TRANSCODE_EnsureTranscodeStopped},
		{ "[13] transcodetests -- Terminate PVR", PVR_TESTS_TRANSCODE_TerminatePVR },
		{ "[14] transcodetests -- Terminate dependent modules", PVR_TESTS_TRANSCODE_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_SuiteInfo SuitesArray[] = { 
	{TranscodeStart_Test_case_1,PreTranscodeStartTest, PostTranscodeTest, TestArray_TranscodeStart},
	{TranscodeStart_Test_case_2,PreTranscodeDisableStartTest, PostTranscodeTest, TestArray_TranscodeStart_TranscodebackDisabled},
	{TranscodeStart_Test_case_3,PreTranscodeAlrdyCompTest, PostTranscodeTest, TestArray_TranscodeStart_AlrdyComp},
	{TranscodeStart_Test_case_4,PreTranscodeAgainStartTest, PostTranscodeTest, TestArray_TranscodeStart_TranscodeSame},
	{TranscodeStart_Test_case_5,PreTranscodeEOFTest, PostTranscodeTest, TestArray_TranscodeStart_EndOfFile},
	{TranscodeStart_Test_case_6,PreTranscodeDecoderUnavailibleStartTest, PostTranscodeTest, TestArray_TranscodeDecoderUnavailableStart},
	{TranscodeStart_Test_case_7,PreTranscodeDiskUnavailibleStartTest, PostTranscodeTest, TestArray_TranscodeDiskUnavailableStart},
	{TranscodeStart_Test_case_8,PreTranscodeDecoderUnavailibleRunTest, PostTranscodeTest, TestArray_TranscodeDecoderUnavailableRun},
	{TranscodeStart_Test_case_9,PreTranscodeDecoderUnavailibleStartTest, PostTranscodeTest, TestArray_TranscodeDecoderUnavailableStartStop},
	{TranscodeStart_Test_case_10,PreTranscodeErrorTest, PostTranscodeTest, TestArray_TranscodeError},
	{TranscodeStart_Test_case_11,PreTranscodeDiskWarnTest, PostTranscodeTest, TestArray_TranscodeDiskWarnTest},
	{TranscodeStart_Test_case_12,PreTranscodeRecoveryTest, PostTranscodeTest, TestArray_TranscodeRecoveryTest},
	{TranscodeStart_Test_case_13,PreTranscodeDecoderUnavailibleRunTest, PostTranscodeTest, TestArray_TranscodeDecoderUnavailableRunStop},
	{TranscodeStart_Test_case_14,PreTranscodeRecoverySuspendTest, PostTranscodeTest, TestArray_TranscodeRecoverySuspendTest},
	CU_SUITE_INFO_NULL
};



/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC void XPVR_TEST_AddSuite_Transcode(void)
{
	CU_register_suites(SuitesArray); 
} 

PRVFUNC void PVR_TESTS_TRANSCODE_InitDependentModules(void)
{
	
	CTLG_PARTIAL_ENTRY	ctlg_entry;
	XSTATUS				stat;
	XCATHANDLE 			cat_handle;
	XTIME 			current_time; 


	/* 1 Init and start debug */
	XDEBUG_Init();
	XDEBUG_Start();


	/* 2 Init MW*/
	
	PVR_TESTS_MW_init();

	/* 3 Init RCM */
	PVR_TESTS_RCM_init();

	/* 4 Init ALARM */
	ALARM_Init();

	/* 5 Init catalog similator */
	SQLITE_XCATALOG_SIM_Init();


	/* 6 Open catalog */
	XCATALOG_Open(&cat_handle, "XPVR_CAT_HANDLE");

	PVR_TESTS_CAT_SetHandle(cat_handle);	

	/* 7 Init connection DB*/
	//PVR_TESTS_InitXconnDb();

	

	/* Prepare for transcode tests */
	/* 1 Insert the program for transcodeback */	
	ctlg_entry.prog_id	= 1;
	ctlg_entry.prog_handle	= 1;
	
	
	stat = SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(&ctlg_entry);

	
	ctlg_entry.prog_id	= 2;
	ctlg_entry.prog_handle	= 2;
	
	stat = SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(&ctlg_entry);

	XCATALOG_SetPropNumber(cat_handle,2,E_XCATALOG_PROP_DURATION_REAL,1296000000 * 2);

	XCATALOG_SetPropNumber(cat_handle,1,E_XCATALOG_PROP_LAST_POSITION,0);
	

	XCATALOG_SetPropNumber(cat_handle,1,E_XCATALOG_PROP_DURATION_REAL,0);


	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*0.5);

	isTranscodeTest = XTRUE;

}

PRVFUNC void PVR_TESTS_TRANSCODE_InitPvr(void)
{
	XSTATUS stat;

	stat = PVR_Init();
	CU_ASSERT(stat == XSTATUS_OK);
	stat = PVR_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 2);
	CU_ASSERT(stat == XSTATUS_OK);
	stat = PVR_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 2);
	CU_ASSERT(stat == XSTATUS_OK);
    	stat = PVR_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 2);
	CU_ASSERT(stat == XSTATUS_OK);
    	stat = PVR_EnterMode (SYSTEM_MODE_FULL_PVR, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 2);
	CU_ASSERT(stat == XSTATUS_OK);
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
	
	

}


PRVFUNC void PVR_TESTS_TRANSCODE_StartTranscode(void)
{
	STATUS		stat;
	PLUGIN_SESSION_START_PARAM param;

	strncpy(param.content_id,"SRC",4);
	param.unique_id = 1;
	param.context_id = 1;
	strncpy(param.start_param.transcode.dest_content_id,"DEST",5);

	stat = pluginparam[PLAYER_SESSION_TYPE_SIDELOAD].fp_player_start(&param,&handle);
		
	switch(TranscodeTestCaseIndex)
	{
		case ALRDY_COMP:
			CU_ASSERT (stat == PLUGIN_TRANSCD_ERROR_ALREADY_CMPLTD );
			break;
		case TRANSCODE_DISABLED:
			
			CU_ASSERT (stat == PLAYER_ERROR_NOT_INITIALIZED );
			break;

		case DISK_MODE_WARN:
			
			CU_ASSERT (stat == PLUGIN_TRANSCD_ERROR_DISK_UNAVAILABLE );
			break;

		default:	

			CU_ASSERT (stat == PLAYER_STATUS_OK);
			break;
	}

	
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);

}

PRVFUNC void PVR_TESTS_TRANSCODE_TranscodeAgain(void)
{
	STATUS		stat = 0;
	PLUGIN_SESSION_START_PARAM param = {0};
	TRANSCODE_HANDLE   arr[TRANSCODE_MAX_HANDLES_NUM] = {0};
	TRANSCODE_HANDLE   temp = TRANSCODE_HANDLE_ILLEGAL;
	XULONG num = 0,i = 0;
	XPROGRAM_ID progid = 0;
	XCONNECTION xconn = 0;
	XMSG		msg = {0};
	XCONN_EXT_INFO ext_info = {0};
	XTVSTREAM_INFO str_info = {0};
	XUCHAR		license[MAX_DRM_LICENSE_LEN];
	XUCHAR		sub_license[MAX_DRM_SUB_LICENSE_LEN];

	/*Public calls test*/
	stat = Transcode_GetHandles(TRANSCODE_MAX_HANDLES_NUM,arr,&num);
	
	CU_ASSERT(stat == XSTATUS_OK);

	for(i=0;i<num;i++)
	{
		stat = Transcode_GetProgram(arr[i],&progid);
		
		CU_ASSERT(stat == XSTATUS_OK);

		stat = Transcode_GetXcon(arr[i],&xconn);
		
		CU_ASSERT(stat == XSTATUS_OK);

		stat = Transcode_FindByProgram(progid,&temp);
		
		CU_ASSERT(stat == XSTATUS_OK);

		
		CU_ASSERT(temp == arr[i]);
	}

	stat = Transcode_HandleRcmFailReason(handle,E_XREC_ERR_REASON_NO_DISK);

	CU_ASSERT ( stat == XSTATUS_OK );

	stat = Transcode_HandleRcmFailReason(TRANSCODE_HANDLE_ILLEGAL,E_XREC_ERR_REASON_NO_DISK);

	CU_ASSERT ( stat == TRANSCODE_ERR_NOT_FOUND );

	stat = Transcode_HandleRcmFailReason(100,E_XREC_ERR_REASON_NO_DISK);

	CU_ASSERT ( stat == TRANSCODE_ERR_NOT_FOUND );

	stat = Transcode_ResourceRetry(XPROGRAM_ID_ILLEGAL);

	CU_ASSERT ( stat == TRANSCODE_ERR_NOT_FOUND );

	stat = Transcode_ResourceRetry(65354);

	CU_ASSERT ( stat == TRANSCODE_ERR_NOT_FOUND );

	stat = PANEL_TranscodeGetOffset(xconn,&i);

	PANEL_HandleInternalTranscodeAlarm(XNULL);

	stat = PANEL_TranscodeStop(XCONNECTION_INVALID,0);

	CU_ASSERT ( stat == X_ERROR );

	PANEL_HandleInternalTranscodePositionMsg(&msg,0);

	ext_info.INFO.transcode.trans_info_mask = 0x3F;
	ext_info.INFO.transcode.cur_stream_info.stream_info_array = &str_info;
	ext_info.INFO.transcode.license_info.drm_license_blob = license;
	ext_info.INFO.transcode.license_info.drm_sublicense_index = sub_license;
	stat = TRANSCODE_GetInfo(xconn,TRANSCODE_EXT_INFO,&ext_info);

	ext_info.INFO.transcode.trans_info_mask = 0x30;
	ext_info.INFO.transcode.cur_stream_info.num_of_stream_info = 1;
	ext_info.INFO.transcode.license_info.drm_license_blob_length = 2;
	ext_info.INFO.transcode.license_info.drm_sublicense_index_length = 2;
	stat = TRANSCODE_SetInfo(xconn,TRANSCODE_EXT_INFO,&ext_info);

	CU_ASSERT(stat == XSTATUS_OK);

	/*Public calls test*/


	strncpy(param.content_id,"SRC",4);
	param.unique_id = 1;
	param.context_id = 1;
	strncpy(param.start_param.transcode.dest_content_id,"DEST",5);

	stat = pluginparam[PLAYER_SESSION_TYPE_SIDELOAD].fp_player_start(&param,&handle);

	CU_ASSERT (stat == PLAYER_ERROR_ENTRY_EXISTS_ALREADY );
	
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);

}

PRVFUNC void PVR_TESTS_TRANSCODE_EnsureTranscodeStarted(void)
{
	int counter = 5;
	
	
	XSTATUS status = XSTATUS_OK;

	printf(" PVR_TESTS_TRANSCODE_EnsureTranscodeStarted  bIsTranscodeStartedReceived %d  \n",bIsTranscodeStartedReceived);

	while ( --counter )
	{
		if ( bIsTranscodeStartedReceived )
				break;
		printf("bIsTranscodeStartedReceived recvd %d  \n ",bIsTranscodeStartedReceived);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);
	}
	
	CU_ASSERT (bIsTranscodeStartedReceived==XTRUE);

	status = Transcode_DebugDisplay();
	
	CU_ASSERT(status == XSTATUS_OK);

}



PRVFUNC void PVR_TESTS_TRANSCODE_EnsureTranscodeReachedEOF(void)
{
	int counter = 5;
	
	

	printf(" PVR_TESTS_TRANSCODE_EnsureTranscodeReachedEOF  bIsTranscodeEndOfFileReceived %d  \n",bIsTranscodeEndOfFileReceived);

	while ( --counter )
	{
		if ( bIsTranscodeEndOfFileReceived)
				break;
		printf("bIsTranscodeEndOfFileReceived recvd %d  \n ",bIsTranscodeEndOfFileReceived);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);
	}
	CU_ASSERT (bIsTranscodeEndOfFileReceived==XTRUE);
}

PRVFUNC void PVR_TESTS_TRANSCODE_EnsureTranscodeSuspended(void)
{
	int counter = 5;
	
	

	printf(" PVR_TESTS_TRANSCODE_EnsureTranscodeSuspended  bIsTranscodeSuspendedReceived %d  \n",bIsTranscodeSuspendedReceived);

	while ( --counter )
	{
		if ( bIsTranscodeSuspendedReceived)
				break;
		printf("bIsTranscodeSuspendedReceived recvd %d  \n ",bIsTranscodeSuspendedReceived);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);
	}
	CU_ASSERT (bIsTranscodeSuspendedReceived==XTRUE);
}


PRVFUNC void PVR_TESTS_TRANSCODE_DisableTranscode (void)
{
	
	XSTATUS status = XSTATUS_OK;

	status = Transcode_SetIsTranscodeDisabled(XTRUE);	
	
	CU_ASSERT(status == XSTATUS_OK);
}



PRVFUNC void PVR_TESTS_TRANSCODE_AlrdyComp (void)
{
	XCATHANDLE 			cat_handle;
	CATALOG_GetHandle(&cat_handle);
	
	XCATALOG_SetPropNumber(cat_handle,2,E_XCATALOG_PROP_DURATION_REAL,20000);

	XCATALOG_SetPropNumber(cat_handle,1,E_XCATALOG_PROP_LAST_POSITION,5000);
	

	XCATALOG_SetPropNumber(cat_handle,1,E_XCATALOG_PROP_DURATION_REAL,5001);

	
}


PRVFUNC void PVR_TESTS_TRANSCODE_StopTranscode(void)
{
	STATUS 		stat = X_OK;
	PLAYER_STOP_REASON reason;

	printf(" PVR_TESTS_TRANSCODE_StopTranscode TranscodeTestCaseIndex %d  \n",TranscodeTestCaseIndex);

	switch(TranscodeTestCaseIndex)
	{

		case TRANSCODE_EOF:
			reason = PLAYER_STOP_REASON_COMPLETED;
			break;
		
		case TRANSCODE_ERROR:
			reason = PLAYER_STOP_REASON_FAILED;
			break;
			
		default:	
			reason = PLAYER_STOP_REASON_STOPPED;
	}

	stat = pluginparam[PLAYER_SESSION_TYPE_SIDELOAD].fp_player_stop(handle,PLAYER_STOP_MODE_DEFAULT,reason);

	
	switch(TranscodeTestCaseIndex)
	{
		case NORMAL_START:
				CU_ASSERT (stat == PLAYER_STATUS_OK);
			break;

		case ALRDY_COMP:
		case TRANSCODE_DISABLED:
	
			CU_ASSERT (stat == PLAYER_ERROR_PROG_NOT_FOUND );
			break;
		
		default:	

			CU_ASSERT (stat == PLAYER_STATUS_OK);
			break;
	}

	
	stat = Transcode_DebugDisplay();
	
	CU_ASSERT(stat == XSTATUS_OK);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
}

PRVFUNC void PVR_TESTS_TRANSCODE_EnsureTranscodeStopped(void)
{
	int counter = 5;

	while ( --counter )
	{
		if ( bIsTranscodeStoppedReceived )
				break;
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);
	}
	CU_ASSERT (bIsTranscodeStoppedReceived==XTRUE);
	
}



PRVFUNC void PVR_TESTS_TRANSCODE_TerminatePVR(void)
{
	XSTATUS stat = XSTATUS_OK;

	
	stat = PVR_Term();
	CU_ASSERT ( stat == XSTATUS_OK );
	
}

PRVFUNC void PVR_TESTS_TRANSCODE_TerminateDependentModules(void)
{
	XCATHANDLE cat_handle;
	

	isTranscodeTest = XFALSE;
	
	/* 1 Terminate connection DB */
	/* TO DO */
	
	/* 2 Close catalog */
	CATALOG_GetHandle ( &cat_handle );
	
	XCATALOG_Close(cat_handle);

	/* 3 Close catalog simulator */
	/* TO DO */
	
	/* 4 Terminate ALARM */
	ALARM_Term();

	/* 5 Terminate RCM */
	PVR_TESTS_RCM_Term();

	/* 6 Terminate MW */
	/* TO DO */

	PVR_TESTS_MW_terminate();

	/* 7 Stop and deinit Debug */
	/* TO DO */

}

PRVFUNC int PreTranscodeStartTest ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_TRANSCODE_CONN_ALL_ASYNC);
	PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DECODER_ASSIGNED_DISK_RESERVED);

	/* Set the transcodeback related callback flags to default values */
	bIsTranscodeStartedReceived = XFALSE;
	bIsTranscodeStoppedReceived = XFALSE;
	bIsTranscodeEndOfFileReceived = XFALSE;

	TranscodeTestCaseIndex = NORMAL_START; 
	return 0;
}

PRVFUNC int PreTranscodeDisableStartTest ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_TRANSCODE_CONN_ALL_ASYNC);
	PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DECODER_ASSIGNED_DISK_RESERVED);

	/* Set the transcodeback related callback flags to default values */
	bIsTranscodeStartedReceived = XFALSE;
	bIsTranscodeStoppedReceived = XFALSE;
	bIsTranscodeEndOfFileReceived = XFALSE;

	TranscodeTestCaseIndex = TRANSCODE_DISABLED; 
	return 0;
}

PRVFUNC int PreTranscodeAlrdyCompTest ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_TRANSCODE_CONN_ALL_ASYNC);
	PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DECODER_ASSIGNED_DISK_RESERVED);

	/* Set the transcodeback related callback flags to default values */
	bIsTranscodeStartedReceived = XFALSE;
	bIsTranscodeStoppedReceived = XFALSE;
	bIsTranscodeEndOfFileReceived = XFALSE;

	TranscodeTestCaseIndex = ALRDY_COMP; 
	return 0;
}

PRVFUNC int PreTranscodeAgainStartTest ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_TRANSCODE_CONN_ALL_ASYNC);
	PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DECODER_ASSIGNED_DISK_RESERVED);

	/* Set the transcodeback related callback flags to default values */
	bIsTranscodeStartedReceived = XFALSE;
	bIsTranscodeStoppedReceived = XFALSE;
	bIsTranscodeEndOfFileReceived = XFALSE;

	TranscodeTestCaseIndex = TRANSCODE_AGAIN; 
	return 0;
}
PRVFUNC int PreTranscodeEOFTest ( void )
	
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_TRANSCODE_CONN_ALL_ASYNC);
	PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DECODER_ASSIGNED_DISK_RESERVED);

	/* Set the transcodeback related callback flags to default values */
	bIsTranscodeStartedReceived = XFALSE;
	bIsTranscodeStoppedReceived = XFALSE;
	bIsTranscodeEndOfFileReceived = XFALSE;

	TranscodeTestCaseIndex = TRANSCODE_EOF; 
	return 0;
}

PRVFUNC int PreTranscodeDecoderUnavailibleStartTest(void)
	
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_TRANSCODE_CONN_ALL_SYNC);
	PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DECODER_PENDING);

	/* Set the transcodeback related callback flags to default values */
	bIsTranscodeStartedReceived = XFALSE;
	bIsTranscodeStoppedReceived = XFALSE;
	bIsTranscodeEndOfFileReceived = XFALSE;
	bIsTranscodeSuspendedReceived = XFALSE;

	TranscodeTestCaseIndex = NO_DECODER_STRAT; 
	return 0;
}

PRVFUNC int PreTranscodeDiskUnavailibleStartTest(void)
	
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_TRANSCODE_CONN_ALL_SYNC);
	PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DISK_PENDING);

	/* Set the transcodeback related callback flags to default values */
	bIsTranscodeStartedReceived = XFALSE;
	bIsTranscodeStoppedReceived = XFALSE;
	bIsTranscodeEndOfFileReceived = XFALSE;
	bIsTranscodeSuspendedReceived = XFALSE;

	TranscodeTestCaseIndex = NO_DISK_STRAT; 
	return 0;
}

PRVFUNC int PreTranscodeDecoderUnavailibleRunTest(void)
	
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_TRANSCODE_CONN_ALL_SYNC);
	PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DECODER_ASSIGNED_DISK_RESERVED);

	/* Set the transcodeback related callback flags to default values */
	bIsTranscodeStartedReceived = XFALSE;
	bIsTranscodeStoppedReceived = XFALSE;
	bIsTranscodeEndOfFileReceived = XFALSE;
	bIsTranscodeSuspendedReceived = XFALSE;

	TranscodeTestCaseIndex = NO_DECODER_RUN; 
	return 0;
}

PRVFUNC int PreTranscodeErrorTest ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_TRANSCODE_CONN_ALL_ASYNC);
	PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DECODER_ASSIGNED_DISK_RESERVED);

	/* Set the transcodeback related callback flags to default values */
	bIsTranscodeStartedReceived = XFALSE;
	bIsTranscodeStoppedReceived = XFALSE;
	bIsTranscodeEndOfFileReceived = XFALSE;

	TranscodeTestCaseIndex = TRANSCODE_ERROR; 
	return 0;
}

PRVFUNC int PreTranscodeDiskWarnTest ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_TRANSCODE_CONN_ALL_ASYNC);
	PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DISK_PENDING);

	isDiskModeWarn = XTRUE;

	/* Set the transcodeback related callback flags to default values */
	bIsTranscodeStartedReceived = XFALSE;
	bIsTranscodeStoppedReceived = XFALSE;
	bIsTranscodeEndOfFileReceived = XFALSE;

	TranscodeTestCaseIndex = DISK_MODE_WARN; 
	return 0;
}

PRVFUNC int PreTranscodeRecoveryTest ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_TRANSCODE_CONN_ALL_ASYNC);
	PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DECODER_ASSIGNED_DISK_RESERVED);

	isDiskModeWarn = XFALSE;

	/* Set the transcodeback related callback flags to default values */
	bIsTranscodeStartedReceived = XFALSE;
	bIsTranscodeStoppedReceived = XFALSE;
	bIsTranscodeEndOfFileReceived = XFALSE;

	TranscodeTestCaseIndex = TRANSCODE_RECOVERY; 
	return 0;
}

PRVFUNC int PreTranscodeRecoverySuspendTest ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_TRANSCODE_CONN_ALL_ASYNC);
	PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DECODER_ASSIGNED_DISK_RESERVED);

	isDiskModeWarn = XFALSE;

	/* Set the transcodeback related callback flags to default values */
	bIsTranscodeStartedReceived = XFALSE;
	bIsTranscodeStoppedReceived = XFALSE;
	bIsTranscodeEndOfFileReceived = XFALSE;

	TranscodeTestCaseIndex = TRANSCODE_RECOVERY_SUSPEND; 
	return 0;
}

PRVFUNC int PostTranscodeTest ( void )
{
	XPVR_ENABLED_INFO info;
	
	/* Reset the transcodeback related callback flags to default values */
	bIsTranscodeStartedReceived = XFALSE;
	bIsTranscodeStoppedReceived = XFALSE;
	bIsTranscodeEndOfFileReceived = XFALSE;
	bIsTranscodeSuspendedReceived = XFALSE;

	isDiskModeWarn = XFALSE;


	printf("PostTranscodeTest  TranscodeTestCaseIndex %d \n ",TranscodeTestCaseIndex);
	
	TranscodeTestCaseIndex = 0;
	return 0;
}


PRVFUNC void PVR_TESTS_TRANSCODE_SendRetry(void)
{
	XSTATUS stat;
	XPROGRAM_ID progid;
	
	stat =	Transcode_GetProgram(handle,&progid);
	
	CU_ASSERT ( stat == XSTATUS_OK );

	if(TranscodeTestCaseIndex == NO_DISK_STRAT)
	{
		PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DECODER_PENDING);
		
		stat = Transcode_ResourceRetry(progid);
		
		CU_ASSERT ( stat == XSTATUS_OK );

		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);

		PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DISK_PENDING);
		
		stat = Transcode_ResourceRetry(progid);
		
		CU_ASSERT ( stat == XSTATUS_OK );

		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*20);

		isDiskModeWarn = XTRUE;
		
		stat = Transcode_ResourceRetry(progid);
		
		CU_ASSERT ( stat == XSTATUS_OK );

		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);

		isDiskModeWarn = XFALSE;
		
	}

	PVR_TESTS_SetRCMCurrentScenario(E_TRANSCODE_DECODER_ASSIGNED_DISK_RESERVED);
	
	stat = Transcode_ResourceRetry(progid);
	
	CU_ASSERT ( stat == XSTATUS_OK );
	
	if (TranscodeTestCaseIndex == NO_DISK_STRAT)
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*3);
	else
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*10);
}

PRVFUNC void PVR_TESTS_TRANSCODE_SendResourceStop(void)
{
	XSTATUS stat;

	stat = Transcode_Stop(handle,E_XREC_ERR_REASON_NO_DECODER);
	
	CU_ASSERT ( stat == XSTATUS_OK );
}
PRVFUNC void PVR_TESTS_TranscodeSendEOF(void)
{
	XSTATUS stat;
	XCONNECTION transcode_xcon;
	
	stat =  Transcode_GetXcon(handle,&transcode_xcon);
	
	CU_ASSERT ( stat == XSTATUS_OK );

	stat = X48_CONN_Notify_Eof(transcode_xcon,XEOF_POSITION_END);
}

PRVFUNC void PVR_TESTS_TRANSCODE_SendError(void)
{
	XSTATUS stat;
	XCONNECTION transcode_xcon;
	XI64 packet;
	
	stat =  Transcode_GetXcon(handle,&transcode_xcon);
	
	CU_ASSERT ( stat == XSTATUS_OK );

	if ((TRANSCODE_RECOVERY == TranscodeTestCaseIndex) || (TRANSCODE_RECOVERY_SUSPEND == TranscodeTestCaseIndex) )
	{
		stat = X48_CONN_Notify_Running(transcode_xcon,XCONN_RUN_RESULT_ERROR_CONTENT_NOT_AUTHORISED);

		if(TRANSCODE_RECOVERY == TranscodeTestCaseIndex)
		{
			X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*10);
			
			stat =	Transcode_GetXcon(handle,&transcode_xcon);
			
			CU_ASSERT ( stat == XSTATUS_OK );
			
			packet.DontUseIt[0] = 1234;
			packet.DontUseIt[1] = 4567;
			stat = X48_CONN_Notify_PMTVersionChange (transcode_xcon,packet,NULL);

			CU_ASSERT ( stat == XSTATUS_OK );
			
			X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*10);
		}
	}
	else
	{
		stat = X48_CONN_Notify_Running(transcode_xcon,XCONN_RUN_RESULT_WARNING);

		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);

		stat = X48_CONN_Notify_Running(transcode_xcon,XCONN_RUN_RESULT_ERROR_FILE_READ_FAILED);

		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
	}
}

PRVFUNC void XInitEnterModeCallback	(	_in_	XSYSTEM_MODE_BITMASK 	required_mode,
										_in_	XSTATUS					mode_status,
										_in_	XULONG 					compTag)
{
	/* This callback is called by an XTV component, which implements the EnterMode function asynchronously
		The required_mode indicates the mode parameter that was paased to the EnterMode function.
		The mode-status indicates the completetion status of the mode's initialization, inside the component.
		The compTag identify the XTV component that called this callback. */

	/* currently do nothing... */
	return;
}


