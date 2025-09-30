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
#include "Basic.h"
#include "atm_test_debug.h"

#include "atm_test_common.h"
#include "vgc_api_stub.h"
#include "mhc_stub.h"
#include "atm_api.h"
#include "rnc_stub.h"

#include "dpe_api.h"
#include "atm_test_dpe_profile_definitions.h"
#include "atm_test_input_tpm.h"
#include "atm_test_input_pam.h"
#include "atm_test_input_ca_data.h"
#include "atmlib_os_wl.h"

#include "atm_test_utils.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define DPE_TEST_0			"[11.0]  Init the atm (set run level to PVR)"
#define DPE_TEST_99			"[11.99] Shutdown the atm (set run level to Shutdown)"

#define DPE_TEST_1			"[11.1] Test Enable and Disable"
#define DPE_TEST_2			"[11.2] Test SM: None->Enable->ADT_NO_PAM->ADT_PAM->Disable"
#define DPE_TEST_3			"[11.3] Test SM: None->Enable->PAM_NO_ADT->ADT_PAM->Disable"
#define DPE_TEST_4			"[11.4] Check complex rule parsing"
#define DPE_TEST_5			"[11.5] Check Multi-TPTs TPM parsing"
#define DPE_TEST_6			"[11.6] Check Service IDs"
#define DPE_TEST_7			"[11.7] Check TPT with more than 1000 TPs"
#define DPE_TEST_8			"[11.8] Test Corrupted TPM"
#define DPE_TEST_9			"[11.9] Error cases"

#define DPE_LP_TEST_0			"[11.LP.0]  Init the atm (set run level to Lowpower)"
#define DPE_LP_TEST_99			"[11.LP.99] Shutdown the atm (set run level to Shutdown)"
#define DPE_LP_TEST_1			"[11.LP.1] Lowpower: Test SM: None->Enable->ADT_NO_PAM->ADT_PAM->Disable"
#define DPE_LP_TEST_2			"[11.LP.2] Lowpower: Test SM: None->Enable->PAM_NO_ADT->ADT_PAM->Disable"

#define DPE_TEST_0_C		"[11.1.C.Init] Init the atm (set run level to Active)"
#define DPE_TEST_99_C		"[11.1.C.Term] Shutdown the atm (set run level to Shutdown)"

#define DPE_TEST_1_C		"[11.1.C] Test Bit Offset Profile Callback No PAM"
#define DPE_TEST_2_C		"[11.2.C] Test Bit Offset Profile Callbacks"

#define TPM_ADT_VER1		1
#define TPM_ADT_VER2		2
#define TPM_ADT_VER3		3

#define PAM_VER1			1
#define PAM_VER2			2
#define PAM_VER3			3


#define DPE_STATE_ADT_PAM 4U
#define	E_DPE_MSG_CLASS_MANAGER_TEST		5

/*****************************************************************************\
  \Variables
\*****************************************************************************/

static uint8_t CurrentADTVersion = 0;
static uint8_t CurrentTPTVersion = 1;
static uint8_t PAMVersion        = 0; //important - max val is 7!!!*/

/* CanalD setup can not rely on Dynamic Disable/Enable Bit to reset between tests.
   So, between every CanalD test suite we require runlevel switch to Shutdown and then up to Active.
   Because each test suite to init and shutdown must have a unique name, a special runLevel test string
   array is defined to support up to 10 tests */
static char runLevelTestStrInit[10][80];
static char runLevelTestStrTerm[10][80];

/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static int Init_PrintTestName(void);
static int Init_PrintTestNameCanalD(void);
static int Init_PrintTestNameLowpower(void);

static void EnablePamProcess(void);
static void EnableCanalDConfiguration(void);
static void DisableCanalDConfiguration(void);

static void TerminateEnabledState(void);
static void InitiateEnabledState(void);
static void InitiateDpeTestSuite(void);
static void TerminateDpeTestSuite(void);


static void SendTpm1(void);
static void SendTpm2(void);
static void SendTpm3(void);
static void SendMultiTptTpm(void);
static void SendBitOffsetTestTpm(void);
static void SendBitOffsetTestTpm1(void);
static void ResendTPM(void);
static void SetTPMVersions(uint8_t adt_ver,uint8_t tpt_ver, ATM_TEST_INPUT_TPM_VERSIONS *tpm_versions);
static void SendCorruptedTpmOk(void);
static void SendCorruptedTpmOk1(void);
static void SendCorruptedTpmAdt(void);
static void SendCorruptedTpmTpt(void);


static void NoPAMInPREFSSetup(void);
static void PAMInPREFSSetup(void);
static void SendPAM1(void);
static void SendPAM2(void);
static void SendPAM3(void);

static void SendCorruptedPAM1(void);
static void SendCorruptedPAM2(void);
static void SendCorruptedPAM3(void);
static void SendCorruptedPAM4(void);
static void SendCorruptedPAM5(void);
static void SendCorruptedPAM6(void);

static void SendCARegionBits(void);
static void SendCARegionBits2(void);

static void SendCAServiceID(void);

static void EvaluateTargetProfileExpression_true(ATM_TEST_INPUT_TPT_RECORD	*tpt_record_definition);
static void EvaluateTargetProfileExpression_false(ATM_TEST_INPUT_TPT_RECORD	*tpt_record_definition);

static void EvaluateRule1True(void);
static void EvaluateRule1Fail(void);
static void EvaluateRule2True(void);
static void EvaluateRule3True(void);
static void EvaluateRule4True(void);
static void EvaluateRule5True(void);
static void EvaluateRule6True(void);
static void EvaluateRule7True(void);
static void EvaluateRule8True(void);
static void EvaluateRule9True(void);
static void EvaluateRule10True(void);
static void EvaluateRule11True(void);
static void EvaluateRule11False(void);
static void EvaluateRule12True(void);
static void EvaluateRule13True(void);
static void EvaluateRule14True(void);
static void EvaluateRule15False(void);
static void EvaluateRule16True(void);

static void EvaluateCorruptedTestRule1True(void);
static void EvaluateCorruptedTestRule1True1(void);
static void EvaluateCorruptedTestRule1Fail(void);

static void EvaluationFails(void);
static void EvaluationFailsStatusOK(void);

static void CARegionBitsSetup(void);
static void CARegionBitsSetup2(void);
static void CARegionBitsSetupNoCard(void);
static void CARegionBitsSetupNotPaired(void);

static void SetDisabled(void);
static void SetEnabled(void);

static void EvaluateRuleByID(uint16_t id, bool is_true, ATM_TEST_INPUT_TPT_RECORD *pTPT_RecordList);

static void RegisterRncToBitOffsetCallbackTrueWithInvalid(void);
static void RegisterRncToBitOffsetCallbackAllWithInvalid(void);
static void RegisterRncToBitOffsetCallbackTrueWithoutInvalid(void);
static void RegisterRncToBitOffsetCallbackFalseWithoutInvalid(void);
static void RegisterRncToBitOffsetCallbackAllWithoutInvalid(void);
static void UnregisterRncToBitOffsetCallback(void);
static void CheckProfileIdBitOffsetReportsToRncTrueWithInvalid(void);
static void CheckProfileIdBitOffsetReportsToRncTrueWithoutInvalid(void);
static void CheckProfileIdBitOffsetReportsToRncAllWithInvalid(void);
static void CheckProfileIdBitOffsetReportsToRncAllWithoutInvalidTpm1(void);
static void CheckProfileIdBitOffsetReportsToRncAllWithoutInvalidTpm(void);
static void CheckProfileIdBitOffsetReportsToRncFalseWithoutInvalid(void);
static void CheckProfileIdBitOffsetNoReports(void);

static void CallDPEErrorStates(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_EnableDisable[] = {
		{ "[1]  Set Region bits to no card configuration",			CARegionBitsSetupNoCard},
		{ "[2]  Send TPM 1",										SendTpm1},
		{ "[3]  Evaluation fails",									EvaluationFails},
		{ "[4]  Set Region bits to card not paired configuration",	CARegionBitsSetupNotPaired},
		{ "[5]  Send TPM 1",										SendTpm1},
		{ "[6]  Evaluation fails",									EvaluationFails},
		{ "[7]  Set Region bits to paired card configuration",		CARegionBitsSetup},
		{ "[8]  Set DPE disabled",									SetDisabled},
		{ "[9]  Send TPM 1",										SendTpm1},
		{ "[10] Evaluation fails",									EvaluationFails},
		{ "[11] Set DPE enabled",									SetEnabled},
		{ "[12] Send TPM 1",										SendTpm1},
		{ "[13] Evaluation succeeds",								EvaluateRule1True},
		{ "[14] Set again to card not paired configuration",		CARegionBitsSetupNotPaired},
		{ "[16] Evaluation succeeds",								EvaluateRule1True},
		{ "[17] Send TPM 1",										SendTpm1},
		{ "[18] Evaluation fails, status OK",						EvaluationFailsStatusOK},
		{ "[19] TerminateEnabledState",								TerminateEnabledState},
		
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_MainFlowADTFirst[] = {
		{ "[2]  Set no PAM in PREFS",								NoPAMInPREFSSetup},
		{ "[1]  Init enable state (state:NO_ADT_NO_PAM)",			InitiateEnabledState},
		{ "[3]  Set CA data",										SendCARegionBits},
		
		{ "[4]  Send TPM 2 - [ca,he] (state:ADT_NO_PAM)",			SendTpm2},
		{ "[5]  Evaluation succeeds",								EvaluateRule1True},
		
		{ "[6]  Send PAM1",											SendPAM1},
		{ "[7]  Resend TPM",										ResendTPM},
		{ "[8]  Evaluate T with HE (state:ADT_PAM)",				EvaluateRule11True},
	
		/*event = NEW_TPM*/
		{ "[9]  Send TPM 1 - [ca only]",							SendTpm1},
		{ "[10]  Evaluate F with HE ",								EvaluateRule11False},
		{ "[11]  Evaluate T with HE (ca OR he)",					EvaluateRule12True},
		
		/*event = NEW_PAM*/
		{ "[12] Send PAM2",											SendPAM2},
		{ "[13] Resend TPM",										ResendTPM},
		{ "[14] Evaluate F without HE",								EvaluateRule11False},
		{ "[15] Evaluate T without HE (ca OR he)",					EvaluateRule12True},
		
		/*event = NEW_PAM + NEW_ADT*/
		{ "[16] Send PAM2",											SendPAM2},
		{ "[17] Send TPM 2 - [ca,he]",								SendTpm2},
		{ "[18] Evaluate T with HE",								EvaluateRule11True},
		
		/*event = NEW_CA_REGION_BITS*/
		{ "[19]  Set CA data (region bits)",						SendCARegionBits2},
		{ "[20]  Resend TPM",										ResendTPM},
		{ "[21]  Evaluate F with HE ",								EvaluateRule11False},
		
		/*no service_ids set, evaluate target_profile with s_id*/
		{ "[22]  Evaluate F with service_id - (and) ",				EvaluateRule15False},
		{ "[23]  Evaluate T with service_id - (or)",				EvaluateRule14True},
		
		/*event = CA_SERVICE_ID (not new) */
		{ "[24]  Set CA data (service ID)",							SendCAServiceID},
		{ "[25]  Resend TPM",										ResendTPM},	
		{ "[26]  Evaluate F with HE ",								EvaluateRule11False},		
		
		/*event = NEW_PAM + NEW_ADT; use HE default value */
		{ "[27] Send PAM3",											SendPAM3},
		{ "[28] Send TPM 2 - [ca,he]",								SendTpm2},
		{ "[29] Evaluate T, use default HE",						EvaluateRule16True},
		
		/*End*/
		{ "[30] Set DPE disabled - END",							TerminateEnabledState},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_MainFlowPAMFirst[] = {
		{ "[1]  Set PAM1 in PREFS",									PAMInPREFSSetup},
		{ "[2]  Init enable state  (state:NO_ADT_NO_PAM)",			InitiateEnabledState},	
		{ "[3]  Set CA data",										SendCARegionBits},
		
		/*event = NEW_TPM*/
		{ "[4]  Send TPM 2 - [ca,he] (state:ADT_PAM)",				SendTpm2},
		{ "[5]  Evaluation succeeds",								EvaluateRule13True},
		
		/*event = NEW_PAM*/
		{ "[6] Send PAM2",											SendPAM2},

        /*event = NEW_TPM*/
		{ "[7]  Resend TPM",										ResendTPM},
		{ "[8]  Evaluation succeeds",								EvaluateRule11True},
		
		/*event = NEW_PAM(empty)*/
		{ "[9]  Send PAM3 (empty)",									SendPAM3},
		{ "[10]  Resend TPM",										ResendTPM},
		{ "[11]  Evaluate F without HE (state:ADT_PAM)",		    EvaluateRule11False},
	
		/*event = NEW_TPM*/
		{ "[12]  Send TPM 1 - [ca only]",							SendTpm1},
		{ "[13]  Evaluation succeeds",								EvaluateRule11False},
		
		/*event = NEW_TPM*/
		{ "[14]  Send TPM 2 - [ca,he] (state:ADT_PAM)",				SendTpm2},
		{ "[15]  Evaluate F without HE attributes(empty PAM)",		EvaluateRule11False},
			
		{ "[16] Set DPE disabled - END",							TerminateEnabledState},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_ComplexRules[] = {
		
		{ "[1]  Set no PAM in PREFS",								NoPAMInPREFSSetup},
		{ "[2]  Init enable state (state:NO_ADT_NO_PAM)",			InitiateEnabledState},
		{ "[3]  Set CA data",										SendCARegionBits},
		{ "[4]  Send TPM 1 - [ca,he] (state:ADT_NO_PAM)",			SendTpm1},
		{ "[5]  Send PAM1 (state:ADT_PAM)",							SendPAM1},
		{ "[6]  Resend TPM",										ResendTPM},			
		{ "[7] Evaluate Rule #5 (A1 LT 250 and A1 GE 245 and A3!=A1 and A1 GT 50)",	EvaluateRule5True},
		{ "[8] Evaluate Rule #6 (A1=0 or !0)",										EvaluateRule6True},
		{ "[9] Set DPE disabled - END",								 				TerminateEnabledState},
		CU_TEST_INFO_NULL
};


static CU_TestInfo TestsArray_MultiTptTpm[] = {
		
		{ "[1]  Set no PAM in PREFS",								NoPAMInPREFSSetup},
		{ "[2]  Init enable state (state:NO_ADT_NO_PAM)",			InitiateEnabledState},
		{ "[3]  Set CA data",										SendCARegionBits},
		{ "[4]  Send TPM 1 - [ca,he] (state:ADT_NO_PAM)",			SendMultiTptTpm},
		{ "[5]  Send PAM1 (state:ADT_PAM)",							SendPAM1},
		{ "[6]  Resend TPM",										ResendTPM},			
		{ "[7] Evaluate Rule #5 (A1 LT 250 and A1 GE 245 and A3!=A1 and A1 GT 50)",	EvaluateRule5True},
		{ "[8] Evaluate Rule #6 (A1=0 or !0)",										EvaluateRule6True},
		{ "[9] Set DPE disabled - END",								 				TerminateEnabledState},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CAServiceId[] = {
		{ "[1]  Set no PAM in PREFS",														NoPAMInPREFSSetup},
		{ "[2]  Init enable state (state:NO_ADT_NO_PAM)",									InitiateEnabledState},
		
		{ "[3]  Set CA data",																SendCARegionBits},
		{ "[4]  Send TPM 1 - [ca,he] (state:ADT_NO_PAM)",									SendTpm1},
		
		{ "[3] Evaluate (Service ID) Rule #7 (A5 = 1100)",									EvaluateRule7True},
		{ "[4] Evaluate (Service ID) Rule #8 (A5 GT 1020)",									EvaluateRule8True},
		{ "[5] Evaluate (Service ID) Rule #9 (A5 LT 1200)",									EvaluateRule9True},
		{ "[6] Evaluate (Service ID) Rule #10(A5 GTE 1064 and A5 LTE 1127 and A5!=1050 )",	EvaluateRule10True},
		
		{ "[7] Set DPE disabled - END",												 	    TerminateEnabledState},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CorruptedTpm[] = {
		{ "[1]  Set no PAM in PREFS",								NoPAMInPREFSSetup},	
		{ "[2]  Init enable state (state:NO_ADT_NO_PAM)",			InitiateEnabledState},
		{ "[3]  Send Valid TPM (Rule 1 True)",						SendCorruptedTpmOk1},
		{ "[4]  Evaluate Rule 1 False (No PAM)",					EvaluateCorruptedTestRule1Fail},
		{ "[5]  Send PAM1 (state:ADT_PAM)",							SendPAM1},
		{ "[6]  Send Valid TPM (Rule 1 True)",						SendCorruptedTpmOk},
		{ "[7]  Evaluate Rule 1 True",								EvaluateCorruptedTestRule1True},
		{ "[8]  Send Corrupted ADT in TPM (Rule 1 False)",			SendCorruptedTpmAdt},
		{ "[9]  Evaluate Rule 1 False - TPT still processed",		EvaluateCorruptedTestRule1Fail},
		{ "[10] Send Corrupted TPT in TPM (Rule 1 Corrupter)",		SendCorruptedTpmTpt},
		{ "[11] Evaluate Rule 1 is still False",					EvaluateCorruptedTestRule1Fail},
		{ "[12] Send Valid TPM (Rule 1 True)",						SendCorruptedTpmOk},
		{ "[13] Evaluate Rule 1 True",								EvaluateCorruptedTestRule1True},
		{ "[14] Set DPE disabled - END",							TerminateEnabledState},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CorruptedPAM[] = {
		{ "[1]  Set no PAM in PREFS",								NoPAMInPREFSSetup},
		{ "[2]  Init enable state (state:NO_ADT_NO_PAM)",			InitiateEnabledState},
		{ "[3]  Set CA data",										SendCARegionBits},	
		{ "[4]  Send TPM 2 - [ca,he] (state:ADT_NO_PAM)",			SendTpm2},	
		
		{ "[5]  Send Corrupted PAM-1",								SendCorruptedPAM1},
		{ "[6]  Resend TPM",										ResendTPM},
		
		{ "[7]  Send Corrupted PAM-2",								SendCorruptedPAM2},
		{ "[8]  Resend TPM",										ResendTPM},
		
		/*do not send TPM since DPE won't request it*/
		{ "[9]  Send Corrupted PAM-3",								SendCorruptedPAM3},
		
		/*do not send TPM since DPE won't request it*/
		{ "[10]  Send Corrupted PAM-4",								SendCorruptedPAM4},
		
		{ "[11]  Send Corrupted PAM-5",								SendCorruptedPAM5},
		{ "[12]  Resend TPM",										ResendTPM},
		
		{ "[13]  Send Corrupted PAM-6",								SendCorruptedPAM6},
		{ "[14]  Resend TPM",										ResendTPM},
	
		/*End*/
		{ "[8] Set DPE disabled - END",								TerminateEnabledState},
		CU_TEST_INFO_NULL
};

/*error tests in DPE should always be at the end*/
static CU_TestInfo TestsArray_ErrorsInDPE[] = {
		{ "[1]  Call API's before init and errors",						CallDPEErrorStates},
		CU_TEST_INFO_NULL
};

/* Adsmart Test Suites */
static CU_SuiteInfo SuitesArray[] = {
	{DPE_TEST_1, Init_PrintTestName, ATM_TEST_NULL, TestsArray_EnableDisable},
	{DPE_TEST_2, Init_PrintTestName, ATM_TEST_NULL, TestsArray_MainFlowADTFirst},
	{DPE_TEST_3, Init_PrintTestName, ATM_TEST_NULL, TestsArray_MainFlowPAMFirst},
	{DPE_TEST_4, Init_PrintTestName, ATM_TEST_NULL, TestsArray_ComplexRules},
 	{DPE_TEST_5, Init_PrintTestName, ATM_TEST_NULL, TestsArray_MultiTptTpm},
 	{DPE_TEST_6, Init_PrintTestName, ATM_TEST_NULL, TestsArray_CAServiceId},
	{DPE_TEST_7, Init_PrintTestName, ATM_TEST_NULL, TestsArray_CorruptedTpm},
	{DPE_TEST_8, Init_PrintTestName, ATM_TEST_NULL, TestsArray_CorruptedPAM},
	{DPE_TEST_9,Init_PrintTestName, ATM_TEST_NULL, TestsArray_ErrorsInDPE},
         CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
		DPE_TEST_1,
		DPE_TEST_2,
		DPE_TEST_3,
		DPE_TEST_4,
		DPE_TEST_5,
		DPE_TEST_6,
		DPE_TEST_7,
		DPE_TEST_8,
		DPE_TEST_9,
		NULL
};

/* Adsmart Lowpower Test Suites */
static CU_SuiteInfo LowpowerSuitesArray[] = {
        {DPE_LP_TEST_1, Init_PrintTestNameLowpower, ATM_TEST_NULL, TestsArray_MainFlowADTFirst},
        {DPE_LP_TEST_2, Init_PrintTestNameLowpower, ATM_TEST_NULL, TestsArray_MainFlowPAMFirst},
        CU_SUITE_INFO_NULL
};

static const char *LowpowerTestsNames[] = {
		DPE_LP_TEST_1,
		DPE_LP_TEST_2,
		NULL
};

/* CanalD Test Suites */
static CU_TestInfo TestsArray_BitOffsetCallbackC[] = {
		{ "[1]  Init DPE Test (state:NO_ADT_NO_PAM)",				InitiateDpeTestSuite},
		{ "[2]  Send PAM1 (state:NO_ADT_PAM)",						SendPAM1},
		{ "[3]  Register for Bit Offset CB(True,Invalid)",			RegisterRncToBitOffsetCallbackTrueWithInvalid},
		{ "[4]  Send Bit Offset TPM [he] (state:ADT_PAM)",			SendBitOffsetTestTpm},
		{ "[5]  Check Bit Offset Reports(True,Invalid)",			CheckProfileIdBitOffsetReportsToRncTrueWithInvalid},
		{ "[6]  Unregister from Bit Offset Profile Callback",		UnregisterRncToBitOffsetCallback},
		{ "[7]  Register for Bit Offset CB(True,Valid)",			RegisterRncToBitOffsetCallbackTrueWithoutInvalid},
		{ "[8]  Send Bit Offset TPM1 [he] (state:ADT_PAM)",			SendBitOffsetTestTpm1},
		{ "[9]  Check Bit Offset Reports(True,Valid)",				CheckProfileIdBitOffsetReportsToRncTrueWithoutInvalid},
		{ "[10]  Unregister from Bit Offset Profile Callback",		UnregisterRncToBitOffsetCallback},
		{ "[11]  Register for Bit Offset CB(All,Invalid)",			RegisterRncToBitOffsetCallbackAllWithInvalid},
		{ "[12]  Resend Bit Offset TPM [he] (state:ADT_PAM)",		SendBitOffsetTestTpm},
		{ "[13]  Check Bit Offset Reports(All,Invalid)",			CheckProfileIdBitOffsetReportsToRncAllWithInvalid},
		{ "[14]  Unregister from Bit Offset Profile Callback",		UnregisterRncToBitOffsetCallback},
		{ "[15]  Register for Bit Offset CB(All,Valid)",			RegisterRncToBitOffsetCallbackAllWithoutInvalid},
		{ "[16]  Resend Bit Offset TPM1 [he] (state:ADT_PAM)",		SendBitOffsetTestTpm1},
		{ "[17]  Check Bit Offset Reports(All,Valid)",				CheckProfileIdBitOffsetReportsToRncAllWithoutInvalidTpm1},
		{ "[18]  Resend Bit Offset TPM [he] (state:ADT_PAM)",		SendBitOffsetTestTpm},
		{ "[19]  Check Bit Offset Reports(All,Valid)",				CheckProfileIdBitOffsetReportsToRncAllWithoutInvalidTpm},
		{ "[20]  Unregister from Bit Offset Profile Callback",		UnregisterRncToBitOffsetCallback},
		{ "[21]  Register for Bit Offset CB(True,Valid)",			RegisterRncToBitOffsetCallbackFalseWithoutInvalid},
		{ "[22]  Send Bit Offset TPM1 [he] (state:ADT_PAM)",		SendBitOffsetTestTpm1},
		{ "[23]  Check Bit Offset Reports(True,Valid)",				CheckProfileIdBitOffsetReportsToRncFalseWithoutInvalid},
		{ "[24]  Unregister from Bit Offset Profile Callback",		UnregisterRncToBitOffsetCallback},
		{ "[25]  Resend Bit Offset TPM [he] (state:ADT_PAM)",		SendBitOffsetTestTpm},
		{ "[26]  Verify No Bit Offset Reports when unregistered",	CheckProfileIdBitOffsetNoReports},
		{ "[27]  Terminate DPE Test",								TerminateDpeTestSuite},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_BitOffsetCbNoPamC[] = {
		{ "[1]  Init DPE Test (state:NO_ADT_NO_PAM)",				InitiateDpeTestSuite},
		{ "[3]  Register for Bit Offset CB(True,Invalid)",			RegisterRncToBitOffsetCallbackTrueWithInvalid},
		{ "[4]  Send Bit Offset TPM [he] (state:ADT_NO_PAM)",		SendBitOffsetTestTpm},
		{ "[5]  Verify No Bit Offset Reports when No PAM",			CheckProfileIdBitOffsetNoReports},
		{ "[6]  Unregister from Bit Offset Profile Callback",		UnregisterRncToBitOffsetCallback},
		{ "[7]  Terminate DPE Test",								TerminateDpeTestSuite},
		CU_TEST_INFO_NULL
};


static CU_SuiteInfo SuitesArrayCanalD1[] = {
	{DPE_TEST_1_C, Init_PrintTestNameCanalD, ATM_TEST_NULL, TestsArray_BitOffsetCbNoPamC},
  CU_SUITE_INFO_NULL
};
static CU_SuiteInfo SuitesArrayCanalD2[] = {
	{DPE_TEST_2_C, Init_PrintTestNameCanalD, ATM_TEST_NULL, TestsArray_BitOffsetCallbackC},
  CU_SUITE_INFO_NULL
};


static CU_SuiteInfo *SuitesArrayCanalD[] = {
	SuitesArrayCanalD1,
	SuitesArrayCanalD2,
  CU_SUITE_INFO_NULL
};


static const char *TestsNamesCanalD[] = {
		DPE_TEST_1_C,
		DPE_TEST_2_C,
		NULL
};


/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_AddSuite_Dpe(void)
{
	uint32_t i_ind = 0;

	CU_pSuite pSuite = NULL;
	pSuite = CU_add_suite("Set PAM processing", ATM_TEST_NULL, ATM_TEST_NULL); 
   	CU_add_test(pSuite, "Enable PAM processing in cfg", EnablePamProcess);
	
	/**************************************************/
	/* Adsmart Configuration (DPE,DPG,CAMPMAN,CARMAN) */
	/**************************************************/
	/* init the atm */
	
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(DPE_TEST_0, 4, ATM_TEST_RUN_LEVEL_INIT,
													  ATM_TEST_RUN_LEVEL_PREPARE,
													  ATM_TEST_RUN_LEVEL_ACTIVE,
													  ATM_TEST_RUN_LEVEL_PVR);
	
	/* run dpe tests */
	CU_register_suites(SuitesArray); 
    
	/* term the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(DPE_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);
     
	/*************************************************/
	/* CanalD Configuration (No Campaign Processing) */
	/*************************************************/
	pSuite = CU_add_suite("DPE Set CanalD Config", ATM_TEST_NULL, ATM_TEST_NULL); 
   	CU_add_test(pSuite, "DPE Set CanalD Config", EnableCanalDConfiguration);


	for(i_ind = 0; i_ind < ( (sizeof(SuitesArrayCanalD) / sizeof(void *)) - 1 ); i_ind++)
	{
		strncpy(runLevelTestStrInit[i_ind],DPE_TEST_0_C,strlen(DPE_TEST_0_C) );
		strncpy(runLevelTestStrTerm[i_ind],DPE_TEST_99_C,strlen(DPE_TEST_99_C) );

		runLevelTestStrInit[i_ind][4] = '0'+i_ind+1;
		runLevelTestStrTerm[i_ind][4] = '0'+i_ind+1;

		/* init the atm */
		ATM_TEST_RUNLEVEL_ChangeLevelSuite(runLevelTestStrInit[i_ind], 3, ATM_TEST_RUN_LEVEL_INIT,
														  ATM_TEST_RUN_LEVEL_PREPARE,
														  ATM_TEST_RUN_LEVEL_ACTIVE);

		/* run dpe tests */
		CU_register_suites(SuitesArrayCanalD[i_ind]); 

		/* term the atm */
		ATM_TEST_RUNLEVEL_ChangeLevelSuite(runLevelTestStrTerm[i_ind], 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);
	}


	/*******************************************************************/
	/* Return to Adsmart Configuration (Including Campaign Processing) */
	/*******************************************************************/
	pSuite = CU_add_suite("DPE Return to Adsmart Config", ATM_TEST_NULL, ATM_TEST_NULL); 
   	CU_add_test(pSuite, "DPE Return to Adsmart Config", DisableCanalDConfiguration);


}

void ATM_TEST_AddSuite_Dpe_Lowpower(void)
{
    /* init the atm */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite(DPE_LP_TEST_0, 5, ATM_TEST_RUN_LEVEL_INIT,
                                                        ATM_TEST_RUN_LEVEL_PREPARE,
                                                        ATM_TEST_RUN_LEVEL_ACTIVE,
                                                        ATM_TEST_RUN_LEVEL_PVR,
                                                        ATM_TEST_RUN_LEVEL_LOWPOWER);
    /* run dpe tests */
    CU_register_suites(LowpowerSuitesArray); 
    /* term the atm */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite(DPE_LP_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);
}


/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static int Init_PrintTestName(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Init_PrintTestName)
	static int i=0;
 
	if (TestsNames[i] != NULL)
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_1("Start Test - %s", TestsNames[i]);
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		i++;
	}
	else
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_0("Start Unknown Test");
		ATM_TEST_LOG_MIL_0("----------------------------------------");
	}
	return(0);
}

static int Init_PrintTestNameLowpower(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Init_PrintTestNameLowpower)
	static int i=0;
 
	if (LowpowerTestsNames[i] != NULL)
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_1("Start Test - %s", LowpowerTestsNames[i]);
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		i++;
	}
	else
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_0("Start Unknown Test");
		ATM_TEST_LOG_MIL_0("----------------------------------------");
	}
	return(0);
}

/*****************************************************************************/
/***********************		Test functions	 	   ***********************/
/*****************************************************************************/
/*---------------------------------------------------------------------------*/
static int Init_PrintTestNameCanalD(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(Init_PrintTestNameCanalD)
	static int i=0;
 
	if (TestsNamesCanalD[i] != NULL)
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_1("Start Test - %s", TestsNamesCanalD[i]);
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		i++;
	}
	else
	{
		ATM_TEST_LOG_MIL_0("----------------------------------------");
		ATM_TEST_LOG_MIL_0("Start Unknown Test");
		ATM_TEST_LOG_MIL_0("----------------------------------------");
	}
	return(0);
}


/*---------------------------------------------------------------------------*/
static void EnablePamProcess(void)
{
	ATM_TEST_UTILS_SetConfigLaunch2(true);
}

/*---------------------------------------------------------------------------*/
static void EnableCanalDConfiguration(void)
{
	ATM_TEST_UTILS_Set_Project_Configuration(E_ATM_TEST_UTILS_PROJECT_SETUP_CANALD);
}

/*---------------------------------------------------------------------------*/
static void DisableCanalDConfiguration(void)
{
	ATM_TEST_UTILS_Set_Project_Configuration(E_ATM_TEST_UTILS_PROJECT_SETUP_ADSMART);
}


/*---------------------------------------------------------------------------*/
static void EvaluateRuleByID(uint16_t id, bool is_true, ATM_TEST_INPUT_TPT_RECORD *pTPT_RecordList)
{
	uint16_t i;
	for(i=0; pTPT_RecordList[i].target_profile_id != ATM_TEST_INPUT_ILLIGAL_TARGET_PROFILE_ID; i++)
	{
		if(pTPT_RecordList[i].target_profile_id == id)
		{
			if (is_true == true)
			{
				EvaluateTargetProfileExpression_true(&(pTPT_RecordList[i]));
			}
			else
			{
				EvaluateTargetProfileExpression_false(&(pTPT_RecordList[i]));
			}
			break;
		}
	}
}
/*---------------------------------------------------------------------------*/
static void CallDPEErrorStates(void)
{
	SYSTEM_STATUS status;
	bool is_fulfilled;
	ATMLIB_MSG msg;
	
	status = DPE_EvaluateTargetProfileExpression(1234U, &is_fulfilled);
	CU_ASSERT(status == DPE_STATUS_PROFILE_NOT_AVAILABLE);
	
	/*status OK, but covers a branch*/
	status = DPE_RegisterNotifyFunc(NULL);
	CU_ASSERT(status == DPE_STATUS_OK);
	
	/*invalid type, just for the default*/
	DPE_NotifyEvent(DPE_STATE_ADT_PAM+1U);

	msg.msg_class = (E_DPE_MSG_CLASS_MANAGER_TEST+1U);
	/* non matching message type*/
	DPE_MGR_HandleMessage(&msg);
}
/*---------------------------------------------------------------------------*/

static void InitiateEnabledState(void)
{
	ATM_TEST_INPUT_CA_DATA_SetEnabled(true);
	ATM_TEST_INPUT_CA_DATA_SetCardPaired(true);
	
	CurrentADTVersion = 0;
	CurrentTPTVersion = 1;
	
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void TerminateEnabledState(void)
{
	ATM_TEST_INPUT_CA_DATA_SetEnabled(false);
	ATM_TEST_Time_Delay(3, 0);
	
	/*Clean all info in PREFS*/
	NoPAMInPREFSSetup();
}

/*---------------------------------------------------------------------------*/
static void InitiateDpeTestSuite(void)
{
	CurrentADTVersion = 0;
	CurrentTPTVersion = 1;
	
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void TerminateDpeTestSuite(void)
{
	ATM_TEST_Time_Delay(3, 0);
}
/*---------------------------------------------------------------------------*/
static void CARegionBitsSetup(void)
{
	ATM_TEST_INPUT_CA_DATA_SetEnabled(true);
	ATM_TEST_INPUT_CA_DATA_SetCardPaired(true);
	ATM_TEST_INPUT_CA_DATA_SendCaData(ATM_TEST_CA_SERVICE_IDS_DEF_data, ATM_TEST_CA_REGION_BITS_DEF_data_1);
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void CARegionBitsSetup2(void)
{
	ATM_TEST_INPUT_CA_DATA_SetEnabled(true);
	ATM_TEST_INPUT_CA_DATA_SetCardPaired(true);
	ATM_TEST_INPUT_CA_DATA_SendCaData(ATM_TEST_CA_SERVICE_IDS_DEF_data, ATM_TEST_CA_REGION_BITS_DEF_data_2);
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void CARegionBitsSetupNoCard(void)
{
	ATM_TEST_INPUT_CA_DATA_SetCardPaired(false);
	ATM_TEST_INPUT_CA_DATA_SetEnabled(true);
	ATM_TEST_INPUT_CA_DATA_SendCaData(ATM_TEST_CA_SERVICE_IDS_DEF_data, ATM_TEST_CA_REGION_BITS_DEF_data_1);
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void CARegionBitsSetupNotPaired(void)
{
	ATM_TEST_INPUT_CA_DATA_SetCardPaired(false);
	ATM_TEST_INPUT_CA_DATA_SetEnabled(true);
	ATM_TEST_INPUT_CA_DATA_SendCaData(ATM_TEST_CA_SERVICE_IDS_DEF_data, ATM_TEST_CA_REGION_BITS_DEF_data_1);
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void SetDisabled(void)
{
	ATM_TEST_INPUT_CA_DATA_SetEnabled(false);
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void SetEnabled(void)
{
	ATM_TEST_INPUT_CA_DATA_SetEnabled(true);
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void SendCARegionBits(void)
{
	ATM_TEST_INPUT_CA_DATA_SendCaData(ATM_TEST_CA_SERVICE_IDS_DEF_data, ATM_TEST_CA_REGION_BITS_DEF_data_1);
}

/*---------------------------------------------------------------------------*/
static void SendCARegionBits2(void)
{
	ATM_TEST_INPUT_CA_DATA_SendCaData(ATM_TEST_CA_SERVICE_IDS_DEF_data, ATM_TEST_CA_REGION_BITS_DEF_data_2);
}

/*---------------------------------------------------------------------------*/
static void SendCAServiceID(void)
{
	ATM_TEST_INPUT_CA_DATA_SendCaData(ATM_TEST_CA_SERVICE_IDS_DEF_data, ATM_TEST_CA_REGION_BITS_DEF_data_2);
}

/*---------------------------------------------------------------------------*/
static void SendTpm1(void)
{
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions;
	
	SetTPMVersions(TPM_ADT_VER1, CurrentTPTVersion, &tpm_versions);

    tpm_versions.qmt_is_new = true;
    
	ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_RecordList1,
							   ATM_TEST_TPT_DEF_RecordList,
                               ATM_TEST_QMT_Table_no_data,
							   &tpm_versions);
	CurrentADTVersion = (uint8_t)TPM_ADT_VER1;
	
}

/*---------------------------------------------------------------------------*/
static void SendTpm2(void)
{
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions;

	SetTPMVersions(TPM_ADT_VER2, CurrentTPTVersion, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_RecordList2,
							   ATM_TEST_TPT_DEF_RecordList,
                               NULL,
							   &tpm_versions);	

	CurrentADTVersion = (uint8_t)TPM_ADT_VER2;
}

/*---------------------------------------------------------------------------*/
static void SendTpm3(void)
{
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions;

	SetTPMVersions(TPM_ADT_VER3, CurrentTPTVersion, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_RecordList3,
							   ATM_TEST_TPT_DEF_RecordList,
                               NULL,
							   &tpm_versions);

	CurrentADTVersion = (uint8_t)TPM_ADT_VER3;		
}

/*---------------------------------------------------------------------------*/
static void SendMultiTptTpm(void)
{
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions;
	/* For Multi-TPT TPM */
	ATM_TEST_INPUT_TPT_RECORD   *tpt_parts_arr[2] = {ATM_TEST_TPT_Part1_DEF_RecordList, ATM_TEST_TPT_Part2_DEF_RecordList};	

	SetTPMVersions(TPM_ADT_VER1, CurrentTPTVersion, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendMultiTptTpm(E_ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER_ADT_FIRST, ATM_TEST_ADT_RecordList1, tpt_parts_arr, 2, &tpm_versions);

	CurrentADTVersion = (uint8_t)TPM_ADT_VER1;
}
/*---------------------------------------------------------------------------*/
static void SendCorruptedTpmOk(void)
{
	/* For Corrupted TPM tests, this TPM is ok, rule 1 is true */
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions;

	SetTPMVersions(TPM_ADT_VER1, CurrentTPTVersion++, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_CorruptedRecordListOk,
							   ATM_TEST_TPT_DEF_CorruptedRecordListOk,
                               NULL,
							   &tpm_versions);

	CurrentADTVersion = (uint8_t)TPM_ADT_VER3;		
}

/*---------------------------------------------------------------------------*/
static void SendCorruptedTpmOk1(void)
{
	/* For Corrupted TPM tests, this TPM is ok, rule 1 is false */
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions;

	SetTPMVersions(TPM_ADT_VER1, CurrentTPTVersion++, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_CorruptedRecordListOk,
							   ATM_TEST_TPT_DEF_CorruptedRecordListOk1,
                               NULL,
							   &tpm_versions);

	CurrentADTVersion = (uint8_t)TPM_ADT_VER2;		
}

/*---------------------------------------------------------------------------*/
static void SendCorruptedTpmAdt(void)
{
	/* For Corrupted TPM tests, Corrupted ADT (TPT is still processed and rule 1 is false) */
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions;

	SetTPMVersions(TPM_ADT_VER2, CurrentTPTVersion++, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_CorruptedRecordListFail,
							   ATM_TEST_TPT_DEF_CorruptedRecordListOk1,
                               NULL,
							   &tpm_versions);

	CurrentADTVersion = (uint8_t)TPM_ADT_VER3;		
}
/*---------------------------------------------------------------------------*/
static void SendCorruptedTpmTpt(void)
{
	/* For Corrupted TPM tests, Corrupted TPT rule 1 */
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions;

	SetTPMVersions(TPM_ADT_VER3, CurrentTPTVersion++, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_CorruptedRecordListOk,
							   ATM_TEST_TPT_DEF_CorruptedRecordListFail,
                               NULL,
							   &tpm_versions);

	CurrentADTVersion = (uint8_t)TPM_ADT_VER1;		
}


/*---------------------------------------------------------------------------*/
static void SendBitOffsetTestTpm(void)
{
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions;
	int tpt_version = CurrentTPTVersion+1;

	SetTPMVersions(TPM_ADT_VER1, tpt_version, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_RecordList4,
							   ATM_TEST_TPT_DEF_RecordList2,
                               NULL,
							   &tpm_versions);
	CurrentADTVersion = (uint8_t)TPM_ADT_VER1;
	
}
/*---------------------------------------------------------------------------*/
static void SendBitOffsetTestTpm1(void)
{
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions;
	int tpt_version = CurrentTPTVersion+1;

	SetTPMVersions(TPM_ADT_VER1, tpt_version, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_RecordList4,
							   ATM_TEST_TPT_DEF_RecordList3,
                               NULL,
							   &tpm_versions);
	CurrentADTVersion = (uint8_t)TPM_ADT_VER1;
	
}

/*---------------------------------------------------------------------------*/
static void ResendTPM(void)
{
	ATM_TEST_Time_Delay(0, 500);
	ATM_TEST_INPUT_TPM_ReSendTpm();
}

/*---------------------------------------------------------------------------*/
static void NoPAMInPREFSSetup(void)
{
	ATM_TEST_INPUT_PAM_SetPAMInPREFS(NULL, 0);
	ATM_TEST_Time_Delay(1, 0);
}

/*---------------------------------------------------------------------------*/
static void PAMInPREFSSetup(void)
{
	ATM_TEST_INPUT_PAM_SetPAMInPREFS(ATM_TEST_PAM_data1, PAM_VER1);
	ATM_TEST_Time_Delay(5, 0);
}

/*---------------------------------------------------------------------------*/
static void SendPAM1(void)
{
	PAMVersion = PAM_VER1;
	ATM_TEST_INPUT_PAM_SendPam(ATM_TEST_PAM_data1, PAMVersion);
}

/*---------------------------------------------------------------------------*/
static void SendPAM2(void)
{
	PAMVersion = PAM_VER2;
	ATM_TEST_INPUT_PAM_SendPam(ATM_TEST_PAM_data2, PAMVersion);
}

/*---------------------------------------------------------------------------*/
static void SendPAM3(void)
{
	/*empty PAM*/
	PAMVersion = PAM_VER3;
	ATM_TEST_INPUT_PAM_SendPam(ATM_TEST_PAM_empty, PAMVersion);
}

/*---------------------------------------------------------------------------*/
static void SendCorruptedPAM1(void)
{
	ATM_TEST_INPUT_PAM_SendCorruptedPam(ATM_TEST_PAM_data1, E_PAM_CORRUPT_TYPE_LENGTH_LESS);
}
/*---------------------------------------------------------------------------*/
static void SendCorruptedPAM2(void)
{
	ATM_TEST_INPUT_PAM_SendCorruptedPam(ATM_TEST_PAM_data1, E_PAM_CORRUPT_TYPE_LENGTH_MORE);
}
/*---------------------------------------------------------------------------*/
static void SendCorruptedPAM3(void)
{
	ATM_TEST_INPUT_PAM_SendCorruptedPam(ATM_TEST_PAM_data1, E_PAM_CORRUPT_TYPE_LENGTH_LESS_THAN_MIN);
}
/*---------------------------------------------------------------------------*/
static void SendCorruptedPAM4(void)
{
	ATM_TEST_INPUT_PAM_SendCorruptedPam(ATM_TEST_PAM_data1, E_PAM_CORRUPT_TYPE_SYNTAX_ILLEGAL);
}
/*---------------------------------------------------------------------------*/
static void SendCorruptedPAM5(void)
{
	ATM_TEST_INPUT_PAM_SendCorruptedPam(ATM_TEST_PAM_data1, E_PAM_CORRUPT_TYPE_ATTRIBUTES_NUM_LESS);
}
/*---------------------------------------------------------------------------*/
static void SendCorruptedPAM6(void)
{
	ATM_TEST_INPUT_PAM_SendCorruptedPam(ATM_TEST_PAM_data1, E_PAM_CORRUPT_TYPE_ATTRIBUTES_NUM_MORE);
}
/*---------------------------------------------------------------------------*/
static void EvaluateTargetProfileExpression_true(ATM_TEST_INPUT_TPT_RECORD	*tpt_record_definition)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(EvaluateTargetProfileExpression_true)
	SYSTEM_STATUS	status;
	bool			is_fulfilled;

	ATM_TEST_LOG_REPORT_2("[target_profile_id: %d] Rule: %s\n", tpt_record_definition->target_profile_id, 
																tpt_record_definition->expression);
	status = DPE_EvaluateTargetProfileExpression(tpt_record_definition->target_profile_id, &is_fulfilled);
	CU_ASSERT(status == DPE_STATUS_OK);
	CU_ASSERT(is_fulfilled == true);

	ATM_TEST_LOG_REPORT_1("is fulfilled = %d", is_fulfilled);
}

/*---------------------------------------------------------------------------*/
static void EvaluateTargetProfileExpression_false(ATM_TEST_INPUT_TPT_RECORD	*tpt_record_definition)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(EvaluateTargetProfileExpression_false)
	SYSTEM_STATUS	status;
	bool			is_fulfilled;

	ATM_TEST_LOG_REPORT_2("[target_profile_id: %d] Rule: %s\n", tpt_record_definition->target_profile_id, 
																tpt_record_definition->expression);
	status = DPE_EvaluateTargetProfileExpression(tpt_record_definition->target_profile_id, &is_fulfilled);
	CU_ASSERT(status == DPE_STATUS_OK);
	CU_ASSERT(is_fulfilled == false);

	ATM_TEST_LOG_REPORT_1("is fulfilled = %d", is_fulfilled);
}

/*---------------------------------------------------------------------------*/
static void EvaluationFails(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(EvaluationFails)
	SYSTEM_STATUS	status;
	bool			is_fulfilled;

	ATM_TEST_LOG_REPORT_2("[target_profile_id: %d] Rule: %s\n", ATM_TEST_TPT_DEF_RecordList[1].target_profile_id,
																ATM_TEST_TPT_DEF_RecordList[1].expression);
	status = DPE_EvaluateTargetProfileExpression(ATM_TEST_TPT_DEF_RecordList[1].target_profile_id, &is_fulfilled);
	CU_ASSERT(status == DPE_STATUS_PROFILE_NOT_AVAILABLE);
}

/*---------------------------------------------------------------------------*/
static void EvaluationFailsStatusOK(void)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(EvaluationFailsStatusOK)
	SYSTEM_STATUS	status;
	bool			is_fulfilled;

	ATM_TEST_LOG_REPORT_2("[target_profile_id: %d] Rule: %s\n", ATM_TEST_TPT_DEF_RecordList[1].target_profile_id,
																ATM_TEST_TPT_DEF_RecordList[1].expression);
	status = DPE_EvaluateTargetProfileExpression(ATM_TEST_TPT_DEF_RecordList[1].target_profile_id, &is_fulfilled);
	CU_ASSERT(is_fulfilled == false);
	CU_ASSERT(status == DPE_STATUS_OK);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule1True(void)
{
	EvaluateRuleByID(1, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule1Fail(void)
{
	EvaluateRuleByID(1, false, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule2True(void)
{
	EvaluateRuleByID(2, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule3True(void)
{
	EvaluateRuleByID(3, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule4True(void)
{
	EvaluateRuleByID(4, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule5True(void)
{
	EvaluateRuleByID(5, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule6True(void)
{
	EvaluateRuleByID(6, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule7True(void)
{
	EvaluateRuleByID(7, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule8True(void)
{
	EvaluateRuleByID(8, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule9True(void)
{
	EvaluateRuleByID(9, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule10True(void)
{
	EvaluateRuleByID(10, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule11True(void)
{
	EvaluateRuleByID(11, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule11False(void)
{
	EvaluateRuleByID(11, false, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule12True(void)
{
	EvaluateRuleByID(12, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule13True(void)
{
	EvaluateRuleByID(13, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule14True(void)
{
	EvaluateRuleByID(14, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule15False(void)
{
	EvaluateRuleByID(15, false, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateRule16True(void)
{
	EvaluateRuleByID(16, true, ATM_TEST_TPT_DEF_RecordList);
}

/*---------------------------------------------------------------------------*/
static void EvaluateCorruptedTestRule1True(void)
{
	EvaluateRuleByID(1, true, ATM_TEST_TPT_DEF_CorruptedRecordListOk);
}

/*---------------------------------------------------------------------------*/
static void EvaluateCorruptedTestRule1True1(void)
{
	EvaluateRuleByID(1, true, ATM_TEST_TPT_DEF_CorruptedRecordListOk1);
}

/*---------------------------------------------------------------------------*/
static void EvaluateCorruptedTestRule1Fail(void)
{
	EvaluateRuleByID(1, false, ATM_TEST_TPT_DEF_CorruptedRecordListOk1);
}

/*---------------------------------------------------------------------------*/
static void SetTPMVersions(uint8_t adt_ver, uint8_t tpt_ver, ATM_TEST_INPUT_TPM_VERSIONS *tpm_versions)
{
	if (CurrentADTVersion != adt_ver)
	{
		tpm_versions->adt_is_new = true;
	}
	else
	{
		tpm_versions->adt_is_new = false;
	}
	
	if (CurrentTPTVersion != tpt_ver)
	{
		tpm_versions->tpt_is_new = true;
	}
	else
	{
		tpm_versions->tpt_is_new = false;
	}

    /* Legacy code did not contain a QMT, but still the qmt new version flag need initialising. */
    tpm_versions->qmt_is_new = false;
}	

/*---------------------------------------------------------------------------*/
static void RegisterRncToBitOffsetCallbackTrueWithInvalid(void)
{
	RNC_STUB_RegisterToAtmBitOffsetProfileCb(ATM_PROFILE_EXPRESSION_UPDATE_MODE_TRUE, true);
}
/*---------------------------------------------------------------------------*/
static void RegisterRncToBitOffsetCallbackAllWithInvalid(void)
{
	RNC_STUB_RegisterToAtmBitOffsetProfileCb(ATM_PROFILE_EXPRESSION_UPDATE_MODE_ALL, true);
}
/*---------------------------------------------------------------------------*/
static void RegisterRncToBitOffsetCallbackTrueWithoutInvalid(void)
{
	RNC_STUB_RegisterToAtmBitOffsetProfileCb(ATM_PROFILE_EXPRESSION_UPDATE_MODE_TRUE, false);
}
/*---------------------------------------------------------------------------*/
static void RegisterRncToBitOffsetCallbackFalseWithoutInvalid(void)
{
	RNC_STUB_RegisterToAtmBitOffsetProfileCb(ATM_PROFILE_EXPRESSION_UPDATE_MODE_FALSE, false);
}
/*---------------------------------------------------------------------------*/
static void RegisterRncToBitOffsetCallbackAllWithoutInvalid(void)
{
	RNC_STUB_RegisterToAtmBitOffsetProfileCb(ATM_PROFILE_EXPRESSION_UPDATE_MODE_ALL, false);
}

/*---------------------------------------------------------------------------*/
static void UnregisterRncToBitOffsetCallback(void)
{
	RNC_STUB_UnregisterToAtmBitOffsetProfileCb();
}

/*---------------------------------------------------------------------------*/
static void CheckProfileIdBitOffsetReportsToRncTrueWithInvalid(void)
{
    bool rnc_status;
	uint8_t bit_offset_value = 0xFF;
	uint32_t l_NumOfReports = RNC_STUB_GetNumberOfBitOffsetReports();

	CU_ASSERT(l_NumOfReports == 6);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(1, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0xff);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(2, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x1);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(3, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(4, &bit_offset_value);
	CU_ASSERT(rnc_status == false);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(5, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0xff);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(6, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x3);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(7, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(8, &bit_offset_value);
	CU_ASSERT(rnc_status == false);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(9, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0xff);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(10, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x5);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(11, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(12, &bit_offset_value);
	CU_ASSERT(rnc_status == false);

}

/*---------------------------------------------------------------------------*/
static void CheckProfileIdBitOffsetReportsToRncTrueWithoutInvalid(void)
{
    bool rnc_status;
	uint8_t bit_offset_value = 0xFF;
	uint32_t l_NumOfReports = RNC_STUB_GetNumberOfBitOffsetReports();

	CU_ASSERT(l_NumOfReports == 2);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(1, &bit_offset_value); /* true, invalid */
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(2, &bit_offset_value); /* false, valid */
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(3, &bit_offset_value);  /* true, invalid */
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(4, &bit_offset_value);
	CU_ASSERT(rnc_status == false);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(5, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(6, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x3);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(7, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(8, &bit_offset_value);
	CU_ASSERT(rnc_status == false);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(9, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(10, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x5);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(11, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(12, &bit_offset_value);
	CU_ASSERT(rnc_status == false);

}

/*---------------------------------------------------------------------------*/
static void CheckProfileIdBitOffsetReportsToRncFalseWithoutInvalid(void)
{
    bool rnc_status;
	uint8_t bit_offset_value = 0xFF;
	uint32_t l_NumOfReports = RNC_STUB_GetNumberOfBitOffsetReports();

	CU_ASSERT(l_NumOfReports == 4);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(1, &bit_offset_value); /* true, invalid */
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(2, &bit_offset_value); /* false, valid */
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x7);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(3, &bit_offset_value);  /* true, invalid */
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(4, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x2);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(5, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(6, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(7, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(8, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x4);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(9, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(10, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(11, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(12, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x6);

}


/*---------------------------------------------------------------------------*/
static void CheckProfileIdBitOffsetReportsToRncAllWithInvalid(void)
{
    bool rnc_status;
	uint8_t bit_offset_value = 0xFF;
	uint32_t l_NumOfReports = RNC_STUB_GetNumberOfBitOffsetReports();

	CU_ASSERT(l_NumOfReports == 12);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(1, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0xff);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(2, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x1);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(3, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0xff);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(4, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x2);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(5, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0xff);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(6, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x3);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(7, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0xff);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(8, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x4);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(9, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0xff);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(10, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x5);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(11, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0xff);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(12, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x6);

}

/*---------------------------------------------------------------------------*/
static void CheckProfileIdBitOffsetReportsToRncAllWithoutInvalidTpm(void)
{
    bool rnc_status;
	uint8_t bit_offset_value = 0xFF;
	uint32_t l_NumOfReports = RNC_STUB_GetNumberOfBitOffsetReports();

	CU_ASSERT(l_NumOfReports == 6);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(1, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(2, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x1);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(3, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(4, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x2);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(5, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(6, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x3);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(7, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(8, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x4);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(9, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(10, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x5);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(11, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(12, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x6);

}

/*---------------------------------------------------------------------------*/
static void CheckProfileIdBitOffsetReportsToRncAllWithoutInvalidTpm1(void)
{
    bool rnc_status;
	uint8_t bit_offset_value = 0xFF;
	uint32_t l_NumOfReports = RNC_STUB_GetNumberOfBitOffsetReports();

	CU_ASSERT(l_NumOfReports == 6);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(1, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(2, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x7);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(3, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(4, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x2);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(5, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(6, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x3);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(7, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(8, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x4);

	rnc_status = RNC_STUB_ReadProfileIdBitOffset(9, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(10, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x5);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(11, &bit_offset_value);
	CU_ASSERT(rnc_status == false);
	rnc_status = RNC_STUB_ReadProfileIdBitOffset(12, &bit_offset_value);
	CU_ASSERT(rnc_status == true);
	CU_ASSERT(bit_offset_value == 0x6);

}
/*---------------------------------------------------------------------------*/
static void CheckProfileIdBitOffsetNoReports(void)
{
	uint32_t l_NumOfReports = RNC_STUB_GetNumberOfBitOffsetReports();
	CU_ASSERT(l_NumOfReports == 0);
	return;
}

