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
#include "live.h"
#include "live_pbag.h"
/* xutils include files */
#include "fsm.h"
#include "alarm.h"
/* test utilities include files */
#include "CUnit.h"
#include "gms_common.h"
#include "xpvr_test_common.h"
#include "xpvr_test_xconn_db.h"
#include "xpvr_test_mw_simulation.h"
#include "xpvr_test_description.h"
#include "xpvr_test_live_tests.h"
#include "testDB.h"

XCONNECTION  Live_XConn;

unsigned int LiveTestCaseIndex = 0;


/*****************************************************************************\
  \Definitions
\*****************************************************************************/

XDEBUG_DEFINE_FILE(__FILE__,PVR_TESTS)

#define	XLOCATOR_TAG_LIVE_XSI 3

/*****************************************************************************\
  \Variables
\*****************************************************************************/

/*Reports the "input" parameter in internal msgs of the "live" module. 
  Used to create different scenarios for stop test (stop at different states of 
  the live fsm. 
  Updated in PVR_TESTS_XTV_ReceiveMessage through the API function PVR_TESTS_SetInternalLiveInput */  
static XUSHORT LiveInternalInput;	
XBOOL bIsLiveStartedReceived = XFALSE;
XBOOL bIsLiveStoppedReceived = XFALSE;
/* Viasat OTT */
XBOOL bIsLiveOffsetChangeReceived = XFALSE;
XBOOL bIsLiveSpeedChangeReceived = XFALSE;
XBOOL isHttpFrontend = XFALSE;

/* Unified Player */

XBOOL bIsLiveStoppedReceivedinXclient = XFALSE;
XBOOL bIsLiveWarnReceivedinXclient = XFALSE;

/* Fast channel Zap */
XBOOL STB_in_Live_Mode = XFALSE;

static XLOCATOR xglobalDec;
static XLOCATOR xglobalSrc ;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

PRVFUNC XSTATUS XUshortToTwoBytes(_out_ XUCHAR  *bts, _in_  XUSHORT val);


PRVFUNC void XInitEnterModeCallback	(_in_	XSYSTEM_MODE_BITMASK 	required_mode,
					 _in_	XSTATUS			mode_status,
					 _in_	XULONG 			compTag);

//PUBFUNC XSTATUS PVR_TESTS_LIVE_InitDependentModules(void);

PUBFUNC void PVR_TESTS_InitPVR (void);

PUBFUNC void PVR_TESTS_InitLive(void);


PUBFUNC void PVR_TESTS_LIVE_StartLive (void);

PUBFUNC void PVR_TESTS_LIVE_StartLiveEx(void);


/* Viasat OTT Start */ 

PUBFUNC void PVR_TESTS_LIVE_SetPosition (void); 

PUBFUNC void PVR_TESTS_LIVE_SetSpeed (void); 

PUBFUNC void PVR_TESTS_LIVE_NotRunning_SetPosition (void);

PUBFUNC void PVR_TESTS_LIVE_NotRunning_SetSpeed (void);

PUBFUNC void PVR_TESTS_LIVE_InvalidXconn_SetPosition (void);

PUBFUNC void PVR_TESTS_LIVE_InvalidXconn_SetSpeed (void);
/* Viasat OTT End */ 

PUBFUNC void PVR_TESTS_LIVE_StopLive (void);

PUBFUNC void PVR_TESTS_LIVE_EnsureLiveStarted (void);

PUBFUNC void PVR_TESTS_LiveConfigUpdate (void);


PUBFUNC void PVR_TESTS_LIVE_EnsureLiveStopped (void);

/* Viasat OTT Start */ 
PUBFUNC void PVR_TESTS_SetPosition_EnsurePositionSet(void);

PUBFUNC void PVR_TESTS_SetSpeed_EnsureSpeedSet(void);

/* Viasat OTT End */ 

PUBFUNC void PVR_TESTS_TerminatePVR(void);

PUBFUNC void PVR_TESTS_LIVE_TerminateDependentModules(void);

//PUBFUNC XSTATUS PVR_TESTS_LIVE_RCMRetry(void);

PUBFUNC int PVR_TESTS_SetLiveTestScenario(void);


/* Viasat OTT Start */ 
PUBFUNC int PVR_TESTS_SetPosnSpeedTestSyncScenario(void);

PUBFUNC int PVR_TESTS_SetPosnSpeedTestAsyncScenario(void);

PUBFUNC int PVR_TESTS_SetPosnSpeedTestInvalidFrontendScenario(void);
/* Viasat OTT End */

/* unified player start*/
PUBFUNC int PVR_TESTS_SetLiveSetPositionSync_LiveGetPositionScenario (void);

PUBFUNC int PVR_TESTS_SetLiveSetPositionAsync_LiveGetPositionScenario (void);

PUBFUNC int PVR_TESTS_SetLiveSetSpeedSync_LiveGetSpeedScenario (void);

PUBFUNC int PVR_TESTS_SetLiveSetSpeedAsync_LiveGetSpeedScenario (void);

PUBFUNC int PVR_TESTS_SetLiveGetSpeed_Wo_SettingScenario (void);

PUBFUNC int PVR_TESTS_SetLivePositionPollingScenario (void);

PUBFUNC int PVR_TESTS_SetIPLiveConnectReturnErrorScenario (void);

PUBFUNC int PVR_TESTS_SetIPLiveConnectConnectionRefusedErrorScenario (void);

PUBFUNC int PVR_TESTS_SeIPLiveWithSpeedAndPositionAsIllegalScenario (void);

PUBFUNC int PVR_TESTS_SeIPLiveWOSpeedAndPositionScenario (void);

PUBFUNC int PVR_TESTS_SeIPLiveWithSpeedAndPositionScenario (void);

PUBFUNC void PVR_TESTS_LIVE_GetPosition (void);

PUBFUNC void PVR_TESTS_LIVE_GetSpeed (void);

PUBFUNC void PVR_TESTS_LIVE_GetSpeed_WoSetting (void);

PUBFUNC void PVR_TESTS_LIVE_GetPosition_WoSetting (void);

PUBFUNC void PVR_TESTS_LIVE_DelayForPositionPolling (void);

PUBFUNC void PVR_TESTS_LIVE_SendRun(void);

PUBFUNC void PVR_TESTS_LIVE_EnsureLiveStoppedReceived(void);

PUBFUNC void PVR_TESTS_LIVE_EnsureLiveWarnReceived(void);

PUBFUNC void PVR_TESTS_LIVE_EnsureLiveStop_or_Warn_Received(void);

PUBFUNC void PVR_TESTS_ClearSpeedSet_n_OfFsetSet_Flag(void);

PUBFUNC void PVR_TESTS_SetPosition_EnsurePositionNotSet(void);

PUBFUNC void PVR_TESTS_SetSpeed_EnsureSpeedNotSet(void);

PUBFUNC void PVR_TESTS_LiveInfoPBag (void);


/* unified player end */


/* Fast channel Zap */

PUBFUNC void PVR_TESTS_LIVE_ChannelZap(void);

PUBFUNC int PVR_TESTS_SetChannelZapSelecAVSvcSyncScenario(void);

PUBFUNC int PVR_TESTS_SetChannelZapSelecAVSvcAsyncScenario(void);

PUBFUNC int PVR_TESTS_SetChannelZapSelecAVSvcErrSyncScenario(void);

PUBFUNC void PVR_TESTS_LIVE_ClearStartRcvdFlag(void);

PUBFUNC void PVR_TESTS_LIVE_ClearStopRcvdFlag(void);

PUBFUNC void PVR_TESTS_LIVE_EnsureXMWSelectAVServiceIsCalled(void);

PUBFUNC void PVR_TESTS_LIVE_EnsureXMWSelectAVServiceIsNotCalled(void);




/* Fast channel zap end */

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestArray_LiveStart_Success [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },	
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[6]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[7]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};
static CU_TestInfo TestArray_LiveStart_TunerFailure_NotSet [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },	
	{ "[4]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[5]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[6]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_LiveStart_TunerFailure_Incomplete [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },	
	{ "[4]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[5]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[6]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_LiveStart_Success_ForceTune [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR },	
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },	
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[6]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[7]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_LiveStart_NoTuner_DeferedTune [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },	
	{ "[4]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[5]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[6]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_LiveStart_UseSpecificTuner_NotSet [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },	
	{ "[5]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[6]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[7]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_LiveStart_UseSpecificTuner_Success [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },	
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[6]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[7]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};
	
static CU_TestInfo TestArray_LiveStart_SnatchStrategySimple [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR },	
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },	
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[6]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[7]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_LiveStart_ExclusiveStrategySimple [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR },	
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },	
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[6]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[7]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_LiveStart_Stop_Error [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },	
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[6]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[7]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};



static CU_TestInfo TestArray_LiveStart_Use_ConfigAPI [] = {
		{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
		{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
		{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },	
		{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
		{ "[5]Live Config Update", PVR_TESTS_LiveConfigUpdate },
		{ "[6]Stop live", PVR_TESTS_LIVE_StopLive },
		{ "[7]Terminate PVR", PVR_TESTS_TerminatePVR },
		{ "[8]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
		CU_TEST_INFO_NULL
	};



/* Viasat OTT */
static CU_TestInfo TestArray_LiveSetPosition_Success [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Set Position", PVR_TESTS_LIVE_SetPosition },
	{ "[6]Ensure Position is set", PVR_TESTS_SetPosition_EnsurePositionSet },
	{ "[7]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[8]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[9]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};
/* Viasat OTT */
static CU_TestInfo TestArray_LiveSetSpeed_Success [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Set Speed", PVR_TESTS_LIVE_SetSpeed },	
	{ "[6]Ensure Speed is set", PVR_TESTS_SetSpeed_EnsureSpeedSet },
	{ "[7]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[8]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[9]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};
/* Viasat OTT */
static CU_TestInfo TestArray_LiveSetPosition_InvalidFrontend_Success [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Set Position", PVR_TESTS_LIVE_SetPosition },
	{ "[6]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[7]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[8]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};
/* Viasat OTT */
static CU_TestInfo TestArray_LiveSetSpeed_InvalidFrontend_Success [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Set Speed", PVR_TESTS_LIVE_SetSpeed },	
	{ "[6]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[7]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[8]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};
/* Viasat OTT */
static CU_TestInfo TestArray_LiveSetPosition_ConnNotRunning_Success [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[6]Ensure warn received", PVR_TESTS_LIVE_EnsureLiveStoppedReceived },
	{ "[7]Set Position", PVR_TESTS_LIVE_NotRunning_SetPosition },
	{ "[8]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[9]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};
/* Viasat OTT */
static CU_TestInfo TestArray_LiveSetSpeed_ConnNotRunning_Success [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[6]Ensure warn received", PVR_TESTS_LIVE_EnsureLiveStoppedReceived },	
	{ "[7]Set Speed", PVR_TESTS_LIVE_NotRunning_SetSpeed },
	{ "[8]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[9]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};
/* Viasat OTT */
static CU_TestInfo TestArray_LiveSetPosition_InvalidXconn_Success [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Set Position", PVR_TESTS_LIVE_InvalidXconn_SetPosition },
	{ "[6]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[7]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[8]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};
/* Viasat OTT */
static CU_TestInfo TestArray_LiveSetSpeed_InvalidXconn_Success [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Set Speed", PVR_TESTS_LIVE_InvalidXconn_SetSpeed },
	{ "[6]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[7]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[8]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

/* Unified player test cases */

static CU_TestInfo TestArray_LiveSetSpeed_LiveGetSpeed [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Set Speed", PVR_TESTS_LIVE_SetSpeed },	
	{ "[6]Ensure Speed is set", PVR_TESTS_SetSpeed_EnsureSpeedSet },
	{ "[7]Get Speed",PVR_TESTS_LIVE_GetSpeed },
	{ "[8]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[9]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[10]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_LiveSetPosition_LiveGetPosition [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Set Position", PVR_TESTS_LIVE_SetPosition },
	{ "[6]Ensure Position is set", PVR_TESTS_SetPosition_EnsurePositionSet },
	{ "[7]Get Position", PVR_TESTS_LIVE_GetPosition },	
	{ "[8]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[9]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[10]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_LiveGetSpeed_Wo_Setting [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLive },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Get Speed",PVR_TESTS_LIVE_GetSpeed_WoSetting }, /* this should give the speed as 1000*/
	{ "[6]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[7]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[8]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_LivePositionPolling [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLiveEx },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Delay for polling", PVR_TESTS_LIVE_DelayForPositionPolling },
	{ "[7]Get Position", PVR_TESTS_LIVE_GetPosition },	/* This shold give a valid position since we have delayed more than position polling timer duration*/ 
	{ "[8]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[9]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[10]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_IPLive_Connect_Return_Error [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLiveEx },
	{ "[4]Ensure live stop or warn recieved", PVR_TESTS_LIVE_EnsureLiveStop_or_Warn_Received },
	{ "[5]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[6]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[7]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_IPLive_StopError [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLiveEx },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[6]Ensure live stop or warn recieved", PVR_TESTS_LIVE_EnsureLiveStop_or_Warn_Received },
	{ "[7]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[8]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_IPLive_Warn_Suspend_Run_Resume [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLiveEx },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[6]Ensure live stop or warn recieved", PVR_TESTS_LIVE_EnsureLiveStop_or_Warn_Received },
	{ "[7]Receiving the underflow received",PVR_TESTS_LIVE_SendRun },
	{ "[8]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },	
	{ "[7]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[8]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_LiveStartEx_wo_speed_n_offset [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLiveEx },	
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Ensure Speed is not set", PVR_TESTS_SetSpeed_EnsureSpeedNotSet},	
	{ "[6]Ensure Position is not set", PVR_TESTS_SetPosition_EnsurePositionNotSet },
	{ "[7]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[8]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[9]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_IPLive_starEx_With_speed_n_offset_set_as_illegal [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLiveEx },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Ensure Speed is not set", PVR_TESTS_SetSpeed_EnsureSpeedNotSet},
	{ "[6]Ensure Position is not set", PVR_TESTS_SetPosition_EnsurePositionNotSet },
	{ "[6]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[7]Ensure live stop or warn recieved", PVR_TESTS_LIVE_EnsureLiveStoppedReceived },
	{ "[10]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[10]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_IPLive_starEx_Wo_speed_n_offset [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLiveEx },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Ensure Speed is not set", PVR_TESTS_SetSpeed_EnsureSpeedNotSet},
	{ "[6]Ensure Position is not set", PVR_TESTS_SetPosition_EnsurePositionNotSet },
	{ "[7]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[8]Ensure live stop or warn recieved", PVR_TESTS_LIVE_EnsureLiveStoppedReceived },
	{ "[9]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[10]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_IPLive_starEx_With_speed_n_offset [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitPVR }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLiveEx },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Ensure Position is set", PVR_TESTS_SetPosition_EnsurePositionSet },
	{ "[6]Ensure Speed is set", PVR_TESTS_SetSpeed_EnsureSpeedSet},
	{ "[7]Ensure Speed is set", PVR_TESTS_ClearSpeedSet_n_OfFsetSet_Flag},
	{ "[8]Set Speed", PVR_TESTS_LIVE_SetSpeed },	
	{ "[9]Ensure Speed is set", PVR_TESTS_SetSpeed_EnsureSpeedSet },
	{ "[10]Set Position", PVR_TESTS_LIVE_SetPosition },
	{ "[11]Ensure Position is set", PVR_TESTS_SetPosition_EnsurePositionSet },
	{ "[12]Get Speed",PVR_TESTS_LIVE_GetSpeed },	
	{ "[13]Get Position", PVR_TESTS_LIVE_GetPosition },
	{ "[14]Get Live Info Bag",PVR_TESTS_LiveInfoPBag},
	{ "[15]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[16]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[17]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

/* Fast channel zap */
static CU_TestInfo TestArray_ChannelZapSucess [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitLive }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLiveEx },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Ensure XMW_Select_AV_Svc is not called ", PVR_TESTS_LIVE_EnsureXMWSelectAVServiceIsNotCalled},
	{ "[6]Zap the channel", PVR_TESTS_LIVE_ChannelZap },
	{ "[7]Ensure Secondlive Started", PVR_TESTS_LIVE_EnsureLiveStarted},
	{ "[8]Ensure XMW_Select_AV_Svc called ", PVR_TESTS_LIVE_EnsureXMWSelectAVServiceIsCalled},
	{ "[9]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[10]Ensure Live is stopped", PVR_TESTS_LIVE_EnsureLiveStoppedReceived },
	{ "[11]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[12]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

static CU_TestInfo TestArray_ChannelZapSelectAVError [] = {
	{ "[1]Initialize dependent modules", PVR_TESTS_LIVE_InitDependentModules },
	{ "[2]Initialize PVR", PVR_TESTS_InitLive }, 
	{ "[3]Start Live", PVR_TESTS_LIVE_StartLiveEx },
	{ "[4]Ensure live started", PVR_TESTS_LIVE_EnsureLiveStarted },
	{ "[5]Ensure XMW_Select_AV_Svc is not called ", PVR_TESTS_LIVE_EnsureXMWSelectAVServiceIsNotCalled},	
	{ "[6]Zap the channel", PVR_TESTS_LIVE_ChannelZap },
	{ "[7]Ensure live stop or warn recieved", PVR_TESTS_LIVE_EnsureLiveStop_or_Warn_Received },
	{ "[8]Ensure XMW_Select_AV_Svc called ", PVR_TESTS_LIVE_EnsureXMWSelectAVServiceIsCalled},
	{ "[9]Stop live", PVR_TESTS_LIVE_StopLive },
	{ "[10]Ensure Live is stopped", PVR_TESTS_LIVE_EnsureLiveStoppedReceived },
	{ "[11]Terminate PVR", PVR_TESTS_TerminatePVR },
	{ "[12]Terminate dependent modules", PVR_TESTS_LIVE_TerminateDependentModules },
	CU_TEST_INFO_NULL
};

enum 
{
	LIVE_START_TC_SUCCESS ,
	LIVE_START_TC_TUNER_FAILURE_NOT_SET ,
	LIVE_START_TC_TUNER_FAILURE_INCOMPLETE ,
	LIVE_START_TC_SUCCESS_FORCE_TUNE ,
	LIVE_START_TC_NO_TUNER_DEFERD_TUNE ,
	LIVE_START_TC_USE_SPECIFIC_TUNER_NOT_SET,
	LIVE_START_TC_USE_SPECIFIC_TUNER_SUCCESS,
	LIVE_START_TC_SNATCH_SIMPLE,
	LIVE_START_TC_EXCLUSIVE_SIMPLE,
	LIVE_START_TC_STOP_TUNE_FAIL,
	LIVE_START_TC_STOP_SERVICE_FAIL,
	LIVE_START_TC_STOP_SERVICE_NOT_AVAILABLE,
	LIVE_START_TC_STOP_PROGRAM_FAIL,
	LIVE_START_TC_STOP_STREAM_FAIL,
	LIVE_START_TC_STOP_SIGNAL_LOSS,
	LIVE_START_TC_CONFIG_LIVE_VIEW,
	LIVE_SET_POSITION_SYNC_TC,
	LIVE_SET_POSITION_ASYNC_TC,
	LIVE_SET_SPEED_SYNC_TC,
	LIVE_SET_SPEED_ASYNC_TC,
	LIVE_SET_POSITION_INVALID_FRONTEND_TC,
	LIVE_SET_SPPED_INVALID_FRONTEND_TC,
	LIVE_SET_POSITION_CON_NOT_RUNNING_TC,
	LIVE_SET_SPEED_CON_NOT_RUNNING_TC,
	LIVE_SET_POSITION_INVALID_XCON_TC,
	LIVE_SET_SPEED_INVALID_XCON_TC,
	LIVE_SET_SPEED_SYNC_GET_SPEED_TC,
	LIVE_SET_SPEED_ASYNC_GET_SPEED_TC,
	LIVE_SET_POSITION_SYNC_GET_POSITION_TC,
	LIVE_SET_POSITION_ASYNC_GET_POSITION_TC,
	LIVE_GET_SPEED_WO_SETTING_TC,
	LIVE_POSITION_POLLING_TC,
	IP_LIVE_CONNECT_RETURN_ERROR_TC,
	IP_LIVE_STOP_CON_REFUSED_ERROR_TC,
	IP_LIVE_WARN_UNDERFLOW_RUN_UNDERFLOW_RECOVERD_TC,
	LIVE_START_WITH_START_EX_WITHOUT_SPEED_N_OFFSET,
	IP_LIVE_START_WITH_START_EX_WITHOUT_SPEED_N_OFFSET_AS_ILLEGAL,
	IP_LIVE_START_WITH_START_EX_WITHOUT_SPEED_N_OFFSET,
	IP_LIVE_START_WITH_START_EX_WITH_SPEED_N_OFFSET,
	/* Fast channel zap */
	LIVE_CHANNEL_ZAP_IN_LIVE_MODE_SYNC_SUCCESS,
	LIVE_CHANNEL_ZAP_IN_LIVE_MODE_ASYNC_SUCCESS,
	LIVE_CHANNEL_ZAP_IN_LIVE_MODE_SYNC_ERR,
	LIVE_LAST_TC,
};


static CU_SuiteInfo SuitesArray[] = {	
	{ LiveStart_Test_case_Success, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_Success}, /*LIVE_START_TC_SUCCESS*/
    	{ LiveStart_Test_case_TunerFailure_NotSet, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_TunerFailure_NotSet},/*LIVE_START_TC_TUNER_FAILURE_NOT_SET*/
	{ LiveStart_Test_case_TunerFailure_Incomplete, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_TunerFailure_Incomplete},/*LIVE_START_TC_TUNER_FAILURE_INCOMPLETE*/
	{ LiveStart_Test_case_Success_ForceTune, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_Success_ForceTune},/*LIVE_START_TC_SUCCESS_FORCE_TUNE*/
	{ LiveStart_Test_case_NoTuner_DeferedTune, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_NoTuner_DeferedTune},/*LIVE_START_TC_NO_TUNER_DEFERD_TUNE*/
	{ LiveStart_Test_case_UseSpecificTuner_NotSet, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_UseSpecificTuner_NotSet},/*LIVE_START_TC_USE_SPECIFIC_TUNER_NOT_SET*/
	{ LiveStart_Test_case_UseSpecificTuner_Success, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_UseSpecificTuner_Success},/*LIVE_START_TC_USE_SPECIFIC_TUNER_SUCCESS*/
	{ LiveStart_Test_case_Snatch_Simple, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_SnatchStrategySimple},/*LIVE_START_TC_SNATCH_SIMPLE*/
	{ LiveStart_Test_case_Exclusive_Simple, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_ExclusiveStrategySimple},/*LIVE_START_TC_EXCLUSIVE_SIMPLE*/
	{ LiveStart_Test_case_Stop_TuneFail, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_Stop_Error},/*LIVE_START_TC_STOP_TUNE_FAIL*/
	{ LiveStart_Test_case_Stop_ServiceFail, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_Stop_Error},/*LIVE_START_TC_STOP_SERVICE_FAIL*/
	{ LiveStart_Test_case_Stop_ServiceNotAvailable, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_Stop_Error},/*LIVE_START_TC_STOP_SERVICE_NOT_AVAILABLE*/
	{ LiveStart_Test_case_Stop_ProgramFail, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_Stop_Error},/*LIVE_START_TC_STOP_PROGRAM_FAIL*/
	{ LiveStart_Test_case_Stop_StreamFail, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_Stop_Error},/*LIVE_START_TC_STOP_STREAM_FAIL*/
	{ LiveStart_Test_case_Stop_SignalLoss, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_Stop_Error},/*LIVE_START_TC_STOP_SIGNAL_LOSS*/
	{ LiveStart_Test_case_Config_live_viewing, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStart_Use_ConfigAPI},/*LIVE_START_TC_CONFIG_LIVE_VIEW*/
	CU_SUITE_INFO_NULL
};

static CU_SuiteInfo SuitesArray_SetPosition_Speed[] = {
/* Viasat OTT */ 
{ LiveSetPosition_Sync_Test_case, PVR_TESTS_SetPosnSpeedTestSyncScenario, XPVR_TEST_NULL, TestArray_LiveSetPosition_Success},/*LIVE_SET_POSITION_SYNC_TC*/
    { LiveSetPosition_Async_Test_case, PVR_TESTS_SetPosnSpeedTestAsyncScenario, XPVR_TEST_NULL, TestArray_LiveSetPosition_Success},/*LIVE_SET_POSITION_ASYNC_TC*/
    { LiveSetSpeed_Sync_Test_case, PVR_TESTS_SetPosnSpeedTestSyncScenario, XPVR_TEST_NULL, TestArray_LiveSetSpeed_Success},/*LIVE_SET_SPEED_SYNC_TC*/
    { LiveSetSpeed_Async_Test_case, PVR_TESTS_SetPosnSpeedTestAsyncScenario, XPVR_TEST_NULL, TestArray_LiveSetSpeed_Success},/*LIVE_SET_SPEED_ASYNC_TC*/
    { LiveSetPosition_Invalid_Frontend_Test_case, PVR_TESTS_SetPosnSpeedTestInvalidFrontendScenario, XPVR_TEST_NULL, TestArray_LiveSetPosition_InvalidFrontend_Success},/*LIVE_SET_POSITION_INVALID_FRONTEND_TC*/
    { LiveSetSpeed_Invalid_Frontend_Test_case, PVR_TESTS_SetPosnSpeedTestInvalidFrontendScenario, XPVR_TEST_NULL, TestArray_LiveSetSpeed_InvalidFrontend_Success},/*LIVE_SET_SPPED_INVALID_FRONTEND_TC*/
    { LiveSetPosition_ConnNotRunning_Test_Case, PVR_TESTS_SetPosnSpeedTestSyncScenario, XPVR_TEST_NULL, TestArray_LiveSetPosition_ConnNotRunning_Success},/*LIVE_SET_POSITION_CON_NOT_RUNNING_TC*/
    { LiveSetSpeed_ConnNotRunning_Test_Case, PVR_TESTS_SetPosnSpeedTestSyncScenario, XPVR_TEST_NULL, TestArray_LiveSetSpeed_ConnNotRunning_Success},/*LIVE_SET_SPEED_CON_NOT_RUNNING_TC*/
    { LiveSetPosition_InvalidXconn_Test_Case, PVR_TESTS_SetPosnSpeedTestSyncScenario, XPVR_TEST_NULL, TestArray_LiveSetPosition_InvalidXconn_Success},/*LIVE_SET_POSITION_INVALID_XCON_TC*/
    { LiveSetSpeed_InvalidXconn_Test_Case, PVR_TESTS_SetPosnSpeedTestSyncScenario, XPVR_TEST_NULL, TestArray_LiveSetSpeed_InvalidXconn_Success},/*LIVE_SET_SPEED_INVALID_XCON_TC*/
      /* unified player */
	{ LiveSetSpeed_Sync_LiveGetSpeed_Test_Case, PVR_TESTS_SetLiveSetSpeedSync_LiveGetSpeedScenario, XPVR_TEST_NULL, TestArray_LiveSetSpeed_LiveGetSpeed},/*LIVE_SET_SPEED_SYNC_GET_SPEED_TC*/
	{ LiveSetSpeed_Async_LiveGetSpeed_Test_Case, PVR_TESTS_SetLiveSetSpeedAsync_LiveGetSpeedScenario, XPVR_TEST_NULL, TestArray_LiveSetSpeed_LiveGetSpeed},/*LIVE_SET_SPEED_ASYNC_GET_SPEED_TC*/
    { LiveSetPosition_Sync_LiveGetPosition_Test_Case, PVR_TESTS_SetLiveSetPositionSync_LiveGetPositionScenario, XPVR_TEST_NULL, TestArray_LiveSetPosition_LiveGetPosition},/*LIVE_SET_POSITION_SYNC_GET_POSITION_TC*/
	{ LiveSetPosition_Async_LiveGetPosition_Test_Case, PVR_TESTS_SetLiveSetPositionAsync_LiveGetPositionScenario, XPVR_TEST_NULL, TestArray_LiveSetPosition_LiveGetPosition},/*LIVE_SET_POSITION_ASYNC_GET_POSITION_TC*/    
    { LiveGetSpeed_Wo_Setting_Test_Case, PVR_TESTS_SetLiveGetSpeed_Wo_SettingScenario, XPVR_TEST_NULL, TestArray_LiveGetSpeed_Wo_Setting},/*LIVE_GET_SPEED_WO_SETTING_TC*/
	{ LivePositionPolling_Test_Case, PVR_TESTS_SetLivePositionPollingScenario, XPVR_TEST_NULL, TestArray_LivePositionPolling},/*LIVE_POSITION_POLLING_TC*/	  
	{ IPLive_Connect_Return_Error_Test_Case, PVR_TESTS_SetIPLiveConnectReturnErrorScenario, XPVR_TEST_NULL, TestArray_IPLive_Connect_Return_Error},	/*IP_LIVE_CONNECT_RETURN_ERROR_TC*/  
{ IPLive_Stop_ConnectionRefused_Error_Test_Case, PVR_TESTS_SetIPLiveConnectConnectionRefusedErrorScenario, XPVR_TEST_NULL, TestArray_IPLive_StopError},/*IP_LIVE_STOP_CON_REFUSED_ERROR_TC*/	  
{ IPLive_Warn_Underflow_Run_under_flow_recovered_Test_Case, PVR_TESTS_SetIPLiveConnectConnectionRefusedErrorScenario, XPVR_TEST_NULL, TestArray_IPLive_Warn_Suspend_Run_Resume},/*IP_LIVE_WARN_UNDERFLOW_RUN_UNDERFLOW_RECOVERD_TC*/ 	
    { LiveStartEx_Wo_speed_n_offset_Test_case, PVR_TESTS_SetLiveTestScenario, XPVR_TEST_NULL, TestArray_LiveStartEx_wo_speed_n_offset}, /*LIVE_START_WITH_START_EX_WITHOUT_SPEED_N_OFFSET*/
    { IPLiveStartEx_With_speed_n_offset_as_illegal_Test_case, PVR_TESTS_SeIPLiveWithSpeedAndPositionAsIllegalScenario, XPVR_TEST_NULL, TestArray_IPLive_starEx_With_speed_n_offset_set_as_illegal},/*IP_LIVE_START_WITH_START_EX_WITHOUT_SPEED_N_OFFSET_AS_ILLEGAL*/
    { IPLiveStartEx_Wo_speed_n_offset_set_Test_case, PVR_TESTS_SeIPLiveWOSpeedAndPositionScenario, XPVR_TEST_NULL, TestArray_IPLive_starEx_Wo_speed_n_offset},/*IP_LIVE_START_WITH_START_EX_WITHOUT_SPEED_N_OFFSET*/
    { IPLiveStartEx_With_speed_n_offset_Test_case, PVR_TESTS_SeIPLiveWithSpeedAndPositionScenario, XPVR_TEST_NULL, TestArray_IPLive_starEx_With_speed_n_offset},/*IP_LIVE_START_WITH_START_EX_WITH_SPEED_N_OFFSET*/
	 /* Fast channel zap > To test this the feature has to be eanbled in xpvr_libraries.mk by adding
	      COMPONENT_CC_DEFINES += XTVSER_FEATURE_FAST_CHANNEL_ZAP */
    { LiveChannelZap_with_select_av_sync_Test_case, PVR_TESTS_SetChannelZapSelecAVSvcSyncScenario, XPVR_TEST_NULL, TestArray_ChannelZapSucess},/*LIVE_CHANNEL_ZAP_IN_LIVE_MODE_SYNC_SUCCESS*/
    { LiveChannelZap_with_select_av_async_Test_case, PVR_TESTS_SetChannelZapSelecAVSvcAsyncScenario, XPVR_TEST_NULL, TestArray_ChannelZapSucess},/*LIVE_CHANNEL_ZAP_IN_LIVE_MODE_ASYNC_SUCCESS*/
    { LiveChannelZap_with_select_av_err_sync_Test_case, PVR_TESTS_SetChannelZapSelecAVSvcErrSyncScenario, XPVR_TEST_NULL, TestArray_ChannelZapSelectAVError},/*LIVE_CHANNEL_ZAP_IN_LIVE_MODE_SYNC_ERR*/

	CU_SUITE_INFO_NULL
};



/*****************************************************************************\
  \Variables
\*****************************************************************************/

LIVE_HANDLE live_handle=LIVE_HANDLE_ILLEGAL;

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

PUBFUNC void XPVR_TEST_AddSuite_Live(void)
{
	CU_register_suites(SuitesArray); 
	CU_register_suites(SuitesArray_SetPosition_Speed);
}


/*===========================================================================*/
PUBFUNC void PVR_TESTS_SetInternalLiveInput(XUSHORT new_input)
{
}

/*===========================================================================*/
PUBFUNC void PVR_TESTS_GetInternalLiveInput(XUSHORT current_input)
{
}

/*===========================================================================*/

PUBFUNC int PVR_TESTS_SetLiveTestScenario (void)
{
	
	if(LiveTestCaseIndex == LIVE_START_TC_NO_TUNER_DEFERD_TUNE)
	{
		PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_PENDING);
	}
	else
	{
		PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	}
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_SYNC);
	return 0;
}


PUBFUNC int PVR_TESTS_SetPosnSpeedTestSyncScenario (void)
{
	
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	isHttpFrontend = XTRUE;
	return 0;
}

PUBFUNC int PVR_TESTS_SetPosnSpeedTestAsyncScenario (void)
{
	
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED);
	isHttpFrontend = XTRUE;
	return 0;
}

PUBFUNC int PVR_TESTS_SetPosnSpeedTestInvalidFrontendScenario(void)
{
	
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	isHttpFrontend = XFALSE;
	return 0;
}

/* unified player */
PUBFUNC int PVR_TESTS_SetLiveSetSpeedSync_LiveGetSpeedScenario (void)
{
	
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	isHttpFrontend = XTRUE;
	return 0;
}

PUBFUNC int PVR_TESTS_SetLiveSetSpeedAsync_LiveGetSpeedScenario (void)
{

	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED);
	isHttpFrontend = XTRUE;
	return 0;
}


PUBFUNC int PVR_TESTS_SetLiveSetPositionSync_LiveGetPositionScenario (void)
{
	
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	isHttpFrontend = XTRUE;
	return 0;
}

PUBFUNC int PVR_TESTS_SetLiveSetPositionAsync_LiveGetPositionScenario (void)
{
	
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED);
	isHttpFrontend = XTRUE;
	return 0;
}

PUBFUNC int PVR_TESTS_SetLiveGetSpeed_Wo_SettingScenario (void)
{
	
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	isHttpFrontend = XTRUE;
	return 0;
}

PUBFUNC int PVR_TESTS_SetLivePositionPollingScenario (void)
{
	
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	/* if the set spped and set position is async the unified player assumes the run is aslo async*/ 
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_ASYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED);
	isHttpFrontend = XTRUE;
	return 0;
}

PUBFUNC int PVR_TESTS_SetIPLiveConnectReturnErrorScenario (void)
{
	
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_ASYNC_IP_ERROR_STOP_SYNC_FREE_SYNC);
	isHttpFrontend = XTRUE;
	return 0;
}

PUBFUNC int PVR_TESTS_SetIPLiveConnectConnectionRefusedErrorScenario (void)
{
	
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_SYNC_RUN_SYNC_SET_POS_SYNC_SET_SPEED);
	isHttpFrontend = XTRUE;
	return 0;
}

PUBFUNC int PVR_TESTS_SeIPLiveWithSpeedAndPositionAsIllegalScenario (void)
{

	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	/* if the set spped and set position is async the unified player assumes the run is aslo async*/ 
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_ASYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED);
	isHttpFrontend = XTRUE;
	return 0;
}

PUBFUNC int PVR_TESTS_SeIPLiveWOSpeedAndPositionScenario (void)
{

	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
		/* if the set spped and set position is async the unified player assumes the run is aslo async*/ 
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_ASYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED);
	isHttpFrontend = XTRUE;
	return 0;
}

PUBFUNC int PVR_TESTS_SeIPLiveWithSpeedAndPositionScenario (void)
{

	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	/* if the set spped and set position is async the unified player assumes the run is aslo async*/ 
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_ASYNC_RUN_ASYNC_SET_POS_ASYNC_SET_SPEED);
	isHttpFrontend = XTRUE;
	return 0;
}

PUBFUNC int PVR_TESTS_SetChannelZapSelecAVSvcSyncScenario(void)
{
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_ASYNC_RUN_ASYNC_SELECT_AV_SYNC);
	PVR_TESTS_MW_Set_XMWSelectAVServiceIsCalled(XFALSE);
	STB_in_Live_Mode = XTRUE;
	return 0;
}

PUBFUNC int PVR_TESTS_SetChannelZapSelecAVSvcAsyncScenario(void)
{
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_ASYNC_RUN_ASYNC_SELECT_AV_ASYNC);
	PVR_TESTS_MW_Set_XMWSelectAVServiceIsCalled(XFALSE);
	STB_in_Live_Mode = XTRUE;
	return 0;

}

PUBFUNC int PVR_TESTS_SetChannelZapSelecAVSvcErrSyncScenario(void)
{
	PVR_TESTS_SetRCMCurrentScenario(E_LIVE_CONN_SYNC_TUNER_ASSIGNED);
	PVR_TESTS_SetCurrentScenario(E_LIVE_CONN_ASYNC_RUN_ASYNC_SELECT_AV_ERR_SYNC);
	PVR_TESTS_MW_Set_XMWSelectAVServiceIsCalled(XFALSE);
	STB_in_Live_Mode = XTRUE;
	return 0;
}

PUBFUNC void PVR_TESTS_InitDependentModules(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_InitOtherComp)

	XSTATUS	status;
	XCATHANDLE cat_handle;

	bIsLiveStartedReceived = XFALSE;
	bIsLiveStoppedReceived = XFALSE;
	
	XDEBUG_Init();
	XDEBUG_Start();

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*0.5);
}

PUBFUNC void PVR_TESTS_InitPVR ( void )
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

PUBFUNC void PVR_TESTS_InitLive ( void )
{
	XSTATUS stat;
	stat = PVR_Init();
	CU_ASSERT(stat == XSTATUS_OK);
	stat = PVR_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_PREPARE, XInitEnterModeCallback, 2);
	CU_ASSERT(stat == XSTATUS_OK);
	stat = PVR_EnterMode(SYSTEM_MODE_LIVE_ONLY, E_XMODE_ACTION_RUN, XInitEnterModeCallback, 2);
	CU_ASSERT(stat == XSTATUS_OK);
 	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
}


PUBFUNC void PVR_TESTS_TerminatePVR ( void )
{
	XSTATUS stat;
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*4);
	stat = PVR_Term();
	CU_ASSERT (stat == XSTATUS_OK );
}

PUBFUNC void PVR_TESTS_LIVE_InitDependentModules(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_LIVE_InitOtherComp)

	XSTATUS	status;
	XCATHANDLE cat_handle;
   	static XBOOL IsFirstInit=XTRUE;
	bIsLiveStartedReceived = XFALSE;
	bIsLiveStoppedReceived = XFALSE;
	bIsLiveOffsetChangeReceived = XFALSE;
	bIsLiveSpeedChangeReceived = XFALSE;
	bIsLiveStoppedReceivedinXclient = XFALSE;
	bIsLiveWarnReceivedinXclient = XFALSE;

#if 0
	
	XDEBUG_Init();
	XDEBUG_Start();
	PVR_TESTS_MW_init();
	if (IsFirstInit == XTRUE)
	{	
			PVR_TESTS_RCM_init();
			IsFirstInit = XFALSE;
	}
	else 
	{
		  XDEBUG_ERROR_0( 0u,"\nPVR_TESTS not running MW_Init\n");
	}
	status = ALARM_Init();
	CU_ASSERT(status == XSTATUS_OK);
	SQLITE_XCATALOG_SIM_Init();
	XCATALOG_Open(&cat_handle, "XPVR_CAT_HANDLE");
	PVR_TESTS_CAT_SetHandle(cat_handle);	
	PVR_TESTS_InitXconnDb();

	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*0.5);
	return status;
	PVR_TESTS_MW_init();
#else

	XDEBUG_Init();
	XDEBUG_Start();
	if (IsFirstInit == XTRUE)
	{	
		PVR_TESTS_MW_init();
		PVR_TESTS_RCM_init();
		IsFirstInit = XFALSE;
	}
	else 
	{
		XDEBUG_ERROR_0( 0u,"\n PVR_TESTS not running MW_Init\n");
	}
	status = ALARM_Init();
	CU_ASSERT(status == XSTATUS_OK);
	SQLITE_XCATALOG_SIM_Init();
	XCATALOG_Open(&cat_handle, "XPVR_CAT_HANDLE");
	PVR_TESTS_CAT_SetHandle(cat_handle);	
	PVR_TESTS_InitXconnDb();
	X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*0.5);
	return status;

#endif

	
}


PUBFUNC void PVR_TESTS_LIVE_StopLive(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_LIVE_StopLive)
	XLOCATOR dest;
	XSTATUS stat = XSTATUS_ERROR;
	XCONN_STOP_RESULT stopResult;

	printf ( "\n 5 PVR_TESTS_LIVE_StopLive LiveTestCaseIndex %d \n",LiveTestCaseIndex );

	/* dest.locator_type	   = XLOCATOR_TYPE_DECODER;
    	dest.type.decoder.tag = XLOCATOR_TAG_DECODER;
	dest.type.decoder.decoder_id = 1;
	XPVR_StopLiveOnDestination(&dest); */

	PVR_TESTS_LIVE_ClearStopRcvdFlag();

	switch(LiveTestCaseIndex)
	{

		case LIVE_START_TC_CONFIG_LIVE_VIEW:
				stat = XPVR_StopLiveViewing(Live_XConn);
				CU_ASSERT(stat == XSTATUS_OK);
				break;
		case LIVE_START_TC_STOP_TUNE_FAIL:
			stopResult = XCONN_STOP_RESULT_WARN_TUNE_FAILED;
			stat = X48_CONN_Notify_Stopped(Live_XConn, stopResult);
			CU_ASSERT(stat == XSTATUS_OK);
			break;

		case LIVE_START_TC_STOP_SERVICE_FAIL:
			stopResult = XCONN_STOP_RESULT_WARN_SERVICE_FAILED;
			stat = X48_CONN_Notify_Stopped(Live_XConn, stopResult);
			CU_ASSERT(stat == XSTATUS_OK);
			break;

		case LIVE_START_TC_STOP_SERVICE_NOT_AVAILABLE:
			stopResult = XCONN_STOP_RESULT_WARN_SERVICE_NON_AVAILABLE;
			stat = X48_CONN_Notify_Stopped(Live_XConn, stopResult);
			CU_ASSERT(stat == XSTATUS_OK);
			break;

		case LIVE_START_TC_STOP_PROGRAM_FAIL:
			stopResult = XCONN_STOP_RESULT_WARN_PROGRAM_FAILED;
			stat = X48_CONN_Notify_Stopped(Live_XConn, stopResult);
			CU_ASSERT(stat == XSTATUS_OK);
			break;

		case LIVE_START_TC_STOP_STREAM_FAIL:
			stopResult = XCONN_STOP_RESULT_WARN_STREAM_FAILED;
			stat = X48_CONN_Notify_Stopped(Live_XConn, stopResult);
			CU_ASSERT(stat == XSTATUS_OK);
			break;

		case LIVE_START_TC_STOP_SIGNAL_LOSS:
			stopResult = XCONN_STOP_RESULT_WARN_SYSTEM_SIGNAL_LOSS;
			stat = X48_CONN_Notify_Stopped(Live_XConn, stopResult);
			CU_ASSERT(stat == XSTATUS_OK);
			break;
	
		case LIVE_SET_POSITION_CON_NOT_RUNNING_TC:
		case LIVE_SET_SPEED_CON_NOT_RUNNING_TC:	
			stopResult = XCONN_STOP_RESULT_ERROR_CONNECTION_REFUSED;
			stat = X48_CONN_Notify_Stopped(Live_XConn, stopResult);
			CU_ASSERT(stat == XSTATUS_OK);
			break;

		case IP_LIVE_STOP_CON_REFUSED_ERROR_TC : 
			stopResult = XCONN_STOP_RESULT_ERROR_CONNECTION_REFUSED;
			stat = X48_CONN_Notify_Stopped(Live_XConn, stopResult);
			CU_ASSERT(stat == XSTATUS_OK);
			break;	
				
		case IP_LIVE_WARN_UNDERFLOW_RUN_UNDERFLOW_RECOVERD_TC : 
			stopResult = XCONN_STOP_RESULT_WARN_EVENT_UNDERFLOW;
			stat = X48_CONN_Notify_Stopped(Live_XConn, stopResult);
			CU_ASSERT(stat == XSTATUS_OK);
			break;	


		default:
			/*dest.locator_type	   = XLOCATOR_TYPE_DECODER;*/
			dest.type.decoder.tag = XLOCATOR_TYPE_DECODER;
			dest.type.decoder.decoder_id = 1;
			XPVR_StopLiveOnDestination(&dest);
			break;
				
	}

	LiveTestCaseIndex++;

}

/* unified player */
PUBFUNC void PVR_TESTS_LIVE_SendRun(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_LIVE_SendRun)
	XLOCATOR dest;
	
	XSTATUS stat = XSTATUS_ERROR;
	XCONN_RUN_RESULT runResult;

	printf ( "\n PVR_TESTS_LIVE_SendRun\n" );

	switch(LiveTestCaseIndex)
	{
		case IP_LIVE_WARN_UNDERFLOW_RUN_UNDERFLOW_RECOVERD_TC : 
			runResult = XCONN_RUN_RESULT_EVENT_UNDERFLOW_RECOVERED;
			stat = X48_CONN_Notify_Running(Live_XConn, runResult);
			CU_ASSERT(stat == XSTATUS_OK);
			break;	

		default:
			break;
	}

}

PUBFUNC void PVR_TESTS_LIVE_EnsureLiveStarted(void)
{
	int counter = 20;
	
	
	while ( --counter )
	{
		if ( bIsLiveStartedReceived == XTRUE )
		{
			break;
		}
		
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);
	}

	CU_ASSERT(bIsLiveStartedReceived == XTRUE);
}

PUBFUNC void PVR_TESTS_LIVE_EnsureLiveStopped(void)
{
	int counter = 10;

	while ( --counter )
	{
		if ( bIsLiveStoppedReceived == XTRUE )
		{
			break;
		}
			
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);
	}
	
	CU_ASSERT(bIsLiveStoppedReceived == XTRUE);
}

 /* Viasat OTT */
PUBFUNC void PVR_TESTS_SetPosition_EnsurePositionSet(void)
{
	int counter = 10;
	
	

	while ( --counter )
	{
		if ( bIsLiveOffsetChangeReceived == XTRUE )
		{
			break;
		}
			
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);
	}
	
	CU_ASSERT(bIsLiveOffsetChangeReceived == XTRUE);
}

 /* Viasat OTT */
PUBFUNC void PVR_TESTS_SetSpeed_EnsureSpeedSet(void)
{
	int counter = 10;
	
	

	while ( --counter )
	{
		if ( bIsLiveSpeedChangeReceived == XTRUE )
		{
			break;
		}
			
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);
	}
	
	CU_ASSERT(bIsLiveSpeedChangeReceived == XTRUE);
}

PUBFUNC void PVR_TESTS_LIVE_EnsureLiveStoppedReceived(void)
{
	int counter = 10;

	while ( --counter )
	{
		if ( bIsLiveStoppedReceivedinXclient == XTRUE )
		{
			break;
		}
			
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);
	}

	CU_ASSERT(bIsLiveStoppedReceivedinXclient == XTRUE);
}

PUBFUNC void PVR_TESTS_LIVE_EnsureLiveWarnReceived(void)
{
	int counter = 10;

	while ( --counter )
	{
		if ( bIsLiveWarnReceivedinXclient == XTRUE )
		{
			break;
		}
			
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);
	}

	CU_ASSERT(bIsLiveWarnReceivedinXclient == XTRUE);
}

PUBFUNC void PVR_TESTS_LIVE_EnsureLiveStop_or_Warn_Received(void)
{
	int counter = 10;

	while ( --counter )
	{
		if (( bIsLiveStoppedReceivedinXclient == XTRUE ) || (bIsLiveWarnReceivedinXclient== XTRUE ))
		{
			break;
		}
			
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);
	}

	CU_ASSERT(( bIsLiveStoppedReceivedinXclient == XTRUE ) || (bIsLiveWarnReceivedinXclient== XTRUE ));
}

PUBFUNC void PVR_TESTS_LIVE_EnsureXMWSelectAVServiceIsCalled(void)
{
	//CU_ASSERT(PVR_TESTS_MW_Get_XMWSelectAVServiceIsCalled() == XTRUE);
}

PUBFUNC void PVR_TESTS_LIVE_EnsureXMWSelectAVServiceIsNotCalled(void)
{
	CU_ASSERT(PVR_TESTS_MW_Get_XMWSelectAVServiceIsCalled() == XFALSE);
}


PUBFUNC void PVR_TESTS_LIVE_ClearStartRcvdFlag(void)
{
	bIsLiveStartedReceived = XFALSE;
}

PUBFUNC void PVR_TESTS_LIVE_ClearStopRcvdFlag(void)
{
	bIsLiveStoppedReceivedinXclient = XFALSE;
	bIsLiveStoppedReceived = XFALSE;
}


PUBFUNC void PVR_TESTS_ClearSpeedSet_n_OfFsetSet_Flag(void)
{
	bIsLiveSpeedChangeReceived  = XFALSE;
	bIsLiveOffsetChangeReceived = XFALSE;
}

PUBFUNC void PVR_TESTS_SetPosition_EnsurePositionNotSet(void)
{
	int counter = 10;
	
	while ( --counter )
	{

		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);
	}
	
	CU_ASSERT(bIsLiveOffsetChangeReceived != XTRUE);
}

 /* Viasat OTT */
PUBFUNC void PVR_TESTS_SetSpeed_EnsureSpeedNotSet(void)
{
	int counter = 10;

	while ( --counter )
	{
			
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*1);
	}
	
	CU_ASSERT(bIsLiveSpeedChangeReceived != XTRUE);
}


PUBFUNC void PVR_TESTS_LIVE_StartLive(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_LIVE_StartLive)
	XSTATUS stat = XSTATUS_OK;
	XSTATUS pbag_stat;
	PBAG_HANDLE	pbag_handle = PBAG_HANDLE_ILLEGAL;
	E_JOB_PRIORITY	live_priority = E_JOB_PRIORITY_LIVE_VIEWING;
	XLOCATOR		xDec;  /* destination = decoder*/
	XLOCATOR xSrc;  /* of MW event (of channel)*/

	XPVR_LIVE_CONFIG LiveConfig_params;

	XPROGRAM_ID pConflict_prog_id = XPROGRAM_ID_ILLEGAL;

	/*xDec.locator_type	   = XLOCATOR_TYPE_DECODER;*/
	xDec.type.decoder.tag = XLOCATOR_TYPE_DECODER;
	xDec.type.decoder.decoder_id = 1;

	/*xSrc.locator_type = XLOCATOR_TYPE_EVENT_XSI;*/
	xSrc.type.event.tag = XLOCATOR_TYPE_EVENT_XSI;
	XUshortToTwoBytes(xSrc.type.event.event_id,1);
	XUshortToTwoBytes(xSrc.type.event.transport_stream_id,1);
	XUshortToTwoBytes(xSrc.type.event.service_id,1);
	XUshortToTwoBytes(xSrc.type.event.original_network_id,1);

        LiveConfig_params.version  = E_XPVR_LIVE_CONFIG_TYPE_VERSION1;
	
	printf("PVR_TESTS_LIVE_StartLive LiveTestCaseIndex %d \n",LiveTestCaseIndex);
	
	switch(LiveTestCaseIndex)
	{		
		case LIVE_START_TC_TUNER_FAILURE_NOT_SET:
			LiveConfig_params.specific_physical_tuner = 1;
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_MONITOR;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_NONE;
			break;

		case LIVE_START_TC_TUNER_FAILURE_INCOMPLETE:
			LiveConfig_params.specific_physical_tuner = 1;
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_MONITOR;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_RUN;
			break;

		case LIVE_START_TC_SUCCESS_FORCE_TUNE:
				printf("FORCE TUNE");
			LiveConfig_params.specific_physical_tuner = 1;
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_FORCE_TUNE;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN;
			break;		

		case LIVE_START_TC_NO_TUNER_DEFERD_TUNE:
			LiveConfig_params.specific_physical_tuner = 1;
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_DEFFERED_TUNE;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN;
			break;		

		case LIVE_START_TC_USE_SPECIFIC_TUNER_NOT_SET:
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_USE_TUNER;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN;
			break;

		case LIVE_START_TC_USE_SPECIFIC_TUNER_SUCCESS:
			LiveConfig_params.specific_physical_tuner = 1;
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_USE_TUNER;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN;
			break;

		case LIVE_START_TC_SNATCH_SIMPLE:
			LiveConfig_params.specific_physical_tuner = 1;
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_ALLOW_SNATCH;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN;
			break;

		case LIVE_START_TC_EXCLUSIVE_SIMPLE:
			LiveConfig_params.specific_physical_tuner = 1;
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_EXCLUSIVE;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN;
			break;

		case IP_LIVE_CONNECT_RETURN_ERROR_TC:
		case IP_LIVE_STOP_CON_REFUSED_ERROR_TC:
		case IP_LIVE_WARN_UNDERFLOW_RUN_UNDERFLOW_RECOVERD_TC:
			LiveConfig_params.specific_physical_tuner = 1;
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_MONITOR | F_XPVR_LIVE_STRATEGY_RETRY_ON_SUSPENSION;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN;
	        break;
				
		case LIVE_START_TC_CONFIG_LIVE_VIEW	:
			LiveConfig_params.specific_physical_tuner = 1;
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_MONITOR;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN;

			printf("CAll xpvr_configLiveviewing LiveTestCaseIndex  %d \n",LiveTestCaseIndex);
			stat = XPVR_ConfigLiveViewing( &xSrc, &xDec,
				                        LiveConfig_params.action,LiveConfig_params.strategy,
										live_priority,&Live_XConn,&pConflict_prog_id );
			printf("xcon returned %d  \n",Live_XConn);
			CU_ASSERT(stat == XSTATUS_OK);
			return;
		default:
			LiveConfig_params.specific_physical_tuner = 1;
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_MONITOR;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN;
        	break;
				
	}
	
	stat = XPVR_StartLive(&xSrc, &xDec, &LiveConfig_params, &Live_XConn);

	switch(LiveTestCaseIndex)
	{
		case LIVE_START_TC_TUNER_FAILURE_NOT_SET:
		case LIVE_START_TC_TUNER_FAILURE_INCOMPLETE:
		case LIVE_START_TC_NO_TUNER_DEFERD_TUNE:
		case LIVE_START_TC_USE_SPECIFIC_TUNER_NOT_SET:
			CU_ASSERT(stat == XSTATUS_ERROR);
			break;

		default:
			CU_ASSERT(stat == XSTATUS_OK);
			break;
	}	


}





PUBFUNC void PVR_TESTS_LIVE_StartLiveEx(void)
{
	XDEBUG_DEFINE_FUNC(PVR_TESTS_LIVE_StartLive)
	XPVR_LIVE_PARAMS_HANDLE  pLive_params;
	XSTATUS pbag_stat;
	PBAG_HANDLE	pbag_handle = PBAG_HANDLE_ILLEGAL;
	E_JOB_PRIORITY	live_priority = E_JOB_PRIORITY_LIVE_VIEWING;
	XPVR_LIVE_CONFIG LiveConfig_params;
	XLONG speed= 0xFFFFFFFF/*XPVR_IP_LIVE_SPEED_ILLEGAL*/;
	XPOSITION_OFFSET origin= 0xFFFFFFFF/*XPVR_IP_LIVE_ORIGIN_ILLEGAL*/;
	XLONG position_in_ms = 0xFFFFFFFF/*XPVR_IP_LIVE_OFFSET_ILLEGAL*/;



	/*xglobalDec.locator_type	   = XLOCATOR_TYPE_DECODER;*/
	xglobalDec.type.decoder.tag = XLOCATOR_TYPE_DECODER;
	xglobalDec.type.decoder.decoder_id = 1;

	/*xglobalSrc.locator_type = XLOCATOR_TYPE_EVENT_XSI;*/
	xglobalSrc.type.event.tag = XLOCATOR_TYPE_EVENT_XSI;
	XUshortToTwoBytes(xglobalSrc.type.event.event_id,1);
	XUshortToTwoBytes(xglobalSrc.type.event.transport_stream_id,1);
	XUshortToTwoBytes(xglobalSrc.type.event.service_id,1);
	XUshortToTwoBytes(xglobalSrc.type.event.original_network_id,1);


	printf(" PVR_TESTS_LIVE_StartLiveEx LiveTestCaseIndex %d \n ",LiveTestCaseIndex);

	switch(LiveTestCaseIndex)
	{		
		case LIVE_POSITION_POLLING_TC:
		case IP_LIVE_CONNECT_RETURN_ERROR_TC:
		case IP_LIVE_STOP_CON_REFUSED_ERROR_TC:
		case IP_LIVE_WARN_UNDERFLOW_RUN_UNDERFLOW_RECOVERD_TC:
		case IP_LIVE_START_WITH_START_EX_WITH_SPEED_N_OFFSET:
			speed= 1000;
			origin= XPOSITION_OFFSET_START;
			position_in_ms = 0;			
			LiveConfig_params.specific_physical_tuner = 1;
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_MONITOR | F_XPVR_LIVE_STRATEGY_RETRY_ON_SUSPENSION;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN;
	        break;
			
		default:
			LiveConfig_params.specific_physical_tuner = 1;
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_MONITOR;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN;
        	break;
				
	}
 	
	pbag_stat = XPVR_LiveParamsCreate(&pLive_params);
	CU_ASSERT(pbag_stat == XSTATUS_OK);

			
	pbag_stat = XPVR_LiveParamsSetAction(pLive_params ,LiveConfig_params.action);
	CU_ASSERT(pbag_stat == XSTATUS_OK);	


	pbag_stat = XPVR_LiveParamsSetStrategy(pLive_params, LiveConfig_params.strategy);
	CU_ASSERT(pbag_stat == XSTATUS_OK);	

	pbag_stat = XPVR_LiveParamsSetPriority(pLive_params, live_priority);
	CU_ASSERT(pbag_stat == XSTATUS_OK);	

	pbag_stat = XPVR_LiveParamsSetRunningPriority(pLive_params, live_priority);
	CU_ASSERT(pbag_stat == XSTATUS_OK);	

	pbag_stat = XPVR_LiveParamsSetPhysicalTuner (pLive_params, LiveConfig_params.specific_physical_tuner);
	CU_ASSERT(pbag_stat == XSTATUS_OK);

	if((LiveTestCaseIndex != LIVE_START_WITH_START_EX_WITHOUT_SPEED_N_OFFSET)
		&& (LiveTestCaseIndex != IP_LIVE_START_WITH_START_EX_WITHOUT_SPEED_N_OFFSET))
	{
		pbag_stat = XPVR_LiveParamsSetSpeed (pLive_params, speed);
		CU_ASSERT(pbag_stat == XSTATUS_OK);

		pbag_stat = XPVR_LiveParamsSetPosition (pLive_params,origin,position_in_ms);
		CU_ASSERT(pbag_stat == XSTATUS_OK);
	}

	pbag_stat = XPVR_StartLiveEx(&xglobalSrc, &xglobalDec, pLive_params, &Live_XConn);

	

	XPVR_LiveParamsDestroy(pLive_params);
  
	CU_ASSERT(pbag_stat == XSTATUS_OK);

 }


PUBFUNC void PVR_TESTS_LIVE_ChannelZap(void)
{

	XDEBUG_DEFINE_FUNC(PVR_TESTS_LIVE_StartLive)
	XPVR_LIVE_PARAMS_HANDLE  pLive_params;
	XSTATUS pbag_stat;
	PBAG_HANDLE	pbag_handle = PBAG_HANDLE_ILLEGAL;
	E_JOB_PRIORITY	live_priority = E_JOB_PRIORITY_LIVE_VIEWING;
	XPVR_LIVE_CONFIG LiveConfig_params;

	/*xglobalDec.locator_type	   = XLOCATOR_TYPE_DECODER;*/
	xglobalDec.type.decoder.tag = XLOCATOR_TYPE_DECODER;
	xglobalDec.type.decoder.decoder_id = 1;

	/*xglobalSrc.locator_type = XLOCATOR_TYPE_EVENT_XSI;*/
	xglobalSrc.type.event.tag = XLOCATOR_TYPE_EVENT_XSI;
	XUshortToTwoBytes(xglobalSrc.type.event.event_id,1);
	XUshortToTwoBytes(xglobalSrc.type.event.transport_stream_id,1);
	XUshortToTwoBytes(xglobalSrc.type.event.service_id,2);
	XUshortToTwoBytes(xglobalSrc.type.event.original_network_id,1);

	PVR_TESTS_LIVE_ClearStartRcvdFlag();
	
	printf(" PVR_TESTS_LIVE_ChannelZap LiveTestCaseIndex %d \n ",LiveTestCaseIndex);

	switch(LiveTestCaseIndex)
	{		
		case LIVE_CHANNEL_ZAP_IN_LIVE_MODE_SYNC_SUCCESS:
		case LIVE_CHANNEL_ZAP_IN_LIVE_MODE_ASYNC_SUCCESS:
		case LIVE_CHANNEL_ZAP_IN_LIVE_MODE_SYNC_ERR:
			LiveConfig_params.strategy = F_XPVR_LIVE_STRATEGY_MONITOR;
			LiveConfig_params.action = F_XPVR_LIVE_TUNER_ALLOCATE |F_XPVR_LIVE_TUNER_CONFIGURE |F_XPVR_LIVE_TUNER_RUN;
        	break;
	}
 	
	pbag_stat = XPVR_LiveParamsCreate(&pLive_params);
	CU_ASSERT(pbag_stat == XSTATUS_OK);

			
	pbag_stat = XPVR_LiveParamsSetAction(pLive_params ,LiveConfig_params.action);
	CU_ASSERT(pbag_stat == XSTATUS_OK);	


	pbag_stat = XPVR_LiveParamsSetStrategy(pLive_params, LiveConfig_params.strategy);
	CU_ASSERT(pbag_stat == XSTATUS_OK);	

	pbag_stat = XPVR_LiveParamsSetPriority(pLive_params, live_priority);
	CU_ASSERT(pbag_stat == XSTATUS_OK);	

	pbag_stat = XPVR_LiveParamsSetRunningPriority(pLive_params, live_priority);
	CU_ASSERT(pbag_stat == XSTATUS_OK);	

	pbag_stat = XPVR_LiveParamsSetPhysicalTuner (pLive_params, LiveConfig_params.specific_physical_tuner);
	CU_ASSERT(pbag_stat == XSTATUS_OK);

	pbag_stat = XPVR_StartLiveEx(&xglobalSrc, &xglobalDec, pLive_params, &Live_XConn);

	XPVR_LiveParamsDestroy(pLive_params);
  
	CU_ASSERT(pbag_stat == XSTATUS_OK);

 }


PUBFUNC void PVR_TESTS_LiveConfigUpdate(void)
{
	XPVR_LIVE_PARAMS_HANDLE  pLive_params;
	XSTATUS status = XSTATUS_OK;
	XPVR_LIVE_HANDLE Live_handles[2];
	int Num_handles = 0;



	status = XPVR_LiveParamsCreate(&pLive_params);
	
	status = XPVR_GetLiveHandles(1,&Live_handles,&Num_handles);

	printf(" PVR_TESTS_LiveConfigUpdate  %d \n",Num_handles);

	if(status == XSTATUS_OK && Num_handles == 1)
	{
		printf(" call XPVR_LiveConfigUpdate \n ");
		XPVR_LiveParamsSetStopMode (pLive_params,XSTOP_MODE_FREEZE);
		
		status = XPVR_LiveConfigUpdate(Live_XConn, Live_handles[0],pLive_params);
		CU_ASSERT(status == XSTATUS_OK);

		/*Simply set a priority & stratergy */
		status = XPVR_SetLivePriority(Live_handles[0],E_JOB_PRIORITY_EPG_SCREENS);
		CU_ASSERT(status == XSTATUS_OK);
		status = XPVR_SetLiveStrategy(Live_handles[0],F_XPVR_LIVE_STRATEGY_NONE );
		CU_ASSERT(status == XSTATUS_OK);

	}
	else{
		CU_ASSERT(0);
	
	}
	
	XPVR_LiveParamsDestroy(pLive_params);	

}


/* Viasat OTT */
PUBFUNC void PVR_TESTS_LIVE_SetPosition (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XPOSITION_OFFSET from = XPOSITION_OFFSET_CURRENT;
	XLONG to = 300000;

	status = XPVR_SetPosition(Live_XConn,from,to);
	if(isHttpFrontend == XTRUE)
	{
		CU_ASSERT(status == XSTATUS_OK);
	}
	else
	{
		CU_ASSERT(status == LIVE_ERR_PARAM_ERROR);
	}	
}
/* Viasat OTT */
PUBFUNC void PVR_TESTS_LIVE_SetSpeed (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XLONG speed = 2000;

	status = XPVR_SetSpeed(Live_XConn,speed);	
	if(isHttpFrontend == XTRUE)
	{
		CU_ASSERT(status == XSTATUS_OK);
	}
	else
	{
		CU_ASSERT(status == LIVE_ERR_PARAM_ERROR);
	}
}
/* Unified player */
PUBFUNC void PVR_TESTS_LIVE_GetPosition (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XLONG offset;

	status = XPVR_GetPosition(Live_XConn,&offset);
	if(isHttpFrontend == XTRUE)
	{
		CU_ASSERT(status == XSTATUS_OK);
	}
	else
	{
		CU_ASSERT(status == LIVE_ERR_PARAM_ERROR);
	}	
}
/* Unified player */
PUBFUNC void PVR_TESTS_LIVE_GetSpeed (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XLONG speed ;

	status = XPVR_GetSpeed(Live_XConn,&speed);	
	if(isHttpFrontend == XTRUE)
	{
		CU_ASSERT(status == XSTATUS_OK);
	}
	else
	{
		CU_ASSERT(status == LIVE_ERR_PARAM_ERROR);
	}
}

/*Unified player */

PUBFUNC void PVR_TESTS_LIVE_GetSpeed_WoSetting (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XLONG speed ;

	status = XPVR_GetSpeed(Live_XConn,&speed);	
	if(isHttpFrontend == XTRUE)
	{
		CU_ASSERT(status == XSTATUS_ERROR);
	}
	else
	{
		CU_ASSERT(status == XSTATUS_PARAM_ERROR);
	}
}


PUBFUNC void PVR_TESTS_LIVE_GetPosition_WoSetting (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XLONG offset;

	status = XPVR_GetPosition(Live_XConn,&offset);
	if(isHttpFrontend == XTRUE)
	{
		CU_ASSERT(status == XSTATUS_OK);
	}
	else
	{
		CU_ASSERT(status == XSTATUS_PARAM_ERROR);
	}	
}


PUBFUNC void PVR_TESTS_LIVE_DelayForPositionPolling (void)
{
	int counter = 5;

	while ( counter-- )
	{
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*2);
	}
}

/* End of Unified player */

/* Viasat OTT */
PUBFUNC void PVR_TESTS_LIVE_NotRunning_SetPosition (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XPOSITION_OFFSET from = XPOSITION_OFFSET_CURRENT;
	XLONG to = 300000;

	status = XPVR_SetPosition(Live_XConn,from,to);
	CU_ASSERT(status == LIVE_ERR_NOT_RUNNING);
}


/* Viasat OTT */
PUBFUNC void PVR_TESTS_LIVE_NotRunning_SetSpeed (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XLONG speed = 2000;

	status = XPVR_SetSpeed(Live_XConn,speed);	
	CU_ASSERT(status == LIVE_ERR_NOT_RUNNING);
}


PUBFUNC void PVR_TESTS_LIVE_InvalidXconn_SetPosition (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XPOSITION_OFFSET from = XPOSITION_OFFSET_CURRENT;
	XLONG to = 300000;
	XCONNECTION invalid_live_handle = 0xffff;

	status = XPVR_SetPosition(invalid_live_handle,from,to);
	CU_ASSERT(status == PVR_ERR_NOT_RUNNING);
}

PUBFUNC void PVR_TESTS_LIVE_InvalidXconn_SetSpeed (void)
{
	
	XSTATUS status = XSTATUS_OK;

	XLONG speed = 2000;
	XCONNECTION invalid_live_handle = 0xffff;

	status = XPVR_SetSpeed(invalid_live_handle,speed);	
	CU_ASSERT(status == PVR_ERR_NOT_RUNNING);
}


PUBFUNC void PVR_TESTS_LiveInfoPBag (void)
{
	XSTATUS status = XSTATUS_OK;
	XPVR_LIVE_HANDLE Live_handles[2];
	int Num_handles = 0;
	XPVR_LIVE_INFO_HANDLE Live_info_handle;
	XULONG Strategy;
	XULONG Action;
	XLONG Speed;
	XLONG Position_in_ms;
	XPVR_LIVE_STATUS pStatus = XPVR_LIVE_STATUS_UNDEF;
	XCONNECTION pXconn = XCONNECTION_INVALID;

	XLOCATOR pDest;
	XLOCATOR pSrc;
	XBOOL    pIs_same = XFALSE;

	XPVR_XCON_INFO pXcon_info;
	XCONNECTION pActive_xconn;
	XCONNECTION pPending_xconn;

	XPVR_TUNING_STATE pTuningConnState = E_XPVR_TUNING_STATE_UNDEF;
	XDURATION pStateDuration;
	XULONG pTuner_num;

	status = XPVR_GetLiveHandles(1,&Live_handles,&Num_handles);

	if((status == XSTATUS_OK) && (Num_handles == 1))
	{
		status = XPVR_LiveInfoCreate(Live_handles[0], &Live_info_handle );
		if(status == XSTATUS_OK)
		{
			status = XPVR_LiveInfoGetStrategy(Live_info_handle, &Strategy);
			CU_ASSERT(status == XSTATUS_OK);
			status = XPVR_LiveInfoGetAction(Live_info_handle,&Action);
			CU_ASSERT(status == XSTATUS_OK);
			status = XPVR_LiveInfoGetSpeed(Live_info_handle, &Speed);
			CU_ASSERT((status == XSTATUS_OK) && (Speed == 2000));/* In the test case we previously set the speed to 2000 */
			status = XPVR_LiveInfoGetPosition(Live_info_handle, &Position_in_ms);
			CU_ASSERT(status == XSTATUS_OK);
			status = XPVR_LiveInfoGetStatus(Live_info_handle, &pStatus);
			CU_ASSERT(status == XSTATUS_OK && pStatus == XPVR_LIVE_STATUS_RUN);
			status = XPVR_LiveInfoGetXconn(Live_info_handle, &pXconn);
			CU_ASSERT(status == XSTATUS_OK && pXconn == Live_XConn);
			printf(" PVR_TESTS_LiveInfoPBag live status is %d for xcon %d \n ",pStatus,pXconn);


			printf("Call XPVR_LiveInfoGetDestination \n");

			if(status == XSTATUS_OK)
				status = XPVR_LiveInfoGetDestination(Live_info_handle,&pDest) ;

			printf("got destn locator tag 0x%x decoder id %d \n",/*pDest.locator_type,*/pDest.type.decoder.tag,pDest.type.decoder.decoder_id);
	
			if(status == XSTATUS_OK)
				status = XMW_LOCATOR_IsSame(&pDest,&xglobalDec,&pIs_same);

			printf(" are destn  locators same %d \n ",pIs_same);

			CU_ASSERT(pIs_same == XTRUE);
			if(status == XSTATUS_OK)
	 			status = XPVR_LiveInfoGetSource(Live_info_handle,&pSrc);

			printf("got source locator tag 0x%x event id %d \n",/*pSrc.locator_type,*/pSrc.type.event.tag,pSrc.type.event.event_id);

			if(status == XSTATUS_OK)
				status = XMW_LOCATOR_IsSame(&pSrc,&xglobalSrc,&pIs_same);

			printf(" are source  locators same %d \n ",pIs_same);
			//CU_ASSERT(pIs_same == XTRUE);

			status = XPVR_GetXconnInfo (pXconn,&pXcon_info);  
			printf("xcon info conn_id %d  xcon type %d \n",pXcon_info.conn_id,pXcon_info.xcon_type);

			CU_ASSERT(status == XSTATUS_OK && pXcon_info.xcon_type == XPVR_XCON_TYPE_LIVE);

			if(status == XSTATUS_OK)
				status = XPVR_GetXconnConnId(pXcon_info.conn_id,&pActive_xconn,&pPending_xconn);

			CU_ASSERT(status == XSTATUS_OK && pActive_xconn == Live_XConn );
			printf("active xcon %d  \n ",pActive_xconn);

			 if(status == XSTATUS_OK)
				status = XPVR_GetTuningState(&pTuningConnState,&pStateDuration);


			 if(status == XSTATUS_OK)
				status = XPVR_GetLiveXconnection( &xglobalDec,&pActive_xconn);
			 
			 CU_ASSERT(status == XSTATUS_OK && pActive_xconn == Live_XConn );


			 if(status == XSTATUS_OK)
				status = XPVR_GetLiveTuner( &xglobalDec,&pTuner_num);
			 CU_ASSERT(status == XSTATUS_OK && pTuner_num == 1);
			

			
		}
		XPVR_LiveInfoDestroy(Live_info_handle);
	}
	else
		CU_ASSERT(0);
}

/*===========================================================================*/

 /*===========================================================================*/

PUBFUNC void PVR_TESTS_LIVE_RCMRetry(void)
 	{
		XSTATUS stat;
		extern XRCM_JOB_HANDLE live_job_handle;
		X_NDS_OS_Time_Delay (X_NDS_OS_Time_Tick_Per_Sec()*4);
		stat = LIVE_RcmInstruction( live_job_handle, E_LIVE_RCM_RETRY );
 	}
/*===========================================================================*/

PUBFUNC void PVR_TESTS_LIVE_SetPVRMode ( void )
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

PUBFUNC void PVR_TESTS_LIVE_TerminateDependentModules ( void )
{
	isHttpFrontend = XFALSE; /* Viasat OTT */

STB_in_Live_Mode = XFALSE; /* FAST channel ZAp */

	bIsLiveStartedReceived = XFALSE;
	bIsLiveOffsetChangeReceived = XFALSE;
	bIsLiveSpeedChangeReceived = XFALSE;
	bIsLiveStoppedReceivedinXclient = XFALSE;
	bIsLiveWarnReceivedinXclient = XFALSE;
	
	PVR_TESTS_RCM_Term();
	PVR_TESTS_MW_terminate();
}

PUBFUNC void PVR_TESTS_TerminateDependentModules ( void )
{
	PVR_TESTS_MW_terminate();
}



/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/
PRVFUNC void XInitEnterModeCallback	(_in_	XSYSTEM_MODE_BITMASK 	required_mode,
					 _in_	XSTATUS			mode_status,
					 _in_	XULONG 			compTag)
{
	/* This callback is called by an XTV component, which implements the EnterMode function asynchronously
		The required_mode indicates the mode parameter that was paased to the EnterMode function.
		The mode-status indicates the completetion status of the mode's initialization, inside the component.
		The compTag identify the XTV component that called this callback. */

	/* currently do nothing... */
	return;
}

PRVFUNC XSTATUS XUshortToTwoBytes(_out_ XUCHAR  *bts, _in_  XUSHORT val)
/*!<
  \Description: Separate an unsigned short to two bytes
  \Parameters:
      \- bts : The two bytes (output parameter).
      \- val : The unsigned short (input parameter).
  \Returns:  XSTATUS_OK if ok, other if error
\*---------------------------------------------------------------------------*/
{    
  bts[0] = (val & 0xFF00) >> 8;
  bts[1] = (val & 0x00FF);
  
  return XSTATUS_OK;
}
