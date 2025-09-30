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

#include "dpe_api.h"
#include "atm_test_dpe_profile_definitions.h"
#include "atm_test_input_tpm.h"
#include "atm_test_input_pam.h"
#include "atm_test_input_ca_data.h"

#include "atm_test_utils.h"
/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define DPE_TEST_0			"[1.11.0]  Init the atm (set run level to PVR)"
#define DPE_TEST_99			"[1.11.99] Shutdown the atm (set run level to Shutdown)"

#define DPE_TEST_1			"[1.11.1] Test Enable / Disable"
#define DPE_TEST_2			"[1.11.2] Test SM: None->Enable->ADT_NO_PAM->ADT_PAM->Disable"
#define DPE_TEST_3			"[1.11.3] Test SM: None->Enable->PAM_NO_ADT->ADT_PAM->Disable"
#define DPE_TEST_4			"[1.11.4] Check complex rule parsing"
#define DPE_TEST_5			"[1.11.5] Check Multi-TPTs TPM"
#define DPE_TEST_6			"[1.11.6] Check Service IDs"
#define DPE_TEST_7			"[1.11.7] Test Corrupted TPM "
//TBD
#define DPE_TEST_8			"[1.11.8] Check Error cases"

#define TPM_ADT_VER1		1
#define TPM_ADT_VER2		2
#define TPM_ADT_VER3		3

#define PAM_VER1			1
#define PAM_VER2			2
#define PAM_VER3			3
/*****************************************************************************\
  \Variables
\*****************************************************************************/

static uint8_t CurrentADTVersion = 0;
static uint8_t CurrentTPTVersion = 1;
static uint8_t PAMVersion        = 0; //important - max val is 7!!!*/


/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static int Init_PrintTestName(void);

static void DisablePamProcess(void);
static void EnablePamProcess(void);

static void TerminateEnabledState(void);
static void InitiateEnabledState(void);


static void SendTpm1(void);
static void SendTpm2(void);
static void SendTpm3(void);
static void SendCorruptedTpmOk(void);
static void SendCorruptedTpmAdt(void);
static void SendCorruptedTpmTpt(void);
static void SendMultiTptAdtFirstTpm(void);
static void SendMultiTptAdtLastTpm(void);
static void SendMultiTptAdtInbetweenTpm(void);
static void ResendTPM(void);
static void SetTPMVersions(uint8_t adt_ver,uint8_t tpt_ver, ATM_TEST_INPUT_TPM_VERSIONS *tpm_versions);

static void NoPAMInPREFSSetup(void);
static void PAMInPREFSSetup(void);

static void SendCARegionBits(void);
static void SendCARegionBits2(void);

static void SendCAServiceID(void);

static void EvaluateTargetProfileExpression_true(ATM_TEST_INPUT_TPT_RECORD	*tpt_record_definition);
static void EvaluateTargetProfileExpression_false(ATM_TEST_INPUT_TPT_RECORD	*tpt_record_definition);

static void EvaluateRule1True(void);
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
static void EvaluateRule12True(void);

static void EvaluateRule11False(void);
static void EvaluateCorruptedTestRule10True(void);
static void EvaluateCorruptedTestRule10Fail(void);

static void EvaluationFails(void);
static void EvaluationFailsStatusOK(void);

static void CARegionBitsSetup(void);
static void CARegionBitsSetup2(void);
static void CARegionBitsSetupNoCard(void);
static void CARegionBitsSetupNotPaired(void);

static void SetDisabled(void);
static void SetEnabled(void);

static void EvaluateRuleByID(uint16_t id, bool is_true, ATM_TEST_INPUT_TPT_RECORD *pTPT_RecordList);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_EnableDisable[] = {
		{ "[1.1]  Set Region bits to no card configuration",			CARegionBitsSetupNoCard},
		{ "[1.2]  Send TPM 1",										SendTpm1},
		{ "[1.3]  Evaluation fails",									EvaluationFails},
		{ "[1.4]  Set Region bits to card not paired configuration",	CARegionBitsSetupNotPaired},
		{ "[1.5]  Send TPM 1",										SendTpm1},
		{ "[1.6]  Evaluation fails",									EvaluationFails},
		{ "[1.7]  Set Region bits to paired card configuration",		CARegionBitsSetup},
		{ "[1.8]  Set DPE disabled",									SetDisabled},
		{ "[1.9]  Send TPM 1",										SendTpm1},
		{ "[1.10] Evaluation fails",									EvaluationFails},
		{ "[1.11] Set DPE enabled",									SetEnabled},
		{ "[1.12] Send TPM 1",										SendTpm1},
		{ "[1.13] Evaluation succeeds",								EvaluateRule1True},
		{ "[1.14] Set again to card not paired configuration",		CARegionBitsSetupNotPaired},
		{ "[1.16] Evaluation succeeds",								EvaluateRule1True},
		{ "[1.17] Send TPM 1",										SendTpm1},
		{ "[1.18] Evaluation fails, status OK",						EvaluationFailsStatusOK},
		{ "[1.19] TerminateEnabledState",							TerminateEnabledState},
		
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_MainFlowADTFirst[] = {
		{ "[1.1]  Init enable state (state:NO_ADT_NO_PAM)",			InitiateEnabledState},
		{ "[1.2]  Set no PAM in PREFS",								NoPAMInPREFSSetup},
		{ "[1.3]  Set CA data",										SendCARegionBits},
		
		{ "[1.4]  Send TPM 2 - [ca,he] (state:ADT_NO_PAM)",			SendTpm2},
		{ "[1.5]  Evaluation succeeds",								EvaluateRule1True},
		
		/*event = NEW_TPM*/
		{ "[1.9]   Send TPM 1 - [ca only]",							SendTpm1},
		{ "[1.10]  Evaluate F with HE ",							EvaluateRule11False},
		{ "[1.11]  Evaluate T with HE (ca OR he)",					EvaluateRule12True},
		
		/*event = NEW_CA_REGION_BITS*/
		{ "[1.19]  Set CA data (region bits)",						SendCARegionBits2},
		{ "[1.20]  Resend TPM",										ResendTPM},
		{ "[1.21]  Evaluate F with HE ",							EvaluateRule11False},
		
		/*event = CA_SERVICE_ID (not new) */
		{ "[1.22]  Set CA data (service ID)",						SendCAServiceID},
		{ "[1.23]  Resend TPM",										ResendTPM},	
		{ "[1.24]  Evaluate F with HE ",							EvaluateRule11False},		
		
		/*End*/
		{ "[1.25] Set DPE disabled - END",							TerminateEnabledState},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_MainFlowPAMFirst[] = {
		{ "[1.1]  Init enable state  (state:NO_ADT_NO_PAM)",		InitiateEnabledState},
		{ "[1.2]  Set PAM1 in PREFS  (state:NO_ADT_PAM)",			PAMInPREFSSetup},
		{ "[1.3]  Set CA data",										SendCARegionBits},
		
		/*event = NEW_TPM*/
		{ "[1.5]  Send TPM 2 - [ca,he] (state:ADT_PAM)",			SendTpm2},
		{ "[1.6]  Evaluation succeeds",								EvaluateRule11False},
		
		/*event = NEW_TPM*/
		{ "[1.10]  Send TPM 1 - [ca only]",							SendTpm1},
		{ "[1.11]  Evaluation succeeds",							EvaluateRule11False},
		
		{ "[1.14] Set DPE disabled - END",							TerminateEnabledState},
		CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_ComplexRules[] = {
		{ "[1.1]  Init enable state (state:NO_ADT_NO_PAM)",			InitiateEnabledState},
		{ "[1.2]  Set no PAM in PREFS",								NoPAMInPREFSSetup},
		{ "[1.3]  Set CA data",										SendCARegionBits},
		{ "[1.4]  Send TPM 1 - [ca,he] (state:ADT_NO_PAM)",			SendTpm1},
		{ "[1.7] Evaluate Rule #5 (A1 LT 250 and A1 GE 245 and A3!=A1 and A1 GT 50)",	EvaluateRule5True},
		{ "[1.8] Evaluate Rule #6 (A1=0 or !0)",										EvaluateRule6True},
		{ "[1.9] Set DPE disabled - END",											TerminateEnabledState},
		CU_TEST_INFO_NULL
};


static CU_TestInfo TestsArray_MultiTptTpm[] = {
		{ "[1.1]  Init enable state (state:NO_ADT_NO_PAM)",			InitiateEnabledState},
		{ "[1.2]  Set no PAM in PREFS",								NoPAMInPREFSSetup},
		{ "[1.3]  Set CA data",										SendCARegionBits},
		{ "[1.4]  Send Multi-TPTs TPM (ADT First)",					SendMultiTptAdtFirstTpm},
		{ "[1.7]  Evaluate Rule #5 (A1 LT 250 and A1 GE 245 and A3!=A1 and A1 GT 50)",	EvaluateRule5True},
		{ "[1.8]  Evaluate Rule #6 (A1=0 or !0)",										EvaluateRule6True},
		{ "[1.9]  Send Multi-TPTs TPM (ADT In Between)",			SendMultiTptAdtInbetweenTpm},
		{ "[1.10] Evaluate Rule #5 (A1 LT 250 and A1 GE 245 and A3!=A1 and A1 GT 50)",	EvaluateRule5True},
		{ "[1.11] Evaluate Rule #6 (A1=0 or !0)",										EvaluateRule6True},
		{ "[1.12] Send Multi-TPTs TPM (ADT Last)",					SendMultiTptAdtLastTpm},
		{ "[1.13] Evaluate Rule #5 (A1 LT 250 and A1 GE 245 and A3!=A1 and A1 GT 50)",	EvaluateRule5True},
		{ "[1.14] Evaluate Rule #6 (A1=0 or !0)",										EvaluateRule6True},
		{ "[1.15] Set DPE disabled - END",											TerminateEnabledState},
		CU_TEST_INFO_NULL
};


static CU_TestInfo TestsArray_CAServiceId[] = {
		{ "[1.1] Init enable state (state:NO_ADT_NO_PAM)",										InitiateEnabledState},
		{ "[1.2] Set no PAM in PREFS",															NoPAMInPREFSSetup},
		{ "[1.3] Set CA data",																	SendCARegionBits},
		{ "[1.4] Send TPM 1 - [ca,he] (state:ADT_NO_PAM)",										SendTpm1},
		{ "[1.3] Evaluate (Service ID) Rule #7 (A5 = 1100)",									EvaluateRule7True},
		{ "[1.4] Evaluate (Service ID) Rule #8 (A5 GT 1020)",									EvaluateRule8True},
		{ "[1.5] Evaluate (Service ID) Rule #9 (A5 LT 1200)",									EvaluateRule9True},
		{ "[1.6] Evaluate (Service ID) Rule #10(A5 GTE 1064 and A5 LTE 1127 and A5!=1050 )",	EvaluateRule10True},
		{ "[1.7] Set DPE disabled - END",												 	    TerminateEnabledState},
		CU_TEST_INFO_NULL
};



static CU_TestInfo TestsArray_CorruptedTpm[] = {
		{ "[1]  Init enable state (state:NO_ADT_NO_PAM)",			InitiateEnabledState},
		{ "[2]  Set no PAM in PREFS",								NoPAMInPREFSSetup},
		{ "[3]  Send Valid TPM (Rule 10 True)",						SendCorruptedTpmOk},
		{ "[4]  Evaluate Rule 10 True",								EvaluateCorruptedTestRule10True},
		{ "[5]  Send Corrupted ADT in TPM (Rule 10 False)",			SendCorruptedTpmAdt},
		{ "[6]  Evaluate Rule 10 False - TPT still processed",		EvaluateCorruptedTestRule10Fail},
		{ "[7]  Send Corrupted TPT Rule 1 in TPM (Rule 10 True)",	SendCorruptedTpmTpt},
		{ "[8]  Evaluate Rule 10 is True - TPT still processed",	EvaluateCorruptedTestRule10True},
		{ "[9]  Send Valid TPM (Rule 10 True)",						SendCorruptedTpmOk},
		{ "[10] Evaluate Rule 10 True",								EvaluateCorruptedTestRule10True},
		{ "[11] Set DPE disabled - END",							TerminateEnabledState},
		CU_TEST_INFO_NULL
};


static CU_SuiteInfo SuitesArray[] = {
	{DPE_TEST_1, Init_PrintTestName, ATM_TEST_NULL, TestsArray_EnableDisable},
	{DPE_TEST_2, Init_PrintTestName, ATM_TEST_NULL, TestsArray_MainFlowADTFirst},
	{DPE_TEST_3, Init_PrintTestName, ATM_TEST_NULL, TestsArray_MainFlowPAMFirst},
	{DPE_TEST_4, Init_PrintTestName, ATM_TEST_NULL, TestsArray_ComplexRules},
	{DPE_TEST_5, Init_PrintTestName, ATM_TEST_NULL, TestsArray_MultiTptTpm},
	{DPE_TEST_6, Init_PrintTestName, ATM_TEST_NULL, TestsArray_CAServiceId},
	{DPE_TEST_7, Init_PrintTestName, ATM_TEST_NULL, TestsArray_CorruptedTpm},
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
		NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_AddSuite_Dpe_Launch1(void)
{
	CU_pSuite pSuite = NULL;
	pSuite = CU_add_suite("Set PAM processing", ATM_TEST_NULL, ATM_TEST_NULL); 
   	CU_add_test(pSuite, "Disable PAM processing in cfg", DisablePamProcess);
	
	/* init the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(DPE_TEST_0, 4, ATM_TEST_RUN_LEVEL_INIT,
													  ATM_TEST_RUN_LEVEL_PREPARE,
													  ATM_TEST_RUN_LEVEL_ACTIVE,
													  ATM_TEST_RUN_LEVEL_PVR);

	/* run dpe tests */
	CU_register_suites(SuitesArray); 

	/* term the atm */
	ATM_TEST_RUNLEVEL_ChangeLevelSuite(DPE_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);
	
	/*cleanup*/
	pSuite = NULL;
	pSuite = CU_add_suite("Set PAM processing", ATM_TEST_NULL, ATM_TEST_NULL); 
   	CU_add_test(pSuite, "Enable PAM processing in cfg", EnablePamProcess);
	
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

/*---------------------------------------------------------------------------*/
static void DisablePamProcess(void)
{
	ATM_TEST_UTILS_SetConfigLaunch2(false);
}

/*---------------------------------------------------------------------------*/
static void EnablePamProcess(void)
{
	ATM_TEST_UTILS_SetConfigLaunch2(true);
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

/*****************************************************************************/
/***********************		Test functions	 	   ***********************/
/*****************************************************************************/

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
	ATM_TEST_INPUT_CA_DATA_SetCardPaired(true);
	ATM_TEST_INPUT_CA_DATA_SetEnabled(false);
	ATM_TEST_Time_Delay(1, 0);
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
	
	ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_RecordList1,
							   ATM_TEST_TPT_DEF_RecordList,
                               NULL,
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
static void SendMultiTptAdtFirstTpm(void)
{
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions;
	/* For Multi-TPT TPM */
	ATM_TEST_INPUT_TPT_RECORD   *tpt_parts_arr[3] = {ATM_TEST_TPT_Part1_DEF_RecordList, ATM_TEST_TPT_Part2_DEF_RecordList, ATM_TEST_TPT_Part3_DEF_RecordList};	

	SetTPMVersions(TPM_ADT_VER1, CurrentTPTVersion, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendMultiTptTpm(E_ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER_ADT_FIRST, ATM_TEST_ADT_RecordList1, tpt_parts_arr, 3, &tpm_versions);

	CurrentADTVersion = (uint8_t)TPM_ADT_VER1;
}

/*---------------------------------------------------------------------------*/
static void SendMultiTptAdtInbetweenTpm(void)
{
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions = {true,true,false};
	/* For Multi-TPT TPM */
	ATM_TEST_INPUT_TPT_RECORD   *tpt_parts_arr[3] = {ATM_TEST_TPT_Part1_DEF_RecordList, ATM_TEST_TPT_Part2_DEF_RecordList, ATM_TEST_TPT_Part3_DEF_RecordList};	

	SetTPMVersions(TPM_ADT_VER1, CurrentTPTVersion, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendMultiTptTpm(E_ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER_ADT_IN_BETWEEN, ATM_TEST_ADT_RecordList1, tpt_parts_arr, 3, &tpm_versions);

	CurrentADTVersion = (uint8_t)TPM_ADT_VER1;
}

/*---------------------------------------------------------------------------*/
static void SendMultiTptAdtLastTpm(void)
{
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions = {true,true,false};
	/* For Multi-TPT TPM */
	ATM_TEST_INPUT_TPT_RECORD   *tpt_parts_arr[3] = {ATM_TEST_TPT_Part1_DEF_RecordList, ATM_TEST_TPT_Part2_DEF_RecordList, ATM_TEST_TPT_Part3_DEF_RecordList};	

	SetTPMVersions(TPM_ADT_VER1, CurrentTPTVersion, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendMultiTptTpm(E_ATM_TEST_INPUT_TPM_DESCRIPTORS_ORDER_ADT_LAST, ATM_TEST_ADT_RecordList1, tpt_parts_arr, 3, &tpm_versions);

	CurrentADTVersion = (uint8_t)TPM_ADT_VER1;
}
/*---------------------------------------------------------------------------*/
static void SendCorruptedTpmOk(void)
{
	/* For Corrupted TPM tests, this TPM is ok, rule 10 is true */
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions;

	SetTPMVersions(TPM_ADT_VER1, CurrentTPTVersion++, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_CorruptedRecordListOk,
							   ATM_TEST_TPT_DEF_CorruptedRecordListOk,
                               NULL,
							   &tpm_versions);

	CurrentADTVersion = (uint8_t)TPM_ADT_VER3;		
}

/*---------------------------------------------------------------------------*/
static void SendCorruptedTpmAdt(void)
{
	/* For Corrupted TPM tests, Corrupted ADT (TPT is still processed and rule 10 is false) */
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
	/* For Corrupted TPM tests, Corrupted TPT (Valid TPT rules are still processed and rule 10 is true) */
	ATM_TEST_INPUT_TPM_VERSIONS tpm_versions;

	SetTPMVersions(TPM_ADT_VER3, CurrentTPTVersion++, &tpm_versions);
	
	ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_CorruptedRecordListOk,
							   ATM_TEST_TPT_DEF_CorruptedRecordListFail,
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
}

/*---------------------------------------------------------------------------*/
static void PAMInPREFSSetup(void)
{
	ATM_TEST_INPUT_PAM_SetPAMInPREFS(ATM_TEST_PAM_data1, PAM_VER1);
}

/*---------------------------------------------------------------------------*/
static void EvaluateTargetProfileExpression_true(ATM_TEST_INPUT_TPT_RECORD	*tpt_record_definition)
{
	ATM_TEST_DEBUG_DEFINE_FUNC(EvaluateTargetProfileExpression_true)
	SYSTEM_STATUS	status;
	bool			is_fulfilled;

	ATM_TEST_LOG_REPORT_2("[1.target_profile_id: %d] Rule: %s\n", tpt_record_definition->target_profile_id, 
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

	ATM_TEST_LOG_REPORT_2("[1.target_profile_id: %d] Rule: %s\n", tpt_record_definition->target_profile_id, 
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

	ATM_TEST_LOG_REPORT_2("[1.target_profile_id: %d] Rule: %s\n", ATM_TEST_TPT_DEF_RecordList[1].target_profile_id,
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

	ATM_TEST_LOG_REPORT_2("[1.target_profile_id: %d] Rule: %s\n", ATM_TEST_TPT_DEF_RecordList[1].target_profile_id,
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
static void EvaluateCorruptedTestRule10True(void)
{
	EvaluateRuleByID(10, true, ATM_TEST_TPT_DEF_CorruptedRecordListOk);
}

/*---------------------------------------------------------------------------*/
static void EvaluateCorruptedTestRule10Fail(void)
{
	EvaluateRuleByID(10, false, ATM_TEST_TPT_DEF_CorruptedRecordListOk1);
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


