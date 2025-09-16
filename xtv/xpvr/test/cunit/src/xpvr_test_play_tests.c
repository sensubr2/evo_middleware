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
#include "play.h"
#include "play_pbag.h"
#include "pvp_common.h"
/* xutils include files */
#include "fsm.h"
//#include "alarm.h"
/* test utilities include files */
#include "CUnit.h"
#include "xpvr_test_play_tests.h"
#include "xpvr_test_common.h"
#include "sqlite_xcatalog_sim_test_support.h"
#include "xpvr_test_mw_simulation.h"
#include "xpvr_test_description.h"
#include "testDB.h"





/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__,PVR_TESTS)

/*****************************************************************************\
  \Variables
\*****************************************************************************/

XBOOL bIsPlayStartedReceived = XFALSE;
XBOOL bIsPlayStoppedReceived = XFALSE;
XBOOL bIsPlaySpeedChangeReceived = XFALSE;
XBOOL bIsPlayOffsetChangeReceived = XFALSE;
XBOOL bIsPlayEndOfBufferReceived = XFALSE;
XBOOL bIsPlayBeginnnigOfFileReceived = XFALSE;
XBOOL bIsPlayEndOfFileReceived = XFALSE;

XCONNECTION play_xcon;
PBAG_HANDLE param_handle;
XPVR_PLAY_PARAMS_HANDLE pPlay_params;




unsigned int PlayTestCaseIndex = 0;
extern PANEL_CON cons[PANEL_MAX_XCONNECTIONS];				/* The connection array */


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

/*---------------------------------------------------------------------------*/
PRVFUNC XSTATUS PVR_TESTS_PlaySendBOF();
PRVFUNC XSTATUS PVR_TESTS_PlaySendEOF();
PRVFUNC XSTATUS PVR_TESTS_MRDVR_PlaySendEOB();

/*---------------------------------------------------------------------------*/

PRVFUNC void XInitEnterModeCallback	(_in_	XSYSTEM_MODE_BITMASK 	required_mode,
					 _in_	XSTATUS			mode_status,
					 _in_	XULONG 			compTag);


PUBFUNC void PVR_TESTS_PLAY_InitPvr(void);

PUBFUNC void PVR_TESTS_PLAY_StartPlay(void);

PUBFUNC void PVR_TESTS_PLAY_EnsurePlayStarted(void);

PUBFUNC void PVR_TESTS_PLAY_StopPlay(void);

PUBFUNC void PVR_TESTS_PLAY_EnsurePlayStopped(void);

PUBFUNC void PVR_TESTS_PLAY_TerminatePVR(void);

PUBFUNC void PVR_TESTS_PLAY_TerminateDependentModules(void);

PUBFUNC void PVR_TESTS_Miscellaneous(void);


PUBFUNC int InitPlaySetSpeedTesting(void);

PUBFUNC int DeinitPlaySetSpeedTesting(void);




/*****************************************************************************\
  \Constants
\*****************************************************************************/
static CU_TestInfo TestArray_PlayStart [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[6] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[7] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[8] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_PlayStart_PlaybackDisabled [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Disable Playback" , PVR_TESTS_PLAY_DisablePlayback },
		{ "[4] playtests -- Start play", PVR_TESTS_PLAY_StartPlay},
		{ "[5] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[6] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[7] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_PlayStart_PvrDisabled [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Disable Pvr" , PVR_TESTS_PLAY_DisablePvr },
		//{ "[4] playtests -- Start play", PVR_TESTS_PLAY_StartPlay},
		//{ "[5] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		//{ "[6] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		//{ "[7] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_PlayStart_PlaySame [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay},
		{ "[4] playtests -- Play it again" , PVR_TESTS_PLAY_Again },
		{ "[5] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[6] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[7] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_PlayStart_InvalidStopMode [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[5] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[6] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_PlayStart_ConfigUpdate [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure Play started", PVR_TESTS_PLAY_EnsurePlayStarted },
		{ "[5] playtests -- Update stop mode", PVR_TESTS_PLAY_ConfigUpdate },
		{ "[6] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[7] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[8] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[9] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_PlayStart_GetFunctions [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Call all get functions", PVR_TESTS_PLAY_CallAllGetFunctions},
		{ "[5] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[6] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[7] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[8] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_PlayStart_GetPosition [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Call PLAY_GetPosition", PVR_TESTS_PLAY_GetPosition},
		{ "[5] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[6] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[7] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[8] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_PlayStartEx [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[6] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[7] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[8] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
	};


static CU_TestInfo TestArray_PlayStartParams [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[6] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[7] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[8] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
	};


static CU_TestInfo TestArray_PlayMiscellaneous [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Ensure play started", PVR_TESTS_Miscellaneous},
		{ "[6] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[7] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[8] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[9] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
	};

static CU_TestInfo TestArray_PlayStart_BeginningOfFile [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Send beginning of file reached", PVR_TESTS_PlaySendBOF},
		{ "[6] playtests -- Ensure play reached beginning of file", PVR_TESTS_PLAY_EnsurePlayReachedBOF},
		{ "[7] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[8] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[9] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
	};

static CU_TestInfo TestArray_PlayStart_EndOfFile [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Send end of file reached", PVR_TESTS_PlaySendEOF},
		{ "[6] playtests -- Ensure play reached end of file", PVR_TESTS_PLAY_EnsurePlayReachedEOF},		
		{ "[7] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[8] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[9] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
	};

static CU_TestInfo TestArray_PlayStart_MRDVR [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[6] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[7] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[8] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
	};

static CU_TestInfo TestArray_PlayStart_MRDVR_EndOfBuffer [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Send end of buffer reached", PVR_TESTS_MRDVR_PlaySendEOB},
		{ "[6] playtests -- Ensure play reached end of buffer", PVR_TESTS_PLAY_EnsurePlayReachedEOB},		
		{ "[7] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[8] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[9] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
	};

static CU_TestInfo TestArray_PlaySetSpeedSync_Success [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Set Speed", PVR_TESTS_PLAY_SetSpeed},
		{ "[6] playtests -- Ensure Speed is Set", PVR_TESTS_PLAY_EnsureSpeedSet},
		{ "[7] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[8] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[9] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[10]playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_PlaySetSpeedAsync_Success [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Set Speed", PVR_TESTS_PLAY_SetSpeed},
		{ "[6] playtests -- Ensure Speed is Set", PVR_TESTS_PLAY_EnsureSpeedSet},
		{ "[7] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[8] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[9] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[10]playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};


static CU_TestInfo TestArray_PlaySetPositionSync_Success [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Set Speed", PVR_TESTS_PLAY_SetPosition},
		{ "[6] playtests -- Ensure Speed is Set", PVR_TESTS_PLAY_EnsurePositionSet},
		{ "[7] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[8] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[9] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[10]playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};


static CU_TestInfo TestArray_PlaySetPositionAsync_Success [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Set Speed", PVR_TESTS_PLAY_SetPosition},
		{ "[6] playtests -- Ensure Speed is Set", PVR_TESTS_PLAY_EnsurePositionSet},
		{ "[7] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[8] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[9] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[10]playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_PlaySetSpeed_InvalidXconn [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Set Speed With Invalid Xconn", PVR_TESTS_PLAY_SetSpeed_InvalidXconn},
		{ "[6] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[7] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[8] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[9] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_PlaySetPosition_InvalidXconn [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[5] playtests -- Set Speed With Invalid Xconn", PVR_TESTS_PLAY_SetPosition_InvalidXconn},
		{ "[6] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[7] playtests -- Ensure play stopped", PVR_TESTS_PLAY_EnsurePlayStopped},
		{ "[8] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[9] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_PlaySetSpeed_NotRunning [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[6] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[7] playtests -- Set Speed with event not running", PVR_TESTS_PLAY_NotRunning_SetSpeed},
		{ "[8] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[9] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};

static CU_TestInfo TestArray_PlaySetPosition_NotRunning [] = {
		{ "[1] playtests -- Initialize dependent modules", PVR_TESTS_PLAY_InitDependentModules },
		{ "[2] playtests -- Initialize PVR", PVR_TESTS_PLAY_InitPvr },
		{ "[3] playtests -- Start play", PVR_TESTS_PLAY_StartPlay },
		{ "[4] playtests -- Ensure play started", PVR_TESTS_PLAY_EnsurePlayStarted},
		{ "[6] playtests -- Stop play", PVR_TESTS_PLAY_StopPlay },
		{ "[7] playtests -- Set Speed with event not running", PVR_TESTS_PLAY_NotRunning_SetPosition},
		{ "[8] playtests -- Terminate PVR", PVR_TESTS_PLAY_TerminatePVR },
		{ "[9] playtests -- Terminate dependent modules", PVR_TESTS_PLAY_TerminateDependentModules},
		CU_TEST_INFO_NULL
		
	};




static CU_SuiteInfo SuitesArray[] = { 
	{PlayStart_Test_case_1, InitPlayStartSync, DeinitPlayStart, TestArray_PlayStart},
	{PlayStart_Test_case_2,InitPlayStartPlayDisabled, DeinitPlayStart, TestArray_PlayStart_PlaybackDisabled},
	//{PlayStart_Test_case_3,InitPlayStartPvrDisabled, DeinitPlayStart, TestArray_PlayStart_PvrDisabled},/*Memory corruption*/
	{PlayStart_Test_case_4,InitPlayStartSync, DeinitPlayStart, TestArray_PlayStart_PlaySame},
	{PlayStart_Test_case_5,InitPlayInvalidStopMode, DeinitPlayStart, TestArray_PlayStart_InvalidStopMode},
	{PlayStart_Test_case_6,InitPlayStartCfgUpdate, DeinitPlayStart, TestArray_PlayStart_ConfigUpdate},
	{PlayStart_Test_case_7,InitPlayStartSync, DeinitPlayStart, TestArray_PlayStart_GetFunctions},
	{PlayStart_Test_case_8,InitPlayStartSync, DeinitPlayStart, TestArray_PlayStart_GetPosition},
	{PlayStart_Test_case_9,InitPlayExStartSync, DeinitPlayStart, TestArray_PlayStartEx},
	{PlayStart_Test_case_10,InitPlayStartParam, DeinitPlayStart, TestArray_PlayStartParams},
	{PlayStart_Test_case_11,InitPlayMiscParam, DeinitPlayStart, TestArray_PlayMiscellaneous},
	{PlayStart_Test_case_12,InitPlayStartSync, DeinitPlayStart, TestArray_PlayStart_BeginningOfFile},
	{PlayStart_Test_case_13,InitPlayStartSync, DeinitPlayStart, TestArray_PlayStart_EndOfFile},
	{PlayStart_Test_case_14,InitMRDVRPlayExStartSync, DeinitPlayStart, TestArray_PlayStart_MRDVR},
	{PlayStart_Test_case_15,InitMRDVRPlayExStartSync, DeinitPlayStart, TestArray_PlayStart_MRDVR_EndOfBuffer},
	CU_SUITE_INFO_NULL
};

static CU_SuiteInfo SuitesArray_SetSpeed[] = { 
	{PlaySetSpeed_Test_case_1, InitPlayStartSync, DeinitPlayStart, TestArray_PlaySetSpeedSync_Success},
	{PlaySetSpeed_Test_case_2, InitPlayStartSync, DeinitPlayStart, TestArray_PlaySetSpeed_InvalidXconn},
	{PlaySetSpeed_Test_case_3, InitPlayStartSync, DeinitPlayStart, TestArray_PlaySetSpeed_NotRunning},
	{PlaySetSpeed_Test_case_4, InitPlayStartAsync,DeinitPlayStart, TestArray_PlaySetSpeedAsync_Success},
	CU_SUITE_INFO_NULL
};

static CU_SuiteInfo SuitesArray_SetPosition[] = { 
	{PlaySetPosition_Test_case_1, InitPlayStartSync, DeinitPlayStart, TestArray_PlaySetPositionSync_Success},
	{PlaySetPosition_Test_case_2, InitPlayStartSync, DeinitPlayStart, TestArray_PlaySetPosition_InvalidXconn},
	{PlaySetPosition_Test_case_3, InitPlayStartSync, DeinitPlayStart, TestArray_PlaySetPosition_NotRunning},
	{PlaySetPosition_Test_case_4, InitPlayStartAsync,DeinitPlayStart, TestArray_PlaySetPositionAsync_Success},
	CU_SUITE_INFO_NULL
};






/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC void XPVR_TEST_AddSuite_Play(void)
{
	CU_register_suites(SuitesArray); 
	CU_register_suites(SuitesArray_SetSpeed);
	CU_register_suites(SuitesArray_SetPosition);
} 

/*===========================================================================*/
PUBFUNC void PVR_TESTS_StartPlay(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_StartPlay)
	XSTATUS stat = X_OK;
	
	XSTATUS pbag_stat;
	PBAG_HANDLE			pbag_handle		= PBAG_HANDLE_ILLEGAL;
	PLAY_HANDLE			play_handle		= PLAY_HANDLE_ILLEGAL;  /* handle for the new playback object of the program */
	XPROGRAM_ID			prog_id			= 1;// XPROGRAM_ID_ILLEGAL;  
	XLOCATOR			play_dest;
	XLONG				speed			= 1000;
	XPOSITION_OFFSET		origin			= XPOSITION_OFFSET_CURRENT;//=2 XPOSITION_OFFSET_START=0
    	XLONG				position_in_ms		= XDURATION_NULL;
	XSTOP_MODE			stop_mode		= XSTOP_MODE_DEFAULT;
    	XCONNECTION			play_xcon		= XCONNECTION_INVALID;
	CTLG_PARTIAL_ENTRY	ctlg_entry;

	//PVR_TESTS_BasicInit();


	/*play_dest.locator_type	   = XLOCATOR_TYPE_DECODER;*/
	play_dest.type.decoder.tag = XLOCATOR_TYPE_DECODER;
	play_dest.type.decoder.decoder_id = 0;

	/* create progId=1 in catalog */
	ctlg_entry.prog_id	= 1;
	ctlg_entry.prog_handle	= 1;
	ctlg_entry.start_time	= 100;
	ctlg_entry.duration	= 1000000000;
	ctlg_entry.record_state = E_RECORD_STATE_SGT;
	ctlg_entry.temp		= XTRUE;
	
	stat = SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(&ctlg_entry);
	CU_ASSERT(stat == XSTATUS_OK);
    
	if (stat == X_OK) {
			pbag_stat = Play_Pbag_CreateFullPbag(
				&pbag_handle, speed, origin, position_in_ms,
				XFALSE, E_XLED_MODE_NORMAL, stop_mode);
			stat = pbag_stat;
		}

	CU_ASSERT(pbag_stat == XSTATUS_OK);

	

	PVR_TESTS_SetCurrentScenario(E_PLAY_CONN_SYNC_RUN_SYNC);
	if (stat == X_OK)
	{
 		stat = Play_Start (prog_id, &play_dest, pbag_handle, XFALSE, &play_handle);
	}
	CU_ASSERT(stat == XSTATUS_OK);
		
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*3);

	

	PVR_TESTS_SetCurrentScenario(E_PLAY_CONN_ASYNC_RUN_SYNC);
	play_dest.type.decoder.decoder_id = 1;

	if (stat == X_OK)
	{
 		stat = Play_Start (prog_id, &play_dest, pbag_handle, XFALSE, &play_handle);
	}
	CU_ASSERT(stat == XSTATUS_OK);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*3);

	

	PVR_TESTS_SetCurrentScenario(E_PLAY_CONN_SYNC_RUN_ASYNC);
	//play_dest.type.decoder.decoder_id = 2;

	if (stat == X_OK)
	{
 		stat = Play_Start (prog_id, &play_dest, pbag_handle, XFALSE, &play_handle);
	}
	CU_ASSERT(stat != XSTATUS_OK);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*3);

	if (pbag_stat == X_OK)
	{
		pbag_stat = Play_Pbag_Destroy(pbag_handle);
	}
	CU_ASSERT(pbag_stat != XSTATUS_OK);

	
	//	PVR_TESTS_TermXPVR();*/

 }
PUBFUNC void PVR_TESTS_PLAY_InitDependentModules(void)
{
	
	CTLG_PARTIAL_ENTRY	ctlg_entry;
	XSTATUS				stat;
	XCATHANDLE 			cat_handle;
	XTIME 			current_time; 


	bIsPlaySpeedChangeReceived = XFALSE;
	bIsPlayOffsetChangeReceived = XFALSE;
	TDATE_GetCurrent (&current_time) ;
	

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

	

	printf(" PVR_TESTS_PLAY_InitDependentModules PlayTestCaseIndex %d  \n",PlayTestCaseIndex);

	/* Prepare for play tests */
	/* 1 Insert the program for playback */	
	ctlg_entry.prog_id	= 1;
	ctlg_entry.prog_handle	= 1;
	ctlg_entry.start_time = current_time.time+60;
	ctlg_entry.duration	= 1000000000;
	ctlg_entry.record_state = E_RECORD_STATE_SGT;
	ctlg_entry.temp		= XTRUE;
	
	stat = SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(&ctlg_entry);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*0.5);

}

PUBFUNC void PVR_TESTS_PLAY_InitPvr(void)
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

int playStart = 0;

PUBFUNC void PVR_TESTS_PLAY_StartPlay(void)
{
	XSTATUS		stat;
	XSTATUS 	pbag_stat;
	XLOCATOR	play_dest;
	XPVR_PLAY_CONFIG 	pConfig_params;
	XLOCATOR	src_dest;

	src_dest.type._null.tag = XLOCATOR_TYPE_UNSPECIFIED;
	/*play_dest.locator_type	   = XLOCATOR_TYPE_DECODER;*/
	play_dest.type.decoder.tag = XLOCATOR_TYPE_DECODER;
	play_dest.type.decoder.decoder_id = 0;

	playStart = 1;

	printf(" PVR_TESTS_PLAY_StartPlay PlayTestCaseIndex %d \n",PlayTestCaseIndex);

	switch(PlayTestCaseIndex)
	{

		case 5: 
				stat = XPVR_StartPlay(
					1,
					&play_dest,
					1000,
					XPOSITION_OFFSET_START,
					0,
					XSTOP_MODE_INVALID,
					&play_xcon );
				break;

		case 6:    	
				pbag_stat = Play_Pbag_CreateFullPbag(
					&param_handle, 1000, XPOSITION_OFFSET_START, 0,
					XFALSE, E_XLED_MODE_NORMAL, XSTOP_MODE_FREEZE);
				stat = pbag_stat;
				if(stat == X_OK){

					stat = XPVR_StartPlayProgram(
						1,
						&play_dest,
						(XPVR_PLAY_PARAMS_HANDLE)param_handle,
						&play_xcon);
					}
				break;
		case 7:
				pConfig_params.is_preview_mode = XFALSE;
				pConfig_params.version = E_XPVR_PLAY_CONFIG_TYPE_UNDEF ;
				pConfig_params.position_in_ms = 0;
				pConfig_params.origin = XPOSITION_OFFSET_START;
				pConfig_params.speed = 1000;
				
				stat = XPVR_StartPlayEx(1,
										&play_dest,
										&pConfig_params,
										&play_xcon );
				break;


		case 8:
				 stat = XPVR_PlayParamsCreate (&pPlay_params);
				 if(stat == X_OK)
				 	stat = XPVR_PlayParamsSetSpeed (pPlay_params,1000);
				 if(stat == X_OK)
				 	stat = XPVR_PlayParamsSetPosition (pPlay_params,XPOSITION_OFFSET_START,0);
				 if(stat == X_OK)
				 	stat = XPVR_PlayParamsSetPreviewMode (pPlay_params,XFALSE);
				 if(stat == X_OK)
					 stat = XPVR_PlayParamsSetLedMode (pPlay_params,E_XLED_MODE_NORMAL);	 
				 if(stat == X_OK)
					stat = XPVR_PlayParamsSetStopMode (pPlay_params,XSTOP_MODE_FREEZE);
				 if(stat == X_OK){
				 	stat = XPVR_StartPlayProgram(1,&play_dest,
						(XPVR_PLAY_PARAMS_HANDLE)pPlay_params,&play_xcon);
				 	}
				break;
										
		case 10:    	
				stat = Play_Pbag_CreateFullPbag(
					&param_handle, 1000, XPOSITION_OFFSET_START, 0,
					XFALSE, E_XLED_MODE_NORMAL, XSTOP_MODE_FREEZE);
				if(stat == X_OK){
					stat = Play_Pbag_SetProgramType(param_handle, XPVR_PLAY_PROGRAM_TYPE_MRDVR);
				}
				if(stat == X_OK){

					stat = XPVR_StartPlayProgramEx(
						&src_dest,
						&play_dest,
						(XPVR_PLAY_PARAMS_HANDLE)param_handle,
						&play_xcon);
					}
				break;								
	
		default:		
	stat = XPVR_StartPlay(
			1,
			&play_dest,
			1000,
			XPOSITION_OFFSET_START,
			0,
			XSTOP_MODE_FREEZE,
					&play_xcon );
				break;
	}



	if(PlayTestCaseIndex)
	{
		switch(PlayTestCaseIndex)
		{
			case 2:
					
				CU_ASSERT (stat == X_ERROR );/* Playback Disabled */
				break;

			case 3:
				
				CU_ASSERT (stat == XSTATUS_PVR_NOT_ENABLED );/* Pvr Disabled */
				break;

			case 5:
				CU_ASSERT (stat == XSTATUS_PARAM_ERROR );/* Pvr Disabled */
				break;
	
			default:	

				CU_ASSERT (stat == XSTATUS_OK );
				break;
		}
	}
	else
	{
	CU_ASSERT (stat == XSTATUS_OK );
	}
	
	playStart = 0;
	
	
	//X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);

}


PUBFUNC void PVR_TESTS_PLAY_Again(void)
{
	XSTATUS		stat;
	XLOCATOR	play_dest;

	

	/*play_dest.locator_type	   = XLOCATOR_TYPE_DECODER;*/
	play_dest.type.decoder.tag = XLOCATOR_TYPE_DECODER;
	play_dest.type.decoder.decoder_id = 0;

	playStart = 1;

	stat = XPVR_StartPlay(
			1,
			&play_dest,
			1000,
			XPOSITION_OFFSET_START,
			0,
			XSTOP_MODE_FREEZE,
			&play_xcon );

	CU_ASSERT (stat == PLAY_ERR_ALREADY_PLAYING );

	playStart = 0;
	
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);

}

PUBFUNC void PVR_TESTS_PLAY_EnsurePlayStarted(void)
{
	int counter = 5;
	
	

	printf(" PVR_TESTS_PLAY_EnsurePlayStarted  bIsPlayStartedReceived %d  \n",bIsPlayStartedReceived);

	while ( --counter )
	{
		if ( bIsPlayStartedReceived )
				break;
		printf("bIsPlayStartedReceived recvd %d  \n ",bIsPlayStartedReceived);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);
	}
	CU_ASSERT (bIsPlayStartedReceived==XTRUE);
}

PUBFUNC void PVR_TESTS_PLAY_EnsurePlayReachedEOB(void)
{
	int counter = 5;
	
	

	printf(" PVR_TESTS_PLAY_EnsurePlayReachedEOB  bIsPlayEndOfBufferReceived %d  \n",bIsPlayEndOfBufferReceived);

	while ( --counter )
	{
		if ( bIsPlayEndOfBufferReceived)
				break;
		printf("bIsPlayStartedReceived recvd %d  \n ",bIsPlayEndOfBufferReceived);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);
	}
	CU_ASSERT (bIsPlayEndOfBufferReceived==XTRUE);
}

PUBFUNC void PVR_TESTS_PLAY_EnsurePlayReachedBOF(void)
{
	int counter = 5;
	
	

	printf(" PVR_TESTS_PLAY_EnsurePlayReachedBOF  bIsPlayBeginnnigOfFileReceived %d  \n",bIsPlayBeginnnigOfFileReceived);

	while ( --counter )
	{
		if ( bIsPlayBeginnnigOfFileReceived)
				break;
		printf("bIsPlayBeginnnigOfFileReceived recvd %d  \n ",bIsPlayBeginnnigOfFileReceived);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);
	}
	CU_ASSERT (bIsPlayBeginnnigOfFileReceived==XTRUE);
}

PUBFUNC void PVR_TESTS_PLAY_EnsurePlayReachedEOF(void)
{
	int counter = 5;
	
	

	printf(" PVR_TESTS_PLAY_EnsurePlayReachedEOF  bIsPlayEndOfFileReceived %d  \n",bIsPlayEndOfFileReceived);

	while ( --counter )
	{
		if ( bIsPlayEndOfFileReceived)
				break;
		printf("bIsPlayEndOfFileReceived recvd %d  \n ",bIsPlayEndOfFileReceived);
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);
	}
	CU_ASSERT (bIsPlayEndOfFileReceived==XTRUE);
}


PUBFUNC void PVR_TESTS_PLAY_ConfigUpdate(void)
{
	XSTATUS stat = X_OK;
	XSTATUS pbag_stat = X_OK;

	if (stat == X_OK) 
	{
		pbag_stat = XPVR_PlayParamsSetStopMode(
				(XPVR_PLAY_PARAMS_HANDLE)param_handle, XSTOP_MODE_BLACK);
		stat = pbag_stat;
	}
	if (stat == X_OK)
	{
		stat = XPVR_PlayConfigUpdate(play_xcon,(XPVR_PLAY_PARAMS_HANDLE)param_handle);
	}
	
	CU_ASSERT (stat == X_OK);
}

PUBFUNC void PVR_TESTS_PLAY_CallAllGetFunctions(void)
{
	XSTATUS stat = X_OK;
	XLOCATOR	play_dest;
	PLAY_HANDLE play_htemp;
	XCONNECTION xconTemp;
	XUCHAR file_path[XFILE_FULL_PATH_NAME_MAX_LEN] = "";		/* file full path running on the connection */
	XUCHAR file_name[PSC_MAX_FILE_NAME] = "";			/* rec file name */
	XUCHAR compare[XFILE_FULL_PATH_NAME_MAX_LEN] = "A://user/a";
	XRECORD_REASON reason;
	XLONG offset;
	XTIME record_time;
	XLONG pPosition_in_ms = -1;
	PLAY_STATE play_state = E_PLAY_STATE_UNDEF;
	
	/*play_dest.locator_type	   = XLOCATOR_TYPE_DECODER;*/
	play_dest.type.decoder.tag = XLOCATOR_TYPE_DECODER;
	play_dest.type.decoder.decoder_id = 0;

	/* Find program handle fron prog_id and destination */
	stat = Play_FindByProgramAndDest(1, &play_dest, &play_htemp);
	
	if(stat == X_OK)
	{
		stat = Play_GetXcon (play_htemp, &xconTemp);
	}
		
	if (xconTemp == play_xcon)
	{
		CU_ASSERT (stat == X_OK);
	}
	else
	{
		CU_ASSERT (0);
	}
	
	/* find destination from play xconnection*/
	/*play_dest.locator_type	   = XLOCATOR_TYPE_NULL;*/
	play_dest.type.decoder.tag = XLOCATOR_TYPE_NULL;
	play_dest.type.decoder.decoder_id = -1;
	
	stat = XPVR_GetPlaybackDestination( play_xcon, &play_dest);
	
	if(/*( play_dest.locator_type == XLOCATOR_TYPE_DECODER)&&*/(play_dest.type.decoder.tag == XLOCATOR_TYPE_DECODER)&&(play_dest.type.decoder.decoder_id == 0))
	{
		CU_ASSERT (stat == X_OK);
	}
	else
	{
		CU_ASSERT (0);
	}

	/* GetFileFullPath */

	stat = Play_GetFileFullPath( play_htemp, file_path);
	
	if(!strncmp(file_path,compare,XFILE_FULL_PATH_NAME_MAX_LEN))
	{
		CU_ASSERT (stat == X_OK);
	}
	else
	{
		CU_ASSERT (0);
	}
	
	/* GetFileName */
	stat = Play_GetFileName( play_htemp, file_name);
	
	if(!strcmp(file_name,"RBS0"))
	{
		CU_ASSERT (stat == X_OK);
	}
	else
	{
		CU_ASSERT (0);
	}
	
	/* GetPlayInterruptionReason */
	stat = XPVR_GetPlayInterruptionReason( play_xcon, &reason);
	
	if(reason == E_XREC_ERR_REASON_OK)
	{
		CU_ASSERT (stat == X_OK);
	}
	else
	{
		CU_ASSERT (0);
	}

	/* GetOffsetAndRecordTime */
	cons[0].meta_context_handle_valid = XTRUE;
	cons[0].meta_context_handle = 1;
	stat = Play_GetOffsetAndRecordTime( play_htemp, &offset, &record_time);

	if((offset == 10000)&&(record_time.time == 10))
{
		CU_ASSERT (stat == X_OK);
	}
	else
	{
		CU_ASSERT (0);
	}
	
	

	/* Play GetState */
	stat = Play_GetState( play_htemp, &play_state);
	if( play_state == E_PLAY_STATE_RUNNING)
	{
		CU_ASSERT (stat == X_OK);
	}
	else
	{
		CU_ASSERT (0);
	}	
	
}


PUBFUNC void PVR_TESTS_PLAY_GetPosition (void)
{
	XSTATUS 		stat;
	XLONG pPosition_in_ms = -1;
	
	
        X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);//add some delay
	stat = XPVR_GetPosition( play_xcon, &pPosition_in_ms);
	
	if( pPosition_in_ms >= 3)/*ensure that the return value is some updated value*/
	{
		CU_ASSERT (stat == X_OK);
	}
	else
	{
		CU_ASSERT (0);
	}
	
	
}


PUBFUNC void PVR_TESTS_PLAY_SetSpeed (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XLONG speed = 2000;
	
	printf("\n MYDEBUG=> inside PVR_TESTS_PLAY_SetSpeed\n");

	

	status = XPVR_SetSpeed(play_xcon,speed);	
	
	CU_ASSERT(status == XSTATUS_OK);
}

PUBFUNC void PVR_TESTS_PLAY_DisablePlayback (void)
{
	
	XSTATUS status = XSTATUS_OK;

	status = Play_SetIsPlaybackDisabled(XTRUE);	
	
	CU_ASSERT(status == XSTATUS_OK);
}

PUBFUNC void PVR_TESTS_PLAY_SetInvalidStopMode (void)
{
	
	XSTATUS status = XSTATUS_OK;

	status = Play_SetIsPlaybackDisabled(XTRUE);	
	
	CU_ASSERT(status == XSTATUS_OK);
}


PUBFUNC void PVR_TESTS_PLAY_DisablePvr (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XPVR_ENABLED_INFO info;
	
	int e;

	info.enabled_type = XPVR_ENABLED_TYPE_RECORD_PLAY;

	info.enable_reason = E_XREC_ERR_REASON_OK;

	info.reserved = 0;

	status = XPVR_SetEnabled(XFALSE, &info); 
	
	CU_ASSERT(status == XSTATUS_OK);
}




PUBFUNC void PVR_TESTS_PLAY_EnsureSpeedSet(void)
{
	int counter = 10;
	
	

	while ( --counter )
	{
		if ( bIsPlaySpeedChangeReceived == XTRUE )
		{
			break;
		}
			
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);
	}
	
	CU_ASSERT(bIsPlaySpeedChangeReceived == XTRUE);
}

PUBFUNC void PVR_TESTS_PLAY_SetPosition (void)
{
	
	XSTATUS status = XSTATUS_OK;
	XPOSITION_OFFSET from = XPOSITION_OFFSET_CURRENT;
	XLONG to = 300000;

	
	printf("\n MYDEBUG=> inside PVR_TESTS_PLAY_SetPosition\n");

	status = XPVR_SetPosition(play_xcon,from,to);

	CU_ASSERT(status == XSTATUS_OK);

}

PUBFUNC void PVR_TESTS_PLAY_EnsurePositionSet(void)
{
	int counter = 10;
	
	

	while ( --counter )
	{
		if ( bIsPlayOffsetChangeReceived == XTRUE )
		{
			break;
		}
			
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);
	}
	
	CU_ASSERT(bIsPlayOffsetChangeReceived == XTRUE);
}

PUBFUNC void PVR_TESTS_PLAY_SetSpeed_InvalidXconn (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XLONG speed = 2000;
	XCONNECTION invalid_Play_Handle = 0xffff;

	status = XPVR_SetSpeed(invalid_Play_Handle,speed);	
	CU_ASSERT(status == PVR_ERR_NOT_RUNNING);
}

PUBFUNC void PVR_TESTS_PLAY_SetPosition_InvalidXconn (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XPOSITION_OFFSET from = XPOSITION_OFFSET_CURRENT;
	XLONG to = 300000;
	XCONNECTION invalid_Play_Handle = 0xffff;

	status = XPVR_SetPosition(invalid_Play_Handle,from,to);
	CU_ASSERT(status == PVR_ERR_NOT_RUNNING);
}



PUBFUNC void PVR_TESTS_PLAY_StopPlay(void)
{
	XSTATUS 		stat = X_OK;


	printf(" PVR_TESTS_PLAY_StopPlay PlayTestCaseIndex %d  \n",PlayTestCaseIndex);

	if(PlayTestCaseIndex == 6)			
	{
		stat = Play_Pbag_Destroy(param_handle);
	}
	if(PlayTestCaseIndex == 8)			
	{
		stat = XPVR_PlayParamsDestroy (pPlay_params);
		pPlay_params = XPVR_PLAY_PARAMS_HANDLE_ILLEGAL; 
	}
	if(PlayTestCaseIndex == 9)			
	{
	
		printf("Call stop all play \n");
		stat =  XPVR_StopAllPlay();
		CU_ASSERT (stat == XSTATUS_OK );
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
		return;
	}
	if(stat == X_OK)
	{
	
	stat = XPVR_StopPlay(
				play_xcon,
				XSTOP_MODE_FREEZE);
	}
	else
	{
		CU_ASSERT(0);
	}
	
	if(PlayTestCaseIndex)
	{
		switch(PlayTestCaseIndex)
		{
			case 2:
			case 3:
			case 5:
					
				CU_ASSERT (stat == PVR_ERR_NOT_RUNNING );
				break;
	
			default:	
	
	CU_ASSERT (stat == XSTATUS_OK );
				break;
		}
	}
	else
	{
		CU_ASSERT (stat == XSTATUS_OK );
	}
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
}

PUBFUNC void PVR_TESTS_PLAY_EnsurePlayStopped(void)
{
	int counter = 5;

	while ( --counter )
	{
		if ( bIsPlayStoppedReceived )
				break;
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);
	}
	CU_ASSERT (bIsPlayStoppedReceived==XTRUE);
}



PUBFUNC void PVR_TESTS_PLAY_NotRunning_SetSpeed (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XLONG speed = 2000;

	status = XPVR_SetSpeed(play_xcon,speed);	
	CU_ASSERT(status == PVR_ERR_NOT_RUNNING);
}

PUBFUNC void PVR_TESTS_PLAY_NotRunning_SetPosition (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XPOSITION_OFFSET from = XPOSITION_OFFSET_CURRENT;
	XLONG to = 300000;

	status = XPVR_SetPosition(play_xcon,from,to);
	CU_ASSERT(status == PVR_ERR_NOT_RUNNING);
}


PUBFUNC void PVR_TESTS_PLAY_TerminatePVR(void)
{
	XSTATUS stat = XSTATUS_OK;

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*4);

	if(PlayTestCaseIndex == 9){
		PVR_Catalog_Close();
		CU_ASSERT ( stat == XSTATUS_OK );
	}

	
	stat = PVR_Term();
	CU_ASSERT ( stat == XSTATUS_OK );
	
}

PUBFUNC void PVR_TESTS_PLAY_TerminateDependentModules(void)
{
	XCATHANDLE cat_handle;
	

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

PUBFUNC int InitPlayStartSync ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);

	/* Set the playback related callback flags to default values */
	bIsPlayStartedReceived = XFALSE;
	bIsPlayStoppedReceived = XFALSE;
	bIsPlaySpeedChangeReceived = XFALSE;
	bIsPlayOffsetChangeReceived = XFALSE;
	bIsPlayEndOfBufferReceived = XFALSE;
	bIsPlayBeginnnigOfFileReceived = XFALSE;
	bIsPlayEndOfFileReceived = XFALSE;
	return 0;
}


PUBFUNC int InitPlayExStartSync ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);

	printf(" InitPlayExStartSync \n");

	/* Set the playback related callback flags to default values */
	bIsPlayStartedReceived = XFALSE;
	bIsPlayStoppedReceived = XFALSE;
	bIsPlaySpeedChangeReceived = XFALSE;
	bIsPlayOffsetChangeReceived = XFALSE;
	PlayTestCaseIndex = 7;
	return 0;
}




PUBFUNC int InitPlayStartParam ( void )
{
		/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);

	printf(" InitPlayStartParam \n");

	/* Set the playback related callback flags to default values */
	bIsPlayStartedReceived = XFALSE;
	bIsPlayStoppedReceived = XFALSE;
	bIsPlaySpeedChangeReceived = XFALSE;
	bIsPlayOffsetChangeReceived = XFALSE;
	PlayTestCaseIndex = 8;
	return 0;

}


PUBFUNC int InitPlayMiscParam ( void )
{
		/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);

	printf(" InitPlayMiscParam \n");

	/* Set the playback related callback flags to default values */
	bIsPlayStartedReceived = XFALSE;
	bIsPlayStoppedReceived = XFALSE;
	bIsPlaySpeedChangeReceived = XFALSE;
	bIsPlayOffsetChangeReceived = XFALSE;
	PlayTestCaseIndex = 9;
	return 0;

}

PUBFUNC int InitMRDVRPlayExStartSync ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);

	printf(" InitMRDVRPlayExStartSync \n");

	/* Set the playback related callback flags to default values */
	bIsPlayStartedReceived = XFALSE;
	bIsPlayStoppedReceived = XFALSE;
	bIsPlaySpeedChangeReceived = XFALSE;
	bIsPlayOffsetChangeReceived = XFALSE;
	bIsPlayEndOfBufferReceived = XFALSE;
	bIsPlayEndOfBufferReceived = XFALSE;
	bIsPlayBeginnnigOfFileReceived = XFALSE;
	bIsPlayEndOfFileReceived = XFALSE;
	PlayTestCaseIndex = 10;
	return 0;
}

PUBFUNC int InitPlayStartAsync ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_CONN_SYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED);
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);

	/* Set the playback related callback flags to default values */
	bIsPlayStartedReceived = XFALSE;
	bIsPlayStoppedReceived = XFALSE;
	bIsPlaySpeedChangeReceived = XFALSE;
	bIsPlayOffsetChangeReceived = XFALSE;
	return 0;
}

PUBFUNC int InitPlayStartPlayDisabled ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);

	/* Set the playback related callback flags to default values */
	bIsPlayStartedReceived = XFALSE;
	bIsPlayStoppedReceived = XFALSE;
	bIsPlaySpeedChangeReceived = XFALSE;
	bIsPlayOffsetChangeReceived = XFALSE;
	PlayTestCaseIndex = 2;

	return 0;
}

PUBFUNC int InitPlayStartPvrDisabled ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);

	/* Set the playback related callback flags to default values */
	bIsPlayStartedReceived = XFALSE;
	bIsPlayStoppedReceived = XFALSE;
	bIsPlaySpeedChangeReceived = XFALSE;
	bIsPlayOffsetChangeReceived = XFALSE;
	PlayTestCaseIndex = 3;

	return 0;
}

PUBFUNC int InitPlayInvalidStopMode ( void )
{

	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);

	/* Set the playback related callback flags to default values */
	bIsPlayStartedReceived = XFALSE;
	bIsPlayStoppedReceived = XFALSE;
	bIsPlaySpeedChangeReceived = XFALSE;
	bIsPlayOffsetChangeReceived = XFALSE;
	PlayTestCaseIndex = 5;

	return 0;
}

PUBFUNC int InitPlayStartCfgUpdate ( void )
{
	
	/* Initialize the scanario */
	PVR_TESTS_SetCurrentScenario(E_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	
	/* Set the playback related callback flags to default values */
	bIsPlayStartedReceived = XFALSE;
	bIsPlayStoppedReceived = XFALSE;
	bIsPlaySpeedChangeReceived = XFALSE;
	bIsPlayOffsetChangeReceived = XFALSE;
	PlayTestCaseIndex = 6;
	
	return 0;
}


PUBFUNC int DeinitPlayStart ( void )
{
	XPVR_ENABLED_INFO info;

	/* Reset the playback related callback flags to default values */
	bIsPlayStartedReceived = XFALSE;
	bIsPlayStoppedReceived = XFALSE;
	bIsPlaySpeedChangeReceived = XFALSE;
	bIsPlayOffsetChangeReceived = XFALSE;
	bIsPlayEndOfBufferReceived = XFALSE;
	bIsPlayBeginnnigOfFileReceived = XFALSE;
	bIsPlayEndOfFileReceived = XFALSE;


	printf(" DeinitPlayStart  PlayTestCaseIndex %d \n ",PlayTestCaseIndex);
	

	if(PlayTestCaseIndex == 2)
		Play_SetIsPlaybackDisabled(XFALSE);

	if(PlayTestCaseIndex == 3){
		info.enabled_type = XPVR_ENABLED_TYPE_RECORD_PLAY;

		info.enable_reason = E_XREC_ERR_REASON_OK;

		XPVR_SetEnabled(XTRUE, &info);



	}
	/* Reset the current RCM scenario to default values*/
	PlayTestCaseIndex = 0;
	return 0;
}


PUBFUNC void PVR_TESTS_Miscellaneous(void)
{

	XCONNECTION pXcon;
	XSTATUS stat = X_OK;
	XPVR_XCON_INFO pXcon_info;
	XPVR_PROGRAM_INFO pProg_info;
	XCONNECTION pConnections[10];
	XLOCATOR	play_dest;
	int pNum_items_found;
	MW_STREAM_COMPONENT_REF pComponent_ref;
	XBOOL pIs_present =XFALSE;
	MW_STREAM_COMPONENT_DATA pComponent_data;
	XPROGRAM_ID pProg_id;

	/*play_dest.locator_type	   = XLOCATOR_TYPE_DECODER;*/
	play_dest.type.decoder.tag = XLOCATOR_TYPE_DECODER;
	play_dest.type.decoder.decoder_id = 0;

	printf(" PVR_TESTS_Miscellaneous  entry play xcon %d  \n",play_xcon);

	

	if(stat == X_OK)
		stat = XPVR_GetXconnInfo(play_xcon,&pXcon_info);

	printf("PVR_TESTS_Miscellaneous xcon info conn_id %d  xcon type %d  prog_id %d  stat %d \n",pXcon_info.conn_id,pXcon_info.xcon_type,pXcon_info.prog_id,stat);

	CU_ASSERT(stat == XSTATUS_OK && pXcon_info.xcon_type == XPVR_XCON_TYPE_PLAY);

	if(stat == X_OK)
		stat = XPVR_GetProgramInfo (pXcon_info.prog_id,&pProg_info);
	printf("1: PVR_TESTS_Miscellaneous   num of xcon %d xcon is %d \n",pProg_info.num_play_xcons,pProg_info.play_xcon[0]);

	CU_ASSERT(stat == XSTATUS_OK && pProg_info.play_xcon[0] == play_xcon );

	if(stat == X_OK)
		stat = XPVR_FindXconnByDest(&play_dest,&pNum_items_found,pConnections);

	printf("2: PVR_TESTS_Miscellaneous   num of xcon %d xcon is %d \n",pNum_items_found,pConnections[0]);

	CU_ASSERT(stat == XSTATUS_OK && pConnections[0] == play_xcon );

	pComponent_ref.stream_type = MW_XSTREAM_VIDEO_T;
	pComponent_ref.stream_type = 0;/*simply set a value*/

	if(stat == X_OK)
		stat = XPVR_QueryStreamComponent (play_xcon,&pComponent_ref,&pIs_present,&pComponent_data);/*This API call is of no much use*/
	CU_ASSERT(stat == XSTATUS_OK);

	if(stat == X_OK)
		stat = XPVR_GetProgramId (play_xcon,&pProg_id );
	printf("prog_id is %d  \n",pProg_id);

	CU_ASSERT(stat == XSTATUS_OK && pProg_id == pXcon_info.prog_id);
	


}


PUBFUNC void PVR_TESTS_StopPlay(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_StopPlay)
	XSTATUS stat = X_OK;
	
	XSTATUS pbag_stat;
	PBAG_HANDLE			pbag_handle		= PBAG_HANDLE_ILLEGAL;
	PLAY_HANDLE			play_handle		= PLAY_HANDLE_ILLEGAL;  /* handle for the new playback object of the program */
	XPROGRAM_ID			prog_id			= 1;					/* XPROGRAM_ID_ILLEGAL=0 ? */  
	XLOCATOR			play_dest;
	XLONG				speed			= 1000;
	XPOSITION_OFFSET		origin			= XPOSITION_OFFSET_CURRENT;/*=2 XPOSITION_OFFSET_START=0*/
    	XLONG				position_in_ms		= XDURATION_NULL;
	XSTOP_MODE			stop_mode		= XSTOP_MODE_DEFAULT;
   	XCONNECTION			play_xcon		= XCONNECTION_INVALID;
	CTLG_PARTIAL_ENTRY		ctlg_entry;

	
	//PVR_TESTS_BasicInit();

	/*play_dest.locator_type	   = XLOCATOR_TYPE_DECODER;*/
	play_dest.type.decoder.tag = XLOCATOR_TYPE_DECODER;
	play_dest.type.decoder.decoder_id = 1;

	/* create progId=1 in catalog */
	ctlg_entry.prog_id	= 1;
	ctlg_entry.prog_handle	= 1;
	ctlg_entry.start_time	= 100;
	ctlg_entry.duration	= 10000;
	ctlg_entry.record_state = E_RECORD_STATE_SGT;
	ctlg_entry.temp		= XTRUE;
	
	/*stat = SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(&ctlg_entry);
	CU_ASSERT(stat == XSTATUS_OK);*/
    
	if (stat == X_OK) {
			pbag_stat = Play_Pbag_CreateFullPbag(
				&pbag_handle, speed, origin, position_in_ms,
				XFALSE, E_XLED_MODE_NORMAL, stop_mode);
			stat = pbag_stat;
		}

	CU_ASSERT(pbag_stat == XSTATUS_OK);
	
   	
	PVR_TESTS_SetCurrentScenario(E_PLAY_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_SYNC);
	if (stat == X_OK)
	{
 		stat = Play_Start (prog_id, &play_dest, pbag_handle, XFALSE, &play_handle);
	}
	CU_ASSERT(stat == XSTATUS_OK);
	
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);

	if (stat == X_OK)
	{
 		stat = Play_Stop (play_handle);
	}
	CU_ASSERT(stat == XSTATUS_OK);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*3);

	
	
	PVR_TESTS_SetCurrentScenario(E_PLAY_CONN_SYNC_RUN_SYNC_STOP_ASYNC_FREE_SYNC);
	play_dest.type.decoder.decoder_id = 2;
	if (stat == X_OK)
	{
 		stat = Play_Start (prog_id, &play_dest, pbag_handle, XFALSE, &play_handle);
	}
	CU_ASSERT(stat == XSTATUS_OK);
	
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);

	if (stat == X_OK)
	{
 		stat = Play_Stop (play_handle);
	}
	CU_ASSERT(stat == XSTATUS_OK);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*3);

	
	
	PVR_TESTS_SetCurrentScenario(E_PLAY_CONN_SYNC_RUN_SYNC_STOP_SYNC_FREE_ASYNC);
	play_dest.type.decoder.decoder_id = 1;
	if (stat == X_OK)
	{
 		stat = Play_Start (prog_id, &play_dest, pbag_handle, XFALSE, &play_handle);
	}
	CU_ASSERT(stat == XSTATUS_OK);
	
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);

	if (stat == X_OK)
	{
 		stat = Play_Stop (play_handle);
	}
	CU_ASSERT(stat == XSTATUS_OK);

	if (pbag_stat == X_OK)
	{
			pbag_stat = Play_Pbag_Destroy(pbag_handle);
	}
	CU_ASSERT(pbag_stat == XSTATUS_OK);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*3);

	//PVR_TESTS_TermXPVR();

	
 }

 PUBFUNC void PVR_TESTS_PlayNotificationMW(void)
{
 	XDEBUG_DEFINE_FUNC(PVR_TESTS_PlayNotificationMW)
	XSTATUS stat = X_OK;
	
	XSTATUS pbag_stat;
	PBAG_HANDLE			pbag_handle		= PBAG_HANDLE_ILLEGAL;
	PLAY_HANDLE			play_handle		= PLAY_HANDLE_ILLEGAL;  /* handle for the new playback object of the program */
	XPROGRAM_ID			prog_id			= 1;					/* XPROGRAM_ID_ILLEGAL=0 ? */  
	XLOCATOR			play_dest;
	XLONG				speed			= 1000;
	XPOSITION_OFFSET		origin			= XPOSITION_OFFSET_CURRENT;/*=2 XPOSITION_OFFSET_START=0*/
    	XLONG				position_in_ms		= XDURATION_NULL;
	XSTOP_MODE			stop_mode		= XSTOP_MODE_DEFAULT;
    	XCONNECTION			play_xcon		= XCONNECTION_INVALID;
	CTLG_PARTIAL_ENTRY		ctlg_entry;

	
	//PVR_TESTS_BasicInit();

	/*play_dest.locator_type	   = XLOCATOR_TYPE_DECODER;*/
	play_dest.type.decoder.tag = XLOCATOR_TYPE_DECODER;
	play_dest.type.decoder.decoder_id = 3;

	/* create progId=1 in catalog */
	ctlg_entry.prog_id	= 1;
	ctlg_entry.prog_handle	= 1;
	ctlg_entry.start_time	= 100;
	ctlg_entry.duration	= 10000;
	ctlg_entry.record_state = E_RECORD_STATE_SGT;
	ctlg_entry.temp		= XTRUE;
	
	/*stat = SQLITE_XCATALOG_SIM_SetPartialRecordedEntry(&ctlg_entry);
	CU_ASSERT(stat == XSTATUS_OK);*/
    
	if (stat == X_OK) {
			pbag_stat = Play_Pbag_CreateFullPbag(
				&pbag_handle, speed, origin, position_in_ms,
				XFALSE, E_XLED_MODE_NORMAL, stop_mode);
			stat = pbag_stat;
		}

	CU_ASSERT(pbag_stat == XSTATUS_OK);
	
	
	
	PVR_TESTS_SetCurrentScenario(E_PLAY_CONN_SYNC_RUN_SYNC_EOF_STOP);
	if (stat == X_OK)
	{
 		stat = Play_Start (prog_id, &play_dest, pbag_handle, XFALSE, &play_handle);
	}
	CU_ASSERT(stat == XSTATUS_OK);
	
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*5);

	if (stat == X_OK)
	{
 		stat = PVR_TESTS_PlaySendEOF(play_handle);
	}
	CU_ASSERT(stat == XSTATUS_OK);
	if (pbag_stat == X_OK)
	{
			pbag_stat = Play_Pbag_Destroy(pbag_handle);
	}
	CU_ASSERT(pbag_stat == XSTATUS_OK);

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*3);

	//PVR_TESTS_TermXPVR();

	
 }





 
/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

PRVFUNC XSTATUS PVR_TESTS_PlaySendBOF(void)
{
	XSTATUS stat;
	stat = X48_CONN_Notify_Eof(play_xcon,XEOF_POSITION_BEGIN);
	return stat;
}

PRVFUNC XSTATUS PVR_TESTS_PlaySendEOF(void)
{
	XSTATUS stat;
	stat = X48_CONN_Notify_Eof(play_xcon,XEOF_POSITION_END);
	return stat;
}

PRVFUNC XSTATUS PVR_TESTS_MRDVR_PlaySendEOB(void)
{
	
	XSTATUS stat;
	stat = X48_CONN_Notify_Eof(play_xcon,XEOF_POSITION_NETWORK_TIMEOUT);
	return stat;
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


