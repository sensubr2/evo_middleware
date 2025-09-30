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
#include "atm_test_debug.h"
#include "atmlib_os_wl.h"
#include "atm_api.h"

/* project include files */
#include "Basic.h"
#include "atm_test_common.h"
#include "mhc_stub.h"
#include "campman.h"
#include "campman_common.h"
#include "ingestion.h"
#include "campman_db_updater.h"
#include "campman_daily_cap_monitor.h"
#include "campman_parser.h"
#include "campman_search.h"
#include "campman_manager.h"
#include "dpe_api.h"
#include "atm_test_utils.h"
#include "atm_test_input_manifest.h"
#include "atm_test_input_tpm.h"
#include "atm_test_input_manifest_definition.h"
#include "atm_test_input_ca_data.h"
#include "atm_test_input_promo.h"
#include "atm_test_mpl_content_hooks.h"
#include "atm_test_dpe_profile_definitions.h"
#include "atm_test_input_pcat.h"
#include "pcat_cat.h"
#include "tbl_instances.h"
#include "atmlib_mpl_cat.h"
#include "atmlib_mpl_content.h"

/*****************************************************************************\
  \Definitions
\*****************************************************************************/

ATM_TEST_DEFINE_LOGGING_ID

#define CAMPMAN_TEST_0				"[13.0]  Init the atm (set run level to active)"
#define CAMPMAN_TEST_97				"[13.97] Init Post ATM components on Campman"
#define CAMPMAN_TEST_98				"[13.98] Term Post ATM components on Campman"
#define CAMPMAN_TEST_99				"[13.99] Shutdown the atm (set run level to Shutdown)"
#define CAMPMAN_TEST_1				"[13.1] Test Error APIs Use"
#define CAMPMAN_TEST_2				"[13.2] Init Campman test,set up TPM and CA data for Manifest to be accepted"
#define CAMPMAN_TEST_3				"[13.3] Test Enable / Disable"
#define CAMPMAN_TEST_4				"[13.4] Load Manifest - One Campaign"
#define CAMPMAN_TEST_5				"[13.5] Load Manifest - Ten Campaigns"
#define CAMPMAN_TEST_6				"[13.6] Load Manifest - Overflow Campaigns"
#define CAMPMAN_TEST_7				"[13.7] Load Manifest - Multiple Target Profile Campaign"
#define CAMPMAN_TEST_8				"[13.8] Reprocess Manifest"
#define CAMPMAN_TEST_9				"[13.9] Trigger manifest process cancel upon syntax error"
#define CAMPMAN_TEST_10				"[13.10] Trigger manifest process with Live Campaign"
#define CAMPMAN_TEST_11				"[13.11] Trigger manifest abort upon disable"
#define CAMPMAN_TEST_12				"[13.12] Campam - PCAT sync after disable"
#define CAMPMAN_TEST_13				"[13.13] Campaign deleted and added to CRD"
#define CAMPMAN_TEST_14				"[13.14] Campaign get the capping values from CRD"
#define CAMPMAN_TEST_15				"[13.15] CRD table-full management"
#define CAMPMAN_TEST_16				"[13.16] CRD check live campaign not added"
#define CAMPMAN_TEST_17				"[13.17] Campaign Quota"
#define CAMPMAN_TEST_18 			"[13.18] Send promo"
#define CAMPMAN_TEST_19 			"[13.19] Load Manifest - One Campaign With Copy Rotation Descriptor"
#define CAMPMAN_TEST_20 			"[13.20] Check Manifest With Parent Child Campaign"
#define CAMPMAN_TEST_21 			"[13.21] Check Manifest With Parent Child Campaign With Quota"
#define CAMPMAN_TEST_22 			"[13.22] Check Manifest With Parent with no quota and Child Campaign With Quota"
#define CAMPMAN_TEST_23 			"[13.23] Check Manifest With Multiple Modules"
#define CAMPMAN_TEST_24				"[13.24] Check Manifest With Multiple Modules With Quota"
#define CAMPMAN_TEST_25				"[13.25] Term Campman test"

#define CAMPMAN_LP_TEST_0               "[13.LP.0]  Init the atm (set run level to Lowpower)"
#define CAMPMAN_LP_TEST_93              "[13.LP.93] set run level from PVR to Lowpower"
#define CAMPMAN_LP_TEST_94              "[13.LP.94] set run level from Lowpower to PVR"
#define CAMPMAN_LP_TEST_95              "[13.LP.95] SBM comp: set run level from PVR to Lowpower"
#define CAMPMAN_LP_TEST_96              "[13.LP.96] SBM comp: set run level from Lowpower to PVR"
#define CAMPMAN_LP_TEST_97              "[13.LP.97] Init Post ATM components on Campman"
#define CAMPMAN_LP_TEST_98              "[13.LP.98] Term Post ATM components on Campman"
#define CAMPMAN_LP_TEST_99              "[13.LP.99] Shutdown the atm (set run level to Shutdown)"
#define CAMPMAN_LP_TEST_1               "[13.LP.1] Lowpower:Init Campman test,set up TPM and CA data for Manifest to be accepted"
#define CAMPMAN_LP_TEST_2               "[13.LP.2] Lowpower:Test Enable / Disable"
#define CAMPMAN_LP_TEST_3               "[13.LP.3] Lowpower:Load Manifest - Ten Campaign"
#define CAMPMAN_LP_TEST_4               "[13.LP.4] Lowpower:Load Manifest - One Campaigns"
#define CAMPMAN_LP_TEST_5               "[13.LP.5] Lowpower:Reprocess Manifest"
#define CAMPMAN_LP_TEST_6               "[13.LP.6] Lowpower:Send promo"
#define CAMPMAN_LP_TEST_7               "[13.LP.7] Lowpower:Check Manifest With Multiple Modules With Quota"
#define CAMPMAN_LP_TEST_8               "[13.LP.8] Lowpower:Term Campman test"

#define MAX_INSTANCES_PER_CAMPAIGN	10
#define SECOND_TO_DAY 24*3600

#define TEST_MAX_PROMO_DATA 128
#define NUMBER_OF_PROMO_MODULES 3
#define ONE_CAMPAIGN_MANIFEST 1
#define PARENTCHILD_QUOTA_MANIFEST 2

#define CAMPMAN_TEST_AVAIL_ID       (0U)


typedef struct PROMO_MODULE
{
    uint16_t promo_id;
    uint16_t length;
    uint8_t  *promo_byte;
}PROMO_MODULE;

typedef struct _TEST_PROMO
{
    uint16_t                number_of_promo_modules;
    uint16_t                active_promo_id;
}TEST_PROMO;

static  PROMO_MODULE promo_module[NUMBER_OF_PROMO_MODULES];
static uint8_t promo_buffer_1[1] = {0x11};
static uint8_t promo_buffer_2[2] = {0x11,0x22};
static uint8_t promo_buffer_3[3] = {0x11,0x22,0x33};


static TEST_PROMO test_promo_array;
static uint8_t     promo_data[TEST_MAX_PROMO_DATA];


/*****************************************************************************\
  \Variables
\*****************************************************************************/
static uint32_t		maxAssetsAllowed = 0;
static uint16_t		dailyCap = 0;
static uint16_t		houseHoldCap = 0;
static uint16_t		maxDailyCap = 10;
static uint16_t		maxHouseHoldCap = 100;
static uint32_t     campaignId = 20000;
static uint32_t     campaignIdFullCrd = 21000;
static uint32_t     number_of_rows_expected = 0;

static uint32_t     test_step = 0;
/*****************************************************************************\
  \Functions prototypes
\*****************************************************************************/

static int  Init_PrintTestName(void);
static int  Init_PrintLPTestName(void);
static void SetReprocessingDelayTrue(void);
static void SetReprocessingDelayFalse(void);
static void SendTpmAndCa(void);
static void SendTpm(void);
static void SendPromo(void);
static void SendTpm1(void);
static void SendNewCa(void);

static void SendOneCampaignManifest(void);
static void SendOneMultipleModuleCampaignManifest(void);
static void SendOneMultipleCampaignManifestWithQuota(void);
static void SendOneCampaigmWithFirstPromo(void);
static void SendOneCampaigmWithSecondPromo(void);
static void SendOneCampaigmWithThirdPromo(void);
static void SendOneCampaignManifestWithRoundRobinCopyRotationDesc(void);
static void SendOneCampaignManifestWithCappedCopyRotationDesc(void);
static void SendOneCampaignManifestWithDateTimeCopyRotationDesc(void);

static void OneCampaignCheckCampType(void);
static void OneCampaignCheckCampTypeWithDelay(void);
static void NineCampaignRecoveryDataCheck(void);
static void TenCampaignNotInRecoveryDataCheck(void);


static void OneCampaignCheckInstances(void);
static void SendOneCampaignManifestSyntaxError(void);
static void SendOneCampaignManifestLimitations(void);
static void SendDifferentCampaignManifestLimitations(void);
static void SetDeletionDateInThePast(void);

static void SendOneCampaignManifestNoLimitations(void);

static void CheckCampaignCappingDataAfterCrd(void);
static void CheckCampaignMaxCappingData(void);
static void CheckCampaignDeleted(void);


static void SendLiveAndSubstCampaigns(void);
static void SendTenLiveCampaignManifest(void);
static void OneCampaignCheckNotAvailableWithDelay(void);

static void SendTenCampaignManifest(void);
static void TenCampaignsCheckCampType(void);
static void MultipleModuleCampaignsCheckCampType(void);
static void TenCampaignsCheckInstances(void);
static void SendOverflowCampaignManifest(void);
static void SendOverSizedModuleCampaignManifest(void);
static void SendOverflowCampaignManifestWithQuota(void);
static void OverflowCampaignsCheckCampType(void);
static void OverflowCampaignsWithQuotaCheckCampType(void);
static void OverflowCampaignsWithQuotaNoExtendedFlagCheckCampType(void);
static void OverflowCampaignsCheckInstances(void);
static void CampaignsWithQuotaExtendedFlagTrueCheckCampType(void);
static void CampaignsWithNoQuotaExtendedFlagTrueCheckCampType(void);
static void LiveCampaignsWithQuotaExtendedFlagTrueCheckCampType(void);
static void LiveCampaignsWithQuotaExtendedFlagFalseCheckCampType(void);


static void SendMultipleTargetProfileCampaignManifest(void);
static void MultipleTargetProfileCampaignCheckInstances(void);
static void CheckCampaignNotAvailable(void);
static void CheckLiveCampaignManifest(void);

static void TestErrorsCampman(void);
static void TestNotInitializedCampman(void);

static void SetDisabled(void);
static void SetEnabled(void);

static void AddEntryInPCAT(void);
static void CallAPIsInit(void);
static void CallAPIsTerm(void);
static void RemoveEntriesFromPCAT(void);
static void CheckInstances(void);
static void ChangeCappingValues(void);
static void CheckCampaignRecoveryData(uint32_t campaign_id);
static void CheckCampaignNotInRecoveryData(uint32_t campaign_id);
static void DecrementReferenceCampaignId(void);
static void IncrementReferenceCampaignId(void);

static void SetCampaignNotRecoverable(void);
static void FillCrd(void);
static void ObsoleteAllRowsInCrd(void);
static void CheckCrd(void);
static void ObsoleteOneRowInCrd(void);
static void MakeThreeExpirationDatesOlder(void);
static void SetExpectedRowsToOne(void);
static void SetExpectedRowsToZero(void);


static void SendTpmWithQmtNewVer1(void);
static void SendTpmWithQmtSameVer(void);
static void SendTpmWithQmtNewVer2(void);
static void SendTpmWithQmt2NewVer2(void);


static void SendManifestWithQuotaDescriptors5xCampEach4Assets(void);
static void SendLiveCampaignManifestWithQuota(void);

static void GetPromoData(void);
static void GetPromoDataError(void);
static void RemovePromoFromMHC(void);
static void RemoveMultipleModuleFromMHC(void);
static void InitPromoTest(void);
static void InitMultipleModuleTest(void);
static void GetLengthOfActivePromo(uint32_t *length);
static void CheckPromoBytesCorrect(uint8_t *promo_bytes);
static void CheckCampaignNotIngested(uint32_t campaign_id);
static void checkNCampaignsNotIngested(int start, int end);
static void CheckCopyRotationProperties(void);
static void SendOneCampaignManifestWithParentChildCampaign(void);
static void SendOneCampaignManifestWithParentMultipleChildCampaign(void);
static void SendOneCampaignManifestWithParentChildQuota(void);
static void CampaignCheckParentCampType(void);
static void SendOneCampaignManifestWithParentNoQuotaChildQuota(void);
static void CampaignCheckNoQuotaParentCampType(void);

/*****************************************************************************\
  \Constants
\*****************************************************************************/

static CU_TestInfo TestsArray_Init[] = {
        { "[1] Call APIs_Init",							CallAPIsInit},
        { "[2] Set up TPM and CA data",				   	SendTpmAndCa},

        CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_EnableDisable[] = {
        { "[1] Set Disabled",						SetDisabled},
        { "[2] Set Enabled",						SetEnabled},
        { "[3] Send TPM",							SendTpm},
        { "[4] Send Manifest - One Campaign",		SendOneCampaignManifest},
        { "[5] Check Campaign type",		   		OneCampaignCheckCampType},
        { "[6] Clean DB",							ATM_TEST_UTILS_CleanCampaignDB},
        CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_LoadManifestOneCampaign[] = {
        { "[1] Send Manifest - One Campaign",		   SendOneCampaignManifest},
        { "[2] Check Campaign type",				   OneCampaignCheckCampType},
        { "[3] Check Instance",						   OneCampaignCheckInstances},
        { "[4] Clean DB",							   ATM_TEST_UTILS_CleanCampaignDB},
        CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_LoadManifestTenCampaigns[] = {
        { "[1] Send Manifest - Ten Campaigns",		   SendTenCampaignManifest},
        { "[2] Check all Campaigns type",			   TenCampaignsCheckCampType},
        { "[3] Check all Instances",				   TenCampaignsCheckInstances},
        { "[4] Clean DB",							   ATM_TEST_UTILS_CleanCampaignDB},
        CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_LoadManifestOverflowCampaigns[] = {
        { "[1] Send Manifest - Overflow Campaigns",	   SendOverSizedModuleCampaignManifest},
        { "[2] Check all Campaigns type",			   OverflowCampaignsCheckCampType},
        { "[3] Check all Instances",				   OverflowCampaignsCheckInstances},
        { "[4] Send Again Overflow Manifest",		   SendOverflowCampaignManifest},
        { "[5] Check all Campaigns type",			   OverflowCampaignsCheckCampType},
        { "[6] Check all Instances",				   OverflowCampaignsCheckInstances},
        { "[7] Clean DB",							   ATM_TEST_UTILS_CleanCampaignDB},
        CU_TEST_INFO_NULL
};



static CU_TestInfo TestsArray_MultipleTargetProfileCampaign[] = {
        { "[1] Send Multiple Target Profile Campaign", SendMultipleTargetProfileCampaignManifest},
        { "[2] Check Campaign type",				   OneCampaignCheckCampType},
        { "[3] Check Instance",						   MultipleTargetProfileCampaignCheckInstances},
        { "[4] Clean DB",							   ATM_TEST_UTILS_CleanCampaignDB},
        CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_ReprocessManifest[] = {
        { "[1] Send Multiple Target Profile Campaign", 					SendMultipleTargetProfileCampaignManifest},
        { "[2] Check Campaign type",				   					OneCampaignCheckCampType},
        { "[3] Check Instance",						   					MultipleTargetProfileCampaignCheckInstances},
        { "[4] Change CA data",						   					SendNewCa},
        { "[3] Resend TPM",												ATM_TEST_INPUT_TPM_ReSendTpm},
        { "[5] Resend the last manifest (succeeds only if requested)",	ATM_TEST_INPUT_MANIFEST_ReSendManifest},
        { "[6] Check Campaign not in DB",			   					CheckCampaignNotAvailable},
        { "[7] Clean DB",							   					ATM_TEST_UTILS_CleanCampaignDB},
        CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CancelManifestOnSyntaxError[] = {
        { "[1] Send Manifest with Syntax Error",				SendOneCampaignManifestSyntaxError},
        { "[2] Check Campaign not in DB",			   			CheckCampaignNotAvailable},
        { "[3] Send Manifest - One Campaignn",					SendOneCampaignManifest},
        { "[4] Check Campaign type",		   					OneCampaignCheckCampTypeWithDelay},
        { "[5] Clean DB",										ATM_TEST_UTILS_CleanCampaignDB},
        CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CheckManifestLiveCampaign[] = {
        { "[1] Send Manifest with Live Campaign",				SendLiveAndSubstCampaigns},
        { "[2] Check Live Campaign Has Default Limitations",	CheckLiveCampaignManifest},
        { "[3] Clean DB",										ATM_TEST_UTILS_CleanCampaignDB},
        CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_AbortManifestOnDisable[] = {
        { "[1] Set MPL Content hook to delay asset requests",	SetReprocessingDelayTrue},
        { "[2] Send Manifest - One Campaign",					SendOneCampaignManifest},
        { "[3] Set Disabled",									SetDisabled},
        { "[4] Release MPL Content hook",						SetReprocessingDelayFalse},
        { "[5] Check Campaign not in DB",			   			OneCampaignCheckNotAvailableWithDelay},
        { "[6] Set Enabled",									SetEnabled},
        { "[7] Send TPM",										SendTpm},
        { "[8] Send Manifest - One Campaign",					SendOneCampaignManifest},
        { "[9] Check Campaign type",		   					OneCampaignCheckCampTypeWithDelay},
        { "[10] Clean DB",										ATM_TEST_UTILS_CleanCampaignDB},
        CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CampmanPCATSync[] = {
        { "[1] Add entries to PCAT",							AddEntryInPCAT},
        { "[2] Set Disabled",									SetDisabled},
        { "[3] Set Enabled",									SetEnabled},
        { "[4] Check instances inserted to table",				CheckInstances},
        { "[5] Remove all entries from PCAT",					RemoveEntriesFromPCAT},
        { "[6] Clean DB",										ATM_TEST_UTILS_CleanCampaignDB},
        CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_DeleteCampaignAddCRD[] = {

        { "[1] Send TPM",                                       SendTpm},
        { "[2] Send manifest",							        SendTenCampaignManifest},
        { "[3] Check all Campaigns type",                       TenCampaignsCheckCampType},
        { "[4] Send Manifest - One Campaign",                   SendOneCampaignManifest},
        { "[5] Check Campaign type",                            OneCampaignCheckCampType},
        { "[6] Check 9 CRD entries",                            NineCampaignRecoveryDataCheck},
        { "[7] Send manifest",                                  SendTenCampaignManifest},
        { "[8] Check all Campaigns type",                       TenCampaignsCheckCampType},
        { "[9] Check campaigns are not in CRD",                 TenCampaignNotInRecoveryDataCheck},
        { "[10] Clean DB",                                      ATM_TEST_UTILS_CleanCampaignDB},
        CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CheckGetLimitationsFromCRD[] = {

        { "[1] Send TPM",                                       SendTpm},
        { "[2] Send manifest with no limitations", 		        SendOneCampaignManifestNoLimitations},
        { "[3] Send manifest with limitations",                 SendOneCampaignManifestLimitations},
        { "[4] Check max capping data",                         CheckCampaignMaxCappingData},
        { "[5] Change the capping values",                      ChangeCappingValues},
        { "[5] Send different manifest to delete the 1st one",  SendDifferentCampaignManifestLimitations},
        { "[6] Check max capping data",                         CheckCampaignMaxCappingData},
        { "[7] Decrement test checking campaign ID",            DecrementReferenceCampaignId},
        { "[8] Re send 1st manifest with limitations",          SendOneCampaignManifestLimitations},
        { "[9] Check capping values updated from CRD",          CheckCampaignCappingDataAfterCrd},
        { "[10] Send different manifest to delete the 1st one", SendDifferentCampaignManifestLimitations},
        { "[11] Check max capping data",                        CheckCampaignMaxCappingData},
        { "[12] Decrement test checking campaign ID",           DecrementReferenceCampaignId},
        { "[13] Fake deletion date in the past",                SetDeletionDateInThePast},
        { "[14] Send manifest with limitations",                SendOneCampaignManifestLimitations},
        { "[15] Check capping values updated from CRD",         CheckCampaignCappingDataAfterCrd},
        { "[16] Send different manifest to delete the 1st one", SendDifferentCampaignManifestLimitations},
        { "[17] Check max capping data",                        CheckCampaignMaxCappingData},
        { "[18] Decrement test checking campaign ID",           DecrementReferenceCampaignId},
        { "[19] Fake expiration date more than 30 days ago",    SetCampaignNotRecoverable},
        { "[20] Send manifest with limitations",                SendOneCampaignManifestLimitations},
        { "[21] Check campaign deleted from CRD",               CheckCampaignDeleted},
        { "[22] Clean DB",                                      ATM_TEST_UTILS_CleanCampaignDB},
        CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CheckCrdFullManagement[] = {

        { "[1] Send TPM",                                       SendTpm},
        { "[2] Fill the CRD table", 		                    FillCrd},/* CRD FULL */
        { "[2] Make obsolete all campaigns",                    ObsoleteAllRowsInCrd},
        { "[3] Send manifest with limitations",                 SendOneCampaignManifestNoLimitations},
        { "[4] Send different manifest to delete the 1st one",  SendDifferentCampaignManifestLimitations},
        { "[5] Decrement test checking campaign ID",            DecrementReferenceCampaignId},
        { "[6] Set expected rows in CRD to 1",                  SetExpectedRowsToOne},
        { "[7] Check that only the last campaign is present",   CheckCrd}, /* One item in the CRD, the campaign just inserted */
        { "[8] Clean DB",                                       ATM_TEST_UTILS_CleanCampaignDB},
        { "[9] Fill the CRD table",                             FillCrd},/* CRD FULL */
        { "[11] Make one campaigns obsolete",                   ObsoleteOneRowInCrd},
        { "[12] Send manifest with limitations",                SendOneCampaignManifestNoLimitations},
        { "[13] Send different manifest to delete the 1st one", SendDifferentCampaignManifestLimitations},
        { "[14] Decrement test checking campaign ID",           DecrementReferenceCampaignId},
        { "[15] Check that the last campaign is present",       CheckCrd},/* CRD full but last campaign present */
        { "[16] Clean DB",                                      ATM_TEST_UTILS_CleanCampaignDB},
        { "[17] Fill the CRD table",                            FillCrd},/* CRD FULL */
        { "[18] Send manifest with limitations",                SendOneCampaignManifestNoLimitations},
        { "[19] Send different manifest to delete the 1st one", SendDifferentCampaignManifestLimitations},
        { "[20] Decrement test checking campaign ID",           DecrementReferenceCampaignId},
        { "[21] Check that the CRD hasn't changed",             CheckCrd},/* CRD FULL, no campaign inserted */
        { "[22] Clean DB",                                      ATM_TEST_UTILS_CleanCampaignDB},
        { "[23] Fill the CRD table",                            FillCrd},/* CRD FULL */
        { "[24] Make three campaigns older but not obsolete",   MakeThreeExpirationDatesOlder},
        { "[25] Send manifest with limitations",                SendOneCampaignManifestNoLimitations},
        { "[26] Send different manifest to delete the 1st one", SendDifferentCampaignManifestLimitations},
        { "[27] Decrement test checking campaign ID",           DecrementReferenceCampaignId},
        { "[28] Check that the oldest got replaced ",           CheckCrd}, /* CRD FULL, last campaign inserted, the oldest deleted */
        { "[29] Clean DB",                                      ATM_TEST_UTILS_CleanCampaignDB},
        CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CheckLiveCammpaignsNotAdded[] = {

    { "[1] Send TPM",                                       SendTpm},
    { "[2] Send 10 live campaign",                          SendTenLiveCampaignManifest},
    { "[3] Send one subst campaign",                        SendOneCampaignManifest},
    { "[4] Set expected rows in CRD to 0",                  SetExpectedRowsToZero},
    { "[5] Check the live campaign has not been added",     CheckCrd},
    { "[6] Clean DB",                                       ATM_TEST_UTILS_CleanCampaignDB},
    CU_TEST_INFO_NULL
};


static CU_TestInfo TestsArray_CampaignQuotaGoodExample[] = {
    { "[0] Remove all entries from PCAT",   RemoveEntriesFromPCAT},
    { "[1] Set Disabled",                   SetDisabled},
    { "[2] Set Enabled",                    SetEnabled},
    { "[3] Send TPM",                       SendTpmWithQmtNewVer1},
    { "[4] Send manifest",                  SendLiveCampaignManifestWithQuota},
    { "[5] Check all Campaigns type",       LiveCampaignsWithQuotaExtendedFlagTrueCheckCampType},
    { "[6] Send TPM",                       SendTpmWithQmt2NewVer2},
    { "[7] Send manifest",                  SendLiveCampaignManifestWithQuota},
    { "[8] Check all Campaigns type",       LiveCampaignsWithQuotaExtendedFlagFalseCheckCampType},
    { "[9] Send TPM",                       SendTpmWithQmtNewVer1},
    { "[10] Send manifest",                 SendManifestWithQuotaDescriptors5xCampEach4Assets},
    { "[11] Check campaigns types",         CampaignsWithQuotaExtendedFlagTrueCheckCampType},
    { "[12] Send TPM",                      SendTpmWithQmtSameVer},
    { "[13] Send manifest",                 SendManifestWithQuotaDescriptors5xCampEach4Assets},
    { "[14] Send TPM",                      SendTpmWithQmtNewVer2},
    { "[15] Send manifest",                 SendManifestWithQuotaDescriptors5xCampEach4Assets},
    { "[16] Check campaigns types",         CampaignsWithQuotaExtendedFlagTrueCheckCampType},
    { "[17] Send TPM",                      SendTpmWithQmt2NewVer2},
    { "[18] Send manifest",                 SendManifestWithQuotaDescriptors5xCampEach4Assets},
    { "[19] Check campaigns types",         CampaignsWithNoQuotaExtendedFlagTrueCheckCampType},
    { "[20] Send TPM",                      SendTpmWithQmtNewVer1},
    { "[21] Send manifest",                 SendOverflowCampaignManifestWithQuota},
    { "[22] Check all Campaigns type",	    OverflowCampaignsWithQuotaCheckCampType},
    { "[23] Send TPM",                      SendTpmWithQmt2NewVer2},
    { "[24] Send manifest",                 SendOverflowCampaignManifestWithQuota},
    { "[25] Check all Campaigns type",      OverflowCampaignsWithQuotaNoExtendedFlagCheckCampType},
    { "[26] Remove all entries from PCAT",  RemoveEntriesFromPCAT},
    { "[27] Clean DB",                      ATM_TEST_UTILS_CleanCampaignDB},
    CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_SendPromo[] = {
    { "[0] Init promo test",                            InitPromoTest},
    { "[1] Send promo",                                 SendPromo},
    { "[2] Send TPM",                                   SendTpm},
    { "[3] Send campaign with 1st promo descriptor",    SendOneCampaigmWithFirstPromo},
    { "[4] Get promo data",                             GetPromoData},
    { "[5] Send campaign with 1st promo descriptor",    SendOneCampaigmWithSecondPromo},
    { "[6] Get promo data",                             GetPromoData},
    { "[7] Get promo data errors",                      GetPromoDataError},
    { "[8] Remove promo from MHC",                      RemovePromoFromMHC},
    { "[9] Clean DB",                                   ATM_TEST_UTILS_CleanCampaignDB},
    CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_LoadManifestOneCampaignWithCopyRotationDesc[] = {
    { "[1] Send Manifest - One Campaign With CRD",		           SendOneCampaignManifestWithRoundRobinCopyRotationDesc},
    { "[2] Check Campaign type",				                   OneCampaignCheckCampType},
    { "[3] Get Copy Rotation Properties for Round Robin",          CheckCopyRotationProperties},
    { "[4] Clean DB",							                   ATM_TEST_UTILS_CleanCampaignDB},
    { "[5] Send Manifest - One Campaign With Capped CRD",          SendOneCampaignManifestWithCappedCopyRotationDesc},
    { "[6] Check Campaign type",                                   OneCampaignCheckCampType},
    { "[7] Get Copy Rotation Properties for Capped",               CheckCopyRotationProperties},
    { "[8] Clean DB",                                              ATM_TEST_UTILS_CleanCampaignDB},
    { "[9] Send Manifest - One Campaign With Date Time CRD",       SendOneCampaignManifestWithDateTimeCopyRotationDesc},
    { "[10] Check Campaign type",                                  OneCampaignCheckCampType},
    { "[11] Get Date time Copy Rotation Properties for Date time", CheckCopyRotationProperties},
    { "[12] Clean DB",                                             ATM_TEST_UTILS_CleanCampaignDB},
    CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CheckManifestParentChildCampaign[] = {
    { "[1] Send Manifest - One Parent Child Campaign",           SendOneCampaignManifestWithParentChildCampaign},
    { "[2] Check Parent Campaign type",                          CampaignCheckParentCampType},
    { "[3] Send Manifest - One Child Campaign",                  SendOneCampaignManifestWithParentMultipleChildCampaign},
    { "[4] Clean DB",                                            ATM_TEST_UTILS_CleanCampaignDB},
    CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CheckManifestParentChildCamapaignWithQuota[] = {
    { "[0] Send TPM with extended quota flag set to false",                     SendTpmWithQmt2NewVer2},
    { "[1] Send manifest",                                                      SendOneCampaignManifestWithParentChildCampaign},
    { "[2] Check Parent Campaign type",                                         CampaignCheckParentCampType},
    { "[3] Send TPM with extended quota flag set to true",                      SendTpmWithQmtNewVer1},
    { "[4] Send manifest",                                                      SendOneCampaignManifestWithParentChildQuota},
    { "[5] Remove all entries from PCAT",                                       RemoveEntriesFromPCAT},
    { "[6] Clean DB",                                                           ATM_TEST_UTILS_CleanCampaignDB},
    CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CheckManifestParentWithNoQuotaChildCamapaignWithQuota[] = {
    { "[1] Send TPM with extended quota flag set to true",                      SendTpmWithQmtNewVer1},
    { "[2] Send manifest",                                                      SendOneCampaignManifestWithParentNoQuotaChildQuota},
    { "[3] Check Parent Campaign type",                                         CampaignCheckNoQuotaParentCampType},
    { "[4] Remove all entries from PCAT",                                       RemoveEntriesFromPCAT},
    { "[5] Clean DB",                                                           ATM_TEST_UTILS_CleanCampaignDB},
    CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_CheckManifestMultipleModule[] = {
    { "[1] Set Disabled",                                SetDisabled},
    { "[2] Set Enabled",                                 SetEnabled},
    { "[3] Init Multiple Module test",                   InitMultipleModuleTest},
    { "[4] Send TPM",                                    SendTpmWithQmtNewVer1},
    { "[4] Send Manifest - One Campaign",                SendOneCampaignManifest},
    { "[5] Send promo",                                  SendPromo},
    { "[6] Send Manifest - One Campaign",                SendOneMultipleModuleCampaignManifest},
    { "[7] Check all Campaigns type",                    MultipleModuleCampaignsCheckCampType},
    { "[8] Remove multiple module",                      RemoveMultipleModuleFromMHC},
    { "[9] Remove all entries from PCAT",                RemoveEntriesFromPCAT},
    { "[10] Clean DB",                                   ATM_TEST_UTILS_CleanCampaignDB},
    CU_TEST_INFO_NULL
};
static CU_TestInfo TestsArray_CheckManifestMultipleModuleWithQuota[] = {
    { "[1] Set Disabled",                                                                     SetDisabled},
    { "[2] Set Enabled",                                                                      SetEnabled},
    { "[3] Init Multiple Module test",                                                        InitMultipleModuleTest},
    { "[4] Send TPM with extended quota flag set to true",                                    SendTpmWithQmtNewVer1},
    { "[5] Send Manifest - One Campaign",                                                     SendOneCampaignManifestWithParentChildQuota},
    { "[6] Send promo",                                                                       SendPromo},
    { "[7] Send Manifest - One Campaign",                                                     SendOneMultipleCampaignManifestWithQuota},
    { "[8] Remove multiple module",                                                           RemoveMultipleModuleFromMHC},
    { "[9] Remove all entries from PCAT",                                                     RemoveEntriesFromPCAT},
    { "[10] Clean DB",                                                                        ATM_TEST_UTILS_CleanCampaignDB},
    CU_TEST_INFO_NULL
};
static CU_TestInfo TestsArray_ErrorApis[] = {
    { "[1] Campman uninitialized", TestNotInitializedCampman},
    { "[2] Test wrong arguments scenarios",	TestErrorsCampman},
/* 	{ "[3] Clean DB",		   ATM_TEST_UTILS_CleanCampaignDB}, */
    CU_TEST_INFO_NULL
};

static CU_TestInfo TestsArray_Term[] = {
    { "[1] Call APIs_Init",							CallAPIsTerm},
    CU_TEST_INFO_NULL
};

static CU_SuiteInfo SuitesArray[] = {
        { CAMPMAN_TEST_1,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_ErrorApis},
        { CAMPMAN_TEST_2,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Init},
        { CAMPMAN_TEST_3,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_EnableDisable},
        { CAMPMAN_TEST_4,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_LoadManifestOneCampaign},
        { CAMPMAN_TEST_5,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_LoadManifestTenCampaigns},
        { CAMPMAN_TEST_6,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_LoadManifestOverflowCampaigns},
        { CAMPMAN_TEST_7,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_MultipleTargetProfileCampaign},
        { CAMPMAN_TEST_8,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_ReprocessManifest},
        { CAMPMAN_TEST_9,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_CancelManifestOnSyntaxError},
        { CAMPMAN_TEST_10,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_CheckManifestLiveCampaign},
        { CAMPMAN_TEST_11,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_AbortManifestOnDisable},
        { CAMPMAN_TEST_12,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_CampmanPCATSync},
        { CAMPMAN_TEST_13,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_DeleteCampaignAddCRD},
        { CAMPMAN_TEST_14,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_CheckGetLimitationsFromCRD},
        { CAMPMAN_TEST_15,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_CheckCrdFullManagement},
        { CAMPMAN_TEST_16,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_CheckLiveCammpaignsNotAdded},
        { CAMPMAN_TEST_17,  Init_PrintTestName, ATM_TEST_NULL, TestsArray_CampaignQuotaGoodExample},
        { CAMPMAN_TEST_18,  Init_PrintTestName, ATM_TEST_NULL, TestsArray_SendPromo},
        { CAMPMAN_TEST_19,  Init_PrintTestName, ATM_TEST_NULL, TestsArray_LoadManifestOneCampaignWithCopyRotationDesc},
        { CAMPMAN_TEST_20,  Init_PrintTestName, ATM_TEST_NULL, TestsArray_CheckManifestParentChildCampaign},
        { CAMPMAN_TEST_21,  Init_PrintTestName, ATM_TEST_NULL, TestsArray_CheckManifestParentChildCamapaignWithQuota},
        { CAMPMAN_TEST_22,  Init_PrintTestName, ATM_TEST_NULL, TestsArray_CheckManifestParentWithNoQuotaChildCamapaignWithQuota},
        { CAMPMAN_TEST_23,  Init_PrintTestName, ATM_TEST_NULL, TestsArray_CheckManifestMultipleModule},
        { CAMPMAN_TEST_24,  Init_PrintTestName, ATM_TEST_NULL, TestsArray_CheckManifestMultipleModuleWithQuota},
        { CAMPMAN_TEST_25,	Init_PrintTestName,	ATM_TEST_NULL, TestsArray_Term},
        CU_SUITE_INFO_NULL
};

static const char *TestsNames[] = {
        CAMPMAN_TEST_1,
        CAMPMAN_TEST_2,
        CAMPMAN_TEST_3,
        CAMPMAN_TEST_4,
        CAMPMAN_TEST_5,
        CAMPMAN_TEST_6,
        CAMPMAN_TEST_7,
        CAMPMAN_TEST_8,
        CAMPMAN_TEST_9,
        CAMPMAN_TEST_10,
        CAMPMAN_TEST_11,
        CAMPMAN_TEST_12,
        CAMPMAN_TEST_13,
        CAMPMAN_TEST_14,
        CAMPMAN_TEST_15,
        CAMPMAN_TEST_16,
        CAMPMAN_TEST_17,
        CAMPMAN_TEST_18,
        CAMPMAN_TEST_19,
        CAMPMAN_TEST_20,
        CAMPMAN_TEST_21,
        CAMPMAN_TEST_22,
        CAMPMAN_TEST_23,
        CAMPMAN_TEST_24,
        CAMPMAN_TEST_25,
        NULL
};

/* Lowpower test suites order */
static CU_SuiteInfo LowpowerSuitesArray_0[] = {
        { CAMPMAN_LP_TEST_1, Init_PrintLPTestName, ATM_TEST_NULL, TestsArray_Init},
        { CAMPMAN_LP_TEST_2, Init_PrintLPTestName, ATM_TEST_NULL, TestsArray_EnableDisable},
        { CAMPMAN_LP_TEST_3, Init_PrintLPTestName, ATM_TEST_NULL, TestsArray_LoadManifestTenCampaigns},
        CU_SUITE_INFO_NULL
};

static CU_SuiteInfo PvrSuitesArray[] = {
        { CAMPMAN_LP_TEST_4, Init_PrintLPTestName, ATM_TEST_NULL, TestsArray_LoadManifestOneCampaign},
        CU_SUITE_INFO_NULL
};

static CU_SuiteInfo LowpowerSuitesArray_1[] = {
        { CAMPMAN_LP_TEST_5, Init_PrintLPTestName, ATM_TEST_NULL, TestsArray_ReprocessManifest},
        { CAMPMAN_LP_TEST_6, Init_PrintLPTestName, ATM_TEST_NULL, TestsArray_SendPromo},
        { CAMPMAN_LP_TEST_7, Init_PrintLPTestName, ATM_TEST_NULL, TestsArray_CheckManifestMultipleModuleWithQuota},
        { CAMPMAN_LP_TEST_8, Init_PrintLPTestName, ATM_TEST_NULL, TestsArray_Term},
        CU_SUITE_INFO_NULL
};

static const char *LowpowerTestsNames[] = {
        CAMPMAN_LP_TEST_1,
        CAMPMAN_LP_TEST_2,
        CAMPMAN_LP_TEST_3,
        CAMPMAN_LP_TEST_4,
        CAMPMAN_LP_TEST_5,
        CAMPMAN_LP_TEST_6,
        CAMPMAN_LP_TEST_7,
        CAMPMAN_LP_TEST_8,
        NULL
};

/*****************************************************************************\
  \Functions bodies
\*****************************************************************************/

/*****************************************************************************/
/***********************		Public functions 	   ***********************/
/*****************************************************************************/

/*===========================================================================*/
void ATM_TEST_AddSuite_Campman(void)
{
    /* init the atm */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite(CAMPMAN_TEST_0, 4, ATM_TEST_RUN_LEVEL_INIT,
                                                          ATM_TEST_RUN_LEVEL_PREPARE,
                                                          ATM_TEST_RUN_LEVEL_ACTIVE,
                                                          ATM_TEST_RUN_LEVEL_PVR);

    /*set post ATM components (in this case: stubbed SBM) to required runlevel*/
    ATM_TEST_OtherCompsSuite(CAMPMAN_TEST_97,1,4);

    /* run campman tests */
    CU_register_suites(SuitesArray);

    ATM_TEST_OtherCompsSuite(CAMPMAN_TEST_98,1,5);

    /* term the atm */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite(CAMPMAN_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);

}

/*===========================================================================*/
void ATM_TEST_AddSuite_Campman_Lowpower(void)
{

    /* INIT the atm till Lowpower*/
    ATM_TEST_RUNLEVEL_ChangeLevelSuite(CAMPMAN_LP_TEST_0, 5, ATM_TEST_RUN_LEVEL_INIT,
                                                          ATM_TEST_RUN_LEVEL_PREPARE,
                                                          ATM_TEST_RUN_LEVEL_ACTIVE,
                                                          ATM_TEST_RUN_LEVEL_PVR,
                                                          ATM_TEST_RUN_LEVEL_LOWPOWER);

    /*set post ATM components (in this case: stubbed SBM) to required runlevel init->prepare->active->pvr->Lowpower*/
    ATM_TEST_OtherCompsSuite(CAMPMAN_LP_TEST_97,2,4,7);

    /* run campman tests in lowpower pre */
    CU_register_suites(LowpowerSuitesArray_0);

    /* Change SYSINIT run level to PVR */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite(CAMPMAN_LP_TEST_94, 1, ATM_TEST_RUN_LEVEL_PVR);

    /* set SBM run level from PVR */
    ATM_TEST_OtherCompsSuite(CAMPMAN_LP_TEST_96,1,6);

    /* run campman tests in pvr*/
    CU_register_suites(PvrSuitesArray);

    /* Change SYSINIT run level from PVR to Lowpower */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite(CAMPMAN_LP_TEST_93, 1, ATM_TEST_RUN_LEVEL_LOWPOWER);

    /* set SBM run level from PVR to Lowpower */
    ATM_TEST_OtherCompsSuite(CAMPMAN_LP_TEST_95,1,7);

    /* run campman tests in lowpower post*/
    CU_register_suites(LowpowerSuitesArray_1);

    /* Terminate SBM run level */
    ATM_TEST_OtherCompsSuite(CAMPMAN_TEST_98,1,5);

    /* Terminate the ATM */
    ATM_TEST_RUNLEVEL_ChangeLevelSuite(CAMPMAN_LP_TEST_99, 1, ATM_TEST_RUN_LEVEL_SHUTDOWN);

}

/*****************************************************************************/
/***********************		Private functions 	   ***********************/
/*****************************************************************************/

/*---------------------------------------------------------------------------*/
static int Init_PrintTestName(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(Init_PrintTestName)
    static int i=0;

    test_step = 0;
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
static int Init_PrintLPTestName(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(Init_PrintLPTestName)
    static int i=0;

    test_step = 0;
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

/*---------------------------------------------------------------------------*/
/** @brief
    @param[in] campaign_id	 the campaign id
    @return
 */
static void CheckCampaignType(uint32_t campaign_id,CAMPMAN_CAMPAIGN_TYPE expected_campaign_type)
/*---------------------------------------------------------------------------*/
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CheckCampaignType)

    SYSTEM_STATUS					status;
    CAMPMAN_CAMPAIGN_TYPE			type;
    CAMPMAN_CAMPAIGN_LIMITATIONS	limitations;
    bool                            is_copy_rotation_camp;
    uint32_t                        last_played_ad_id;
    int32_t                         last_played_ad_order;

    status = CAMPMAN_GetCampaignInfo(campaign_id, &type, &limitations,&is_copy_rotation_camp,&last_played_ad_id,&last_played_ad_order);
    ATM_TEST_LOG_REPORT_3("CampaSign_id:[%d], campaign_type:[%d], status:[0x%x]", campaign_id, type, status);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == expected_campaign_type);
}

static void CheckCampaignNotIngested(uint32_t campaign_id)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CheckCampaignNotIngested)

    SYSTEM_STATUS					status;
    CAMPMAN_CAMPAIGN_TYPE			type;
    CAMPMAN_CAMPAIGN_LIMITATIONS	limitations;
    bool                            is_copy_rotation_camp;
    uint32_t                        last_played_ad_id;
    int32_t                         last_played_ad_order;

    status = CAMPMAN_GetCampaignInfo(campaign_id, &type, &limitations,&is_copy_rotation_camp,&last_played_ad_id,&last_played_ad_order);
    ATM_TEST_LOG_REPORT_2("CampaSign_id:[%d], status:[0x%x]", campaign_id, status);
    CU_ASSERT(status == CAMPMAN_STATUS_NOT_FOUND);
}

/*---------------------------------------------------------------------------*/
/** @brief
    @return
 */

static void checkNCampaignsTypes(int start, int end)
{
    int i;

    for (i=start; i<end; i++)
    {
        CheckCampaignType((10000+i),E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);
    }

}

static void checkNCampaignsNotIngested(int start, int end)
{
    int i;
    for (i=start; i<end; i++)
    {
        CheckCampaignNotIngested(10000+i);
    }
}


/*****************************************************************************/
/***********************		Test functions	 	   ***********************/
/*****************************************************************************/

static void CheckCampaignMaxCappingData(void)
/*---------------------------------------------------------------------------*/
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CheckCampaignMaxCappingData)

    SYSTEM_STATUS					status;
    CAMPMAN_CAMPAIGN_TYPE			type;
    CAMPMAN_CAMPAIGN_LIMITATIONS	limitations;
    bool                            is_copy_rotation_camp;
    uint32_t                        last_played_ad_id;
    int32_t                         last_played_ad_order;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    status = CAMPMAN_GetCampaignInfo(campaignId, &type, &limitations,&is_copy_rotation_camp,&last_played_ad_id,&last_played_ad_order);
    ATM_TEST_LOG_REPORT_4("Campaign_type:[%d],max household cap:%d, max daily caps:%d, status:[0x%x]",  type, limitations.max_impressions, limitations.max_impressions_in_time_period, status);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);
    CU_ASSERT(maxHouseHoldCap == limitations.max_impressions);
      CU_ASSERT(maxDailyCap == limitations.max_impressions_in_time_period);

}

static void CheckCampaignCappingDataAfterCrd(void)
/*---------------------------------------------------------------------------*/
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CheckCampaignCappingDataAfterCrd)

    SYSTEM_STATUS					status;
    CAMPMAN_CAMPAIGN_TYPE			type;
    CAMPMAN_CAMPAIGN_LIMITATIONS	limitations;
    bool                            campaign_recovery_enabled = false;
    bool                            is_copy_rotation_camp;
    uint32_t                        last_played_ad_id;
    int32_t                         last_played_ad_order;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    status = CAMPMAN_GetCampaignInfo(campaignId, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order);
    ATM_TEST_LOG_REPORT_5("Campaign_type:[%d],campaign ID:%d, household cap:%d,daily caps:%d, status:[0x%x]",  type, campaignId, limitations.used_impressions, limitations.used_daily_impressions, status);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    status = CAMPMAN_GetCampaignRecoveryEnabled(&campaign_recovery_enabled);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);
    if (campaign_recovery_enabled == true)
    {
        ATM_TEST_LOG_REPORT_0("campaign recovery enabled");
        CU_ASSERT(houseHoldCap == limitations.used_impressions);
          CU_ASSERT(dailyCap == limitations.used_daily_impressions);
    }
    else
    {
        ATM_TEST_LOG_REPORT_0("campaign recovery disabled");
        CU_ASSERT(0 == limitations.used_impressions);
          CU_ASSERT(0 == limitations.used_daily_impressions);
    }

}

/*---------------------------------------------------------------------------*/
static void SetReprocessingDelayTrue(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SetReprocessingDelayTrue)
    int ret = 0;
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ret = ATM_TEST_MPL_CONTENT_HOOKS_InitSemMplContentAssetRequest();
    CU_ASSERT(ret == 0);
    ATM_TEST_MPL_CONTENT_HOOKS_DelayMplContentAssetRequest(true);
}

/*---------------------------------------------------------------------------*/
static void SetReprocessingDelayFalse(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SetReprocessingDelayFalse)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_MPL_CONTENT_HOOKS_DelayMplContentAssetRequest(false);
    ATM_TEST_MPL_CONTENT_HOOKS_StopDelayMplContentAssetRequest();
    ATM_TEST_MPL_CONTENT_HOOKS_DestroySemMplContentAssetRequest();
}


/*---------------------------------------------------------------------------*/
static void SendTpmAndCa(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendTpmAndCa)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_INPUT_CA_DATA_SetCardReady(true);
    ATM_TEST_INPUT_CA_DATA_SetEnabled(true);
    ATM_TEST_INPUT_CA_DATA_SetCardPaired(true);
    ATM_TEST_UTILS_SendCaData(ATM_TEST_UTILS_CA_DATA_TYPE_1);
    ATM_TEST_UTILS_SendTPM(ATM_TEST_UTILS_TPM_TYPE_1);
    ATM_TEST_Time_Delay(3, 0);
}

/*---------------------------------------------------------------------------*/
static void SendTpm(void){
    ATM_TEST_DEBUG_DEFINE_FUNC(SendTpm)

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_UTILS_SendTPM(ATM_TEST_UTILS_TPM_TYPE_1);
}

/*---------------------------------------------------------------------------*/
static void SendPromo(void){
    ATM_TEST_DEBUG_DEFINE_FUNC(SendPromo)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_INPUT_PROMO_SendPromo();
}

/*---------------------------------------------------------------------------*/
static void RemovePromoFromMHC(void){

    ATM_TEST_DEBUG_DEFINE_FUNC(RemovePromoFromMHC)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    MHC_STUB_RemovePromoModuleFromApplication();
    MHC_STUB_SendSessionACVersionChanged(2);

    ATM_TEST_Time_Delay(3, 0);

}

/*---------------------------------------------------------------------------*/
static void RemoveMultipleModuleFromMHC(void){

    ATM_TEST_DEBUG_DEFINE_FUNC(RemoveMultipleModuleFromMHC)

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    MHC_STUB_RemoveMultipleCampaignModuleFromApplication();
    ATM_TEST_Time_Delay(3, 0);

}

/*---------------------------------------------------------------------------*/
static void SendTpm1(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendTpm1)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_INPUT_TPM_VERSIONS tpm_versions = {true,true,false};


    ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_RecordList1,
                               ATM_TEST_TPT_DEF_RecordList,
                               NULL,
                               &tpm_versions);

}

/*---------------------------------------------------------------------------*/
static void SetDisabled(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SetDisabled)

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_INPUT_CA_DATA_SetEnabled(false);
    ATM_TEST_Time_Delay(3, 0);
}

/*---------------------------------------------------------------------------*/
static void SetEnabled(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SetEnabled)

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_INPUT_CA_DATA_SetEnabled(true);
    ATM_TEST_Time_Delay(3, 0);
}

/*---------------------------------------------------------------------------*/
static void SendNewCa(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendNewCa)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_UTILS_SendCaData(ATM_TEST_UTILS_CA_DATA_TYPE_2);
    ATM_TEST_Time_Delay(3, 0);
}

/*---------------------------------------------------------------------------*/
static void SendOneCampaignManifest(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOneCampaignManifest)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEFINITION_campaigns1,false, false);
}

/*---------------------------------------------------------------------------*/
static void SendOneMultipleModuleCampaignManifest(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOneMultipleModuleCampaignManifest)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_INPUT_MANIFEST_SendManifestMultipleModule(MANIFEST_DEFINITION_campaigns3_MultipleModule,false, false,ONE_CAMPAIGN_MANIFEST);
}

/*---------------------------------------------------------------------------*/
static void SendOneMultipleCampaignManifestWithQuota(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOneMultipleCampaignManifest)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_INPUT_MANIFEST_SendManifestMultipleModule(MANIFEST_DEFINITION_campaigns3_MultipleModuleWithQuota,false, false,PARENTCHILD_QUOTA_MANIFEST);
}

/*---------------------------------------------------------------------------*/
static void SendOneCampaignManifestWithRoundRobinCopyRotationDesc(void)
{
    ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEFINITION_campaigns1_RoundRobinCopyRotation,false,false);
}

/*---------------------------------------------------------------------------*/
static void SendOneCampaignManifestWithCappedCopyRotationDesc(void)
{
    ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEFINITION_campaigns1_CappedCopyRotation,false,false);
}

/*---------------------------------------------------------------------------*/
static void SendOneCampaignManifestWithDateTimeCopyRotationDesc(void)
{
    ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEFINITION_campaigns1_DateTimeCopyRotation,false,false);
}

static void SendOneCampaignManifestWithParentChildCampaign(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOneCampaignManifestWithParentChildCampaign)

    ATM_TEST_LOG_REPORT_0("Sending Parent Campaign");

    ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEFINITION_campaigns3_ParentChildCampaign,false,false);
}

/*---------------------------------------------------------------------------*/
static void SendOneCampaignManifestWithParentMultipleChildCampaign(void)
{
    ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEFINITION_campaigns_MultipleChildCampaign,false,false);
}
static void SendOneCampaignManifestWithParentChildQuota(void)
{
    ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEFINITION_campaigns3_ParentChildCampaignWithQuota,false,false);
}

/*---------------------------------------------------------------------------*/
static void SendOneCampaignManifestWithParentNoQuotaChildQuota(void)
{
    ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEFINITION_campaigns3_ParentWithNoQuotaChildCampaignWithQuota,false,false);
}

/*---------------------------------------------------------------------------*/
static void SendOneCampaigmWithFirstPromo(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOneCampaigmWithPromo)
    uint16_t promo_id=0;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    test_promo_array.active_promo_id = promo_module[0].promo_id;

    promo_id = test_promo_array.active_promo_id;

    ATM_TEST_LOG_REPORT_1("promo_id:0x%x",promo_id);

    ATM_TEST_LOG_REPORT_0("call ATM_TEST_INPUT_MANIFEST_SendManifestPromo");
    ATM_TEST_INPUT_MANIFEST_SendManifestPromo(MANIFEST_DEFINITION_campaigns1_Promo,promo_id,false, (test_step == 4));
}

/*---------------------------------------------------------------------------*/
static void SendOneCampaigmWithSecondPromo(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOneCampaigmWithPromo)
    uint16_t promo_id=0;
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    test_promo_array.active_promo_id = promo_module[1].promo_id;

    promo_id = test_promo_array.active_promo_id;

    ATM_TEST_LOG_REPORT_1("promo_id:0x%x",promo_id);

    ATM_TEST_LOG_REPORT_0("call ATM_TEST_INPUT_MANIFEST_SendManifestPromo");
    ATM_TEST_INPUT_MANIFEST_SendManifestPromo(MANIFEST_DEFINITION_campaigns1_Promo,promo_id,false, false);
}

/*---------------------------------------------------------------------------*/
static void SendOneCampaigmWithThirdPromo(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOneCampaigmWithPromo)
    uint16_t promo_id=0;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    test_promo_array.active_promo_id = promo_module[2].promo_id;

    promo_id = test_promo_array.active_promo_id;

    ATM_TEST_LOG_REPORT_1("promo_id:0x%x",promo_id);

    ATM_TEST_LOG_REPORT_0("call ATM_TEST_INPUT_MANIFEST_SendManifestPromo");
    ATM_TEST_INPUT_MANIFEST_SendManifestPromo(MANIFEST_DEFINITION_campaigns1_Promo,promo_id,false, false);
}

static void DecrementReferenceCampaignId(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(DecrementReferenceCampaignId)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    campaignId--;
}

static void IncrementReferenceCampaignId(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(IncrementReferenceCampaignId)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    campaignId++;
}

static void SetExpectedRowsToOne(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SetExpectedRowsToOne)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    number_of_rows_expected = 1;

}

static void SetExpectedRowsToZero(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SetExpectedRowsToZero)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    number_of_rows_expected = 0;
}

/*---------------------------------------------------------------------------*/
static void SendOneCampaignManifestNoLimitations(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOneCampaignManifestLimitations)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_UTILS_SendLimitationsManifest(ATM_TEST_UTILS_MANIFEST_TYPE_10,
                                            campaignId,
                                            ATM_TEST_UTILS_LIMIT_CHANGE_NONE,
                                            NULL,
                                            false);
    ATM_TEST_Time_Delay(3, 0);
    campaignId = 20000;
}

/*---------------------------------------------------------------------------*/
static void SendOneCampaignManifestLimitations(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOneCampaignManifestLimitations)

    ATM_TEST_UTILS_LIMIT_CHANGE limitation_data;
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    limitation_data.max_cap = maxHouseHoldCap;
    limitation_data.daily_cap =  maxDailyCap;
    ATM_TEST_UTILS_SendLimitationsManifest(ATM_TEST_UTILS_MANIFEST_TYPE_10,
                                            campaignId,
                                            ATM_TEST_UTILS_LIMIT_CHANGE_MAX_CAP|ATM_TEST_UTILS_LIMIT_CHANGE_DAILY_CAP,
                                            &limitation_data,
                                            false);
    ATM_TEST_Time_Delay(3, 0);
}

/*---------------------------------------------------------------------------*/
static void SendDifferentCampaignManifestLimitations(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOneCampaignManifestLimitations)

    ATM_TEST_UTILS_LIMIT_CHANGE limitation_data;
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    maxDailyCap++;
    maxHouseHoldCap++;
    campaignId++;

    limitation_data.max_cap = maxHouseHoldCap;
    limitation_data.daily_cap =  maxDailyCap;
    ATM_TEST_UTILS_SendLimitationsManifest(ATM_TEST_UTILS_MANIFEST_TYPE_10,
                                            campaignId,
                                            ATM_TEST_UTILS_LIMIT_CHANGE_MAX_CAP|ATM_TEST_UTILS_LIMIT_CHANGE_DAILY_CAP,
                                            &limitation_data,
                                            false);
    ATM_TEST_Time_Delay(3, 0);
}


/*---------------------------------------------------------------------------*/
static void SendOneCampaignManifestSyntaxError(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOneCampaignManifestSyntaxError)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_11,false);
    ATM_TEST_Time_Delay(3, 0);
}
/*---------------------------------------------------------------------------*/
static void SendLiveAndSubstCampaigns(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendLiveAndSubstCampaigns)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_12,false);
    ATM_TEST_Time_Delay(3, 0);
}

/*---------------------------------------------------------------------------*/
static void SendTenLiveCampaignManifest(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendTenLiveCampaignManifest)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_UTILS_SendManifest(ATM_TEST_UTILS_MANIFEST_TYPE_14,false);
    ATM_TEST_Time_Delay(3, 0);
}


/*---------------------------------------------------------------------------*/
static void OneCampaignCheckCampType(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(OneCampaignCheckCampType)

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);


    CheckCampaignType(10000,E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);
}

/*---------------------------------------------------------------------------*/
static void CampaignCheckParentCampType(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CampaignCheckParentCampType)

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);


    CheckCampaignType(10000,E_CAMPMAN_CAMPAIGN_TYPE_PARENT);
}

/*---------------------------------------------------------------------------*/
static void CampaignCheckNoQuotaParentCampType(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CampaignCheckNoQuotaParentCampType)

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);


    CheckCampaignType(10003,E_CAMPMAN_CAMPAIGN_TYPE_PARENT);
}

/*---------------------------------------------------------------------------*/
static void checkNCampaignRecoveryData(int start, int end)
{
    int i;

    ATM_TEST_DEBUG_DEFINE_FUNC(checkNCampaignRecoveryData)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    for (i=start; i<end; i++)
    {
        CheckCampaignRecoveryData(10000+i);
    }
}

/*---------------------------------------------------------------------------*/
static void NineCampaignRecoveryDataCheck(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(NineCampaignRecoveryDataCheck)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    checkNCampaignRecoveryData(1,10);
}

/*---------------------------------------------------------------------------*/
static void checkNCampaignNotInRecoveryData(int start, int end)
{
    int i;

    ATM_TEST_DEBUG_DEFINE_FUNC(checkNCampaignNotInRecoveryData)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    for (i=start; i<end; i++)
    {
        CheckCampaignNotInRecoveryData(10000+i);
    }
}

/*---------------------------------------------------------------------------*/
static void TenCampaignNotInRecoveryDataCheck(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(TenCampaignNotInRecoveryDataCheck)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    checkNCampaignNotInRecoveryData(0,10);
}


/*---------------------------------------------------------------------------*/
/** @brief
    @param[in] campaign_id	 the campaign id
    @return
 */
static void CheckCampaignRecoveryData(uint32_t campaign_id)
/*---------------------------------------------------------------------------*/
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CheckCampaignRecoveryData)

    SYSTEM_STATUS					status;
    CAMPMAN_CRD_INFOS           	limitations;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    status = CAMPMAN_GetCrdInfo(campaign_id,&limitations);
    ATM_TEST_LOG_REPORT_6("campaign_id:[%d],expiration date:%d,deletion time:%d, daily cap:%d,house hold cap:%d, status:[0x%x]", campaign_id, limitations.expiration_date,limitations.deletion_time,limitations.daily_cap, limitations.house_hold_cap,status);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
}

/*---------------------------------------------------------------------------*/
/** @brief
    @param[in] campaign_id	 the campaign id
    @return
 */
static void CheckCampaignNotInRecoveryData(uint32_t campaign_id)
/*---------------------------------------------------------------------------*/
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CheckCampaignRecoveryData)

    SYSTEM_STATUS					status;
    CAMPMAN_CRD_INFOS           	limitations;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    status = CAMPMAN_GetCrdInfo(campaign_id,&limitations);
    ATM_TEST_CU_CHECK(status==CAMPMAN_STATUS_NOT_FOUND);
    ATM_TEST_LOG_REPORT_1("campaign_id:[%d],not in CRD", campaign_id);

    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
}

/*---------------------------------------------------------------------------*/
static void OneCampaignCheckCampTypeWithDelay(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(OneCampaignCheckCampTypeWithDelay)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_Time_Delay(3, 0);
    CheckCampaignType(10000,E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);
}
/*---------------------------------------------------------------------------*/
static void OneCampaignCheckNotAvailableWithDelay(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(OneCampaignCheckNotAvailableWithDelay)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_Time_Delay(3, 0);
    CheckCampaignNotAvailable();
}
/*---------------------------------------------------------------------------*/
static void CheckCampaignNotAvailable(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CheckCampaignNotAvailable)
    SYSTEM_STATUS					status;
    CAMPMAN_CAMPAIGN_TYPE			type;
    CAMPMAN_CAMPAIGN_LIMITATIONS	limitations;
    uint32_t						num_instances = MAX_INSTANCES_PER_CAMPAIGN;
    uint32_t  						instances[MAX_INSTANCES_PER_CAMPAIGN];
    bool                            is_copy_rotation_camp;
    uint32_t                        last_played_ad_id;
    int32_t                         last_played_ad_order;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    status = CAMPMAN_GetCampaignInfo(10000, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order);
    ATM_TEST_CU_CHECK(status!=CAMPMAN_STATUS_OK);
    ATM_TEST_CU_CHECK_P(type, E_CAMPMAN_CAMPAIGN_TYPE_NONE);
    status = CAMPMAN_GetAdInstances(10000, 0x00040220, CAMPMAN_TEST_AVAIL_ID, instances, &num_instances);
    CU_ASSERT(num_instances == 0);
    num_instances = MAX_INSTANCES_PER_CAMPAIGN;
    status = CAMPMAN_GetAdInstances(10000, 0x000301A4, CAMPMAN_TEST_AVAIL_ID, instances, &num_instances);
    CU_ASSERT(num_instances == 0);
}

/*---------------------------------------------------------------------------*/
static void CheckLiveCampaignManifest(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CheckCampaignNotAvailable)
    SYSTEM_STATUS					status;
    CAMPMAN_CAMPAIGN_TYPE			type;
    CAMPMAN_CAMPAIGN_LIMITATIONS	limitations;
    uint32_t						num_instances = MAX_INSTANCES_PER_CAMPAIGN;
    uint32_t  						instances[MAX_INSTANCES_PER_CAMPAIGN];
    bool                            is_copy_rotation_camp;
    uint32_t                        last_played_ad_id;
    int32_t                         last_played_ad_order;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    /* Initialize limitations to a value other than unlimited */
    limitations.max_impressions = 10;
    limitations.max_impressions_in_time_period = 10;
    limitations.min_spacing = 10;

    /* Verify Campaign 10000 is Live campaign with unlimited limitations and no instances */
    status = CAMPMAN_GetCampaignInfo(10000, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order);
    ATM_TEST_CU_CHECK(status==CAMPMAN_STATUS_OK);
    ATM_TEST_CU_CHECK_P(type, E_CAMPMAN_CAMPAIGN_TYPE_LIVE);
    status = CAMPMAN_GetAdInstances(10000, 0x00B44000, CAMPMAN_TEST_AVAIL_ID, instances, &num_instances);
    CU_ASSERT(num_instances == 0);
    CU_ASSERT(limitations.max_impressions == 0u); /* UNLIMITED_MAX_IMPRESSIONS */
    CU_ASSERT(limitations.max_impressions_in_time_period == 0u); /* UNLIMITED_DAILY_IMPRESSIONS */
    CU_ASSERT(limitations.min_spacing == 0u); /* UNLIMITED_MIN_SPACING */

    /* Verify Campaign 10001 is Substitution type with a single instance */
    status = CAMPMAN_GetCampaignInfo(10001, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order);
    ATM_TEST_CU_CHECK(status==CAMPMAN_STATUS_OK);
    ATM_TEST_CU_CHECK_P(type, E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);
    num_instances = MAX_INSTANCES_PER_CAMPAIGN; /* Set max instances buff size back to 10 */
    status = CAMPMAN_GetAdInstances(10001, 0x00B44000, CAMPMAN_TEST_AVAIL_ID, instances, &num_instances);
    CU_ASSERT(num_instances == 1);
}

/*---------------------------------------------------------------------------*/
static void OneCampaignCheckInstances(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(OneCampaignCheckInstances)
    SYSTEM_STATUS status;
    uint32_t	  num_instances = MAX_INSTANCES_PER_CAMPAIGN;
    uint32_t	  instances[MAX_INSTANCES_PER_CAMPAIGN];

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);


    ATM_TEST_LOG_REPORT_0("start");
    status = CAMPMAN_GetAdInstances(10000, 0x00B44000, CAMPMAN_TEST_AVAIL_ID, instances, &num_instances);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(num_instances == 1);
    CU_ASSERT(instances[0] == 100);
}

/*---------------------------------------------------------------------------*/
static void SendTenCampaignManifest(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendTenCampaignManifest)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEFINITION_campaigns2,false,false);
}


/*---------------------------------------------------------------------------*/
static void SendOverflowCampaignManifest(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOverflowCampaignManifest)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_INPUT_MANIFEST_SendLargeManifest(MANIFEST_DEFINITION_campaigns4,105,false, false);
}

/*---------------------------------------------------------------------------*/
static void SendOverSizedModuleCampaignManifest(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOverSizedModuleCampaignManifest)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_INPUT_MANIFEST_SendOverSizedModuleManifest(MANIFEST_DEFINITION_campaigns4,105,false);
}
/*---------------------------------------------------------------------------*/
static void SendOverflowCampaignManifestWithQuota(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendOverflowCampaignManifestWithQuota)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_INPUT_MANIFEST_SendLargeManifest(MANIFEST_DEFINITION_campaigns6,105,false, true);
}

/*---------------------------------------------------------------------------*/


/*---------------------------------------------------------------------------*/
static void TenCampaignsCheckCampType(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(OneCampaignCheckCampType)

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    checkNCampaignsTypes(0,10);
}

/*---------------------------------------------------------------------------*/
static void MultipleModuleCampaignsCheckCampType(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(MultipleModuleCampaignsCheckCampType)

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    checkNCampaignsTypes(0,6);
}

/*---------------------------------------------------------------------------*/
static void OverflowCampaignsCheckCampType(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(OverflowCampaignsCheckCampType)
    CAMPMAN_CAMPAIGN_TYPE			type;
    CAMPMAN_CAMPAIGN_LIMITATIONS	limitations;
    SYSTEM_STATUS	status;
    uint32_t		endCampaignNum = 501;
    uint32_t		startCampaignNum = 0;
    bool                            is_copy_rotation_camp;
    uint32_t                        last_played_ad_id;
    int32_t                         last_played_ad_order;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    status = ATMLIB_MPL_CONTENT_GetMaxAssetsAllowed(&maxAssetsAllowed);
    startCampaignNum = endCampaignNum - (maxAssetsAllowed/3);
    CU_ASSERT(startCampaignNum > 0);
    checkNCampaignsTypes(startCampaignNum, endCampaignNum); /* 500 Campaigns 10001-10500 (1500 instances) are booked ok */
    status = CAMPMAN_GetCampaignInfo(9999+startCampaignNum, &type, &limitations,&is_copy_rotation_camp,&last_played_ad_id, &last_played_ad_order); /* Campaign 10000 rejected - no space left */
    CU_ASSERT(status == CAMPMAN_STATUS_NOT_FOUND);
    status = CAMPMAN_GetCampaignInfo(9999+501+1, &type, &limitations,&is_copy_rotation_camp,&last_played_ad_id, &last_played_ad_order); /* Campaign 10501 rejected - no space left */
    CU_ASSERT(status == CAMPMAN_STATUS_NOT_FOUND);
    status = CAMPMAN_GetCampaignInfo(9999+501+2, &type, &limitations,&is_copy_rotation_camp,&last_played_ad_id, &last_played_ad_order); /* Live-Campaign 10502 accepted because it has no instances */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_LIVE);

}

/*---------------------------------------------------------------------------*/
static void OverflowCampaignsWithQuotaCheckCampType(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(OverflowCampaignsWithQuotaCheckCampType)
    CAMPMAN_CAMPAIGN_TYPE			type;
    CAMPMAN_CAMPAIGN_LIMITATIONS	limitations;
    SYSTEM_STATUS	status;
    uint32_t		endCampaignNum = 501;
    uint32_t		startCampaignNum = 0;
    bool                            is_copy_rotation_camp;
    uint32_t                        last_played_ad_id;
    int32_t                         last_played_ad_order;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    status = ATMLIB_MPL_CONTENT_GetMaxAssetsAllowed(&maxAssetsAllowed);
    startCampaignNum = endCampaignNum - (maxAssetsAllowed/3);
    CU_ASSERT(startCampaignNum > 0);
    checkNCampaignsTypes(startCampaignNum, endCampaignNum); /* 500 Campaigns 10001-10500 (1500 instances) are booked ok */
    status = CAMPMAN_GetCampaignInfo(9999+startCampaignNum, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10000 rejected - no space left */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);
    status = CAMPMAN_GetCampaignInfo(9999+501+1, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10501 rejected - no space left */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);
    status = CAMPMAN_GetCampaignInfo(9999+501+2, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Live-Campaign 10502 accepted because it has no instances */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_LIVE);
}

/*---------------------------------------------------------------------------*/
static void OverflowCampaignsWithQuotaNoExtendedFlagCheckCampType(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(OverflowCampaignsWithQuotaNoExtendedFlagCheckCampType)
    CAMPMAN_CAMPAIGN_TYPE			type;
    CAMPMAN_CAMPAIGN_LIMITATIONS	limitations;
    SYSTEM_STATUS	status;
    uint32_t		endCampaignNum = 501;
    uint32_t		startCampaignNum = 0;
    bool                            is_copy_rotation_camp;
    uint32_t                        last_played_ad_id;
    int32_t                         last_played_ad_order;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    status = ATMLIB_MPL_CONTENT_GetMaxAssetsAllowed(&maxAssetsAllowed);
    startCampaignNum = endCampaignNum - (maxAssetsAllowed/3);
    CU_ASSERT(startCampaignNum > 0);
    checkNCampaignsNotIngested(0, 496); /* Campaigns 10000-10495 are not ingested */
    status = CAMPMAN_GetCampaignInfo(10496, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10000 rejected - quota 2 reached */
    CU_ASSERT(status == CAMPMAN_STATUS_NOT_FOUND);
    status = CAMPMAN_GetCampaignInfo(10497, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10001 booked */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);
    status = CAMPMAN_GetCampaignInfo(10498, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10002 rejected - quota 1 reached */
    CU_ASSERT(status == CAMPMAN_STATUS_NOT_FOUND);
    status = CAMPMAN_GetCampaignInfo(10499, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10003 booked */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);
    status = CAMPMAN_GetCampaignInfo(10500, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10004 booked */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);
}

/*---------------------------------------------------------------------------*/
static void CampaignsWithQuotaExtendedFlagTrueCheckCampType(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CampaignsWithQuotaExtendedFlagTrueCheckCampType)
    uint32_t		endCampaignNum = 6;
    uint32_t		startCampaignNum = 0;
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    checkNCampaignsTypes(startCampaignNum, endCampaignNum); /* 6 Campaigns 10000-10005 (1500 instances) are booked ok */
}

/*---------------------------------------------------------------------------*/
static void LiveCampaignsWithQuotaExtendedFlagTrueCheckCampType(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(LiveCampaignsWithQuotaExtendedFlagTrueCheckCampType)
    CAMPMAN_CAMPAIGN_TYPE			type;
    CAMPMAN_CAMPAIGN_LIMITATIONS	limitations;
    SYSTEM_STATUS	status;
    bool                            is_copy_rotation_camp;
    uint32_t                        last_played_ad_id;
    int32_t                         last_played_ad_order;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    status = CAMPMAN_GetCampaignInfo(10000, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10000 ingested */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_LIVE);

    status = CAMPMAN_GetCampaignInfo(10001, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10001 ingested */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_LIVE);

    status = CAMPMAN_GetCampaignInfo(10002, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10002 ingested */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_LIVE);

    status = CAMPMAN_GetCampaignInfo(10003, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10003 ingested */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_LIVE);
}

/*---------------------------------------------------------------------------*/
static void LiveCampaignsWithQuotaExtendedFlagFalseCheckCampType(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(LiveCampaignsWithQuotaExtendedFlagFalseCheckCampType)
    CAMPMAN_CAMPAIGN_TYPE			type;
    CAMPMAN_CAMPAIGN_LIMITATIONS	limitations;
    SYSTEM_STATUS	status;
    bool                            is_copy_rotation_camp;
    uint32_t                        last_played_ad_id;
    int32_t                         last_played_ad_order;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    status = CAMPMAN_GetCampaignInfo(10003, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10003 ingested */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_LIVE);

    status = CAMPMAN_GetCampaignInfo(10002, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10002 ingested */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_LIVE);

    status = CAMPMAN_GetCampaignInfo(10001, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10001 rejected quota id 1 reached */
    CU_ASSERT(status == CAMPMAN_STATUS_NOT_FOUND);

    status = CAMPMAN_GetCampaignInfo(10000, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10000 rejected quota id 1 reached */
    CU_ASSERT(status == CAMPMAN_STATUS_NOT_FOUND);
}

/*---------------------------------------------------------------------------*/
static void CampaignsWithNoQuotaExtendedFlagTrueCheckCampType(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CampaignsWithNoQuotaExtendedFlagTrueCheckCampType)
    CAMPMAN_CAMPAIGN_TYPE			type;
    CAMPMAN_CAMPAIGN_LIMITATIONS	limitations;
    SYSTEM_STATUS	status;
    bool                            is_copy_rotation_camp;
    uint32_t                        last_played_ad_id;
    int32_t                         last_played_ad_order;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    status = CAMPMAN_GetCampaignInfo(10000, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10000 booked */
    CU_ASSERT(status == CAMPMAN_STATUS_NOT_FOUND);

    status = CAMPMAN_GetCampaignInfo(10001, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10001 booked */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);

    status = CAMPMAN_GetCampaignInfo(10002, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10002 rejected - quota 1 reached */
    CU_ASSERT(status == CAMPMAN_STATUS_NOT_FOUND);

    status = CAMPMAN_GetCampaignInfo(10003, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10003 booked */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);

    status = CAMPMAN_GetCampaignInfo(10004, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10004 rejected - quota 2 reached */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);

    status = CAMPMAN_GetCampaignInfo(10005, &type, &limitations, &is_copy_rotation_camp, &last_played_ad_id, &last_played_ad_order); /* Campaign 10005 booked no quota associated with it */
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(type == E_CAMPMAN_CAMPAIGN_TYPE_SUBSTITUTION);
}


/*---------------------------------------------------------------------------*/
static void NCampaignsCheckInstances(int start_campaigns_num, int end_campaigns_num, int instances_per_camp)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(NCampaignsCheckInstances)
    SYSTEM_STATUS	status;
    uint32_t		num_instances = MAX_INSTANCES_PER_CAMPAIGN;
    uint32_t		instances[MAX_INSTANCES_PER_CAMPAIGN];
    int				i,j;
    int				k=0;

    ATM_TEST_LOG_REPORT_0("start");
    for (i=(start_campaigns_num-1); i>=end_campaigns_num; i--)
    {
        num_instances = MAX_INSTANCES_PER_CAMPAIGN;
        status = CAMPMAN_GetAdInstances(10000+i, 0x00B44000, CAMPMAN_TEST_AVAIL_ID, instances, &num_instances);
        CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
        CU_ASSERT(num_instances == instances_per_camp);
        k=0;
        for (j=0; j<instances_per_camp; j++)
        {
            if (j>1)
            {
                k = 1;
            }
            CU_ASSERT(instances[j] == 100+j*(start_campaigns_num-1)+k*100+i);
        }
    }
}

/*---------------------------------------------------------------------------*/
static void TenCampaignsCheckInstances(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(TenCampaignsCheckInstances)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    NCampaignsCheckInstances(10, 0, 1);
}
/*---------------------------------------------------------------------------*/
static void OverflowCampaignsCheckInstances(void)
{
    SYSTEM_STATUS	status;
    uint32_t		num_instances = MAX_INSTANCES_PER_CAMPAIGN;
    uint32_t		instances[MAX_INSTANCES_PER_CAMPAIGN];
    uint32_t		endCampaignNum = 501;
    uint32_t		startCampaignNum = 0;
    ATM_TEST_DEBUG_DEFINE_FUNC(OverflowCampaignsCheckInstances)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    startCampaignNum = endCampaignNum - (maxAssetsAllowed/3);
    NCampaignsCheckInstances(endCampaignNum,startCampaignNum, 3);
    status = CAMPMAN_GetAdInstances(9999+startCampaignNum, 0x00B44000, CAMPMAN_TEST_AVAIL_ID, instances, &num_instances);
    CU_ASSERT(num_instances == 0);

}

/*---------------------------------------------------------------------------*/
static void SendMultipleTargetProfileCampaignManifest(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendMultipleTargetProfileCampaignManifest)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEFINITION_campaigns3,false,false);
}

/*---------------------------------------------------------------------------*/
static void MultipleTargetProfileCampaignCheckInstances(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(MultipleTargetProfileCampaignCheckInstances)
    SYSTEM_STATUS status;
    uint32_t	  num_instances = MAX_INSTANCES_PER_CAMPAIGN;
    uint32_t  	  instances[MAX_INSTANCES_PER_CAMPAIGN];

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    status = CAMPMAN_GetAdInstances(10000, 0x00040220, CAMPMAN_TEST_AVAIL_ID, instances, &num_instances);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(num_instances == 2);
    CU_ASSERT(instances[0] == 100);
    CU_ASSERT(instances[1] == 600);
    status = CAMPMAN_GetAdInstances(10000, 0x000301A4, CAMPMAN_TEST_AVAIL_ID, instances, &num_instances);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));
    CU_ASSERT(num_instances == 2);
    CU_ASSERT(instances[0] == 300);
    CU_ASSERT(instances[1] == 900);
}
/*---------------------------------------------------------------------------*/
static void AddEntryInPCAT(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(AddEntryInPCAT)
    PCAT_ENTRY pcat_entry;
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    pcat_entry.ad_instance_id = 600;
    pcat_entry.duration = 30000;
    pcat_entry.in_pts = i32_to_xint64_t(0x1, 0xFFE17B7F);
    pcat_entry.out_pts = i32_to_xint64_t(0, 700000);
    pcat_entry.content_status = PCAT_CAT_CONTENT_STATUS_ALL;
    pcat_entry.record_status = PCAT_CAT_RECORD_STATUS_ENDED;
    pcat_entry.keep_status = true;
    ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);

    pcat_entry.content_status = PCAT_CAT_CONTENT_STATUS_PARTIAL;
    pcat_entry.ad_instance_id = 601;
    ATM_TEST_INPUT_PCAT_InsertEntry(&pcat_entry);

}
/*---------------------------------------------------------------------------*/
static void CallAPIsInit(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CallAPIsInit)

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_INPUT_PCAT_Init();
}
/*---------------------------------------------------------------------------*/
static void CallAPIsTerm(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CallAPIsTerm)

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_INPUT_PCAT_Term();
}
/*---------------------------------------------------------------------------*/
static void RemoveEntriesFromPCAT(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(RemoveEntriesFromPCAT)

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_INPUT_PCAT_DeleteAllEntries();
}
/*---------------------------------------------------------------------------*/
static void CheckInstances(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CheckInstances)
    SYSTEM_STATUS					  	status;
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_SELECT_RESULTS		select_results1 = ATMLIB_MPL_CAT_HANDLE_INVALID;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);										CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_INSTANCES);		CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);				CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_NewView(view_spec, &view);												CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_INST_INSTANCES, &select_handle);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 600U);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(select_handle, E_ATMLIB_MPL_CAT_PROP_INST_AD_INSTANCE_ID, E_ATMLIB_MPL_CAT_COMPARISON_EQUAL, 601U);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results1);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    if (view_spec != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    }
    if (view != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status = ATMLIB_MPL_CAT_FreeView(view);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    }
    if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    }
    if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status = ATMLIB_MPL_CAT_SResultsFree(select_results);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    }
    if (select_results1 != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status = ATMLIB_MPL_CAT_SResultsFree(select_results1);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    }
    return;
}

/*---------------------------------------------------------------------------*/
static void CheckCopyRotationProperties(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CheckCopyRotationProperties)

    SYSTEM_STATUS					  	status;
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE	select_handle = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_SPEC_HANDLE		view_spec = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_HANDLE			view = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_SELECT_RESULTS		select_results = ATMLIB_MPL_CAT_HANDLE_INVALID;
    uint8_t	                            rotation_Method = 0;
    uint8_t				                order = 0;
    bool				                enforceAllCopy = false;
    uint16_t				            max_impressions = 0;
    uint32_t				            start_date = 0;
    uint32_t				            end_date = 0;

    status = ATMLIB_MPL_CAT_CreateEmptyViewspec (&view_spec);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_SetViewFilterType(view_spec, ATMLIB_MPL_CAT_FILTER_TYPE_ADS);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_SetViewSortType(view_spec, ATMLIB_MPL_CAT_SORT_TYPE_NONE);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_NewView(view_spec, &view);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ADS_ADS, &select_handle);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(select_handle,
                                           E_ATMLIB_MPL_CAT_PROP_ADS_AD_ID,
                                           E_ATMLIB_MPL_CAT_COMPARISON_EQUAL,
                                           1000U);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(select_handle,
                                           E_ATMLIB_MPL_CAT_PROP_ADS_CAMPAIGN_ID,
                                           E_ATMLIB_MPL_CAT_COMPARISON_EQUAL,
                                           10000U);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_Select(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, view, select_handle, &select_results);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_SResultsGetChar(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ROTATION_METHOD,&rotation_Method);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    ATM_TEST_LOG_REPORT_1("Roatation_Method = %u",rotation_Method);

    if (rotation_Method == 0)
    {
        status = ATMLIB_MPL_CAT_SResultsGetChar(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER,&order);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_SResultsGetBool(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_ENFORCE_ALL_COPY,&enforceAllCopy);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        CU_ASSERT(rotation_Method == 0U);
        CU_ASSERT(order == 1U);
        CU_ASSERT(enforceAllCopy == 0U);

        ATM_TEST_LOG_REPORT_3("Roatation_Method = %u Order value = %u enforce all copy = %d",rotation_Method,order,enforceAllCopy);
    }
    else if(rotation_Method == 1)
    {

        status = ATMLIB_MPL_CAT_SResultsGetChar(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_AD_ORDER,&order);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_SResultsGetBool(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_ENFORCE_ALL_COPY,&enforceAllCopy);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_SResultsGetShort(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_MAX_IMPRESSIONS,&max_impressions);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        CU_ASSERT(rotation_Method == 1U);
        CU_ASSERT(order == 1U);
        CU_ASSERT(enforceAllCopy == 0U);
        CU_ASSERT(max_impressions == 2U);

        ATM_TEST_LOG_REPORT_4("CRD: order value %u, enforce all copy value %u, rotation method value %u m_nNumImpressions %u",order,enforceAllCopy,rotation_Method,max_impressions);

    }
    else
    {
        status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_START_DATE,&start_date);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_SResultsGetLong(select_results, E_ATMLIB_MPL_CAT_PROP_ADS_END_DATE,&end_date);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        CU_ASSERT(rotation_Method == 2U);
        CU_ASSERT(start_date == 631202461U);
        CU_ASSERT(end_date == 1577840461U);
    ATM_TEST_LOG_REPORT_3("Roatation_Method = %u start date time= %u end date time = %u",rotation_Method,start_date,end_date);
    }
    if (view_spec != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status = ATMLIB_MPL_CAT_FreeViewspec(view_spec);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    }
    if (view != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status = ATMLIB_MPL_CAT_FreeView(view);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    }
    if (select_handle != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status = ATMLIB_MPL_CAT_FreeSelectSpec(select_handle);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    }
    if (select_results != ATMLIB_MPL_CAT_HANDLE_INVALID)
    {
        status = ATMLIB_MPL_CAT_SResultsFree(select_results);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    }
    return;
}
/*---------------------------------------------------------------------------*/
static void TestNotInitializedCampman(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(TestNotInitializedCampman)
    SYSTEM_STATUS status;
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    status = CAMPMAN_RequestCurrentManifest();
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_ERROR);

    status = CAMPMAN_DAILY_CAP_Term();
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_ERROR);

    status = CAMPMAN_DAILY_CAP_ResetAlarm();
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_OK);

    status = CAMPMAN_DAILY_CAP_DiskStateChange(E_ATMLIB_MPL_DISK_MAN_STATE_ACTIVE);
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_ERROR);

    /* Double Init */
    status = CAMPMAN_DAILY_CAP_Init();
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_OK);

    status = CAMPMAN_DAILY_CAP_Init();
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_ERROR);

    status = CAMPMAN_DAILY_CAP_Term();
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_OK);
}
/*---------------------------------------------------------------------------*/
static void TestErrorsCampman(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(TestErrorsCampman)
    SYSTEM_STATUS status;
    ATMLIB_MSG msg;
    uint32_t ads_instances_buff = 0U;
    uint32_t buff_size = 0U;
    uint16_t l_TestUshort;

    ATM_COMMON_AD_PLAYBACK_INFO	playback_info;
    uint8_t l_TestUcharArr[2] = {E_CAMPMAN_DESCRIPTOR_TYPE_PLAYOUT_CONSTRAINT, 0x08U};
    CAMPMAN_CAMPAIGN_PLAYOUT_CONSTRAINT_DESCRIPTOR l_ConstaintDescriptor;
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    status = CAMPMAN_ViewingReport(ATM_COMMON_ASSET_TYPE_SA, NULL, E_ATM_COMMON_VIEWING_EVENT_TYPE_START,
                                   ATM_COMMON_REPORT_SESSION_TYPE_LIVE, NULL);
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_ERROR);

    status = CAMPMAN_ViewingReport(ATM_COMMON_ASSET_TYPE_SA, NULL, E_ATM_COMMON_VIEWING_EVENT_TYPE_START,
                                   ATM_COMMON_REPORT_SESSION_TYPE_LIVE, &playback_info);
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_ERROR);

    status = CAMPMAN_GetCampaignInfo(1U, NULL, NULL,0U,0U,0U);
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_INVALID_PARAMS);

    status = CAMPMAN_GetAdInstances(1U, 1U, CAMPMAN_TEST_AVAIL_ID, NULL, &buff_size);
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_ERROR);

    status = CAMPMAN_GetAdInstances(1U, 1U, CAMPMAN_TEST_AVAIL_ID, &ads_instances_buff, &buff_size);
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_ERROR);

    status = CAMPMAN_ING_ProcessStart(ATMLIB_MPL_CAT_HANDLE_INVALID);
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_INVALID_PARAMS);

    status = CAMPMAN_ING_ProcessNextCollection();
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_OK);

    status = CAMPMAN_PARSER_ParsePlayoutConstraintDescriptor(l_TestUcharArr, NULL);
    ATM_TEST_CU_CHECK_P(status, ATM_STATUS_INVALID_PARAMS);

    /* Invalid Descriptor Length */
    status = CAMPMAN_PARSER_ParsePlayoutConstraintDescriptor(l_TestUcharArr, &l_ConstaintDescriptor);
    ATM_TEST_CU_CHECK_P(status, ATM_STATUS_ERROR);

    /* Invalid Descriptor Type */
    l_TestUcharArr[0] = E_CAMPMAN_DESCRIPTOR_TYPE_TARGET_PROFILE;
    status = CAMPMAN_PARSER_ParsePlayoutConstraintDescriptor(l_TestUcharArr, &l_ConstaintDescriptor);
    ATM_TEST_CU_CHECK_P(status, ATM_STATUS_ERROR);

    status = CAMPMAN_PARSER_GetTargetProfileId(l_TestUcharArr, NULL);
    ATM_TEST_CU_CHECK_P(status, ATM_STATUS_INVALID_PARAMS);

    /* Invalid Descriptor Length */
    l_TestUcharArr[1] = 3U;
    status = CAMPMAN_PARSER_GetTargetProfileId(l_TestUcharArr, &l_TestUshort);
    ATM_TEST_CU_CHECK_P(status, ATM_STATUS_ERROR);

    /* Invalid Descriptor Type */
    l_TestUcharArr[0] = E_CAMPMAN_DESCRIPTOR_TYPE_PLAYOUT_CONSTRAINT;
    status = CAMPMAN_PARSER_GetTargetProfileId(l_TestUcharArr, &l_TestUshort);
    ATM_TEST_CU_CHECK_P(status, ATM_STATUS_ERROR);

    status = CAMPMAN_SEARCH_GetCampaignType(1, NULL, NULL,0U,0U,0U);
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_INVALID_PARAMS);

    status = CAMPMAN_SEARCH_GetAdInstances(1U, 1U, CAMPMAN_TEST_AVAIL_ID, NULL, &buff_size);
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_ERROR);

    status = CAMPMAN_SEARCH_GetAdInstances(1U, 1U, CAMPMAN_TEST_AVAIL_ID, &ads_instances_buff, NULL);
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_ERROR);

    status = CAMPMAN_SEARCH_GetAdInstances(1U, 1U, CAMPMAN_TEST_AVAIL_ID, &ads_instances_buff, &buff_size);
    ATM_TEST_CU_CHECK_P(status, CAMPMAN_STATUS_ERROR);

    msg.msg_class = E_CAMPMAN_MSG_CLASS_INVALID;
    CAMPMAN_MANAGER_ReceiveMessage(&msg);
}

static void ChangeCappingValues(void)
/*---------------------------------------------------------------------------*/
{
    ATM_TEST_DEBUG_DEFINE_FUNC(ChangeCappingValues)
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEM_STATUS					  status;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    dailyCap += 2;
    houseHoldCap++;

    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CAMPAIGN, &hSelect);


    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,
                                           E_ATMLIB_MPL_CAT_PROP_CMP_CAMPAIGN_ID,
                                           E_ATMLIB_MPL_CAT_COMPARISON_EQUAL,
                                           campaignId);


    status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN, &values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_USED_IMPRESSIONS, houseHoldCap);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CMP_NUM_SHOWN_IMPRESSIONS_IN_CAP, dailyCap);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
                                   ATMLIB_MPL_CAT_OBJECT_TYPE_CAMPAIGN,
                                   hSelect,
                                   values);

    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);


    status = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistFree(values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    return;
}

static void SetDeletionDateInThePast(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SetDeletionDateInThePast)
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEMTIME_TIMEDATE				  current_time;
    SYSTEM_STATUS					  status;
    bool                              campaign_recovery_enabled = false;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    status = SYSTEMTIME_GetTime(&current_time);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    status = CAMPMAN_GetCampaignRecoveryEnabled(&campaign_recovery_enabled);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    if (campaign_recovery_enabled == true)
    {
        /* Set the time 2 days in the past */
        current_time = current_time-(2 * SECOND_TO_DAY);

        /* As the campaign was deleted 2 days ago we should set the daily cap to zero */
        dailyCap = 0;

        status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD, &hSelect);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);


        status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,
                                               E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID,
                                               E_ATMLIB_MPL_CAT_COMPARISON_EQUAL,
                                               campaignId);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);


        status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, &values);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_DELETION_TIME, current_time);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
                                       ATMLIB_MPL_CAT_OBJECT_TYPE_CRD,
                                       hSelect,
                                       values);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);


        status = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_VlistFree(values);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    }

    return;
}


static void SetCampaignNotRecoverable(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(__func_)
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEMTIME_TIMEDATE				  current_time;
    SYSTEM_STATUS					  status;
    bool                              campaign_recovery_enabled = false;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    status = SYSTEMTIME_GetTime(&current_time);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    /* Set the time 31 days in the past */
    current_time = current_time-(31 * SECOND_TO_DAY);

    status = CAMPMAN_GetCampaignRecoveryEnabled(&campaign_recovery_enabled);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    if (campaign_recovery_enabled == true)
    {
        status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD, &hSelect);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);


        status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,
                                               E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID,
                                               E_ATMLIB_MPL_CAT_COMPARISON_EQUAL,
                                               campaignId);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);


        status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, &values);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE, current_time);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
                                       ATMLIB_MPL_CAT_OBJECT_TYPE_CRD,
                                       hSelect,
                                       values);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);


        status = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_VlistFree(values);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    }

    return;
}

static void ObsoleteAllRowsInCrd(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(ObsoleteAllRowsInCrd)
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEMTIME_TIMEDATE				    current_time;
    SYSTEM_STATUS					  status;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    status = SYSTEMTIME_GetTime(&current_time);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    /* Set the time 31 days in the past */
    current_time = current_time-(31 * SECOND_TO_DAY);

    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_ALL, &hSelect);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, &values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE, current_time);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
                                   ATMLIB_MPL_CAT_OBJECT_TYPE_CRD,
                                   hSelect,
                                   values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);


    status = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistFree(values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    return;
}

static void ObsoleteOneRowInCrd(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(ObsoleteAllRowsInCrd)
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEMTIME_TIMEDATE				    current_time;
    SYSTEM_STATUS					  status;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    status = SYSTEMTIME_GetTime(&current_time);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    /* Set the time 31 days in the past */
    current_time = current_time-(31 * SECOND_TO_DAY);

    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD, &hSelect);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,
                                           E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID,
                                           E_ATMLIB_MPL_CAT_COMPARISON_EQUAL,
                                           campaignIdFullCrd);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);


    status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, &values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE, current_time);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
                                   ATMLIB_MPL_CAT_OBJECT_TYPE_CRD,
                                   hSelect,
                                   values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);


    status = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistFree(values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    return;
}

static void MakeThreeExpirationDatesOlder(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SetDeletionDateInThePast)
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEMTIME_TIMEDATE				  current_time;
    SYSTEM_STATUS					  status;
    int i;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    status = SYSTEMTIME_GetTime(&current_time);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    /* Set the time 10 days in the past */
    current_time = current_time-(10 * SECOND_TO_DAY);

    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD, &hSelect);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, &values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    for (i=0;i<3;i++)
    {
        status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,
                                               E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID,
                                               E_ATMLIB_MPL_CAT_COMPARISON_EQUAL,
                                               campaignIdFullCrd+i);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE, (current_time-i*SECOND_TO_DAY) );
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

        status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
                                       ATMLIB_MPL_CAT_OBJECT_TYPE_CRD,
                                       hSelect,
                                       values);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    }

    status = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistFree(values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    return;
}


static void FillCrd(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(FillCrd)
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEM_STATUS					  status;
    SYSTEMTIME_TIMEDATE				  current_time;
    uint32_t                          number_max_of_rows = 0;
    int i;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    /* Fist get the maximum number of allowed row in the CRD table */
    status = CAMPMAN_GetMaxRecoveryCampaigns(&number_max_of_rows);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    ATM_TEST_LOG_REPORT_1("Number max of CRD campaigns:%d",number_max_of_rows);
    number_of_rows_expected = number_max_of_rows;

    status = SYSTEMTIME_GetTime(&current_time);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, &values);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    for (i=0;i<number_max_of_rows;i++)
    {
        status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID, (campaignIdFullCrd+i));
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
        status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_EXPIRATION_DATE,current_time);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
        status = ATMLIB_MPL_CAT_Insert(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER, ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, values);
        CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);
    }
    status = ATMLIB_MPL_CAT_VlistFree(values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    return;
}


static void CheckCampaignDeleted(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SetDeletionDateInThePast)
    ATMLIB_MPL_CAT_SELECT_SPEC_HANDLE hSelect = ATMLIB_MPL_CAT_HANDLE_INVALID;
    ATMLIB_MPL_CAT_VIEW_VALUE_LIST	  values = ATMLIB_MPL_CAT_HANDLE_INVALID;
    SYSTEMTIME_TIMEDATE				    current_time;
    SYSTEM_STATUS					  status;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    status = SYSTEMTIME_GetTime(&current_time);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    /* Set the time 31 days in the past */
    current_time = current_time-(31 * SECOND_TO_DAY);

    status = ATMLIB_MPL_CAT_CreateSelectSpec(ATMLIB_MPL_CAT_SELECT_TYPE_CMP_CRD, &hSelect);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);


    status = ATMLIB_MPL_CAT_AddSelectParam(hSelect,
                                           E_ATMLIB_MPL_CAT_PROP_CRD_CAMPAIGN_ID,
                                           E_ATMLIB_MPL_CAT_COMPARISON_EQUAL,
                                           campaignId);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);


    status = ATMLIB_MPL_CAT_VlistNew(ATMLIB_MPL_CAT_OBJECT_TYPE_CRD, &values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistSetLong(values, E_ATMLIB_MPL_CAT_PROP_CRD_DELETION_TIME, current_time);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_Update(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,
                                   ATMLIB_MPL_CAT_OBJECT_TYPE_CRD,
                                   hSelect,
                                   values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_NOT_FOUND);

    status = ATMLIB_MPL_CAT_FreeSelectSpec(hSelect);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = ATMLIB_MPL_CAT_VlistFree(values);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    return;
}

static void CheckCrd(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CheckCrd)
    SYSTEM_STATUS       status;
    uint32_t            number_of_rows;
    uint32_t            number_max_of_rows = 0;
    bool                campaign_recovery_enabled = false;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    status = ATMLIB_MPL_CAT_Count(E_ATMLIB_MPL_CAT_CLIENT_ID_MANIFEST_LOADER,ATMLIB_MPL_CAT_OBJECT_TYPE_CRD,&number_of_rows);
    CU_ASSERT(status == ATMLIB_MPL_CAT_STATUS_OK);

    status = CAMPMAN_GetCampaignRecoveryEnabled(&campaign_recovery_enabled);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    /* If the feature is disabled the CRD table should still be full */
    status = CAMPMAN_GetMaxRecoveryCampaigns(&number_max_of_rows);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    ATM_TEST_LOG_REPORT_2("number of rows expected:%d, number of rows in CRD:%d",number_of_rows_expected,number_of_rows);

    if (campaign_recovery_enabled == true)
    {
        CU_ASSERT(number_of_rows == number_of_rows_expected);
    }
    else
    {
        CU_ASSERT(number_of_rows == number_max_of_rows);
    }

    CheckCampaignRecoveryData(campaignId);

}


/*---------------------------------------------------------------------------*/
/* Quota Management related test code. */
static void SendTpmWithQmtNewVer1(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendTpmWithQmtNewVer1)
    ATM_TEST_INPUT_TPM_VERSIONS tpm_versions = {true,true,true};
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_RecordList1, ATM_TEST_TPT_DEF_RecordList, ATM_TEST_QMT_Table1, &tpm_versions);
}

static void SendTpmWithQmtSameVer(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendTpmWithQmtSameVer)
    ATM_TEST_INPUT_TPM_VERSIONS tpm_versions = {false,false,false};
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_RecordList1, ATM_TEST_TPT_DEF_RecordList, ATM_TEST_QMT_Table1, &tpm_versions);
}

static void SendTpmWithQmtNewVer2(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendTpmWithQmtNewVer2)
    ATM_TEST_INPUT_TPM_VERSIONS tpm_versions = {true,true,true};
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_RecordList1, ATM_TEST_TPT_DEF_RecordList, ATM_TEST_TPT_DEF_RecordList, &tpm_versions);
}


static void SendTpmWithQmt2NewVer2(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendTpmWithQmt2NewVer2)
    ATM_TEST_INPUT_TPM_VERSIONS tpm_versions = {true,true,true};
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_INPUT_TPM_SendTpm(ATM_TEST_ADT_RecordList1, ATM_TEST_TPT_DEF_RecordList, ATM_TEST_QMT_Table2, &tpm_versions);
}


static void SendManifestWithQuotaDescriptors5xCampEach4Assets(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendManifestWithQuotaDescriptors5xCampEach4Assets)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEFINITION_campaigns5,false,((test_step == 19) || (test_step == 11)));
}

static void SendLiveCampaignManifestWithQuota(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(SendLiveCampaignManifestWithQuota)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    ATM_TEST_INPUT_MANIFEST_SendManifest(MANIFEST_DEFINITION_campaigns7,true, (test_step == 8));
}


/*---------------------------------------------------------------------------*/

/*---------------------------------------------------------------------------*/
/* PROMO */
static void GetPromoData(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(GetPromoData)
    uint32_t    campaign_id;
    uint32_t    promo_data_length=TEST_MAX_PROMO_DATA;
    uint32_t    active_promo_data_length=0;
    int i;
    SYSTEM_STATUS       status;
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    campaign_id = 10000;

    status = ATM_API_GetPromoData( campaign_id,promo_data,&promo_data_length);
    CU_ASSERT(SYSTEM_STATUS_IS_OK(status));

    ATM_TEST_LOG_REPORT_1("promo_data_length:%d",promo_data_length);
    GetLengthOfActivePromo(&active_promo_data_length);
    CU_ASSERT(promo_data_length == promo_data_length);

    for (i=0;i<promo_data_length;i++)
    {
        ATM_TEST_LOG_REPORT_1("promo byte:0x%x",promo_data[i]);
    }
}

static void GetPromoDataError(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(GetPromoDataError)
    uint32_t    campaign_id;
    uint32_t    promo_data_length=TEST_MAX_PROMO_DATA;
    uint32_t    *promo_data_length_null = NULL;
    SYSTEM_STATUS       status;

    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);
    /* Wrong Campaign id */
    campaign_id = 10001;
    status = ATM_API_GetPromoData( campaign_id,promo_data,&promo_data_length);
    CU_ASSERT(status == ATM_STATUS_NOT_FOUND);

    campaign_id = 10000;

    /* Null pointer */
    status = ATM_API_GetPromoData( campaign_id,NULL,&promo_data_length);
    CU_ASSERT(status == ATM_STATUS_INVALID_PARAMS);

    /* Null pointer */
    status = ATM_API_GetPromoData( campaign_id,promo_data,promo_data_length_null);
    CU_ASSERT(status == ATM_STATUS_INVALID_PARAMS);

    /* Buffer too small */
    promo_data_length=0;
    status = ATM_API_GetPromoData( campaign_id,promo_data,&promo_data_length);
    CU_ASSERT(status == ATM_STATUS_INVALID_PARAMS);


}

static void InitPromoTest(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(InitPromoTest)
    int i;
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    test_promo_array.number_of_promo_modules = NUMBER_OF_PROMO_MODULES;
    test_promo_array.active_promo_id = 0x103;

    promo_module[0].promo_id = 0x101;
    promo_module[0].length = 1;
    promo_module[0].promo_byte = promo_buffer_1;

    promo_module[1].promo_id = 0x102;
    promo_module[1].length = 2;
    promo_module[1].promo_byte = promo_buffer_2;

    promo_module[2].promo_id = 0x103;
    promo_module[2].length = 3;
    promo_module[2].promo_byte = promo_buffer_3;

    for (i=0;i<promo_module[2].length;i++)
    {
        ATM_TEST_LOG_REPORT_1("promo_module[2] byte:0x%x",promo_module[2].promo_byte[i]);
    }

    MHC_STUB_AddPromoModuleToApplication();
}

static void InitMultipleModuleTest(void)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(InitMultipleModuleTest)
    ATM_TEST_LOG_REPORT_1("Test step %u", ++test_step);

    MHC_STUB_AddMultipleCampaignModuleToApplication();
}

/**************************************************** END OF test step functions ***********************************/


static void GetLengthOfActivePromo(uint32_t *length)
{
    int i;
    for (i=0;i<test_promo_array.number_of_promo_modules;i++)
    {
        if (promo_module[i].promo_id == test_promo_array.active_promo_id)
        {
            *length = promo_module[i].length;
            break;
        }
    }
}
static void GetIndexOfActivePromo(uint32_t *index)
{
    int i=0;
    for (i=0;i<test_promo_array.number_of_promo_modules;i++)
    {
        if (promo_module[i].promo_id == test_promo_array.active_promo_id)
        {
            *index = i;
            break;
        }
    }
}

static void CheckPromoBytesCorrect(uint8_t *promo_bytes)
{
    ATM_TEST_DEBUG_DEFINE_FUNC(CheckPromoBytesCorrect)

    int i;
    int cmp = 0;

    for (i=0;i<test_promo_array.number_of_promo_modules;i++)
    {
        if (promo_module[i].promo_id == test_promo_array.active_promo_id)
        {

            ATM_TEST_LOG_REPORT_4("0x%x/0x%x,0x%x/0x%x",promo_bytes[0],promo_module[i].promo_byte[0],promo_bytes[1],promo_module[i].promo_byte[1]);
            cmp = memcmp(promo_bytes, promo_module[i].promo_byte, promo_module[i].length);
            CU_ASSERT(cmp==0);
            break;
        }
    }
}

/*---------------------------------------------------------------------------*/
